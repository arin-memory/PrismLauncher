// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Arin Launcher Contributors

import QtQuick

Rectangle {
    id: root

    property string text: ""
    // Supported tones: "accent", "neutral", "success", "warning", "danger"
    property string tone: "accent"
    property bool solid: false

    implicitWidth: label.implicitWidth + themeBridge.spacingSm * 2
    implicitHeight: label.implicitHeight + themeBridge.spacingXs * 2
    radius: themeBridge.radiusSm
    color: {
        if (solid) {
            if (tone === "success") return themeBridge.success
            if (tone === "warning") return themeBridge.warning
            if (tone === "danger") return themeBridge.danger
            if (tone === "neutral") return themeBridge.surfaceElevated
            return themeBridge.accent
        }
        if (tone === "success") return themeBridge.successSoftBg
        if (tone === "warning") return themeBridge.warningSoftBg
        if (tone === "danger") return themeBridge.dangerSoftBg
        if (tone === "neutral") return themeBridge.surfaceElevated
        return themeBridge.badgeBg
    }
    border.width: tone === "neutral" ? 1 : 0
    border.color: themeBridge.borderSubtle

    Accessible.role: Accessible.StaticText
    Accessible.name: text

    Behavior on color {
        ColorAnimation { duration: themeBridge.motionFast }
    }

    Text {
        id: label
        anchors.centerIn: parent
        text: root.text
        color: {
            if (root.solid) {
                return root.tone === "neutral" ? themeBridge.textPrimary : themeBridge.accentText
            }
            if (root.tone === "success") return themeBridge.successText
            if (root.tone === "warning") return themeBridge.warningText
            if (root.tone === "danger") return themeBridge.dangerText
            if (root.tone === "neutral") return themeBridge.textSecondary
            return themeBridge.badgeText
        }
        font.pixelSize: themeBridge.fontXs
        font.weight: Font.Medium
    }
}
