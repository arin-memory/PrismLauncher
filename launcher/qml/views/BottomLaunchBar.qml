// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Arin Launcher Contributors
// Modified 2026-12-04 by Arin Launcher Contributors for the borderless launch prompt and adjustable opacity.

import QtQuick
import QtQuick.Layouts
import "../components"

Rectangle {
    id: root

    readonly property bool hasTarget: launcherBridge.effectiveInstanceId.length > 0
    readonly property bool isRunning: launcherBridge.effectiveInstanceRunning
    readonly property bool hoveredOrFocused: barMouseArea.containsMouse || barMouseArea.activeFocus || stopBtn.hovered

    implicitHeight: 70
    color: Qt.alpha(themeBridge.surfaceBg, themeBridge.bottomBarBgOpacity)
    clip: true

    // Subtle right-to-left accent gradient that fades in when hovering to launch
    Rectangle {
        anchors.fill: parent
        opacity: (root.hasTarget && root.hoveredOrFocused) ? 1.0 : 0.0
        gradient: Gradient {
            orientation: Gradient.Horizontal
            GradientStop {
                position: 0.0
                color: "transparent"
            }
            GradientStop {
                position: 0.55
                color: root.isRunning
                    ? Qt.rgba(themeBridge.success.r, themeBridge.success.g, themeBridge.success.b, 0.10)
                    : Qt.rgba(themeBridge.accent.r, themeBridge.accent.g, themeBridge.accent.b, themeBridge.isDark ? 0.14 : 0.09)
            }
            GradientStop {
                position: 1.0
                color: root.isRunning
                    ? Qt.rgba(themeBridge.success.r, themeBridge.success.g, themeBridge.success.b, 0.24)
                    : Qt.rgba(themeBridge.accent.r, themeBridge.accent.g, themeBridge.accent.b, themeBridge.isDark ? 0.30 : 0.17)
            }
        }

        Behavior on opacity {
            NumberAnimation { duration: themeBridge.motionNormal; easing.type: Easing.OutCubic }
        }
    }

    // Focus outline for keyboard accessibility
    Rectangle {
        anchors.fill: parent
        anchors.margins: 2
        radius: themeBridge.radiusSm
        color: "transparent"
        border.width: barMouseArea.activeFocus ? 2 : 0
        border.color: themeBridge.focusRing
    }

    // Full-bar interactive layer: clicking anywhere on the bottom bar launches (or opens logs if running)
    MouseArea {
        id: barMouseArea
        anchors.fill: parent
        enabled: root.hasTarget
        hoverEnabled: true
        activeFocusOnTab: root.hasTarget
        cursorShape: root.hasTarget ? Qt.PointingHandCursor : Qt.ArrowCursor
        Accessible.role: Accessible.Button
        Accessible.name: {
            if (!root.hasTarget) return qsTr("No instance selected")
            if (root.isRunning) return qsTr("%1 is running. Activate to view logs.").arg(launcherBridge.effectiveInstanceName)
            return qsTr("Launch %1").arg(launcherBridge.effectiveInstanceName)
        }

        function triggerPrimaryAction() {
            if (!root.hasTarget) return
            if (root.isRunning) {
                launcherBridge.openInstanceLogs(launcherBridge.effectiveInstanceId)
            } else {
                launcherBridge.launchInstance(launcherBridge.effectiveInstanceId)
            }
        }

        onClicked: triggerPrimaryAction()
        Keys.onReturnPressed: triggerPrimaryAction()
        Keys.onEnterPressed: triggerPrimaryAction()
        Keys.onSpacePressed: triggerPrimaryAction()
    }

    RowLayout {
        anchors.fill: parent
        anchors.leftMargin: themeBridge.spacingLg
        anchors.rightMargin: themeBridge.spacingLg
        spacing: themeBridge.spacingMd

        // Instance icon thumbnail
        Rectangle {
            visible: root.hasTarget
            Layout.preferredWidth: 44
            Layout.preferredHeight: 44
            radius: themeBridge.radiusSm
            color: themeBridge.surfaceElevated
            border.width: 1
            border.color: root.isRunning ? themeBridge.success : themeBridge.borderSubtle

            Image {
                anchors.centerIn: parent
                width: 34
                height: 34
                source: launcherBridge.effectiveInstanceIconUrl
                sourceSize.width: 44
                sourceSize.height: 44
                fillMode: Image.PreserveAspectFit
                smooth: true
                asynchronous: true
            }
        }

        // Instance details strip
        ColumnLayout {
            Layout.fillWidth: true
            spacing: 3

            RowLayout {
                Layout.fillWidth: true
                spacing: themeBridge.spacingSm

                Text {
                    text: root.hasTarget ? launcherBridge.effectiveInstanceName : qsTr("No instances yet")
                    color: themeBridge.textPrimary
                    font.pixelSize: themeBridge.fontMd
                    font.weight: Font.Bold
                    elide: Text.ElideRight
                    Layout.maximumWidth: 360
                }

                ArinBadge {
                    visible: root.hasTarget && launcherBridge.effectiveIsLastPlayedFallback
                    text: qsTr("Last Played")
                    tone: "neutral"
                }

                ArinBadge {
                    visible: root.hasTarget && launcherBridge.effectiveInstanceGroup.length > 0
                    text: launcherBridge.effectiveInstanceGroup
                    tone: "accent"
                }

                Item { Layout.fillWidth: true }
            }

            RowLayout {
                Layout.fillWidth: true
                spacing: themeBridge.spacingMd

                Text {
                    text: root.hasTarget
                        ? launcherBridge.effectiveInstanceSummary
                        : qsTr("Create or import an instance from the top toolbar to start playing.")
                    color: themeBridge.textSecondary
                    font.pixelSize: themeBridge.fontSm
                    elide: Text.ElideRight
                }

                Text {
                    visible: root.hasTarget && launcherBridge.effectiveInstancePlayTime.length > 0
                    text: qsTr("Played: %1").arg(launcherBridge.effectiveInstancePlayTime)
                    color: themeBridge.textMuted
                    font.pixelSize: themeBridge.fontSm
                }

                Text {
                    visible: root.hasTarget && launcherBridge.effectiveInstanceLastPlayed.length > 0
                    text: qsTr("Last: %1").arg(launcherBridge.effectiveInstanceLastPlayed)
                    color: themeBridge.textMuted
                    font.pixelSize: themeBridge.fontSm
                }

                Item { Layout.fillWidth: true }
            }
        }

        // Hover-revealed "Launch Game" indicator (hidden by default when idle)
        Text {
            visible: root.hasTarget && !root.isRunning
            opacity: root.hoveredOrFocused ? 1.0 : 0.0
            text: qsTr("Launch Game")
            color: themeBridge.accentForeground
            font.pixelSize: themeBridge.fontMd
            font.weight: Font.Bold

            Behavior on opacity {
                NumberAnimation { duration: themeBridge.motionNormal; easing.type: Easing.OutCubic }
            }
        }

        // Running state pill + secondary Stop button on hover
        RowLayout {
            visible: root.hasTarget && root.isRunning
            spacing: themeBridge.spacingSm

            Rectangle {
                implicitHeight: 36
                implicitWidth: runningPromptRow.implicitWidth + 24
                radius: themeBridge.radiusMd
                color: themeBridge.successSoftBg
                border.width: 1
                border.color: themeBridge.success

                RowLayout {
                    id: runningPromptRow
                    anchors.centerIn: parent
                    spacing: themeBridge.spacingSm

                    Rectangle {
                        implicitWidth: 8
                        implicitHeight: 8
                        radius: themeBridge.radiusFull
                        color: themeBridge.success
                    }

                    Text {
                        text: root.hoveredOrFocused ? qsTr("Running · View Logs") : qsTr("Running")
                        color: themeBridge.successText
                        font.pixelSize: themeBridge.fontBase
                        font.weight: Font.DemiBold
                    }
                }
            }

            ArinButton {
                id: stopBtn
                text: qsTr("Stop")
                variant: "danger"
                opacity: root.hoveredOrFocused ? 1.0 : 0.0
                visible: opacity > 0.02
                onClicked: launcherBridge.killInstance(launcherBridge.effectiveInstanceId)

                Behavior on opacity {
                    NumberAnimation { duration: themeBridge.motionFast }
                }
            }
        }
    }
}
