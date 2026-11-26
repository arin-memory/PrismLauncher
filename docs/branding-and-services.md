# Arin Launcher 独立品牌、数据隔离、自动更新与第三方 API 配置梳理

> 本文档核查自 Fork 仓库 `https://github.com/arin-memory/PrismLauncher`（提交 `50a4d18bfa49a657180d738129a11c1115358463`），并已按维护者批准的阶段 1 正式身份配置落地实施。

---

## 1. 品牌与身份配置总览（阶段 1 已批准并落地）

上游将大部分应用身份集中定义在 `CMakeLists.txt`、`program_info/CMakeLists.txt` 与 `buildconfig/BuildConfig.cpp.in`，并存在若干硬编码的 `prismlauncher` / `prism_launcher` 引用。阶段 1 已按“先中央配置、再平台打包、最后运行时清理”的顺序分步落地。

### 1.1 已确认并落地的核心配置

| 配置项 | 定义位置 | `BuildConfig` 成员 | Arin Launcher 阶段 1 正式值 |
| --- | --- | --- | --- |
| 用户可见名称 | `program_info/CMakeLists.txt` | `LAUNCHER_DISPLAYNAME` | **`Arin Launcher`** |
| 内部通用名 / 默认数据目录名 | `program_info/CMakeLists.txt` | `LAUNCHER_NAME` | **`ArinLauncher`** |
| 可执行文件名 | `CMakeLists.txt` | `LAUNCHER_APP_BINARY_NAME` | **`arinlauncher`** |
| AppID（反向域名） | `program_info/CMakeLists.txt` | `LAUNCHER_APPID` | **`io.github.arin_memory.ArinLauncher`** |
| 环境变量前缀 | `program_info/CMakeLists.txt` | `LAUNCHER_ENVNAME` | **`ARINLAUNCHER`** |
| 配置文件名 | `program_info/CMakeLists.txt` | `LAUNCHER_CONFIGFILE` | **`arinlauncher.cfg`** |
| 自定义 URL Scheme | `desktop.in` / `win_install.nsi.in` / `Info.plist.in` | `LAUNCHER_APP_BINARY_NAME` | **`arinlauncher://`**（不注册/不抢占 `prismlauncher://`） |
| 仓库地址 | `program_info/CMakeLists.txt` | `LAUNCHER_GIT` | `https://github.com/arin-memory/PrismLauncher` |
| User-Agent | `program_info/CMakeLists.txt` | `USER_AGENT` | `ArinLauncher/0.1.0-dev` |
| 独立 SemVer 版本号 | `CMakeLists.txt` / `BuildConfig` | `VERSION_MAJOR/MINOR/PATCH/PRERELEASE` | **`0.1.0-dev`**（依次演进 `0.1.0-dev` -> `0.1.0-alpha` -> `0.1.0-beta` -> `1.0.0`） |
| 上游版本与提交追溯 | `CMakeLists.txt` / `BuildConfig` | `UPSTREAM_NAME` / `UPSTREAM_VERSION` / `UPSTREAM_GIT_COMMIT` | **`Prism Launcher` / `12.0.0` / `50a4d18bfa49a657180d738129a11c1115358463`** |
| 版权声明 | `program_info/CMakeLists.txt` | `LAUNCHER_COPYRIGHT` | 追加 Arin Launcher 贡献者声明，并完整保留 Prism / PolyMC / MultiMC 历代版权 |

### 1.2 打包与系统集成文件（`program_info/`）

更改 AppID / 二进制名时，以下模板和资源文件需同步检查（而非盲目全仓替换）：

1. **Linux / Wayland / 桌面集成**：
   - `program_info/org.prismlauncher.PrismLauncher.desktop.in`：包含 `Name`、`Exec`、`Icon`、`StartupWMClass`、`MimeType`。
     - **⚠️ 硬编码风险（第 13 行）**：同时写死了 `x-scheme-handler/prismlauncher` 与 `x-scheme-handler/@Launcher_APP_BINARY_NAME@`。为避免抢占原版 Prism Launcher 协议关联，正式独立发行前应移除 `x-scheme-handler/prismlauncher`，仅保留自身 scheme（或将 `curseforge://`、`modrinth://` 设为可选关联）。
   - `program_info/org.prismlauncher.PrismLauncher.metainfo.xml.in`：包含大量硬编码的 `prismlauncher.org` 链接、截图与 OpenCollective 捐赠链接，必须全面改写为本项目独立元数据与非官方 Fork 声明。
   - `program_info/org.prismlauncher.PrismLauncher.mime.xml`、`.svg`、`_256.png`、`prismlauncher.6.scd.in`、`genicons.sh`。
