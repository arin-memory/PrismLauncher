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

#include <QQuickImageProvider>

class AccountList;

namespace Arin::Qml {

class AccountAvatarProvider : public QQuickImageProvider {
   public:
    explicit AccountAvatarProvider(AccountList* accounts);

    QPixmap requestPixmap(const QString& id, QSize* size, const QSize& requestedSize) override;

   private:
    AccountList* m_accounts = nullptr;
};

}  // namespace Arin::Qml
