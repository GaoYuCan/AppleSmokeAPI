#include "steam_api/proxy_init.hpp"

#include <algorithm>
#include <dlfcn.h>
#include <cstring>
#include <spdlog/spdlog.h>

#include "platform/macho_lib.hpp"
#include "proxy_exports.hpp"
#include "smoke_api/api.hpp"
#include "steam_api/vtable_hooks.hpp"

namespace smoke_api {

namespace {

using SteamAppsDlcInstalledFn = bool (*)(void*, AppId_t);
using SteamAppsSubscribedFn = bool (*)(void*);
using SteamAppsSubscribedAppFn = bool (*)(void*, AppId_t);
using SteamAppsBIsAppInstalledFn = bool (*)(void*, AppId_t);
using SteamAppsGetDlcCountFn = int (*)(void*);
using SteamAppsGetDlcDataByIndexFn = bool (*)(void*, int, AppId_t*, bool*, char*, int);
using SteamUserHasLicenseFn = EUserHasLicenseForAppResult (*)(void*, CSteamID, AppId_t);
using SteamUtilsGetAppIdFn = AppId_t (*)(void*);

SteamAppsDlcInstalledFn g_original_bis_dlc_installed = nullptr;
SteamAppsSubscribedFn g_original_bis_subscribed = nullptr;
SteamAppsSubscribedAppFn g_original_bis_subscribed_app = nullptr;
SteamAppsBIsAppInstalledFn g_original_bis_app_installed = nullptr;
SteamAppsGetDlcCountFn g_original_get_dlc_count = nullptr;
SteamAppsGetDlcDataByIndexFn g_original_bget_dlc_data_by_index = nullptr;
SteamUserHasLicenseFn g_original_user_has_license = nullptr;
SteamUtilsGetAppIdFn g_original_get_app_id = nullptr;
void* g_orig_handle = nullptr;

bool Hook_SteamAPI_ISteamApps_BIsDlcInstalled(void* steam_apps, AppId_t dlc_id) {
  if (!g_original_bis_dlc_installed && g_orig_handle) {
    g_original_bis_dlc_installed = reinterpret_cast<SteamAppsDlcInstalledFn>(
        dlsym(g_orig_handle, "SteamAPI_ISteamApps_BIsDlcInstalled"));
  }
  bool unlocked = steam::IsDlcUnlocked(steam::GetCurrentAppId(), dlc_id);
  if (unlocked) {
    return true;
  }
  return g_original_bis_dlc_installed ? g_original_bis_dlc_installed(steam_apps, dlc_id) : false;
}

bool Hook_SteamAPI_ISteamApps_BIsSubscribed(void* steam_apps) {
  if (!g_original_bis_subscribed && g_orig_handle) {
    g_original_bis_subscribed = reinterpret_cast<SteamAppsSubscribedFn>(
        dlsym(g_orig_handle, "SteamAPI_ISteamApps_BIsSubscribed"));
  }
  bool unlocked = steam::IsDlcUnlocked(steam::GetCurrentAppId(), steam::GetCurrentAppId());
  if (unlocked) {
    return true;
  }
  return g_original_bis_subscribed ? g_original_bis_subscribed(steam_apps) : false;
}

bool Hook_SteamAPI_ISteamApps_BIsSubscribedApp(void* steam_apps, AppId_t app_id) {
  if (!g_original_bis_subscribed_app && g_orig_handle) {
    g_original_bis_subscribed_app = reinterpret_cast<SteamAppsSubscribedAppFn>(
        dlsym(g_orig_handle, "SteamAPI_ISteamApps_BIsSubscribedApp"));
  }
  bool unlocked = steam::IsDlcUnlocked(steam::GetCurrentAppId(), app_id);
  if (unlocked) {
    return true;
  }
  return g_original_bis_subscribed_app ? g_original_bis_subscribed_app(steam_apps, app_id) : false;
}

bool Hook_SteamAPI_ISteamApps_BIsAppInstalled(void* steam_apps, AppId_t app_id) {
  if (!g_original_bis_app_installed && g_orig_handle) {
    g_original_bis_app_installed = reinterpret_cast<SteamAppsBIsAppInstalledFn>(
        dlsym(g_orig_handle, "SteamAPI_ISteamApps_BIsAppInstalled"));
  }
  bool unlocked = steam::IsDlcUnlocked(steam::GetCurrentAppId(), app_id);
  if (unlocked) {
    return true;
  }
  return g_original_bis_app_installed ? g_original_bis_app_installed(steam_apps, app_id) : false;
}

int Hook_SteamAPI_ISteamApps_GetDLCCount(void* steam_apps) {
  if (!g_original_get_dlc_count && g_orig_handle) {
    g_original_get_dlc_count = reinterpret_cast<SteamAppsGetDlcCountFn>(
        dlsym(g_orig_handle, "SteamAPI_ISteamApps_GetDLCCount"));
  }
  auto dlcs = api::GetDlcsForApp(steam::GetCurrentAppId());
  if (!dlcs.empty()) {
    return static_cast<int>(dlcs.size());
  }
  return g_original_get_dlc_count ? g_original_get_dlc_count(steam_apps) : 0;
}

bool Hook_SteamAPI_ISteamApps_BGetDLCDataByIndex(void* steam_apps, int index, AppId_t* dlc_id, bool* available,
                                                 char* name, int name_buffer_size) {
  if (!g_original_bget_dlc_data_by_index && g_orig_handle) {
    g_original_bget_dlc_data_by_index = reinterpret_cast<SteamAppsGetDlcDataByIndexFn>(
        dlsym(g_orig_handle, "SteamAPI_ISteamApps_BGetDLCDataByIndex"));
  }
  auto dlcs = api::GetDlcsForApp(steam::GetCurrentAppId());
  if (index >= 0 && index < static_cast<int>(dlcs.size()) && dlc_id && available && name && name_buffer_size > 0) {
    const auto& dlc = dlcs[index];
    *dlc_id = dlc.id;
    *available = true;
    const size_t copy_len = std::min(static_cast<size_t>(name_buffer_size - 1), dlc.name.size());
    std::memcpy(name, dlc.name.c_str(), copy_len);
    name[copy_len] = '\0';
    return true;
  }
  return g_original_bget_dlc_data_by_index
             ? g_original_bget_dlc_data_by_index(steam_apps, index, dlc_id, available, name, name_buffer_size)
             : false;
}

EUserHasLicenseForAppResult Hook_SteamAPI_ISteamUser_UserHasLicenseForApp(void* steam_user, CSteamID steam_id,
                                                                          AppId_t app_id) {
  if (!g_original_user_has_license && g_orig_handle) {
    g_original_user_has_license = reinterpret_cast<SteamUserHasLicenseFn>(
        dlsym(g_orig_handle, "SteamAPI_ISteamUser_UserHasLicenseForApp"));
  }
  bool unlocked = steam::IsDlcUnlocked(steam::GetCurrentAppId(), app_id);
  if (unlocked) {
    return EUserHasLicenseForAppResult::k_EUserHasLicenseResultHasLicense;
  }
  return g_original_user_has_license
             ? g_original_user_has_license(steam_user, steam_id, app_id)
             : EUserHasLicenseForAppResult::k_EUserHasLicenseResultDoesNotHaveLicense;
}

AppId_t Hook_SteamAPI_ISteamUtils_GetAppID(void* steam_utils) {
  if (!g_original_get_app_id && g_orig_handle) {
    g_original_get_app_id = reinterpret_cast<SteamUtilsGetAppIdFn>(
        dlsym(g_orig_handle, "SteamAPI_ISteamUtils_GetAppID"));
  }
  AppId_t app_id = g_original_get_app_id ? g_original_get_app_id(steam_utils) : 0;
  if (app_id != 0) {
    steam::SetCurrentAppId(app_id);
  }
  return app_id;
}

void* LookupExportOverride(const char* symbol_name) {
  if (!symbol_name) {
    return nullptr;
  }

  if (std::strcmp(symbol_name, "SteamAPI_ISteamApps_BIsDlcInstalled") == 0) {
    return reinterpret_cast<void*>(Hook_SteamAPI_ISteamApps_BIsDlcInstalled);
  }
  if (std::strcmp(symbol_name, "SteamAPI_ISteamApps_BIsSubscribed") == 0) {
    return reinterpret_cast<void*>(Hook_SteamAPI_ISteamApps_BIsSubscribed);
  }
  if (std::strcmp(symbol_name, "SteamAPI_ISteamApps_BIsSubscribedApp") == 0) {
    return reinterpret_cast<void*>(Hook_SteamAPI_ISteamApps_BIsSubscribedApp);
  }
  if (std::strcmp(symbol_name, "SteamAPI_ISteamApps_BIsAppInstalled") == 0) {
    return reinterpret_cast<void*>(Hook_SteamAPI_ISteamApps_BIsAppInstalled);
  }
  if (std::strcmp(symbol_name, "SteamAPI_ISteamApps_GetDLCCount") == 0) {
    return reinterpret_cast<void*>(Hook_SteamAPI_ISteamApps_GetDLCCount);
  }
  if (std::strcmp(symbol_name, "SteamAPI_ISteamApps_BGetDLCDataByIndex") == 0) {
    return reinterpret_cast<void*>(Hook_SteamAPI_ISteamApps_BGetDLCDataByIndex);
  }
  if (std::strcmp(symbol_name, "SteamAPI_ISteamUser_UserHasLicenseForApp") == 0) {
    return reinterpret_cast<void*>(Hook_SteamAPI_ISteamUser_UserHasLicenseForApp);
  }
  if (std::strcmp(symbol_name, "SteamAPI_ISteamUtils_GetAppID") == 0) {
    return reinterpret_cast<void*>(Hook_SteamAPI_ISteamUtils_GetAppID);
  }

  return nullptr;
}

}  // namespace

}  // namespace smoke_api

namespace proxy_exports {

void* ResolveOverride(const char* symbol_name) {
  return smoke_api::LookupExportOverride(symbol_name);
}

}  // namespace proxy_exports

namespace smoke_api {

void proxy_init(void* self_handle, void* orig_handle) {
  if (!self_handle || !orig_handle) {
    spdlog::error("Invalid handles for proxy init");
    return;
  }

  g_orig_handle = orig_handle;
  proxy_exports::Init(self_handle, orig_handle);
}

}  // namespace smoke_api
