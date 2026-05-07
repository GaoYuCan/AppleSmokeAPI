#include <dlfcn.h>
#include <mach-o/dyld.h>

#include "platform/paths.hpp"
#include "smoke_api/init.hpp"

extern "C" void __attribute__((constructor)) smoke_api_init() {
  Dl_info info;
  if (dladdr(reinterpret_cast<void*>(&smoke_api_init), &info) && info.dli_fname) {
    void* handle = dlopen(info.dli_fname, RTLD_NOW | RTLD_NOLOAD);
    if (handle) {
      smoke_api::init(handle);
    }
  }
}

extern "C" void __attribute__((destructor)) smoke_api_fini() {
  smoke_api::shutdown();
}
