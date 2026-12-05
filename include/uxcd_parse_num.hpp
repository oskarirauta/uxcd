#pragma once

#include <charconv>
#include <string>
#include <system_error>
#include <type_traits>

// Strict whole-string integer parsing for configuration/CLI input.
//
// Unlike atoi()/atoll(), these never partially consume: "12abc", "" and
// " 12" all fail instead of silently yielding 12 or 0. A wrong-typed value
// is rejected by the caller (config default, a warning, an error) rather
// than misread as a neighbouring number.
namespace uxcd {

template <typename T>
bool parse_num_strict(const std::string& s, T& out) {
	static_assert(std::is_integral<T>::value, "parse_num_strict is for integer types only");
	if ( s.empty())
		return false;
	const char* b = s.data();
	const char* e = b + s.size();
	auto r = std::from_chars(b, e, out);
	return r.ec == std::errc() && r.ptr == e;
}

inline bool parse_int_strict(const std::string& s, int& out) {
	return parse_num_strict(s, out);
}

}
