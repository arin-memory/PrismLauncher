// SPDX-License-Identifier: GPL-3.0-only
/*
 *  Arin Launcher - Minecraft Launcher
 *  Copyright (C) 2026 Arin Launcher Contributors
 *
 *  This program is free software: you can redistribute it and/or modify
 *  it under the terms of the GNU General Public License as published by
 *  the Free Software Foundation, version 3.
 */

#include "AccountAvatarProvider.h"

#include <QColor>
#include <QPainter>
#include <QUrl>

#include "minecraft/auth/AccountList.h"
#include "minecraft/auth/MinecraftAccount.h"

namespace Arin::Qml {

namespace {

QPixmap fallbackAvatarPixmap(const QSize& targetSize, const QString& label)
{
    QPixmap pixmap(targetSize);
    pixmap.fill(Qt::transparent);

    QPainter painter(&pixmap);
    painter.setRenderHint(QPainter::Antialiasing, true);
    painter.setPen(Qt::NoPen);
    painter.setBrush(QColor(QStringLiteral("#2563EB")));
    painter.drawRoundedRect(pixmap.rect(), targetSize.width() * 0.22, targetSize.height() * 0.22);

    const QString initial = label.trimmed().isEmpty() ? QStringLiteral("?") : label.trimmed().left(1).toUpper();
    QFont font = painter.font();
    font.setPixelSize(qMax(12, targetSize.height() / 2));
    font.setWeight(QFont::Bold);
    painter.setFont(font);
    painter.setPen(QColor(QStringLiteral("#FFFFFF")));
    painter.drawText(pixmap.rect(), Qt::AlignCenter, initial);
    return pixmap;
}

}  // namespace

AccountAvatarProvider::AccountAvatarProvider(AccountList* accounts)
    : QQuickImageProvider(QQuickImageProvider::Pixmap), m_accounts(accounts)
{}

QPixmap AccountAvatarProvider::requestPixmap(const QString& id, QSize* size, const QSize& requestedSize)
{
    QString key = id;
    if (const auto queryPos = key.indexOf(QLatin1Char('?')); queryPos >= 0) {
        key = key.left(queryPos);
    }
    key = QUrl::fromPercentEncoding(key.toUtf8());

    const QSize targetSize(requestedSize.width() > 0 ? requestedSize.width() : 72,
                           requestedSize.height() > 0 ? requestedSize.height() : 72);

    MinecraftAccountPtr account;
    if (m_accounts != nullptr) {
        if (key.isEmpty() || key == QLatin1String("default")) {
            account = m_accounts->defaultAccount();
        } else {
            for (int i = 0; i < m_accounts->count(); ++i) {
                auto candidate = m_accounts->at(i);
                if (candidate && candidate->internalId() == key) {
                    account = candidate;
                    break;
                }
            }
        }
    }

    QPixmap pixmap;
    if (account) {
        pixmap = account->getFace(targetSize.width(), targetSize.height());
    }
    if (pixmap.isNull()) {
        pixmap = fallbackAvatarPixmap(targetSize, account ? account->profileName() : QString());
    }
    if (size != nullptr) {
        *size = pixmap.size();
    }
    return pixmap;
}

}  // namespace Arin::Qml
