#pragma once

#include <frida-gum.h>

namespace smoke_api::hook {
bool init();
void shutdown();

bool replace(void* target, void* replacement, void** original);
bool attach(void* target, GumInvocationListener* listener);
bool detach(void* target);
}  // namespace smoke_api::hook
