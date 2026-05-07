#include "steam_api/vtable_hooks.hpp"

#include <algorithm>
#include <cstring>
#include <spdlog/spdlog.h>

#include <map>
#include <vector>

#include "smoke_api/api.hpp"
#include "smoke_api/config.hpp"
#include "steam_api/steam_interfaces.hpp"

namespace smoke_api::steam {

using OriginalFunc = void*;
static std::map<void*, std::map<std::string, OriginalFunc>> g_original_funcs;

void SaveOriginalFunction(void* interface_ptr, const std::string& name, void* func) {
  g_original_funcs[interface_ptr][name] = func;
}

bool IsDlcUnlocked(uint32_t app_id, uint32_t dlc_id) {
  auto& cfg = config::get();
  auto status = cfg.default_app_status;

  auto app_str = std::to_string(app_id);
  if (cfg.override_app_status.contains(app_str)) {
    status = cfg.override_app_status[app_str];
  }

  auto dlc_str = std::to_string(dlc_id);
  if (cfg.override_dlc_status.contains(dlc_str)) {
    status = cfg.override_dlc_status[dlc_str];
  }

  switch (status) {
    case config::AppStatus::UNLOCKED:
      return true;
    case config::AppStatus::LOCKED:
      return false;
    case config::AppStatus::ORIGINAL:
      return false;
  }
  return false;
}

static uint32_t g_current_app_id = 0;

uint32_t GetCurrentAppId() {
  return g_current_app_id;
}

void SetCurrentAppId(uint32_t app_id) {
  g_current_app_id = app_id;
}

bool Hook_BIsSubscribed(void* this_ptr) {
  (void)this_ptr;
  bool unlocked = IsDlcUnlocked(GetCurrentAppId(), GetCurrentAppId());
  spdlog::debug("BIsSubscribed() -> {}", unlocked);
  return unlocked;
}

bool Hook_BIsDlcInstalled(void* this_ptr, uint32_t dlc_id) {
  (void)this_ptr;
  bool unlocked = IsDlcUnlocked(GetCurrentAppId(), dlc_id);
  spdlog::debug("BIsDlcInstalled({}) -> {}", dlc_id, unlocked);
  return unlocked;
}

void* Hook_GetISteamApps(void* this_ptr, int32_t h_steam_user, int32_t h_steam_pipe, const char* version) {
  using OriginalClientFunc = void* (*)(void*, int32_t, int32_t, const char*);
  auto* original = reinterpret_cast<OriginalClientFunc>(g_original_funcs[this_ptr]["GetISteamApps"]);
  if (!original) {
    return nullptr;
  }

  void* interface_ptr = original(this_ptr, h_steam_user, h_steam_pipe, version);
  if (interface_ptr && version) {
    HookVirtuals(interface_ptr, version);
  }
  return interface_ptr;
}

void* Hook_GetISteamUser(void* this_ptr, int32_t h_steam_user, int32_t h_steam_pipe, const char* version) {
  using OriginalClientFunc = void* (*)(void*, int32_t, int32_t, const char*);
  auto* original = reinterpret_cast<OriginalClientFunc>(g_original_funcs[this_ptr]["GetISteamUser"]);
  if (!original) {
    return nullptr;
  }

  void* interface_ptr = original(this_ptr, h_steam_user, h_steam_pipe, version);
  if (interface_ptr && version) {
    HookVirtuals(interface_ptr, version);
  }
  return interface_ptr;
}

void* Hook_GetISteamGenericInterface(void* this_ptr, int32_t h_steam_user, int32_t h_steam_pipe, const char* version) {
  using OriginalClientFunc = void* (*)(void*, int32_t, int32_t, const char*);
  auto* original = reinterpret_cast<OriginalClientFunc>(g_original_funcs[this_ptr]["GetISteamGenericInterface"]);
  if (!original) {
    return nullptr;
  }

  void* interface_ptr = original(this_ptr, h_steam_user, h_steam_pipe, version);
  if (interface_ptr && version) {
    HookVirtuals(interface_ptr, version);
  }
  return interface_ptr;
}

void* Hook_GetISteamInventory(void* this_ptr, int32_t h_steam_user, int32_t h_steam_pipe, const char* version) {
  using OriginalClientFunc = void* (*)(void*, int32_t, int32_t, const char*);
  auto* original = reinterpret_cast<OriginalClientFunc>(g_original_funcs[this_ptr]["GetISteamInventory"]);
  if (!original) {
    return nullptr;
  }

  void* interface_ptr = original(this_ptr, h_steam_user, h_steam_pipe, version);
  if (interface_ptr && version) {
    HookVirtuals(interface_ptr, version);
  }
  return interface_ptr;
}

EUserHasLicenseForAppResult Hook_UserHasLicenseForApp(void* this_ptr, CSteamID steam_id, AppId_t app_id) {
  using OriginalLicenseFunc = EUserHasLicenseForAppResult (*)(void*, CSteamID, AppId_t);
  auto it = g_original_funcs.find(this_ptr);
  if (it == g_original_funcs.end()) {
    return EUserHasLicenseForAppResult::k_EUserHasLicenseResultDoesNotHaveLicense;
  }

  void* original_ptr = nullptr;
  if (it->second.contains("UserHasLicenseForApp")) {
    original_ptr = it->second["UserHasLicenseForApp"];
  }

  if (IsDlcUnlocked(GetCurrentAppId(), app_id)) {
    return EUserHasLicenseForAppResult::k_EUserHasLicenseResultHasLicense;
  }

  if (!original_ptr) {
    return EUserHasLicenseForAppResult::k_EUserHasLicenseResultDoesNotHaveLicense;
  }

  auto* original = reinterpret_cast<OriginalLicenseFunc>(original_ptr);
  return original(this_ptr, steam_id, app_id);
}

bool Hook_GetHTTPResponseBodyData(void* this_ptr, HTTPRequestHandle request, uint8_t* buffer, uint32_t buffer_size) {
  using OriginalHttpFunc = bool (*)(void*, HTTPRequestHandle, uint8_t*, uint32_t);
  auto* original = reinterpret_cast<OriginalHttpFunc>(g_original_funcs[this_ptr]["GetHTTPResponseBodyData"]);
  if (!original) {
    return false;
  }

  bool result = original(this_ptr, request, buffer, buffer_size);
  if (config::get().log_steam_http) {
    spdlog::info("GetHTTPResponseBodyData(request={}, size={}) -> {}", request, buffer_size, result);
  }
  return result;
}

bool Hook_GetHTTPStreamingResponseBodyData(void* this_ptr, HTTPRequestHandle request, uint32_t offset, uint8_t* buffer,
                                           uint32_t buffer_size) {
  using OriginalHttpFunc = bool (*)(void*, HTTPRequestHandle, uint32_t, uint8_t*, uint32_t);
  auto* original = reinterpret_cast<OriginalHttpFunc>(g_original_funcs[this_ptr]["GetHTTPStreamingResponseBodyData"]);
  if (!original) {
    return false;
  }

  bool result = original(this_ptr, request, offset, buffer, buffer_size);
  if (config::get().log_steam_http) {
    spdlog::info("GetHTTPStreamingResponseBodyData(request={}, offset={}, size={}) -> {}", request, offset,
                 buffer_size, result);
  }
  return result;
}

bool Hook_SetHTTPRequestRawPostBody(void* this_ptr, HTTPRequestHandle request, const char* content_type,
                                    const uint8_t* body, uint32_t body_len) {
  using OriginalHttpFunc = bool (*)(void*, HTTPRequestHandle, const char*, const uint8_t*, uint32_t);
  auto* original = reinterpret_cast<OriginalHttpFunc>(g_original_funcs[this_ptr]["SetHTTPRequestRawPostBody"]);
  if (!original) {
    return false;
  }

  bool result = original(this_ptr, request, content_type, body, body_len);
  if (config::get().log_steam_http) {
    spdlog::info("SetHTTPRequestRawPostBody(request={}, content_type='{}', len={}) -> {}", request,
                 content_type ? content_type : "", body_len, result);
  }
  return result;
}

EResult Hook_GetResultStatus(void* this_ptr, SteamInventoryResult_t result_handle) {
  using OriginalInventoryFunc = EResult (*)(void*, SteamInventoryResult_t);
  auto* original = reinterpret_cast<OriginalInventoryFunc>(g_original_funcs[this_ptr]["GetResultStatus"]);
  if (!original) {
    return 0;
  }
  return original(this_ptr, result_handle);
}

bool Hook_GetResultItems(void* this_ptr, SteamInventoryResult_t result_handle, SteamItemDetails_t* p_out_items_array,
                         uint32_t* pun_out_items_array_size) {
  using OriginalFunc = bool (*)(void*, SteamInventoryResult_t, SteamItemDetails_t*, uint32_t*);
  auto* original = reinterpret_cast<OriginalFunc>(g_original_funcs[this_ptr]["GetResultItems"]);

  bool result = original(this_ptr, result_handle, p_out_items_array, pun_out_items_array_size);

  if (!result) {
    return false;
  }

  auto& cfg = config::get();
  if (!cfg.auto_inject_inventory || cfg.extra_inventory_items.empty()) {
    return result;
  }

  uint32_t original_count = *pun_out_items_array_size;
  uint32_t extra_count = static_cast<uint32_t>(cfg.extra_inventory_items.size());

  if (p_out_items_array == nullptr) {
    *pun_out_items_array_size = original_count + extra_count;
    spdlog::debug("GetResultItems({}, nullptr) -> count={} (original={}, injected={})", result_handle,
                 *pun_out_items_array_size, original_count, extra_count);
    return true;
  }

  for (uint32_t i = 0; i < extra_count; ++i) {
    SteamItemDetails_t item{};
    item.m_itemId = static_cast<SteamItemInstanceID_t>(0xDEADBEEF00000000ULL | i);
    item.m_iDefinition = static_cast<SteamItemDef_t>(cfg.extra_inventory_items[i]);
    item.m_unQuantity = 1;
    item.m_unFlags = 0;

    p_out_items_array[original_count + i] = item;
  }

  *pun_out_items_array_size = original_count + extra_count;

  spdlog::debug("GetResultItems({}) -> injected {} items (total={})", result_handle, extra_count,
               original_count + extra_count);

  return true;
}

bool Hook_CheckResultSteamID(void* this_ptr, SteamInventoryResult_t result_handle, CSteamID steam_id_expected) {
  using OriginalInventoryFunc = bool (*)(void*, SteamInventoryResult_t, CSteamID);
  auto* original = reinterpret_cast<OriginalInventoryFunc>(g_original_funcs[this_ptr]["CheckResultSteamID"]);
  if (!original) {
    return false;
  }
  return original(this_ptr, result_handle, steam_id_expected);
}

bool Hook_GetAllItems(void* this_ptr, SteamInventoryResult_t* result_handle) {
  using OriginalInventoryFunc = bool (*)(void*, SteamInventoryResult_t*);
  auto* original = reinterpret_cast<OriginalInventoryFunc>(g_original_funcs[this_ptr]["GetAllItems"]);
  if (!original) {
    return false;
  }
  return original(this_ptr, result_handle);
}

bool Hook_GetItemsByID(void* this_ptr, SteamInventoryResult_t* result_handle, const SteamItemInstanceID_t* instance_ids,
                       uint32_t count_instance_ids) {
  using OriginalInventoryFunc = bool (*)(void*, SteamInventoryResult_t*, const SteamItemInstanceID_t*, uint32_t);
  auto* original = reinterpret_cast<OriginalInventoryFunc>(g_original_funcs[this_ptr]["GetItemsByID"]);
  if (!original) {
    return false;
  }
  return original(this_ptr, result_handle, instance_ids, count_instance_ids);
}

bool Hook_SerializeResult(void* this_ptr, SteamInventoryResult_t result_handle, void* out_buffer,
                          uint32_t* out_buffer_size) {
  using OriginalInventoryFunc = bool (*)(void*, SteamInventoryResult_t, void*, uint32_t*);
  auto* original = reinterpret_cast<OriginalInventoryFunc>(g_original_funcs[this_ptr]["SerializeResult"]);
  if (!original) {
    return false;
  }
  return original(this_ptr, result_handle, out_buffer, out_buffer_size);
}

bool Hook_GetItemDefinitionIDs(void* this_ptr, SteamItemDef_t* item_def_ids, uint32_t* item_def_ids_array_size) {
  using OriginalInventoryFunc = bool (*)(void*, SteamItemDef_t*, uint32_t*);
  auto* original = reinterpret_cast<OriginalInventoryFunc>(g_original_funcs[this_ptr]["GetItemDefinitionIDs"]);
  if (!original || !item_def_ids_array_size) {
    return false;
  }

  bool result = original(this_ptr, item_def_ids, item_def_ids_array_size);

  auto& cfg = config::get();
  if (!cfg.auto_inject_inventory || cfg.extra_inventory_items.empty()) {
    return result;
  }

  std::vector<SteamItemDef_t> merged_defs;
  uint32_t original_count = *item_def_ids_array_size;

  if (item_def_ids && result) {
    merged_defs.assign(item_def_ids, item_def_ids + original_count);
  }

  for (uint32_t extra_item : cfg.extra_inventory_items) {
    SteamItemDef_t item_def = static_cast<SteamItemDef_t>(extra_item);
    if (std::find(merged_defs.begin(), merged_defs.end(), item_def) == merged_defs.end()) {
      merged_defs.push_back(item_def);
    }
  }

  if (item_def_ids == nullptr) {
    *item_def_ids_array_size = static_cast<uint32_t>(merged_defs.size());
    return true;
  }

  uint32_t capacity = *item_def_ids_array_size;
  uint32_t copy_count = std::min<uint32_t>(capacity, static_cast<uint32_t>(merged_defs.size()));
  for (uint32_t i = 0; i < copy_count; ++i) {
    item_def_ids[i] = merged_defs[i];
  }
  *item_def_ids_array_size = static_cast<uint32_t>(merged_defs.size());
  return true;
}

bool Hook_BIsAppInstalled(void* this_ptr, uint32_t app_id) {
  (void)this_ptr;
  bool unlocked = IsDlcUnlocked(GetCurrentAppId(), app_id);
  spdlog::debug("BIsAppInstalled({}) -> {}", app_id, unlocked);
  return unlocked;
}

bool Hook_BIsSubscribedApp(void* this_ptr, uint32_t app_id) {
  (void)this_ptr;
  bool unlocked = IsDlcUnlocked(GetCurrentAppId(), app_id);
  spdlog::debug("BIsSubscribedApp({}) -> {}", app_id, unlocked);
  return unlocked;
}

int Hook_GetDLCCount(void* this_ptr) {
  (void)this_ptr;
  auto dlcs = api::GetDlcsForApp(GetCurrentAppId());
  int count = static_cast<int>(dlcs.size());
  spdlog::debug("GetDLCCount() -> {}", count);
  return count;
}

bool Hook_BGetDLCDataByIndex(void* this_ptr, int index, uint32_t* p_dlc_id, bool* pb_available, char* pch_name,
                             int cch_name_buffer_size) {
  (void)this_ptr;
  auto dlcs = api::GetDlcsForApp(GetCurrentAppId());
  if (index < 0 || index >= static_cast<int>(dlcs.size())) {
    return false;
  }

  const auto& dlc = dlcs[index];
  *p_dlc_id = dlc.id;
  *pb_available = true;

  size_t copy_len = std::min(static_cast<size_t>(cch_name_buffer_size - 1), dlc.name.size());
  std::memcpy(pch_name, dlc.name.c_str(), copy_len);
  pch_name[copy_len] = '\0';

  spdlog::debug("BGetDLCDataByIndex({}) -> id={}, name='{}'", index, dlc.id, dlc.name);
  return true;
}

void* GetHookFunction(const std::string& name) {
  static std::map<std::string, void*> hooks = {
      {"GetISteamApps", reinterpret_cast<void*>(Hook_GetISteamApps)},
      {"GetISteamUser", reinterpret_cast<void*>(Hook_GetISteamUser)},
      {"GetISteamGenericInterface", reinterpret_cast<void*>(Hook_GetISteamGenericInterface)},
      {"GetISteamInventory", reinterpret_cast<void*>(Hook_GetISteamInventory)},
      {"BIsSubscribed", reinterpret_cast<void*>(Hook_BIsSubscribed)},
      {"BIsAppInstalled", reinterpret_cast<void*>(Hook_BIsAppInstalled)},
      {"UserHasLicenseForApp", reinterpret_cast<void*>(Hook_UserHasLicenseForApp)},
      {"GetHTTPResponseBodyData", reinterpret_cast<void*>(Hook_GetHTTPResponseBodyData)},
      {"GetHTTPStreamingResponseBodyData", reinterpret_cast<void*>(Hook_GetHTTPStreamingResponseBodyData)},
      {"SetHTTPRequestRawPostBody", reinterpret_cast<void*>(Hook_SetHTTPRequestRawPostBody)},
      {"BIsDlcInstalled", reinterpret_cast<void*>(Hook_BIsDlcInstalled)},
      {"BIsSubscribedApp", reinterpret_cast<void*>(Hook_BIsSubscribedApp)},
      {"GetDLCCount", reinterpret_cast<void*>(Hook_GetDLCCount)},
      {"BGetDLCDataByIndex", reinterpret_cast<void*>(Hook_BGetDLCDataByIndex)},
      {"GetResultStatus", reinterpret_cast<void*>(Hook_GetResultStatus)},
      {"GetResultItems", reinterpret_cast<void*>(Hook_GetResultItems)},
      {"CheckResultSteamID", reinterpret_cast<void*>(Hook_CheckResultSteamID)},
      {"GetAllItems", reinterpret_cast<void*>(Hook_GetAllItems)},
      {"GetItemsByID", reinterpret_cast<void*>(Hook_GetItemsByID)},
      {"SerializeResult", reinterpret_cast<void*>(Hook_SerializeResult)},
      {"GetItemDefinitionIDs", reinterpret_cast<void*>(Hook_GetItemDefinitionIDs)},
  };

  auto it = hooks.find(name);
  if (it != hooks.end()) {
    return it->second;
  }
  return nullptr;
}

}  // namespace smoke_api::steam
