// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Arin Launcher Contributors
// Modified 2026-12-04 by Arin Launcher Contributors for the borderless toolbar.
// Modified 2026-12-04 by Arin Launcher Contributors for search focus shortcuts.

import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import "../components"

Item {
    id: root

    readonly property bool searchHasFocus: searchBox.activeFocus

    signal newInstanceRequested()

    implicitHeight: 44

    function focusSearch() {
        searchBox.forceActiveFocus()
        searchBox.selectAll()
    }

    function clearSearchFocus() {
        searchBox.focus = false
    }

    RowLayout {
        anchors.fill: parent
        spacing: themeBridge.spacingSm

        ArinButton {
            text: qsTr("+ New / Import")
            variant: "primary"
            onClicked: root.newInstanceRequested()
        }

        ArinSearchField {
            id: searchBox
            Layout.fillWidth: true
            placeholderText: qsTr("Search instances, groups, or Minecraft version...")
            text: instanceModel.searchQuery
            onTextChanged: instanceModel.searchQuery = text
        }

        // Optional favorites filter toggle (controlled by Launcher Settings)
        ArinButton {
            visible: instanceModel.showFavoritesFilterToggle
            text: instanceModel.favoritesOnly ? qsTr("★ Favorites") : qsTr("☆ Favorites")
            variant: instanceModel.favoritesOnly ? "primary" : "secondary"
            onClicked: instanceModel.favoritesOnly = !instanceModel.favoritesOnly
        }

        // Sort selector button + popup menu
        ArinButton {
            id: sortButton
            text: {
                if (instanceModel.sortMode === "name") return qsTr("Sort: Name")
                if (instanceModel.sortMode === "playTime") return qsTr("Sort: Play Time")
                if (instanceModel.sortMode === "recentlyAdded") return qsTr("Sort: Recent")
                return qsTr("Sort: Last Played")
            }
            onClicked: sortMenu.open()

            Menu {
                id: sortMenu
                y: sortButton.height + 6
                width: 184
                padding: 6

                background: Rectangle {
                    radius: themeBridge.radiusMd
                    color: themeBridge.surfaceBg
                    border.width: 1
                    border.color: themeBridge.borderStrong
                }

                ArinMenuItem {
                    text: qsTr("Last Played")
                    checkable: true
                    autoExclusive: true
                    checked: instanceModel.sortMode === "lastPlayed"
                    onTriggered: instanceModel.sortMode = "lastPlayed"
                }
                ArinMenuItem {
                    text: qsTr("Name (A–Z)")
                    checkable: true
                    autoExclusive: true
                    checked: instanceModel.sortMode === "name"
                    onTriggered: instanceModel.sortMode = "name"
                }
                ArinMenuItem {
                    text: qsTr("Play Time")
                    checkable: true
                    autoExclusive: true
                    checked: instanceModel.sortMode === "playTime"
                    onTriggered: instanceModel.sortMode = "playTime"
                }
                ArinMenuItem {
                    text: qsTr("Recently Added")
                    checkable: true
                    autoExclusive: true
                    checked: instanceModel.sortMode === "recentlyAdded"
                    onTriggered: instanceModel.sortMode = "recentlyAdded"
                }
            }
        }
    }
}
