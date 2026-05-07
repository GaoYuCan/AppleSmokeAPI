#include "smoke_api/api.hpp"

#include <cpr/cpr.h>
#include <spdlog/spdlog.h>

#include <nlohmann/json.hpp>
#include <regex>
#include <set>

#include "platform/paths.hpp"
#include "smoke_api/cache.hpp"
#include "smoke_api/config.hpp"

namespace smoke_api::api {

namespace {

bool ShouldIncludeDlc(uint32_t dlc_id) {
  return dlc_id != 0;
}

std::vector<std::filesystem::path> GetLocalDlcRoots() {
  std::vector<std::filesystem::path> roots;

  auto self_dir = paths::get_self_dir();
  auto root = self_dir;
  for (int i = 0; i < 4; ++i) {
    root = root.parent_path();
  }
  roots.push_back(root / "game" / "dlc");

  roots.push_back(std::filesystem::current_path() / "game" / "dlc");
  roots.push_back(std::filesystem::current_path() / "dlc");

  return roots;
}

std::optional<DLC> ParseLocalDlcFile(const std::filesystem::path& path) {
  try {
    std::ifstream f(path);
    if (!f.is_open()) {
      return std::nullopt;
    }

    static const std::regex kNameRegex(R"dlc(name\s*=\s*"([^"]+)")dlc");
    static const std::regex kSteamIdRegex(R"dlc(steam_id\s*=\s*"?(\d+)"?)dlc");

    std::string line;
    std::string name;
    uint32_t steam_id = 0;

    while (std::getline(f, line)) {
      std::smatch match;
      if (name.empty() && std::regex_search(line, match, kNameRegex)) {
        name = match[1].str();
      }
      if (steam_id == 0 && std::regex_search(line, match, kSteamIdRegex)) {
        steam_id = static_cast<uint32_t>(std::stoul(match[1].str()));
      }
    }

    if (steam_id == 0 || name.empty()) {
      return std::nullopt;
    }

    return DLC{steam_id, name};
  } catch (const std::exception& e) {
    spdlog::warn("Failed to parse local DLC file {}: {}", path.string(), e.what());
    return std::nullopt;
  }
}

std::vector<DLC> FetchDlcsFromLocalInstall() {
  std::vector<DLC> result;
  std::set<uint32_t> seen;

  for (const auto& root : GetLocalDlcRoots()) {
    if (!std::filesystem::exists(root) || !std::filesystem::is_directory(root)) {
      continue;
    }

    for (const auto& entry : std::filesystem::directory_iterator(root)) {
      if (!entry.is_directory()) {
        continue;
      }

      for (const auto& child : std::filesystem::directory_iterator(entry.path())) {
        if (!child.is_regular_file() || child.path().extension() != ".dlc") {
          continue;
        }

        auto dlc = ParseLocalDlcFile(child.path());
        if (dlc && ShouldIncludeDlc(dlc->id) && seen.insert(dlc->id).second) {
          result.push_back(*dlc);
        }
      }
    }

    if (!result.empty()) {
      break;
    }
  }

  return result;
}

}  // namespace

std::optional<std::vector<DLC>> FetchDlcsFromGitHub(uint32_t app_id) {
  try {
    constexpr auto kUrl = "https://raw.githubusercontent.com/acidicoala/public-entitlements/main/steam/v2/dlc.json";

    cpr::Response response = cpr::Get(cpr::Url{kUrl});
    if (response.status_code != 200) {
      spdlog::warn("GitHub DLC fetch failed: HTTP {}", response.status_code);
      return std::nullopt;
    }

    auto json = nlohmann::json::parse(response.text);
    auto app_str = std::to_string(app_id);

    if (!json.contains(app_str) || !json[app_str].contains("dlcs")) {
      return std::nullopt;
    }

    std::vector<DLC> result;
    for (const auto& [id, name] : json[app_str]["dlcs"].items()) {
      result.push_back({static_cast<uint32_t>(std::stoul(id)), name});
    }

    return result;
  } catch (const std::exception& e) {
    spdlog::error("GitHub DLC fetch error: {}", e.what());
    return std::nullopt;
  }
}

std::optional<std::vector<DLC>> FetchDlcsFromSteam(uint32_t app_id) {
  try {
    auto url = std::format("https://store.steampowered.com/dlc/{}/ajaxgetdlclist", app_id);
    cpr::Response response = cpr::Get(cpr::Url{url});

    if (response.status_code != 200) {
      spdlog::warn("Steam DLC fetch failed: HTTP {}", response.status_code);
      return std::nullopt;
    }

    auto json = nlohmann::json::parse(response.text);
    if (json.value("success", 0) != 1) {
      spdlog::warn("Steam API returned success != 1");
      return std::nullopt;
    }

    std::vector<DLC> result;
    for (const auto& item : json["dlcs"]) {
      result.push_back({item.value("id", 0u), item.value("name", std::string{})});
    }

    return result;
  } catch (const std::exception& e) {
    spdlog::error("Steam DLC fetch error: {}", e.what());
    return std::nullopt;
  }
}

std::vector<DLC> GetDlcsForApp(uint32_t app_id) {
  std::vector<DLC> all_dlcs;
  std::set<uint32_t> seen;

  auto local_dlcs = FetchDlcsFromLocalInstall();
  for (const auto& dlc : local_dlcs) {
    if (ShouldIncludeDlc(dlc.id) && seen.insert(dlc.id).second) {
      all_dlcs.push_back(dlc);
    }
  }

  auto& cfg = config::get();
  auto app_str = std::to_string(app_id);
  if (cfg.extra_dlcs.contains(app_str)) {
    for (const auto& [id, name] : cfg.extra_dlcs[app_str]) {
      uint32_t dlc_id = static_cast<uint32_t>(std::stoul(id));
      if (ShouldIncludeDlc(dlc_id) && seen.insert(dlc_id).second) {
        all_dlcs.push_back({dlc_id, name});
      }
    }
  }

  auto github_dlcs = FetchDlcsFromGitHub(app_id);
  if (github_dlcs) {
    for (const auto& dlc : *github_dlcs) {
      if (ShouldIncludeDlc(dlc.id) && seen.insert(dlc.id).second) {
        all_dlcs.push_back(dlc);
      }
    }
  }

  auto steam_dlcs = FetchDlcsFromSteam(app_id);
  if (steam_dlcs) {
    for (const auto& dlc : *steam_dlcs) {
      if (ShouldIncludeDlc(dlc.id) && seen.insert(dlc.id).second) {
        all_dlcs.push_back(dlc);
      }
    }
  }

  auto cached = cache::get_dlcs(app_id);
  for (const auto& dlc : cached) {
    if (ShouldIncludeDlc(dlc.id) && seen.insert(dlc.id).second) {
      all_dlcs.push_back(dlc);
    }
  }

  if (!all_dlcs.empty()) {
    cache::save_dlcs(app_id, all_dlcs);
  }

  return all_dlcs;
}

}  // namespace smoke_api::api
