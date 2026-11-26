# Arin Launcher

一个基于 [Prism Launcher](https://github.com/PrismLauncher/PrismLauncher) 的独立、非官方 Minecraft 启动器衍生项目，由 [arin-memory](https://github.com/arin-memory) 维护。

Arin Launcher 希望在尽可能保留 Prism Launcher 核心功能、轻量化特性与多实例管理能力的基础上，重新设计用户界面和交互体验，使启动器更加现代、直观、统一且易于使用。

> **开发状态：早期开发阶段。** 项目已确定采用 Qt 6 / Qt Quick / QML 重构界面，Logo 与具体视觉方案尚待确定。下文所列内容为开发目标，并不代表已经实现或通过测试。本项目暂不承诺稳定性与完整的平台支持。

## 设计目标

- **现代化界面**：重新设计主界面、导航、实例列表、详情页及通用组件。
- **统一视觉体验**：建立一致的配色、字体、图标、间距与控件规范，探索深浅色主题、动画及半透明效果。
- **功能优先**：尽可能复用上游已有的实例管理、游戏启动、账号认证、模组管理、Java 管理与下载机制，不以删减功能换取视觉效果。
- **轻量与性能**：控制资源占用，避免为简单视觉效果引入不必要的复杂依赖。
- **跨平台兼容**：以 Windows 11 为主要开发环境，Fedora KDE（Wayland）为共同目标平台，并尽可能保留上游的其他平台兼容性。
- **可持续维护**：减少不必要的核心代码改动，便于追踪和合并上游修复。

## 技术架构

- **界面层**：Qt 6、Qt Quick、QML、Qt Quick Controls；采用可复用组件和集中式设计变量。
- **适配层**：通过 QObject 属性、信号槽、QAbstractItemModel 等方式向 QML 提供现有 C++ 功能；避免在 QML 中重复实现认证、网络、下载及实例管理。
- **核心层**：尽可能保留 Prism Launcher 原有 C++ 核心及数据格式。
- **构建层**：沿用 CMake，逐步引入 QML 模块；在迁移阶段允许 Qt Widgets 与 Qt Quick 共存。
- **平台层**：Windows 和 Linux 专属能力独立封装；窗口材质、模糊效果均提供通用回退方案。

以上为计划架构，并非已经完成的实现。

## 开发路线

- [ ] 梳理上游架构，建立可复现的构建与测试环境。
- [x] 确定项目名称 Arin Launcher，以及 Qt Quick / QML 技术路线。
- [ ] 确定独立 Logo、视觉设计与应用标识。
- [ ] 建立 C++ / QML 适配层和混合界面原型。
- [ ] 建立统一的主题系统与通用组件。
- [ ] 重构主界面、实例列表及主要交互流程。
- [ ] 逐步改造设置、模组管理及其他子页面。
- [ ] 完成功能回归、跨平台及数据隔离测试。
- [ ] 核查许可证、第三方服务配置及发布流程，准备首个独立版本。

## 构建与下载

目前请勿将此项目作为日常使用的稳定版启动器。若需要自行研究或构建，可先参考 [Prism Launcher 上游构建指南](https://prismlauncher.org/wiki/development/build-instructions/)，并以本仓库实际代码及后续构建文档为准。

本项目的独立构建、认证服务配置、下载渠道与发布流程尚待完善。上游下载地址提供的是官方 Prism Launcher，而非本项目的修改版。

测试时建议使用独立的数据目录，不要直接操作日常使用的 Minecraft 实例与账号数据。

### 双平台开发

Windows 11 是当前主要开发环境，计划使用与上游构建配置匹配的 MSVC、Qt 6 和 CMake 工具链；Fedora KDE 使用对应的 Linux 编译器、Qt 开发包及 CMake。实际版本以所基于的上游提交、依赖和验证结果为准。

两端通过 Git 同步源代码，各自建立构建目录、依赖环境和测试数据目录。不跨系统同步 CMake 缓存、编译产物、账号凭据或个人 IDE 配置。Windows 安装包与 Linux 软件包分别构建和测试。跨平台兼容是开发目标，目前尚未验证。

### 第三方服务与独立发行

Arin Launcher 计划使用独立的应用名称、应用 ID、可执行文件及默认数据目录。开发阶段禁用上游自动更新；正式发行前核实自己的更新渠道、包标识和应用身份。

微软正版认证与 CurseForge 功能依赖第三方服务授权。独立修改版不使用上游默认应用凭据：在未取得适用授权前，应将相关默认配置置空或禁用对应功能，保留合法认证流程与用户自定义 API 配置。独立微软应用注册并不保证取得 Minecraft 服务访问权限；相关功能的可用性尚待确认。不得绕过正版验证或第三方访问限制。

## 开发与问题反馈

本项目采用 AI 辅助开发方式。项目维护者负责设计决策、代码审查、测试与发布，并对本项目的修改负责。AI 生成的代码不代表经过验证或获得上游认可。

如发现本衍生版本特有的问题，请优先通过本仓库的 Issues（如已启用）反馈，并提供版本、操作系统及脱敏后的复现信息。请勿将本项目的修改、故障或 AI 生成的贡献提交给 Prism Launcher 上游；与上游无关的问题由本项目自行处理。

仓库根目录的 [AGENTS.md](AGENTS.md) 记录了本项目的 AI 协作及开发约束。

## 上游与致谢

本项目建立在 Prism Launcher 及其历代上游项目的开源成果之上，并非从零开发的启动器。感谢所有原项目维护者、贡献者、翻译者与社区成员。

- [Prism Launcher 源代码](https://github.com/PrismLauncher/PrismLauncher)
- [Prism Launcher 官方网站](https://prismlauncher.org/)
- [上游 Fork 与重新分发政策](https://github.com/PrismLauncher/PrismLauncher#forkingredistributingcustom-builds-policy)
- [MultiMC](https://github.com/MultiMC/Launcher) 与 [PolyMC](https://github.com/PolyMC/PolyMC)

原项目及其贡献者对各自作品享有的版权不因本项目的修改而改变。原有版权声明、许可文件及 Git 贡献历史应予保留。欢迎通过官方渠道支持上游项目。

## 开源许可证

本项目的启动器代码遵循 [GPL-3.0-only](LICENSE)，详见仓库中的 [LICENSE](LICENSE) 和 [COPYING.md](COPYING.md)。保留的 Prism Launcher Logo 及相关资源遵循 [CC BY-SA 4.0](https://creativecommons.org/licenses/by-sa/4.0/)；第三方组件与资源适用其各自的许可证。

如发布修改后的二进制版本，本项目将按照适用许可证提供对应源代码、必要构建材料、版权与修改声明等。新增资源需核查授权，第三方服务的 API 配置与使用条款需独立核查。

## 非官方声明

Arin Launcher 是 Prism Launcher 的独立衍生项目，并非 Prism Launcher、MultiMC、PolyMC、Mojang Studios 或 Microsoft 的官方产品，也未获得其官方背书。本项目不代表上述项目或组织，也不由其维护。

Minecraft 及相关名称和商标归其各自权利人所有。
