cmake_minimum_required(VERSION 3.24)
project(AppleSmokeAPI VERSION 1.0.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_OSX_ARCHITECTURES arm64)
set(CMAKE_OSX_DEPLOYMENT_TARGET 26.0)
set(CMAKE_POSITION_INDEPENDENT_CODE ON)

# === 依赖（源码级别，已 clone 到 deps/） ===

add_subdirectory(deps/nlohmann_json)

set(SPDLOG_USE_STD_FORMAT ON CACHE BOOL "" FORCE)
add_subdirectory(deps/spdlog)

set(CPR_BUILD_TESTS OFF CACHE BOOL "" FORCE)
set(CPR_ENABLE_SSL OFF CACHE BOOL "" FORCE)
set(CPR_USE_SYSTEM_CURL ON CACHE BOOL "" FORCE)
add_subdirectory(deps/cpr)

set(LIEF_C_API OFF CACHE BOOL "" FORCE)
set(LIEF_EXAMPLES OFF CACHE BOOL "" FORCE)
set(LIEF_TESTS OFF CACHE BOOL "" FORCE)
set(LIEF_PYTHON_API OFF CACHE BOOL "" FORCE)
set(LIEF_INSTALL OFF CACHE BOOL "" FORCE)
set(LIEF_DEX OFF CACHE BOOL "" FORCE)
set(LIEF_ART OFF CACHE BOOL "" FORCE)
set(LIEF_OAT OFF CACHE BOOL "" FORCE)
set(LIEF_VDEX OFF CACHE BOOL "" FORCE)
set(LIEF_LOGGING OFF CACHE BOOL "" FORCE)
add_subdirectory(deps/lief)

add_subdirectory(deps/cxxopts)

# frida-gum (devkit)
set(FRIDA_GUM_DIR "${CMAKE_CURRENT_SOURCE_DIR}/deps/frida-gum/devkit")
set(FRIDA_GUM_INCLUDE "${FRIDA_GUM_DIR}")
set(FRIDA_GUM_LIB "${FRIDA_GUM_DIR}/libfrida-gum.a")

if(NOT EXISTS ${FRIDA_GUM_LIB})
    message(FATAL_ERROR "frida-gum devkit not found. Run ./scripts/download-frida-gum.sh first")
endif()

# === 主库：libsteam_api.dylib ===

set(SMOKE_API_SOURCES
    src/main.cpp
    src/platform/paths.cpp
    src/platform/macho_lib.cpp
    src/platform/dyld_utils.cpp
    src/hook_engine/frida_hook.cpp
    src/smoke_api/init.cpp
    src/smoke_api/config.cpp
    src/smoke_api/cache.cpp
    src/smoke_api/api.cpp
    src/steam_api/proxy_init.cpp
    src/steam_api/steam_interfaces.cpp
    src/steam_api/vtable_hooks.cpp
)

set(PROXY_EXPORTS_GEN "${CMAKE_CURRENT_BINARY_DIR}/generated/proxy_exports.cpp")
set(PROXY_EXPORTS_HDR "${CMAKE_CURRENT_BINARY_DIR}/generated/proxy_exports.hpp")
file(MAKE_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR}/generated)
file(TOUCH ${PROXY_EXPORTS_GEN})
file(TOUCH ${PROXY_EXPORTS_HDR})

add_library(steam_api SHARED
    ${SMOKE_API_SOURCES}
    ${PROXY_EXPORTS_GEN}
)

set_target_properties(steam_api PROPERTIES
    OUTPUT_NAME "steam_api"
    SUFFIX ".dylib"
    PREFIX "lib"
)

target_include_directories(steam_api PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/src
    ${CMAKE_CURRENT_BINARY_DIR}/generated
    ${FRIDA_GUM_INCLUDE}
)

target_link_libraries(steam_api PRIVATE
    nlohmann_json::nlohmann_json
    spdlog::spdlog
    cpr::cpr
    LIEF::LIEF
    ${FRIDA_GUM_LIB}
    "-framework Foundation"
    "-framework CoreFoundation"
    dl
    pthread
)

# === Generator 工具 ===

add_executable(exports_generator
    tools/exports_generator/main.cpp
)

target_include_directories(exports_generator PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/src
)

target_link_libraries(exports_generator PRIVATE
    nlohmann_json::nlohmann_json
    spdlog::spdlog
    LIEF::LIEF
    cxxopts::cxxopts
)

# === 生成 proxy exports ===

add_custom_command(
    OUTPUT ${PROXY_EXPORTS_GEN} ${PROXY_EXPORTS_HDR}
    COMMAND exports_generator
        --input "${CMAKE_CURRENT_SOURCE_DIR}/res/libsteam_api.dylib"
        --output "${CMAKE_CURRENT_BINARY_DIR}/generated/proxy_exports"
    DEPENDS exports_generator
    COMMENT "Generating proxy exports"
)

# === 配置资源 ===

configure_file(
    ${CMAKE_CURRENT_SOURCE_DIR}/res/interface_lookup.json
    ${CMAKE_CURRENT_BINARY_DIR}/interface_lookup.json
    COPYONLY
)
