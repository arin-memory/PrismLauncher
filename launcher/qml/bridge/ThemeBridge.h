// SPDX-License-Identifier: GPL-3.0-only
/*
 *  Arin Launcher - Minecraft Launcher
 *  Copyright (C) 2026 Arin Launcher Contributors
 *  Modified 2026-12-04 by Arin Launcher Contributors for custom backgrounds, contrast, and panel opacity.
 *
 *  This program is free software: you can redistribute it and/or modify
 *  it under the terms of the GNU General Public License as published by
 *  the Free Software Foundation, version 3.
 */

#pragma once

#include <QColor>
#include <QObject>
#include <QString>
#include <QUrl>

class SettingsObject;

namespace Arin::Qml {

class ThemeBridge : public QObject {
    Q_OBJECT
    Q_PROPERTY(QString colorMode READ colorMode WRITE setColorMode NOTIFY themeChanged)
    Q_PROPERTY(bool isDark READ isDark NOTIFY themeChanged)
    Q_PROPERTY(bool reducedMotion READ reducedMotion WRITE setReducedMotion NOTIFY motionChanged)

    // Surface & border tokens
    Q_PROPERTY(QColor windowBg READ windowBg NOTIFY themeChanged)
    Q_PROPERTY(QColor windowBgTranslucent READ windowBgTranslucent NOTIFY themeChanged)
    Q_PROPERTY(QColor sidebarBg READ sidebarBg NOTIFY themeChanged)
    Q_PROPERTY(QColor sidebarBgTranslucent READ sidebarBgTranslucent NOTIFY themeChanged)
    Q_PROPERTY(QColor sidebarBgOverImage READ sidebarBgOverImage NOTIFY themeChanged)
    Q_PROPERTY(QColor surfaceBg READ surfaceBg NOTIFY themeChanged)
    Q_PROPERTY(QColor surfaceBgTranslucent READ surfaceBgTranslucent NOTIFY themeChanged)
    Q_PROPERTY(QColor surfaceBgOverImage READ surfaceBgOverImage NOTIFY themeChanged)
    Q_PROPERTY(QColor surfaceElevated READ surfaceElevated NOTIFY themeChanged)
    Q_PROPERTY(QColor surfaceHover READ surfaceHover NOTIFY themeChanged)
    Q_PROPERTY(QColor surfaceSelected READ surfaceSelected NOTIFY themeChanged)
    Q_PROPERTY(QColor cardBgOverImage READ cardBgOverImage NOTIFY themeChanged)
    Q_PROPERTY(QColor cardHoverOverImage READ cardHoverOverImage NOTIFY themeChanged)
    Q_PROPERTY(QColor cardSelectedOverImage READ cardSelectedOverImage NOTIFY themeChanged)
    Q_PROPERTY(QColor borderSubtle READ borderSubtle NOTIFY themeChanged)
    Q_PROPERTY(QColor borderStrong READ borderStrong NOTIFY themeChanged)
    Q_PROPERTY(QColor focusRing READ focusRing NOTIFY themeChanged)
    Q_PROPERTY(double sidebarBgOpacity READ sidebarBgOpacity WRITE setSidebarBgOpacity NOTIFY surfaceOpacityChanged)
    Q_PROPERTY(double bottomBarBgOpacity READ bottomBarBgOpacity WRITE setBottomBarBgOpacity NOTIFY surfaceOpacityChanged)

    // Semantic brand & status tokens (WCAG AA checked)
    Q_PROPERTY(QColor accent READ accent NOTIFY themeChanged)
    Q_PROPERTY(QColor accentHover READ accentHover NOTIFY themeChanged)
    Q_PROPERTY(QColor accentText READ accentText NOTIFY themeChanged)
    Q_PROPERTY(QColor accentForeground READ accentForeground NOTIFY themeChanged)
    Q_PROPERTY(QColor textPrimary READ textPrimary NOTIFY themeChanged)
    Q_PROPERTY(QColor textSecondary READ textSecondary NOTIFY themeChanged)
    Q_PROPERTY(QColor textMuted READ textMuted NOTIFY themeChanged)

    Q_PROPERTY(QColor badgeBg READ badgeBg NOTIFY themeChanged)
    Q_PROPERTY(QColor badgeText READ badgeText NOTIFY themeChanged)
    Q_PROPERTY(QColor success READ success NOTIFY themeChanged)
    Q_PROPERTY(QColor successSoftBg READ successSoftBg NOTIFY themeChanged)
    Q_PROPERTY(QColor successText READ successText NOTIFY themeChanged)
    Q_PROPERTY(QColor warning READ warning NOTIFY themeChanged)
    Q_PROPERTY(QColor warningSoftBg READ warningSoftBg NOTIFY themeChanged)
    Q_PROPERTY(QColor warningText READ warningText NOTIFY themeChanged)
    Q_PROPERTY(QColor danger READ danger NOTIFY themeChanged)
    Q_PROPERTY(QColor dangerHover READ dangerHover NOTIFY themeChanged)
    Q_PROPERTY(QColor dangerSoftBg READ dangerSoftBg NOTIFY themeChanged)
    Q_PROPERTY(QColor dangerText READ dangerText NOTIFY themeChanged)