2. **Windows 资源与安装包**：
   - `program_info/prismlauncher.rc.in`、`prismlauncher.manifest.in`、`prismlauncher.qrc.in`、`prismlauncher.ico`。
   - `program_info/win_install.nsi.in`：
     - 注册表安装目录：`HKCU\Software\@Launcher_CommonName@`（第 391 行）
     - 卸载键：`HKCU\Software\Microsoft\Windows\CurrentVersion\Uninstall\@Launcher_CommonName@`（第 475 行）
     - AppUserModel / 文件关联 ID：`@Launcher_CommonName@.App`（第 449 行）
     - **⚠️ 硬编码风险（第 405-407 行）**：硬编码写入 `HKCU\Software\Classes\prismlauncher`！必须移除，否则安装 Arin Launcher 会劫持用户本机原版 Prism Launcher 的协议处理器。
     - **⚠️ QML 部署缺失（第 377-388 行）**：当前 NSIS 脚本仅打包 `iconengines`、`imageformats`、`jars`、`platforms`、`styles`、`tls`，引入 QML 后需补充打包 QML 运行时模块目录。
3. **代码内硬编码位置**：
   - `launcher/main.cpp:62`：`Q_INIT_RESOURCE(prismlauncher);` 绑定资源名 `prismlauncher.qrc`。
   - `launcher/ui/dialogs/AboutDialog.cpp:57`：直接把 `BuildConfig.LAUNCHER_DISPLAYNAME` 填入 `:/documents/credits.html` 的 `"%1 Developers"` 槽位。若仅改显示名而不调整 `credits.html`，会把上游 Prism Launcher 贡献者错误归为 Arin Launcher 开发者！**必须修改关于页与致谢文本，明确区分 Arin Launcher 维护者与 Prism Launcher / PolyMC / MultiMC 上游贡献者，并标注“独立非官方 Fork”。**
   - `launcher/updater/PrismExternalUpdater.cpp:60`：硬编码 `prismlauncher_update.cfg`。
   - `launcher/Application.cpp:1082,1084,1130,1166` 与 `launcher/updater/prismupdater/PrismUpdater.cpp`：硬编码 `prism_launcher_update.log`、`.prism_launcher_update.lock`、`.prism_launcher_update.fail`、`.prism_launcher_update.success`。

### 1.3 ⚠️ 禁止擅自替换的内部兼容标识

以下标识涉及 Minecraft 启动器协议或实例数据格式兼容性，**不应**在品牌变更时盲目替换：

- `libraries/launcher/CMakeLists.txt:6` 与 `launcher/minecraft/launch/LauncherPartLaunch.cpp:129`：`org.prismlauncher.EntryPoint`（内置 Java 启动桥包名）。
- `launcher/modplatform/packwiz/Packwiz.cpp:226-373`：`x-prismlauncher-*` TOML 扩展字段（用于兼容现有 `.index/*.pw.toml` 模组元数据）。
- `launcher/Application.cpp:1042` 协议兼容导入：`prismlauncher://import` 的解析逻辑仅在收到链接时触发，与系统注册表抢占是两回事（禁止抢占系统注册表，但应用内部识别兼容导入格式可另行评估）。

---

## 2. 数据目录隔离机制（源码核实）

根据 `launcher/Application.cpp:383-419`，运行时数据目录按以下**严格优先级**解析：

1. **命令行参数**（最高优先级）：`-d <path>` / `--dir <path>`（推荐在开发与测试阶段强制使用）。
2. **环境变量**：`<LAUNCHER_NAME_UPPER>_DATA_DIR`（当前为 `PRISMLAUNCHER_DATA_DIR`；独立品牌化后变为 `ARINLAUNCHER_DATA_DIR`）。
3. **便携模式（非 macOS）**：
   - 若 `<m_rootPath>/UserData` 目录存在 -> 使用 `<m_rootPath>/UserData`（`m_portable = true`）；
   - 否则若 `<m_rootPath>/portable.txt` 文件存在 -> 使用 `<m_rootPath>`（`m_portable = true`）。
