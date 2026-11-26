// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Arin Launcher Contributors

import QtQuick
import QtQuick.Controls

TextField {
    id: root

    activeFocusOnTab: true
    implicitHeight: 36
    leftPadding: themeBridge.spacingMd
    rightPadding: themeBridge.spacingMd
    color: themeBridge.textPrimary
    placeholderTextColor: themeBridge.textMuted
    selectionColor: themeBridge.accent
    selectedTextColor: themeBridge.accentText
    font.pixelSize: 13

    Accessible.role: Accessible.EditableText
    Accessible.name: placeholderText

    background: Rectangle {
        radius: themeBridge.radiusSm
        color: themeBridge.surfaceBg
        border.width: root.activeFocus ? 2 : 1
        border.color: root.activeFocus ? themeBridge.focusRing : themeBridge.borderSubtle
    }
}
