#pragma once

#include <cstdint>
#include <string>
#include <vector>

#include "smoke_api/api.hpp"

namespace smoke_api::cache {

using DLC = api::DLC;

std::vector<DLC> get_dlcs(uint32_t app_id);
bool save_dlcs(uint32_t app_id, const std::vector<DLC>& dlcs);

}
