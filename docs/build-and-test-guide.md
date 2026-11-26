# Arin Launcher 环境核查与基线构建/测试指南

> 核查时间：2026-11-26｜核查主机：Windows 11（NT 10.0.26100.0）
> 目标上游 Fork：`https://github.com/arin-memory/PrismLauncher`（`develop` 分支提交 `50a4d18bfa49a657180d738129a11c1115358463`）

---

## 1. Windows 11 开发环境现状核查报告

以下信息均通过本机只读命令实际检测，未执行任何系统级安装或修改：

| 检查项 | 上游构建要求（核自 `CMakeLists.txt` / CI） | 本机检测结果 | 状态 |
| --- | --- | --- | --- |
| 操作系统 | Windows 10/11 x64 | Microsoft Windows NT `10.0.26100.0`（Windows 11） | ✅ 就绪 |
| 磁盘空间 | 建议源码 + vcpkg + 构建目录预留 >= 15 GB | `I:\` 可用约 309 GB，`C:\` 可用约 23.8 GB（建议将 Qt、vcpkg 缓存和构建目录放在 `I:\`） | ✅ 就绪 |
| Git | 支持 submodule | `git version 2.55.0.windows.3`（`C:\Program Files\Git\cmd\git.exe`） | ✅ 就绪 |
| C++ 编译器 | MSVC（C++23），与 Qt 6 ABI 一致 | Visual Studio 2022 Build Tools `17.14.39`，含 MSVC `14.44.35207`、Windows SDK `10.0.26100.0` | ✅ 就绪（需进入 VS 开发者环境） |
| CMake | >= 3.25（Presets >= 3.28） | VS BuildTools 内置 CMake `3.31.6-msvc6` | ✅ 就绪（在 VS 开发者环境中可用） |
| Ninja | `CMakePresets.json` 使用 `Ninja Multi-Config` | VS BuildTools 内置 Ninja `1.12.1` | ✅ 就绪（在 VS 开发者环境中可用） |
| JDK（编译内置 JAR） | **JDK 17**（`libraries/launcher` 与 `libraries/javacheck` 使用 `-source 7 -target 7`，JDK 20+ 已移除 target 7） | 已检测到两套 JDK 17：`H:\Program Files\Java\jdk-17`（17.0.10 LTS）与 `I:\android-toolchain\jdk\jdk-17.0.2`，但均**未加入 `PATH` / `JAVA_HOME`** | ⚠️ 需配置环境变量 |
| Python / 7-Zip / winget | 辅助工具 | Python `3.13.15`（`I:\DevTools\Python`）、7-Zip（`I:\DevTools\7-Zip`）、`winget` | ✅ 就绪 |
| **Qt 6 SDK** | **Qt 6 >= 6.8**（上游 CI 当前使用 `6.11.2`），MSVC 2022 64-bit；含 `NetworkAuth`、`ImageFormats`、`Qml`/`Quick`/`QuickControls2`/`QuickWidgets`、`ShaderTools` | 已安装 **Qt 6.8.3**（`I:\DevTools\Qt\6.8.3\msvc2022_64`，经 `aqtinstall` 安装于独立虚拟环境 `I:\DevTools\aqt-venv`） | ✅ 就绪 |
| **vcpkg** | Fork 仓库自带子模块 `cmake/vcpkg`，通过 `vcpkg.json` 自动编译 6 个依赖 | 已初始化并完成 15 个依赖包构建，二进制缓存位于 `I:\DevTools\vcpkg-cache` | ✅ 就绪 |
| **工作区源码状态** | 无空格路径 Fork 完整源码与子模块 | 已克隆至 `I:\arin-launcher`（`origin` + `upstream`），`develop` 保持基线纯净，开发位于 `arin/phase1-branding` | ✅ 就绪 |

### 当前基线与阶段 1 验证状态（实际执行记录）
- **原版基线编译（Qt 6.8.3 + MSVC 14.44）**：**通过**（需 2 处 Windows Qt 6.8 字符串转换兼容补丁：`launcher/DesktopServices.cpp` 与 `launcher/archive/ArchiveWriter.cpp`，因上游 CI 使用 Qt 6.11.2）。
- **单元测试（`LauncherTests` / CTest）**：**通过（23/23）**。
- **阶段 1 独立身份构建与隔离冒烟（`--dir` 与 `ARINLAUNCHER_DATA_DIR`）**：**通过**（确认 `arinlauncher.exe`、`0.1.0-dev`、`Upstream baseline: Prism Launcher 12.0.0 (50a4d18b)`、`Updates Enabled: No`、`arinlauncher.cfg`）。
- **Fedora KDE Wayland 构建与 UI 测试**：**待验证（当前无 Linux 环境）**。

---

## 2. 第一步：安全接入 Fork 源码（不覆盖现有 `README.md` / `AGENTS.md` / `docs/`）

> **重要提醒**：`https://github.com/arin-memory/PrismLauncher` 当前处于上游 `develop` 提交 `50a4d18`，其中已有上游原版 `README.md`。若直接克隆或硬检出，会覆盖你已编写的 Arin Launcher `README.md`！请按以下安全步骤操作。

