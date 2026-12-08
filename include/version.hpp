#pragma once

// Shared package version for uxcd and its companion tools (uxexec, ...).
// Bump this single definition; everything built from this package reports it,
// so the binaries in one OpenWrt package never disagree on their version.
//
// 2.0.0: v2 - settings editor, caps/seccomp, pull/build jobs, image prune,
// Prometheus metrics, container env inheritance. Bump on each release.
// 3.0.0: v3 - image provenance + update detection + health-gated safe-upgrade,
// private registries, scheduling, netns IPv6, multi-stage builds, the
// self-describing ubus-api contract, LuCI polish, and a pre-release
// robustness/security audit pass.
// 3.1.0: dev containers (--dev: idle cntrinit init + writable persistent
// overlay), version jumps (upgrade --image, CLI/ubus/LuCI), and safe-update
// fixes proven against a live Frigate 0.18 upgrade (start_period-aware
// window, provenance-restoring rollback, shadow-merge mount dedup).
// 3.6.5: maintainability + robustness pass - host-runnable unit tests
// (compose golden files, cron, validation, fs helpers) with a CI gate,
// container.cpp split into fs/cron/validate/units modules, strict number
// parsing (no more atoi partial reads), one shared mkdir_p, a json_num
// float-truncation fix, durable atomic registry/auth writes (fsync +
// parent-dir sync), and a deterministic compose fuzz harness + seed corpus.
// 3.2.0: cancel-safe pulls + truthful rollback (provenance swaps with the
// bundle), upgrade locking, new-version tag detection with one-click jumps,
// per-container notes/links, swap_max + oom_score_adj, live-bind device
// directories (USB/PCIe Coral), and the "New container" wizard (a generated
// Dockerfile recipe) unifying all four creation paths in LuCI.
// 3.3.0: profiles that configure the whole container (capabilities added not
// replaced, a _registry half seeding devices/volumes/shm/healthcheck, optional
// mounts, seeded config files) with `uxc profiles` and a self-explaining LuCI
// picker; pulls that measure the image against free space and refuse or abort
// before filling a filesystem; --out defaulting to the configured bundle_dir.
// 3.3.1: `uxc doctor` / LuCI "Check" - a read-only pre-flight of the merged OCI
// spec (missing binds, duplicate mounts, narrowed caps, devices, netns, disk);
// profiles declare the images they are for and get suggested/preselected; and
// resources memory/pids/cpu limits are written to the cgroup, because ujail
// never applied linux.resources at all.
// 3.3.2: fix the disk guard refusing every pull when the blob cache directory
// does not exist yet (it lives in /tmp, so this hit after every reboot):
// unmeasurable now means unknown, not full. Removing a container also drops
// its .json.bak.
// 3.3.3: bind the container's own cgroup read-only at /sys/fs/cgroup, so what
// runs inside can read the limits set for it (Frigate's nginx was sizing its
// worker pool from the whole host because the directory was empty).
// 3.3.4: name a depends_on cycle instead of sitting in it - the members used to
// wait on each other for the whole start_timeout and then fail-open silently;
// now the loop is logged, broken immediately, and reported by `uxc doctor`
// (which also flags a dependency that does not exist or names itself).
// 3.5.0: recipes - a profile carrying a _source block deploys itself, so one
// step (`uxc deploy caddy`, ubus deploy, LuCI Recipes) pulls or builds the
// image, creates its host directories with the ownership the service expects,
// seeds its config files and registers its volumes + healthcheck; idempotent,
// so it is the redeploy tool after a flash too. Underneath it, build
// provenance: a Dockerfile-built container records its base ref + digest and
// its Dockerfile + sha256, so check_updates follows the BASE (or a recipe
// edited on the box) and reports a rebuild, and `uxc upgrade` re-BUILDS through
// the same health gate and .prev rollback - a built rootfs can no longer be
// replaced by a pull of the stock image, which used to discard its compiled
// extensions silently. Ships the caddy, php-fpm and cron recipes.
// 3.5.1: LuCI folds recipes into New container as a Recipes tab instead of a
// separate page, with the same bundle directory override as Pull image and
// Build Dockerfile; the starter wizard also gets a bundle directory field and
// generated Dockerfile writes create their parent path first. A LuCI cache/skew
// fallback calls list_recipes/deploy directly if the shared helper is old. The
// bundled docker2uxc records recipe/Dockerfile rebuilds as upgrades and runs
// Dockerfile RUN steps with the base image ENV, fixing official-image helpers
// and variables such as php's PATH and PHPIZE_DEPS.
// 3.6.0: publish a port from an isolated container - `ports` in the registry
// entry ([bind_ip:]host_port:container_port[/proto]) keeps a `tcpredir` child for
// the container's lifetime, so one service stays reachable from the LAN and
// LuCI's web link works, without opening the container up or writing a firewall
// rule. It is a userspace proxy: the container sees the forwarder as the client,
// documented with the fw4 redirect as the alternative; the administrator's own
// /etc/config/tcpredir is never touched, and a forwarder orphaned by a daemon
// restart is re-adopted rather than duplicated. Also: a bare entrypoint is
// resolved against the image's PATH (every official php/python/node/ruby image
// failed to execve its entrypoint without it), tcp/http health probes run inside
// the container's netns instead of the host's (an infra-netns container was
// measured against the router's own port and reported unhealthy while serving),
// the browser console no longer dies on a 60s timer or closes an unrelated
// dialog, netns addresses are cached instead of forking `ip` twice per info
// call, and four more recipes: mosquitto, valkey, postgres, mariadb.
// 3.6.1: a published port is now supervised rather than assumed - a forwarder
// that dies (killed by hand, or it loses its bind) is restarted, up to five
// consecutive attempts, after which uxcd gives up loudly instead of reporting a
// port as published while nothing listens on it. `list` reports `ports` and
// `ports_published`/`ports_error` alongside `info`, so a view of everything
// forwarded on the box costs one call per daemon instead of an `info` round trip
// per container; luci-app-tcpredir uses this to show the administrator's own
// redirects and the containers' published ports side by side, each labelled with
// where it came from. Built as C++20, with the submodule updates that need it.
// The Prometheus scrape endpoint moves out of the uxcd package into its own
// `uxcd-metrics`: /cgi-bin is not behind the LuCI login, so a router that never
// scrapes need not carry an endpoint at all. It is selected by default when
// uxcd is, so image builds are unaffected, but an existing install upgrading
// from 3.6.0 or earlier must install it once by hand to keep /cgi-bin/uxcd-
// metrics. `uxc metrics` and the `metrics` ubus method are generated inside the
// daemon and are unaffected either way.
// 3.6.2: Debian-based container builds via LuCI no longer fail during apt
// package installation. The chroot environment used for Dockerfile RUN steps
// now bind-mounts /dev/pts recursively and ensures /dev/null exists before
// executing commands, which apt/dpkg require to function correctly.
// 3.6.6: CPU load reporting fixes - the percentage was always of one core, so
// a multithreaded container (e.g. Frigate) legitimately reads over 100%; the
// LuCI column is now labelled "CPU %" with a tooltip saying so, the sampling
// clock is monotonic (a wall-clock step no longer bends the window), a too-soon
// resample reports unknown instead of redisplaying a stale figure (and no
// longer duplicates the point into the sparkline), and the resource healthcheck
// divides by the measured cycle length instead of the configured interval, so a
// late tick on a loaded box no longer over-reports.
#define UXCD_VERSION "3.6.6"
