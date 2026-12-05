#pragma once

// Minimal test harness: no external framework (nothing to install on the
// OpenWrt build host or in CI). Each test_*.cpp has its own main(), counts
// CHECK()s and returns nonzero on any failure so `make test` fails loudly.
#include <cstdio>

static int g_pass = 0;
static int g_fail = 0;

#define CHECK(cond) do { \
		if ( cond ) { ++g_pass; } \
		else { ++g_fail; std::printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond); } \
	} while (0)

inline int test_report(const char* name) {
	std::printf("%s: %d passed, %d failed\n", name, g_pass, g_fail);
	return g_fail ? 1 : 0;
}
