// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Arin Launcher Contributors
// Modified 2026-12-04 by Arin Launcher Contributors for panel opacity and the fixed return header.

import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import "../components"

Rectangle {
    id: root

    // "player" or "instance" — independent from launcherBridge.selectedInstanceId
    property string panelMode: "player"

    readonly property bool hasSelectedInstance: launcherBridge.selectedInstanceId.length > 0
    readonly property bool showingInstance: panelMode === "instance" && hasSelectedInstance

    signal requestPanelMode(string mode)
    signal renameInstanceRequested(string instanceId, string currentName)
    signal changeGroupRequested(string instanceId, string currentGroup)
    signal deleteInstanceRequested(string instanceId, string instanceName)
    signal designSystemRequested()

    color: Qt.alpha(themeBridge.sidebarBg, themeBridge.sidebarBgOpacity)
    clip: true

    component BackgroundSlider: Slider {
        id: slider

        implicitHeight: 28
        padding: 2

        background: Rectangle {
            x: slider.leftPadding
            y: slider.topPadding + (slider.availableHeight - height) / 2
            width: slider.availableWidth
            height: 4
            radius: height / 2
            color: themeBridge.borderStrong
            scale: slider.mirrored ? -1 : 1

            Rectangle {
                width: slider.position * parent.width
                height: parent.height
                radius: parent.radius
                color: slider.enabled ? themeBridge.accent : themeBridge.textMuted
            }
        }

        handle: Rectangle {
            x: slider.leftPadding + slider.visualPosition * (slider.availableWidth - width)
            y: slider.topPadding + (slider.availableHeight - height) / 2
            implicitWidth: 16
            implicitHeight: 16
            radius: width / 2
            color: slider.pressed ? themeBridge.surfaceHover : themeBridge.surfaceBg
            border.width: slider.visualFocus ? 2 : 1
            border.color: slider.visualFocus ? themeBridge.focusRing : themeBridge.borderStrong
        }
    }

    component MemoryStepIndicator: Rectangle {
        id: indicator

        property bool increase: true
        property bool pressed: false

        radius: themeBridge.radiusSm
        color: pressed ? themeBridge.surfaceHover : "transparent"

        Text {
            anchors.centerIn: parent
            text: indicator.increase ? "▴" : "▾"
            color: indicator.enabled ? themeBridge.textPrimary : themeBridge.textMuted
            font.pixelSize: themeBridge.fontSm
            Accessible.ignored: true
        }
    }

    component MemorySpinBox: SpinBox {
        id: spinBox

        readonly property int stepperWidth: 22

        implicitHeight: 36
        leftPadding: themeBridge.spacingSm + (mirrored ? stepperWidth : 0)
        rightPadding: themeBridge.spacingSm + (mirrored ? 0 : stepperWidth)
        editable: true
        from: 256
        to: 65536
        stepSize: 256
        font.pixelSize: themeBridge.fontBase

        validator: IntValidator {
            locale: spinBox.locale.name
            bottom: spinBox.from
            top: spinBox.to
        }

        background: Rectangle {
            implicitWidth: 100
            radius: themeBridge.radiusSm
            color: themeBridge.surfaceBg
            border.width: spinBox.activeFocus ? 2 : 1
            border.color: spinBox.activeFocus ? themeBridge.focusRing : themeBridge.borderStrong
        }

        contentItem: TextInput {
            text: spinBox.displayText
            font: spinBox.font
            color: themeBridge.textPrimary
            selectionColor: themeBridge.accent
            selectedTextColor: themeBridge.accentText
            horizontalAlignment: TextInput.AlignHCenter
            verticalAlignment: TextInput.AlignVCenter
            selectByMouse: true
            readOnly: !spinBox.editable
            validator: spinBox.validator
            inputMethodHints: spinBox.inputMethodHints
            clip: true
        }

        up.indicator: MemoryStepIndicator {
            x: spinBox.mirrored ? 2 : spinBox.width - width - 2
            y: 2
            width: spinBox.stepperWidth
            height: Math.floor(spinBox.height / 2) - 2
            pressed: spinBox.up.pressed
        }

        down.indicator: MemoryStepIndicator {
            x: spinBox.mirrored ? 2 : spinBox.width - width - 2
            y: Math.floor(spinBox.height / 2)
            width: spinBox.stepperWidth
            height: spinBox.height - y - 2
            increase: false
            pressed: spinBox.down.pressed
        }
    }

    // =========================================================================
    // View A: Player Profile & Launcher Settings (when unselected or toggled)
    // =========================================================================
    Item {
        id: playerPanel
        anchors.fill: parent
        opacity: root.showingInstance ? 0.0 : 1.0
        visible: opacity > 0.01
        enabled: !root.showingInstance

        Behavior on opacity {
            NumberAnimation { duration: themeBridge.motionNormal; easing.type: Easing.OutCubic }
        }

        ColumnLayout {
            anchors.fill: parent
            spacing: 0

            Item {
                id: playerReturnHeader
                visible: root.hasSelectedInstance
                Layout.fillWidth: true
                implicitHeight: returnBtn.implicitHeight + themeBridge.spacingMd * 2

                ArinButton {
                    id: returnBtn
                    anchors.fill: parent
                    anchors.margins: themeBridge.spacingMd
                    anchors.leftMargin: themeBridge.spacingLg
                    anchors.rightMargin: themeBridge.spacingLg
                    text: qsTr("← Back to %1").arg(launcherBridge.selectedInstanceName)
                    variant: "secondary"
                    onClicked: root.requestPanelMode("instance")
                }
            }

            Rectangle {
                visible: root.hasSelectedInstance
                Layout.fillWidth: true
                Layout.preferredHeight: 1
                color: themeBridge.borderSubtle
            }

            Flickable {
                id: playerScroll
                Layout.fillWidth: true
                Layout.fillHeight: true
                contentWidth: width
                contentHeight: playerContent.implicitHeight + themeBridge.spacingLg * 2
                clip: true
                interactive: !root.showingInstance

                ScrollBar.vertical: ScrollBar { policy: ScrollBar.AsNeeded }

                ColumnLayout {
                    id: playerContent
                    width: playerScroll.width - themeBridge.spacingLg * 2
                    x: themeBridge.spacingLg
                    y: themeBridge.spacingMd
                    spacing: themeBridge.spacingMd

                    // Reserved space for the morphing player avatar in expanded state
                    Item {
                        id: expandedAvatarSlot
                        Layout.fillWidth: true
                        Layout.preferredHeight: 84
                    }

                    // Player Identity Block
                    ColumnLayout {
                        Layout.fillWidth: true
                        spacing: themeBridge.spacingXs

                        Text {
                            Layout.fillWidth: true
                            text: accountBridge.hasAccount ? accountBridge.profileName : qsTr("No Active Account")
                            color: themeBridge.textPrimary
                            font.pixelSize: themeBridge.fontLg
                            font.weight: Font.Bold
                            horizontalAlignment: Text.AlignHCenter
                            elide: Text.ElideRight
                        }

                        RowLayout {
                            Layout.alignment: Qt.AlignHCenter
                            spacing: themeBridge.spacingXs

                            ArinBadge {
                                text: accountBridge.accountTypeLabel
                                tone: "neutral"
                            }

                            ArinBadge {
                                text: accountBridge.accountStatusLabel
                                tone: accountBridge.accountStatusTone
                            }
                        }

                        // Multi-account quick switcher when > 1 accounts exist
                        ColumnLayout {
                            visible: accountBridge.accountCount > 1
                            Layout.fillWidth: true
                            Layout.topMargin: themeBridge.spacingXs
                            spacing: themeBridge.spacingXs

                            Repeater {
                                model: accountBridge.accounts

                                ArinListItem {
                                    required property var modelData
                                    Layout.fillWidth: true
                                    title: modelData.profileName
                                    subtitle: qsTr("%1 · %2").arg(modelData.typeLabel).arg(modelData.statusLabel)
                                    selected: modelData.isDefault
                                    badgeText: modelData.isDefault ? qsTr("Active") : ""
                                    onClicked: accountBridge.selectAccount(modelData.internalId)
                                }
                            }
                        }

                        ArinButton {
                            Layout.fillWidth: true
                            Layout.topMargin: themeBridge.spacingXs
                            text: accountBridge.hasAccount ? qsTr("Manage Accounts...") : qsTr("Add Account...")
                            variant: accountBridge.hasAccount ? "secondary" : "primary"
                            onClicked: accountBridge.openAccountsManager()
                        }
                    }

                    Rectangle {
                        Layout.fillWidth: true
                        Layout.preferredHeight: 1
                        color: themeBridge.borderSubtle
                    }

                    // Launcher Quick Preferences
                    ColumnLayout {
                        Layout.fillWidth: true
                        spacing: themeBridge.spacingSm

                        Text {
                            text: qsTr("LAUNCHER PREFERENCES")
                            color: themeBridge.textMuted
                            font.pixelSize: themeBridge.fontXs
                            font.weight: Font.DemiBold
                        }

                        // Appearance mode selector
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

                        ColumnLayout {
                            Layout.fillWidth: true
                            spacing: themeBridge.spacingXs

                            Text {
                                text: qsTr("Language")
                                color: themeBridge.textSecondary
                                font.pixelSize: themeBridge.fontSm
                            }

                            RowLayout {
                                Layout.fillWidth: true
                                uniformCellSizes: true
                                spacing: themeBridge.spacingXs

                                ArinButton {
                                    Layout.fillWidth: true
                                    text: "简体中文"
                                    variant: launcherBridge.uiLanguage === "zh_CN" ? "primary" : "secondary"
                                    onClicked: launcherBridge.uiLanguage = "zh_CN"
                                }

                                ArinButton {
                                    Layout.fillWidth: true
                                    text: "English"
                                    variant: launcherBridge.uiLanguage === "en_US" ? "primary" : "secondary"
                                    onClicked: launcherBridge.uiLanguage = "en_US"
                                }
                            }
                        }

                        ArinSwitch {
                            Layout.fillWidth: true
                            text: qsTr("Pin favorites to top")
                            checked: instanceModel.pinFavoritesFirst
                            onToggled: instanceModel.pinFavoritesFirst = checked
                        }

                        ArinSwitch {
                            Layout.fillWidth: true
                            text: qsTr("Show favorites filter in toolbar")
                            checked: instanceModel.showFavoritesFilterToggle
                            onToggled: instanceModel.showFavoritesFilterToggle = checked
                        }

                        ArinSwitch {
                            Layout.fillWidth: true
                            text: qsTr("Group instances into folders")
                            checked: instanceGridModel.folderGroupingEnabled
                            onToggled: instanceGridModel.folderGroupingEnabled = checked
                        }

                        ArinSwitch {
                            Layout.fillWidth: true
                            text: qsTr("Reduce motion & blur")
                            checked: themeBridge.reducedMotion
                            onToggled: themeBridge.reducedMotion = checked
                        }

                        // Platform native backdrop selector (only when supported, opaque default)
                        ColumnLayout {
                            visible: platformWindowBridge.supportsMica || platformWindowBridge.supportsAcrylic
                            Layout.fillWidth: true
                            spacing: themeBridge.spacingXs

                            Text {
                                text: qsTr("Window Surface")
                                color: themeBridge.textSecondary
                                font.pixelSize: themeBridge.fontSm
                            }

                            RowLayout {
                                Layout.fillWidth: true
                                spacing: themeBridge.spacingXs

                                ArinButton {
                                    Layout.fillWidth: true
                                    text: qsTr("Opaque")
                                    variant: platformWindowBridge.backdropMode === "none" ? "primary" : "secondary"
                                    onClicked: platformWindowBridge.backdropMode = "none"
                                }
                                ArinButton {
                                    visible: platformWindowBridge.supportsMica
                                    Layout.fillWidth: true
                                    text: qsTr("Mica")
                                    variant: platformWindowBridge.backdropMode === "mica" ? "primary" : "secondary"
                                    onClicked: platformWindowBridge.backdropMode = "mica"
                                }
                                ArinButton {
                                    visible: platformWindowBridge.supportsAcrylic
                                    Layout.fillWidth: true
                                    text: qsTr("Acrylic")
                                    variant: platformWindowBridge.backdropMode === "acrylic" ? "primary" : "secondary"
                                    onClicked: platformWindowBridge.backdropMode = "acrylic"
                                }
                            }

                            Text {
                                visible: themeBridge.hasBackgroundImage
                                Layout.fillWidth: true
                                text: qsTr("Custom background image overrides window surface while active.")
                                color: themeBridge.textMuted
                                font.pixelSize: themeBridge.fontXs
                                wrapMode: Text.WordWrap
                            }
                        }

                        ArinCard {
                            Layout.fillWidth: true
                            elevated: true
                            implicitHeight: backgroundControls.implicitHeight + themeBridge.spacingMd * 2

                            ColumnLayout {
                                id: backgroundControls
                                anchors.left: parent.left
                                anchors.right: parent.right
                                anchors.top: parent.top
                                anchors.margins: themeBridge.spacingMd
                                spacing: themeBridge.spacingSm

                                Text {
                                    text: qsTr("Background Image")
                                    color: themeBridge.textPrimary
                                    font.pixelSize: themeBridge.fontBase
                                    font.weight: Font.DemiBold
                                }

                                Text {
                                    Layout.fillWidth: true
                                    text: themeBridge.hasBackgroundImage ? themeBridge.backgroundImageName : qsTr("None (Default Theme)")
                                    textFormat: Text.PlainText
                                    color: themeBridge.hasBackgroundImage ? themeBridge.textSecondary : themeBridge.textMuted
                                    font.pixelSize: themeBridge.fontSm
                                    elide: Text.ElideMiddle
                                }

                                RowLayout {
                                    Layout.fillWidth: true
                                    spacing: themeBridge.spacingXs

                                    ArinButton {
                                        Layout.fillWidth: true
                                        text: qsTr("Import Image...")
                                        variant: "secondary"
                                        onClicked: launcherBridge.browseBackgroundImage()
                                    }

                                    ArinButton {
                                        text: qsTr("Clear")
                                        variant: "subtle"
                                        enabled: themeBridge.hasBackgroundImage
                                        onClicked: launcherBridge.clearBackgroundImage()
                                    }
                                }

                                ColumnLayout {
                                    visible: themeBridge.hasBackgroundImage
                                    Layout.fillWidth: true
                                    spacing: themeBridge.spacingXs

                                    Text {
                                        text: qsTr("Display Mode")
                                        color: themeBridge.textSecondary
                                        font.pixelSize: themeBridge.fontSm
                                    }

                                    RowLayout {
                                        Layout.fillWidth: true
                                        uniformCellSizes: true
                                        spacing: themeBridge.spacingXs

                                        ArinButton {
                                            Layout.fillWidth: true
                                            text: qsTr("Fill (Crop)")
                                            variant: themeBridge.backgroundFitMode === "fill" ? "primary" : "secondary"
                                            onClicked: themeBridge.backgroundFitMode = "fill"
                                        }

                                        ArinButton {
                                            Layout.fillWidth: true
                                            text: qsTr("Fit (Contain)")
                                            variant: themeBridge.backgroundFitMode === "contain" ? "primary" : "secondary"
                                            onClicked: themeBridge.backgroundFitMode = "contain"
                                        }
                                    }

                                    RowLayout {
                                        Layout.fillWidth: true

                                        Text {
                                            id: scrimLabel
                                            Layout.fillWidth: true
                                            text: qsTr("Overlay Opacity")
                                            color: themeBridge.textSecondary
                                            font.pixelSize: themeBridge.fontSm
                                        }

                                        Text {
                                            text: qsTr("%1%").arg(Math.round(themeBridge.backgroundScrimOpacity * 100))
                                            color: themeBridge.textSecondary
                                            font.pixelSize: themeBridge.fontSm
                                        }
                                    }

                                    BackgroundSlider {
                                        Layout.fillWidth: true
                                        Accessible.name: scrimLabel.text
                                        from: 0.0
                                        to: 0.85
                                        stepSize: 0.01
                                        value: themeBridge.backgroundScrimOpacity
                                        onMoved: themeBridge.backgroundScrimOpacity = value
                                    }

                                    RowLayout {
                                        Layout.fillWidth: true

                                        Text {
                                            id: blurLabel
                                            Layout.fillWidth: true
                                            text: qsTr("Background Blur")
                                            color: themeBridge.textSecondary
                                            font.pixelSize: themeBridge.fontSm
                                        }

                                        Text {
                                            text: qsTr("%1%").arg(Math.round(themeBridge.backgroundBlur * 100))
                                            color: themeBridge.textSecondary
                                            font.pixelSize: themeBridge.fontSm
                                        }
                                    }

                                    BackgroundSlider {
                                        Layout.fillWidth: true
                                        Accessible.name: blurLabel.text
                                        from: 0.0
                                        to: 1.0
                                        stepSize: 0.02
                                        value: themeBridge.backgroundBlur
                                        enabled: !themeBridge.reducedMotion
                                        onMoved: themeBridge.backgroundBlur = value
                                    }

                                    Text {
                                        visible: themeBridge.reducedMotion
                                        Layout.fillWidth: true
                                        text: qsTr("Paused while Reduce motion & blur is enabled")
                                        color: themeBridge.textMuted
                                        font.pixelSize: themeBridge.fontXs
                                        wrapMode: Text.WordWrap
                                    }
                                }
                            }
                        }

                        ArinCard {
                            Layout.fillWidth: true
                            elevated: true
                            implicitHeight: transparencyControls.implicitHeight + themeBridge.spacingMd * 2

                            ColumnLayout {
                                id: transparencyControls
                                anchors.left: parent.left
                                anchors.right: parent.right
                                anchors.top: parent.top
                                anchors.margins: themeBridge.spacingMd
                                spacing: themeBridge.spacingSm

                                Text {
                                    text: qsTr("Panel Transparency")
                                    color: themeBridge.textPrimary
                                    font.pixelSize: themeBridge.fontBase
                                    font.weight: Font.DemiBold
                                }

                                RowLayout {
                                    Layout.fillWidth: true

                                    Text {
                                        id: sidebarOpacityLabel
                                        Layout.fillWidth: true
                                        text: qsTr("Side Panel Opacity")
                                        color: themeBridge.textSecondary
                                        font.pixelSize: themeBridge.fontSm
                                        wrapMode: Text.WordWrap
                                    }

                                    Text {
                                        text: qsTr("%1%").arg(Math.round(themeBridge.sidebarBgOpacity * 100))
                                        color: themeBridge.textSecondary
                                        font.pixelSize: themeBridge.fontSm
                                    }
                                }

                                BackgroundSlider {
                                    Layout.fillWidth: true
                                    Accessible.name: sidebarOpacityLabel.text
                                    from: 0.15
                                    to: 1.0
                                    stepSize: 0.01
                                    value: themeBridge.sidebarBgOpacity
                                    onMoved: themeBridge.sidebarBgOpacity = value
                                }

                                RowLayout {
                                    Layout.fillWidth: true

                                    Text {
                                        id: bottomBarOpacityLabel
                                        Layout.fillWidth: true
                                        text: qsTr("Bottom Bar Opacity")
                                        color: themeBridge.textSecondary
                                        font.pixelSize: themeBridge.fontSm
                                        wrapMode: Text.WordWrap
                                    }

                                    Text {
                                        text: qsTr("%1%").arg(Math.round(themeBridge.bottomBarBgOpacity * 100))
                                        color: themeBridge.textSecondary
                                        font.pixelSize: themeBridge.fontSm
                                    }
                                }

                                BackgroundSlider {
                                    Layout.fillWidth: true
                                    Accessible.name: bottomBarOpacityLabel.text
                                    from: 0.15
                                    to: 1.0
                                    stepSize: 0.01
                                    value: themeBridge.bottomBarBgOpacity
                                    onMoved: themeBridge.bottomBarBgOpacity = value
                                }
                            }
                        }
                    }

                    Rectangle {
                        Layout.fillWidth: true
                        Layout.preferredHeight: 1
                        color: themeBridge.borderSubtle
                    }

                    // Launcher Settings & Utilities
                    ColumnLayout {
                        Layout.fillWidth: true
                        spacing: themeBridge.spacingXs

                        Text {
                            text: qsTr("LAUNCHER")
                            color: themeBridge.textMuted
                            font.pixelSize: themeBridge.fontXs
                            font.weight: Font.DemiBold
                        }

                        ArinButton {
                            Layout.fillWidth: true
                            text: qsTr("All Launcher Settings...")
                            onClicked: launcherBridge.openGlobalSettings()
                        }

                        ArinButton {
                            Layout.fillWidth: true
                            text: qsTr("Open Classic UI")
                            variant: "secondary"
                            onClicked: launcherBridge.openLegacyMainWindow()
                        }

                        RowLayout {
                            Layout.fillWidth: true
                            spacing: themeBridge.spacingXs

                            ArinButton {
                                Layout.fillWidth: true
                                text: qsTr("Design System")
                                variant: "subtle"
                                onClicked: root.designSystemRequested()
                            }

                            ArinButton {
                                Layout.fillWidth: true
                                text: qsTr("About")
                                variant: "subtle"
                                onClicked: launcherBridge.openAboutDialog()
                            }
                        }

                        Text {
                            Layout.fillWidth: true
                            Layout.topMargin: themeBridge.spacingXs
                            text: qsTr("%1 %2 · Unofficial Fork").arg(launcherBridge.displayName).arg(launcherBridge.version)
                            color: themeBridge.textMuted
                            font.pixelSize: themeBridge.fontXs
                            horizontalAlignment: Text.AlignHCenter
                        }
                    }
                }
            }
        }
    }

    // =========================================================================
    // View B: Selected Instance Settings & Management (Stage 3 Inspector)
    // =========================================================================
    Item {
        id: instancePanel
        anchors.fill: parent
        opacity: root.showingInstance ? 1.0 : 0.0
        visible: opacity > 0.01
        enabled: root.showingInstance

        Behavior on opacity {
            NumberAnimation { duration: themeBridge.motionNormal; easing.type: Easing.OutCubic }
        }

        ColumnLayout {
            anchors.fill: parent
            spacing: 0

            Item {
                id: instanceHeader
                Layout.fillWidth: true
                implicitHeight: instanceHeaderRow.implicitHeight + themeBridge.spacingMd * 2

                RowLayout {
                    id: instanceHeaderRow
                    anchors.fill: parent
                    anchors.leftMargin: themeBridge.spacingLg
                    anchors.rightMargin: themeBridge.spacingLg + 46
                    anchors.topMargin: themeBridge.spacingMd
                    anchors.bottomMargin: themeBridge.spacingMd
                    spacing: themeBridge.spacingSm

                    Rectangle {
                        Layout.preferredWidth: 44
                        Layout.preferredHeight: 44
                        radius: themeBridge.radiusMd
                        color: themeBridge.surfaceElevated
                        border.width: 1
                        border.color: themeBridge.borderSubtle

                        Image {
                            anchors.centerIn: parent
                            width: 34
                            height: 34
                            source: launcherBridge.selectedInstanceIconUrl
                            sourceSize.width: 48
                            sourceSize.height: 48
                            fillMode: Image.PreserveAspectFit
                            smooth: true
                            asynchronous: true
                        }
                    }

                    ColumnLayout {
                        Layout.fillWidth: true
                        spacing: 2

                        Text {
                            Layout.fillWidth: true
                            text: launcherBridge.selectedInstanceName
                            color: themeBridge.textPrimary
                            font.pixelSize: themeBridge.fontMd
                            font.weight: Font.Bold
                            elide: Text.ElideRight
                        }

                        Text {
                            Layout.fillWidth: true
                            text: launcherBridge.selectedInstanceSummary
                            color: themeBridge.textSecondary
                            font.pixelSize: themeBridge.fontXs
                            elide: Text.ElideRight
                        }
                    }
                }
            }

            Rectangle {
                Layout.fillWidth: true
                Layout.preferredHeight: 1
                color: themeBridge.borderSubtle
            }

            Flickable {
                id: instanceScroll
                Layout.fillWidth: true
                Layout.fillHeight: true
                contentWidth: width
                contentHeight: instanceContent.implicitHeight + themeBridge.spacingLg * 2
                clip: true
                interactive: root.showingInstance

                ScrollBar.vertical: ScrollBar { policy: ScrollBar.AsNeeded }

                ColumnLayout {
                    id: instanceContent
                    width: instanceScroll.width - themeBridge.spacingLg * 2
                    x: themeBridge.spacingLg
                    y: themeBridge.spacingMd
                    spacing: themeBridge.spacingMd

                    // Status & Metadata Badges
                    Flow {
                        Layout.fillWidth: true
                        spacing: themeBridge.spacingXs

                        ArinBadge {
                            visible: launcherBridge.selectedInstanceRunning
                            text: qsTr("Running")
                            tone: "success"
                            solid: true
                        }

                        ArinBadge {
                            visible: launcherBridge.selectedInstanceGroup.length > 0
                            text: launcherBridge.selectedInstanceGroup
                            tone: "accent"
                        }

                        ArinBadge {
                            text: qsTr("Played: %1").arg(launcherBridge.selectedInstancePlayTime)
                            tone: "neutral"
                        }
                    }

                    // Quick Action Row
                    GridLayout {
                        Layout.fillWidth: true
                        columns: 2
                        columnSpacing: themeBridge.spacingXs
                        rowSpacing: themeBridge.spacingXs

                        ArinButton {
                            Layout.fillWidth: true
                            text: launcherBridge.selectedInstanceFavorite ? qsTr("★ Favorited") : qsTr("☆ Favorite")
                            variant: launcherBridge.selectedInstanceFavorite ? "primary" : "secondary"
                            onClicked: instanceModel.toggleFavorite(launcherBridge.selectedInstanceId)
                        }

                        ArinButton {
                            Layout.fillWidth: true
                            text: qsTr("Rename")
                            onClicked: root.renameInstanceRequested(launcherBridge.selectedInstanceId, launcherBridge.selectedInstanceName)
                        }

                        ArinButton {
                            Layout.fillWidth: true
                            text: qsTr("Open Folder")
                            onClicked: launcherBridge.openInstanceFolder(launcherBridge.selectedInstanceId)
                        }

                        ArinButton {
                            Layout.fillWidth: true
                            text: qsTr("Change Group")
                            onClicked: root.changeGroupRequested(launcherBridge.selectedInstanceId, launcherBridge.selectedInstanceGroup)
                        }

                        ArinButton {
                            Layout.fillWidth: true
                            text: qsTr("Copy...")
                            onClicked: launcherBridge.copyInstance(launcherBridge.selectedInstanceId)
                        }

                        ArinButton {
                            Layout.fillWidth: true
                            text: qsTr("Export...")
                            onClicked: launcherBridge.exportInstanceZip(launcherBridge.selectedInstanceId)
                        }
                    }

                    Rectangle {
                        Layout.fillWidth: true
                        Layout.preferredHeight: 1
                        color: themeBridge.borderSubtle
                    }

                    // Frequent Instance Settings (Memory & Java Overview/Override)
                    ColumnLayout {
                        Layout.fillWidth: true
                        spacing: themeBridge.spacingSm

                        Text {
                            text: qsTr("QUICK INSTANCE SETTINGS")
                            color: themeBridge.textMuted
                            font.pixelSize: themeBridge.fontXs
                            font.weight: Font.DemiBold
                        }

                        ArinCard {
                            Layout.fillWidth: true
                            elevated: true
                            implicitHeight: memCol.implicitHeight + themeBridge.spacingMd * 2

                            ColumnLayout {
                                id: memCol
                                anchors.left: parent.left
                                anchors.right: parent.right
                                anchors.top: parent.top
                                anchors.margins: themeBridge.spacingMd
                                spacing: themeBridge.spacingSm

                                ArinSwitch {
                                    Layout.fillWidth: true
                                    text: qsTr("Override Memory")
                                    checked: launcherBridge.selectedOverrideMemory
                                    onToggled: launcherBridge.setInstanceMemoryOverride(
                                        launcherBridge.selectedInstanceId,
                                        checked,
                                        launcherBridge.selectedMinMemory,
                                        launcherBridge.selectedMaxMemory
                                    )
                                }

                                ColumnLayout {
                                    visible: launcherBridge.selectedOverrideMemory
                                    Layout.fillWidth: true
                                    spacing: themeBridge.spacingXs

                                    Text {
                                        text: qsTr("Min: %1 MiB · Max: %2 MiB")
                                            .arg(launcherBridge.selectedMinMemory)
                                            .arg(launcherBridge.selectedMaxMemory)
                                        color: themeBridge.textSecondary
                                        font.pixelSize: themeBridge.fontSm
                                    }

                                    RowLayout {
                                        Layout.fillWidth: true
                                        spacing: themeBridge.spacingXs

                                        Repeater {
                                            model: [2048, 4096, 6144, 8192]

                                            ArinButton {
                                                required property int modelData
                                                Layout.fillWidth: true
                                                implicitHeight: 28
                                                text: qsTr("%1G").arg(modelData / 1024)
                                                variant: launcherBridge.selectedMaxMemory === modelData ? "primary" : "secondary"
                                                onClicked: launcherBridge.setInstanceMemoryOverride(
                                                    launcherBridge.selectedInstanceId,
                                                    true,
                                                    Math.min(launcherBridge.selectedMinMemory, modelData),
                                                    modelData
                                                )
                                            }
                                        }
                                    }

                                    RowLayout {
                                        Layout.fillWidth: true
                                        uniformCellSizes: true
                                        spacing: themeBridge.spacingSm

                                        ColumnLayout {
                                            Layout.fillWidth: true
                                            spacing: themeBridge.spacingXs

                                            Text {
                                                id: minMemoryLabel
                                                text: qsTr("Min (MiB)")
                                                color: themeBridge.textSecondary
                                                font.pixelSize: themeBridge.fontSm
                                            }

                                            MemorySpinBox {
                                                Layout.fillWidth: true
                                                Accessible.name: minMemoryLabel.text
                                                value: launcherBridge.selectedMinMemory
                                                onValueModified: launcherBridge.setInstanceMemoryOverride(
                                                    launcherBridge.selectedInstanceId,
                                                    true,
                                                    value,
                                                    Math.max(value, launcherBridge.selectedMaxMemory)
                                                )
                                            }
                                        }

                                        ColumnLayout {
                                            Layout.fillWidth: true
                                            spacing: themeBridge.spacingXs

                                            Text {
                                                id: maxMemoryLabel
                                                text: qsTr("Max (MiB)")
                                                color: themeBridge.textSecondary
                                                font.pixelSize: themeBridge.fontSm
                                            }

                                            MemorySpinBox {
                                                Layout.fillWidth: true
                                                Accessible.name: maxMemoryLabel.text
                                                value: launcherBridge.selectedMaxMemory
                                                onValueModified: launcherBridge.setInstanceMemoryOverride(
                                                    launcherBridge.selectedInstanceId,
                                                    true,
                                                    Math.min(launcherBridge.selectedMinMemory, value),
                                                    value
                                                )
                                            }
                                        }
                                    }
                                }
                            }
                        }

                        ArinCard {
                            Layout.fillWidth: true
                            elevated: true
                            implicitHeight: javaCol.implicitHeight + themeBridge.spacingMd * 2

                            ColumnLayout {
                                id: javaCol
                                anchors.left: parent.left
                                anchors.right: parent.right
                                anchors.top: parent.top
                                anchors.margins: themeBridge.spacingMd
                                spacing: themeBridge.spacingSm

                                ArinSwitch {
                                    Layout.fillWidth: true
                                    text: qsTr("Override Java Path")
                                    checked: launcherBridge.selectedOverrideJava
                                    onToggled: launcherBridge.setInstanceJavaOverride(
                                        launcherBridge.selectedInstanceId,
                                        checked,
                                        launcherBridge.selectedJavaPath
                                    )
                                }

                                ColumnLayout {
                                    visible: launcherBridge.selectedOverrideJava
                                    Layout.fillWidth: true
                                    spacing: themeBridge.spacingXs

                                    Text {
                                        Layout.fillWidth: true
                                        text: launcherBridge.selectedJavaPath.length > 0
                                            ? launcherBridge.selectedJavaPath
                                            : qsTr("Using global Java installation")
                                        color: themeBridge.textSecondary
                                        font.pixelSize: themeBridge.fontXs
                                        elide: Text.ElideMiddle
                                    }

                                    ArinButton {
                                        Layout.fillWidth: true
                                        implicitHeight: 30
                                        text: qsTr("Browse Java...")
                                        onClicked: launcherBridge.browseInstanceJava(launcherBridge.selectedInstanceId)
                                    }
                                }
                            }
                        }
                    }

                    Rectangle {
                        Layout.fillWidth: true
                        Layout.preferredHeight: 1
                        color: themeBridge.borderSubtle
                    }

                    // Stage 3 Management Entries (bridging existing Prism pages until Stage 4 QML migration)
                    ColumnLayout {
                        Layout.fillWidth: true
                        spacing: themeBridge.spacingXs

                        Text {
                            text: qsTr("INSTANCE CONTENT & TOOLS")
                            color: themeBridge.textMuted
                            font.pixelSize: themeBridge.fontXs
                            font.weight: Font.DemiBold
                        }

                        ArinListItem {
                            Layout.fillWidth: true
                            title: qsTr("Mods")
                            subtitle: qsTr("Manage loader mods")
                            onClicked: launcherBridge.openInstancePage(launcherBridge.selectedInstanceId, "mods")
                        }

                        ArinListItem {
                            Layout.fillWidth: true
                            title: qsTr("Version & Loader")
                            subtitle: qsTr("Minecraft, Fabric, Forge, NeoForge")
                            onClicked: launcherBridge.openInstancePage(launcherBridge.selectedInstanceId, "version")
                        }

                        ArinListItem {
                            Layout.fillWidth: true
                            title: qsTr("Worlds")
                            subtitle: qsTr("Singleplayer saves & backups")
                            onClicked: launcherBridge.openInstancePage(launcherBridge.selectedInstanceId, "worlds")
                        }

                        ArinListItem {
                            Layout.fillWidth: true
                            title: qsTr("Resource & Shader Packs")
                            subtitle: qsTr("Open resource packs")
                            onClicked: launcherBridge.openInstancePage(launcherBridge.selectedInstanceId, "resourcepacks")
                        }

                        ArinListItem {
                            Layout.fillWidth: true
                            title: qsTr("Console & Logs")
                            subtitle: qsTr("Live output & crash logs")
                            onClicked: launcherBridge.openInstanceLogs(launcherBridge.selectedInstanceId)
                        }

                        ArinButton {
                            Layout.fillWidth: true
                            Layout.topMargin: themeBridge.spacingXs
                            text: qsTr("All Instance Settings...")
                            onClicked: launcherBridge.openInstancePage(launcherBridge.selectedInstanceId, "settings")
                        }

                        ArinButton {
                            Layout.fillWidth: true
                            text: qsTr("Delete Instance...")
                            variant: "danger"
                            enabled: !launcherBridge.selectedInstanceRunning
                            onClicked: root.deleteInstanceRequested(launcherBridge.selectedInstanceId, launcherBridge.selectedInstanceName)
                        }
                    }
                }
            }
        }
    }

    // =========================================================================
    // Persistent Morphing Player Avatar (Detail #6)
    // Smoothly shrinks and moves to top-right corner when entering instance mode.
    // Clicking when minimized switches ONLY the right panel back to player view
    // without deselecting the current instance.
    // =========================================================================
    Item {
        id: avatarLayer
        anchors.fill: parent
        anchors.topMargin: !root.showingInstance && !avatarTransition.running ? playerScroll.y : 0
        clip: !root.showingInstance && !avatarTransition.running
        z: 10

        Rectangle {
            id: morphAvatar

            // Animate in panel coordinates so opening the clip cannot move the avatar.
            property real panelY: 0
            y: panelY - avatarLayer.y
            state: root.showingInstance ? "minimized" : "expanded"

            color: themeBridge.surfaceElevated
            border.width: avatarMouseArea.activeFocus ? 2 : 1
            border.color: avatarMouseArea.activeFocus
                ? themeBridge.focusRing
                : (avatarMouseArea.containsMouse ? themeBridge.accent : themeBridge.borderStrong)
            clip: true

            states: [
                State {
                    name: "expanded"
                    PropertyChanges {
                        morphAvatar.width: 72
                        morphAvatar.height: 72
                        morphAvatar.radius: themeBridge.radiusLg
                        morphAvatar.x: Math.round((root.width - 72) / 2)
                        morphAvatar.panelY: Math.round(playerScroll.y + playerContent.y + expandedAvatarSlot.y + 6 - playerScroll.contentY)
                    }
                },
                State {
                    name: "minimized"
                    PropertyChanges {
                        morphAvatar.width: 36
                        morphAvatar.height: 36
                        morphAvatar.radius: themeBridge.radiusSm
                        morphAvatar.x: root.width - 36 - themeBridge.spacingMd
                        morphAvatar.panelY: Math.round((instanceHeader.height - 36) / 2)
                    }
                }
            ]

            transitions: Transition {
                id: avatarTransition
                NumberAnimation {
                    properties: "x,panelY,width,height,radius"
                    duration: themeBridge.motionSlow
                    easing.type: Easing.OutCubic
                }
            }

            Image {
                anchors.fill: parent
                anchors.margins: 2
                source: accountBridge.avatarUrl
                sourceSize.width: 72
                sourceSize.height: 72
                fillMode: Image.PreserveAspectCrop
                smooth: false
                asynchronous: true
            }

            MouseArea {
                id: avatarMouseArea
                anchors.fill: parent
                enabled: root.showingInstance || (morphAvatar.y + morphAvatar.height > 0 && morphAvatar.y < avatarLayer.height)
                hoverEnabled: true
                activeFocusOnTab: true
                cursorShape: Qt.PointingHandCursor
                Accessible.role: Accessible.Button
                Accessible.name: root.showingInstance
                    ? qsTr("Show player profile and launcher settings")
                    : qsTr("Manage accounts")

                ToolTip.visible: containsMouse
                ToolTip.delay: 350
                ToolTip.text: root.showingInstance
                    ? qsTr("Switch to Player & Launcher Settings (keeps instance selected)")
                    : qsTr("Manage Accounts")

                onClicked: {
                    if (root.showingInstance) {
                        root.requestPanelMode("player")
                    } else {
                        accountBridge.openAccountsManager()
                    }
                }

                Keys.onReturnPressed: {
                    if (root.showingInstance) {
                        root.requestPanelMode("player")
                    } else {
                        accountBridge.openAccountsManager()
                    }
                }
                Keys.onSpacePressed: {
                    if (root.showingInstance) {
                        root.requestPanelMode("player")
                    } else {
                        accountBridge.openAccountsManager()
                    }
                }
            }
        }
    }
}