4. **默认持久化目录**：
   - Snap 环境：`SNAP_USER_COMMON`
   - 普通安装：`QStandardPaths::writableLocation(QStandardPaths::AppDataLocation) + "/.."`
     - Windows 11：`%APPDATA%\<Launcher_Name>`（原版为 `%APPDATA%\PrismLauncher`，独立品牌化后为 `%APPDATA%\ArinLauncher`）
     - Fedora Linux：`~/.local/share/<Launcher_Name>`（原版为 `~/.local/share/PrismLauncher`，独立品牌化后为 `~/.local/share/ArinLauncher`）

### 数据安全与隔离要求
- **旧版自动迁移检查**（`Application.cpp:585-594`）：上游会在启动时检测 `../../PolyMC` 与 `../../multimc` 并弹窗询问是否迁移；**不会**自动读取原版 `PrismLauncher` 数据。后续品牌化时建议明确审视 `handleDataMigration`，确保未经用户显式操作不自动复制任何第三方启动器账号凭据或原数据。
- **单实例锁隔离**（`Application.cpp:451`）：`LocalPeer` 使用 `ApplicationId::fromPathAndVersion(dataPath, version)`，只要测试数据目录独立，就不会与日常使用的原版 Prism Launcher 冲突。
- **开发阶段强制规范**：在尚未修改 `Launcher_CommonName` 的原版基线阶段，**严禁不带 `--dir` 且无 `portable.txt` 直接运行编译产物**，否则会读写 `%APPDATA%\PrismLauncher`！

---

## 3. 自动更新机制与开发期彻底禁用方法

### 3.1 上游自动更新触发条件（源码核实）

| 平台 | 控制开关位置 | 启用条件 |
| --- | --- | --- |
| Windows / Linux | `CMakeLists.txt:394-396` & `buildconfig/BuildConfig.cpp.in:79-81` & `Application.cpp:1328` | `Launcher_UPDATER_GITHUB_REPO` 非空 **且** `Launcher_BUILD_ARTIFACT` 非空 -> 编译 `${Launcher_Name}_updater` 且 `BuildConfig.UPDATER_ENABLED = true`；运行时还需更新器可执行文件存在 |
| macOS | `CMakeLists.txt:420-429` & `buildconfig/BuildConfig.cpp.in:77-78` | `MACOSX_SPARKLE_UPDATE_PUBLIC_KEY` 非空 **且** `MACOSX_SPARKLE_UPDATE_FEED_URL` 非空 -> 下载 Sparkle.framework 且 `UPDATER_ENABLED = true` |

### 3.2 开发阶段彻底禁用配置（真实禁用，而非隐藏按钮）

在 CMake 配置阶段传入以下参数：

```cmake
-DLauncher_UPDATER_GITHUB_REPO=""
-DLauncher_BUILD_ARTIFACT=""
-DMACOSX_SPARKLE_UPDATE_PUBLIC_KEY=""
-DMACOSX_SPARKLE_UPDATE_FEED_URL=""
```

**验证效果**：
- 不编译 `prismlauncher_updater` 目标；
- `BuildConfig.UPDATER_ENABLED` 编译期求值为 `false`；
- `Application::updaterEnabled()` 返回 `false`，不会实例化 `PrismExternalUpdater`，不会发起任何指向 `PrismLauncher/PrismLauncher` GitHub Releases 的更新检查；
- **不影响** Minecraft 版本元数据、资源文件、Modrinth 模组、Java 元数据等正常下载功能。

---

## 4. 第三方 API、凭据与外部服务端点清单

### 4.1 第三方凭据 / API 键（开发及独立发行必须隔离）

| CMake 变量 | 定义位置 | `BuildConfig` 字段 | 运行时读取与用户覆盖 | 置空后的行为 |
| --- | --- | --- | --- | --- |
| `Launcher_MSA_CLIENT_ID` | `CMakeLists.txt:274` | `MSA_CLIENT_ID` | `Application::getMSAClientID()`，可由设置 `MSAClientIDOverride` 覆盖 | `Application::updateCapabilities()` 清除 `SupportsMSA` 标志；界面提示微软登录不可用，用户仍可在“设置 -> API”填入自定义 Client ID；不绕过任何正版验证 |
| `Launcher_CURSEFORGE_API_KEY` | `CMakeLists.txt:280` | `FLAME_API_KEY` | `Application::getFlameAPIKey()`，可由设置 `FlameKeyOverride` / `CFKeyOverride` 覆盖 | `Application::updateCapabilities()` 清除 `SupportsFlame` 标志；CurseForge 整合包/模组浏览禁用，保留用户自定义 Key 入口 |
| `Launcher_IMGUR_CLIENT_ID` | `CMakeLists.txt:208` | `IMGUR_CLIENT_ID` | `screenshots/ImgurAPI.cpp:114,152` 直接发送 `Authorization: Client-ID ...` | 置空后截图上传至 Imgur 将鉴权失败（建议后续在 UI 层针对空 Client ID 显式禁用上传按钮并提示） |
| （无内置值） | `Application.cpp:905` | 无 | `Application::getModrinthAPIToken()` 读取用户设置 `ModrinthToken` | 保持用户自定义，不内置任何密钥 |