    Q_PROPERTY(bool hasBackgroundImage READ hasBackgroundImage NOTIFY backgroundChanged)
    Q_PROPERTY(QUrl backgroundImageUrl READ backgroundImageUrl NOTIFY backgroundChanged)
    Q_PROPERTY(QString backgroundImageName READ backgroundImageName NOTIFY backgroundChanged)
    Q_PROPERTY(double backgroundScrimOpacity READ backgroundScrimOpacity WRITE setBackgroundScrimOpacity NOTIFY backgroundChanged)
    Q_PROPERTY(double backgroundBlur READ backgroundBlur WRITE setBackgroundBlur NOTIFY backgroundChanged)
    Q_PROPERTY(QString backgroundFitMode READ backgroundFitMode WRITE setBackgroundFitMode NOTIFY backgroundChanged)

    // Radii & spacing scale
    Q_PROPERTY(int radiusSm READ radiusSm CONSTANT)
    Q_PROPERTY(int radiusMd READ radiusMd CONSTANT)
    Q_PROPERTY(int radiusLg READ radiusLg CONSTANT)
    Q_PROPERTY(int radiusFull READ radiusFull CONSTANT)
    Q_PROPERTY(int spacingXs READ spacingXs CONSTANT)
    Q_PROPERTY(int spacingSm READ spacingSm CONSTANT)
    Q_PROPERTY(int spacingMd READ spacingMd CONSTANT)
    Q_PROPERTY(int spacingLg READ spacingLg CONSTANT)
    Q_PROPERTY(int spacingXl READ spacingXl CONSTANT)

    // Typography scale
    Q_PROPERTY(int fontXs READ fontXs CONSTANT)
    Q_PROPERTY(int fontSm READ fontSm CONSTANT)
    Q_PROPERTY(int fontBase READ fontBase CONSTANT)
    Q_PROPERTY(int fontMd READ fontMd CONSTANT)
    Q_PROPERTY(int fontLg READ fontLg CONSTANT)
    Q_PROPERTY(int fontXl READ fontXl CONSTANT)
    Q_PROPERTY(int fontTitle READ fontTitle CONSTANT)

    // Motion durations (0 ms when reducedMotion is enabled)
    Q_PROPERTY(int motionFast READ motionFast NOTIFY motionChanged)
    Q_PROPERTY(int motionNormal READ motionNormal NOTIFY motionChanged)
    Q_PROPERTY(int motionSlow READ motionSlow NOTIFY motionChanged)

   public:
    explicit ThemeBridge(SettingsObject* settings = nullptr, const QString& dataRoot = QString(), QObject* parent = nullptr);
    ThemeBridge(SettingsObject* settings, QObject* parent);

    QString colorMode() const { return m_colorMode; }
    void setColorMode(const QString& mode);

    bool isDark() const { return m_isDark; }

    bool reducedMotion() const { return m_reducedMotion; }
    void setReducedMotion(bool reduced);

    QColor windowBg() const { return m_isDark ? QColor("#11141B") : QColor("#F4F6FA"); }
    QColor windowBgTranslucent() const { return m_isDark ? QColor(17, 20, 27, 212) : QColor(244, 246, 250, 214); }
    QColor sidebarBg() const { return m_isDark ? QColor("#161B24") : QColor("#EBF0F7"); }
    QColor sidebarBgTranslucent() const { return m_isDark ? QColor(22, 27, 36, 218) : QColor(235, 240, 247, 222); }
    QColor sidebarBgOverImage() const { return m_isDark ? QColor(22, 27, 36, 234) : QColor(235, 240, 247, 238); }
    QColor surfaceBg() const { return m_isDark ? QColor("#1C222E") : QColor("#FFFFFF"); }
    QColor surfaceBgTranslucent() const { return m_isDark ? QColor(28, 34, 46, 226) : QColor(255, 255, 255, 232); }
    QColor surfaceBgOverImage() const { return m_isDark ? QColor(28, 34, 46, 236) : QColor(255, 255, 255, 240); }
    QColor surfaceElevated() const { return m_isDark ? QColor("#242B3A") : QColor("#F8FAFD"); }
    QColor surfaceHover() const { return m_isDark ? QColor("#2C3548") : QColor("#E8EFFA"); }
    QColor surfaceSelected() const { return m_isDark ? QColor("#213454") : QColor("#D8E7FF"); }
    QColor cardBgOverImage() const { return m_isDark ? QColor(24, 30, 42, 168) : QColor(255, 255, 255, 182); }
    QColor cardHoverOverImage() const { return m_isDark ? QColor(38, 48, 68, 206) : QColor(240, 246, 255, 214); }
    QColor cardSelectedOverImage() const { return m_isDark ? QColor(33, 52, 84, 218) : QColor(216, 231, 255, 224); }
    QColor borderSubtle() const { return m_isDark ? QColor("#2D3648") : QColor("#D8E1EE"); }
    QColor borderStrong() const { return m_isDark ? QColor("#45526E") : QColor("#B7C6DB"); }
    QColor focusRing() const { return m_isDark ? QColor("#89B8FF") : QColor("#1D4ED8"); }