### 操作说明
- **适用平台**：Windows 11（PowerShell）
- **工作目录**：`I:\`（先克隆到新目录或安全合并，**推荐方案 A：独立干净克隆后迁入自定义文档**，最安全、可随时回退）

#### 推荐方案 A：克隆到 `I:\arin-launcher-repo` 并迁入现有文档（推荐，避免目录空格引发部分工具链异常）

> 注：Windows + CMake + vcpkg + Java 工具链在路径含空格（如 `I:\arin launcher`）时偶尔会触发第三方脚本转义问题；使用无空格路径 `I:\arin-launcher` 可显著降低构建坑点。

```powershell
# 1. 克隆你的 Fork 仓库（连同 libnbtplusplus 和 cmake/vcpkg 子模块）
Set-Location I:\
git clone --recurse-submodules https://github.com/arin-memory/PrismLauncher.git arin-launcher

# 2. 进入仓库，添加 Prism 官方上游 remote（仅用于只读追踪，不推送）
Set-Location I:\arin-launcher
git remote add upstream https://github.com/PrismLauncher/PrismLauncher.git
git remote -v

# 3. 创建独立开发分支（不要直接在 develop 上改动，保留 develop 作为纯净上游基线！）
git checkout -b arin/init-docs

# 4. 将现有文档复制到仓库中（保留原文件夹 I:\arin launcher 作为备份）
Copy-Item "I:\arin launcher\AGENTS.md" "I:\arin-launcher\AGENTS.md"
Copy-Item "I:\arin launcher\README.md" "I:\arin-launcher\README.md"
Copy-Item "I:\arin launcher\docs" "I:\arin-launcher\docs" -Recurse

# 5. 检查状态（应看到 AGENTS.md、docs/ 为新增，README.md 为修改）
git status --short
```

- **预期结果**：`origin` 指向 `arin-memory/PrismLauncher`，`upstream` 指向 `PrismLauncher/PrismLauncher`；`develop` 分支保持纯净未改动，`arin/init-docs` 分支保存你的文档；`libraries/libnbtplusplus` 与 `cmake/vcpkg` 子模块已就绪。
- **回退方法**：原目录 `I:\arin launcher` 未被修改，若不满意直接删除 `I:\arin-launcher` 即可完全回退。

---

## 3. 第二步：安装 Windows 11 缺失依赖（Qt 6）

遵循上游 `CMakeLists.txt`（要求 `Qt6 >= 6.8`）与 CI 矩阵（`Qt 6.11.2`，MSVC 2022 x64 ABI），推荐安装 **Qt 6.8 LTS（如 6.8.3）或 Qt 6.11.2（与上游 CI 完全一致）**。

> **双平台版本对齐建议**：先确认目标 Fedora 版本软件源提供的 Qt 6 版本（例如 Fedora 41/42/43 仓库中的 `qt6-qtbase-devel` 版本，通常为 6.8 / 6.9 / 6.10）。在 `AGENTS.md` 第 4.2 节约束下，代码中仅使用两端共同支持的 Qt 6 API（最低以 `6.8` 为准）。

### 方式一：Qt 官方在线安装器（图形化，最直观）
1. 下载 Qt Online Installer，建议安装目录设为 **`I:\DevTools\Qt`**（避免占用空间仅剩 23 GB 的 `C:\` 盘）。
2. 选择 Qt 版本（例如 `Qt 6.8.3` 或 `Qt 6.11.2`）下勾选：
   - **MSVC 2022 64-bit**（必选，与本机 VS 2022 BuildTools ABI 匹配）
   - **Additional Libraries -> Qt Network Authorization**（`Qt6::NetworkAuth`，上游必选）
   - **Additional Libraries -> Qt Image Formats**（`qtimageformats`，WebP 等图标/皮肤格式需要）
   - **Additional Libraries -> Qt Shader Tools**（`qtshadertools`，QML 特效/自定义着色器需要）
   - Qt Quick / Qt Quick Controls 2 / Qt Quick Widgets 包含在主 MSVC 2022 64-bit 组件中。

### 方式二：使用 `aqtinstall` 命令行免账号安装（与上游 CI 同源）
- **工作目录**：任意（安装目标目录 `I:\DevTools\Qt`）
- **适用平台**：Windows 11 PowerShell

```powershell
# 建议先安装到独立虚拟环境，避免污染系统 Python
& "I:\DevTools\Python\python.exe" -m venv I:\DevTools\aqt-venv
& "I:\DevTools\aqt-venv\Scripts\pip.exe" install aqtinstall

