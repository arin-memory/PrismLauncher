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

#include <QColor>
#include <QObject>
#include <QString>

namespace Arin::Qml {

class ThemeBridge : public QObject {
    Q_OBJECT
    Q_PROPERTY(QString colorMode READ colorMode WRITE setColorMode NOTIFY themeChanged)
    Q_PROPERTY(bool isDark READ isDark NOTIFY themeChanged)

    Q_PROPERTY(QColor windowBg READ windowBg NOTIFY themeChanged)
    Q_PROPERTY(QColor sidebarBg READ sidebarBg NOTIFY themeChanged)
    Q_PROPERTY(QColor surfaceBg READ surfaceBg NOTIFY themeChanged)
    Q_PROPERTY(QColor surfaceElevated READ surfaceElevated NOTIFY themeChanged)
    Q_PROPERTY(QColor surfaceHover READ surfaceHover NOTIFY themeChanged)
    Q_PROPERTY(QColor surfaceSelected READ surfaceSelected NOTIFY themeChanged)
    Q_PROPERTY(QColor accent READ accent NOTIFY themeChanged)
    Q_PROPERTY(QColor accentHover READ accentHover NOTIFY themeChanged)
    Q_PROPERTY(QColor accentText READ accentText NOTIFY themeChanged)
    Q_PROPERTY(QColor textPrimary READ textPrimary NOTIFY themeChanged)
    Q_PROPERTY(QColor textSecondary READ textSecondary NOTIFY themeChanged)
    Q_PROPERTY(QColor textMuted READ textMuted NOTIFY themeChanged)
    Q_PROPERTY(QColor borderSubtle READ borderSubtle NOTIFY themeChanged)
    Q_PROPERTY(QColor borderStrong READ borderStrong NOTIFY themeChanged)
    Q_PROPERTY(QColor focusRing READ focusRing NOTIFY themeChanged)
    Q_PROPERTY(QColor badgeBg READ badgeBg NOTIFY themeChanged)
    Q_PROPERTY(QColor badgeText READ badgeText NOTIFY themeChanged)
    Q_PROPERTY(QColor success READ success NOTIFY themeChanged)
    Q_PROPERTY(QColor warning READ warning NOTIFY themeChanged)
    Q_PROPERTY(QColor danger READ danger NOTIFY themeChanged)

    Q_PROPERTY(int radiusSm READ radiusSm CONSTANT)
    Q_PROPERTY(int radiusMd READ radiusMd CONSTANT)
    Q_PROPERTY(int radiusLg READ radiusLg CONSTANT)
    Q_PROPERTY(int spacingXs READ spacingXs CONSTANT)
    Q_PROPERTY(int spacingSm READ spacingSm CONSTANT)
    Q_PROPERTY(int spacingMd READ spacingMd CONSTANT)
    Q_PROPERTY(int spacingLg READ spacingLg CONSTANT)

   public:
    explicit ThemeBridge(QObject* parent = nullptr);

    QString colorMode() const { return m_colorMode; }
    void setColorMode(const QString& mode);

    bool isDark() const { return m_isDark; }

    QColor windowBg() const { return m_isDark ? QColor("#12151C") : QColor("#F4F6FA"); }
    QColor sidebarBg() const { return m_isDark ? QColor("#181C26") : QColor("#EBF0F7"); }
    QColor surfaceBg() const { return m_isDark ? QColor("#1E2431") : QColor("#FFFFFF"); }
    QColor surfaceElevated() const { return m_isDark ? QColor("#252C3B") : QColor("#F8FAFD"); }
    QColor surfaceHover() const { return m_isDark ? QColor("#2B3345") : QColor("#EEF3FB"); }
    QColor surfaceSelected() const { return m_isDark ? QColor("#263A59") : QColor("#DDEAFF"); }
    QColor accent() const { return m_isDark ? QColor("#5B9BFF") : QColor("#2563EB"); }
    QColor accentHover() const { return m_isDark ? QColor("#73AAFF") : QColor("#1D4ED8"); }
    QColor accentText() const { return QColor("#FFFFFF"); }
    QColor textPrimary() const { return m_isDark ? QColor("#F1F5F9") : QColor("#0F172A"); }
    QColor textSecondary() const { return m_isDark ? QColor("#B4C0D3") : QColor("#475569"); }
    QColor textMuted() const { return m_isDark ? QColor("#8492A8") : QColor("#64748B"); }
    QColor borderSubtle() const { return m_isDark ? QColor("#2D3547") : QColor("#D8E1EE"); }
    QColor borderStrong() const { return m_isDark ? QColor("#43506B") : QColor("#B7C6DB"); }
    QColor focusRing() const { return m_isDark ? QColor("#89B8FF") : QColor("#1D4ED8"); }
    QColor badgeBg() const { return m_isDark ? QColor("#26324A") : QColor("#E2ECFF"); }
    QColor badgeText() const { return m_isDark ? QColor("#A9CCFF") : QColor("#1E40AF"); }
    QColor success() const { return m_isDark ? QColor("#34D399") : QColor("#15803D"); }
    QColor warning() const { return m_isDark ? QColor("#FBBF24") : QColor("#B45309"); }
    QColor danger() const { return m_isDark ? QColor("#F87171") : QColor("#B91C1C"); }

    int radiusSm() const { return 6; }
    int radiusMd() const { return 10; }
    int radiusLg() const { return 14; }
    int spacingXs() const { return 4; }
    int spacingSm() const { return 8; }
    int spacingMd() const { return 12; }
    int spacingLg() const { return 20; }

   signals:
    void themeChanged();

   private:
    void recalculateDarkState();

    QString m_colorMode = QStringLiteral("system");
    bool m_isDark = true;
};

}  // namespace Arin::Qml
