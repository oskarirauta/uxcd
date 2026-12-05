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
// secrets. Loops short writes, fsyncs before close, and checks close() for a
// deferred write error. Returns false + err on failure.
bool write_secure(const std::string& path, const std::string& data, std::string& err);

// Durable atomic replace of `path`: write path+".tmp" (see write_secure),
// chmod it to `mode` (tightens a pre-existing tmp), rename over `path`, then
// fsync the parent directory, so a power loss can neither leave a half-written
// file nor lose the rename itself. Returns false + err on failure.
bool atomic_write(const std::string& path, const std::string& data, mode_t mode, std::string& err);

// fsync the directory holding `path`, making a just-done rename() durable.
// For custom rotations (e.g. the .bak dance in setconfig) that cannot use
// atomic_write() directly.
bool fsync_parent(const std::string& path, std::string& err);

}
