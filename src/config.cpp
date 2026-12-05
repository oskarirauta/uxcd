#include <cstdlib>

#include "uci.hpp"
#include "config.hpp"
#include "uxcd_parse_num.hpp"

namespace uxcd {

Settings settings;

void load_config(const std::string& path) {

	try {

		UCI::PACKAGE pkg(path);

		if ( !pkg.contains("uxcd") || !pkg["uxcd"].contains("main"))
			return;

		UCI::SECTION& s = pkg["uxcd"]["main"];

		auto num = [&](const char* k, int def) -> int {
			if ( !s.contains(k)) return def;
			std::string v = s[k].to_string();
			int n;
			// Strict: "60s" no longer reads as 60 - a typo keeps the default.
			return ( !v.empty() && parse_int_strict(v, n)) ? n : def;
		};
		auto flag = [&](const char* k, bool def) -> bool {
			if ( !s.contains(k)) return def;
			std::string v = s[k].to_string();
			return v == "1" || v == "true" || v == "yes" || v == "on";
		};

		if ( s.contains("socket") && !s["socket"].to_string().empty())
			settings.socket = s["socket"].to_string();
		if ( s.contains("bundle_dir") && !s["bundle_dir"].to_string().empty())
			settings.bundle_dir = s["bundle_dir"].to_string();
		if ( s.contains("cache_dir") && !s["cache_dir"].to_string().empty())
			settings.cache_dir = s["cache_dir"].to_string();

		settings.log_lines       = num("log_lines",       settings.log_lines);
		settings.log_size        = num("log_size",        settings.log_size);
		settings.restart_delay   = num("restart_delay",   settings.restart_delay);
		settings.restart_max_delay = num("restart_max_delay", settings.restart_max_delay);
		settings.max_restarts    = num("max_restarts",    settings.max_restarts);
		settings.stop_timeout    = num("stop_timeout",    settings.stop_timeout);
		settings.infra_watch   = num("infra_watch",   settings.infra_watch);
		settings.probe_timeout = num("probe_timeout", settings.probe_timeout);
		settings.start_timeout = num("start_timeout", settings.start_timeout);
		settings.safe_update   = flag("safe_update",  settings.safe_update);
		settings.safe_update_window = num("safe_update_window", settings.safe_update_window);
		if ( s.contains("update_check_cron"))
			settings.update_check_cron = s["update_check_cron"].to_string();
		if ( s.contains("notify_hook"))
			settings.notify_hook = s["notify_hook"].to_string();
		settings.notify_debounce = num("notify_debounce", settings.notify_debounce);
		settings.heartbeat       = num("heartbeat",       settings.heartbeat);
		settings.disk_min        = num("disk_min",        settings.disk_min);
		settings.console_enabled = flag("console_enabled", settings.console_enabled);
		settings.debug         = flag("debug",        settings.debug);

	} catch ( ... ) {
		// no config file or a parse error: keep the built-in defaults
	}
}

}
