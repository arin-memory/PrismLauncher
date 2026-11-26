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

#include <QObject>
#include <QPointer>
#include <QString>

#include "platform/PlatformWindowEffects.h"

class QWindow;
class SettingsObject;

namespace Arin::Qml {

class ThemeBridge;

class PlatformWindowBridge : public QObject {
    Q_OBJECT
    Q_PROPERTY(QString platformName READ platformName CONSTANT)
    Q_PROPERTY(QString statusSummary READ statusSummary CONSTANT)
    Q_PROPERTY(bool supportsMica READ supportsMica CONSTANT)
    Q_PROPERTY(bool supportsAcrylic READ supportsAcrylic CONSTANT)
    Q_PROPERTY(bool supportsKdeBlur READ supportsKdeBlur CONSTANT)
    Q_PROPERTY(QString backdropMode READ backdropMode WRITE setBackdropMode NOTIFY backdropChanged)
    Q_PROPERTY(bool backdropActive READ backdropActive NOTIFY backdropChanged)

   public:
    explicit PlatformWindowBridge(ThemeBridge* theme, SettingsObject* settings = nullptr, QObject* parent = nullptr);

    void attachWindow(QWindow* window);

    QString platformName() const { return m_caps.platformName; }
    QString statusSummary() const { return m_caps.statusSummary; }
    bool supportsMica() const { return m_caps.supportsMica; }
    bool supportsAcrylic() const { return m_caps.supportsAcrylic; }
    bool supportsKdeBlur() const { return m_caps.supportsKdeBlur; }

    QString backdropMode() const { return m_backdropMode; }
    void setBackdropMode(const QString& mode);

    bool backdropActive() const { return m_backdropActive; }

   signals:
    void backdropChanged();

   private:
    void applyCurrentAppearance();
    static Platform::BackdropMode parseMode(const QString& mode);

    Platform::PlatformCapabilities m_caps;
    ThemeBridge* m_theme = nullptr;
    SettingsObject* m_settings = nullptr;
    QPointer<QWindow> m_window;
    QString m_backdropMode = QStringLiteral("none");
    bool m_backdropActive = false;
};

}  // namespace Arin::Qml
