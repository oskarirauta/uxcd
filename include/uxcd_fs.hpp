#pragma once

#include <string>
#include <sys/types.h> // mode_t

// Filesystem helpers shared by the daemon (container.cpp, main.cpp) and the
// `uxc` CLI: previously three hand-rolled copies of the mkdir -p loop with
// ignored errors. One implementation, and every failure is reported.
namespace uxcd {

// mkdir -p: create every component of `path` with `mode` (the umask applies,
// exactly as with mkdir(2)); components that already exist are fine. Returns
// false + err on any real error (permission, a file blocking the path, ...).
bool mkdir_p(const std::string& path, mode_t mode, std::string* err = nullptr);

// Recursive apparent size of a file or directory tree (lstat: never follows
// symlinks). Missing/unreadable paths count as 0.
unsigned long long dir_size(const std::string& path);

// Recursive delete. Only ever called with derived paths (the blob cache, a
// <bundle>.prev, a stale shadow dir) - never arbitrary input; as a guard it
// still refuses "" and "/".
bool rm_rf(const std::string& path);

// Write `data` to `path`, created mode 0600 from the start (no world-readable
// window before a chmod) - the registry + shadow configs may hold env
// secrets. Returns false + err on failure.
bool write_secure(const std::string& path, const std::string& data, std::string& err);

}
