// SPDX-License-Identifier: GPL-3.0-only
/*
 *  Arin Launcher - Minecraft Launcher
 *  Copyright (C) 2026 Arin Launcher Contributors
 *
 *  This program is free software: you can redistribute it and/or modify
 *  it under the terms of the GNU General Public License as published by
 *  the Free Software Foundation, version 3.
 */

#include "ThemeBridge.h"

#include <QGuiApplication>
#include <QStyleHints>

namespace Arin::Qml {

ThemeBridge::ThemeBridge(QObject* parent) : QObject(parent)
{
    if (auto* hints = QGuiApplication::styleHints(); hints != nullptr) {
        connect(hints, &QStyleHints::colorSchemeChanged, this, [this](Qt::ColorScheme) { recalculateDarkState(); });
    }
    recalculateDarkState();
}

void ThemeBridge::setColorMode(const QString& mode)
{
    QString normalized = mode.trimmed().toLower();
    if (normalized != QLatin1String("system") && normalized != QLatin1String("light") && normalized != QLatin1String("dark")) {
        return;
    }
    if (m_colorMode == normalized) {
        return;
    }
    m_colorMode = normalized;
    recalculateDarkState();
    emit themeChanged();
}

void ThemeBridge::recalculateDarkState()
{
    bool nextDark = m_isDark;
    if (m_colorMode == QLatin1String("dark")) {
        nextDark = true;
    } else if (m_colorMode == QLatin1String("light")) {
        nextDark = false;
    } else if (auto* hints = QGuiApplication::styleHints(); hints != nullptr) {
        nextDark = hints->colorScheme() == Qt::ColorScheme::Dark;
    }

    if (m_isDark != nextDark) {
        m_isDark = nextDark;
        emit themeChanged();
    }
}

}  // namespace Arin::Qml
