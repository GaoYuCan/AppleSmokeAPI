#pragma once

#include <filesystem>
#include <optional>
#include <string>

namespace smoke_api::paths {
std::filesystem::path get_self_dir();
std::filesystem::path get_config_path();
std::filesystem::path get_cache_path();
std::filesystem::path get_log_path();
}  // namespace smoke_api::paths
