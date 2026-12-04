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
#include <QVariantList>

class AccountList;
class Application;

namespace Arin::Qml {

class AccountBridge : public QObject {
    Q_OBJECT
    Q_PROPERTY(bool hasAccount READ hasAccount NOTIFY accountChanged)
    Q_PROPERTY(bool hasValidAccount READ hasValidAccount NOTIFY accountChanged)
    Q_PROPERTY(QString profileName READ profileName NOTIFY accountChanged)
    Q_PROPERTY(QString accountTypeLabel READ accountTypeLabel NOTIFY accountChanged)
    Q_PROPERTY(QString accountStatusLabel READ accountStatusLabel NOTIFY accountChanged)
    Q_PROPERTY(QString accountStatusTone READ accountStatusTone NOTIFY accountChanged)
    Q_PROPERTY(QString avatarUrl READ avatarUrl NOTIFY accountChanged)
    Q_PROPERTY(int accountCount READ accountCount NOTIFY accountChanged)
    Q_PROPERTY(QVariantList accounts READ accounts NOTIFY accountChanged)

   public:
    explicit AccountBridge(Application* app, AccountList* accounts = nullptr, QObject* parent = nullptr);

    bool hasAccount() const;
    bool hasValidAccount() const;
    QString profileName() const;
    QString accountTypeLabel() const;
    QString accountStatusLabel() const;
    QString accountStatusTone() const;
    QString avatarUrl() const;
    int accountCount() const;
    QVariantList accounts() const;

    Q_INVOKABLE void selectAccount(const QString& internalId);
    Q_INVOKABLE void openAccountsManager();

   signals:
    void accountChanged();

   private:
    void handleAccountUpdate();

    Application* m_app = nullptr;
    AccountList* m_accounts = nullptr;
    quint64 m_avatarRevision = 1;
};

}  // namespace Arin::Qml
