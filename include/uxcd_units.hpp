#pragma once

#include <string>

// Small unit/target string helpers shared by the daemon and the import path.
namespace uxcd {

// "<number>[kKmMgG]" (or "max") -> bytes as a string, "" when invalid.
// "10M" -> "10485760", "max" -> "max", "10x"/"" -> "".
std::string size_to_bytes(const std::string& s);

// Split a healthcheck target "host:port[/path]". A missing or malformed port
// (non-numeric, out of 0..65535) leaves `port` unchanged rather than
// misreading it the way atoi() did ("80x" -> 80).
void parse_target(const std::string& target, std::string& host, int& port, std::string& path);

}
