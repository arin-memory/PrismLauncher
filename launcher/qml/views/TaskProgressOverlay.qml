// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Arin Launcher Contributors

import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import "../components"

Item {
    id: root

    visible: taskCenterModel.hasVisibleTasks
    implicitWidth: Math.min(440, parent ? parent.width - 32 : 420)
    implicitHeight: cardContainer.implicitHeight

    Rectangle {
        id: cardContainer
        anchors.fill: parent
        implicitHeight: taskColumn.implicitHeight + themeBridge.spacingMd * 2
        radius: themeBridge.radiusLg
        color: themeBridge.reducedMotion ? themeBridge.surfaceBg : themeBridge.surfaceBgTranslucent
        border.width: 1
        border.color: themeBridge.borderStrong

        ColumnLayout {
            id: taskColumn
            anchors.left: parent.left
            anchors.right: parent.right
            anchors.top: parent.top
            anchors.margins: themeBridge.spacingMd
            spacing: themeBridge.spacingSm

            RowLayout {
                Layout.fillWidth: true
                spacing: themeBridge.spacingSm

                Text {
                    text: taskCenterModel.hasActiveTasks
                        ? qsTr("In Progress (%1)").arg(taskCenterModel.activeCount)
                        : qsTr("Recent Tasks")
                    color: themeBridge.textPrimary
                    font.pixelSize: themeBridge.fontSm
                    font.weight: Font.DemiBold
                    Layout.fillWidth: true
                }

                ArinButton {
                    visible: !taskCenterModel.hasActiveTasks && taskCenterModel.count > 0
                    text: qsTr("Clear")
                    variant: "subtle"
                    implicitHeight: 26
                    onClicked: taskCenterModel.clearFinished()
                }
            }

            Repeater {
                model: taskCenterModel

                Rectangle {
                    id: taskRow
                    required property string taskId
                    required property string title
                    required property string status
                    required property string details
                    required property real progress
                    required property bool indeterminate
                    required property bool canAbort
                    required property string state
                    required property string errorText

                    Layout.fillWidth: true
                    implicitHeight: rowLayout.implicitHeight + themeBridge.spacingSm * 2
                    radius: themeBridge.radiusMd
                    color: themeBridge.surfaceElevated
                    border.width: 1
                    border.color: state === "failed" ? themeBridge.danger : themeBridge.borderSubtle

                    ColumnLayout {
                        id: rowLayout
                        anchors.left: parent.left
                        anchors.right: parent.right
                        anchors.top: parent.top
                        anchors.margins: themeBridge.spacingSm
                        spacing: themeBridge.spacingXs

                        RowLayout {
                            Layout.fillWidth: true
                            spacing: themeBridge.spacingSm

                            Text {
                                Layout.fillWidth: true
                                text: taskRow.title
                                color: themeBridge.textPrimary
                                font.pixelSize: themeBridge.fontBase
                                font.weight: Font.DemiBold
                                elide: Text.ElideRight
                            }

                            ArinButton {
                                visible: taskRow.state === "running" && taskRow.canAbort
                                text: qsTr("Cancel")
                                variant: "danger"
                                implicitHeight: 26
                                onClicked: taskCenterModel.abortTask(taskRow.taskId)
                            }

                            ArinIconButton {
                                visible: taskRow.state !== "running"
                                implicitWidth: 26
                                implicitHeight: 26
                                glyph: "✕"
                                accessibleLabel: qsTr("Dismiss task")
                                onClicked: taskCenterModel.dismissTask(taskRow.taskId)
                            }
                        }

                        ArinProgressBar {
                            Layout.fillWidth: true
                            value: taskRow.progress
                            indeterminate: taskRow.state === "running" && taskRow.indeterminate
                            label: taskRow.status
                            tone: {
                                if (taskRow.state === "succeeded") return "success"
                                if (taskRow.state === "failed") return "danger"
                                if (taskRow.state === "aborted") return "warning"
                                return "accent"
                            }
                        }

                        Text {
                            visible: taskRow.details.length > 0 && taskRow.details !== taskRow.status
                            Layout.fillWidth: true
                            text: taskRow.details
                            color: taskRow.state === "failed" ? themeBridge.dangerText : themeBridge.textMuted
                            font.pixelSize: themeBridge.fontXs
                            elide: Text.ElideRight
                        }
                    }
                }
            }
        }
    }
}
