// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Arin Launcher Contributors

import QtQuick
import QtQuick.Controls

TextField {
    id: root

    activeFocusOnTab: true
    implicitHeight: 36
    leftPadding: themeBridge.spacingMd
    rightPadding: clearBtn.visible ? (clearBtn.width + themeBridge.spacingSm) : themeBridge.spacingMd
    color: themeBridge.textPrimary
    placeholderTextColor: themeBridge.textMuted
    selectionColor: themeBridge.accent
    selectedTextColor: themeBridge.accentText
    font.pixelSize: themeBridge.fontBase

    Accessible.role: Accessible.EditableText
    Accessible.name: placeholderText

    Keys.onEscapePressed: {
        if (text.length > 0) {
            text = ""
        }
    }

    background: Rectangle {
        radius: themeBridge.radiusSm
        color: themeBridge.surfaceBg
        border.width: root.activeFocus ? 2 : 1
        border.color: root.activeFocus ? themeBridge.focusRing : themeBridge.borderSubtle

        Behavior on border.color {
            ColorAnimation { duration: themeBridge.motionFast }
        }
    }

    ArinIconButton {
        id: clearBtn
        anchors.right: parent.right
        anchors.rightMargin: themeBridge.spacingXs
        anchors.verticalCenter: parent.verticalCenter
        implicitWidth: 26
        implicitHeight: 26
        visible: root.text.length > 0
        glyph: "✕"
        accessibleLabel: qsTr("Clear search")
        onClicked: root.text = ""
    }
}
