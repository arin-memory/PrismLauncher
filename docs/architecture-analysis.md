# Arin Launcher 架构分析与 C++/QML 适配层设计

> 本文档基于 Fork 仓库 `https://github.com/arin-memory/PrismLauncher` 的 `develop` 分支提交 `50a4d18bfa49a657180d738129a11c1115358463`（`fix(NotesPage): load notes as plain text (#6548)`）源码核实编写。所有文件路径、类名、宏与依赖关系均直接核对自该提交源码。

---

## 1. 仓库顶层结构与构建目标概览

### 1.1 目录结构

| 目录 / 文件 | 职责说明 |
| --- | --- |
| `CMakeLists.txt`、`CMakePresets.json` | 顶层 CMake 构建入口，要求 CMake >= 3.25（Presets >= 3.28）、C++23、C11、Qt 6 >= 6.8、ECM（Extra CMake Modules） |
| `vcpkg.json`、`cmake/vcpkg`（子模块） | C++ 第三方依赖清单（`cmark`、`ecm`、`libarchive`、`libqrencode`、`tomlplusplus`、`zlib`，MinGW 额外含 `cppwinrt`） |
| `buildconfig/` | 编译期配置注入（`BuildConfig.h`、`BuildConfig.cpp.in`），汇总版本、品牌、URL、API 键、更新器开关 |
| `program_info/` | 品牌与打包元数据（AppID、图标、`.desktop`、`.metainfo.xml`、`.mime.xml`、Windows `.rc`/`.manifest`/`win_install.nsi.in`、man page） |
| `libraries/` | 内置子库：`libnbtplusplus`（子模块）、`launcher`（Java 启动桥 `NewLaunch.jar` / `NewLaunchLegacy.jar`）、`javacheck`（`JavaCheck.jar`）、`rainbow`、`LocalPeer`、`murmur2`、`qdcss` |
| `launcher/` | 核心与 UI 主体源码（共 1506 个文件，其中 `launcher/ui/` 占 369 个文件，含 63 个 `.ui` Qt Designer 表单） |
| `tests/` | 基于 `Qt6::Test` 的单元测试（23 个测试源文件，合并编译为单驱动 `LauncherTests`） |
| `.github/` | 上游 CI/CD 工作流（含 Windows MSVC/MinGW、Linux、macOS 依赖安装、构建与打包逻辑） |

### 1.2 主要编译产物（`launcher/CMakeLists.txt`）

1. **`Launcher_logic`（静态库）**：将 `LOGIC_SOURCES`（业务核心）与 `LAUNCHER_SOURCES`（`Application` 及全部 Qt Widgets UI）打包在同一个静态库中，并链接 `Qt6::Widgets`、`Qt6::Core`、`Qt6::Gui`、`Qt6::Network`、`Qt6::NetworkAuth`、`Qt6::OpenGL`、`Qt6::Xml`、`Qt6::Concurrent`（Linux 可选 `Qt6::DBus`）。
2. **`${Launcher_Name}`（主可执行文件，默认输出名 `prismlauncher`）**：由 `launcher/main.cpp` 链接 `Launcher_logic` 生成。
3. **`${Launcher_Name}_updater`（可选，独立更新器）**：仅当非 Apple 平台且 `Launcher_UPDATER_GITHUB_REPO` 与 `Launcher_BUILD_ARTIFACT` 均非空时编译（`CMakeLists.txt:394`）。
4. **`${Launcher_Name}_filelink`（Windows 默认编译）**：提权辅助工具（`requireAdministrator`），用于处理符号链接等需要管理员权限的文件操作。
5. **`LauncherTests`（测试驱动）**：直接链接 `Launcher_logic` 与 `Qt6::Test`。

---

## 2. 启动入口与 `Application` 生命周期

### 2.1 `launcher/main.cpp` 执行顺序

