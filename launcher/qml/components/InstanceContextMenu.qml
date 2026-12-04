// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Arin Launcher Contributors
// Modified 2026-12-04.

import QtQuick
import QtQuick.Controls

Menu {
    id: root

    property string targetInstanceId: ""
    property string targetInstanceName: ""
    property string targetInstanceGroup: ""
    property bool targetIsFavorite: false
    property bool targetIsRunning: false

    signal launchRequested(string instanceId)
    signal logsRequested(string instanceId)
    signal copyRequested(string instanceId)
    signal renameRequested(string instanceId, string currentName)
    signal moveGroupRequested(string instanceId, string currentGroup)
    signal favoriteToggled(string instanceId)
    signal exportZipRequested(string instanceId)
    signal exportMrPackRequested(string instanceId)
    signal openFolderRequested(string instanceId)
    signal deleteRequested(string instanceId, string instanceName)

    width: 204
    padding: 6

    background: Rectangle {
        radius: themeBridge.radiusMd
        color: themeBridge.surfaceBg
        border.width: 1
        border.color: themeBridge.borderStrong
    }

    ArinMenuItem {
        text: root.targetIsRunning ? qsTr("View Logs") : qsTr("Launch")
        onTriggered: {
            if (root.targetIsRunning) {
                root.logsRequested(root.targetInstanceId)
            } else {
                root.launchRequested(root.targetInstanceId)
            }
        }
    }

    MenuSeparator {
        contentItem: Rectangle {
            implicitHeight: 1
            color: themeBridge.borderSubtle
        }
    }

    ArinMenuItem {
        text: qsTr("Copy...")
        onTriggered: root.copyRequested(root.targetInstanceId)
    }

    ArinMenuItem {
        text: qsTr("Rename...")
        onTriggered: root.renameRequested(root.targetInstanceId, root.targetInstanceName)
    }

    ArinMenuItem {
        text: qsTr("Change Group...")
        onTriggered: root.moveGroupRequested(root.targetInstanceId, root.targetInstanceGroup)
    }

    ArinMenuItem {
        text: root.targetIsFavorite ? qsTr("Remove from Favorites") : qsTr("Add to Favorites")
        onTriggered: root.favoriteToggled(root.targetInstanceId)
    }

    ArinMenuItem {
        text: qsTr("Export (.zip)...")
        onTriggered: root.exportZipRequested(root.targetInstanceId)
    }

    ArinMenuItem {
        text: qsTr("Export (.mrpack)...")
        onTriggered: root.exportMrPackRequested(root.targetInstanceId)
    }

    ArinMenuItem {
        text: qsTr("Open Folder")
        onTriggered: root.openFolderRequested(root.targetInstanceId)
    }

    MenuSeparator {
        contentItem: Rectangle {
            implicitHeight: 1
            color: themeBridge.borderSubtle
        }
    }

    ArinMenuItem {
        destructive: true
        text: qsTr("Delete...")
        enabled: !root.targetIsRunning
        onTriggered: root.deleteRequested(root.targetInstanceId, root.targetInstanceName)
    }
}
