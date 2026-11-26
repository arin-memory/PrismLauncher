// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Arin Launcher Contributors

import QtQuick
import QtQuick.Layouts

ArinCard {
    id: root

    property string title: ""
    property string description: ""
    property string actionText: ""
    signal actionClicked()

    elevated: false
    implicitWidth: 420
    implicitHeight: contentCol.implicitHeight + themeBridge.spacingLg * 2

    ColumnLayout {
        id: contentCol
        anchors.fill: parent
        anchors.margins: themeBridge.spacingLg
        spacing: themeBridge.spacingSm

        Text {
            Layout.fillWidth: true
            horizontalAlignment: Text.AlignHCenter
            text: root.title
            color: themeBridge.textPrimary
            font.pixelSize: themeBridge.fontLg
            font.weight: Font.DemiBold
            wrapMode: Text.WordWrap
        }

        Text {
            Layout.fillWidth: true
            visible: root.description.length > 0
            horizontalAlignment: Text.AlignHCenter
            text: root.description
            color: themeBridge.textSecondary
            font.pixelSize: themeBridge.fontBase
            wrapMode: Text.WordWrap
        }

        ArinButton {
            Layout.alignment: Qt.AlignHCenter
            Layout.topMargin: themeBridge.spacingSm
            visible: root.actionText.length > 0
            text: root.actionText
            variant: "primary"
            onClicked: root.actionClicked()
        }
    }
}
