#include "uxcd_validate.hpp"

namespace uxcd {

bool valid_name(const std::string& name) {
	if ( name.empty() || name.size() > 128 || name[0] == '.' )
		return false;
	for ( char c : name ) {
		bool ok = ( c >= 'a' && c <= 'z' ) || ( c >= 'A' && c <= 'Z' ) ||
		          ( c >= '0' && c <= '9' ) || c == '_' || c == '-' || c == '.';
		if ( !ok )
			return false;
	}
	return true;
}

bool json_bool(const JSON& o, const char* key, bool def) {
	if ( !o.contains(key))
		return def;
	JSON v = o[key];
	return v.type() == JSON::TYPE::BOOL ? v.to_bool() : def;
}

double json_num(const JSON& o, const char* key, double def) {
	if ( !o.contains(key))
		return def;
	JSON v = o[key];
	// NB: to_number() is long long, so FLOAT must go through to_float() -
	// otherwise 1.5 reads back truncated as 1.
	if ( v.type() == JSON::TYPE::FLOAT )
		return (double)v.to_float();
	return v.type() == JSON::TYPE::INT ? (double)v.to_number() : def;
}

}