1. Windows 下通过 `console::WindowsConsoleGuard` 挂载控制台标准 I/O。
2. 设置 `QPixmapCache::setCacheLimit(1024 * 20)`。
3. 构造全局 `Application app(argc, argv)`（`Application` 直接继承 `QApplication`）。
4. 根据 `app.status()`：
   - `StartingUp` / `Initialized`：通过 `Q_INIT_RESOURCE(...)` 注册内嵌资源（`multimc`、`backgrounds`、`documents`、`prismlauncher`、各图标主题、`shaders`），然后调用 `app.exec()` 进入 Qt Widgets 事件循环。
   - `Succeeded` 返回 `0`（例如单实例重定向已发送消息给已有进程后退出），`Failed` 返回 `1`。

### 2.2 `Application` 构造函数内部流程（`launcher/Application.cpp`）

`Application` 并非单纯的事件循环容器，而是**服务定位器 + 生命周期管理者 + 窗口调度器**：

1. **应用身份设置**（`Application.cpp:301-306`）：设置 `organizationName`、`organizationDomain`、`applicationName`、`applicationDisplayName`、`applicationVersion`、`desktopFileName`。
2. **退出策略**（`Application.cpp:309-310`）：禁用 `quitOnLastWindowClosed` 与 `quitLockEnabled`，改为由内部计数器 `m_openWindows` 与 `m_runningInstances` 决定退出时机（`shouldExitNow()`）。
3. **命令行解析**（`Application.cpp:313-363`）：支持 `-d/--dir`、`-l/--launch`、`-s/--server`、`-w/--world`、`-a/--profile`、`-o/--offline`、`--alive`、`--show-window`、`-I/--import`、`--show` 及位置参数 URL。
4. **路径解析与切换工作目录**（`Application.cpp:365-444`）：解析 `m_rootPath` 与 `m_dataPath`，并调用 `QDir::setCurrent(dataPath)`（全应用大量相对路径都隐式依赖此 CWD！）。
5. **单实例通信**（`Application.cpp:451-500`）：基于 `LocalPeer` + `ApplicationId::fromPathAndVersion(dataPath, version)` 实现同一数据目录的单实例互斥与消息转发（`activate` / `import` / `launch`）。
6. **日志系统初始化**（`Application.cpp:502-583`）：轮转 `logs/<Launcher_Name>-0..4.log`，安装 `qInstallMessageHandler(appDebugOutput)`，写入 `logModel`。
7. **旧版数据迁移检测**（`Application.cpp:585-594`）：检查 `PolyMC` / `MultiMC` 旧目录并弹出模态 `QMessageBox` + `ProgressDialog`。
8. **配置与核心子系统初始化**（`Application.cpp:641-1078`）：
   - `INISettingsObject`（`m_settings`、`m_playtimeSettings`）
   - `m_globalSettingsProvider`（直接注册 9 个 `QWidget` 设置页）
   - `QNetworkAccessManager` 与代理设置
   - `IconList`、`ThemeManager`、`InstanceList`、`AccountList`、`HttpMetaCache`、`TranslationsModel`、`m_profilers`
   - 能力探测 `updateCapabilities()`（`SupportsMSA`、`SupportsFlame`、`SupportsGameMode`、`SupportsMangoHud`）与本地库探测 `detectLibraries()`
9. **更新锁文件检查 & Linux `/tmp noexec` 检查**（`Application.cpp:1080-1225`）：直接弹出 `QMessageBox`。
10. **首次向导与主流程**（`Application.cpp:1232-1235`）：调用 `createSetupWizard()`（阻塞 `SetupWizard::exec()`），随后 `performMainStartupAction()` 启动实例或调用 `showMainWindow()`、初始化 `m_updater`、处理待导入 URL。

---

## 3. UI 与业务逻辑耦合关系审计

通过对 `launcher/` 全量源码静态审计，识别出 **7 类核心耦合点**，这是制定渐进式重构与适配层设计的直接依据：

