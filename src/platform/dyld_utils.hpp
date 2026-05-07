#pragma once

#include <functional>
#include <string>

namespace smoke_api::dyld {
void* wait_for_library(const std::string& lib_name, int timeout_ms = 30000);
void register_load_callback(const std::string& lib_name, std::function<void(void*)> callback);
}  // namespace smoke_api::dyld
