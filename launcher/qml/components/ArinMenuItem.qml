// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Arin Launcher Contributors

import QtQuick
import QtQuick.Controls

MenuItem {
    id: menuItem

    property bool destructive: false

    implicitHeight: 34
    padding: themeBridge.spacingXs
    spacing: themeBridge.spacingXs
    leftPadding: themeBridge.spacingSm + (mirrored ? 0 : implicitIndicatorWidth + spacing)
    rightPadding: themeBridge.spacingSm + (mirrored ? implicitIndicatorWidth + spacing : 0)

    font.pixelSize: themeBridge.fontBase
    font.weight: checked ? Font.DemiBold : Font.Medium

    contentItem: Text {
        text: menuItem.text
        font: menuItem.font
        color: {
            if (!menuItem.enabled) {
                return themeBridge.textMuted
            }
            if (menuItem.destructive) {
                return themeBridge.dangerText
            }
            if (menuItem.checked) {
                // The accent alone has low contrast on dark and highlighted surfaces.
                return themeBridge.isDark || menuItem.highlighted ? themeBridge.focusRing : themeBridge.accent
            }
            return themeBridge.textPrimary
        }
        verticalAlignment: Text.AlignVCenter
        elide: Text.ElideRight
    }

    indicator: Rectangle {
        implicitWidth: 18
        implicitHeight: 18
        x: menuItem.mirrored ? menuItem.width - width - themeBridge.spacingSm : themeBridge.spacingSm
        y: (menuItem.height - height) / 2
        visible: menuItem.checkable && menuItem.checked
        radius: themeBridge.radiusSm
        color: themeBridge.isDark && menuItem.highlighted ? themeBridge.windowBg : "transparent"

        Text {
            anchors.centerIn: parent
            text: "✓"
            color: themeBridge.accent
            font.pixelSize: themeBridge.fontMd
            font.weight: Font.DemiBold
            Accessible.ignored: true
        }
    }

    background: Rectangle {
        radius: themeBridge.radiusSm
        color: menuItem.highlighted
            ? (menuItem.destructive ? themeBridge.dangerSoftBg : themeBridge.surfaceHover)
            : "transparent"
        border.width: menuItem.visualFocus ? 2 : 0
        border.color: themeBridge.focusRing
    }
}