### 3.1 单体静态库耦合（`Launcher_logic`）
- **现状**：`launcher/CMakeLists.txt:1226` 将 `LOGIC_SOURCES` 与 `LAUNCHER_SOURCES`（含全部 `ui/`）编入同一个 `Launcher_logic`，导致业务逻辑与测试目标无条件依赖 `Qt6::Widgets`。
- **影响**：短期内无法移除 `QApplication` 和 `Qt6::Widgets`；在 QML 迁移期间必须保留 `QApplication` 事件循环，采用 Widgets + Quick 混合共存策略。

### 3.2 全局宏 `APPLICATION` 强耦合
- **现状**：`APPLICATION` 宏（`launcher/Application.h:90`）在 `launcher/ui/` 之外被引用 **395 次**，在 `launcher/ui/` 之内被引用 **478 次**。核心类广泛通过 `APPLICATION->settings()`、`APPLICATION->network()`、`APPLICATION->accounts()`、`APPLICATION->instances()`、`APPLICATION->icons()` 访问全局服务。
- **影响**：重构期间不应破坏 `Application` 单例本身，而应在适配层封装对 `Application` 各子系统的访问，逐步通过依赖注入向 QML 暴露干净的 Facade / ViewModel。

### 3.3 核心业务代码直接调用 Widgets 对话框 / 窗口
在 `launcher/ui/` 目录之外，以下非 UI 文件直接包含并调用了 `QtWidgets` 类：

| 文件路径 | 耦合类型 | 具体表现 |
| --- | --- | --- |
| `launcher/Application.cpp` | 强耦合 | 直接构造 `MainWindow`、`InstanceWindow`、`ViewLogWindow`、`SetupWizard`、`PageDialog`、`QMessageBox`、`ProgressDialog` |
| `launcher/LaunchController.{h,cpp}` | **极强耦合** | 作为 `Task` 子类，持有 `QWidget* m_parentWidget`，在 `decideAccount()`、`decideLaunchMode()`、`askPlayDemo()`、`askOfflineName()`、`reauthenticateAccount()` 中同步阻塞调用 `CustomMessageBox`、`ProfileSelectDialog`、`ProgressDialog`、`ChooseOfflineNameDialog`、`ProfileSetupDialog`、`MSALoginDialog` 的 `.exec()` |
| `launcher/BaseInstance.h` / `MinecraftInstance.cpp` | 中耦合 | `BaseInstance` 直接持有 `InstanceWindow* m_window` 裸指针；`MinecraftInstance.cpp` 包含 `<QMainWindow>` |
| `launcher/minecraft/mod/ResourceFolderModel.{h,cpp}` | **强耦合** | 位于业务模型层，却直接包含 `<QTreeView>`、`<QHeaderView>`、`<QMessageBox>` 与 `ui/MultiDecorationItemDelegate.h`，并内置 `saveColumns(QTreeView*)`、`createHeaderContextMenu(QTreeView*)` 等视图方法 |
| `launcher/updater/PrismExternalUpdater.cpp` | 强耦合 | 持有 `QWidget* parent`，直接弹窗 `QProgressDialog`、`QMessageBox`、`UpdateAvailableDialog` |
| `launcher/modplatform/flame/FlamePackExportTask.cpp`、`modrinth/ModrinthPackExportTask.cpp`、`ftb/FTBPackInstallTask.h` | 中耦合 | 导出/安装任务直接引用 `QMessageBox` / `QWidget` |
| `launcher/minecraft/ShortcutUtils.{h,cpp}`、`InstancePageProvider.h`、`InstanceTask.cpp`、`FastFileIconProvider.cpp` | 中耦合 | 直接依赖 `QApplication`、`QMessageBox` 或具体 `ui/pages/` 页面类 |

### 3.4 `MainWindow` 兼具“视图 + 协调器 + URL 路由”职责
- **现状**（`launcher/ui/MainWindow.{h,cpp}`）：`MainWindow` 不仅负责工具栏、菜单、状态栏与 `InstanceView` 展示，还直接承担：
  - `processURLs()`：解析 `curseforge://`、`modrinth://`、`prismlauncher://`、`@Launcher_APP_BINARY_NAME@://`（包括 OAuth 回调转发至 `APPLICATION->oauthReplyRecieved`！）和拖放文件；
  - `runModalTask()` / `instanceFromInstanceTask()`：统一调度实例创建/复制/导入任务与 `ProgressDialog`；
  - 账户切换菜单、分组重命名/删除、回收站撤销（`undoTrashInstance`）等业务编排。
