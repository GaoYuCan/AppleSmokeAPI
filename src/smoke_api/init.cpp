#include "smoke_api/init.hpp"

#include <cstdlib>
#include <dlfcn.h>
#include <optional>
#include <spdlog/sinks/basic_file_sink.h>
#include <spdlog/spdlog.h>

#include "hook_engine/frida_hook.hpp"
#include "platform/dyld_utils.hpp"
#include "platform/macho_lib.hpp"
#include "platform/paths.hpp"
#include "smoke_api/config.hpp"
#include "steam_api/proxy_init.hpp"
#include "steam_api/steam_interfaces.hpp"
#include "steam_api/vtable_hooks.hpp"

namespace smoke_api {
static void* g_self_handle = nullptr;
static void* g_orig_handle = nullptr;

void* OpenLoadedLibraryHandle(void* image_ptr) {
  if (!image_ptr) {
    return nullptr;
  }

  Dl_info info;
  if (!dladdr(image_ptr, &info) || !info.dli_fname) {
    return nullptr;
  }

  return dlopen(info.dli_fname, RTLD_NOW | RTLD_NOLOAD);
}

std::optional<uint32_t> ReadAppIdFromEnvironment() {
  constexpr const char* kEnvNames[] = {"SteamAppId", "SteamGameId"};

  for (const char* env_name : kEnvNames) {
    const char* value = std::getenv(env_name);
    if (!value || *value == '\0') {
      continue;
    }

    try {
      return static_cast<uint32_t>(std::stoul(value));
    } catch (const std::exception& e) {
      spdlog::warn("Failed to parse {}='{}': {}", env_name, value, e.what());
    }
  }

  return std::nullopt;
}

void init_logging() {
  auto& cfg = config::get();
  const char* unsafe_logging = std::getenv("SMOKEAPI_UNSAFE_LOGGING");

  if (cfg.logging && unsafe_logging && unsafe_logging[0] == '1' && unsafe_logging[1] == '\0') {
    auto log_path = paths::get_log_path().string();
    auto logger = spdlog::basic_logger_mt("smokeapi", log_path, true);
    spdlog::set_default_logger(logger);
    spdlog::set_level(spdlog::level::debug);
  } else {
    spdlog::set_level(spdlog::level::off);
  }
}

void load_original_library() {
  auto self_dir = paths::get_self_dir();
  auto orig_path = self_dir / "libsteam_api_o.dylib";

  if (!std::filesystem::exists(orig_path)) {
    spdlog::error("Original library not found: {}", orig_path.string());
    return;
  }

  g_orig_handle = platform::load_library(orig_path);
  if (g_orig_handle) {
    spdlog::info("Loaded original library: {}", orig_path.string());
  }
}

void init(void* self_handle) {
  g_self_handle = self_handle;

  init_logging();
  spdlog::info("AppleSmokeAPI initializing...");

  auto& cfg = config::get();
  spdlog::debug("Config loaded: default_app_status = {}", static_cast<int>(cfg.default_app_status));

  if (const auto app_id = ReadAppIdFromEnvironment()) {
    steam::SetCurrentAppId(*app_id);
    spdlog::info("Current App ID set from environment: {}", *app_id);
  }

  hook::init();
  load_original_library();

  if (g_orig_handle) {
    proxy_init(g_self_handle, g_orig_handle);
  }

  void* existing_steamclient_image = dyld::wait_for_library("steamclient", 1);
  if (void* existing_steamclient = OpenLoadedLibraryHandle(existing_steamclient_image)) {
    steam::SetupHooks(existing_steamclient);
  }

  dyld::register_load_callback("steamclient", [](void* handle) {
    spdlog::info("steamclient loaded, setting up hooks...");
    void* dylib_handle = OpenLoadedLibraryHandle(handle);
    if (dylib_handle) {
      steam::SetupHooks(dylib_handle);
    }
  });

  spdlog::info("AppleSmokeAPI initialized");
}

void shutdown() {
  spdlog::info("AppleSmokeAPI shutting down...");
  hook::shutdown();
  if (g_orig_handle) {
    dlclose(g_orig_handle);
    g_orig_handle = nullptr;
  }
  spdlog::shutdown();
}

void post_init() {
  spdlog::debug("Post-init complete");
}
}  // namespace smoke_api
