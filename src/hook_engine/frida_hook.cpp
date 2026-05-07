#include "hook_engine/frida_hook.hpp"

#include <spdlog/spdlog.h>

namespace smoke_api::hook {

static GumInterceptor* g_interceptor = nullptr;

bool init() {
  gum_init_embedded();
  g_interceptor = gum_interceptor_obtain();
  return g_interceptor != nullptr;
}

void shutdown() {
  if (g_interceptor) {
    g_object_unref(g_interceptor);
    g_interceptor = nullptr;
  }
  gum_deinit_embedded();
}

bool replace(void* target, void* replacement, void** original) {
  if (!g_interceptor || !target || !replacement) return false;

  GumReplaceReturn ret = gum_interceptor_replace_fast(g_interceptor, target, replacement, original);

  if (ret != GUM_REPLACE_OK) {
    spdlog::error("gum_interceptor_replace failed: {}", static_cast<int>(ret));
    return false;
  }

  return true;
}

}
