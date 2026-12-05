#include "uxcd_cron.hpp"
#include "uxcd_parse_num.hpp"

#include <vector>

namespace uxcd {

bool cron_field(const std::string& spec, int value, int lo, int hi) {
	size_t start = 0;
	while ( start < spec.size()) {
		size_t comma = spec.find(',', start);
		std::string tok = spec.substr(start, comma == std::string::npos ? std::string::npos : comma - start);
		start = ( comma == std::string::npos ) ? spec.size() : comma + 1;
		if ( tok.empty())
			continue;
		int step = 1;
		size_t slash = tok.find('/');
		if ( slash != std::string::npos ) {
			if ( !parse_int_strict(tok.substr(slash + 1), step) || step < 1 )
				step = 1;
			tok.erase(slash);
		}
		int a, b;
		if ( tok == "*" ) { a = lo; b = hi; }
		else {
			size_t dash = tok.find('-');
			std::string as = ( dash == std::string::npos ) ? tok : tok.substr(0, dash);
			std::string bs = ( dash == std::string::npos ) ? tok : tok.substr(dash + 1);
			if ( !parse_int_strict(as, a))
				continue;                    // not a number where one is required: never match
			if ( dash == std::string::npos )
				b = a;
			else if ( !parse_int_strict(bs, b))
				continue;
		}
		if ( value < a || value > b )
			continue;
		if (( value - a ) % step == 0 )
			return true;
	}
	return false;
}

// Match a 5-field cron ("min hour dom mon dow") against local time `t`. dow 0
// and 7 are both Sunday. Standard quirk: when BOTH dom and dow are restricted
// the rule fires if EITHER matches.
bool cron_match(const std::string& cron, const struct tm& t) {
	std::vector<std::string> f;
	size_t p = 0;
	while ( p < cron.size()) {
		while ( p < cron.size() && cron[p] == ' ' )
			p++;
		if ( p >= cron.size())
			break;
		size_t q = cron.find(' ', p);
		f.push_back(cron.substr(p, q == std::string::npos ? std::string::npos : q - p));
		p = ( q == std::string::npos ) ? cron.size() : q;
	}
	if ( f.size() != 5 )
		return false;
	if ( !cron_field(f[0], t.tm_min,     0, 59))
		return false;
	if ( !cron_field(f[1], t.tm_hour,    0, 23))
		return false;
	if ( !cron_field(f[3], t.tm_mon + 1, 1, 12))
		return false;
	bool dom_m = cron_field(f[2], t.tm_mday, 1, 31);
	bool dow_m = cron_field(f[4], t.tm_wday, 0, 7) || ( t.tm_wday == 0 && cron_field(f[4], 7, 0, 7));
	if ( f[2] != "*" && f[4] != "*" )
		return dom_m || dow_m;
	return dom_m && dow_m;
}

}
