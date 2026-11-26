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

#include "settings/SettingsObject.h"

namespace Arin::Qml {

namespace {
constexpr auto kColorModeKey = "ArinColorMode";
constexpr auto kReducedMotionKey = "ArinReducedMotion";
}  // namespace

ThemeBridge::ThemeBridge(SettingsObject* settings, QObject* parent) : QObject(parent), m_settings(settings)
{
    if (m_settings != nullptr) {
        if (!m_settings->getSetting(kColorModeKey)) {
            m_settings->registerSetting(kColorModeKey, QStringLiteral("system"));
        }
        if (!m_settings->getSetting(kReducedMotionKey)) {
            m_settings->registerSetting(kReducedMotionKey, false);
        }

        const QString savedMode = m_settings->get(kColorModeKey).toString().trimmed().toLower();
        if (savedMode == QLatin1String("system") || savedMode == QLatin1String("light") || savedMode == QLatin1String("dark")) {
            m_colorMode = savedMode;
        }
        m_reducedMotion = m_settings->get(kReducedMotionKey).toBool();
    }

    if (auto* hints = QGuiApplication::styleHints(); hints != nullptr) {
        connect(hints, &QStyleHints::colorSchemeChanged, this, [this](Qt::ColorScheme) { recalculateDarkState(); });
    }
    recalculateDarkState();
}

void ThemeBridge::setColorMode(const QString& mode)
{
    const QString normalized = mode.trimmed().toLower();
    if (normalized != QLatin1String("system") && normalized != QLatin1String("light") && normalized != QLatin1String("dark")) {
        return;
    }
    if (m_colorMode == normalized) {
        return;
    }
    m_colorMode = normalized;
    if (m_settings != nullptr) {
        m_settings->set(kColorModeKey, m_colorMode);
    }
    recalculateDarkState();
    emit themeChanged();
}

void ThemeBridge::setReducedMotion(bool reduced)
{
    if (m_reducedMotion == reduced) {
        return;
    }
    m_reducedMotion = reduced;
    if (m_settings != nullptr) {
        m_settings->set(kReducedMotionKey, m_reducedMotion);
    }
    emit motionChanged();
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
