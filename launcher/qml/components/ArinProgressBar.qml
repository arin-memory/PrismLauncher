// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Arin Launcher Contributors

import QtQuick
import QtQuick.Layouts

ColumnLayout {
    id: root

    property real value: 0.0        // 0.0 .. 1.0
    property bool indeterminate: false
    property string label: ""
    property string tone: "accent"  // "accent", "success", "warning", "danger"

    spacing: themeBridge.spacingXs
    Accessible.role: Accessible.ProgressBar
    Accessible.name: label.length > 0 ? label : qsTr("Progress")

    RowLayout {
        Layout.fillWidth: true
        visible: root.label.length > 0 || !root.indeterminate

        Text {
            Layout.fillWidth: true
            text: root.label
            color: themeBridge.textSecondary
            font.pixelSize: themeBridge.fontSm
            elide: Text.ElideRight
        }

        Text {
            visible: !root.indeterminate
            text: Math.round(Math.max(0, Math.min(1, root.value)) * 100) + "%"
            color: themeBridge.textMuted
            font.pixelSize: themeBridge.fontSm
            font.weight: Font.Medium
        }
    }

    Rectangle {
        id: track
        Layout.fillWidth: true
        implicitHeight: 8
        radius: themeBridge.radiusFull
        color: themeBridge.surfaceElevated
        border.width: 1
        border.color: themeBridge.borderSubtle
        clip: true

        Rectangle {
            id: fillBar
            height: parent.height
            radius: parent.radius
            color: {
                if (root.tone === "success") return themeBridge.success
                if (root.tone === "warning") return themeBridge.warning
                if (root.tone === "danger") return themeBridge.danger
                return themeBridge.accent
            }
            width: root.indeterminate
                ? Math.max(40, track.width * 0.32)
                : track.width * Math.max(0, Math.min(1, root.value))
            x: root.indeterminate ? indeterminateOffset : 0

            property real indeterminateOffset: 0

            Behavior on width {
                enabled: !root.indeterminate
                NumberAnimation { duration: themeBridge.motionFast; easing.type: Easing.OutCubic }
            }

            SequentialAnimation on indeterminateOffset {
                running: root.indeterminate && root.visible && !themeBridge.reducedMotion
                loops: Animation.Infinite
                NumberAnimation {
                    from: -fillBar.width
                    to: track.width
                    duration: 1200
                    easing.type: Easing.InOutQuad
                }
            }
        }
    }
}
