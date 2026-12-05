#pragma once

#include <string>

#include "json.hpp"

// Registry validation + tolerant config accessors. /etc/uxc/<name>.json is
// hand-editable, so a wrong-typed field falls back to its default rather than
// throwing (to_bool()/to_number() throw on a mismatched JSON type, which
// would crash the daemon).
namespace uxcd {

// A registry name becomes a single path component (/etc/uxc/<name>.json, the
// shadow bundle dir, log files), so anything that could traverse or produce
// odd files is rejected: non-empty, <=128 chars, [A-Za-z0-9._-], no leading
// dot (blocks "." / ".." / hidden files; with no '/' allowed there is no
// traversal).
bool valid_name(const std::string& name);

bool json_bool(const JSON& o, const char* key, bool def);
double json_num(const JSON& o, const char* key, double def);

}
