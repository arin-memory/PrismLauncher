// SPDX-License-Identifier: GPL-3.0-only
/*
 *  Arin Launcher - Minecraft Launcher
 *  Copyright (C) 2026 Arin Launcher Contributors
 *
 *  This program is free software: you can redistribute it and/or modify
 *  it under the terms of the GNU General Public License as published by
 *  the Free Software Foundation, version 3.
 */

#pragma once

#include <QString>

class QWindow;

namespace Arin::Platform {

enum class BackdropMode {
    None,
    Mica,
    Acrylic,
};

struct PlatformCapabilities {
    QString platformName;
    bool supportsDarkTitlebar = false;
    bool supportsMica = false;
    bool supportsAcrylic = false;
    bool supportsKdeBlur = false;
    QString statusSummary;
};

PlatformCapabilities queryCapabilities();

/// Applies native titlebar dark-mode flag and optional window backdrop.
/// Returns true if a translucent system backdrop is currently active; false means opaque fallback.
bool applyWindowAppearance(QWindow* window, BackdropMode mode, bool darkMode);

}  // namespace Arin::Platform
