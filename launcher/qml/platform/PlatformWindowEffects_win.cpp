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

#include <QLibrary>
#include <QOperatingSystemVersion>
#include <QWindow>

#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>

namespace Arin::Platform {

namespace {

struct DwmMargins {
    int cxLeftWidth;
    int cxRightWidth;
    int cyTopHeight;
    int cyBottomHeight;
};

using DwmSetWindowAttributeFn = HRESULT(WINAPI*)(HWND, DWORD, LPCVOID, DWORD);
using DwmExtendFrameIntoClientAreaFn = HRESULT(WINAPI*)(HWND, const DwmMargins*);

constexpr DWORD kDwmwaUseImmersiveDarkMode = 20;
constexpr DWORD kDwmwaSystemBackdropType = 38;
constexpr DWORD kDwmsbtNone = 1;
constexpr DWORD kDwmsbtMainWindow = 2;       // Mica
constexpr DWORD kDwmsbtTransientWindow = 3;  // Acrylic

bool isWin11BackdropSupported()
{
    return QOperatingSystemVersion::current() >= QOperatingSystemVersion(QOperatingSystemVersion::Windows, 10, 0, 22621);
}

bool isDarkTitlebarSupported()
{
    return QOperatingSystemVersion::current() >= QOperatingSystemVersion(QOperatingSystemVersion::Windows, 10, 0, 19041);
}

}  // namespace

PlatformCapabilities queryCapabilities()
{
    PlatformCapabilities caps;
    caps.platformName = QStringLiteral("Windows");
    caps.supportsDarkTitlebar = isDarkTitlebarSupported();
    const bool win11 = isWin11BackdropSupported();
    caps.supportsMica = win11;
    caps.supportsAcrylic = win11;
    caps.supportsKdeBlur = false;
    caps.statusSummary = win11 ? QStringLiteral("Windows 11 DWM Mica / Acrylic available (opaque by default)")
                               : QStringLiteral("Windows opaque fallback mode (Win11 22H2+ required for Mica/Acrylic)");
    return caps;
}

bool applyWindowAppearance(QWindow* window, BackdropMode mode, bool darkMode)
{
    if (window == nullptr) {
        return false;
    }

    const auto hwnd = reinterpret_cast<HWND>(window->winId());
    if (hwnd == nullptr) {
        return false;
    }

    QLibrary dwm(QStringLiteral("dwmapi"));
    auto* setAttr = reinterpret_cast<DwmSetWindowAttributeFn>(dwm.resolve("DwmSetWindowAttribute"));
    auto* extendFrame = reinterpret_cast<DwmExtendFrameIntoClientAreaFn>(dwm.resolve("DwmExtendFrameIntoClientArea"));
    if (setAttr == nullptr) {
        return false;
    }

    if (isDarkTitlebarSupported()) {
        const BOOL useDark = darkMode ? TRUE : FALSE;
        setAttr(hwnd, kDwmwaUseImmersiveDarkMode, &useDark, sizeof(useDark));
    }

    if (!isWin11BackdropSupported()) {
        return false;
    }

    if (mode == BackdropMode::None) {
        const DWORD backdrop = kDwmsbtNone;
        setAttr(hwnd, kDwmwaSystemBackdropType, &backdrop, sizeof(backdrop));
        if (extendFrame != nullptr) {
            const DwmMargins margins{ 0, 0, 0, 0 };
            extendFrame(hwnd, &margins);
        }
        return false;
    }

    if (extendFrame != nullptr) {
        const DwmMargins margins{ -1, -1, -1, -1 };
        if (FAILED(extendFrame(hwnd, &margins))) {
            return false;
        }
    }

    const DWORD backdrop = (mode == BackdropMode::Acrylic) ? kDwmsbtTransientWindow : kDwmsbtMainWindow;
    return SUCCEEDED(setAttr(hwnd, kDwmwaSystemBackdropType, &backdrop, sizeof(backdrop)));
}

}  // namespace Arin::Platform
