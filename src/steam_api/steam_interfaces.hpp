#pragma once

#include <string>

namespace smoke_api::steam {

void HookVirtuals(void* interface_ptr, const std::string& version);
void SetupHooks(void* steamclient_handle);

}