    QColor accent() const { return QColor("#2563EB"); }
    QColor accentHover() const { return m_isDark ? QColor("#2F6BE8") : QColor("#1D4ED8"); }
    QColor accentText() const { return QColor("#FFFFFF"); }
    QColor accentForeground() const { return m_isDark ? QColor("#89B8FF") : QColor("#1D4ED8"); }
    QColor textPrimary() const { return m_isDark ? QColor("#F1F5F9") : QColor("#0F172A"); }
    QColor textSecondary() const { return m_isDark ? QColor("#B8C5D9") : QColor("#334155"); }
    QColor textMuted() const { return m_isDark ? QColor("#93A3BC") : QColor("#475569"); }

    QColor badgeBg() const { return m_isDark ? QColor("#22324F") : QColor("#E0ECFF"); }
    QColor badgeText() const { return m_isDark ? QColor("#B8D4FF") : QColor("#1D4ED8"); }
    QColor success() const { return QColor("#15803D"); }
    QColor successSoftBg() const { return m_isDark ? QColor("#143525") : QColor("#DCFCE7"); }
    QColor successText() const { return m_isDark ? QColor("#6EE7B7") : QColor("#166534"); }
    QColor warning() const { return QColor("#B45309"); }
    QColor warningSoftBg() const { return m_isDark ? QColor("#3B2912") : QColor("#FEF3C7"); }
    QColor warningText() const { return m_isDark ? QColor("#FCD34D") : QColor("#92400E"); }
    QColor danger() const { return QColor("#DC2626"); }
    QColor dangerHover() const { return QColor("#B91C1C"); }
    QColor dangerSoftBg() const { return m_isDark ? QColor("#3D1A1E") : QColor("#FEE2E2"); }
    QColor dangerText() const { return m_isDark ? QColor("#FCA5A5") : QColor("#991B1B"); }

    bool hasBackgroundImage() const { return !m_backgroundAbsolutePath.isEmpty(); }
    QUrl backgroundImageUrl() const { return hasBackgroundImage() ? QUrl::fromLocalFile(m_backgroundAbsolutePath) : QUrl(); }
    QString backgroundImageName() const { return m_backgroundImageName; }
    double backgroundScrimOpacity() const { return m_backgroundScrimOpacity; }
    void setBackgroundScrimOpacity(double opacity);
    double backgroundBlur() const { return m_backgroundBlur; }
    void setBackgroundBlur(double blur);
    QString backgroundFitMode() const { return m_backgroundFitMode; }
    void setBackgroundFitMode(const QString& mode);

    double sidebarBgOpacity() const { return m_sidebarBgOpacity; }
    void setSidebarBgOpacity(double opacity);
    double bottomBarBgOpacity() const { return m_bottomBarBgOpacity; }
    void setBottomBarBgOpacity(double opacity);

    Q_INVOKABLE bool importBackgroundImageFile(const QString& sourceFilePath);
    Q_INVOKABLE void clearBackgroundImage();

    int radiusSm() const { return 6; }
    int radiusMd() const { return 10; }
    int radiusLg() const { return 14; }
    int radiusFull() const { return 999; }
    int spacingXs() const { return 4; }
    int spacingSm() const { return 8; }
    int spacingMd() const { return 12; }
    int spacingLg() const { return 20; }
    int spacingXl() const { return 28; }

    int fontXs() const { return 11; }
    int fontSm() const { return 12; }
    int fontBase() const { return 13; }
    int fontMd() const { return 14; }
    int fontLg() const { return 16; }
    int fontXl() const { return 20; }
    int fontTitle() const { return 24; }

    int motionFast() const { return m_reducedMotion ? 0 : 100; }
    int motionNormal() const { return m_reducedMotion ? 0 : 180; }
    int motionSlow() const { return m_reducedMotion ? 0 : 280; }

   signals:
    void themeChanged();
    void motionChanged();
    void backgroundChanged();
    void surfaceOpacityChanged();

   private:
    void recalculateDarkState();
    void loadBackgroundSettings();
    void saveBackgroundImage();
    void removeManagedBackground(const QString& path) const;

    SettingsObject* m_settings = nullptr;
    const QString m_dataRoot;
    QString m_colorMode = QStringLiteral("system");
    bool m_isDark = true;
    bool m_reducedMotion = false;
    QString m_backgroundRelativePath;
    QString m_backgroundAbsolutePath;
    QString m_backgroundImageName;
    double m_backgroundScrimOpacity = 0.35;
    double m_backgroundBlur = 0.0;
    QString m_backgroundFitMode = QStringLiteral("fill");
    double m_sidebarBgOpacity = 0.92;
    double m_bottomBarBgOpacity = 0.93;
};

}  // namespace Arin::Qml
