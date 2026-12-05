// Host-runnable tests for the cron matcher (src/uxcd_cron.cpp): scheduling
// semantics pinned without the ubus/uloop daemon.
#include <ctime>

#include "test_helpers.hpp"
#include "uxcd_cron.hpp"

static struct tm tm_at(int min, int hour, int mday, int mon1, int wday) {
	struct tm t = {};
	t.tm_min = min;
	t.tm_hour = hour;
	t.tm_mday = mday;
	t.tm_mon = mon1 - 1;
	t.tm_wday = wday;
	return t;
}

int main() {
	// cron_field: wildcards, values, ranges, lists, steps
	CHECK(uxcd::cron_field("*", 0, 0, 59));
	CHECK(uxcd::cron_field("*", 59, 0, 59));
	CHECK(uxcd::cron_field("5", 5, 0, 59));
	CHECK(!uxcd::cron_field("5", 6, 0, 59));
	CHECK(uxcd::cron_field("1-5", 3, 0, 59));
	CHECK(!uxcd::cron_field("1-5", 6, 0, 59));
	CHECK(uxcd::cron_field("1,15,30", 15, 0, 59));
	CHECK(!uxcd::cron_field("1,15,30", 16, 0, 59));
	CHECK(uxcd::cron_field("*/15", 0, 0, 59));
	CHECK(uxcd::cron_field("*/15", 30, 0, 59));
	CHECK(!uxcd::cron_field("*/15", 31, 0, 59));
	CHECK(uxcd::cron_field("0-30/10", 20, 0, 59));
	CHECK(!uxcd::cron_field("0-30/10", 25, 0, 59));
	CHECK(!uxcd::cron_field("", 5, 0, 59));

	// cron_match: full 5-field expressions against fixed wall times
	struct tm t = tm_at(0, 3, 10, 6, 3);   // 03:00, June 10th, Wednesday
	CHECK(uxcd::cron_match("0 3 * * *", t));
	CHECK(!uxcd::cron_match("1 3 * * *", t));
	CHECK(!uxcd::cron_match("0 4 * * *", t));
	CHECK(uxcd::cron_match("0 3 10 6 *", t));
	CHECK(!uxcd::cron_match("0 3 11 6 *", t));

	// dom/dow quirk: when BOTH are restricted, either matching fires
	CHECK(uxcd::cron_match("0 0 1 * 0", tm_at(0, 0, 1, 6, 3)));   // 1st of month
	CHECK(uxcd::cron_match("0 0 1 * 0", tm_at(0, 0, 2, 6, 0)));   // a Sunday
	CHECK(!uxcd::cron_match("0 0 1 * 0", tm_at(0, 0, 2, 6, 3)));  // neither
	// dow 7 is Sunday too
	CHECK(uxcd::cron_match("0 0 * * 7", tm_at(0, 0, 2, 6, 0)));
	CHECK(!uxcd::cron_match("0 0 * * 7", tm_at(0, 0, 2, 6, 3)));
	// malformed: wrong arity never matches
	CHECK(!uxcd::cron_match("* * * *", t));
	CHECK(!uxcd::cron_match("", t));

	// Strict: a token that is not a number where one is required never
	// matches (fail closed). atoi() used to partially consume these.
	CHECK(!uxcd::cron_field("5x", 5, 0, 59));
	CHECK(!uxcd::cron_field("/15", 0, 0, 59));
	CHECK(!uxcd::cron_field("/15", 15, 0, 59));
	CHECK(!uxcd::cron_field("-5", 0, 0, 59));
	CHECK(!uxcd::cron_field("1-", 1, 0, 59));
	CHECK(!uxcd::cron_field("1-x", 1, 0, 59));
	CHECK(uxcd::cron_field("*/x", 5, 0, 59));   // garbage step falls back to 1
	CHECK(!uxcd::cron_match("5x * * * *", t));

	return test_report("test_cron");
}