# 安装 Qt 6.8.3（或 6.11.2）MSVC 2022 x64 及必需附加模块（示例以 6.8.3 为例，可按需换为 6.11.2）
& "I:\DevTools\aqt-venv\Scripts\aqt.exe" install-qt windows desktop 6.8.3 win64_msvc2022_64 `
    --outputdir I:\DevTools\Qt `
    -m qtimageformats qtnetworkauth qtshadertools
```

- **预期结果**：生成 `I:\DevTools\Qt\6.8.3\msvc2022_64\lib\cmake\Qt6\Qt6Config.cmake`。
- **回退方法**：删除 `I:\DevTools\Qt` 与 `I:\DevTools\aqt-venv` 即可，不修改系统注册表。

---

## 4. 第三步：Windows 11 原版基线构建与独立测试环境

> **合规红线**：构建基线时必须传入空 API Key 与空更新器参数，且在独立构建目录与独立测试数据目录中运行，绝不接触 `%APPDATA%\PrismLauncher`。

### 4.1 进入 MSVC x64 开发环境并设置会话级环境变量

- **适用平台**：Windows 11 PowerShell
- **工作目录**：`I:\arin-launcher`（请先切换回纯净 `develop` 分支以验证**未改动上游基线**：`git checkout develop`）

```powershell
# 1. 导入 VS 2022 Build Tools x64 环境（仅影响当前 PowerShell 会话）
Import-Module "C:\Program Files (x86)\Microsoft Visual Studio\2022\BuildTools\Common7\Tools\Microsoft.VisualStudio.DevShell.dll"
Enter-VsDevShell -VsInstallPath "C:\Program Files (x86)\Microsoft Visual Studio\2022\BuildTools" -SkipAutomaticLocation -DevCmdArguments "-arch=x64 -host_arch=x64"

# 2. 设置 JDK 17 与 Qt 6 路径（请按实际安装的 Qt 版本号修改 6.8.3）
$env:JAVA_HOME = "H:\Program Files\Java\jdk-17"
$env:Qt6_DIR   = "I:\DevTools\Qt\6.8.3\msvc2022_64"
$env:PATH      = "$env:JAVA_HOME\bin;$env:Qt6_DIR\bin;$env:PATH"

# 3. 建议将 vcpkg 下载与二进制缓存放到 I: 盘（保护 C: 盘空间）
$env:VCPKG_DOWNLOADS            = "I:\DevTools\vcpkg-downloads"
$env:VCPKG_DEFAULT_BINARY_CACHE = "I:\DevTools\vcpkg-cache"
New-Item -ItemType Directory -Force -Path $env:VCPKG_DOWNLOADS, $env:VCPKG_DEFAULT_BINARY_CACHE | Out-Null

# 4. 验证工具链就绪
cmake --version
ninja --version
cl
javac -version
```

### 4.2 配置与编译原版基线（禁用上游更新器与默认第三方 API Key）

首次配置时，vcpkg 子模块会先引导编译 `vcpkg.exe` 并自动编译 `vcpkg.json` 中的 6 个 C++ 依赖，约需 5-15 分钟（后续有缓存会大幅提速）。

```powershell
# 独立构建目录：I:\arin-launcher-build\baseline-msvc
cmake --preset default `
    -B "I:\arin-launcher-build\baseline-msvc" `
    -D VCPKG_HOST_TRIPLET=x64-windows `
    -D VCPKG_TARGET_TRIPLET=x64-windows `
    -D Launcher_MSA_CLIENT_ID="" `
    -D Launcher_CURSEFORGE_API_KEY="" `
    -D Launcher_IMGUR_CLIENT_ID="" `
    -D Launcher_UPDATER_GITHUB_REPO="" `
    -D Launcher_BUILD_ARTIFACT=""

