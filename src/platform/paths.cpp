#include "platform/paths.hpp"

#include <dlfcn.h>
#include <mach-o/dyld.h>

#include <filesystem>

namespace smoke_api::paths {
std::filesystem::path get_self_dir() {
  Dl_info info;
  if (dladdr(reinterpret_cast<void*>(&get_self_dir), &info) && info.dli_fname) {
    return std::filesystem::path(info.dli_fname).parent_path();
  }
  return std::filesystem::current_path();
}

std::filesystem::path get_config_path() {
  return get_self_dir() / "SmokeAPI.config.json";
}

std::filesystem::path get_cache_path() {
  return get_self_dir() / "SmokeAPI.cache.json";
}

std::filesystem::path get_log_path() {
  return get_self_dir() / "SmokeAPI.log.log";
}
}  // namespace smoke_api::paths
