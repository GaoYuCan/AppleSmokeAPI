#include "platform/macho_lib.hpp"

#include <dlfcn.h>
#include <mach-o/dyld.h>
#include <spdlog/spdlog.h>

#include <LIEF/LIEF.hpp>

#include "platform/paths.hpp"

namespace smoke_api::platform {
void* load_library(const std::filesystem::path& path) {
  auto path_str = path.string();
  void* handle = dlopen(path_str.c_str(), RTLD_NOW | RTLD_LOCAL);
  if (!handle) {
    spdlog::error("dlopen failed: {}", dlerror());
  }
  return handle;
}

void* get_symbol(void* handle, const char* name) {
  return dlsym(handle, name);
}

std::optional<section_t> get_section(void* handle, const std::string& segment, const std::string& section) {
  Dl_info info;
  if (!dladdr(handle, &info) || !info.dli_fname) {
    return std::nullopt;
  }

  auto fat_binary = LIEF::MachO::Parser::parse(info.dli_fname);
  if (!fat_binary || fat_binary->empty()) {
    return std::nullopt;
  }

  const auto* binary = fat_binary->at(0);

  for (const auto& sec : binary->sections()) {
    if (sec.segment_name() == segment && sec.name() == section) {
      auto base_opt = get_base_address(handle);
      if (!base_opt)
        return std::nullopt;

      void* start = static_cast<uint8_t*>(*base_opt) + sec.virtual_address();
      return section_t{start, static_cast<uint8_t*>(start) + sec.size(), static_cast<uint32_t>(sec.size())};
    }
  }

  return std::nullopt;
}

std::optional<void*> get_base_address(void* handle) {
  Dl_info info;
  if (dladdr(handle, &info)) {
    return info.dli_fbase;
  }
  return std::nullopt;
}
}  // namespace smoke_api::platform
