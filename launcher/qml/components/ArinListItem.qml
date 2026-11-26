// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Arin Launcher Contributors

import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

ItemDelegate {
    id: root

    property string title: ""
    property string subtitle: ""
    property string badgeText: ""
    property bool selected: false

    activeFocusOnTab: true
    implicitHeight: subtitle.length > 0 ? 48 : 36
    leftPadding: themeBridge.spacingMd
    rightPadding: themeBridge.spacingSm

    Accessible.role: Accessible.ListItem
    Accessible.name: badgeText.length > 0 ? (title + " (" + badgeText + ")") : title

    background: Rectangle {
        radius: themeBridge.radiusSm
        color: {
            if (root.selected) return themeBridge.surfaceSelected
            if (root.hovered || root.down) return themeBridge.surfaceHover
            return "transparent"
        }
        border.width: root.visualFocus ? 2 : 0
        border.color: themeBridge.focusRing

        Behavior on color {
            ColorAnimation { duration: themeBridge.motionFast }
        }

        // Active selection indicator pill
        Rectangle {
            visible: root.selected
            width: 3
            height: parent.height - 12
            radius: 2
            color: themeBridge.accent
            anchors.left: parent.left
            anchors.leftMargin: 3
            anchors.verticalCenter: parent.verticalCenter
        }
    }

    contentItem: RowLayout {
        spacing: themeBridge.spacingSm

        ColumnLayout {
            Layout.fillWidth: true
            spacing: 1

            Text {
                Layout.fillWidth: true
                text: root.title
                color: themeBridge.textPrimary
                font.pixelSize: themeBridge.fontBase
                font.weight: root.selected ? Font.DemiBold : Font.Medium
                elide: Text.ElideRight
            }

            Text {
                Layout.fillWidth: true
                visible: root.subtitle.length > 0
                text: root.subtitle
                color: themeBridge.textSecondary
                font.pixelSize: themeBridge.fontXs
                elide: Text.ElideRight
            }
        }

        ArinBadge {
            visible: root.badgeText.length > 0
            text: root.badgeText
            tone: root.selected ? "accent" : "neutral"
        }
    }
}
