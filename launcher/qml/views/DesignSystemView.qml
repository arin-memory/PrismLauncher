// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Arin Launcher Contributors

import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import "../components"

ScrollView {
    id: root

    signal toastRequested(string message, string tone)

    property real demoProgress: 0.64
    property bool demoIndeterminate: false
    property int selectedDemoRow: 0

    clip: true
    contentWidth: availableWidth

    ColumnLayout {
        width: root.availableWidth
        spacing: themeBridge.spacingLg

        Item { height: themeBridge.spacingXs }

        // Header
        ColumnLayout {
            Layout.fillWidth: true
            Layout.leftMargin: themeBridge.spacingLg
            Layout.rightMargin: themeBridge.spacingLg
            spacing: themeBridge.spacingXs

            RowLayout {
                spacing: themeBridge.spacingSm

                Text {
                    text: qsTr("Design System & Component Gallery")
                    color: themeBridge.textPrimary
                    font.pixelSize: themeBridge.fontXl
                    font.weight: Font.Bold
                }

                ArinBadge {
                    text: qsTr("Stage 2")
                    tone: "accent"
                }
            }

            Text {
                Layout.fillWidth: true
                wrapMode: Text.WordWrap
                text: qsTr("Centralized semantic tokens, WCAG AA contrast pairs, keyboard Tab focus rings, motion controls, and isolated optional platform window effects.")
                color: themeBridge.textSecondary
                font.pixelSize: themeBridge.fontBase
            }
        }

        // Card 1: Appearance, Motion & Platform Window Backdrop
        ArinCard {
            Layout.fillWidth: true
            Layout.leftMargin: themeBridge.spacingLg
            Layout.rightMargin: themeBridge.spacingLg
            implicitHeight: appearanceCol.implicitHeight + themeBridge.spacingLg * 2

            ColumnLayout {
                id: appearanceCol
                anchors.fill: parent
                anchors.margins: themeBridge.spacingLg
                spacing: themeBridge.spacingMd

                Text {
                    text: qsTr("Theme, Motion & Platform Backdrop")
                    color: themeBridge.textPrimary
                    font.pixelSize: themeBridge.fontLg
                    font.weight: Font.DemiBold
                }

                RowLayout {
                    Layout.fillWidth: true
                    spacing: themeBridge.spacingSm

                    Text {
                        text: qsTr("Color Scheme:")
                        color: themeBridge.textSecondary
                        font.pixelSize: themeBridge.fontBase
                    }

                    ArinButton {
                        text: qsTr("System")
                        variant: themeBridge.colorMode === "system" ? "primary" : "secondary"
                        onClicked: themeBridge.colorMode = "system"
                    }
                    ArinButton {
                        text: qsTr("Light")
                        variant: themeBridge.colorMode === "light" ? "primary" : "secondary"
                        onClicked: themeBridge.colorMode = "light"
                    }
                    ArinButton {
                        text: qsTr("Dark")
                        variant: themeBridge.colorMode === "dark" ? "primary" : "secondary"
                        onClicked: themeBridge.colorMode = "dark"
                    }

                    Item { Layout.fillWidth: true }

                    ArinSwitch {
                        text: qsTr("Reduce Motion")
                        checked: themeBridge.reducedMotion
                        onToggled: themeBridge.reducedMotion = checked
                    }
                }

                Rectangle {
                    Layout.fillWidth: true
                    height: 1
                    color: themeBridge.borderSubtle
                }

                ColumnLayout {
                    Layout.fillWidth: true
                    spacing: themeBridge.spacingSm

                    RowLayout {
                        Layout.fillWidth: true
                        spacing: themeBridge.spacingSm

                        Text {
                            text: qsTr("Window Backdrop (Experimental):")
                            color: themeBridge.textSecondary
                            font.pixelSize: themeBridge.fontBase
                        }

                        ArinButton {
                            text: qsTr("Opaque (Default)")
                            variant: platformWindowBridge.backdropMode === "none" ? "primary" : "secondary"
                            onClicked: platformWindowBridge.backdropMode = "none"
                        }
                        ArinButton {
                            text: qsTr("Mica")
                            enabled: platformWindowBridge.supportsMica
                            variant: platformWindowBridge.backdropMode === "mica" ? "primary" : "secondary"
                            onClicked: platformWindowBridge.backdropMode = "mica"
                        }
                        ArinButton {
                            text: qsTr("Acrylic")
                            enabled: platformWindowBridge.supportsAcrylic
                            variant: platformWindowBridge.backdropMode === "acrylic" ? "primary" : "secondary"
                            onClicked: platformWindowBridge.backdropMode = "acrylic"
                        }
                    }

                    RowLayout {
                        Layout.fillWidth: true
                        spacing: themeBridge.spacingSm

                        ArinBadge {
                            text: platformWindowBridge.backdropActive
                                ? qsTr("Translucent Active")
                                : qsTr("Opaque Fallback")
                            tone: platformWindowBridge.backdropActive ? "success" : "neutral"
                        }

                        Text {
                            Layout.fillWidth: true
                            text: platformWindowBridge.statusSummary
                            color: themeBridge.textMuted
                            font.pixelSize: themeBridge.fontSm
                            elide: Text.ElideRight
                        }
                    }
                }
            }
        }

        // Card 2: Buttons, Badges & Inputs
        ArinCard {
            Layout.fillWidth: true
            Layout.leftMargin: themeBridge.spacingLg
            Layout.rightMargin: themeBridge.spacingLg
            implicitHeight: controlsCol.implicitHeight + themeBridge.spacingLg * 2

            ColumnLayout {
                id: controlsCol
                anchors.fill: parent
                anchors.margins: themeBridge.spacingLg
                spacing: themeBridge.spacingMd

                Text {
                    text: qsTr("Buttons, Badges & Inputs")
                    color: themeBridge.textPrimary
                    font.pixelSize: themeBridge.fontLg
                    font.weight: Font.DemiBold
                }

                Flow {
                    Layout.fillWidth: true
                    spacing: themeBridge.spacingSm

                    ArinButton {
                        text: qsTr("Primary Action")
                        variant: "primary"
                        onClicked: root.toastRequested(qsTr("Primary action triggered"), "accent")
                    }
                    ArinButton {
                        text: qsTr("Secondary")
                        variant: "secondary"
                        onClicked: root.toastRequested(qsTr("Secondary action triggered"), "neutral")
                    }
                    ArinButton {
                        text: qsTr("Subtle")
                        variant: "subtle"
                        onClicked: root.toastRequested(qsTr("Subtle action triggered"), "success")
                    }
                    ArinButton {
                        text: qsTr("Danger")
                        variant: "danger"
                        onClicked: root.toastRequested(qsTr("Destructive action preview"), "danger")
                    }
                    ArinButton {
                        text: qsTr("Disabled")
                        enabled: false
                    }
                }

                Flow {
                    Layout.fillWidth: true
                    spacing: themeBridge.spacingSm

                    ArinBadge { text: qsTr("Accent"); tone: "accent" }
                    ArinBadge { text: qsTr("Neutral"); tone: "neutral" }
                    ArinBadge { text: qsTr("Success"); tone: "success" }
                    ArinBadge { text: qsTr("Warning"); tone: "warning" }
                    ArinBadge { text: qsTr("Danger"); tone: "danger" }
                    ArinBadge { text: qsTr("Solid Success"); tone: "success"; solid: true }
                    ArinBadge { text: qsTr("Solid Danger"); tone: "danger"; solid: true }
                }

                ArinSearchField {
                    Layout.fillWidth: true
                    Layout.maximumWidth: 420
                    placeholderText: qsTr("Type to test clear button & Escape shortcut...")
                }
            }
        }

        // Card 3: Progress, List Items & Empty State
        ArinCard {
            Layout.fillWidth: true
            Layout.leftMargin: themeBridge.spacingLg
            Layout.rightMargin: themeBridge.spacingLg
            implicitHeight: feedbackCol.implicitHeight + themeBridge.spacingLg * 2

            ColumnLayout {
                id: feedbackCol
                anchors.fill: parent
                anchors.margins: themeBridge.spacingLg
                spacing: themeBridge.spacingMd

                Text {
                    text: qsTr("Progress, Navigation Items & Empty States")
                    color: themeBridge.textPrimary
                    font.pixelSize: themeBridge.fontLg
                    font.weight: Font.DemiBold
                }

                ArinProgressBar {
                    Layout.fillWidth: true
                    label: root.demoIndeterminate ? qsTr("Resolving metadata...") : qsTr("Downloading sample assets")
                    value: root.demoProgress
                    indeterminate: root.demoIndeterminate
                }

                RowLayout {
                    spacing: themeBridge.spacingSm

                    ArinButton {
                        text: qsTr("-20%")
                        enabled: !root.demoIndeterminate
                        onClicked: root.demoProgress = Math.max(0, root.demoProgress - 0.2)
                    }
                    ArinButton {
                        text: qsTr("+20%")
                        enabled: !root.demoIndeterminate
                        onClicked: root.demoProgress = Math.min(1, root.demoProgress + 0.2)
                    }
                    ArinSwitch {
                        text: qsTr("Indeterminate")
                        checked: root.demoIndeterminate
                        onToggled: root.demoIndeterminate = checked
                    }
                }

                ColumnLayout {
                    Layout.fillWidth: true
                    spacing: themeBridge.spacingXs

                    ArinListItem {
                        Layout.fillWidth: true
                        title: qsTr("Fabric 1.21.4 Modpack")
                        subtitle: qsTr("Selectable list item with subtitle and badge")
                        badgeText: "42 mods"
                        selected: root.selectedDemoRow === 0
                        onClicked: root.selectedDemoRow = 0
                    }

                    ArinListItem {
                        Layout.fillWidth: true
                        title: qsTr("Vanilla Survival")
                        subtitle: qsTr("Press Tab to verify keyboard focus ring")
                        badgeText: qsTr("Ready")
                        selected: root.selectedDemoRow === 1
                        onClicked: root.selectedDemoRow = 1
                    }
                }

                ArinEmptyState {
                    Layout.fillWidth: true
                    title: qsTr("Reusable Empty State")
                    description: qsTr("Used across Instances, Mods, Worlds, and Search pages when no entries are present.")
                    actionText: qsTr("Show Sample Toast")
                    onActionClicked: root.toastRequested(qsTr("Empty state action clicked"), "accent")
                }
            }
        }

        Item { height: themeBridge.spacingLg }
    }
}
