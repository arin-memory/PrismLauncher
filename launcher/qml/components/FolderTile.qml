// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Arin Launcher Contributors
// Modified 2026-12-04 by Arin Launcher Contributors for wallpaper-aware tiles.
// Modified 2026-12-04 by Arin Launcher Contributors for grid keyboard focus.

import QtQuick
import QtQuick.Layouts

Item {
    id: root

    property string groupName: ""
    property int folderCount: 0
    property var previewIcons: []
    property bool hasRunning: false
    property bool hasFavorite: false
    property bool containsSelected: false
    property bool gridFocused: false

    signal folderOpened(string groupName)

    ArinCard {
        id: card
        anchors.fill: parent
        selected: root.containsSelected
        hovered: mouseArea.containsMouse
        focused: mouseArea.activeFocus || root.gridFocused
        translucent: themeBridge.hasBackgroundImage

        ColumnLayout {
            anchors.fill: parent
            anchors.margins: themeBridge.spacingMd
            spacing: themeBridge.spacingSm

            // Mobile-style 2x2 miniature icon folder container
            Item {
                Layout.fillWidth: true
                Layout.fillHeight: true

                Rectangle {
                    id: folderIconBox
                    width: 68
                    height: 68
                    anchors.centerIn: parent
                    radius: themeBridge.radiusLg
                    color: themeBridge.surfaceElevated
                    border.width: 1
                    border.color: root.containsSelected ? themeBridge.accent : themeBridge.borderStrong

                    Grid {
                        anchors.centerIn: parent
                        columns: 2
                        rows: 2
                        spacing: 4

                        Repeater {
                            model: 4

                            Rectangle {
                                required property int index
                                width: 25
                                height: 25
                                radius: 5
                                color: index < root.previewIcons.length ? themeBridge.surfaceBg : "transparent"
                                border.width: index < root.previewIcons.length ? 1 : 0
                                border.color: themeBridge.borderSubtle

                                Image {
                                    anchors.centerIn: parent
                                    width: 20
                                    height: 20
                                    visible: index < root.previewIcons.length
                                    source: index < root.previewIcons.length ? root.previewIcons[index] : ""
                                    sourceSize.width: 24
                                    sourceSize.height: 24
                                    fillMode: Image.PreserveAspectFit
                                    smooth: true
                                    asynchronous: true
                                }
                            }
                        }
                    }

                    // Running status dot if any instance inside folder is running
                    Rectangle {
                        visible: root.hasRunning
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
                    }
                }

                // Count pill in top-right of folder tile
                Rectangle {
                    anchors.top: parent.top
                    anchors.right: parent.right
                    implicitHeight: 18
                    implicitWidth: countLabel.implicitWidth + 10
                    radius: themeBridge.radiusFull
                    color: themeBridge.badgeBg

                    Text {
                        id: countLabel
                        anchors.centerIn: parent
                        text: String(root.folderCount)
                        color: themeBridge.badgeText
                        font.pixelSize: themeBridge.fontXs
                        font.weight: Font.DemiBold
                    }
                }
            }

            ColumnLayout {
                Layout.fillWidth: true
                spacing: 2

                Text {
                    Layout.fillWidth: true
                    text: root.groupName
                    color: themeBridge.textPrimary
                    font.pixelSize: themeBridge.fontBase
                    font.weight: Font.DemiBold
                    horizontalAlignment: Text.AlignHCenter
                    maximumLineCount: 1
                    elide: Text.ElideRight
                }

                Text {
                    Layout.fillWidth: true
                    text: qsTr("%n instance(s)", "", root.folderCount)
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
            activeFocusOnTab: true
            cursorShape: Qt.PointingHandCursor
            Accessible.role: Accessible.Button
            Accessible.name: qsTr("Folder %1, %n instance(s)", "", root.folderCount).arg(root.groupName)

            onClicked: {
                forceActiveFocus()
                root.folderOpened(root.groupName)
            }
            Keys.onReturnPressed: root.folderOpened(root.groupName)
            Keys.onEnterPressed: root.folderOpened(root.groupName)
            Keys.onSpacePressed: root.folderOpened(root.groupName)
        }
    }
}
