// SPDX-License-Identifier: GPL-3.0-only
/*
 *  Arin Launcher - Minecraft Launcher
 *  Copyright (C) 2026 Arin Launcher Contributors
 *
 *  This program is free software: you can redistribute it and/or modify
 *  it under the terms of the GNU General Public License as published by
 *  the Free Software Foundation, version 3.
 */

#include "PlatformWindowEffects.h"

#include <QGuiApplication>

namespace Arin::Platform {

PlatformCapabilities queryCapabilities()
{
    PlatformCapabilities caps;
    const QString qpa = QGuiApplication::platformName();
    const QString desktop = qEnvironmentVariable("XDG_CURRENT_DESKTOP");
    caps.platformName = qpa.isEmpty() ? QStringLiteral("Linux") : QStringLiteral("Linux (%1)").arg(qpa);
    caps.supportsDarkTitlebar = false;
    caps.supportsMica = false;
    caps.supportsAcrylic = false;
    caps.supportsKdeBlur = false;
    caps.statusSummary = desktop.contains(QStringLiteral("KDE"), Qt::CaseInsensitive)
                             ? QStringLiteral("KDE (%1) — opaque fallback active (KWin blur integration pending Fedora verification)").arg(qpa)
                             : QStringLiteral("Linux (%1) — opaque fallback active").arg(qpa);
    return caps;
}

bool applyWindowAppearance(QWindow*, BackdropMode, bool)
{
    // Safe opaque fallback until KWin blur protocol is verified on Fedora KDE Wayland.
    return false;
}

}  // namespace Arin::Platform
