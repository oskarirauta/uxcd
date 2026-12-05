// Host-runnable tests for filesystem helpers (src/uxcd_fs.cpp): mkdir_p,
// write_secure, rm_rf and dir_size, in a private temp dir.
#include <sys/stat.h>
#include <unistd.h>

#include <cstdio>
#include <filesystem>
#include <fstream>
#include <string>

#include "test_helpers.hpp"
#include "uxcd_fs.hpp"

namespace fs = std::filesystem;

static std::string tmpbase() {
	char buf[256];
	std::snprintf(buf, sizeof buf, "/tmp/uxcd-test-%ld", (long)getpid());
	return buf;
}

static std::string read_all(const std::string& p) {
	std::ifstream f(p);
	return std::string((std::istreambuf_iterator<char>(f)), std::istreambuf_iterator<char>());
}

static mode_t mode_of(const std::string& p) {
	struct stat st;
	return stat(p.c_str(), &st) == 0 ? (st.st_mode & 0777) : (mode_t)0;
}

int main() {
	std::string base = tmpbase();
	uxcd::rm_rf(base);

	// mkdir_p: nested creation, idempotent, rejects empty and blocked paths
	std::string err;
	CHECK(uxcd::mkdir_p(base + "/a/b/c", 0755, &err) && err.empty());
	CHECK(fs::is_directory(base + "/a/b/c"));
	CHECK(uxcd::mkdir_p(base + "/a/b/c", 0755, &err));   // already exists: ok
	CHECK(!uxcd::mkdir_p("", 0755, &err) && !err.empty());
	{
		std::ofstream f(base + "/file");
		f << "x";
	}
	CHECK(!uxcd::mkdir_p(base + "/file/sub", 0755));      // a file blocks the path

	// write_secure: content round-trips, created 0600 from the start
	std::string w = base + "/w";
	err.clear();
	CHECK(uxcd::write_secure(w + ".json", "secret-data", err) && err.empty());
	CHECK(read_all(w + ".json") == "secret-data");
	CHECK(mode_of(w + ".json") == 0600);

	// atomic_write: durable replace with tightened mode, no tmp left behind
	{
		std::string a = base + "/auth.json";
		err.clear();
		CHECK(uxcd::atomic_write(a, "v1", 0600, err) && err.empty());
		CHECK(read_all(a) == "v1" && mode_of(a) == 0600);
		CHECK(!fs::exists(a + ".tmp"));
		CHECK(uxcd::atomic_write(a, "v2-longer-content", 0600, err) && err.empty());
		CHECK(read_all(a) == "v2-longer-content" && mode_of(a) == 0600);
		CHECK(!fs::exists(a + ".tmp"));
		// A pre-existing wide tmp is tightened, never left behind world-readable.
		{
			std::ofstream f(a + ".tmp");
			f << "stale";
		}
		chmod((a + ".tmp").c_str(), 0644);
		CHECK(uxcd::atomic_write(a, "v3", 0600, err) && err.empty());
		CHECK(read_all(a) == "v3" && mode_of(a) == 0600);
	}
	// fsync_parent: true for a real dir, false where there is no dir
	CHECK(uxcd::fsync_parent(base + "/w.json", err));
	CHECK(!uxcd::fsync_parent(base + "/no-such-dir-xyz/f", err) && !err.empty());

	// rm_rf: removes trees incl. symlinks, refuses "" and "/", tolerates missing
	CHECK(uxcd::mkdir_p(base + "/tree/sub", 0755));
	{
		std::ofstream f(base + "/tree/sub/f.txt");
		f << "data";
	}
	symlink("sub", (base + "/tree/link").c_str());
	CHECK(uxcd::rm_rf(base + "/tree"));
	CHECK(!fs::exists(base + "/tree"));
	CHECK(uxcd::rm_rf(base + "/does-not-exist"));        // already gone: ok
	CHECK(!uxcd::rm_rf(""));
	CHECK(!uxcd::rm_rf("/"));

	// dir_size: files sum up, symlinks count as their path length (lstat),
	// missing paths count as 0
	CHECK(uxcd::dir_size(base + "/nope") == 0);
	{
		std::ofstream f(base + "/s1");
		f << "12345";                                    // 5 bytes
	}
	CHECK(uxcd::dir_size(base + "/s1") == 5);
	CHECK(uxcd::mkdir_p(base + "/sum", 0755));
	{
		std::ofstream a(base + "/sum/a");
		a << "12345";
		std::ofstream b(base + "/sum/b");
		b << "1234567";
	}
	CHECK(uxcd::dir_size(base + "/sum") == 12);
	symlink("a", (base + "/sum/l").c_str());              // link text "a" = 1 byte
	CHECK(uxcd::dir_size(base + "/sum/l") == 1);
	CHECK(uxcd::dir_size(base + "/sum") == 13);

	CHECK(uxcd::rm_rf(base));
	CHECK(!fs::exists(base));

	return test_report("test_fs");
}
