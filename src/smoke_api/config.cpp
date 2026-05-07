#include "smoke_api/config.hpp"

#include <spdlog/spdlog.h>

#include <fstream>
#include <nlohmann/json.hpp>

#include "platform/paths.hpp"

namespace smoke_api::config {
NLOHMANN_JSON_SERIALIZE_ENUM(AppStatus,
                             {{AppStatus::UNLOCKED, "unlocked"}, {AppStatus::LOCKED, "locked"}, {AppStatus::ORIGINAL, "original"}})

void from_json(const nlohmann::json& j, Config& c) {
  if (j.contains("logging"))
    j.at("logging").get_to(c.logging);
  if (j.contains("log_steam_http"))
    j.at("log_steam_http").get_to(c.log_steam_http);
  if (j.contains("default_app_status"))
    j.at("default_app_status").get_to(c.default_app_status);
  if (j.contains("override_app_status"))
    j.at("override_app_status").get_to(c.override_app_status);
  if (j.contains("override_dlc_status"))
    j.at("override_dlc_status").get_to(c.override_dlc_status);
  if (j.contains("auto_inject_inventory"))
    j.at("auto_inject_inventory").get_to(c.auto_inject_inventory);
  if (j.contains("extra_inventory_items"))
    j.at("extra_inventory_items").get_to(c.extra_inventory_items);
  if (j.contains("extra_dlcs"))
    j.at("extra_dlcs").get_to(c.extra_dlcs);
}

Config& get() {
  static Config instance;
  static bool loaded = false;
  if (!loaded) {
    auto config_path = paths::get_config_path();
    if (std::filesystem::exists(config_path)) {
      try {
        std::ifstream f(config_path);
        nlohmann::json j;
        f >> j;
        j.get_to(instance);
      } catch (const std::exception& e) {
        spdlog::error("Failed to parse config: {}", e.what());
      }
    }
    loaded = true;
  }
  return instance;
}
}  // namespace smoke_api::config
