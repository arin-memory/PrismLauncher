// SPDX-License-Identifier: GPL-3.0-only
/*
 *  Arin Launcher - Minecraft Launcher
 *  Copyright (C) 2026 Arin Launcher Contributors
 *
 *  This program is free software: you can redistribute it and/or modify
 *  it under the terms of the GNU General Public License as published by
 *  the Free Software Foundation, version 3.
 */

#include "IconImageProvider.h"

#include <QUrl>

#include "Application.h"
#include "icons/IconList.h"

namespace Arin::Qml {

IconImageProvider::IconImageProvider(IconList* icons)
    : QQuickImageProvider(QQuickImageProvider::Pixmap), m_icons(icons)
{}

QPixmap IconImageProvider::requestPixmap(const QString& id, QSize* size, const QSize& requestedSize)
{
    QString key = id;
    if (const auto queryPos = key.indexOf(QLatin1Char('?')); queryPos >= 0) {
        key = key.left(queryPos);
    }
    key = QUrl::fromPercentEncoding(key.toUtf8());

    const QSize targetSize(requestedSize.width() > 0 ? requestedSize.width() : 64,
                           requestedSize.height() > 0 ? requestedSize.height() : 64);

    QIcon icon;
    if (m_icons != nullptr && !key.isEmpty()) {
        icon = m_icons->getIcon(key);
    }
    if (icon.isNull()) {
        icon = Application::logo();
    }

    QPixmap pixmap = icon.pixmap(targetSize);
    if (size != nullptr) {
        *size = pixmap.size();
    }
    return pixmap;
}

}  // namespace Arin::Qml
