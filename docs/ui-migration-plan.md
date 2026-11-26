# Arin Launcher 渐进式 UI 重构计划与跨平台测试方案

> 本计划严格遵循 `AGENTS.md` 第 4、7、8、9 节约束：采用 **Qt 6 + Qt Quick + QML** 渐进式重构路线，保留原有核心能力与兼容数据格式，每阶段均具备独立构建验证、功能等价回归与回退路径。

---

## 1. 重构总原则

1. **先基线，后改造**：未完成原版上游基线编译与非联网冒烟测试前，不进入大规模 UI 代码编写。
2. **混合共存，逐域替换**：迁移期间保留 `QApplication` 与 `launcher/ui/` 原有 Qt Widgets 路径，并通过启动参数（如 `--legacy-ui`）或设置项保留可回退开关；仅当某页面功能等价与回归测试全部通过后，再移除对应旧界面。
3. **核心零破坏**：不修改 `accounts.json`、`instance.cfg`、Minecraft 启动参数生成、微软 OAuth 2.0 认证链路与 `Packwiz` 元数据格式。
4. **平台特效隔离**：先保证通用不透明界面清晰、美观、可读、支持深浅色与高 DPI，再将 Windows 11（Mica/Acrylic）与 KDE Wayland（KWin blur）封装为可选增强层，并默认提供关闭与回退方案。
5. **部署同步验证**：每次新增 QML 模块或资源后，同步验证 `windeployqt`（移除 `--no-quick-import` 限制）与独立发行目录启动，杜绝“开发机能跑、打包就缺 QML 插件”。

---

## 2. 分阶段实施路线图

### 阶段 0：项目初始化与原版基线验收（当前阶段）
- **目标**：明确架构与耦合边界，完成 Windows 11 环境搭建、Fork 源码安全接入、原版无改动基线构建、CTest 与隔离数据目录冒烟测试。
- **交付物**：
  - `docs/architecture-analysis.md`、`docs/branding-and-services.md`、`docs/build-and-test-guide.md`、`docs/ui-migration-plan.md`（已完成）
  - 本机 Qt 6 安装与纯净 `develop` 基线编译通过、23 项 CTest 通过、独立 `--dir` 启动成功（待维护者安装 Qt 6 并接入源码后执行）
- **验收门槛**：原版基线日志确认 `Updates Enabled: No` 且未写入 `%APPDATA%\PrismLauncher`。

### 阶段 1：独立身份方案确认 + QML 最小原型（不替代主界面）
- **前置审批**：维护者确认独立 `Launcher_CommonName`、`Launcher_APP_BINARY_NAME`、`Launcher_AppID`、版本号规则及临时/正式 Logo 方案。
- **工程范围**：
  - 在 `CMakeLists.txt` 新增 `Qt6` 组件：`Qml`、`Quick`、`QuickControls2`、`QuickWidgets`（保持最低版本 `Qt6 6.8`，两端兼容）；
  - 新建 `launcher/qml/` 模块（`qt_add_qml_module`，URI `Arin.UI`）；
  - 实现最小只读适配层：`InstanceListModel`（只读包装 `InstanceList`）、`IconImageProvider`、`ThemeBridge`（深浅色感知）；
  - 通过显式开关（如 `--qml-preview` 或主窗口内可切换入口）展示最小原型：真实实例列表、搜索过滤、选中态、基础导航栏、点击“启动/编辑”桥接至原 C++ 槽；
  - 完整保留原有 `MainWindow` 默认路径。
- **验收门槛**：
  - 真实加载测试数据目录中的虚拟实例与图标；
  - 原有 Widgets 主界面行为零回归；
  - `windeployqt` 独立目录运行原型不报 QML module missing 错误。

### 阶段 2：设计系统（Design System）与基础组件库
- **目标**：建立 Arin Launcher 统一视觉规范，消除硬编码样式。
- **工程范围**：
  - 集中式 `Theme.qml` 设计令牌：语义化色彩（亮/暗两套）、字号阶梯、间距、圆角、阴影/边框、动效时长（尊重系统“减少动画”偏好）；
  - 通用组件库（`ArinButton`、`ArinCard`、`ArinTextField`、`ArinIconButton`、`ArinBadge`、`ArinListItem`、`ArinEmptyState`、`ArinProgressBar`、`ArinToast`）；
  - 全组件覆盖键盘 Tab 导航、清晰焦点环（Focus Ring）、`Accessible.name`/`role`、WCAG AA 对比度与 `qsTr()` 国际化接入；
  - 落地 `PlatformWindowBridge`：支持不透明默认模式 + 可选 Win11/KDE 窗口背景材质骨架（先作为实验开关）。
