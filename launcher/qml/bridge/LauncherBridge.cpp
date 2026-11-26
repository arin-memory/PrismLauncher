// SPDX-License-Identifier: GPL-3.0-only
/*
 *  Arin Launcher - Minecraft Launcher
 *  Copyright (C) 2026 Arin Launcher Contributors
 *
 *  This program is free software: you can redistribute it and/or modify
 *  it under the terms of the GNU General Public License as published by
 *  the Free Software Foundation, version 3.
 */

#include "LauncherBridge.h"

#include <QFileInfo>
#include <QUrl>

#include "Application.h"
#include "BuildConfig.h"
#include "DesktopServices.h"
#include "InstanceList.h"
#include "minecraft/MinecraftInstance.h"
#include "minecraft/PackProfile.h"
#include "minecraft/auth/AccountList.h"
#include "settings/SettingsObject.h"
#include "ui/dialogs/AboutDialog.h"

namespace Arin::Qml {

LauncherBridge::LauncherBridge(Application* app, QObject* parent) : QObject(parent), m_app(app)
{
    if (m_app == nullptr) {
        return;
    }

    if (auto* accounts = m_app->accounts(); accounts != nullptr) {
        connect(accounts, &AccountList::defaultAccountChanged, this, &LauncherBridge::accountStateChanged);
        connect(accounts, &AccountList::listChanged, this, &LauncherBridge::accountStateChanged);
    }

    if (auto* instances = m_app->instances(); instances != nullptr) {
        const QString saved = m_app->settings()->get("SelectedInstance").toString();
        if (!saved.isEmpty() && instances->getInstanceById(saved) != nullptr) {
            m_selectedInstanceId = saved;
        } else if (instances->count() > 0) {
            m_selectedInstanceId = instances->at(0)->id();
        }

        connect(instances, &QAbstractItemModel::dataChanged, this,
                [this](const QModelIndex&, const QModelIndex&, const QList<int>&) { emit selectedInstanceChanged(); });
        connect(instances, &QAbstractItemModel::rowsRemoved, this, [this](const QModelIndex&, int, int) {
            if (!m_selectedInstanceId.isEmpty() && m_app->instances()->getInstanceById(m_selectedInstanceId) == nullptr) {
                m_selectedInstanceId.clear();
                emit selectedInstanceChanged();
            }
        });
    }

    connect(m_app, &Application::globalSettingsApplied, this, &LauncherBridge::capabilitiesChanged);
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
    if (m_app == nullptr || m_app->instances() == nullptr || m_selectedInstanceId.isEmpty()) {
        return {};
    }
    auto* inst = m_app->instances()->getInstanceById(m_selectedInstanceId);
    return inst != nullptr ? inst->name() : QString();
}

QString LauncherBridge::selectedInstanceSummary() const
{
    if (m_app == nullptr || m_app->instances() == nullptr || m_selectedInstanceId.isEmpty()) {
        return {};
    }
    auto* inst = m_app->instances()->getInstanceById(m_selectedInstanceId);
    if (inst == nullptr) {
        return {};
    }
    if (auto* profile = inst->getPackProfile(); profile != nullptr) {
        if (const QString mcVersion = profile->getComponentVersion(QStringLiteral("net.minecraft")); !mcVersion.isEmpty()) {
            return tr("Minecraft %1").arg(mcVersion);
        }
    }
    if (inst->isManagedPack()) {
        if (const QString packName = inst->getManagedPackName(); !packName.isEmpty()) {
            return packName;
        }
    }
    return tr("Minecraft Instance");
}

QString LauncherBridge::selectedInstanceGroup() const
{
    if (m_app == nullptr || m_app->instances() == nullptr || m_selectedInstanceId.isEmpty()) {
        return {};
    }
    return m_app->instances()->getInstanceGroup(m_selectedInstanceId);
}

QString LauncherBridge::selectedInstanceIconUrl() const
{
    if (m_app == nullptr || m_app->instances() == nullptr || m_selectedInstanceId.isEmpty()) {
        return {};
    }
    auto* inst = m_app->instances()->getInstanceById(m_selectedInstanceId);
    if (inst == nullptr) {
        return {};
    }
    return QStringLiteral("image://instance-icon/%1").arg(QString::fromUtf8(QUrl::toPercentEncoding(inst->iconKey())));
}

bool LauncherBridge::selectedInstanceRunning() const
{
    if (m_app == nullptr || m_app->instances() == nullptr || m_selectedInstanceId.isEmpty()) {
        return false;
    }
    auto* inst = m_app->instances()->getInstanceById(m_selectedInstanceId);
    return inst != nullptr && inst->isRunning();
}

void LauncherBridge::selectInstance(const QString& instanceId)
{
    if (m_app == nullptr || m_app->instances() == nullptr) {
        return;
    }
    if (!instanceId.isEmpty() && m_app->instances()->getInstanceById(instanceId) == nullptr) {
        return;
    }
    if (m_selectedInstanceId == instanceId) {
        return;
    }
    m_selectedInstanceId = instanceId;
    m_app->settings()->set("SelectedInstance", m_selectedInstanceId);
    emit selectedInstanceChanged();
}

void LauncherBridge::launchInstance(const QString& instanceId)
{
    if (m_app == nullptr || m_app->instances() == nullptr) {
        return;
    }
    auto* inst = m_app->instances()->getInstanceById(instanceId);
    if (inst == nullptr) {
        setStatusMessage(tr("Instance not found."));
        return;
    }
    if (m_app->launch(inst)) {
        setStatusMessage(tr("Launching %1...").arg(inst->name()));
    } else {
        setStatusMessage(tr("Unable to launch %1.").arg(inst->name()));
    }
    emit selectedInstanceChanged();
}

void LauncherBridge::killInstance(const QString& instanceId)
{
    if (m_app == nullptr || m_app->instances() == nullptr) {
        return;
    }
    auto* inst = m_app->instances()->getInstanceById(instanceId);
    if (inst == nullptr || !inst->isRunning()) {
        return;
    }
    m_app->kill(inst);
    setStatusMessage(tr("Requested stop for %1.").arg(inst->name()));
    emit selectedInstanceChanged();
}

void LauncherBridge::editInstance(const QString& instanceId)
{
    if (m_app == nullptr || m_app->instances() == nullptr) {
        return;
    }
    auto* inst = m_app->instances()->getInstanceById(instanceId);
    if (inst == nullptr) {
        return;
    }
    m_app->showInstanceWindow(inst);
}

void LauncherBridge::openInstanceFolder(const QString& instanceId)
{
    if (m_app == nullptr || m_app->instances() == nullptr) {
        return;
    }
    auto* inst = m_app->instances()->getInstanceById(instanceId);
    if (inst == nullptr) {
        return;
    }
    DesktopServices::openPath(QFileInfo(inst->instanceRoot()));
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

void LauncherBridge::openAboutDialog()
{
    auto* dialog = new AboutDialog(nullptr);
    dialog->setAttribute(Qt::WA_DeleteOnClose);
    dialog->show();
}

void LauncherBridge::setStatusMessage(const QString& message)
{
    if (m_statusMessage == message) {
        return;
    }
    m_statusMessage = message;
    emit statusMessageChanged();
}

}  // namespace Arin::Qml