# 编译 Debug（或 RelWithDebInfo）配置
cmake --build "I:\arin-launcher-build\baseline-msvc" --config Debug --parallel
```

- **预期结果**：
  - 在 `I:\arin-launcher-build\baseline-msvc\Debug\` 生成 `prismlauncher.exe`、`prismlauncher_filelink.exe`、`LauncherTests.exe`；
  - 在 `I:\arin-launcher-build\baseline-msvc\jars\` 生成 `NewLaunch.jar`、`NewLaunchLegacy.jar`、`JavaCheck.jar`；
  - **不会**生成 `prismlauncher_updater.exe`（验证更新器已真实禁用）。
- **回退/清理方法**：直接删除 `I:\arin-launcher-build\baseline-msvc` 目录，不影响源码树。

### 4.3 运行单元测试（CTest）

```powershell
ctest --test-dir "I:\arin-launcher-build\baseline-msvc" -C Debug --output-on-failure
```

- **预期结果**：`tests/CMakeLists.txt` 中 23 个单元测试项（`FileSystem`、`GZip`、`GradleSpecifier`、`MojangVersionFormat`、`Library`、`ResourceFolderModel`、`Task`、`INIFile`、`JavaVersion`、`Packwiz`、`Index`、`Version`、`ModrinthUrl`、`MetaComponentParse`、`CatPack`、`XmlLogs`、`Commandline` 等）全部通过。

### 4.4 建立独立测试数据目录并执行离线冒烟测试

```powershell
# 创建与日常 Prism 数据完全隔离的测试目录
$testData = "I:\arin-launcher-testdata\baseline"
New-Item -ItemType Directory -Force -Path $testData | Out-Null

# 强制通过 --dir 指定测试数据目录启动（注意：需确保 Qt6 bin 与 vcpkg DLL 在 PATH 中）
$vcpkgBin = "I:\arin-launcher-build\baseline-msvc\vcpkg_installed\x64-windows\debug\bin"
$env:PATH = "$vcpkgBin;$env:Qt6_DIR\bin;$env:PATH"

& "I:\arin-launcher-build\baseline-msvc\Debug\prismlauncher.exe" --dir $testData
```

**冒烟检查项**：
1. 首次启动进入 Setup Wizard（语言 -> Java -> 主题），确认不触发自动登录（因 `Launcher_MSA_CLIENT_ID` 已置空）。
2. 检查 `$testData\logs\PrismLauncher-0.log`：
   - `Work dir after adjustment` 必须为 `I:/arin-launcher-testdata/baseline`；
   - `Updates Enabled : No`；
   - 未触碰 `%APPDATA%\PrismLauncher`。
3. 正常显示主窗口，可关闭并干净退出（无后台残留进程）。

---

## 5. Fedora KDE Wayland 构建与测试参考（待验证）

> 以下命令依据上游 `CMakeLists.txt`、`.github/actions/setup-dependencies/linux/action.yml` 与 Fedora 软件源惯例整理；**当前无 Fedora 实机，标注为待验证**，待在 Fedora KDE 设备上实际构建后补录精确版本号。

### 5.1 建议系统依赖（Fedora DNF，优先使用系统包而非 vcpkg）

```bash
sudo dnf install -y \
    git cmake ninja-build gcc-c++ pkgconf-pkg-config \
    extra-cmake-modules scdoc \
    java-17-openjdk-devel \
    qt6-qtbase-devel qt6-qtbase-private-devel qt6-qtnetworkauth-devel \
    qt6-qt5compat-devel qt6-qtimageformats qt6-qtsvg-devel \
    qt6-qtdeclarative-devel qt6-qtshadertools-devel qt6-qtwayland \
    libarchive-devel zlib-devel tomlplusplus-devel cmark-devel qrencode-devel \
    gamemode-devel
```

### 5.2 Fedora 独立构建与隔离冒烟（不依赖 vcpkg 子模块）

```bash
# 在 Fedora 设备独立克隆并初始化 libnbtplusplus 子模块
git clone https://github.com/arin-memory/PrismLauncher.git ~/dev/arin-launcher
cd ~/dev/arin-launcher
git submodule update --init libraries/libnbtplusplus

# 独立构建目录 + 置空上游凭据与更新器
cmake -G Ninja -B ../arin-launcher-build/baseline-linux \
    -DCMAKE_BUILD_TYPE=RelWithDebInfo \
    -DLauncher_MSA_CLIENT_ID="" \
    -DLauncher_CURSEFORGE_API_KEY="" \
    -DLauncher_IMGUR_CLIENT_ID="" \
    -DLauncher_UPDATER_GITHUB_REPO="" \
    -DLauncher_BUILD_ARTIFACT=""

cmake --build ../arin-launcher-build/baseline-linux --parallel
ctest --test-dir ../arin-launcher-build/baseline-linux --output-on-failure

# 独立测试数据目录（验证原生 Wayland 后端）
mkdir -p ~/dev/arin-launcher-testdata/baseline
QT_QPA_PLATFORM=wayland ../arin-launcher-build/baseline-linux/prismlauncher \
    --dir ~/dev/arin-launcher-testdata/baseline
```

### 5.3 双平台同步纪律
- Windows 11 与 Fedora 仅通过 Git 同步源码；**绝不**跨平台共享 `build/`、`vcpkg_installed/`、测试数据目录或任何个人 `CMakeUserPresets.json`。
- 不在云盘目录中同时打开两台设备的活跃工作区。
