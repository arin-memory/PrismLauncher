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

#include "LauncherBridge.h"

#include <QCoreApplication>
#include <QDateTime>
#include <QDebug>
#include <QFileDialog>
#include <QFileInfo>
#include <QMetaObject>
#include <QResource>
#include <QStandardPaths>
#include <QUrl>

#include "Application.h"
#include "BuildConfig.h"
#include "DesktopServices.h"
#include "InstanceCopyTask.h"
#include "InstanceList.h"
#include "InstanceListModel.h"
#include "InstanceTask.h"
#include "TaskCenterModel.h"
#include "ThemeBridge.h"
#include "minecraft/MinecraftInstance.h"
#include "minecraft/PackProfile.h"
#include "minecraft/auth/AccountList.h"
#include "settings/SettingsObject.h"
#include "translations/TranslationsModel.h"
#include "ui/dialogs/AboutDialog.h"
#include "ui/dialogs/CopyInstanceDialog.h"
#include "ui/dialogs/ExportInstanceDialog.h"
#include "ui/dialogs/ExportPackDialog.h"
#include "ui/dialogs/NewInstanceDialog.h"

// Q_INIT_RESOURCE must resolve the generated symbol in the global namespace.
static bool initArinQmlI18nResources()
{
    Q_INIT_RESOURCE(arin_qml_i18n);
    return true;
}

