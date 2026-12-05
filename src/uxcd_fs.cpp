#include "uxcd_fs.hpp"

#include <cerrno>
#include <cstring>
#include <filesystem>
#include <system_error>

#include <dirent.h>
#include <fcntl.h>
#include <sys/stat.h>
#include <unistd.h>

namespace uxcd {

bool mkdir_p(const std::string& path, mode_t mode, std::string* err) {
	auto fail = [&](const std::string& what) {
		if ( err )
			*err = what + ": " + strerror(errno);
		return false;
	};
	if ( path.empty()) {
		if ( err )
			*err = "mkdir: empty path";
		return false;
	}
	std::string acc;
	acc.reserve(path.size());
	for ( std::string::size_type i = 0; i < path.size(); ++i ) {
		char c = path[i];
		if ( c == '/' ) {
			if ( !acc.empty() && acc != "/" ) {
				if ( ::mkdir(acc.c_str(), mode) != 0 && errno != EEXIST )
					return fail("mkdir " + acc);
			}
			if ( acc.empty() || acc.back() != '/' )
				acc += '/';
			continue;
		}
		acc += c;
	}
	if ( !acc.empty() && acc != "/" ) {
		if ( ::mkdir(acc.c_str(), mode) != 0 && errno != EEXIST )
			return fail("mkdir " + acc);
	}
	return true;
}

unsigned long long dir_size(const std::string& path) {
	std::error_code ec;
	std::filesystem::file_status st = std::filesystem::symlink_status(path, ec);
	if ( ec )
		return 0;
	if ( std::filesystem::is_symlink(st)) {
		// lstat semantics: a symlink counts as its own path length, never followed
		std::filesystem::path tgt = std::filesystem::read_symlink(path, ec);
		return ec ? 0 : (unsigned long long)tgt.string().size();
	}
	if ( !std::filesystem::is_directory(st))
		return std::filesystem::is_regular_file(st) ? (unsigned long long)std::filesystem::file_size(path, ec) : 0;
	unsigned long long total = 0;
	std::filesystem::recursive_directory_iterator it(path,
		std::filesystem::directory_options::skip_permission_denied, ec);
	std::filesystem::recursive_directory_iterator end;
	if ( ec )
		return 0;
	for ( ; it != end; it.increment(ec)) {
		if ( ec )
			break;
		std::error_code e2;
		if ( it -> is_symlink(e2)) {
			// lstat semantics per entry: count the link itself, never follow
			if ( e2 )
				continue;
			std::filesystem::path tgt = std::filesystem::read_symlink(it -> path(), e2);
			if ( !e2 )
				total += (unsigned long long)tgt.string().size();
		} else if ( it -> is_regular_file(e2)) {
			if ( e2 )
				continue;
			unsigned long long sz = (unsigned long long)it -> file_size(e2);
			if ( !e2 )
				total += sz;
		}
	}
	return total;
}

bool rm_rf(const std::string& path) {
	if ( path.empty() || path == "/" )
		return false;
	std::error_code ec;
	std::filesystem::remove_all(path, ec);
	return !ec;
}

bool write_secure(const std::string& path, const std::string& data, std::string& err) {
	int fd = open(path.c_str(), O_WRONLY | O_CREAT | O_TRUNC | O_CLOEXEC, 0600);
	if ( fd < 0 ) { err = "cannot write " + path + ": " + strerror(errno); return false; }
	bool ok = ( write(fd, data.data(), data.size()) == (ssize_t)data.size());
	close(fd);
	if ( !ok ) { err = "write failed for " + path; return false; }
	return true;
}

}
