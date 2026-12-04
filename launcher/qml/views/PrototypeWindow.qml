// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Arin Launcher Contributors
// Modified 2026-12-04 by Arin Launcher Contributors for custom window backgrounds.

import QtQuick
import QtQuick.Controls
import QtQuick.Effects
import "../components"

ApplicationWindow {
    id: root

    readonly property bool usePlatformBackdrop: platformWindowBridge.backdropActive && !themeBridge.hasBackgroundImage

    width: 1180
    height: 740
    minimumWidth: 880
    minimumHeight: 580
    visible: true
    color: root.usePlatformBackdrop ? "transparent" : themeBridge.windowBg
    title: qsTr("%1 %2").arg(launcherBridge.displayName).arg(launcherBridge.version)

    palette.window: themeBridge.windowBg
    palette.windowText: themeBridge.textPrimary
    palette.base: themeBridge.surfaceBg
    palette.alternateBase: themeBridge.surfaceElevated
    palette.text: themeBridge.textPrimary
    palette.button: themeBridge.surfaceElevated
    palette.buttonText: themeBridge.textPrimary
    palette.toolTipBase: themeBridge.surfaceElevated
    palette.toolTipText: themeBridge.textPrimary
    palette.placeholderText: themeBridge.textMuted
    palette.highlight: themeBridge.accent
    palette.highlightedText: themeBridge.accentText
    palette.mid: themeBridge.textMuted
    palette.midlight: themeBridge.surfaceSelected
    palette.dark: themeBridge.textSecondary
    palette.light: themeBridge.surfaceHover

    property string toastMessage: ""
    property string toastTone: "neutral"
    property bool toastVisible: false

    function showToast(message, tone) {
        toastMessage = message
        toastTone = tone || "neutral"
        toastVisible = true
        toastTimer.restart()
    }

    Connections {
        target: launcherBridge
        function onStatusMessageChanged() {
            if (launcherBridge.statusMessage.length > 0) {
                root.showToast(launcherBridge.statusMessage, launcherBridge.statusTone)
            }
        }
    }

    Timer {
        id: toastTimer
        interval: 3500
        onTriggered: root.toastVisible = false
    }

    Item {
        anchors.fill: parent

        // The grid samples this sibling without capturing its own effects.
        Item {
            id: windowBackdrop
            anchors.fill: parent

            readonly property bool blurWallpaper: themeBridge.hasBackgroundImage
                && !themeBridge.reducedMotion && themeBridge.backgroundBlur > 0.01

            Rectangle {
                anchors.fill: parent
                color: root.usePlatformBackdrop ? themeBridge.windowBgTranslucent : themeBridge.windowBg
            }

            Image {
                id: wallpaperImage
                anchors.fill: parent
                visible: themeBridge.hasBackgroundImage
                source: themeBridge.backgroundImageUrl
                fillMode: themeBridge.backgroundFitMode === "contain" ? Image.PreserveAspectFit : Image.PreserveAspectCrop
                smooth: true
                asynchronous: true
                cache: false
            }

            ShaderEffectSource {
                id: wallpaperSource
                anchors.fill: parent
                visible: false
                live: windowBackdrop.blurWallpaper
                sourceItem: windowBackdrop.blurWallpaper ? wallpaperImage : null
                hideSource: !themeBridge.reducedMotion && themeBridge.backgroundBlur > 0.01
            }

            MultiEffect {
                anchors.fill: parent
                visible: windowBackdrop.blurWallpaper
                source: wallpaperSource
                blurEnabled: true
                blurMax: 48
                blur: themeBridge.backgroundBlur
                autoPaddingEnabled: false
            }

            Rectangle {
                anchors.fill: parent
                visible: themeBridge.hasBackgroundImage
                color: themeBridge.isDark
                    ? Qt.rgba(0.05, 0.07, 0.11, themeBridge.backgroundScrimOpacity)
                    : Qt.rgba(0.96, 0.97, 0.99, themeBridge.backgroundScrimOpacity)
            }
        }

        MainShell {
            anchors.fill: parent
            windowBackdropItem: windowBackdrop
            onToastRequested: function(msg, tone) {
                root.showToast(msg, tone)
            }
        }

        ArinToast {
            anchors.right: parent.right
            anchors.bottom: parent.bottom
            anchors.rightMargin: themeBridge.spacingLg
            anchors.bottomMargin: 84
            z: 50
            message: root.toastMessage
            tone: root.toastTone
            shown: root.toastVisible
            onDismissed: root.toastVisible = false
        }
    }
}
