# AppleSmokeAPI 部署说明

本文档说明当前这套 **AppleSmokeAPI + Crusader Kings III（macOS ARM64）** 的可用部署流程。

## 适用范围

- 目标平台：macOS ARM64
- 目标游戏：Crusader Kings III
- 工作模式：仅支持 Proxy 模式（替换 `libsteam_api.dylib`）

## 重要说明

- 本项目**不会**从 Steam 下载 DLC depot 内容。
- DLC 内容文件必须已经存在于本地，并放在游戏的 `game/dlc/` 目录下。
- 当前可用方案依赖两部分同时成立：
  - Steam API hook / 接口接管逻辑正常工作
  - 真实 DLC 内容文件已经存在于磁盘中

## 本次部署使用的路径

项目根目录：

```text
/Users/gaoyucan/work/s1nk/opensource/SmokeAppleAPI/AppleSmokeAPI
```

CK3 安装目录：

```text
/Users/gaoyucan/Library/Application Support/Steam/steamapps/common/Crusader Kings III
```

CK3 app bundle 中的 Frameworks 目录：

```text
/Users/gaoyucan/Library/Application Support/Steam/steamapps/common/Crusader Kings III/binaries/ck3.app/Contents/Frameworks
```

---

## 1. 编译 AppleSmokeAPI

在项目根目录执行：

```bash
cmake -B build .
cmake --build build -j$(sysctl -n hw.ncpu)
```

编译产物为：

```text
AppleSmokeAPI/build/libsteam_api.dylib
```

---

## 2. 准备运行时资源

部署后的 Frameworks 目录中应包含以下文件：

- `libsteam_api.dylib` —— AppleSmokeAPI 编译产物
- `libsteam_api_o.dylib` —— CK3 原始 Steam API dylib 备份
- `interface_lookup.json`
- `SmokeAPI.config.json`

### 2.1 备份原始库

原始文件位置：

```text
.../Frameworks/libsteam_api.dylib
```

请将原始文件保留或重命名为：

```text
.../Frameworks/libsteam_api_o.dylib
```

### 2.2 interface lookup 文件

使用：

```text
AppleSmokeAPI/res/interface_lookup.json
```

复制到：

```text
.../Frameworks/interface_lookup.json
```

### 2.3 配置文件

创建或更新：

```text
.../Frameworks/SmokeAPI.config.json
```

示例内容：

```json
{
  "logging": true,
  "log_steam_http": true,
  "default_app_status": "unlocked",
  "auto_inject_inventory": true,
  "extra_inventory_items": [100, 200, 300]
}
```

说明：

- 仅设置 `logging: true` 并不会自动启用文件日志。
- 当前清理后的版本需要额外设置环境变量 `SMOKEAPI_UNSAFE_LOGGING=1` 才会真正启用 spdlog 文件日志。

---

## 3. 部署 hook 动态库

把编译好的 dylib 复制到 CK3 的 Frameworks 目录：

```bash
cp "/Users/gaoyucan/work/s1nk/opensource/SmokeAppleAPI/AppleSmokeAPI/build/libsteam_api.dylib" \
  "/Users/gaoyucan/Library/Application Support/Steam/steamapps/common/Crusader Kings III/binaries/ck3.app/Contents/Frameworks/libsteam_api.dylib"
```

然后做 ad-hoc 签名：

```bash
codesign -s - -f \
  "/Users/gaoyucan/Library/Application Support/Steam/steamapps/common/Crusader Kings III/binaries/ck3.app/Contents/Frameworks/libsteam_api.dylib"
```

---

## 4. 同步 DLC 内容文件

如果你已经有本地 DLC 内容树，需要把它同步到 live CK3 安装目录。

本次使用的源目录示例：

```text
/Users/gaoyucan/work/s1nk/opensource/SmokeAppleAPI/game/dlc/
```

同步命令：

```bash
rsync -a "/Users/gaoyucan/work/s1nk/opensource/SmokeAppleAPI/game/dlc/" \
  "/Users/gaoyucan/Library/Application Support/Steam/steamapps/common/Crusader Kings III/game/dlc/"
```

同步后，目标目录中应能看到类似这些 DLC 目录：

- `dlc014_ep3/`
- `dlc022_ep4/`
- `dlc029_mp1/`

每个 DLC 目录中应至少包含：

- `.dlc` 描述文件
- 以及对应的内容目录，例如 `gfx/`、`music/`、`sound/` 等

---
