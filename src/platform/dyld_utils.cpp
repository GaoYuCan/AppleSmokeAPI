#include "platform/dyld_utils.hpp"

#include <dlfcn.h>
#include <mach-o/dyld.h>
#include <mach-o/loader.h>
#include <spdlog/spdlog.h>

#include <chrono>
#include <thread>

#include "platform/macho_lib.hpp"

namespace smoke_api::dyld {
void* wait_for_library(const std::string& lib_name, int timeout_ms) {
  auto start = std::chrono::steady_clock::now();

  while (true) {
    uint32_t count = _dyld_image_count();
    for (uint32_t i = 0; i < count; i++) {
      const char* name = _dyld_get_image_name(i);
      if (name && std::string(name).find(lib_name) != std::string::npos) {
        return const_cast<void*>(reinterpret_cast<const void*>(_dyld_get_image_header(i)));
      }
    }

    auto elapsed = std::chrono::steady_clock::now() - start;
    if (std::chrono::duration_cast<std::chrono::milliseconds>(elapsed).count() > timeout_ms) {
      return nullptr;
    }

    std::this_thread::sleep_for(std::chrono::milliseconds(100));
  }
}

void register_load_callback(const std::string& lib_name, std::function<void(void*)> callback) {
  static std::string target_lib = lib_name;
  static std::function<void(void*)> user_callback = callback;

  _dyld_register_func_for_add_image([](const struct mach_header* mh, intptr_t vmaddr_slide) {
    Dl_info info;
    if (dladdr(mh, &info) && info.dli_fname) {
      if (std::string(info.dli_fname).find(target_lib) != std::string::npos) {
        user_callback(const_cast<void*>(reinterpret_cast<const void*>(mh)));
      }
    }
  });
}
}  // namespace smoke_api::dyld