- **影响**：不能简单“替换一个 MainWindow 外壳”，必须先把 URL 路由、实例命令编排、任务进度监听抽离到无 Widgets 依赖的 Controller/Service 中，或先在混合阶段通过桥接调用。

### 3.5 核心模型对 QML 的就绪度缺口（`roleNames()` 与数据类型）
源码全量搜索 `roleNames` 显示，当前仅有 `BaseVersionList`、`meta/VersionList` 和 `ui/pages/modplatform/ResourceModel` 重写了 `roleNames()`。其余核心模型均面向 Qt Widgets 编写：

| 核心模型 | 基类 | `roleNames()` | QML 直接绑定障碍 |
| --- | --- | --- | --- |
| `InstanceList` | `QAbstractListModel` | 未重写 | `InstancePointerRole` 返回 `void*`；`Qt::DecorationRole` 返回 `iconKey` 字符串而非图像 URL；缺少版本、运行状态、游戏时长、加载器、最后游玩时间等扁平角色 |
| `InstanceProxyModel` | `QSortFilterProxyModel` | 未重写 | 仅针对 `InstanceView` 分组排序，未暴露按名称/分组/搜索词过滤的 `Q_PROPERTY` |
| `AccountList` | `QAbstractListModel` | 未重写 | 多列表格设计（`ProfileNameColumn`、`TypeColumn`、`StatusColumn`），`PointerRole` 返回自定义类型，无头像 URL、无默认账号布尔角色 |
| `IconList` | `QAbstractListModel` | 未重写 | `Qt::DecorationRole` 返回 `QIcon`，QML `Image` 无法直接消费 `QIcon` |
| `LogModel` | `QAbstractListModel` | 未重写 | 仅定义 `LevelRole`，未映射角色名 |
| `ResourceFolderModel` 及其子类（Mod/RP/TP/SP/DP） | `QAbstractListModel` | 未重写 | 多列设计 + 混合 `QTreeView` 方法 + `MultiDecorationItemDelegate::Icon` |
| `TranslationsModel` / `JavaInstallList` / `WorldList` | `QAbstractListModel` / `BaseVersionList` | 部分未重写 | 需按页面迁移节奏通过代理模型包装 |

### 3.6 主题与图标系统耦合
- **`ThemeManager`**（`launcher/ui/themes/ThemeManager.h`）：普通 C++ 类（**非 `QObject`**），直接修改 `QApplication::setStyle()`、`QApplication::setPalette()` 与 QSS 样式表。它没有通知 QML 刷新设计令牌（颜色、圆角、暗黑标志）的信号机制。
- **图标体系**：应用图标与实例图标通过 `QIcon`、`QIcon::fromTheme()` 及 `IconList::getIcon(key)` 提供，QML 需通过 `QQuickImageProvider` 桥接。

### 3.7 国际化（i18n）机制
- 使用自研 `POTranslator`（`launcher/translations/POTranslator.h`，继承 `QTranslator`）加载从 `TRANSLATION_FILES_URL` 获取的 `.po` 翻译文件，由 `TranslationsModel` 安装到 `QCoreApplication`。
- QML 的 `qsTr()` 底层同样走 `QCoreApplication::translate()`，但切换语言时**必须主动调用 `QQmlEngine::retranslate()`**，且未来需要将 `.qml` 文件接入翻译提取流程（不能硬编码中文）。

---

## 4. C++ 与 QML 适配层架构设计

遵循 `AGENTS.md` 第 4.1 节原则：**QML 只负责界面呈现与交互，所有核心业务、文件/网络 I/O、账号认证与权限校验保留在 C++ 侧；尽量不侵入式修改上游核心类，优先采用包装/代理模式，便于后续追踪上游更新。**

