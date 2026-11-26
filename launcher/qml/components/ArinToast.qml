// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Arin Launcher Contributors

import QtQuick
import QtQuick.Layouts

Rectangle {
    id: root

    property string message: ""
    property string tone: "neutral"  // "neutral", "accent", "success", "warning", "danger"
    property bool shown: false

    signal dismissed()

    visible: opacity > 0.01
    opacity: shown ? 1.0 : 0.0
    implicitWidth: Math.min(480, row.implicitWidth + themeBridge.spacingMd * 2)
    implicitHeight: row.implicitHeight + themeBridge.spacingSm * 2
    radius: themeBridge.radiusMd
    color: themeBridge.surfaceElevated
    border.width: 1
    border.color: {
        if (tone === "success") return themeBridge.success
        if (tone === "warning") return themeBridge.warning
        if (tone === "danger") return themeBridge.danger
        if (tone === "accent") return themeBridge.accent
        return themeBridge.borderStrong
    }

    Accessible.role: Accessible.AlertMessage
    Accessible.name: message

    Behavior on opacity {
        NumberAnimation { duration: themeBridge.motionNormal }
    }

    RowLayout {
        id: row
        anchors.fill: parent
        anchors.leftMargin: themeBridge.spacingMd
        anchors.rightMargin: themeBridge.spacingSm
        anchors.topMargin: themeBridge.spacingSm
        anchors.bottomMargin: themeBridge.spacingSm
        spacing: themeBridge.spacingSm

        Rectangle {
            width: 8
            height: 8
            radius: themeBridge.radiusFull
            color: {
                if (root.tone === "success") return themeBridge.success
                if (root.tone === "warning") return themeBridge.warning
                if (root.tone === "danger") return themeBridge.danger
                if (root.tone === "accent") return themeBridge.accent
                return themeBridge.textSecondary
            }
        }

        Text {
            Layout.fillWidth: true
            text: root.message
            color: themeBridge.textPrimary
            font.pixelSize: themeBridge.fontBase
            elide: Text.ElideRight
        }

        ArinIconButton {
            implicitWidth: 26
            implicitHeight: 26
            glyph: "✕"
            accessibleLabel: qsTr("Dismiss notification")
            onClicked: {
                root.shown = false
                root.dismissed()
            }
        }
    }
}
