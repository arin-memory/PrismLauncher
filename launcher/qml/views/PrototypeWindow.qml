// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Arin Launcher Contributors

import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import "../components"

ApplicationWindow {
    id: root

    width: 1120
    height: 700
    minimumWidth: 800
    minimumHeight: 540
    visible: true
    color: platformWindowBridge.backdropActive ? "transparent" : themeBridge.windowBg
    title: qsTr("%1 %2 — QML Prototype").arg(launcherBridge.displayName).arg(launcherBridge.version)

    property string currentSection: "instances"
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
                root.showToast(launcherBridge.statusMessage, "accent")
            }
        }
    }

    Timer {
        id: toastTimer
        interval: 3500
        onTriggered: root.toastVisible = false
    }

    Rectangle {
        anchors.fill: parent
        color: platformWindowBridge.backdropActive ? themeBridge.windowBgTranslucent : themeBridge.windowBg

        RowLayout {
            anchors.fill: parent
            spacing: 0

            // Left navigation sidebar
            Rectangle {
                Layout.preferredWidth: 244
                Layout.fillHeight: true
                color: platformWindowBridge.backdropActive ? themeBridge.sidebarBgTranslucent : themeBridge.sidebarBg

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
                                font.pixelSize: themeBridge.fontLg
                                font.weight: Font.Bold
                                elide: Text.ElideRight
                                Layout.fillWidth: true
                            }

                            ArinBadge {
                                text: qsTr("Prototype")
                                tone: "accent"
                            }
                        }

                        Text {
                            text: launcherBridge.version
                            color: themeBridge.textSecondary
                            font.pixelSize: themeBridge.fontSm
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

                        ArinListItem {
                            Layout.fillWidth: true
                            title: qsTr("Instances")
                            badgeText: String(instanceModel.count)
                            selected: root.currentSection === "instances"
                            onClicked: root.currentSection = "instances"
                        }

                        ArinListItem {
                            Layout.fillWidth: true
                            title: qsTr("Design System")
                            badgeText: qsTr("S2")
                            selected: root.currentSection === "design"
                            onClicked: root.currentSection = "design"
                        }

                        ArinListItem {
                            Layout.fillWidth: true
                            title: qsTr("Status & About")
                            selected: root.currentSection === "status"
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
                            font.pixelSize: themeBridge.fontXs
                            font.weight: Font.DemiBold
                            Layout.topMargin: themeBridge.spacingSm
                        }

                        ArinListItem {
                            Layout.fillWidth: true
                            title: qsTr("All Instances")
                            selected: instanceModel.selectedGroup === ""
                            onClicked: instanceModel.selectedGroup = ""
                        }

                        ListView {
                            Layout.fillWidth: true
                            Layout.fillHeight: true
                            clip: true
                            spacing: themeBridge.spacingXs
                            model: instanceModel.groups

                            delegate: ArinListItem {
                                required property string modelData
                                width: ListView.view.width
                                title: modelData
                                selected: instanceModel.selectedGroup === modelData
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

                    // Quick theme switcher
                    ColumnLayout {
                        Layout.fillWidth: true
                        spacing: themeBridge.spacingXs

                        Text {
                            text: qsTr("Appearance")
                            color: themeBridge.textMuted
                            font.pixelSize: themeBridge.fontXs
                            font.weight: Font.DemiBold
                        }

                        RowLayout {
                            Layout.fillWidth: true
                            spacing: themeBridge.spacingXs

                            ArinButton {
                                Layout.fillWidth: true
                                text: qsTr("Auto")
                                variant: themeBridge.colorMode === "system" ? "primary" : "secondary"
                                onClicked: themeBridge.colorMode = "system"
                            }
                            ArinButton {
                                Layout.fillWidth: true
                                text: qsTr("Light")
                                variant: themeBridge.colorMode === "light" ? "primary" : "secondary"
                                onClicked: themeBridge.colorMode = "light"
                            }
                            ArinButton {
                                Layout.fillWidth: true
                                text: qsTr("Dark")
                                variant: themeBridge.colorMode === "dark" ? "primary" : "secondary"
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
                currentIndex: {
                    if (root.currentSection === "instances") return 0
                    if (root.currentSection === "design") return 1
                    return 2
                }

                // Section 0: Read-only Instances view + bridge actions
                ColumnLayout {
                    spacing: 0

                    // Top bar
                    Rectangle {
                        Layout.fillWidth: true
                        Layout.preferredHeight: 60
                        color: platformWindowBridge.backdropActive ? themeBridge.surfaceBgTranslucent : themeBridge.surfaceBg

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
                                tone: launcherBridge.hasValidAccount ? "success" : "neutral"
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
                            cellWidth: 216
                            cellHeight: 152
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
                                                    font.pixelSize: themeBridge.fontMd
                                                    font.weight: Font.DemiBold
                                                    elide: Text.ElideRight
                                                }

                                                Text {
                                                    Layout.fillWidth: true
                                                    text: delegateRoot.summary.length > 0 ? delegateRoot.summary : qsTr("Minecraft Instance")
                                                    color: themeBridge.textSecondary
                                                    font.pixelSize: themeBridge.fontXs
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
                                                tone: "accent"
                                            }

                                            ArinBadge {
                                                visible: delegateRoot.isRunning
                                                text: qsTr("Running")
                                                tone: "success"
                                                solid: true
                                            }

                                            ArinBadge {
                                                visible: delegateRoot.hasCrashed
                                                text: qsTr("Crashed")
                                                tone: "danger"
                                                solid: true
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

                        // Reusable Empty state
                        ArinEmptyState {
                            anchors.centerIn: parent
                            visible: instanceModel.count === 0
                            title: instanceModel.searchQuery.length > 0
                                ? qsTr("No instances match \"%1\"").arg(instanceModel.searchQuery)
                                : qsTr("No instances found in this data directory")
                            description: qsTr("This QML prototype reads the real InstanceList model. Use Classic UI to create or import test instances.")
                            actionText: instanceModel.searchQuery.length > 0 ? qsTr("Clear Search") : qsTr("Open Classic UI")
                            onActionClicked: {
                                if (instanceModel.searchQuery.length > 0) {
                                    instanceModel.searchQuery = ""
                                } else {
                                    launcherBridge.openLegacyMainWindow()
                                }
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
                        color: platformWindowBridge.backdropActive ? themeBridge.surfaceBgTranslucent : themeBridge.surfaceBg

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
                                    font.pixelSize: themeBridge.fontMd
                                    font.weight: Font.DemiBold
                                    elide: Text.ElideRight
                                }

                                Text {
                                    Layout.fillWidth: true
                                    text: launcherBridge.selectedInstanceSummary.length > 0
                                        ? launcherBridge.selectedInstanceSummary
                                        : qsTr("QML prototype — core logic & Widgets dialogs remain intact")
                                    color: themeBridge.textSecondary
                                    font.pixelSize: themeBridge.fontSm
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
                                variant: launcherBridge.selectedInstanceRunning ? "danger" : "primary"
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

                // Section 1: Stage 2 Design System Gallery
                DesignSystemView {
                    onToastRequested: function(msg, tone) {
                        root.showToast(msg, tone)
                    }
                }

                // Section 2: Status & Diagnostics
                ScrollView {
                    clip: true
                    contentWidth: availableWidth

                    ColumnLayout {
                        width: parent.width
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
                                        font.pixelSize: themeBridge.fontXl
                                        font.weight: Font.Bold
                                    }
                                    ArinBadge {
                                        text: qsTr("Stage 2 Design System")
                                        tone: "accent"
                                    }
                                }

                                Text {
                                    Layout.fillWidth: true
                                    wrapMode: Text.WordWrap
                                    text: qsTr("Independent, unofficial fork of Prism Launcher. This Qt Quick / QML window validates the centralized design system and bridge architecture while keeping the classic Qt Widgets UI fully available.")
                                    color: themeBridge.textSecondary
                                    font.pixelSize: themeBridge.fontBase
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
                                    font.pixelSize: themeBridge.fontBase
                                }
                                Text {
                                    text: qsTr("Platform backend: %1").arg(platformWindowBridge.statusSummary)
                                    color: themeBridge.textPrimary
                                    font.pixelSize: themeBridge.fontBase
                                    wrapMode: Text.WordWrap
                                    Layout.fillWidth: true
                                }
                                Text {
                                    text: qsTr("Data directory: %1").arg(launcherBridge.dataPath)
                                    color: themeBridge.textPrimary
                                    font.pixelSize: themeBridge.fontBase
                                    wrapMode: Text.WrapAnywhere
                                    Layout.fillWidth: true
                                }
                                Text {
                                    text: qsTr("Auto-updater enabled: %1").arg(launcherBridge.updaterEnabled ? qsTr("Yes") : qsTr("No (disabled in dev)"))
                                    color: themeBridge.textPrimary
                                    font.pixelSize: themeBridge.fontBase
                                }
                                Text {
                                    text: qsTr("Capabilities — MSA: %1 | CurseForge: %2")
                                        .arg(launcherBridge.supportsMSA ? qsTr("Configured") : qsTr("Unavailable (no default Client ID)"))
                                        .arg(launcherBridge.supportsFlame ? qsTr("Configured") : qsTr("Unavailable (no default API Key)"))
                                    color: themeBridge.textSecondary
                                    font.pixelSize: themeBridge.fontBase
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
                                        variant: "primary"
                                        onClicked: launcherBridge.openLegacyMainWindow()
                                    }
                                }
                            }
                        }
                    }
                }
            }
        }

        // Transient Toast overlay
        ArinToast {
            anchors.right: parent.right
            anchors.bottom: parent.bottom
            anchors.rightMargin: themeBridge.spacingLg
            anchors.bottomMargin: 80
            message: root.toastMessage
            tone: root.toastTone
            shown: root.toastVisible
            onDismissed: root.toastVisible = false
        }
    }
}
