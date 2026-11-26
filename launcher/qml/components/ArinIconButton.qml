// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Arin Launcher Contributors

import QtQuick
import QtQuick.Controls

Button {
    id: root

    property string glyph: ""
    property string accessibleLabel: ""

    activeFocusOnTab: true
    implicitWidth: 32
    implicitHeight: 32
    padding: 0

    Accessible.role: Accessible.Button
    Accessible.name: accessibleLabel.length > 0 ? accessibleLabel : glyph

    ToolTip.visible: hovered && accessibleLabel.length > 0
    ToolTip.delay: 450
    ToolTip.text: accessibleLabel

    background: Rectangle {
        radius: themeBridge.radiusSm
        color: {
            if (!root.enabled) return "transparent"
            return root.hovered || root.down ? themeBridge.surfaceHover : "transparent"
        }
        border.width: root.visualFocus ? 2 : 0
        border.color: themeBridge.focusRing

        Behavior on color {
            ColorAnimation { duration: themeBridge.motionFast }
        }
    }

    contentItem: Text {
        text: root.glyph
        color: root.enabled ? themeBridge.textPrimary : themeBridge.textMuted
        font.pixelSize: themeBridge.fontBase
        font.weight: Font.Medium
        horizontalAlignment: Text.AlignHCenter
        verticalAlignment: Text.AlignVCenter
    }
}
