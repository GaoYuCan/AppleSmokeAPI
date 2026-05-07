# AppleSmokeAPI

[![macOS](https://img.shields.io/badge/platform-macOS%20ARM64-blue.svg)](https://developer.apple.com/macos/)
[![C++20](https://img.shields.io/badge/C%2B%2B-20-orange.svg)](https://en.cppreference.com/w/cpp/20)
[![CMake](https://img.shields.io/badge/CMake-3.24%2B-green.svg)](https://cmake.org/)

AppleSmokeAPI 是一个针对 **macOS ARM64** 平台的 Steam API 代理/Hook 库。通过替换游戏中的 `libsteam_api.dylib`，它能够拦截并修改 Steam API 调用行为，主要用于在 DLC 内容文件已存在于本地的情况下解锁 DLC 功能。

> 🤖 **本项目纯 vibecoding 生成** —— 所有代码均由 AI 辅助编写。

> ⚠️ **重要提示**：本项目**不会**从 Steam 下载任何 DLC 内容。DLC 内容文件必须已经存在于本地磁盘上，并放置在正确的游戏目录中。

## ✨ 特性

- **平台支持**：专为 macOS ARM64 (Apple Silicon) 优化
- **Proxy 模式**：通过替换原始 Steam API 库实现无缝拦截
- **Frida Gum 引擎**：使用 Frida Gum 实现高性能运行时 hook
- **灵活配置**：通过 JSON 配置文件自定义行为
- **自动导出生成**：工具自动生成 Steam API 导出符号
- **日志系统**：可选的详细日志记录，便于调试

## 🏗️ 项目结构

```
AppleSmokeAPI/
├── src/                          # 源代码
│   ├── main.cpp                  # 入口点（constructor/destructor）
│   ├── platform/                 # 平台相关代码
│   │   ├── macho_lib.cpp/hpp     # Mach-O 二进制处理
│   │   ├── dyld_utils.cpp/hpp    # dyld 动态链接器工具
│   │   └── paths.cpp/hpp         # 路径管理
│   ├── hook_engine/              # Hook 引擎
│   │   └── frida_hook.cpp/hpp    # Frida Gum hook 实现
│   ├── smoke_api/                # 核心逻辑
│   │   ├── init.cpp/hpp          # 初始化和清理
│   │   ├── config.cpp/hpp        # 配置管理
│   │   ├── cache.cpp/hpp         # 缓存系统
│   │   └── api.cpp/hpp           # API 实现
│   └── steam_api/                # Steam API 代理
│       ├── proxy_init.cpp/hpp    # 代理初始化
│       ├── steam_interfaces.cpp/hpp  # Steam 接口处理
│       └── vtable_hooks.cpp/hpp  # 虚表 hook
├── deps/                         # 第三方依赖（源码级别）
│   ├── frida-gum/                # Frida Gum devkit
│   ├── nlohmann_json/            # JSON 库
│   ├── spdlog/                   # 日志库
│   ├── cpr/                      # HTTP 请求库
│   ├── lief/                     # 二进制分析库
│   └── cxxopts/                  # 命令行参数解析
├── res/                          # 资源文件
│   ├── interface_lookup.json     # Steam 接口虚表映射
│   └── libsteam_api.dylib        # 参考用的 Steam API 库
├── scripts/                      # 辅助脚本
│   └── download-frida-gum.sh     # 下载 Frida Gum devkit
├── tools/                        # 开发工具
│   └── exports_generator/        # 自动生成代理导出符号
├── tests/                        # 测试目录
├── build/                        # 构建输出（CMake 生成）
├── CMakeLists.txt                # CMake 配置
├── .clang-format                 # 代码格式化配置
└── DEPLOYMENT.md                 # 详细部署说明
```

## 🔧 依赖项

- **CMake** >= 3.24
- **Clang/GCC** 支持 C++20
- **macOS SDK** >= 26.0 (macOS 15.0+)
- **Python 3**（用于某些脚本）

### 第三方库

| 库 | 用途 | 许可证 |
|---|---|---|
| [Frida Gum](https://frida.re/) | 运行时 hook 引擎 | BSD-3-Clause |
| [nlohmann/json](https://github.com/nlohmann/json) | JSON 序列化/反序列化 | MIT |
| [spdlog](https://github.com/gabime/spdlog) | 高性能日志 | MIT |
| [cpr](https://github.com/libcpr/cpr) | HTTP 请求 | MIT |
| [LIEF](https://lief-project.github.io/) | 二进制格式解析 | Apache-2.0 |
| [cxxopts](https://github.com/jarro2783/cxxopts) | 命令行参数 | MIT |

## 🚀 快速开始

### 1. 克隆仓库并准备依赖

```bash
git clone <repository-url>
cd AppleSmokeAPI

# 下载 Frida Gum devkit
./scripts/download-frida-gum.sh
```

### 2. 编译项目

```bash
cmake -B build .
cmake --build build -j$(sysctl -n hw.ncpu)
```

编译产物：
- `build/libsteam_api.dylib` —— 主代理库
- `build/exports_generator` —— 导出符号生成工具

### 3. 部署到游戏

详细部署步骤请参阅 [DEPLOYMENT.md](DEPLOYMENT.md)。

简要流程：
1. 备份游戏中的原始 `libsteam_api.dylib` 为 `libsteam_api_o.dylib`
2. 将编译好的 `libsteam_api.dylib` 复制到游戏目录
3. 复制 `res/interface_lookup.json` 到同一目录
4. 创建 `SmokeAPI.config.json` 配置文件
5. 对 dylib 进行 ad-hoc 签名：`codesign -s - -f libsteam_api.dylib`

## ⚙️ 配置

创建 `SmokeAPI.config.json` 文件：

```json
{
  "logging": true,
  "log_steam_http": true,
  "default_app_status": "unlocked",
  "auto_inject_inventory": true,
  "extra_inventory_items": [100, 200, 300]
}
```

### 配置项说明

| 选项 | 类型 | 默认值 | 说明 |
|---|---|---|---|
| `logging` | bool | `false` | 启用日志记录 |
| `log_steam_http` | bool | `false` | 记录 Steam HTTP 请求 |
| `default_app_status` | string | `"unlocked"` | 默认应用状态 (`unlocked`/`locked`/`original`) |
| `auto_inject_inventory` | bool | `true` | 自动注入库存项 |
| `extra_inventory_items` | array | `[]` | 额外的库存项 ID 列表 |
| `override_app_status` | object | `{}` | 按 App ID 覆盖状态 |
| `override_dlc_status` | object | `{}` | 按 DLC ID 覆盖状态 |
| `extra_dlcs` | object | `{}` | 添加额外的 DLC 定义 |

> **日志注意**：设置 `logging: true` 后，还需要设置环境变量 `SMOKEAPI_UNSAFE_LOGGING=1` 才能启用文件日志输出。

## 🛠️ 开发

### 代码格式化

项目使用 `clang-format`（Google 风格，C++20 标准）：

```bash
clang-format -i src/**/*.cpp src/**/*.hpp
```

### 添加新的 Steam API 接口支持

1. 在 `res/interface_lookup.json` 中添加接口虚表映射
2. 在 `src/steam_api/` 中实现对应的代理逻辑
3. 重新编译项目

### 导出符号生成

`exports_generator` 工具会自动分析参考 `libsteam_api.dylib` 并生成代理导出代码：

```bash
./build/exports_generator \
  --input res/libsteam_api.dylib \
  --output build/generated/proxy_exports
```

## 📋 系统要求

- **操作系统**：macOS 15.0+ (ARM64)
- **架构**：Apple Silicon
- **构建工具**：CMake 3.24+, Clang
- **目标游戏**：使用 `libsteam_api.dylib` 的 Steam 游戏

## ⚠️ 免责声明

本项目仅供学习和研究目的使用。使用本项目可能违反 Steam 服务条款或游戏许可协议。开发者不对使用本项目导致的任何后果负责，包括但不限于：

- Steam 账号被封禁
- 游戏许可被撤销
- 其他法律后果

请在使用前确保您拥有游戏的合法授权，并遵守所有适用的法律法规。

## 🙏 致谢

- [Frida](https://frida.re/) - 动态插桩工具包
- [SmokeAPI](https://github.com/acidicoala/SmokeAPI) - 原始 Windows 版本的灵感来源
- 所有贡献者和测试者

---

**注意**：本项目与 Valve Corporation、Steam 或任何游戏开发商无关。所有商标和版权属于其各自所有者。