### 4.1 建议目录与模块组织（供后续阶段实施）

```text
launcher/
├── qml/                              # 新增：QML 模块与 C++ 适配层（独立于 launcher/ui/）
│   ├── CMakeLists.txt                # 使用 qt_add_qml_module(ArinUI URI Arin.UI VERSION 1.0 ...)
│   ├── bridge/                       # C++ -> QML 适配层（Facade / Controller / ProxyModel / ImageProvider）
│   │   ├── LauncherBridge.h/.cpp     # 应用级 Facade（版本、能力位、路径、打开旧 Widgets 对话框入口）
│   │   ├── InstanceListModel.h/.cpp  # 包装 InstanceList 的 QSortFilterProxyModel（完整 roleNames + 搜索/分组/排序）
│   │   ├── InstanceActionController.h/.cpp  # 启动/终止/编辑/复制/删除/打开目录/快捷方式等命令入口
│   │   ├── AccountBridge.h/.cpp      # 包装 AccountList（默认账号、账号列表模型、触发登录/切换）
│   │   ├── TaskCenterModel.h/.cpp    # 监听全局/实例异步 Task（进度、状态文案、错误、取消能力）
│   │   ├── ThemeBridge.h/.cpp        # 监听 ThemeManager 与系统配色，暴露深浅色与 Design Tokens
│   │   ├── SettingsBridge.h/.cpp     # 类型安全地桥接 SettingsObject 关键设置（禁止暴露敏感 Token）
│   │   ├── PlatformWindowBridge.h/.cpp # 隔离 Win11 (Mica/Acrylic) 与 KDE Wayland (KWin blur) 材质接口及不透明回退
│   │   └── IconImageProvider.h/.cpp  # QQuickImageProvider：image://instance-icon/<key>、image://account-avatar/<id>
│   ├── theme/                        # QML 设计系统（Theme.qml Singleton、配色/字体/圆角/间距/动效令牌）
│   ├── components/                   # 通用基础组件（Button、Card、Badge、SearchField、ProgressBar、EmptyState 等）
│   └── views/                        # 业务页面与主壳（AppShell.qml、InstancesView.qml 等）
└── ui/                               # 原有 Qt Widgets 界面（渐进迁移期间完整保留，逐阶段回归后再淘汰）
```

### 4.2 分层职责与数据流

```mermaid
flowchart TB
    subgraph QML["QML 表现层 (Qt Quick / Controls 2)"]
        Shell["AppShell / Navigation"]
        Views["InstancesView / DetailView / TaskOverlay"]
        Design["Arin.Theme Design Tokens & Components"]
    end

    subgraph Bridge["C++ 适配层 (launcher/qml/bridge)"]
        LB["LauncherBridge (QObject)"]
        ILM["InstanceListModel (QSortFilterProxyModel)"]
        IAC["InstanceActionController (QObject)"]
        AB["AccountBridge (QObject + Model)"]
        TC["TaskCenterModel (QAbstractListModel)"]
        TB["ThemeBridge (QObject)"]
        IP["IconImageProvider (QQuickImageProvider)"]
        PWB["PlatformWindowBridge (隔离平台特效)"]
    end

    subgraph Core["Prism 原有 C++ 核心层 (最小改动)"]
        App["Application (QApplication)"]
        IL["InstanceList / MinecraftInstance"]
        LC["LaunchController / LaunchTask"]
        AL["AccountList / AuthFlow"]
        TM["ThemeManager / IconList"]
        SO["SettingsObject / TranslationsModel"]
        WUI["遗留 Qt Widgets 对话框 / 页面"]
    end

    QML <-->|Q_PROPERTY / Q_INVOKABLE / Signals / Model Roles| Bridge
    Bridge -->|只读监听 + 命令转发| Core
    IAC -->|未迁移对话框阶段| WUI
    LB -->|ShowGlobalSettings / About / NewInstance| WUI
```

### 4.3 关键适配组件接口设计

