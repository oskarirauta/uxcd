#include "uxcd_units.hpp"
#include "uxcd_parse_num.hpp"

namespace uxcd {

std::string size_to_bytes(const std::string& s) {
	if ( s == "max" )
		return "max";
	unsigned long long v = 0;
	std::string::size_type i = 0;
	while ( i < s.size() && s[i] >= '0' && s[i] <= '9' ) { v = v * 10 + (unsigned long long)( s[i] - '0' ); i++; }
	if ( i == 0 )
		return "";
	std::string suf = s.substr(i);
	if      ( suf == "k" || suf == "K" ) v <<= 10;
	else if ( suf == "m" || suf == "M" ) v <<= 20;
	else if ( suf == "g" || suf == "G" ) v <<= 30;
	else if ( !suf.empty())
		return "";
	return std::to_string(v);
}

void parse_target(const std::string& target, std::string& host, int& port, std::string& path) {
	// host:port[/path]
	std::string t = target;
	size_t slash = t.find('/');
	if ( slash != std::string::npos ) { path = t.substr(slash); t = t.substr(0, slash); }
	size_t colon = t.rfind(':');
	if ( colon == std::string::npos ) {
		host = t;
		return;
	}
	host = t.substr(0, colon);
	int p = 0;
	if ( parse_int_strict(t.substr(colon + 1), p) && p >= 0 && p <= 65535 )
		port = p;
	// A malformed port leaves `port` unchanged (the caller's default stands)
	// instead of misreading it: atoi("80x") used to yield 80.
}

}
