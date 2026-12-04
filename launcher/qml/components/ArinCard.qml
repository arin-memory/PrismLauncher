// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Arin Launcher Contributors
// Modified 2026-12-04 by Arin Launcher Contributors for translucent card surfaces.

import QtQuick

Rectangle {
    id: root

    property bool selected: false
    property bool hovered: false
    property bool focused: false
    property bool elevated: false
    property bool translucent: false

    radius: themeBridge.radiusMd
    color: {
        if (selected) return translucent ? themeBridge.cardSelectedOverImage : themeBridge.surfaceSelected
        if (hovered) return translucent ? themeBridge.cardHoverOverImage : themeBridge.surfaceHover
        if (translucent) return themeBridge.cardBgOverImage
        return elevated ? themeBridge.surfaceElevated : themeBridge.surfaceBg
    }
    border.width: focused || selected ? 2 : 1
    border.color: {
        if (focused) return themeBridge.focusRing
        if (selected) return themeBridge.accent
        return themeBridge.borderSubtle
    }

    Behavior on color {
        ColorAnimation { duration: themeBridge.motionFast }
    }
    Behavior on border.color {
        ColorAnimation { duration: themeBridge.motionFast }
    }
}
