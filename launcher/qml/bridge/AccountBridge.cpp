// SPDX-License-Identifier: GPL-3.0-only
/*
 *  Arin Launcher - Minecraft Launcher
 *  Copyright (C) 2026 Arin Launcher Contributors
 *
 *  This program is free software: you can redistribute it and/or modify
 *  it under the terms of the GNU General Public License as published by
 *  the Free Software Foundation, version 3.
 */

#include "AccountBridge.h"

#include <QUrl>
#include <QVariantMap>

#include "Application.h"
#include "minecraft/auth/AccountList.h"
#include "minecraft/auth/MinecraftAccount.h"

namespace Arin::Qml {

namespace {

QString formatAccountType(AccountType type)
{
    switch (type) {
        case AccountType::MSA:
            return QObject::tr("Microsoft");
        case AccountType::Offline:
            return QObject::tr("Offline");
    }
    return QObject::tr("Unknown");
}

QString formatAccountState(AccountState state)
{
    switch (state) {
        case AccountState::Online:
            return QObject::tr("Ready");
        case AccountState::Offline:
            return QObject::tr("Offline");
        case AccountState::Working:
            return QObject::tr("Refreshing...");
        case AccountState::Unchecked:
            return QObject::tr("Unchecked");
        case AccountState::Expired:
            return QObject::tr("Session Expired");
        case AccountState::Errored:
            return QObject::tr("Error");
        case AccountState::Disabled:
            return QObject::tr("Disabled");
        case AccountState::Gone:
            return QObject::tr("Unavailable");
    }
    return QObject::tr("Unknown");
}

QString toneForAccountState(AccountState state, AccountType type)
{
    if (type == AccountType::Offline) {
        return QStringLiteral("neutral");
    }
    switch (state) {
        case AccountState::Online:
            return QStringLiteral("success");
        case AccountState::Working:
        case AccountState::Unchecked:
            return QStringLiteral("accent");
        case AccountState::Expired:
        case AccountState::Offline:
            return QStringLiteral("warning");
        case AccountState::Errored:
        case AccountState::Disabled:
        case AccountState::Gone:
            return QStringLiteral("danger");
    }
    return QStringLiteral("neutral");
}

}  // namespace

AccountBridge::AccountBridge(Application* app, AccountList* accounts, QObject* parent)
    : QObject(parent), m_app(app), m_accounts(accounts != nullptr ? accounts : (app != nullptr ? app->accounts() : nullptr))
{
    if (m_accounts != nullptr) {
        connect(m_accounts, &AccountList::defaultAccountChanged, this, &AccountBridge::handleAccountUpdate);
        connect(m_accounts, &AccountList::listChanged, this, &AccountBridge::handleAccountUpdate);
        connect(m_accounts, &QAbstractItemModel::dataChanged, this,
                [this](const QModelIndex&, const QModelIndex&, const QList<int>&) { handleAccountUpdate(); });
    }
}

bool AccountBridge::hasAccount() const
{
    return m_accounts != nullptr && m_accounts->defaultAccount() != nullptr;
}

bool AccountBridge::hasValidAccount() const
{
    return m_accounts != nullptr && m_accounts->anyAccountIsValid();
}

QString AccountBridge::profileName() const
{
    if (m_accounts == nullptr) {
        return {};
    }
    const auto acc = m_accounts->defaultAccount();
    if (!acc) {
        return {};
    }
    return acc->profileName().trimmed().isEmpty() ? tr("Player") : acc->profileName();
}

QString AccountBridge::accountTypeLabel() const
{
    if (m_accounts == nullptr) {
        return tr("No Account");
    }
    const auto acc = m_accounts->defaultAccount();
    return acc ? formatAccountType(acc->accountType()) : tr("No Account");
}

QString AccountBridge::accountStatusLabel() const
{
    if (m_accounts == nullptr) {
        return tr("Not Signed In");
    }
    const auto acc = m_accounts->defaultAccount();
    return acc ? formatAccountState(acc->accountState()) : tr("Not Signed In");
}

QString AccountBridge::accountStatusTone() const
{
    if (m_accounts == nullptr) {
        return QStringLiteral("neutral");
    }
    const auto acc = m_accounts->defaultAccount();
    return acc ? toneForAccountState(acc->accountState(), acc->accountType()) : QStringLiteral("neutral");
}

QString AccountBridge::avatarUrl() const
{
    if (m_accounts == nullptr) {
        return QStringLiteral("image://account-avatar/default?rev=%1").arg(m_avatarRevision);
    }
    const auto acc = m_accounts->defaultAccount();
    if (!acc || acc->internalId().isEmpty()) {
        return QStringLiteral("image://account-avatar/default?rev=%1").arg(m_avatarRevision);
    }
    const QString encoded = QString::fromUtf8(QUrl::toPercentEncoding(acc->internalId()));
    return QStringLiteral("image://account-avatar/%1?rev=%2").arg(encoded).arg(m_avatarRevision);
}

int AccountBridge::accountCount() const
{
    return m_accounts != nullptr ? m_accounts->count() : 0;
}

QVariantList AccountBridge::accounts() const
{
    QVariantList result;
    if (m_accounts == nullptr) {
        return result;
    }
    const auto defaultAcc = m_accounts->defaultAccount();
    const QString defaultId = defaultAcc ? defaultAcc->internalId() : QString();

    for (int i = 0; i < m_accounts->count(); ++i) {
        const auto acc = m_accounts->at(i);
        if (!acc) {
            continue;
        }
        const QString encodedId = QString::fromUtf8(QUrl::toPercentEncoding(acc->internalId()));
        QVariantMap item;
        item.insert(QStringLiteral("internalId"), acc->internalId());
        item.insert(QStringLiteral("profileName"), acc->profileName().trimmed().isEmpty() ? tr("Player") : acc->profileName());
        item.insert(QStringLiteral("typeLabel"), formatAccountType(acc->accountType()));
        item.insert(QStringLiteral("statusLabel"), formatAccountState(acc->accountState()));
        item.insert(QStringLiteral("isDefault"), !defaultId.isEmpty() && acc->internalId() == defaultId);
        item.insert(QStringLiteral("avatarUrl"), QStringLiteral("image://account-avatar/%1?rev=%2").arg(encodedId).arg(m_avatarRevision));
        result.append(item);
    }
    return result;
}

void AccountBridge::selectAccount(const QString& internalId)
{
    if (m_accounts == nullptr || internalId.trimmed().isEmpty()) {
        return;
    }
    for (int i = 0; i < m_accounts->count(); ++i) {
        const auto acc = m_accounts->at(i);
        if (acc && acc->internalId() == internalId) {
            m_accounts->setDefaultAccount(acc);
            return;
        }
    }
}

void AccountBridge::openAccountsManager()
{
    if (m_app != nullptr) {
        m_app->ShowGlobalSettings(nullptr, QStringLiteral("accounts"));
    }
}

void AccountBridge::handleAccountUpdate()
{
    ++m_avatarRevision;
    emit accountChanged();
}

}  // namespace Arin::Qml
