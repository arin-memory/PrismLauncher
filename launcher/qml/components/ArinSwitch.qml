// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Arin Launcher Contributors

import QtQuick
import QtQuick.Controls

Switch {
    id: root

    activeFocusOnTab: true
    implicitHeight: 30
    spacing: themeBridge.spacingSm

    Accessible.role: Accessible.CheckBox
    Accessible.name: text

    indicator: Rectangle {
        implicitWidth: 42
        implicitHeight: 24
        x: root.leftPadding
        y: (parent.height - height) / 2
        radius: themeBridge.radiusFull
        color: root.checked ? themeBridge.accent : themeBridge.surfaceElevated
        border.width: root.visualFocus ? 2 : 1
        border.color: root.visualFocus ? themeBridge.focusRing : (root.checked ? themeBridge.accent : themeBridge.borderStrong)

        Behavior on color {
            ColorAnimation { duration: themeBridge.motionFast }
        }

        Rectangle {
            width: 18
            height: 18
            radius: themeBridge.radiusFull
            y: (parent.height - height) / 2
            x: root.checked ? (parent.width - width - 3) : 3
            color: root.checked ? themeBridge.accentText : themeBridge.textSecondary

            Behavior on x {
                NumberAnimation { duration: themeBridge.motionFast; easing.type: Easing.OutCubic }
            }
        }
    }

    contentItem: Text {
        text: root.text
        font.pixelSize: themeBridge.fontBase
        font.weight: Font.Medium
        color: root.enabled ? themeBridge.textPrimary : themeBridge.textMuted
        verticalAlignment: Text.AlignVCenter
        leftPadding: root.indicator.width + root.spacing
    }
}
