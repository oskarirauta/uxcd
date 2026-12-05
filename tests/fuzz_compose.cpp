// Deterministic fuzz run for the compose/docker-run import (src/compose.cpp).
//
// No libFuzzer needed: `make fuzz` runs the seed corpus plus a fixed-seed
// PRNG mutation loop (byte flips, truncations, splices, deep nesting) and
// fails loudly on any crash, hang (bounded input) or uncaught exception.
// The same entry also builds under libFuzzer for deeper runs:
//
//   clang++ -std=c++20 -fsanitize=fuzzer,address -DUXCD_FUZZ_LIBFUZZER ...
//
// Env: FUZZ_ITERS (default 5000), FUZZ_SEED (default 0xC0FFEE),
// FUZZ_CORPUS (default ./corpus).
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>

#include "compose.hpp"

// --- tiny deterministic PRNG (xorshift64*) ----------------------------------
static uint64_t g_rng = 0xC0FFEE;
static uint64_t rnd() {
	g_rng ^= g_rng >> 12;
	g_rng ^= g_rng << 25;
	g_rng ^= g_rng >> 27;
	return g_rng * 0x2545F4914F6CDD1DULL;
}
static size_t rnd_range(size_t n) { return n ? (size_t)(rnd() % n) : 0; }

// --- file helpers -------------------------------------------------------------
static std::string read_file(const std::string& path) {
	std::ifstream f(path, std::ios::binary);
	return std::string((std::istreambuf_iterator<char>(f)), std::istreambuf_iterator<char>());
}

static bool write_file(const std::string& path, const std::string& data) {
	std::ofstream f(path, std::ios::binary | std::ios::trunc);
	if ( !f )
		return false;
	f.write(data.data(), (std::streamsize)data.size());
	return (bool)f;
}

// --- one fuzzed input -----------------------------------------------------------
static int g_checked = 0;

static bool check_parse(const std::string& data, const std::string& tmp) {
	if ( data.size() > 65536 )
		return true;   // keep runs bounded; huge files are an OOM case, not a parse case
	if ( !write_file(tmp, data))
		return true;
	compose::Plan plan;
	std::string err;
	bool ok = compose::parse(tmp, "", plan, err);
	(void)ok;
	++g_checked;
	(void)compose::preview(plan);   // preview must not throw on any plan either
	return true;
}

static bool check_run(const std::vector<std::string>& args) {
	compose::Plan plan;
	std::string err;
	(void)compose::parse_run(args, "", plan, err);
	++g_checked;
	(void)compose::preview(plan);
	return true;
}

// --- mutations --------------------------------------------------------------------
static const char kAlphabet[] = " \t\n-:#'\"{}/.$_abcdefghijklmnopqrstuvwxyz0123456789";

static std::string mutate(const std::vector<std::string>& seeds) {
	std::string s = seeds[rnd_range(seeds.size())];
	size_t rounds = 1 + rnd_range(4);
	for ( size_t r = 0; r < rounds; ++r ) {
		switch ( rnd_range(6)) {
			case 0:   // byte flip
				if ( !s.empty())
					s[rnd_range(s.size())] = kAlphabet[rnd_range(sizeof kAlphabet - 1)];
				break;
			case 1:   // truncation (incl. empty)
				s.resize(rnd_range(s.size() + 1));
				break;
			case 2:   // insert random chunk
				s.insert(rnd_range(s.size() + 1), std::string(1 + rnd_range(16), kAlphabet[rnd_range(sizeof kAlphabet - 1)]));
				break;
			case 3: { // splice two seeds
				const std::string& o = seeds[rnd_range(seeds.size())];
				s.insert(rnd_range(s.size() + 1), o.substr(0, rnd_range(o.size() + 1)));
				break;
			}
			case 4: { // deep nesting line
				std::string line(2 + rnd_range(4000), ' ');
				line += "k: v\n";
				s += line;
				break;
			}
			default: { // duplicate a random line
				if ( !s.empty()) {
					size_t a = rnd_range(s.size()), b = rnd_range(s.size());
					if ( a > b ) { size_t t = a; a = b; b = t; }
					s += s.substr(a, b - a);
				}
				break;
			}
		}
		if ( s.size() > 65536 )
			s.resize(65536);
	}
	return s;
}

static std::vector<std::string> split_ws(const std::string& s) {
	std::vector<std::string> out;
	std::string cur;
	for ( char c : s ) {
		if ( c == ' ' || c == '\t' || c == '\n' ) {
			if ( !cur.empty()) { out.push_back(cur); cur.clear(); }
		} else cur += c;
	}
	if ( !cur.empty())
		out.push_back(cur);
	return out;
}

