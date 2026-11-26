// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Arin Launcher Contributors

import QtQuick
import QtQuick.Controls

Button {
    id: root

    // Supported variants: "secondary", "primary", "subtle", "danger"
    property string variant: primary ? "primary" : (subtle ? "subtle" : "secondary")
    property bool primary: false
    property bool subtle: false

    activeFocusOnTab: true
    implicitHeight: 34
    leftPadding: themeBridge.spacingMd
    rightPadding: themeBridge.spacingMd

    Accessible.role: Accessible.Button
    Accessible.name: text

    background: Rectangle {
        radius: themeBridge.radiusSm
        color: {
            if (!root.enabled) {
                return themeBridge.surfaceElevated
            }
            if (root.variant === "primary") {
                return root.hovered || root.down ? themeBridge.accentHover : themeBridge.accent
            }
            if (root.variant === "danger") {
                return root.hovered || root.down ? themeBridge.dangerHover : themeBridge.danger
            }
            if (root.variant === "subtle") {
                return root.hovered || root.down ? themeBridge.surfaceHover : "transparent"
            }
            return root.hovered || root.down ? themeBridge.surfaceHover : themeBridge.surfaceElevated
        }
        border.width: root.visualFocus ? 2 : (root.variant === "secondary" ? 1 : 0)
        border.color: root.visualFocus ? themeBridge.focusRing : themeBridge.borderSubtle

        Behavior on color {
            ColorAnimation { duration: themeBridge.motionFast }
        }
    }

    contentItem: Text {
        text: root.text
        font.pixelSize: themeBridge.fontBase
        font.weight: (root.variant === "primary" || root.variant === "danger") ? Font.DemiBold : Font.Medium
        color: {
            if (!root.enabled) {
                return themeBridge.textMuted
            }
            if (root.variant === "primary" || root.variant === "danger") {
                return themeBridge.accentText
            }
            return themeBridge.textPrimary
        }
        horizontalAlignment: Text.AlignHCenter
        verticalAlignment: Text.AlignVCenter
        elide: Text.ElideRight
    }
}
