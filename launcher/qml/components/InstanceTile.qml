// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Arin Launcher Contributors
// Modified 2026-12-04 by Arin Launcher Contributors for wallpaper-aware tiles.
// Modified 2026-12-04 by Arin Launcher Contributors for grid keyboard focus.

import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

Item {
    id: root

    property string instanceId: ""
    property string name: ""
    property string summary: ""
    property string iconUrl: ""
    property bool isRunning: false
    property bool hasCrashed: false
    property bool isFavorite: false
    property bool selected: false
    property bool gridFocused: false

    signal activated(string instanceId)
    signal launchRequested(string instanceId)
    signal contextMenuRequested(string instanceId, real globalX, real globalY)

    ArinCard {
        id: card
        anchors.fill: parent
        selected: root.selected
        hovered: mouseArea.containsMouse
        focused: mouseArea.activeFocus || root.gridFocused
        translucent: themeBridge.hasBackgroundImage

        ColumnLayout {
            anchors.fill: parent
            anchors.margins: themeBridge.spacingMd
            spacing: themeBridge.spacingSm

            // Centered icon with running status light and favorite star badge
            Item {
                Layout.fillWidth: true
                Layout.fillHeight: true

                Rectangle {
                    id: iconFrame
                    width: 68
                    height: 68
                    anchors.centerIn: parent
                    radius: themeBridge.radiusMd
                    color: themeBridge.surfaceElevated
                    border.width: 1
                    border.color: root.selected ? themeBridge.accent
                                                : (card.translucent ? themeBridge.borderStrong : themeBridge.borderSubtle)

                    Image {
                        anchors.centerIn: parent
                        width: 52
                        height: 52
                        source: root.iconUrl
                        sourceSize.width: 64
                        sourceSize.height: 64
                        fillMode: Image.PreserveAspectFit
                        smooth: true
                        asynchronous: true
                    }

                    // Running status indicator light next to icon
                    Rectangle {
                        id: runningDot
                        visible: root.isRunning
                        width: 12
                        height: 12
                        radius: themeBridge.radiusFull
                        color: themeBridge.success
                        border.width: 2
                        border.color: card.translucent ? themeBridge.surfaceElevated : card.color
                        anchors.right: parent.right
                        anchors.bottom: parent.bottom
                        anchors.rightMargin: -4
                        anchors.bottomMargin: -4

                        ToolTip.visible: visible && mouseArea.containsMouse
                        ToolTip.delay: 400
                        ToolTip.text: qsTr("Running")

                        SequentialAnimation on opacity {
                            running: root.isRunning && !themeBridge.reducedMotion
                            loops: Animation.Infinite
                            NumberAnimation { from: 1.0; to: 0.45; duration: 900; easing.type: Easing.InOutSine }
                            NumberAnimation { from: 0.45; to: 1.0; duration: 900; easing.type: Easing.InOutSine }
                        }
                    }

                    // Crashed indicator if not running
                    Rectangle {
                        visible: !root.isRunning && root.hasCrashed
                        width: 12
                        height: 12
                        radius: themeBridge.radiusFull
                        color: themeBridge.danger
                        border.width: 2
                        border.color: card.translucent ? themeBridge.surfaceElevated : card.color
                        anchors.right: parent.right
                        anchors.bottom: parent.bottom
                        anchors.rightMargin: -4
                        anchors.bottomMargin: -4
                    }
                }

                // Subtle favorite star in top-right of tile
                Text {
                    visible: root.isFavorite
                    text: "★"
                    color: themeBridge.warning
                    font.pixelSize: themeBridge.fontMd
                    anchors.top: parent.top
                    anchors.right: parent.right
                    Accessible.ignored: true
                }
            }

            ColumnLayout {
                Layout.fillWidth: true
                spacing: 2

                Text {
                    Layout.fillWidth: true
                    text: root.name
                    color: themeBridge.textPrimary
                    font.pixelSize: themeBridge.fontBase
                    font.weight: Font.DemiBold
                    horizontalAlignment: Text.AlignHCenter
                    maximumLineCount: 1
                    elide: Text.ElideRight
                }

                Text {
                    Layout.fillWidth: true
                    text: root.summary.length > 0 ? root.summary : qsTr("Minecraft")
                    color: card.translucent ? themeBridge.textPrimary : themeBridge.textMuted
                    font.pixelSize: themeBridge.fontXs
                    horizontalAlignment: Text.AlignHCenter
                    maximumLineCount: 1
                    elide: Text.ElideRight
                }
            }
        }

        MouseArea {
            id: mouseArea
            anchors.fill: parent
            hoverEnabled: true
            acceptedButtons: Qt.LeftButton | Qt.RightButton
            activeFocusOnTab: true
            cursorShape: Qt.PointingHandCursor
            Accessible.role: Accessible.ListItem
            Accessible.name: root.isRunning ? qsTr("%1 (Running)").arg(root.name) : root.name

            onClicked: function(mouse) {
                forceActiveFocus()
                if (mouse.button === Qt.RightButton) {
                    const pos = mapToItem(null, mouse.x, mouse.y)
                    root.contextMenuRequested(root.instanceId, pos.x, pos.y)
                } else {
                    root.activated(root.instanceId)
                }
            }

            onDoubleClicked: function(mouse) {
                if (mouse.button === Qt.LeftButton) {
                    root.launchRequested(root.instanceId)
                }
            }

            Keys.onReturnPressed: root.launchRequested(root.instanceId)
            Keys.onEnterPressed: root.launchRequested(root.instanceId)
            Keys.onSpacePressed: root.activated(root.instanceId)
        }
    }
}
