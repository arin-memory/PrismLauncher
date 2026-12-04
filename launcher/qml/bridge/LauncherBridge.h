// SPDX-License-Identifier: GPL-3.0-only
/*
 *  Arin Launcher - Minecraft Launcher
 *  Copyright (C) 2026 Arin Launcher Contributors
 *  Modified 2026-12-04 by Arin Launcher Contributors for UI language selection and custom backgrounds.
 *  Modified 2026-12-04 by Arin Launcher Contributors for QML URL and drop imports.
 *
 *  This program is free software: you can redistribute it and/or modify
 *  it under the terms of the GNU General Public License as published by
 *  the Free Software Foundation, version 3.
 */

#pragma once

#include <QList>
#include <QMap>
#include <QObject>
#include <QString>
#include <QTranslator>
#include <QUrl>

class Application;
class InstanceList;
class MinecraftInstance;

namespace Arin::Qml {

class InstanceListModel;
class TaskCenterModel;
class ThemeBridge;

void ensureI18nResourcesInitialized();

class LauncherBridge : public QObject {
    Q_OBJECT
    Q_PROPERTY(QString displayName READ displayName CONSTANT)
    Q_PROPERTY(QString version READ version CONSTANT)
    Q_PROPERTY(QString upstreamSummary READ upstreamSummary CONSTANT)
    Q_PROPERTY(QString dataPath READ dataPath CONSTANT)
    Q_PROPERTY(bool supportsMSA READ supportsMSA NOTIFY capabilitiesChanged)
    Q_PROPERTY(bool supportsFlame READ supportsFlame NOTIFY capabilitiesChanged)
    Q_PROPERTY(bool updaterEnabled READ updaterEnabled CONSTANT)
    Q_PROPERTY(QString uiLanguage READ uiLanguage WRITE setUiLanguage NOTIFY uiLanguageChanged)

    Q_PROPERTY(QString activeAccountName READ activeAccountName NOTIFY accountStateChanged)
    Q_PROPERTY(bool hasValidAccount READ hasValidAccount NOTIFY accountStateChanged)

    // Explicit selected instance (drives right-side inspector panel)
    Q_PROPERTY(QString selectedInstanceId READ selectedInstanceId NOTIFY selectedInstanceChanged)
    Q_PROPERTY(QString selectedInstanceName READ selectedInstanceName NOTIFY selectedInstanceChanged)
    Q_PROPERTY(QString selectedInstanceSummary READ selectedInstanceSummary NOTIFY selectedInstanceChanged)
    Q_PROPERTY(QString selectedInstanceGroup READ selectedInstanceGroup NOTIFY selectedInstanceChanged)
    Q_PROPERTY(QString selectedInstanceIconUrl READ selectedInstanceIconUrl NOTIFY selectedInstanceChanged)
    Q_PROPERTY(bool selectedInstanceRunning READ selectedInstanceRunning NOTIFY selectedInstanceChanged)
    Q_PROPERTY(bool selectedInstanceFavorite READ selectedInstanceFavorite NOTIFY selectedInstanceChanged)
    Q_PROPERTY(QString selectedInstancePlayTime READ selectedInstancePlayTime NOTIFY selectedInstanceChanged)
    Q_PROPERTY(QString selectedInstanceLastPlayed READ selectedInstanceLastPlayed NOTIFY selectedInstanceChanged)

    // Selected instance common overrides (Stage 3 right-side panel quick settings)
    Q_PROPERTY(bool selectedOverrideMemory READ selectedOverrideMemory NOTIFY selectedInstanceChanged)
    Q_PROPERTY(int selectedMinMemory READ selectedMinMemory NOTIFY selectedInstanceChanged)
    Q_PROPERTY(int selectedMaxMemory READ selectedMaxMemory NOTIFY selectedInstanceChanged)
    Q_PROPERTY(bool selectedOverrideJava READ selectedOverrideJava NOTIFY selectedInstanceChanged)
    Q_PROPERTY(QString selectedJavaPath READ selectedJavaPath NOTIFY selectedInstanceChanged)

    // Bottom bar effective instance (selected instance OR remembered last-played instance)
    Q_PROPERTY(QString effectiveInstanceId READ effectiveInstanceId NOTIFY effectiveInstanceChanged)
    Q_PROPERTY(bool effectiveIsLastPlayedFallback READ effectiveIsLastPlayedFallback NOTIFY effectiveInstanceChanged)
    Q_PROPERTY(QString effectiveInstanceName READ effectiveInstanceName NOTIFY effectiveInstanceChanged)
    Q_PROPERTY(QString effectiveInstanceSummary READ effectiveInstanceSummary NOTIFY effectiveInstanceChanged)
    Q_PROPERTY(QString effectiveInstanceGroup READ effectiveInstanceGroup NOTIFY effectiveInstanceChanged)
    Q_PROPERTY(QString effectiveInstanceIconUrl READ effectiveInstanceIconUrl NOTIFY effectiveInstanceChanged)
    Q_PROPERTY(bool effectiveInstanceRunning READ effectiveInstanceRunning NOTIFY effectiveInstanceChanged)
    Q_PROPERTY(QString effectiveInstancePlayTime READ effectiveInstancePlayTime NOTIFY effectiveInstanceChanged)
    Q_PROPERTY(QString effectiveInstanceLastPlayed READ effectiveInstanceLastPlayed NOTIFY effectiveInstanceChanged)

