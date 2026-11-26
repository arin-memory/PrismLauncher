// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Arin Launcher Contributors

import QtQuick
import QtQuick.Controls

Button {
    id: root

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
            if (root.primary) {
                return root.hovered || root.down ? themeBridge.accentHover : themeBridge.accent
            }
            if (root.subtle) {
                return root.hovered || root.down ? themeBridge.surfaceHover : "transparent"
            }
            return root.hovered || root.down ? themeBridge.surfaceHover : themeBridge.surfaceElevated
        }
        border.width: root.visualFocus ? 2 : (root.primary || root.subtle ? 0 : 1)
        border.color: root.visualFocus ? themeBridge.focusRing : themeBridge.borderSubtle
    }

    contentItem: Text {
        text: root.text
        font.pixelSize: 13
        font.weight: root.primary ? Font.DemiBold : Font.Medium
        color: {
            if (!root.enabled) {
                return themeBridge.textMuted
            }
            return root.primary ? themeBridge.accentText : themeBridge.textPrimary
        }
        horizontalAlignment: Text.AlignHCenter
        verticalAlignment: Text.AlignVCenter
        elide: Text.ElideRight
    }
}