#### (1) `InstanceListModel`（继承 `QSortFilterProxyModel`，包装 `APPLICATION->instances()`）
- **设计动机**：不破坏现有 `InstanceList` 与 `InstanceView` 兼容性，同时为 QML 提供扁平、只读/受控写入的声明式模型。
- **暴露角色（`roleNames()`）**：
  - `instanceId` (`QString`)、`name` (`QString`)、`group` (`QString`)
  - `iconKey` (`QString`)、`iconUrl` (`QUrl`，指向 `image://instance-icon/<key>?rev=<n>`)
  - `minecraftVersion` (`QString`)、`modLoader` (`QString`)、`isRunning` (`bool`)、`hasCrashed` (`bool`)
  - `totalTimePlayed` (`qint64`)、`lastLaunchTime` (`qint64`)、`isManagedPack` (`bool`)
- **过滤与排序属性（`Q_PROPERTY`）**：
  - `searchQuery`、`selectedGroup`、`sortMode`（名称 / 最后游玩 / 创建时间）、`groups`（分组列表）
- **同步机制**：监听 `InstanceList::dataChanged`、`rowsInserted`、`rowsRemoved`、`groupsChanged` 与 `IconList::iconUpdated`（递增图标版本号触发 QML `Image` 刷新）。

#### (2) `InstanceActionController`（实例操作协调器）
- **暴露方法（`Q_INVOKABLE`）**：
  - `launch(instanceId, offline = false)` -> 内部调用 `APPLICATION->launch(inst, ...)`
  - `kill(instanceId)` -> 调用 `APPLICATION->kill(inst)`
  - `openInstanceSettings(instanceId, page = "")` -> 过渡期调用 `APPLICATION->showInstanceWindow(inst, page)`，后续切换为 QML 实例详情页
  - `openInstanceFolder(instanceId)` -> 调用 `DesktopServices::openPath(...)`
  - `openNewInstanceDialog()`、`copyInstance(instanceId)`、`deleteInstance(instanceId)`、`renameInstance(instanceId, newName)`
- **关键约束**：所有操作在 C++ 侧做 `instanceId` 有效性校验和权限/状态判断，绝不把 `MinecraftInstance*` 裸指针直接暴露给 QML，避免实例删除后的悬空指针崩溃。

#### (3) `AccountBridge`（账号安全桥接）
- **安全边界**：严格遵循 `AGENTS.md` 第 4.1 / 5.1 节，**绝不向 QML 暴露 OAuth Access Token、Refresh Token、Xbox Token 或原始 `accounts.json` 内容**。
- **仅暴露展示字段与动作**：
  - 属性：`activeAccountName`、`activeAccountAvatarUrl`、`activeAccountType`、`activeAccountState`、`supportsMSA`（来自 `APPLICATION->capabilities()`）、`hasValidAccount`
  - 模型：`accountsModel`（仅含 `profileId`、`profileName`、`accountType`、`stateText`、`isDefault`、`avatarUrl`）
  - 动作：`setDefaultAccount(profileId)`、`openAccountManager()`（过渡期复用 `ShowGlobalSettings(parent, "accounts")` / `MSALoginDialog`，核心认证流程零修改）。

#### (4) `TaskCenterModel`（异步任务与进度中心）
- **目标**：接管异步下载、实例创建、加载器安装等 `Task` 进度展示，避免在 UI 线程阻塞。
- **每个条目暴露**：`taskId`、`title`、`statusText`、`details`、`progress`、`totalProgress`、`indeterminate`、`canAbort`、`state`（`Running` / `Succeeded` / `Failed` / `Aborted`）、`failReason`。
- **操作**：`abortTask(taskId)`、`dismissTask(taskId)`。
- **与 `LaunchController` 过渡策略**：由于 `LaunchController` 当前同步 `.exec()` 多个 Widgets 对话框，阶段 1-3 保留其原有弹窗交互（传入宿主窗口作为 parent）；待阶段 4-5 再通过 `ILaunchInteractionHandler` 抽象接口将弹窗解耦为异步请求信号，由 QML 模态层响应。

