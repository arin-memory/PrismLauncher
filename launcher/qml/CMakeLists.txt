# SPDX-License-Identifier: GPL-3.0-only
# Copyright (C) 2026 Arin Launcher Contributors
# Modified 2026-12-04 by Arin Launcher Contributors for QML translations and progressive blur shaders.

find_package(Qt6 REQUIRED COMPONENTS LinguistTools ShaderTools)

qt_policy(SET QTP0001 NEW)
qt_policy(SET QTP0004 NEW)

if(WIN32)
    set(ARIN_PLATFORM_EFFECTS_SRC platform/PlatformWindowEffects_win.cpp)
elseif(UNIX AND NOT APPLE)
    set(ARIN_PLATFORM_EFFECTS_SRC platform/PlatformWindowEffects_linux.cpp)
else()
    set(ARIN_PLATFORM_EFFECTS_SRC platform/PlatformWindowEffects_noop.cpp)
endif()

qt_add_qml_module(ArinQml
    URI Arin.UI
    VERSION 1.0
    STATIC
    OUTPUT_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}/Arin/UI"
    RESOURCE_PREFIX "/qt/qml"
    SOURCES
        bridge/AccountAvatarProvider.h
        bridge/AccountAvatarProvider.cpp
        bridge/AccountBridge.h
        bridge/AccountBridge.cpp
        bridge/IconImageProvider.h
        bridge/IconImageProvider.cpp
        bridge/InstanceGridModel.h
        bridge/InstanceGridModel.cpp
        bridge/InstanceListModel.h
        bridge/InstanceListModel.cpp
        bridge/LauncherBridge.h
        bridge/LauncherBridge.cpp
        bridge/PlatformWindowBridge.h
        bridge/PlatformWindowBridge.cpp
        bridge/TaskCenterModel.h
        bridge/TaskCenterModel.cpp
        bridge/ThemeBridge.h
        bridge/ThemeBridge.cpp
        bridge/QmlPrototypeWindow.h
        bridge/QmlPrototypeWindow.cpp
        platform/PlatformWindowEffects.h
        ${ARIN_PLATFORM_EFFECTS_SRC}
    QML_FILES
        components/ArinBadge.qml
        components/ArinButton.qml
        components/ArinCard.qml
        components/ArinEmptyState.qml
        components/ArinIconButton.qml
        components/ArinListItem.qml
        components/ArinMenuItem.qml
        components/ArinProgressBar.qml
        components/ArinSearchField.qml
        components/ArinSwitch.qml
        components/ArinToast.qml
        components/FolderTile.qml
        components/InstanceContextMenu.qml
        components/InstanceTile.qml
        views/BottomLaunchBar.qml
        views/DesignSystemView.qml
        views/FloatingToolbar.qml
        views/FolderOverlay.qml
        views/MainShell.qml
        views/PrototypeWindow.qml
        views/RightSidePanel.qml
        views/TaskProgressOverlay.qml
)

qt_add_shaders(ArinQml "arin_qml_shaders"
    PREFIX "/arin/shaders"
    BASE "shaders"
    FILES
        shaders/progressive_blur.frag
)

set(ARIN_QML_ZH_CN_TS "${CMAKE_CURRENT_SOURCE_DIR}/translations/arin_qml_zh_CN.ts")
set(ARIN_QML_ZH_CN_QM "${CMAKE_CURRENT_BINARY_DIR}/i18n/arin_qml_zh_CN.qm")

add_custom_command(
    OUTPUT "${ARIN_QML_ZH_CN_QM}"
    COMMAND ${CMAKE_COMMAND} -E make_directory "${CMAKE_CURRENT_BINARY_DIR}/i18n"
    COMMAND $<TARGET_FILE:Qt6::lrelease> "${ARIN_QML_ZH_CN_TS}" -qm "${ARIN_QML_ZH_CN_QM}"
    DEPENDS "${ARIN_QML_ZH_CN_TS}" Qt6::lrelease
    VERBATIM
)

qt_add_resources(ArinQml "arin_qml_i18n"
    PREFIX "/arin/i18n"
    BASE "${CMAKE_CURRENT_BINARY_DIR}/i18n"
    FILES "${ARIN_QML_ZH_CN_QM}"
)

target_include_directories(ArinQml PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})

target_link_libraries(ArinQml
    PUBLIC
        Qt6::Core
        Qt6::Gui
        Qt6::Qml
        Qt6::Quick
        Qt6::QuickControls2
        Qt6::QuickWidgets
    PRIVATE
        BuildConfig
        Launcher_logic
)

# Match warning strictness with Launcher_logic without breaking generated QML glue
if(CMAKE_CXX_COMPILER_FRONTEND_VARIANT STREQUAL "MSVC")
    target_compile_options(ArinQml PRIVATE /W4 /permissive- /wd4100)
else()
    target_compile_options(ArinQml PRIVATE -Wall -Wextra -Wno-unused-parameter)
endif()
