# SPDX-License-Identifier: GPL-3.0-only
# Copyright (C) 2026 Arin Launcher Contributors

qt_policy(SET QTP0001 NEW)
qt_policy(SET QTP0004 NEW)

qt_add_qml_module(ArinQml
    URI Arin.UI
    VERSION 1.0
    STATIC
    OUTPUT_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}/Arin/UI"
    RESOURCE_PREFIX "/qt/qml"
    SOURCES
        bridge/IconImageProvider.h
        bridge/IconImageProvider.cpp
        bridge/InstanceListModel.h
        bridge/InstanceListModel.cpp
        bridge/LauncherBridge.h
        bridge/LauncherBridge.cpp
        bridge/ThemeBridge.h
        bridge/ThemeBridge.cpp
        bridge/QmlPrototypeWindow.h
        bridge/QmlPrototypeWindow.cpp
    QML_FILES
        components/ArinBadge.qml
        components/ArinButton.qml
        components/ArinCard.qml
        components/ArinSearchField.qml
        views/PrototypeWindow.qml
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