#ifdef UXCD_FUZZ_LIBFUZZER
// The parse API is path-based, so stage the bytes in a temp file first.
extern "C" int LLVMFuzzerTestOneInput(const uint8_t* data, size_t size) {
	static const char* tmp = "/tmp/uxcd-fuzz-input.yml";
	if ( size && size <= 1048576 ) {
		std::ofstream f(tmp, std::ios::binary | std::ios::trunc);
		if ( f )
			f.write((const char*)data, (std::streamsize)size);
		compose::Plan plan;
		std::string err;
		(void)compose::parse(tmp, "", plan, err);
		(void)compose::preview(plan);
	}
	return 0;
}
#endif

int main() {
	const char* iters_env = getenv("FUZZ_ITERS");
	const char* seed_env = getenv("FUZZ_SEED");
	const char* corpus_env = getenv("FUZZ_CORPUS");
	size_t iters = iters_env ? (size_t)strtoul(iters_env, nullptr, 0) : 5000;
	if ( seed_env )
		g_rng = strtoull(seed_env, nullptr, 0);
	std::string corpus = corpus_env ? corpus_env : "corpus";
	std::string tmp = "build/fuzz-input.yml";

	// 1. seed corpus: every file must parse-or-fail cleanly (no crash/throw)
	std::vector<std::string> seeds;
	const char* names[] = { "compose-basic.yml", "compose-build.yml", "compose-edge.yml",
	                        "compose-tab.yml", "compose-noservices.yml", "compose-empty.yml",
	                        "compose-comments.yml" };
	for ( const char* n : names ) {
		std::string data = read_file(corpus + "/" + n);
		seeds.push_back(data);
		try {
			check_parse(data, tmp);
		} catch ( const std::exception& e ) {
			std::printf("FUZZ FAIL: seed %s threw: %s\n", n, e.what());
			return 1;
		}
		// error-path seeds must fail with a message, not crash
		if (( std::string(n) == "compose-tab.yml" || std::string(n) == "compose-noservices.yml" ||
		      std::string(n) == "compose-empty.yml")) {
			compose::Plan p;
			std::string err;
			if ( compose::parse(corpus + "/" + n, "", p, err)) {
				std::printf("FUZZ FAIL: seed %s parsed but should not\n", n);
				return 1;
			}
		}
	}

	// 2. mutated file inputs
	for ( size_t i = 0; i < iters; ++i ) {
		std::string m = mutate(seeds);
		try {
			check_parse(m, tmp);
		} catch ( const std::exception& e ) {
			write_file("build/fuzz-crash.yml", m);
			std::printf("FUZZ FAIL: input %zu threw: %s (saved to build/fuzz-crash.yml)\n", i, e.what());
			return 1;
		}
	}

	// 3. mutated docker-run argv inputs
	std::vector<std::string> run_seed = split_ws("run --name web -v /srv/x:/data:ro -e K=V --cap-add NET_ADMIN -p 8080:80 --restart no --stop-timeout 25 nginx:alpine");
	for ( size_t i = 0; i < iters / 5; ++i ) {
		std::vector<std::string> args = run_seed;
		size_t ops = 1 + rnd_range(3);
		for ( size_t k = 0; k < ops; ++k ) {
			switch ( rnd_range(4)) {
				case 0:
					if ( !args.empty())
						args.erase(args.begin() + (ptrdiff_t)rnd_range(args.size()));
					break;
				case 1: {
					std::string t(1 + rnd_range(40), ' ');
					for ( char& c : t ) c = kAlphabet[rnd_range(sizeof kAlphabet - 1)];
					args.insert(args.begin() + (ptrdiff_t)rnd_range(args.size() + 1), t);
					break;
				}
				case 2:
					if ( !args.empty()) {
						std::string& t = args[rnd_range(args.size())];
						if ( !t.empty())
							t[rnd_range(t.size())] = kAlphabet[rnd_range(sizeof kAlphabet - 1)];
					}
					break;
				default:
					args.push_back(std::string(rnd_range(2000), 'x'));
					break;
			}
		}
		try {
			check_run(args);
		} catch ( const std::exception& e ) {
			std::printf("FUZZ FAIL: argv input %zu threw: %s\n", i, e.what());
			return 1;
		}
	}

	std::printf("fuzz_compose: %d inputs checked, no crash/throw (seed=%llu iters=%zu)\n",
	            g_checked, (unsigned long long)g_rng, iters);
	return 0;
}