- **验收门槛**：组件展示页在 Windows 11（100%/125%/150% 缩放）与 Fedora KDE Wayland 下对比度、焦点、深浅色切换与中文/英文切换正常。

### 阶段 3：主界面与实例网格迁移（首个核心可用里程碑）
- **目标**：以独立 QML `ApplicationWindow` 替代 `MainWindow` 作为默认主界面，保留 `--legacy-ui` 回退。
- **工程范围**：
  - 实现 `InstanceActionController`、`AccountBridge`、`TaskCenterModel`、`LauncherBridge`；
  - 抽离 `MainWindow::processURLs()` 到无 Widgets 依赖的 `ImportUrlRouter`（保持 `curseforge://`、`modrinth://`、`oauth` 回调及拖放导入 100% 兼容）；
  - 完整实现主壳布局：左侧导航/分组栏、顶部搜索与全局操作栏、高性能虚拟化实例网格（`GridView`/`ListView` + 分组折叠/排序/右键菜单/拖放导入）、底部或右侧选中实例快捷面板、左下角账号切换入口、非阻塞任务进度浮层；
  - 尚未迁移的功能（新建实例、实例属性编辑、全局设置、账号管理、皮肤管理、关于页）通过桥接安全打开原有 Widgets 对话框。
- **验收门槛**：主界面高频操作（浏览/搜索/分组/选择/启动/终止/复制/删除与撤销回收站/打开目录/拖放导入）与原版完全等价，空闲 CPU/内存占用不劣于基线。

### 阶段 4：实例详情、模组/资源与日志页面迁移
- **目标**：逐步替代 `InstanceWindow`（版本组件、模组、资源包、光影、数据包、存档、截图、服务器、日志、笔记、实例设置）。
- **工程范围**：
  - 为 `ResourceFolderModel` / `ModFolderModel` / `WorldList` / `LogModel` 建立与 `QTreeView` 解耦的 QML 代理模型；
  - 优先迁移高频子页：实例概览 & 启动控制台（虚拟化 `ListView` 展示 `LogModel`，支持级别过滤、搜索、自动滚动与日志脱敏上传）、模组列表与启停/删除/更新检查、版本组件管理；
  - 将 `LaunchController` 内部的同步模态弹窗通过 `ILaunchInteractionHandler` 接口解耦，使账号选择、离线名称输入、启动进度在 QML 下拥有原生一致体验（核心认证步骤不改）。
- **验收门槛**：大型模组包（200+ Mods）加载与滚动流畅、不阻塞 UI 线程，实例编辑保存与游戏启动日志零回归。

### 阶段 5：新建实例、模组市场、全局设置与首次向导迁移
- **目标**：迁移 `NewInstanceDialog`（含 Modrinth / CurseForge 等平台浏览）、全局设置页（`Launcher`、`Appearance`、`Java`、`Minecraft`、`Accounts`、`API`、`Proxy`、`Language`）、`SetupWizard` 与 `AboutDialog`。
- **关键约束**：
  - `AboutDialog` 必须清晰呈现非官方 Fork 声明、GPL-3.0-only 许可、Arin Launcher 与 Prism/PolyMC/MultiMC 贡献者署名；
  - `APIPage` 与 `AccountListPage` 完整保留用户自定义 Client ID / API Key 与合法微软 OAuth 2.0 流程，不在 QML 存储或打印任何 Token；
  - 当所有 Widgets 依赖确认清零且回归通过后，再评估移除遗留 `launcher/ui/` 并精简 `Qt6::Widgets` 依赖。

### 阶段 6：独立发行与发布门槛检查
- 完成独立 Logo、图标集、Windows NSIS/便携包、Linux Flatpak/AppImage/RPM 打包验证；
- 核实 GPL-3.0-only 修改声明、第三方资源许可、协议关联无抢占、数据隔离、无上游凭据残留、无上游自动更新通道；
- 双端完整回归通过后，经维护者批准方可发布首个版本。

---

## 3. Windows 11 / Fedora KDE Wayland 跨平台测试与回归方案

### 3.1 平台验证矩阵

