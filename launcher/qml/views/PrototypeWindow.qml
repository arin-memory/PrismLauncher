// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Arin Launcher Contributors

import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import "../components"

ApplicationWindow {
    id: root

    width: 1080
    height: 680
    minimumWidth: 780
    minimumHeight: 520
    visible: true
    color: themeBridge.windowBg
    title: qsTr("%1 %2 — QML Prototype").arg(launcherBridge.displayName).arg(launcherBridge.version)

    property string currentSection: "instances"

    RowLayout {
        anchors.fill: parent
        spacing: 0

        // Left navigation sidebar
        Rectangle {
            Layout.preferredWidth: 232
            Layout.fillHeight: true
            color: themeBridge.sidebarBg

            ColumnLayout {
                anchors.fill: parent
                anchors.margins: themeBridge.spacingMd
                spacing: themeBridge.spacingMd

                ColumnLayout {
                    Layout.fillWidth: true
                    spacing: themeBridge.spacingXs

                    RowLayout {
                        Layout.fillWidth: true
                        spacing: themeBridge.spacingSm

                        Text {
                            text: launcherBridge.displayName
                            color: themeBridge.textPrimary
                            font.pixelSize: 16
                            font.weight: Font.Bold
                            elide: Text.ElideRight
                            Layout.fillWidth: true
                        }

                        ArinBadge {
                            text: qsTr("Prototype")
                        }
                    }

                    Text {
                        text: launcherBridge.version
                        color: themeBridge.textSecondary
                        font.pixelSize: 12
                    }
                }

                Rectangle {
                    Layout.fillWidth: true
                    height: 1
                    color: themeBridge.borderSubtle
                }

                // Primary navigation
                ColumnLayout {
                    Layout.fillWidth: true
                    spacing: themeBridge.spacingXs

                    ArinButton {
                        Layout.fillWidth: true
                        text: qsTr("Instances (%1)").arg(instanceModel.count)
                        primary: root.currentSection === "instances"
                        subtle: root.currentSection !== "instances"
                        onClicked: root.currentSection = "instances"
                    }

                    ArinButton {
                        Layout.fillWidth: true
                        text: qsTr("Status & About")
                        primary: root.currentSection === "status"
                        subtle: root.currentSection !== "status"
                        onClicked: root.currentSection = "status"
                    }
                }

                // Group filters (when on Instances view)
                ColumnLayout {
                    Layout.fillWidth: true
                    Layout.fillHeight: true
                    visible: root.currentSection === "instances"
                    spacing: themeBridge.spacingXs

                    Text {
                        text: qsTr("GROUPS")
                        color: themeBridge.textMuted
                        font.pixelSize: 11
                        font.weight: Font.DemiBold
                        Layout.topMargin: themeBridge.spacingSm
                    }

                    ArinButton {
                        Layout.fillWidth: true
                        text: qsTr("All Instances")
                        subtle: instanceModel.selectedGroup !== ""
                        onClicked: instanceModel.selectedGroup = ""
                    }

                    ListView {
                        Layout.fillWidth: true
                        Layout.fillHeight: true
                        clip: true
                        spacing: themeBridge.spacingXs
                        model: instanceModel.groups

                        delegate: ArinButton {
                            required property string modelData
                            width: ListView.view.width
                            text: modelData
                            subtle: instanceModel.selectedGroup !== modelData
                            onClicked: instanceModel.selectedGroup = modelData
                        }
                    }
                }

                Item {
                    Layout.fillHeight: true
                    visible: root.currentSection !== "instances"
                }

                Rectangle {
                    Layout.fillWidth: true
                    height: 1
                    color: themeBridge.borderSubtle
                }

                // Theme mode selector
                ColumnLayout {
                    Layout.fillWidth: true
                    spacing: themeBridge.spacingXs

                    Text {
                        text: qsTr("Appearance")
                        color: themeBridge.textMuted
                        font.pixelSize: 11
                        font.weight: Font.DemiBold
                    }

                    RowLayout {
                        Layout.fillWidth: true
                        spacing: themeBridge.spacingXs

                        ArinButton {
                            Layout.fillWidth: true
                            text: qsTr("Auto")
                            primary: themeBridge.colorMode === "system"
                            onClicked: themeBridge.colorMode = "system"
                        }
                        ArinButton {
                            Layout.fillWidth: true
                            text: qsTr("Light")
                            primary: themeBridge.colorMode === "light"
                            onClicked: themeBridge.colorMode = "light"
                        }
                        ArinButton {
                            Layout.fillWidth: true
                            text: qsTr("Dark")
                            primary: themeBridge.colorMode === "dark"
                            onClicked: themeBridge.colorMode = "dark"
                        }
                    }
                }

                // Classic Widgets fallback & settings bridge
                ColumnLayout {
                    Layout.fillWidth: true
                    spacing: themeBridge.spacingXs

                    ArinButton {
                        Layout.fillWidth: true
                        text: qsTr("Settings...")
                        onClicked: launcherBridge.openGlobalSettings()
                    }

                    ArinButton {
                        Layout.fillWidth: true
                        text: qsTr("Open Classic UI")
                        onClicked: launcherBridge.openLegacyMainWindow()
                    }
                }
            }
        }

        Rectangle {
            Layout.preferredWidth: 1
            Layout.fillHeight: true
            color: themeBridge.borderSubtle
        }

        // Main content area
        StackLayout {
            Layout.fillWidth: true
            Layout.fillHeight: true
            currentIndex: root.currentSection === "instances" ? 0 : 1

            // Section 0: Read-only Instances view + bridge actions
            ColumnLayout {
                spacing: 0

                // Top bar
                Rectangle {
                    Layout.fillWidth: true
                    Layout.preferredHeight: 60
                    color: themeBridge.surfaceBg

                    RowLayout {
                        anchors.fill: parent
                        anchors.leftMargin: themeBridge.spacingLg
                        anchors.rightMargin: themeBridge.spacingLg
                        spacing: themeBridge.spacingMd

                        ArinSearchField {
                            id: searchField
                            Layout.fillWidth: true
                            Layout.maximumWidth: 380
                            placeholderText: qsTr("Search instances by name, group, or version...")
                            text: instanceModel.searchQuery
                            onTextChanged: instanceModel.searchQuery = text
                        }

                        Item { Layout.fillWidth: true }

                        ArinBadge {
                            text: launcherBridge.hasValidAccount
                                ? qsTr("Account: %1").arg(launcherBridge.activeAccountName)
                                : qsTr("No Active Account")
                        }
                    }
                }

                Rectangle {
                    Layout.fillWidth: true
                    height: 1
                    color: themeBridge.borderSubtle
                }

                // Instances GridView
                Item {
                    Layout.fillWidth: true
                    Layout.fillHeight: true

                    GridView {
                        id: instanceGrid
                        anchors.fill: parent
                        anchors.margins: themeBridge.spacingLg
                        clip: true
                        cellWidth: 212
                        cellHeight: 148
                        model: instanceModel
                        visible: instanceModel.count > 0

                        ScrollBar.vertical: ScrollBar { policy: ScrollBar.AsNeeded }

                        delegate: Item {
                            id: delegateRoot
                            required property string instanceId
                            required property string name
                            required property string group
                            required property string iconUrl
                            required property string summary
                            required property bool isRunning
                            required property bool hasCrashed

                            width: instanceGrid.cellWidth - themeBridge.spacingMd
                            height: instanceGrid.cellHeight - themeBridge.spacingMd

                            ArinCard {
                                id: card
                                anchors.fill: parent
                                selected: launcherBridge.selectedInstanceId === delegateRoot.instanceId
                                hovered: mouseArea.containsMouse
                                focused: mouseArea.activeFocus

                                ColumnLayout {
                                    anchors.fill: parent
                                    anchors.margins: themeBridge.spacingMd
                                    spacing: themeBridge.spacingSm

                                    RowLayout {
                                        Layout.fillWidth: true
                                        spacing: themeBridge.spacingSm

                                        Image {
                                            Layout.preferredWidth: 44
                                            Layout.preferredHeight: 44
                                            source: delegateRoot.iconUrl
                                            sourceSize.width: 44
                                            sourceSize.height: 44
                                            fillMode: Image.PreserveAspectFit
                                            smooth: true
                                            asynchronous: true
                                        }

                                        ColumnLayout {
                                            Layout.fillWidth: true
                                            spacing: 2

                                            Text {
                                                Layout.fillWidth: true
                                                text: delegateRoot.name
                                                color: themeBridge.textPrimary
                                                font.pixelSize: 14
                                                font.weight: Font.DemiBold
                                                elide: Text.ElideRight
                                            }

                                            Text {
                                                Layout.fillWidth: true
                                                text: delegateRoot.summary.length > 0 ? delegateRoot.summary : qsTr("Minecraft Instance")
                                                color: themeBridge.textSecondary
                                                font.pixelSize: 11
                                                elide: Text.ElideRight
                                            }
                                        }
                                    }

                                    Item { Layout.fillHeight: true }

                                    RowLayout {
                                        Layout.fillWidth: true
                                        spacing: themeBridge.spacingXs

                                        ArinBadge {
                                            visible: delegateRoot.group.length > 0
                                            text: delegateRoot.group
                                        }

                                        ArinBadge {
                                            visible: delegateRoot.isRunning
                                            text: qsTr("Running")
                                            backgroundColor: themeBridge.success
                                            textColor: themeBridge.accentText
                                        }

                                        ArinBadge {
                                            visible: delegateRoot.hasCrashed
                                            text: qsTr("Crashed")
                                            backgroundColor: themeBridge.danger
                                            textColor: themeBridge.accentText
                                        }
                                    }
                                }

                                MouseArea {
                                    id: mouseArea
                                    anchors.fill: parent
                                    hoverEnabled: true
                                    activeFocusOnTab: true
                                    Accessible.role: Accessible.ListItem
                                    Accessible.name: delegateRoot.name

                                    onClicked: {
                                        forceActiveFocus()
                                        launcherBridge.selectInstance(delegateRoot.instanceId)
                                    }
                                    onDoubleClicked: launcherBridge.launchInstance(delegateRoot.instanceId)
                                    Keys.onReturnPressed: launcherBridge.launchInstance(delegateRoot.instanceId)
                                    Keys.onSpacePressed: launcherBridge.selectInstance(delegateRoot.instanceId)
                                }
                            }
                        }
                    }

                    // Empty state
                    ColumnLayout {
                        anchors.centerIn: parent
                        visible: instanceModel.count === 0
                        spacing: themeBridge.spacingSm

                        Text {
                            Layout.alignment: Qt.AlignHCenter
                            text: instanceModel.searchQuery.length > 0
                                ? qsTr("No instances match \"%1\"").arg(instanceModel.searchQuery)
                                : qsTr("No instances found in this data directory")
                            color: themeBridge.textPrimary
                            font.pixelSize: 16
                            font.weight: Font.DemiBold
                        }

                        Text {
                            Layout.alignment: Qt.AlignHCenter
                            text: qsTr("This Stage 1 prototype reads the real InstanceList model. Use Classic UI to create or import test instances.")
                            color: themeBridge.textSecondary
                            font.pixelSize: 13
                        }

                        ArinButton {
                            Layout.alignment: Qt.AlignHCenter
                            Layout.topMargin: themeBridge.spacingSm
                            text: qsTr("Open Classic UI")
                            primary: true
                            onClicked: launcherBridge.openLegacyMainWindow()
                        }
                    }
                }

                Rectangle {
                    Layout.fillWidth: true
                    height: 1
                    color: themeBridge.borderSubtle
                }

                // Bottom action bar for selected instance
                Rectangle {
                    Layout.fillWidth: true
                    Layout.preferredHeight: 64
                    color: themeBridge.surfaceBg

                    RowLayout {
                        anchors.fill: parent
                        anchors.leftMargin: themeBridge.spacingLg
                        anchors.rightMargin: themeBridge.spacingLg
                        spacing: themeBridge.spacingMd

                        ColumnLayout {
                            Layout.fillWidth: true
                            spacing: 2

                            Text {
                                Layout.fillWidth: true
                                text: launcherBridge.selectedInstanceName.length > 0
                                    ? launcherBridge.selectedInstanceName
                                    : qsTr("Select an instance")
                                color: themeBridge.textPrimary
                                font.pixelSize: 14
                                font.weight: Font.DemiBold
                                elide: Text.ElideRight
                            }

                            Text {
                                Layout.fillWidth: true
                                text: launcherBridge.statusMessage.length > 0
                                    ? launcherBridge.statusMessage
                                    : (launcherBridge.selectedInstanceSummary.length > 0
                                        ? launcherBridge.selectedInstanceSummary
                                        : qsTr("Read-only QML prototype — core logic & Widgets dialogs remain intact"))
                                color: themeBridge.textSecondary
                                font.pixelSize: 12
                                elide: Text.ElideRight
                            }
                        }

                        ArinButton {
                            text: qsTr("Open Folder")
                            enabled: launcherBridge.selectedInstanceId.length > 0
                            onClicked: launcherBridge.openInstanceFolder(launcherBridge.selectedInstanceId)
                        }

                        ArinButton {
                            text: qsTr("Edit")
                            enabled: launcherBridge.selectedInstanceId.length > 0
                            onClicked: launcherBridge.editInstance(launcherBridge.selectedInstanceId)
                        }

                        ArinButton {
                            text: launcherBridge.selectedInstanceRunning ? qsTr("Kill") : qsTr("Launch")
                            primary: true
                            enabled: launcherBridge.selectedInstanceId.length > 0
                            onClicked: {
                                if (launcherBridge.selectedInstanceRunning) {
                                    launcherBridge.killInstance(launcherBridge.selectedInstanceId)
                                } else {
                                    launcherBridge.launchInstance(launcherBridge.selectedInstanceId)
                                }
                            }
                        }
                    }
                }
            }

            // Section 1: Status & Diagnostics
            ScrollView {
                clip: true

                ColumnLayout {
                    width: parent.width
                    anchors.margins: themeBridge.spacingLg
                    spacing: themeBridge.spacingMd

                    Item { height: themeBridge.spacingSm }

                    ArinCard {
                        Layout.fillWidth: true
                        Layout.leftMargin: themeBridge.spacingLg
                        Layout.rightMargin: themeBridge.spacingLg
                        implicitHeight: infoCol.implicitHeight + themeBridge.spacingLg * 2

                        ColumnLayout {
                            id: infoCol
                            anchors.fill: parent
                            anchors.margins: themeBridge.spacingLg
                            spacing: themeBridge.spacingSm

                            RowLayout {
                                spacing: themeBridge.spacingSm
                                Text {
                                    text: qsTr("%1 %2").arg(launcherBridge.displayName).arg(launcherBridge.version)
                                    color: themeBridge.textPrimary
                                    font.pixelSize: 18
                                    font.weight: Font.Bold
                                }
                                ArinBadge {
                                    text: qsTr("Stage 1 Prototype")
                                }
                            }

                            Text {
                                Layout.fillWidth: true
                                wrapMode: Text.WordWrap
                                text: qsTr("Independent, unofficial fork of Prism Launcher. This Qt Quick / QML window is an early Stage 1 prototype validating C++/QML bridge architecture while keeping the classic Qt Widgets UI fully available.")
                                color: themeBridge.textSecondary
                                font.pixelSize: 13
                            }

                            Rectangle {
                                Layout.fillWidth: true
                                height: 1
                                color: themeBridge.borderSubtle
                                Layout.topMargin: themeBridge.spacingXs
                                Layout.bottomMargin: themeBridge.spacingXs
                            }

                            Text {
                                text: qsTr("Upstream baseline: %1").arg(launcherBridge.upstreamSummary)
                                color: themeBridge.textPrimary
                                font.pixelSize: 13
                            }
                            Text {
                                text: qsTr("Data directory: %1").arg(launcherBridge.dataPath)
                                color: themeBridge.textPrimary
                                font.pixelSize: 13
                                wrapMode: Text.WrapAnywhere
                                Layout.fillWidth: true
                            }
                            Text {
                                text: qsTr("Auto-updater enabled: %1").arg(launcherBridge.updaterEnabled ? qsTr("Yes") : qsTr("No (disabled in dev)"))
                                color: themeBridge.textPrimary
                                font.pixelSize: 13
                            }
                            Text {
                                text: qsTr("Capabilities — MSA: %1 | CurseForge: %2")
                                    .arg(launcherBridge.supportsMSA ? qsTr("Configured") : qsTr("Unavailable (no default Client ID)"))
                                    .arg(launcherBridge.supportsFlame ? qsTr("Configured") : qsTr("Unavailable (no default API Key)"))
                                color: themeBridge.textSecondary
                                font.pixelSize: 13
                                wrapMode: Text.WordWrap
                                Layout.fillWidth: true
                            }

                            RowLayout {
                                Layout.topMargin: themeBridge.spacingSm
                                spacing: themeBridge.spacingSm

                                ArinButton {
                                    text: qsTr("Open About & License Dialog")
                                    onClicked: launcherBridge.openAboutDialog()
                                }
                                ArinButton {
                                    text: qsTr("Open Classic UI")
                                    primary: true
                                    onClicked: launcherBridge.openLegacyMainWindow()
                                }
                            }
                        }
                    }
                }
            }
        }
    }
}
