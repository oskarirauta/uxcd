#pragma once

#include <ctime>
#include <string>

// Cron matching for scheduled container actions and the daemon-wide update
// check: 5-field cron ("min hour dom mon dow"). Extracted from container.cpp
// so the host test suite can pin the semantics without the ubus/uloop daemon.
namespace uxcd {

// True when `value` matches one comma-separated field (`*`, `a`, `a-b`,
// `*/step`, `a-b/step`), clamped to [lo, hi]. A token that is not a number
// where one is required never matches (fail closed: a typo fires nothing
// instead of firing at the wrong time).
bool cron_field(const std::string& spec, int value, int lo, int hi);

// True when all five fields match local time `t`. dow 0 and 7 are both
// Sunday. When BOTH dom and dow are restricted, either matching fires
// (standard cron quirk).
bool cron_match(const std::string& cron, const struct tm& t);

}
