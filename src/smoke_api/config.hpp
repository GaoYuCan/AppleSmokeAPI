#pragma once

#include <cstdint>
#include <map>
#include <string>
#include <vector>

namespace smoke_api::config {
enum class AppStatus { UNLOCKED, LOCKED, ORIGINAL };

struct Config {
  bool logging = false;
  bool log_steam_http = false;
  AppStatus default_app_status = AppStatus::UNLOCKED;
  std::map<std::string, AppStatus> override_app_status;
  std::map<std::string, AppStatus> override_dlc_status;
  bool auto_inject_inventory = true;
  std::vector<uint32_t> extra_inventory_items;
  std::map<std::string, std::map<std::string, std::string>> extra_dlcs;
};

Config& get();
}  // namespace smoke_api::config
