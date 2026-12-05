// Host-runnable golden tests for the compose/docker-run import
// (src/compose.cpp): a representative compose file plus `docker run` lines.
#include <cstdlib>
#include <fstream>
#include <string>
#include <vector>

#include "test_helpers.hpp"
#include "compose.hpp"

static std::string g_dir;

static void write_file(const std::string& path, const std::string& body) {
	std::ofstream f(path);
	f << body;
}

static std::string base() {
	std::string::size_type s = g_dir.find_last_of('/');
	return s == std::string::npos ? g_dir : g_dir.substr(s + 1);
}

static bool has_warn(const compose::Plan& p, const std::string& sub) {
	for ( const auto& w : p.warnings )
		if ( w.find(sub) != std::string::npos )
			return true;
	return false;
}

int main() {
	{
		char t[] = "/tmp/uxcd-compose-XXXXXX";
		if ( !mkdtemp(t)) { std::printf("FAIL mkdtemp\n"); return 1; }
		g_dir = t;
	}

	// --- a representative compose file -------------------------------------
	std::string yml = g_dir + "/docker-compose.yml";
	write_file(yml,
		"services:\n"
		"  web:\n"
		"    image: nginx:alpine\n"
		"    ports:\n"
		"      - \"8080:80\"\n"
		"    volumes:\n"
		"      - ./html:/usr/share/nginx/html:ro\n"
		"      - wwwdata:/var/www\n"
		"    environment:\n"
		"      - NGINX_HOST=example.com\n"
		"      - DEBUG=1\n"
		"    env_file: common.env\n"
		"    depends_on:\n"
		"      - db\n"
		"    cap_add:\n"
		"      - NET_ADMIN\n"
		"    restart: unless-stopped\n"
		"    user: \"1000:1000\"\n"
		"    stop_signal: SIGQUIT\n"
		"    stop_grace_period: \"30\"\n"
		"  db:\n"
		"    build: ./db\n"
		"    environment:\n"
		"      POSTGRES_PASSWORD: secret\n"
		"    shm_size: 64m\n"
		"    tmpfs: /run:size=100m\n"
		"    network_mode: host\n"
		"    restart: \"no\"\n");

	compose::Plan plan;
	std::string err;
	CHECK(compose::parse(yml, "", plan, err));
	CHECK(err.empty());
	CHECK(plan.services.size() == 2);
	CHECK(plan.project == base());
	CHECK(plan.infra == plan.project);   // web is not host-net -> shared netns

	const compose::Service* web = nullptr;
	const compose::Service* db = nullptr;
	for ( const auto& s : plan.services ) {
		if ( s.name == "web" ) web = &s;
		if ( s.name == "db" ) db = &s;
	}
	CHECK(web && db);
	CHECK(web->image == "nginx:alpine");
	CHECK(web->volumes.size() == 2);
	CHECK(web->volumes[0] == g_dir + "/./html:/usr/share/nginx/html:ro");
	CHECK(web->volumes[1] == "/srv/" + plan.project + "/wwwdata:/var/www");
	CHECK(has_warn(plan, "named volume 'wwwdata'"));
	CHECK(web->env.size() == 2 && web->env[0] == "NGINX_HOST=example.com");
	CHECK(web->env_file.size() == 1 && web->env_file[0] == "common.env");
	CHECK(web->depends_on.size() == 1 && web->depends_on[0] == "db");
	CHECK(web->cap_add.size() == 1 && web->cap_add[0] == "CAP_NET_ADMIN");
	CHECK(web->user == "1000:1000");
	CHECK(web->stop_signal == "SIGQUIT");
	CHECK(web->stop_grace == 30);
	CHECK(web->respawn);                                   // unless-stopped keeps respawn
	CHECK(web->ports.size() == 1 && web->ports[0] == "8080:80");
	CHECK(has_warn(plan, "NOT published"));
	CHECK(!web->host_network);
	CHECK(db->build_context == g_dir + "/./db");
	CHECK(db->dockerfile == g_dir + "/./db/Dockerfile");
	CHECK(db->host_network);
	CHECK(!db->respawn);                                   // restart: no
	CHECK(db->env.size() == 1 && db->env[0] == "POSTGRES_PASSWORD=secret");
	CHECK(db->shm_size == "64m");
	CHECK(db->tmpfs.size() == 1 && db->tmpfs[0] == "/run:100m");

	std::string pv = compose::preview(plan);
	CHECK(pv.find("import plan") != std::string::npos);
	CHECK(pv.find("\"volumes\"") != std::string::npos);
	CHECK(pv.find("\"respawn\": false") != std::string::npos);   // db only

	// --- error paths ---------------------------------------------------------
	compose::Plan bad;
	CHECK(!compose::parse(g_dir + "/missing.yml", "", bad, err) && !err.empty());
	write_file(g_dir + "/empty.yml", "version: \"3\"\n");
	CHECK(!compose::parse(g_dir + "/empty.yml", "", bad, err));   // no services:
	write_file(g_dir + "/tab.yml", "services:\n\tweb:\n");
	CHECK(!compose::parse(g_dir + "/tab.yml", "", bad, err));     // tabs rejected

	// --- strict numbers -------------------------------------------------------
	write_file(g_dir + "/grace.yml",
		"services:\n"
		"  odd:\n"
		"    image: busybox\n"
		"    stop_grace_period: \"30x\"\n");
	{
		compose::Plan gp;
		CHECK(compose::parse(g_dir + "/grace.yml", "", gp, err));
		CHECK(gp.services.size() == 1 && gp.services[0].stop_grace == 0);
		CHECK(has_warn(gp, "stop_grace_period"));
	}
	{
		compose::Plan rp;
		CHECK(!compose::parse_run({ "run", "--stop-timeout", "abc", "busybox" }, "", rp, err) && !err.empty());
	}

	// --- docker run ----------------------------------------------------------
	{
		compose::Plan rp;
		std::vector<std::string> args = { "docker", "run", "--name", "web",
			"-v", "/tmp/x:/data:ro", "-e", "FOO=bar", "--cap-add", "NET_ADMIN",
			"-p", "8080:80", "--restart", "no", "--stop-timeout", "25",
			"nginx:alpine" };
		CHECK(compose::parse_run(args, "", rp, err));
		CHECK(rp.services.size() == 1);
		const auto& s = rp.services[0];
		CHECK(s.name == "web" && s.image == "nginx:alpine");
		CHECK(s.volumes.size() == 1 && s.volumes[0] == "/tmp/x:/data:ro");
		CHECK(s.env.size() == 1 && s.env[0] == "FOO=bar");
		CHECK(s.cap_add.size() == 1 && s.cap_add[0] == "CAP_NET_ADMIN");
		CHECK(s.ports.size() == 1);
		CHECK(!s.respawn);
		CHECK(s.stop_grace == 25);
		CHECK(has_warn(rp, "NOT published"));
	}
	{
		compose::Plan rp;
		CHECK(!compose::parse_run({ "docker", "run", "-v", "/a:/b" }, "", rp, err));   // no image
	}
	{
		compose::Plan rp;   // name derived from the image
		CHECK(compose::parse_run({ "run", "docker.io/library/redis:7" }, "", rp, err));
		CHECK(rp.services[0].name == "redis");
	}

	return test_report("test_compose");
}
