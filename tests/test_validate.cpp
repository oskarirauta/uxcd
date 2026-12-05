// Host-runnable tests for registry validation + tolerant config accessors
// (src/uxcd_validate.cpp).
#include <string>

#include "test_helpers.hpp"
#include "uxcd_validate.hpp"

int main() {
	// valid_name: single path-component rules
	CHECK(uxcd::valid_name("web"));
	CHECK(uxcd::valid_name("my-app_2.0"));
	CHECK(uxcd::valid_name("a"));
	CHECK(!uxcd::valid_name(""));
	CHECK(!uxcd::valid_name(".hidden"));
	CHECK(!uxcd::valid_name("."));
	CHECK(!uxcd::valid_name(".."));
	CHECK(!uxcd::valid_name("a/b"));        // traversal
	CHECK(!uxcd::valid_name("a b"));        // whitespace
	CHECK(!uxcd::valid_name("semi;colon"));
	CHECK(uxcd::valid_name(std::string(128, 'x')));
	CHECK(!uxcd::valid_name(std::string(129, 'x')));

	// json_bool/json_num: wrong-typed fields fall back, never throw
	JSON o = JSON::Object();
	o["flag"] = JSON(true);
	o["num"] = JSON(42);
	o["flt"] = JSON(1.5);
	o["str"] = JSON("yes");
	CHECK(uxcd::json_bool(o, "flag", false));
	CHECK(!uxcd::json_bool(o, "missing", false));
	CHECK(uxcd::json_bool(o, "missing", true));
	CHECK(uxcd::json_bool(o, "str", true));     // wrong type -> the default
	CHECK(!uxcd::json_bool(o, "str", false));
	CHECK(uxcd::json_num(o, "num", 0) == 42);
	// Known wart, pinned: to_number() truncates FLOAT, so 1.5 reads back as 1.
	// The hardening follow-up returns the real 1.5 via to_float().
	CHECK(uxcd::json_num(o, "flt", 0) == 1);
	CHECK(uxcd::json_num(o, "missing", 7) == 7);
	CHECK(uxcd::json_num(o, "str", 7) == 7);    // string is not a number
	CHECK(uxcd::json_num(o, "flag", 7) == 7);   // bool is not a number

	return test_report("test_validate");
}
