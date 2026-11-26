// SPDX-License-Identifier: GPL-3.0-only
/*
 *  Arin Launcher - Minecraft Launcher
 *  Copyright (C) 2026 Arin Launcher Contributors
 *
 *  This program is free software: you can redistribute it and/or modify
 *  it under the terms of the GNU General Public License as published by
 *  the Free Software Foundation, version 3.
 */

#include "PlatformWindowBridge.h"

#include <QWindow>

#include "ThemeBridge.h"
#include "settings/SettingsObject.h"

namespace Arin::Qml {

namespace {
constexpr auto kBackdropSettingKey = "ArinBackdropEffect";
}  // namespace

PlatformWindowBridge::PlatformWindowBridge(ThemeBridge* theme, SettingsObject* settings, QObject* parent)
    : QObject(parent), m_caps(Platform::queryCapabilities()), m_theme(theme), m_settings(settings)
{
    if (m_settings != nullptr) {
        if (!m_settings->getSetting(kBackdropSettingKey)) {
            m_settings->registerSetting(kBackdropSettingKey, QStringLiteral("none"));
        }
        const QString saved = m_settings->get(kBackdropSettingKey).toString().trimmed().toLower();
        if (saved == QLatin1String("mica") || saved == QLatin1String("acrylic") || saved == QLatin1String("none")) {
            m_backdropMode = saved;
        }
    }

    if (m_theme != nullptr) {
        connect(m_theme, &ThemeBridge::themeChanged, this, [this]() { applyCurrentAppearance(); });
    }
}

void PlatformWindowBridge::attachWindow(QWindow* window)
{
    m_window = window;
    applyCurrentAppearance();
}

void PlatformWindowBridge::setBackdropMode(const QString& mode)
{
    const QString normalized = mode.trimmed().toLower();
    if (normalized != QLatin1String("none") && normalized != QLatin1String("mica") && normalized != QLatin1String("acrylic")) {
        return;
    }
    if (normalized == QLatin1String("mica") && !m_caps.supportsMica) {
        return;
    }
    if (normalized == QLatin1String("acrylic") && !m_caps.supportsAcrylic) {
        return;
    }

    if (m_backdropMode == normalized) {
        return;
    }

    m_backdropMode = normalized;
    if (m_settings != nullptr) {
        m_settings->set(kBackdropSettingKey, m_backdropMode);
    }
    applyCurrentAppearance();
    emit backdropChanged();
}

void PlatformWindowBridge::applyCurrentAppearance()
{
    const bool isDark = m_theme != nullptr ? m_theme->isDark() : true;
    const bool nextActive =
        m_window != nullptr ? Platform::applyWindowAppearance(m_window.data(), parseMode(m_backdropMode), isDark) : false;

    if (m_backdropActive != nextActive) {
        m_backdropActive = nextActive;
        emit backdropChanged();
    }
}

Platform::BackdropMode PlatformWindowBridge::parseMode(const QString& mode)
{
    if (mode == QLatin1String("mica")) {
        return Platform::BackdropMode::Mica;
    }
    if (mode == QLatin1String("acrylic")) {
        return Platform::BackdropMode::Acrylic;
    }
    return Platform::BackdropMode::None;
}

}  // namespace Arin::Qml
