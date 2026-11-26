// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Arin Launcher Contributors

import QtQuick

Rectangle {
    id: root

    property string text: ""
    property color backgroundColor: themeBridge.badgeBg
    property color textColor: themeBridge.badgeText

    implicitWidth: label.implicitWidth + themeBridge.spacingSm * 2
    implicitHeight: label.implicitHeight + themeBridge.spacingXs * 2
    radius: themeBridge.radiusSm
    color: backgroundColor

    Accessible.role: Accessible.StaticText
    Accessible.name: text

    Text {
        id: label
        anchors.centerIn: parent
        text: root.text
        color: root.textColor
        font.pixelSize: 11
        font.weight: Font.Medium
    }
}