| 测试维度 | Windows 11（主开发平台） | Fedora KDE Wayland（共同目标平台） |
| --- | --- | --- |
| 工具链 | MSVC 2022 x64 + Ninja Multi-Config + vcpkg + Qt 6（>= 6.8） | GCC/Clang + Ninja + 系统包（DNF）+ Qt 6（>= 6.8） |
| 图形后端检查 | Qt RHI 默认（Direct3D 11/12）与软件/OpenGL 回退验证 | Wayland 原生（`QT_QPA_PLATFORM=wayland`），OpenGL / Vulkan 渲染检查 |
| 高 DPI 与多屏 | 100% / 125% / 150% 缩放，双屏不同 DPI 拖动窗口 | KDE 分数缩放（125% / 150%）、多屏切换、无模糊与裁剪 |
| 窗口与桌面集成 | 窗口最大化/贴靠、系统深浅色切换、窗口材质开关与不透明回退 | Wayland 窗口装饰/拖拽、任务栏图标（`desktopFileName` = AppID）、KWin blur 可选与回退 |
| 输入与系统交互 | 中文输入法（IME 候选框定位）、剪贴板、原生文件选择器、`QDesktopServices` 打开目录/链接 | Wayland 下 Fcitx5/IBus 中文输入法、剪贴板、XDG Desktop Portal 文件选择、URL 打开 |
| 打包独立运行 | `cmake --install` + `windeployqt` 产物在干净无 Qt 环境变量目录运行 | 独立安装前缀或 AppImage 运行，确认无缺失 QML 插件与 `.so` |

### 3.2 每阶段核心回归测试清单

所有测试均须在**独立测试数据目录**与**测试实例**下执行，严禁操作日常 Prism 数据与真实账号凭据；每次报告必须逐项标明：`通过` / `失败` / `未运行` / `不适用` / `待验证（缺 Linux 环境）`。

| 编号 | 回归模块 | 检查要点 |
| --- | --- | --- |
| R01 | 单元测试 | `ctest` 全量运行 `LauncherTests`（23 项）全部通过 |
| R02 | 数据与更新隔离 | `--dir` 独立目录生效；日志确认 `Updates Enabled: No`；原版 Prism 目录零改动 |
| R03 | 启动与首次向导 | 冷启动速度正常，向导完成或跳过后主界面正常加载，关闭后无残留进程 |
| R04 | 实例管理 | 实例展示、搜索、分组创建/重命名/折叠、新建测试实例、编辑、复制、重命名、删除与撤销回收站 |
| R05 | 游戏启动与日志 | 合法 Demo/测试启动流程（真实在线认证仅由维护者在独立环境授权测试）、实时日志流、异常退出与强制终止 |
| R06 | 账号与 API 能力位 | 无默认 MSA/CurseForge Key 时明确展示不可用；用户自定义 API 配置可正常保存与读取；核心认证流程未改动 |
| R07 | 模组与资源管理 | 本地模组添加/启停/删除、拖放 `.jar`/`.mrpack`/`.zip` 导入、下载进度条与取消操作 |
| R08 | Java 与网络代理 | Java 自动检测/手动路径选择、HTTP/SOCKS5/系统代理设置保存与生效、断网错误提示友好且不卡死 UI |
| R09 | 主题、缩放与无障碍 | 深浅色切换、语言切换（含 QML `retranslate()`）、键盘导航、焦点状态、125%/150% 高 DPI 显示 |
| R10 | 跨平台与打包 | Windows 11 与 Fedora KDE Wayland 各自独立编译通过；独立部署目录无外部 Qt 依赖即可启动 |

---

## 4. 关键风险与缓解策略

| 风险 | 影响 | 缓解措施 |
| --- | --- | --- |
| **`LaunchController` 同步弹窗阻塞** | 直接在 QML 触发启动时，若无 `QWidget*` 宿主窗口，模态关系和焦点容易错乱 | 阶段 1-3 保持宿主窗口桥接或 `QQuickWidget` 过渡；阶段 4 引入异步 `ILaunchInteractionHandler` 彻底解耦 |
| **`windeployqt` 默认带 `--no-quick-import`** | 开发环境可运行，但打包后 QML 界面白屏或崩溃 | 阶段 1 引入 QML 模块时即同步移除 `--no-quick-import` 并修改 NSIS/Linux 打包脚本，把“干净目录启动”作为硬验收项 |
| **Windows / Fedora Qt 6 次版本不一致** | 使用 Windows 新版 Qt 6.11 API 导致 Fedora 系统包（如 6.8/6.9）编译失败 | 以 `CMakeLists.txt` 的 `Qt6 6.8` 为公共最低基线，限制 QML import 版本与新 API 使用，并尽快建立双端 CI |
| **路径含空格（`I:\arin launcher`）** | vcpkg / CMake / Java 工具链在少数构建脚本中易因空格报错 | 推荐将实际 Git 源码仓库与构建目录放在无空格路径（如 `I:\arin-launcher` 与 `I:\arin-launcher-build`） |
| **品牌切换误伤上游署名或劫持原版协议** | 违反 GPL / 上游礼仪，或覆盖用户原版 Prism 的 `prismlauncher://` 关联 | 严格按 `docs/branding-and-services.md` 逐项清单变更，移除 NSIS/`.desktop` 中的硬编码 `prismlauncher` 协议注册，保留完整历代版权与非官方 Fork 声明 |