#### (5) `IconImageProvider`（继承 `QQuickImageProvider`）
- 注册于 `QQmlEngine::addImageProvider("instance-icon", ...)` 与 `"account-avatar"`。
- `requestPixmap(id, size, requestedSize)` 从 `APPLICATION->icons()->getIcon(key)` 安全取出图标并按高 DPI 缩放生成 `QPixmap`（注意：`QQuickImageProvider::Pixmap` 运行在 GUI 线程，与 `QIcon` 线程亲和性一致，避免跨线程访问 `QPixmap` 崩溃！）。

#### (6) `ThemeBridge` 与 `PlatformWindowBridge`
- `ThemeBridge`：包装 `ThemeManager` 与 `QGuiApplication::styleHints()->colorScheme()`，向 QML 暴露语义化令牌（`isDark`、`surfacePrimary`、`surfaceSecondary`、`surfaceElevated`、`accent`、`textPrimary`、`textSecondary`、`borderSubtle`、`radiusMd`、`spacingMd` 等），并在系统深浅色或用户切换主题时发出信号。
- `PlatformWindowBridge`：隔离平台专属窗口特效（Windows 11 DWM Mica/Acrylic、KDE Wayland KWin blur），通过编译期宏与运行期 `QGuiApplication::platformName()` 检测控制，默认提供开关与不透明回退模式（`backdropEnabled = false` 时界面完全清晰可用）。

### 4.4 混合共存方式评估（`QQuickWidget` vs 独立 `QQuickWindow`）

| 维度 | 方案 A：在 `MainWindow` 内嵌入 `QQuickWidget`（阶段 1-2 推荐） | 方案 B：独立 QML `ApplicationWindow` 作为主窗口（阶段 3 目标） |
| --- | --- | --- |
| 与遗留 Widgets 对话框模态关系 | **最稳健**：所有现有 `QDialog(m_mainWindow)` 拥有原生 `QWidget*` 父窗口，焦点、任务栏归属、模态阻塞零风险 | 需要通过 `QWindow::setTransientParent()` / 桥接父窗口处理模态关系，Windows 与 Wayland 行为需逐一验证 |
| 回退路径 | 通过启动参数或设置开关（如 `--legacy-ui` / `UseLegacyUI`）在旧 `InstanceView` 与新 `QQuickWidget` 间无痛切换 | 需保留 `MainWindow` 完整代码路径，由 `Application::showMainWindow()` 按配置二选一创建 |
| 窗口材质 / 自定义标题栏 / 渲染开销 | 经过离屏 FBO 合成，难以做整窗 Mica/KDE Blur，且不支持直接无缝自绘标题栏 | **原生 Scene Graph 渲染**，性能最优，支持全窗统一设计、Mica/Wayland 透明与键盘无障碍体系 |
| **分阶段结论** | **阶段 1 原型验证优先评估**（或命令行 `--qml-preview` 独立窗口双轨验证） | **阶段 3 主界面正式迁移采用独立 QML 主窗口**，并保留 `--legacy-ui` 回退直至全回归通过 |

---

## 5. 迁移期间必须守住的架构红线

1. **保留 `QApplication` 与事件循环**：在所有 Widgets 页面、向导与 `LaunchController` 弹窗全部迁移并验证完毕前，禁止将 `Application` 降级为 `QGuiApplication`。
2. **禁止在 QML 中复制业务逻辑**：不在 QML JS 中读写 `.cfg` / `accounts.json` / `instance.cfg`、发 HTTP 请求或拼装 Java 启动命令。
3. **翻译与高 DPI 同步**：切换语言时同步触发 `QQmlEngine::retranslate()`；所有图标通过 `QQuickImageProvider` 按 `requestedSize` 请求，避免高 DPI 模糊。
4. **部署同步验证**：上游 `launcher/CMakeLists.txt:1535` 显式配置了 `windeployqt` 参数 `--no-quick-import`，引入 QML 模块后必须同步调整部署脚本与 NSIS/Linux 打包规则。