namespace Arin::Qml {

void ensureI18nResourcesInitialized()
{
    static const bool initialized = initArinQmlI18nResources();
    Q_UNUSED(initialized);
}

namespace {

constexpr auto kUiLanguageKey = "ArinUiLanguage";

QString instanceSummaryText(const MinecraftInstance* inst)
{
    if (inst == nullptr) {
        return {};
    }
    if (auto* profile = inst->getPackProfile(); profile != nullptr) {
        if (const QString mcVersion = profile->getComponentVersion(QStringLiteral("net.minecraft")); !mcVersion.isEmpty()) {
            return QObject::tr("Minecraft %1").arg(mcVersion);
        }
    }
    if (inst->isManagedPack()) {
        if (const QString packName = inst->getManagedPackName(); !packName.isEmpty()) {
            return packName;
        }
    }
    return QObject::tr("Minecraft Instance");
}

QString instanceIconUrlText(const MinecraftInstance* inst)
{
    if (inst == nullptr) {
        return {};
    }
    return QStringLiteral("image://instance-icon/%1").arg(QString::fromUtf8(QUrl::toPercentEncoding(inst->iconKey())));
}

QString formatPlayTimeText(int64_t totalSeconds)
{
    if (totalSeconds <= 0) {
        return QObject::tr("Not played yet");
    }
    const qint64 hours = totalSeconds / 3600;
    const qint64 minutes = (totalSeconds % 3600) / 60;
    if (hours > 0) {
        return QObject::tr("%1h %2m").arg(hours).arg(minutes);
    }
    if (minutes > 0) {
        return QObject::tr("%1m").arg(minutes);
    }
    return QObject::tr("<1m");
}

QString formatLastPlayedText(qint64 lastLaunchMs)
{
    if (lastLaunchMs <= 0) {
        return QObject::tr("Never");
    }
    const QDateTime dt = QDateTime::fromMSecsSinceEpoch(lastLaunchMs).toLocalTime();
    if (!dt.isValid()) {
        return QObject::tr("Never");
    }
    const qint64 days = dt.daysTo(QDateTime::currentDateTime());
    if (days == 0) {
        return QObject::tr("Today %1").arg(dt.toString(QStringLiteral("HH:mm")));
    }
    if (days == 1) {
        return QObject::tr("Yesterday %1").arg(dt.toString(QStringLiteral("HH:mm")));
    }
    return dt.toString(QStringLiteral("yyyy-MM-dd"));
}

}  // namespace

LauncherBridge::LauncherBridge(Application* app, InstanceListModel* instanceModel, TaskCenterModel* taskCenter, QObject* parent)
    : QObject(parent), m_app(app), m_instanceModel(instanceModel), m_taskCenter(taskCenter)
{
    QString language;
    if (auto* settings = m_app != nullptr ? m_app->settings() : nullptr; settings != nullptr) {
        settings->getOrRegisterSetting(kUiLanguageKey, QStringLiteral("zh_CN"));
        language = settings->get(kUiLanguageKey).toString();
    }
    setUiLanguage(language == QStringLiteral("en_US") ? language : QStringLiteral("zh_CN"));

    if (m_app != nullptr) {
        m_app->setQmlInstanceImportHandler([this](const QString& url, const QMap<QString, QString>& extraInfo) {
            openCreateOrImportDialog(QString(), url, extraInfo);
        });

        if (auto* accounts = m_app->accounts(); accounts != nullptr) {
            connect(accounts, &AccountList::defaultAccountChanged, this, &LauncherBridge::accountStateChanged);
            connect(accounts, &AccountList::listChanged, this, &LauncherBridge::accountStateChanged);
        }

        if (auto* list = m_app->instances(); list != nullptr) {
            connect(list, &QAbstractItemModel::dataChanged, this,
                    [this](const QModelIndex&, const QModelIndex&, const QList<int>&) { emitInstanceStateChanged(); });
            connect(list, &QAbstractItemModel::rowsInserted, this,
                    [this](const QModelIndex&, int, int) { emitInstanceStateChanged(); });
            connect(list, &QAbstractItemModel::rowsRemoved, this, [this](const QModelIndex&, int, int) {
                if (!m_selectedInstanceId.isEmpty() && instanceById(m_selectedInstanceId) == nullptr) {
                    m_selectedInstanceId.clear();
                }
                emitInstanceStateChanged();
            });
            connect(list, &InstanceList::groupsChanged, this, [this](const QSet<QString>&) { emitInstanceStateChanged(); });
        }

        connect(m_app, &Application::globalSettingsApplied, this, &LauncherBridge::capabilitiesChanged);
    }

    if (m_instanceModel != nullptr) {
        connect(m_instanceModel, &InstanceListModel::favoritesChanged, this, &LauncherBridge::emitInstanceStateChanged);
        connect(m_instanceModel, &InstanceListModel::lastPlayedChanged, this, &LauncherBridge::effectiveInstanceChanged);
    }

    if (m_taskCenter != nullptr) {
        connect(m_taskCenter, &TaskCenterModel::taskCompleted, this,
                [this](const QString&, const QString& title, bool succeeded, const QString& errorText) {
                    if (succeeded) {
                        setStatusMessage(tr("%1 completed.").arg(title), QStringLiteral("success"));
                    } else {
                        setStatusMessage(tr("%1: %2").arg(title, errorText), QStringLiteral("danger"));
                    }
                });
    }
}

LauncherBridge::~LauncherBridge()
{
    if (m_app != nullptr) {
        m_app->setQmlInstanceImportHandler({});
    }
}

void LauncherBridge::setThemeBridge(ThemeBridge* themeBridge)
{
    m_themeBridge = themeBridge;
}

InstanceList* LauncherBridge::instances() const
{
    return m_app != nullptr ? m_app->instances() : nullptr;
}

MinecraftInstance* LauncherBridge::instanceById(const QString& id) const
{
    if (id.isEmpty()) {
        return nullptr;
    }
    auto* list = instances();
    return list != nullptr ? list->getInstanceById(id) : nullptr;
}

QString LauncherBridge::displayName() const
{
    return BuildConfig.LAUNCHER_DISPLAYNAME;
}

QString LauncherBridge::version() const
{
    return BuildConfig.printableVersionString();
}

QString LauncherBridge::upstreamSummary() const
{
    return QStringLiteral("%1 %2 (%3)")
        .arg(BuildConfig.UPSTREAM_NAME, BuildConfig.UPSTREAM_VERSION, BuildConfig.UPSTREAM_GIT_COMMIT.left(8));
}

QString LauncherBridge::dataPath() const
{
    return m_app != nullptr ? m_app->dataRoot() : QString();
}

bool LauncherBridge::supportsMSA() const
{
    return m_app != nullptr && m_app->capabilities().testFlag(Application::SupportsMSA);
}

bool LauncherBridge::supportsFlame() const
{
    return m_app != nullptr && m_app->capabilities().testFlag(Application::SupportsFlame);
}

bool LauncherBridge::updaterEnabled() const
{
    return m_app != nullptr && m_app->updaterEnabled();
}

void LauncherBridge::setUiLanguage(const QString& language)
{
    if (language == m_uiLanguage || (language != QStringLiteral("zh_CN") && language != QStringLiteral("en_US"))) {
        return;
    }

    m_uiLanguage = language;
    auto* settings = m_app != nullptr ? m_app->settings() : nullptr;
    if (settings != nullptr && settings->get(kUiLanguageKey).toString() != m_uiLanguage) {
        settings->set(kUiLanguageKey, m_uiLanguage);
    }

    if (auto* translations = m_app != nullptr ? m_app->translations() : nullptr; translations != nullptr) {
        if (settings != nullptr && settings->get(QStringLiteral("Language")).toString() != m_uiLanguage) {
            settings->set(QStringLiteral("Language"), m_uiLanguage);
        }
        translations->selectLanguage(m_uiLanguage);
    }

    if (auto* application = QCoreApplication::instance(); application != nullptr) {
        if (m_uiLanguage == QStringLiteral("zh_CN")) {
            ensureI18nResourcesInitialized();
            if (!m_qmlTranslator.load(QStringLiteral(":/arin/i18n/arin_qml_zh_CN.qm")) || !application->installTranslator(&m_qmlTranslator)) {
                qWarning() << "Failed to install the Arin QML Simplified Chinese translator.";
            }
        } else {
            application->removeTranslator(&m_qmlTranslator);
        }
    }

    emit uiLanguageChanged();
    emitInstanceStateChanged();
    emit accountStateChanged();
}

QString LauncherBridge::activeAccountName() const
{
    if (m_app == nullptr || m_app->accounts() == nullptr) {
        return {};
    }
    const auto acc = m_app->accounts()->defaultAccount();
    return acc ? acc->profileName() : QString();
}

bool LauncherBridge::hasValidAccount() const
{
    return m_app != nullptr && m_app->accounts() != nullptr && m_app->accounts()->anyAccountIsValid();
}

QString LauncherBridge::selectedInstanceName() const
{
    auto* inst = instanceById(m_selectedInstanceId);
    return inst != nullptr ? inst->name() : QString();
}

QString LauncherBridge::selectedInstanceSummary() const
{
    return instanceSummaryText(instanceById(m_selectedInstanceId));
}

QString LauncherBridge::selectedInstanceGroup() const
{
    auto* list = instances();
    if (list == nullptr || m_selectedInstanceId.isEmpty()) {
        return {};
    }
    return list->getInstanceGroup(m_selectedInstanceId);
}

QString LauncherBridge::selectedInstanceIconUrl() const
{
    return instanceIconUrlText(instanceById(m_selectedInstanceId));
}

bool LauncherBridge::selectedInstanceRunning() const
{
    auto* inst = instanceById(m_selectedInstanceId);
    return inst != nullptr && inst->isRunning();
}

bool LauncherBridge::selectedInstanceFavorite() const
{
    return m_instanceModel != nullptr && !m_selectedInstanceId.isEmpty() && m_instanceModel->isFavorite(m_selectedInstanceId);
}

QString LauncherBridge::selectedInstancePlayTime() const
{
    auto* inst = instanceById(m_selectedInstanceId);
    return inst != nullptr ? formatPlayTimeText(inst->totalTimePlayed()) : QString();
}

QString LauncherBridge::selectedInstanceLastPlayed() const
{
    auto* inst = instanceById(m_selectedInstanceId);
    return inst != nullptr ? formatLastPlayedText(inst->lastLaunch()) : QString();
}

bool LauncherBridge::selectedOverrideMemory() const
{
    auto* inst = instanceById(m_selectedInstanceId);
    if (inst == nullptr || inst->settings() == nullptr) {
        return false;
    }
    return inst->settings()->get(QStringLiteral("OverrideMemory")).toBool();
}

int LauncherBridge::selectedMinMemory() const
{
    auto* inst = instanceById(m_selectedInstanceId);
    if (inst == nullptr || inst->settings() == nullptr) {
        return 512;
    }
    const int val = inst->settings()->get(QStringLiteral("MinMemAlloc")).toInt();
    return val > 0 ? val : 512;
}

int LauncherBridge::selectedMaxMemory() const
{
    auto* inst = instanceById(m_selectedInstanceId);
    if (inst == nullptr || inst->settings() == nullptr) {
        return 4096;
    }
    const int val = inst->settings()->get(QStringLiteral("MaxMemAlloc")).toInt();
    return val > 0 ? val : 4096;
}

bool LauncherBridge::selectedOverrideJava() const
{
    auto* inst = instanceById(m_selectedInstanceId);
    if (inst == nullptr || inst->settings() == nullptr) {
        return false;
    }
    return inst->settings()->get(QStringLiteral("OverrideJavaLocation")).toBool();
}

QString LauncherBridge::selectedJavaPath() const
{
    auto* inst = instanceById(m_selectedInstanceId);
    if (inst == nullptr || inst->settings() == nullptr) {
        return {};
    }
    return inst->settings()->get(QStringLiteral("JavaPath")).toString();
}

QString LauncherBridge::effectiveInstanceId() const
{
    if (!m_selectedInstanceId.isEmpty() && instanceById(m_selectedInstanceId) != nullptr) {
        return m_selectedInstanceId;
    }
    if (m_instanceModel != nullptr) {
        const QString lastPlayed = m_instanceModel->lastPlayedInstanceId();
        if (!lastPlayed.isEmpty() && instanceById(lastPlayed) != nullptr) {
            return lastPlayed;
        }
    }
    return {};
}

bool LauncherBridge::effectiveIsLastPlayedFallback() const
{
    return m_selectedInstanceId.isEmpty() && !effectiveInstanceId().isEmpty();
}

QString LauncherBridge::effectiveInstanceName() const
{
    auto* inst = instanceById(effectiveInstanceId());
    return inst != nullptr ? inst->name() : QString();
}

QString LauncherBridge::effectiveInstanceSummary() const
{
    return instanceSummaryText(instanceById(effectiveInstanceId()));
}

QString LauncherBridge::effectiveInstanceGroup() const
{
    auto* list = instances();
    const QString id = effectiveInstanceId();
    return (list != nullptr && !id.isEmpty()) ? list->getInstanceGroup(id) : QString();
}

QString LauncherBridge::effectiveInstanceIconUrl() const
{
    return instanceIconUrlText(instanceById(effectiveInstanceId()));
}

bool LauncherBridge::effectiveInstanceRunning() const
{
    auto* inst = instanceById(effectiveInstanceId());
    return inst != nullptr && inst->isRunning();
}

QString LauncherBridge::effectiveInstancePlayTime() const
{
    auto* inst = instanceById(effectiveInstanceId());
    return inst != nullptr ? formatPlayTimeText(inst->totalTimePlayed()) : QString();
}

QString LauncherBridge::effectiveInstanceLastPlayed() const
{
    auto* inst = instanceById(effectiveInstanceId());
    return inst != nullptr ? formatLastPlayedText(inst->lastLaunch()) : QString();
}

void LauncherBridge::selectInstance(const QString& instanceId)
{
    if (instances() == nullptr) {
        return;
    }
    if (!instanceId.isEmpty() && instanceById(instanceId) == nullptr) {
        return;
    }
    if (m_selectedInstanceId == instanceId) {
        return;
    }
    m_selectedInstanceId = instanceId;
    if (m_app != nullptr && m_app->settings() != nullptr && !m_selectedInstanceId.isEmpty()) {
        m_app->settings()->set(QStringLiteral("SelectedInstance"), m_selectedInstanceId);
    }
    emitInstanceStateChanged();
}

void LauncherBridge::clearSelection()
{
    selectInstance(QString());
}

void LauncherBridge::launchInstance(const QString& instanceId)
{
    auto* inst = instanceById(instanceId);
    if (m_app == nullptr || inst == nullptr) {
        setStatusMessage(tr("Instance not found."), QStringLiteral("danger"));
        return;
    }
    if (m_app->launch(inst)) {
        if (m_instanceModel != nullptr) {
            m_instanceModel->recordLaunchedInstance(inst->id());
        }
        setStatusMessage(tr("Launching %1...").arg(inst->name()), QStringLiteral("accent"));
    } else {
        setStatusMessage(tr("Unable to launch %1.").arg(inst->name()), QStringLiteral("danger"));
    }
    emitInstanceStateChanged();
}

void LauncherBridge::killInstance(const QString& instanceId)
{
    auto* inst = instanceById(instanceId);
    if (m_app == nullptr || inst == nullptr || !inst->isRunning()) {
        return;
    }
    m_app->kill(inst);
    setStatusMessage(tr("Requested stop for %1.").arg(inst->name()), QStringLiteral("warning"));
    emitInstanceStateChanged();
}

void LauncherBridge::editInstance(const QString& instanceId)
{
    openInstancePage(instanceId, QString());
}

void LauncherBridge::openInstancePage(const QString& instanceId, const QString& pageId)
{
    auto* inst = instanceById(instanceId);
    if (m_app == nullptr || inst == nullptr) {
        return;
    }
    m_app->showInstanceWindow(inst, pageId);
}

void LauncherBridge::openInstanceLogs(const QString& instanceId)
{
    openInstancePage(instanceId, QStringLiteral("console"));
}

void LauncherBridge::openInstanceFolder(const QString& instanceId)
{
    auto* inst = instanceById(instanceId);
    if (inst == nullptr) {
        return;
    }
    DesktopServices::openPath(QFileInfo(inst->instanceRoot()));
}

void LauncherBridge::createOrImportInstance(const QString& initialGroup)
{
    openCreateOrImportDialog(initialGroup, QString(), {});
}

bool LauncherBridge::importDroppedUrls(const QList<QUrl>& urls)
{
    QList<QUrl> validUrls;
    validUrls.reserve(urls.size());
    for (const auto& url : urls) {
        if (!url.isEmpty() && url.isValid() && !url.toString().trimmed().isEmpty()) {
            validUrls.append(url);
        }
    }
    if (validUrls.isEmpty() || m_app == nullptr) {
        return false;
    }

    // Leave the native drop handler before entering any modal Widgets dialogs.
    QMetaObject::invokeMethod(
        this,
        [this, validUrls]() {
            if (m_app != nullptr) {
                m_app->processImportUrls(validUrls);
            }
        },
        Qt::QueuedConnection);
    return true;
}

void LauncherBridge::openCreateOrImportDialog(const QString& initialGroup,
                                              const QString& initialUrl,
                                              const QMap<QString, QString>& extraInfo)
{
    if (m_app == nullptr || instances() == nullptr) {
        return;
    }
    QString groupName = initialGroup.trimmed();
    if (groupName.isEmpty() && m_app->settings() != nullptr) {
        groupName = m_app->settings()->get(QStringLiteral("LastUsedGroupForNewInstance")).toString();
    }

    NewInstanceDialog dialog(groupName, initialUrl, extraInfo, nullptr);
    if (dialog.exec() != QDialog::Accepted) {
        return;
    }

    if (m_app->settings() != nullptr) {
        m_app->settings()->set(QStringLiteral("LastUsedGroupForNewInstance"), dialog.instGroup());
        m_app->settings()->set(QStringLiteral("LastUsedInstDirForNewInstance"), dialog.instDir());
    }

    InstanceTask* creationTask = dialog.extractTask();
    if (creationTask == nullptr) {
        return;
    }

    const QString title =
        dialog.instName().trimmed().isEmpty() ? tr("Creating Instance") : tr("Creating %1").arg(dialog.instName().trimmed());
    Task* wrapped = instances()->wrapInstanceTask(creationTask);
    if (wrapped == nullptr) {
        delete creationTask;
        return;
    }

    if (m_taskCenter != nullptr) {
        m_taskCenter->trackTask(wrapped, title, true);
    } else {
        connect(wrapped, &Task::finished, wrapped, &QObject::deleteLater);
        wrapped->start();
    }
}

void LauncherBridge::copyInstance(const QString& instanceId)
{
    auto* inst = instanceById(instanceId);
    if (m_app == nullptr || instances() == nullptr || inst == nullptr) {
        return;
    }

    CopyInstanceDialog dialog(inst, nullptr);
    if (dialog.exec() != QDialog::Accepted) {
        return;
    }

    auto* copyTask = new InstanceCopyTask(inst, dialog.getChosenOptions());
    copyTask->setName(dialog.instName());
    copyTask->setGroup(dialog.instGroup());
    copyTask->setIcon(dialog.iconKey());

    Task* wrapped = instances()->wrapInstanceTask(copyTask);
    if (wrapped == nullptr) {
        delete copyTask;
        return;
    }

    const QString title =
        dialog.instName().trimmed().isEmpty() ? tr("Copying Instance") : tr("Copying %1").arg(dialog.instName().trimmed());
    if (m_taskCenter != nullptr) {
        m_taskCenter->trackTask(wrapped, title, true);
    } else {
        connect(wrapped, &Task::finished, wrapped, &QObject::deleteLater);
        wrapped->start();
    }
}

bool LauncherBridge::renameInstance(const QString& instanceId, const QString& newName)
{
    auto* inst = instanceById(instanceId);
    const QString trimmed = newName.trimmed();
    if (inst == nullptr || trimmed.isEmpty()) {
        setStatusMessage(tr("Instance name cannot be empty."), QStringLiteral("warning"));
        return false;
    }
    if (inst->name() == trimmed) {
        return true;
    }
    inst->setName(trimmed);
    inst->saveNow();
    setStatusMessage(tr("Renamed instance to %1.").arg(trimmed), QStringLiteral("success"));
    emitInstanceStateChanged();
    return true;
}

bool LauncherBridge::deleteInstance(const QString& instanceId)
{
    auto* list = instances();
    auto* inst = instanceById(instanceId);
    if (list == nullptr || inst == nullptr) {
        return false;
    }
    if (inst->isRunning()) {
        setStatusMessage(tr("Cannot delete a running instance. Stop it first."), QStringLiteral("danger"));
        return false;
    }

    const QString name = inst->name();
    if (!list->trashInstance(instanceId)) {
        list->deleteInstance(instanceId);
    }

    if (m_instanceModel != nullptr && m_instanceModel->isFavorite(instanceId)) {
        m_instanceModel->setFavorite(instanceId, false);
    }
    if (m_selectedInstanceId == instanceId) {
        m_selectedInstanceId.clear();
        if (m_app != nullptr && m_app->settings() != nullptr) {
            m_app->settings()->set(QStringLiteral("SelectedInstance"), QString());
        }
    }
    setStatusMessage(tr("Deleted %1.").arg(name), QStringLiteral("neutral"));
    emitInstanceStateChanged();
    return true;
}

void LauncherBridge::exportInstanceZip(const QString& instanceId)
{
    auto* inst = instanceById(instanceId);
    if (inst == nullptr) {
        return;
    }
    ExportInstanceDialog dlg(inst, nullptr);
    dlg.exec();
}

void LauncherBridge::exportInstanceMrPack(const QString& instanceId)
{
    auto* inst = instanceById(instanceId);
    if (inst == nullptr) {
        return;
    }
    ExportPackDialog dlg(inst, nullptr, ModPlatform::ResourceProvider::MODRINTH);
    dlg.exec();
}

void LauncherBridge::setInstanceGroup(const QString& instanceId, const QString& groupName)
{
    auto* list = instances();
    if (list == nullptr || instanceById(instanceId) == nullptr) {
        return;
    }
    const QString trimmed = groupName.trimmed();
    list->setInstanceGroup(instanceId, trimmed);
    setStatusMessage(trimmed.isEmpty() ? tr("Removed instance from group.") : tr("Moved instance to \"%1\".").arg(trimmed),
                     QStringLiteral("success"));
    emitInstanceStateChanged();
}

void LauncherBridge::setInstanceMemoryOverride(const QString& instanceId, bool enabled, int minMiB, int maxMiB)
{
    auto* inst = instanceById(instanceId);
    if (inst == nullptr || inst->settings() == nullptr) {
        return;
    }
    const int safeMin = qBound(256, minMiB, 65536);
    const int safeMax = qBound(safeMin, maxMiB, 65536);
    inst->settings()->set(QStringLiteral("OverrideMemory"), enabled);
    if (enabled) {
        inst->settings()->set(QStringLiteral("MinMemAlloc"), safeMin);
        inst->settings()->set(QStringLiteral("MaxMemAlloc"), safeMax);
    }
    inst->saveNow();
    emitInstanceStateChanged();
}

void LauncherBridge::setInstanceJavaOverride(const QString& instanceId, bool enabled, const QString& javaPath)
{
    auto* inst = instanceById(instanceId);
    if (inst == nullptr || inst->settings() == nullptr) {
        return;
    }
    inst->settings()->set(QStringLiteral("OverrideJavaLocation"), enabled);
    if (enabled) {
        inst->settings()->set(QStringLiteral("JavaPath"), javaPath.trimmed());
    }
    inst->saveNow();
    emitInstanceStateChanged();
}

void LauncherBridge::browseInstanceJava(const QString& instanceId)
{
    auto* inst = instanceById(instanceId);
    if (inst == nullptr || inst->settings() == nullptr) {
        return;
    }
    const QString currentPath = inst->settings()->get(QStringLiteral("JavaPath")).toString();
    const QString startDir = currentPath.isEmpty() ? QString() : QFileInfo(currentPath).absolutePath();
#ifdef Q_OS_WIN
    const QString filter = tr("Java Executable (javaw.exe java.exe);;All Files (*)");
#else
    const QString filter = tr("Java Executable (java);;All Files (*)");
#endif
    const QString chosen = QFileDialog::getOpenFileName(nullptr, tr("Select Java Executable"), startDir, filter);
    if (!chosen.isEmpty()) {
        setInstanceJavaOverride(instanceId, true, chosen);
        setStatusMessage(tr("Updated Java path for %1.").arg(inst->name()), QStringLiteral("success"));
    }
}

bool LauncherBridge::browseBackgroundImage()
{
    const QString startDir = QStandardPaths::writableLocation(QStandardPaths::PicturesLocation);
    const QString chosen = QFileDialog::getOpenFileName(nullptr, tr("Select Background Image"), startDir,
                                                        tr("Images (*.png *.jpg *.jpeg *.webp *.bmp);;All Files (*)"));
    if (chosen.isEmpty()) {
        return false;
    }
    if (m_themeBridge != nullptr && m_themeBridge->importBackgroundImageFile(chosen)) {
        setStatusMessage(tr("Background image updated."), QStringLiteral("success"));
        return true;
    }
    setStatusMessage(tr("Failed to import background image. Please select a valid PNG, JPG, WebP, or BMP image."),
                     QStringLiteral("danger"));
    return false;
}

void LauncherBridge::clearBackgroundImage()
{
    if (m_themeBridge != nullptr && m_themeBridge->hasBackgroundImage()) {
        m_themeBridge->clearBackgroundImage();
        setStatusMessage(tr("Background image cleared."), QStringLiteral("neutral"));
    }
}

void LauncherBridge::openLegacyMainWindow()
{
    if (m_app != nullptr) {
        m_app->showMainWindow(false);
    }
}

void LauncherBridge::openGlobalSettings(const QString& page)
{
    if (m_app != nullptr) {
        m_app->ShowGlobalSettings(nullptr, page);
    }
}

void LauncherBridge::openLauncherLogWindow()
{
    if (m_app != nullptr) {
        m_app->showLogWindow();
    }
}

void LauncherBridge::openAboutDialog()
{
    auto* dialog = new AboutDialog(nullptr);
    dialog->setAttribute(Qt::WA_DeleteOnClose);
    dialog->show();
}

void LauncherBridge::setStatusMessage(const QString& message, const QString& tone)
{
    m_statusMessage = message;
    m_statusTone = tone;
    emit statusMessageChanged();
}

void LauncherBridge::emitInstanceStateChanged()
{
    emit selectedInstanceChanged();
    emit effectiveInstanceChanged();
}

}  // namespace Arin::Qml
