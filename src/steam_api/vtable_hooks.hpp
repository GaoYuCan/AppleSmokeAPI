#pragma once

#include <cstdint>
#include <string>

using AppId_t = uint32_t;
using CSteamID = uint64_t;
using HTTPRequestHandle = uint32_t;
using EResult = int32_t;
using SteamInventoryResult_t = int32_t;
using SteamItemInstanceID_t = uint64_t;
using SteamItemDef_t = int32_t;

enum class EUserHasLicenseForAppResult : int32_t {
  k_EUserHasLicenseResultHasLicense = 0,
  k_EUserHasLicenseResultDoesNotHaveLicense = 1,
  k_EUserHasLicenseResultNoAuth = 2,
};

struct SteamItemDetails_t {
  SteamItemInstanceID_t m_itemId;
  SteamItemDef_t m_iDefinition;
  uint16_t m_unQuantity;
  uint16_t m_unFlags;
};

namespace smoke_api::steam {

bool IsDlcUnlocked(uint32_t app_id, uint32_t dlc_id);
uint32_t GetCurrentAppId();
void SetCurrentAppId(uint32_t app_id);
void SaveOriginalFunction(void* interface_ptr, const std::string& name, void* func);
void* GetHookFunction(const std::string& name);

}  // namespace smoke_api::steam