    Q_PROPERTY(QString statusMessage READ statusMessage NOTIFY statusMessageChanged)
    Q_PROPERTY(QString statusTone READ statusTone NOTIFY statusMessageChanged)

   public:
    explicit LauncherBridge(Application* app,
                            InstanceListModel* instanceModel = nullptr,
                            TaskCenterModel* taskCenter = nullptr,
                            QObject* parent = nullptr);
    ~LauncherBridge() override;

    QString displayName() const;
    QString version() const;
    QString upstreamSummary() const;
    QString dataPath() const;
    bool supportsMSA() const;
    bool supportsFlame() const;
    bool updaterEnabled() const;
    QString uiLanguage() const { return m_uiLanguage; }
    void setUiLanguage(const QString& language);
    void setThemeBridge(ThemeBridge* themeBridge);

    QString activeAccountName() const;
    bool hasValidAccount() const;

    QString selectedInstanceId() const { return m_selectedInstanceId; }
    QString selectedInstanceName() const;
    QString selectedInstanceSummary() const;
    QString selectedInstanceGroup() const;
    QString selectedInstanceIconUrl() const;
    bool selectedInstanceRunning() const;
    bool selectedInstanceFavorite() const;
    QString selectedInstancePlayTime() const;
    QString selectedInstanceLastPlayed() const;

    bool selectedOverrideMemory() const;
    int selectedMinMemory() const;
    int selectedMaxMemory() const;
    bool selectedOverrideJava() const;
    QString selectedJavaPath() const;

    QString effectiveInstanceId() const;
    bool effectiveIsLastPlayedFallback() const;
    QString effectiveInstanceName() const;
    QString effectiveInstanceSummary() const;
    QString effectiveInstanceGroup() const;
    QString effectiveInstanceIconUrl() const;
    bool effectiveInstanceRunning() const;
    QString effectiveInstancePlayTime() const;
    QString effectiveInstanceLastPlayed() const;

    QString statusMessage() const { return m_statusMessage; }
    QString statusTone() const { return m_statusTone; }

    Q_INVOKABLE void selectInstance(const QString& instanceId);
    Q_INVOKABLE void clearSelection();
    Q_INVOKABLE void launchInstance(const QString& instanceId);
    Q_INVOKABLE void killInstance(const QString& instanceId);
    Q_INVOKABLE void editInstance(const QString& instanceId);
    Q_INVOKABLE void openInstancePage(const QString& instanceId, const QString& pageId);
    Q_INVOKABLE void openInstanceLogs(const QString& instanceId);
    Q_INVOKABLE void openInstanceFolder(const QString& instanceId);

    Q_INVOKABLE void createOrImportInstance(const QString& initialGroup = QString());
    Q_INVOKABLE bool importDroppedUrls(const QList<QUrl>& urls);
    Q_INVOKABLE void copyInstance(const QString& instanceId);
    Q_INVOKABLE bool renameInstance(const QString& instanceId, const QString& newName);
    Q_INVOKABLE bool deleteInstance(const QString& instanceId);
    Q_INVOKABLE void exportInstanceZip(const QString& instanceId);
    Q_INVOKABLE void exportInstanceMrPack(const QString& instanceId);
    Q_INVOKABLE void setInstanceGroup(const QString& instanceId, const QString& groupName);

    Q_INVOKABLE void setInstanceMemoryOverride(const QString& instanceId, bool enabled, int minMiB, int maxMiB);
    Q_INVOKABLE void setInstanceJavaOverride(const QString& instanceId, bool enabled, const QString& javaPath);
    Q_INVOKABLE void browseInstanceJava(const QString& instanceId);

    Q_INVOKABLE bool browseBackgroundImage();
    Q_INVOKABLE void clearBackgroundImage();

    Q_INVOKABLE void openLegacyMainWindow();
    Q_INVOKABLE void openGlobalSettings(const QString& page = QString());
    Q_INVOKABLE void openLauncherLogWindow();
    Q_INVOKABLE void openAboutDialog();

   signals:
    void capabilitiesChanged();
    void uiLanguageChanged();
    void accountStateChanged();
    void selectedInstanceChanged();
    void effectiveInstanceChanged();
    void statusMessageChanged();

   private:
    InstanceList* instances() const;
    MinecraftInstance* instanceById(const QString& id) const;
    void openCreateOrImportDialog(const QString& initialGroup, const QString& initialUrl, const QMap<QString, QString>& extraInfo);
    void setStatusMessage(const QString& message, const QString& tone = QStringLiteral("accent"));
    void emitInstanceStateChanged();

    Application* m_app = nullptr;
    InstanceListModel* m_instanceModel = nullptr;
    TaskCenterModel* m_taskCenter = nullptr;
    ThemeBridge* m_themeBridge = nullptr;
    QString m_uiLanguage;
    QTranslator m_qmlTranslator;
    QString m_selectedInstanceId;
    QString m_statusMessage;
    QString m_statusTone = QStringLiteral("accent");
};

}  // namespace Arin::Qml