> **合规要求（`AGENTS.md` 第 5.1 节）**：
> - 未获得独立授权前，基线与开发构建应将上述三个上游默认键全部置空：`-DLauncher_MSA_CLIENT_ID="" -DLauncher_CURSEFORGE_API_KEY="" -DLauncher_IMGUR_CLIENT_ID=""`。
> - 微软 OAuth 2.0 认证链路（`MSAStep` -> `XboxUserStep` -> `XboxAuthorizationStep` -> `LauncherLoginStep` -> `EntitlementsStep` -> `MinecraftProfileStep`）严禁修改或绕过。注意在 `MSAStep.cpp:84`，若系统已注册自定义协议则使用 `<LAUNCHER_APP_BINARY_NAME>://oauth/microsoft`，便携版或未注册时自动回退至本地 HTTP 回调（`QOAuthHttpServerReplyHandler`）并跳转 `Launcher_LOGIN_CALLBACK_URL`。

### 4.2 外部服务端点与社区链接（`CMakeLists.txt` & `buildconfig/BuildConfig.h`）

| 分类 | CMake 变量 / 常量 | 上游默认值 | 处理策略 |
| --- | --- | --- | --- |
| **核心游戏/模组元数据（保留可用）** | `Launcher_META_URL` | `https://meta.prismlauncher.org/v1/` | **暂保留**（亦支持用户 `MetaURLOverride`）；独立长期运营前需评估自建镜像或遵守上游元数据服务条款 |
| | `Launcher_LEGACY_FMLLIBS_BASE_URL` | `https://files.prismlauncher.org/fmllibs/` | 仅用于 Minecraft <= 1.5.2 旧版 FML 依赖，支持 `LegacyFMLLibsURLOverride` |
| | `DEFAULT_RESOURCE_BASE` / `LIBRARY_BASE`（`BuildConfig.h:176-177`） | Mojang 官方域名 | **保持不变** |
| | `MODRINTH_PROD_URL` / `FLAME_BASE_URL` / `FTB_API_BASE_URL` / `ATL_API_BASE_URL` / `TECHNIC_API_BASE_URL`（`BuildConfig.h:182-201`） | 各模组平台官方 API | **保持不变**（CurseForge 需合法 Key） |
| **翻译文件服务** | `Launcher_TRANSLATION_FILES_URL` / `Launcher_TRANSLATIONS_URL` | `https://i18n.prismlauncher.org/` / Weblate | 阶段 1 可先保留或按需切换；新增 QML 词条需规划 Arin Launcher 独立翻译包 |
| **品牌与社区链接（品牌切换时须替换或清空）** | `Launcher_NEWS_RSS_URL` / `Launcher_NEWS_OPEN_URL` | `prismlauncher.org/feed/feed.xml` 等 | 独立品牌化时替换或置空，避免把上游新闻当作本项目公告 |
| | `Launcher_WIKI_URL` / `Launcher_HELP_URL` | `prismlauncher.org/wiki/...` | 替换为本项目文档或置空 |
| | `Launcher_LOGIN_CALLBACK_URL` | `https://prismlauncher.org/successful-login` | 替换为本项目回调提示页（避免跳到上游站点误导用户） |
| | `Launcher_BUG_TRACKER_URL` | `PrismLauncher/PrismLauncher/issues` | **务必替换**为本项目 Issues 地址（严禁把 Fork 问题导向上游） |
| | `Launcher_MATRIX_URL` / `Launcher_DISCORD_URL` / `Launcher_SUBREDDIT_URL` | 上游社区链接 | 品牌化时清空或替换为本项目链接 |
| **CI 发布配置** | `.github/workflows/build.yml`、`publish.yml`、`release.yml` | 上游 Azure Signing / GPG / Sparkle / Flathub | Fork 阶段禁止触发上游发布流程；后续如需 CI，须另建独立工作流且不包含上游签名凭据 |
