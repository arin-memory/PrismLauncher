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
    caps.platformName = QGuiApplication::platformName();
    caps.statusSummary = QStringLiteral("Standard opaque mode");
    return caps;
}

bool applyWindowAppearance(QWindow*, BackdropMode, bool)
{
    return false;
}

}  // namespace Arin::Platform
