#include "smoke_api/cache.hpp"

#include <spdlog/spdlog.h>

#include <fstream>
#include <nlohmann/json.hpp>

#include "platform/paths.hpp"

namespace smoke_api::cache {
nlohmann::json load_cache() {
  auto cache_path = paths::get_cache_path();
  if (!std::filesystem::exists(cache_path)) {
    return {};
  }

  try {
    std::ifstream f(cache_path);
    nlohmann::json j;
    f >> j;
    return j;
  } catch (const std::exception& e) {
    spdlog::error("Failed to load cache: {}", e.what());
    return {};
  }
}

bool save_cache(const nlohmann::json& j) {
  try {
    std::ofstream f(paths::get_cache_path());
    f << j.dump(2);
    return true;
  } catch (const std::exception& e) {
    spdlog::error("Failed to save cache: {}", e.what());
    return false;
  }
}

std::vector<DLC> get_dlcs(uint32_t app_id) {
  auto cache = load_cache();
  auto app_str = std::to_string(app_id);

  if (cache.contains("apps") && cache["apps"].contains(app_str)) {
    auto& app_data = cache["apps"][app_str];
    std::vector<DLC> result;
    for (auto& [id, name] : app_data["dlcs"].items()) {
      result.push_back({static_cast<uint32_t>(std::stoul(id)), name});
    }
    return result;
  }

  return {};
}

bool save_dlcs(uint32_t app_id, const std::vector<DLC>& dlcs) {
  auto cache = load_cache();
  auto app_str = std::to_string(app_id);

  cache["apps"][app_str]["dlcs"] = {};
  for (const auto& dlc : dlcs) {
    cache["apps"][app_str]["dlcs"][std::to_string(dlc.id)] = dlc.name;
  }

  return save_cache(cache);
}
}  // namespace smoke_api::cache
