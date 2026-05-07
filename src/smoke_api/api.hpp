#pragma once

#include <cstdint>
#include <optional>
#include <string>
#include <vector>

namespace smoke_api::api {

struct DLC {
  uint32_t id;
  std::string name;
};

std::optional<std::vector<DLC>> FetchDlcsFromGitHub(uint32_t app_id);
std::optional<std::vector<DLC>> FetchDlcsFromSteam(uint32_t app_id);
std::vector<DLC> GetDlcsForApp(uint32_t app_id);

}  // namespace smoke_api::api
