#include "steam_api/steam_interfaces.hpp"
#include "steam_api/vtable_hooks.hpp"
#include "hook_engine/frida_hook.hpp"
#include "platform/macho_lib.hpp"
#include "platform/paths.hpp"

#include <nlohmann/json.hpp>
#include <spdlog/spdlog.h>
#include <sys/mman.h>
#include <unistd.h>

#ifdef __arm64__
#include <ptrauth.h>
#endif

#include <fstream>
#include <array>
#include <map>
#include <mutex>
#include <set>
#include <string_view>

#include "hook_engine/frida_hook.hpp"
#include "platform/macho_lib.hpp"
#include "platform/paths.hpp"
#include "steam_api/vtable_hooks.hpp"

namespace smoke_api::steam {

static void* g_original_CreateInterface = nullptr;
static std::map<std::string, std::map<std::string, uint16_t>> g_interface_lookup;
static std::set<const void*> g_processed_interfaces;
static std::mutex g_interfaces_mutex;

namespace {

bool MakePageWritable(void* address) {
  long page_size = sysconf(_SC_PAGESIZE);
  if (page_size <= 0) {
    return false;
  }

  uintptr_t page_base = reinterpret_cast<uintptr_t>(address) & ~static_cast<uintptr_t>(page_size - 1);
  return mprotect(reinterpret_cast<void*>(page_base), static_cast<size_t>(page_size), PROT_READ | PROT_WRITE) == 0;
}

bool ShouldPrimeInterface(const std::string& version) {
  static const std::array<std::string_view, 5> kPrefixes = {
      "STEAMAPPS_INTERFACE_VERSION",
      "SteamGameServer",
      "STEAMHTTP_INTERFACE_VERSION",
      "STEAMINVENTORY_INTERFACE_V",
      "SteamUser",
  };

  for (const auto prefix : kPrefixes) {
    if (version.starts_with(prefix)) {
      return true;
    }
  }
  return false;
}

void PrimeSteamInterfaces(void* create_interface_ptr) {
  using CreateInterface_t = void* (*)(const char*, void*);
  using GetGenericInterface_t = void* (*)(void*, int32_t, int32_t, const char*);

  if (!create_interface_ptr) {
    return;
  }

  auto create_interface = reinterpret_cast<CreateInterface_t>(create_interface_ptr);
  constexpr const char* kSteamClientVersion = "SteamClient021";
  void* steam_client = create_interface(kSteamClientVersion, nullptr);
  if (!steam_client) {
    spdlog::warn("Failed to create {} for interface priming", kSteamClientVersion);
    return;
  }

  HookVirtuals(steam_client, kSteamClientVersion);

  auto steam_client_it = g_interface_lookup.find(kSteamClientVersion);
  if (steam_client_it == g_interface_lookup.end()) {
    spdlog::warn("{} not found in interface lookup", kSteamClientVersion);
    return;
  }

  auto ordinal_it = steam_client_it->second.find("GetISteamGenericInterface");
  if (ordinal_it == steam_client_it->second.end()) {
    spdlog::warn("GetISteamGenericInterface ordinal missing for {}", kSteamClientVersion);
    return;
  }

  auto** vtable = *reinterpret_cast<void***>(steam_client);
  if (!vtable) {
    return;
  }

  auto get_generic = reinterpret_cast<GetGenericInterface_t>(vtable[ordinal_it->second]);
  constexpr int32_t kSteamUser = 1;
  constexpr int32_t kSteamPipe = 1;

  for (const auto& [version, _] : g_interface_lookup) {
    if (!ShouldPrimeInterface(version)) {
      continue;
    }
    get_generic(steam_client, kSteamUser, kSteamPipe, version.c_str());
  }
}

}  // namespace

void LoadInterfaceLookup() {
  auto exe_dir = paths::get_self_dir();
  auto lookup_path = exe_dir / "interface_lookup.json";

  if (!std::filesystem::exists(lookup_path)) {
    spdlog::warn("interface_lookup.json not found");
    return;
  }

  try {
    std::ifstream f(lookup_path);
    nlohmann::json j;
    f >> j;

    for (const auto& [version, funcs] : j.items()) {
      std::map<std::string, uint16_t> ordinals;
      for (const auto& [func, ordinal] : funcs.items()) {
        ordinals[func] = ordinal;
      }
      g_interface_lookup[version] = ordinals;
    }

    spdlog::info("Loaded {} interface versions", g_interface_lookup.size());
  } catch (const std::exception& e) {
    spdlog::error("Failed to load interface_lookup.json: {}", e.what());
  }
}

void HookVirtuals(void* interface_ptr, const std::string& version) {
  if (!interface_ptr)
    return;

  std::lock_guard<std::mutex> lock(g_interfaces_mutex);

  if (g_processed_interfaces.contains(interface_ptr)) {
    return;
  }
  g_processed_interfaces.insert(interface_ptr);

  auto it = g_interface_lookup.find(version);
  if (it == g_interface_lookup.end()) {
    spdlog::debug("Interface version '{}' not in lookup map", version);
    return;
  }

  auto** vtable = *reinterpret_cast<void***>(interface_ptr);
  if (!vtable)
    return;

  spdlog::info("Hooking interface '{}' @ {}", version, interface_ptr);

  for (const auto& [func_name, ordinal] : it->second) {
    void* hook_func = GetHookFunction(func_name);
    if (!hook_func)
      continue;

    void* original = vtable[ordinal];
    if (!original)
      continue;

    SaveOriginalFunction(interface_ptr, func_name, original);

    if (!MakePageWritable(&vtable[ordinal])) {
      spdlog::warn("Failed to make vtable writable for '{}' / '{}'(ordinal {})", version, func_name, ordinal);
      continue;
    }

#ifdef __arm64__
    void* signed_hook = ptrauth_sign_unauthenticated(hook_func, ptrauth_key_function_pointer, 0);
    vtable[ordinal] = signed_hook;
#else
    vtable[ordinal] = hook_func;
#endif

    spdlog::debug("  Hooked {} @ ordinal {} (orig: {}, hook: {})", func_name, ordinal, original, hook_func);
  }
}

void* HookedCreateInterface(const char* version, void* result) {
  using CreateInterface_t = void* (*)(const char*, void*);
  auto* original = reinterpret_cast<CreateInterface_t>(g_original_CreateInterface);
  void* interface_ptr = original(version, result);

  if (interface_ptr && version) {
    HookVirtuals(interface_ptr, version);
  }

  return interface_ptr;
}

void SetupHooks(void* steamclient_handle) {
  LoadInterfaceLookup();

  void* create_interface = platform::get_symbol(steamclient_handle, "CreateInterface");
  if (!create_interface) {
    spdlog::error("CreateInterface not found in steamclient");
    return;
  }

  if (!hook::replace(create_interface, reinterpret_cast<void*>(HookedCreateInterface),
                     &g_original_CreateInterface)) {
    spdlog::error("Failed to hook CreateInterface");
    return;
  }

  PrimeSteamInterfaces(create_interface);

  spdlog::info("CreateInterface hooked successfully");
}

}  // namespace smoke_api::steam
