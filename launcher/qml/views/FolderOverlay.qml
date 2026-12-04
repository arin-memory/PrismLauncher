// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Arin Launcher Contributors

import QtQuick
import QtQuick.Controls
import QtQuick.Effects
import QtQuick.Layouts
import "../components"

Item {
    id: root

    property string groupName: ""
    property Item backdropSourceItem: null
    property bool open: groupName.length > 0

    signal closeRequested()
    signal instanceActivated(string instanceId)
    signal instanceLaunchRequested(string instanceId)
    signal instanceContextMenuRequested(string instanceId, real globalX, real globalY)
    signal addInstanceToGroupRequested(string groupName)

    anchors.fill: parent
    visible: opacity > 0.01
    opacity: open ? 1.0 : 0.0
    z: 20

    Behavior on opacity {
        NumberAnimation { duration: themeBridge.motionNormal; easing.type: Easing.OutCubic }
    }

    Keys.onEscapePressed: {
        if (root.open) {
            root.closeRequested()
        }
    }

    onOpenChanged: {
        if (open) {
            forceActiveFocus()
        }
    }

    // Blurred scrim behind the centered mobile-style folder modal
    ShaderEffectSource {
        id: scrimCapture
        anchors.fill: parent
        visible: false
        live: root.open && !themeBridge.reducedMotion && root.backdropSourceItem !== null
        sourceItem: (root.open && !themeBridge.reducedMotion) ? root.backdropSourceItem : null
        hideSource: false
    }

    MultiEffect {
        anchors.fill: parent
        visible: root.open && !themeBridge.reducedMotion && root.backdropSourceItem !== null
        source: scrimCapture
        blurEnabled: true
        blurMax: 32
        blur: 0.65
        autoPaddingEnabled: false
    }

    Rectangle {
        anchors.fill: parent
        color: themeBridge.isDark ? Qt.rgba(0.04, 0.05, 0.08, 0.56) : Qt.rgba(0.06, 0.09, 0.16, 0.34)

        MouseArea {
            anchors.fill: parent
            onClicked: root.closeRequested()
        }
    }

    // Centered frosted folder card
    Rectangle {
        id: folderCard
        anchors.centerIn: parent
        width: Math.min(parent.width - 56, 620)
        height: Math.min(parent.height - 64, 460)
        radius: themeBridge.radiusLg
        color: themeBridge.reducedMotion ? themeBridge.surfaceBg : themeBridge.surfaceBgTranslucent
        border.width: 1
        border.color: themeBridge.borderStrong
        scale: root.open ? 1.0 : 0.94

        Behavior on scale {
            NumberAnimation { duration: themeBridge.motionNormal; easing.type: Easing.OutCubic }
        }

        // Prevent clicks inside the card from dismissing the overlay
        MouseArea {
            anchors.fill: parent
        }

        ColumnLayout {
            anchors.fill: parent
            anchors.margins: themeBridge.spacingLg
            spacing: themeBridge.spacingMd

            RowLayout {
                Layout.fillWidth: true
                spacing: themeBridge.spacingSm

                Text {
                    text: root.groupName
                    color: themeBridge.textPrimary
                    font.pixelSize: themeBridge.fontXl
                    font.weight: Font.Bold
                    elide: Text.ElideRight
                    Layout.fillWidth: true
                }

                ArinBadge {
                    text: qsTr("%n instance(s)", "", folderInstanceModel.count)
                    tone: "accent"
                }

                ArinButton {
                    text: qsTr("+ Add Here")
                    variant: "secondary"
                    onClicked: root.addInstanceToGroupRequested(root.groupName)
                }

                ArinIconButton {
                    glyph: "✕"
                    accessibleLabel: qsTr("Close folder")
                    onClicked: root.closeRequested()
                }
            }

            Rectangle {
                Layout.fillWidth: true
                height: 1
                color: themeBridge.borderSubtle
            }

            GridView {
                id: folderGrid
                Layout.fillWidth: true
                Layout.fillHeight: true
                clip: true
                model: folderInstanceModel

                readonly property int columns: Math.max(2, Math.floor(width / 146))
                cellWidth: Math.floor(width / columns)
                cellHeight: 146

                ScrollBar.vertical: ScrollBar { policy: ScrollBar.AsNeeded }

                delegate: Item {
                    id: folderTileWrap
                    required property string instanceId
                    required property string name
                    required property string summary
                    required property string iconUrl
                    required property bool isRunning
                    required property bool hasCrashed
                    required property bool isFavorite

                    width: folderGrid.cellWidth
                    height: folderGrid.cellHeight

                    InstanceTile {
                        anchors.fill: parent
                        anchors.margins: 6
                        instanceId: folderTileWrap.instanceId
                        name: folderTileWrap.name
                        summary: folderTileWrap.summary
                        iconUrl: folderTileWrap.iconUrl
                        isRunning: folderTileWrap.isRunning
                        hasCrashed: folderTileWrap.hasCrashed
                        isFavorite: folderTileWrap.isFavorite
                        selected: launcherBridge.selectedInstanceId === folderTileWrap.instanceId

                        onActivated: function(id) {
                            root.instanceActivated(id)
                        }
                        onLaunchRequested: function(id) {
                            root.instanceLaunchRequested(id)
                        }
                        onContextMenuRequested: function(id, gx, gy) {
                            root.instanceContextMenuRequested(id, gx, gy)
                        }
                    }
                }
            }
        }
    }
}
