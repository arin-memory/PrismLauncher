// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Arin Launcher Contributors
// Modified 2026-12-04 by Arin Launcher Contributors for the two-pass progressive grid blur.
// Modified 2026-12-04 by Arin Launcher Contributors for drop imports and keyboard navigation.

import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import "../components"

Item {
    id: root

    property string rightPanelMode: "player"
    property string openedFolderGroup: ""
    property bool designSystemOpen: false
    property Item windowBackdropItem: null

    // Modal state for Rename / Change Group / Delete confirmation
    property string dialogInstanceId: ""
    property string dialogInstanceName: ""
    property string dialogInitialGroup: ""
    readonly property bool instanceDialogOpen: renameDialog.visible || groupDialog.visible || deleteDialog.visible

    signal toastRequested(string message, string tone)

    function selectInstanceAndInspect(instanceId) {
        launcherBridge.selectInstance(instanceId)
        rightPanelMode = "instance"
    }

    function launchInstanceOrShowLogs(instanceId, isRunning) {
        if (isRunning) {
            launcherBridge.openInstanceLogs(instanceId)
        } else {
            launcherBridge.launchInstance(instanceId)
        }
    }

    function openFolder(group) {
        folderInstanceModel.groupName = group
        openedFolderGroup = group
    }

    function closeFolder() {
        openedFolderGroup = ""
        folderInstanceModel.groupName = ""
        instanceGrid.forceActiveFocus()
    }

    function closeDesignSystem() {
        designSystemOpen = false
        if (openedFolderGroup.length > 0) {
            folderOverlay.forceActiveFocus()
        } else {
            instanceGrid.forceActiveFocus()
        }
    }

    function openContextMenuFor(instanceId, globalX, globalY) {
        var info = instanceModel.instanceInfo(instanceId)
        if (!info || !info.instanceId) {
            return
        }

        contextMenu.targetInstanceId = instanceId
        contextMenu.targetInstanceName = info.name || ""
        contextMenu.targetInstanceGroup = info.group || ""
        contextMenu.targetIsFavorite = Boolean(info.isFavorite)
        contextMenu.targetIsRunning = Boolean(info.isRunning)

        var localPos = root.mapFromItem(null, globalX, globalY)
        contextMenu.popup(localPos.x, localPos.y)
    }

    Connections {
        target: folderInstanceModel
        function onCountChanged() {
            if (root.openedFolderGroup.length > 0 && folderInstanceModel.count === 0) {
                root.closeFolder()
            }
        }
    }

    Connections {
        target: launcherBridge
        function onSelectedInstanceChanged() {
            if (launcherBridge.selectedInstanceId.length === 0 && root.rightPanelMode === "instance") {
                root.rightPanelMode = "player"
            }
        }
    }

    Shortcut {
        sequences: [StandardKey.Find]
        enabled: !root.instanceDialogOpen && !root.designSystemOpen
        autoRepeat: false
        onActivated: {
            if (root.openedFolderGroup.length > 0) {
                root.closeFolder()
            }
            floatingBar.focusSearch()
        }
    }

    Shortcut {
        sequence: "Escape"
        context: Qt.WindowShortcut
        enabled: !root.instanceDialogOpen
        autoRepeat: false
        onActivated: {
            if (root.designSystemOpen) {
                root.closeDesignSystem()
            } else if (root.openedFolderGroup.length > 0) {
                root.closeFolder()
            } else if (instanceModel.searchQuery.length > 0) {
                instanceModel.searchQuery = ""
            } else if (floatingBar.searchHasFocus) {
                floatingBar.clearSearchFocus()
                instanceGrid.forceActiveFocus()
            } else if (launcherBridge.selectedInstanceId.length > 0) {
                launcherBridge.clearSelection()
                root.rightPanelMode = "player"
            }
        }
    }

    ColumnLayout {
        anchors.fill: parent
        spacing: 0

        // Top section: Left Instance Grid Canvas + Right Context-Aware Side Panel
        RowLayout {
            Layout.fillWidth: true
            Layout.fillHeight: true
            spacing: 0

            // =================================================================
            // Left Main Canvas (Instance Grid + Floating Blurred Toolbar + Folder Overlay)
            // =================================================================
            Item {
                id: leftCanvas
                Layout.fillWidth: true
                Layout.fillHeight: true
                clip: true

                // The veil and folder overlay both capture this scrollable canvas.
                Item {
                    id: gridViewport
                    anchors.fill: parent
                    readonly property bool mirrorWallpaper: themeBridge.hasBackgroundImage && root.windowBackdropItem !== null

                    Rectangle {
                        anchors.fill: parent
                        z: -2
                        visible: !themeBridge.hasBackgroundImage && !platformWindowBridge.backdropActive
                        color: themeBridge.windowBg
                    }

                    ShaderEffectSource {
                        anchors.fill: parent
                        z: -1
                        sourceItem: gridViewport.mirrorWallpaper ? root.windowBackdropItem : null
                        sourceRect: Qt.rect(0, 0, gridViewport.width, gridViewport.height)
                        live: gridViewport.mirrorWallpaper
                        visible: gridViewport.mirrorWallpaper
                    }

                    // Click empty background to deselect current instance
                    MouseArea {
                        anchors.fill: parent
                        onClicked: {
                            launcherBridge.clearSelection()
                            root.rightPanelMode = "player"
                        }
                    }

                    GridView {
                        id: instanceGrid
                        anchors.fill: parent
                        anchors.leftMargin: themeBridge.spacingLg
                        anchors.rightMargin: themeBridge.spacingLg
                        anchors.bottomMargin: themeBridge.spacingMd
                        topMargin: floatingBar.height + themeBridge.spacingLg + themeBridge.spacingSm
                        bottomMargin: themeBridge.spacingLg
                        clip: false
                        model: instanceGridModel
                        focus: true
                        activeFocusOnTab: count > 0
                        keyNavigationEnabled: false

                        readonly property int columns: Math.max(2, Math.floor(width / 156))
                        cellWidth: Math.floor(width / columns)
                        cellHeight: 152

                        function navigateGridBy(delta) {
                            if (count === 0) {
                                return
                            }
                            const nextIndex = currentIndex < 0 ? 0 : Math.max(0, Math.min(count - 1, currentIndex + delta))
                            currentIndex = nextIndex
                            positionViewAtIndex(nextIndex, GridView.Contain)
                            const tile = currentItem as GridTile
                            if (tile && tile.itemType === "instance") {
                                root.selectInstanceAndInspect(tile.instanceId)
                            }
                        }

                        function activateCurrentTile(launch) {
                            const tile = currentItem as GridTile
                            if (!tile) {
                                return
                            }
                            if (tile.itemType === "folder") {
                                root.openFolder(tile.group)
                            } else if (launch) {
                                root.launchInstanceOrShowLogs(tile.instanceId, tile.isRunning)
                            } else {
                                root.selectInstanceAndInspect(tile.instanceId)
                            }
                        }

                        // Arrow keys from focused tile controls bubble up to the grid.
                        Keys.onLeftPressed: instanceGrid.navigateGridBy(-1)
                        Keys.onRightPressed: instanceGrid.navigateGridBy(1)
                        Keys.onUpPressed: instanceGrid.navigateGridBy(-instanceGrid.columns)
                        Keys.onDownPressed: instanceGrid.navigateGridBy(instanceGrid.columns)
                        Keys.onReturnPressed: instanceGrid.activateCurrentTile(true)
                        Keys.onEnterPressed: instanceGrid.activateCurrentTile(true)
                        Keys.onSpacePressed: instanceGrid.activateCurrentTile(false)

                        ScrollBar.vertical: ScrollBar { policy: ScrollBar.AsNeeded }

                        delegate: GridTile {}

                        component GridTile: FocusScope {
                            id: gridTileWrap
                            required property int index
                            required property string itemType
                            required property string instanceId
                            required property string name
                            required property string group
                            required property string iconUrl
                            required property string summary
                            required property bool isRunning
                            required property bool hasCrashed
                            required property bool isFavorite
                            required property int folderCount
                            required property var folderPreviewIcons
                            required property bool folderHasRunning
                            required property bool folderHasFavorite

                            readonly property bool gridFocused: GridView.isCurrentItem && instanceGrid.activeFocus

                            width: instanceGrid.cellWidth
                            height: instanceGrid.cellHeight

                            onActiveFocusChanged: {
                                if (activeFocus && index !== instanceGrid.currentIndex) {
                                    instanceGrid.currentIndex = index
                                }
                            }

                            InstanceTile {
                                anchors.fill: parent
                                anchors.margins: 6
                                visible: gridTileWrap.itemType === "instance"
                                instanceId: gridTileWrap.instanceId
                                name: gridTileWrap.name
                                summary: gridTileWrap.summary
                                iconUrl: gridTileWrap.iconUrl
                                isRunning: gridTileWrap.isRunning
                                hasCrashed: gridTileWrap.hasCrashed
                                isFavorite: gridTileWrap.isFavorite
                                selected: launcherBridge.selectedInstanceId === gridTileWrap.instanceId
                                gridFocused: gridTileWrap.gridFocused

                                onActivated: function(id) {
                                    root.selectInstanceAndInspect(id)
                                }
                                onLaunchRequested: function(id) {
                                    root.launchInstanceOrShowLogs(id, gridTileWrap.isRunning)
                                }
                                onContextMenuRequested: function(id, gx, gy) {
                                    root.openContextMenuFor(id, gx, gy)
                                }
                            }

                            FolderTile {
                                anchors.fill: parent
                                anchors.margins: 6
                                visible: gridTileWrap.itemType === "folder"
                                groupName: gridTileWrap.group
                                folderCount: gridTileWrap.folderCount
                                previewIcons: gridTileWrap.folderPreviewIcons
                                hasRunning: gridTileWrap.folderHasRunning
                                hasFavorite: gridTileWrap.folderHasFavorite
                                containsSelected: launcherBridge.selectedInstanceId.length > 0 && launcherBridge.selectedInstanceGroup === gridTileWrap.group
                                gridFocused: gridTileWrap.gridFocused

                                onFolderOpened: function(grp) {
                                    root.openFolder(grp)
                                }
                            }
                        }
                    }

                    ArinEmptyState {
                        anchors.centerIn: parent
                        visible: instanceGridModel.count === 0
                        title: {
                            if (instanceModel.searchQuery.length > 0) {
                                return qsTr("No instances match \"%1\"").arg(instanceModel.searchQuery)
                            }
                            if (instanceModel.favoritesOnly) {
                                return qsTr("No favorite instances yet")
                            }
                            return qsTr("No instances found")
                        }
                        description: {
                            if (instanceModel.favoritesOnly) {
                                return qsTr("Right-click any instance and choose Add to Favorites to pin it here.")
                            }
                            return qsTr("Create a new Minecraft instance or import an existing modpack to get started.")
                        }
                        actionText: {
                            if (instanceModel.searchQuery.length > 0) return qsTr("Clear Search")
                            if (instanceModel.favoritesOnly) return qsTr("Show All Instances")
                            return qsTr("+ New / Import Instance")
                        }
                        onActionClicked: {
                            if (instanceModel.searchQuery.length > 0) {
                                instanceModel.searchQuery = ""
                            } else if (instanceModel.favoritesOnly) {
                                instanceModel.favoritesOnly = false
                            } else {
                                launcherBridge.createOrImportInstance()
                            }
                        }
                    }
                }

                Item {
                    id: topBlurVeil

                    readonly property real blurOverscan: 48
                    readonly property real captureHeight: Math.max(1, Math.min(gridViewport.height, height + blurOverscan))
                    readonly property real visibleRatio: Math.min(1.0, height / captureHeight)
                    readonly property bool blurActive: !themeBridge.reducedMotion && GraphicsInfo.api !== GraphicsInfo.Software
                        && visible && width > 0 && gridViewport.height > 0

                    anchors.left: parent.left
                    anchors.right: parent.right
                    anchors.top: parent.top
                    height: floatingBar.height + themeBridge.spacingMd + 68
                    z: 10
                    enabled: false

                    ShaderEffectSource {
                        id: topVeilCapture
                        width: topBlurVeil.width
                        height: topBlurVeil.captureHeight
                        visible: false
                        live: topBlurVeil.blurActive
                        sourceItem: topBlurVeil.blurActive ? gridViewport : null
                        sourceRect: Qt.rect(0, 0, width, height)
                        smooth: true
                    }

                    ShaderEffect {
                        id: topBlurHorizontal

                        property variant source: topVeilCapture
                        property vector2d texelSize: Qt.vector2d(1.0 / Math.max(1, width), 1.0 / Math.max(1, height))
                        property vector2d direction: Qt.vector2d(1.0, 0.0)
                        property real maxRadius: 16.0
                        property real fadeStart: 0.30
                        property real fadeEnd: 0.98
                        property real yCoordScale: 1.0 / Math.max(0.01, topBlurVeil.visibleRatio)
                        property real sampleYScale: 1.0
                        property real topTintAlpha: 0.0
                        property color tintColor: themeBridge.windowBg

                        width: topVeilCapture.width
                        height: topVeilCapture.height
                        visible: false
                        layer.enabled: topBlurVeil.blurActive
                        layer.smooth: true
                        fragmentShader: "qrc:/arin/shaders/progressive_blur.frag.qsb"
                    }

                    ShaderEffect {
                        id: topBlurVertical

                        property variant source: topBlurHorizontal
                        property vector2d texelSize: topBlurHorizontal.texelSize
                        property vector2d direction: Qt.vector2d(0.0, 1.0)
                        property real maxRadius: topBlurHorizontal.maxRadius
                        property real fadeStart: topBlurHorizontal.fadeStart
                        property real fadeEnd: topBlurHorizontal.fadeEnd
                        property real yCoordScale: 1.0
                        property real sampleYScale: topBlurVeil.visibleRatio
                        property real topTintAlpha: themeBridge.isDark ? 0.56 : 0.62
                        property color tintColor: themeBridge.windowBg

                        anchors.fill: parent
                        visible: topBlurVeil.blurActive
                        fragmentShader: "qrc:/arin/shaders/progressive_blur.frag.qsb"
                    }

                    Rectangle {
                        anchors.fill: parent
                        visible: !topBlurVeil.blurActive
                        gradient: Gradient {
                            GradientStop { position: 0.0; color: Qt.alpha(themeBridge.windowBg, 0.96) }
                            GradientStop { position: 0.3; color: Qt.alpha(themeBridge.windowBg, 0.86) }
                            GradientStop { position: 0.56; color: Qt.alpha(themeBridge.windowBg, 0.52) }
                            GradientStop { position: 0.78; color: Qt.alpha(themeBridge.windowBg, 0.18) }
                            GradientStop { position: 1.0; color: Qt.alpha(themeBridge.windowBg, 0.0) }
                        }
                    }
                }

                FloatingToolbar {
                    id: floatingBar
                    anchors.left: parent.left
                    anchors.right: parent.right
                    anchors.top: parent.top
                    anchors.leftMargin: themeBridge.spacingLg
                    anchors.rightMargin: themeBridge.spacingLg
                    anchors.topMargin: themeBridge.spacingMd
                    z: 11
                    onNewInstanceRequested: launcherBridge.createOrImportInstance()
                }

                // Centered Frosted Mobile-Style Folder Modal (Option A)
                FolderOverlay {
                    id: folderOverlay
                    groupName: root.openedFolderGroup
                    backdropSourceItem: gridViewport
                    onCloseRequested: root.closeFolder()
                    onInstanceActivated: function(id) {
                        root.selectInstanceAndInspect(id)
                    }
                    onInstanceLaunchRequested: function(id) {
                        const info = instanceModel.instanceInfo(id)
                        root.launchInstanceOrShowLogs(id, info && info.isRunning)
                    }
                    onInstanceContextMenuRequested: function(id, gx, gy) {
                        root.openContextMenuFor(id, gx, gy)
                    }
                    onAddInstanceToGroupRequested: function(grp) {
                        launcherBridge.createOrImportInstance(grp)
                    }
                }
            }

            // Vertical divider between main canvas and right side panel
            Rectangle {
                Layout.preferredWidth: 1
                Layout.fillHeight: true
                color: themeBridge.borderSubtle
            }

            // =================================================================
            // Right Context-Aware Side Panel
            // =================================================================
            RightSidePanel {
                Layout.preferredWidth: 336
                Layout.fillHeight: true
                panelMode: root.rightPanelMode
                onRequestPanelMode: function(mode) {
                    root.rightPanelMode = mode
                }
                onRenameInstanceRequested: function(id, currentName) {
                    root.dialogInstanceId = id
                    root.dialogInstanceName = currentName
                    renameField.text = currentName
                    renameDialog.open()
                }
                onChangeGroupRequested: function(id, currentGroup) {
                    root.dialogInstanceId = id
                    root.dialogInitialGroup = currentGroup
                    groupInput.text = currentGroup
                    groupDialog.open()
                }
                onDeleteInstanceRequested: function(id, name) {
                    root.dialogInstanceId = id
                    root.dialogInstanceName = name
                    deleteDialog.open()
                }
                onDesignSystemRequested: root.designSystemOpen = true
            }
        }

        // Horizontal divider above bottom bar
        Rectangle {
            Layout.fillWidth: true
            Layout.preferredHeight: 1
            color: themeBridge.borderSubtle
        }

        // =====================================================================
        // Bottom Status & Hover-to-Launch Bar
        // =====================================================================
        BottomLaunchBar {
            id: bottomBar
            Layout.fillWidth: true
        }
    }

    // Floating Task Progress Card (pops up above bottom bar during download/import/copy)
    TaskProgressOverlay {
        anchors.left: parent.left
        anchors.bottom: parent.bottom
        anchors.leftMargin: themeBridge.spacingLg
        anchors.bottomMargin: bottomBar.height + themeBridge.spacingMd
        z: 30
    }

    DropArea {
        id: importDropArea
        anchors.fill: parent
        z: 35
        enabled: !root.instanceDialogOpen && !root.designSystemOpen

        onEntered: function(drag) {
            drag.accepted = drag.hasUrls
        }
        onDropped: function(drop) {
            if (drop.hasUrls) {
                drop.acceptProposedAction()
                launcherBridge.importDroppedUrls(drop.urls)
            }
        }

        Rectangle {
            anchors.fill: parent
            visible: opacity > 0.01
            opacity: importDropArea.containsDrag ? 1.0 : 0.0
            enabled: false
            color: themeBridge.isDark ? Qt.rgba(0.06, 0.09, 0.14, 0.72) : Qt.rgba(0.94, 0.96, 1.0, 0.76)

            Behavior on opacity {
                enabled: !themeBridge.reducedMotion
                NumberAnimation { duration: themeBridge.motionNormal; easing.type: Easing.OutCubic }
            }

            Rectangle {
                anchors.centerIn: parent
                width: Math.min(parent.width - 2 * themeBridge.spacingLg, 460)
                height: importCopy.implicitHeight + 2 * themeBridge.spacingLg
                radius: themeBridge.radiusLg
                color: themeBridge.surfaceBg
                border.width: 2
                border.color: themeBridge.accent

                ColumnLayout {
                    id: importCopy
                    anchors.fill: parent
                    anchors.margins: themeBridge.spacingLg
                    spacing: themeBridge.spacingSm

                    Text {
                        Layout.fillWidth: true
                        horizontalAlignment: Text.AlignHCenter
                        wrapMode: Text.WordWrap
                        text: qsTr("Drop to Import")
                        color: themeBridge.textPrimary
                        font.pixelSize: themeBridge.fontXl
                        font.bold: true
                    }

                    Text {
                        Layout.fillWidth: true
                        horizontalAlignment: Text.AlignHCenter
                        wrapMode: Text.WordWrap
                        text: qsTr("Modpacks (.mrpack, .zip), mods (.jar), resource packs, shaders, or worlds")
                        color: themeBridge.textSecondary
                        font.pixelSize: themeBridge.fontBase
                    }
                }
            }
        }
    }

    // Right-click Instance Context Menu
    InstanceContextMenu {
        id: contextMenu
        onLaunchRequested: function(id) { launcherBridge.launchInstance(id) }
        onLogsRequested: function(id) { launcherBridge.openInstanceLogs(id) }
        onCopyRequested: function(id) { launcherBridge.copyInstance(id) }
        onRenameRequested: function(id, currentName) {
            root.dialogInstanceId = id
            root.dialogInstanceName = currentName
            renameField.text = currentName
            renameDialog.open()
        }
        onMoveGroupRequested: function(id, currentGroup) {
            root.dialogInstanceId = id
            root.dialogInitialGroup = currentGroup
            groupInput.text = currentGroup
            groupDialog.open()
        }
        onFavoriteToggled: function(id) { instanceModel.toggleFavorite(id) }
        onExportZipRequested: function(id) { launcherBridge.exportInstanceZip(id) }
        onExportMrPackRequested: function(id) { launcherBridge.exportInstanceMrPack(id) }
        onOpenFolderRequested: function(id) { launcherBridge.openInstanceFolder(id) }
        onDeleteRequested: function(id, name) {
            root.dialogInstanceId = id
            root.dialogInstanceName = name
            deleteDialog.open()
        }
    }

    // =========================================================================
    // Inline QML Dialogs: Rename, Change Group, Delete Confirmation, Design System
    // =========================================================================
    Dialog {
        id: renameDialog
        anchors.centerIn: parent
        modal: true
        width: 380
        title: qsTr("Rename Instance")
        padding: themeBridge.spacingLg

        Overlay.modal: Rectangle {
            color: themeBridge.isDark ? Qt.rgba(0, 0, 0, 0.56) : Qt.rgba(0.05, 0.08, 0.15, 0.32)
        }

        background: Rectangle {
            radius: themeBridge.radiusLg
            color: themeBridge.surfaceBg
            border.width: 1
            border.color: themeBridge.borderStrong
        }

        header: Text {
            text: renameDialog.title
            color: themeBridge.textPrimary
            font.pixelSize: themeBridge.fontLg
            font.weight: Font.Bold
            leftPadding: themeBridge.spacingLg
            topPadding: themeBridge.spacingLg
        }

        ColumnLayout {
            width: parent.width
            spacing: themeBridge.spacingMd

            ArinSearchField {
                id: renameField
                Layout.fillWidth: true
                placeholderText: qsTr("Enter new instance name")
                onAccepted: {
                    if (launcherBridge.renameInstance(root.dialogInstanceId, text)) {
                        renameDialog.close()
                    }
                }
            }

            RowLayout {
                Layout.fillWidth: true
                Item { Layout.fillWidth: true }
                ArinButton {
                    text: qsTr("Cancel")
                    onClicked: renameDialog.close()
                }
                ArinButton {
                    text: qsTr("Rename")
                    variant: "primary"
                    onClicked: {
                        if (launcherBridge.renameInstance(root.dialogInstanceId, renameField.text)) {
                            renameDialog.close()
                        }
                    }
                }
            }
        }
    }

    Dialog {
        id: groupDialog
        anchors.centerIn: parent
        modal: true
        width: 400
        title: qsTr("Change Instance Group")
        padding: themeBridge.spacingLg

        Overlay.modal: Rectangle {
            color: themeBridge.isDark ? Qt.rgba(0, 0, 0, 0.56) : Qt.rgba(0.05, 0.08, 0.15, 0.32)
        }

        background: Rectangle {
            radius: themeBridge.radiusLg
            color: themeBridge.surfaceBg
            border.width: 1
            border.color: themeBridge.borderStrong
        }

        header: Text {
            text: groupDialog.title
            color: themeBridge.textPrimary
            font.pixelSize: themeBridge.fontLg
            font.weight: Font.Bold
            leftPadding: themeBridge.spacingLg
            topPadding: themeBridge.spacingLg
        }

        ColumnLayout {
            width: parent.width
            spacing: themeBridge.spacingMd

            ArinSearchField {
                id: groupInput
                Layout.fillWidth: true
                placeholderText: qsTr("Type a new or existing group name (empty = ungrouped)")
                onAccepted: {
                    launcherBridge.setInstanceGroup(root.dialogInstanceId, text)
                    groupDialog.close()
                }
            }

            Flow {
                visible: instanceModel.groups.length > 0
                Layout.fillWidth: true
                spacing: themeBridge.spacingXs

                Repeater {
                    model: instanceModel.groups

                    ArinButton {
                        required property string modelData
                        text: modelData
                        implicitHeight: 28
                        variant: groupInput.text.trim() === modelData ? "primary" : "secondary"
                        onClicked: groupInput.text = modelData
                    }
                }
            }

            RowLayout {
                Layout.fillWidth: true
                ArinButton {
                    text: qsTr("Ungroup")
                    variant: "subtle"
                    onClicked: {
                        launcherBridge.setInstanceGroup(root.dialogInstanceId, "")
                        groupDialog.close()
                    }
                }
                Item { Layout.fillWidth: true }
                ArinButton {
                    text: qsTr("Cancel")
                    onClicked: groupDialog.close()
                }
                ArinButton {
                    text: qsTr("Save")
                    variant: "primary"
                    onClicked: {
                        launcherBridge.setInstanceGroup(root.dialogInstanceId, groupInput.text)
                        groupDialog.close()
                    }
                }
            }
        }
    }

    Dialog {
        id: deleteDialog
        anchors.centerIn: parent
        modal: true
        width: 400
        title: qsTr("Delete Instance")
        padding: themeBridge.spacingLg

        Overlay.modal: Rectangle {
            color: themeBridge.isDark ? Qt.rgba(0, 0, 0, 0.56) : Qt.rgba(0.05, 0.08, 0.15, 0.32)
        }

        background: Rectangle {
            radius: themeBridge.radiusLg
            color: themeBridge.surfaceBg
            border.width: 1
            border.color: themeBridge.borderStrong
        }

        header: Text {
            text: deleteDialog.title
            color: themeBridge.textPrimary
            font.pixelSize: themeBridge.fontLg
            font.weight: Font.Bold
            leftPadding: themeBridge.spacingLg
            topPadding: themeBridge.spacingLg
        }

        ColumnLayout {
            width: parent.width
            spacing: themeBridge.spacingMd

            Text {
                Layout.fillWidth: true
                wrapMode: Text.WordWrap
                color: themeBridge.textSecondary
                font.pixelSize: themeBridge.fontBase
                text: qsTr("Move \"%1\" to Trash? If Trash is unavailable, the instance will be permanently deleted.").arg(root.dialogInstanceName)
            }

            RowLayout {
                Layout.fillWidth: true
                Item { Layout.fillWidth: true }
                ArinButton {
                    text: qsTr("Cancel")
                    onClicked: deleteDialog.close()
                }
                ArinButton {
                    text: qsTr("Delete")
                    variant: "danger"
                    onClicked: {
                        launcherBridge.deleteInstance(root.dialogInstanceId)
                        deleteDialog.close()
                    }
                }
            }
        }
    }

    // Optional Stage 2 Design System Gallery Overlay
    Rectangle {
        id: designSystemOverlay
        visible: root.designSystemOpen
        anchors.fill: parent
        z: 40
        color: themeBridge.windowBg

        onVisibleChanged: {
            if (visible) {
                designSystemOverlay.forceActiveFocus()
            }
        }

        ColumnLayout {
            anchors.fill: parent
            spacing: 0

            Rectangle {
                Layout.fillWidth: true
                Layout.preferredHeight: 54
                color: themeBridge.surfaceBg

                RowLayout {
                    anchors.fill: parent
                    anchors.leftMargin: themeBridge.spacingLg
                    anchors.rightMargin: themeBridge.spacingLg

                    Text {
                        text: qsTr("Arin UI Design System Gallery")
                        color: themeBridge.textPrimary
                        font.pixelSize: themeBridge.fontLg
                        font.weight: Font.Bold
                        Layout.fillWidth: true
                    }

                    ArinButton {
                        text: qsTr("Close")
                        onClicked: root.closeDesignSystem()
                    }
                }
            }

            Rectangle {
                Layout.fillWidth: true
                Layout.preferredHeight: 1
                color: themeBridge.borderSubtle
            }

            DesignSystemView {
                Layout.fillWidth: true
                Layout.fillHeight: true
                onToastRequested: function(msg, tone) {
                    root.toastRequested(msg, tone)
                }
            }
        }
    }
}
