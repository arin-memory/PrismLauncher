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
#include <QString>

class Application;

namespace Arin::Qml {

class LauncherBridge : public QObject {
    Q_OBJECT
    Q_PROPERTY(QString displayName READ displayName CONSTANT)
    Q_PROPERTY(QString version READ version CONSTANT)
    Q_PROPERTY(QString upstreamSummary READ upstreamSummary CONSTANT)
    Q_PROPERTY(QString dataPath READ dataPath CONSTANT)
    Q_PROPERTY(bool supportsMSA READ supportsMSA NOTIFY capabilitiesChanged)
    Q_PROPERTY(bool supportsFlame READ supportsFlame NOTIFY capabilitiesChanged)
    Q_PROPERTY(bool updaterEnabled READ updaterEnabled CONSTANT)

    Q_PROPERTY(QString activeAccountName READ activeAccountName NOTIFY accountStateChanged)
    Q_PROPERTY(bool hasValidAccount READ hasValidAccount NOTIFY accountStateChanged)

    Q_PROPERTY(QString selectedInstanceId READ selectedInstanceId NOTIFY selectedInstanceChanged)
    Q_PROPERTY(QString selectedInstanceName READ selectedInstanceName NOTIFY selectedInstanceChanged)
    Q_PROPERTY(QString selectedInstanceSummary READ selectedInstanceSummary NOTIFY selectedInstanceChanged)
    Q_PROPERTY(QString selectedInstanceGroup READ selectedInstanceGroup NOTIFY selectedInstanceChanged)
    Q_PROPERTY(QString selectedInstanceIconUrl READ selectedInstanceIconUrl NOTIFY selectedInstanceChanged)
    Q_PROPERTY(bool selectedInstanceRunning READ selectedInstanceRunning NOTIFY selectedInstanceChanged)
    Q_PROPERTY(QString statusMessage READ statusMessage NOTIFY statusMessageChanged)

   public:
    explicit LauncherBridge(Application* app, QObject* parent = nullptr);

    QString displayName() const;
    QString version() const;
    QString upstreamSummary() const;
    QString dataPath() const;
    bool supportsMSA() const;
    bool supportsFlame() const;
    bool updaterEnabled() const;

    QString activeAccountName() const;
    bool hasValidAccount() const;

    QString selectedInstanceId() const { return m_selectedInstanceId; }
    QString selectedInstanceName() const;
    QString selectedInstanceSummary() const;
    QString selectedInstanceGroup() const;
    QString selectedInstanceIconUrl() const;
    bool selectedInstanceRunning() const;
    QString statusMessage() const { return m_statusMessage; }

    Q_INVOKABLE void selectInstance(const QString& instanceId);
    Q_INVOKABLE void launchInstance(const QString& instanceId);
    Q_INVOKABLE void killInstance(const QString& instanceId);
    Q_INVOKABLE void editInstance(const QString& instanceId);
    Q_INVOKABLE void openInstanceFolder(const QString& instanceId);
    Q_INVOKABLE void openLegacyMainWindow();
    Q_INVOKABLE void openGlobalSettings(const QString& page = QString());
    Q_INVOKABLE void openAboutDialog();

   signals:
    void capabilitiesChanged();
    void accountStateChanged();
    void selectedInstanceChanged();
    void statusMessageChanged();

   private:
    void setStatusMessage(const QString& message);

    Application* m_app = nullptr;
    QString m_selectedInstanceId;
    QString m_statusMessage;
};

}  // namespace Arin::Qml
