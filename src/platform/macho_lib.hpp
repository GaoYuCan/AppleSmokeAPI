#pragma once

#include <cstdint>
#include <filesystem>
#include <functional>
#include <optional>
#include <string>
#include <vector>

namespace smoke_api::platform {
struct section_t {
  void* start;
  void* end;
  uint32_t size;
};

void* load_library(const std::filesystem::path& path);
void* get_symbol(void* handle, const char* name);
std::optional<section_t> get_section(void* handle, const std::string& segment, const std::string& section);
std::optional<void*> get_base_address(void* handle);
std::string find_steamclient_versions(void* handle);
void wait_for_library(const std::string& name, std::function<void(void*)> callback);
}  // namespace smoke_api::platform
