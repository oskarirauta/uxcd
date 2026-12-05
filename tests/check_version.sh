#!/bin/sh
# The OpenWrt recipe pins its own PKG_VERSION; it must match the single source
# of truth in include/version.hpp, or the binaries disagree with the package.
# Called by `make test`.
v_h=$(sed -n 's/^#define UXCD_VERSION "\(.*\)"/\1/p' ../include/version.hpp)
v_mk=$(sed -n 's/^PKG_VERSION:=\(.*\)/\1/p' ../openwrt/Makefile | tr -d ' ')
if [ -z "$v_h" ] || [ -z "$v_mk" ]; then
	echo "check_version: could not parse versions"
	exit 1
fi
if [ "$v_h" = "$v_mk" ]; then
	echo "check_version: version.hpp ($v_h) == openwrt/Makefile ($v_mk)"
	exit 0
fi
echo "check_version: MISMATCH version.hpp ($v_h) vs openwrt/Makefile ($v_mk)"
exit 1
