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

#include "ThemeBridge.h"

#include <algorithm>
#include <cmath>

#include <QDateTime>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QGuiApplication>
#include <QImageReader>
#include <QStyleHints>

#include "settings/SettingsObject.h"

namespace Arin::Qml {

namespace {
constexpr auto kColorModeKey = "ArinColorMode";
constexpr auto kReducedMotionKey = "ArinReducedMotion";
constexpr auto kBackgroundImageKey = "ArinBackgroundImage";
constexpr auto kBackgroundImageNameKey = "ArinBackgroundImageName";
constexpr auto kBackgroundScrimOpacityKey = "ArinBackgroundScrimOpacity";
constexpr auto kBackgroundBlurKey = "ArinBackgroundBlur";
constexpr auto kBackgroundFitModeKey = "ArinBackgroundFitMode";
constexpr auto kSidebarBgOpacityKey = "ArinSidebarBgOpacity";
constexpr auto kBottomBarBgOpacityKey = "ArinBottomBarBgOpacity";
constexpr auto kBackgroundDirectory = "backgrounds";
constexpr double kMaxBackgroundScrimOpacity = 0.85;
constexpr double kMaxBackgroundBlur = 1.0;
constexpr double kMinSurfaceOpacity = 0.15;
constexpr double kMaxSurfaceOpacity = 1.0;

bool isValidBackgroundFitMode(const QString& mode)
{
    return mode == QLatin1String("fill") || mode == QLatin1String("contain");
}

double clampedSettingValue(const QVariant& setting, double minimum, double maximum, double fallback)
{
    bool ok = false;
    const double value = setting.toDouble(&ok);
    return ok && !std::isnan(value) ? std::clamp(value, minimum, maximum) : fallback;
}

QString canonicalBackgroundDirectory(const QDir& dataDir)
{
    const QString canonicalDataRoot = dataDir.canonicalPath();
    const QString canonicalDirectory = QDir(dataDir.filePath(kBackgroundDirectory)).canonicalPath();
    // A redirected backgrounds directory must not give the launcher ownership of other files.
    if (canonicalDataRoot.isEmpty() || canonicalDirectory != QDir(canonicalDataRoot).filePath(kBackgroundDirectory)) {
        return {};
    }
    return canonicalDirectory;
}
}  // namespace

ThemeBridge::ThemeBridge(SettingsObject* settings, const QString& dataRoot, QObject* parent)
    : QObject(parent), m_settings(settings), m_dataRoot(dataRoot.isEmpty() ? QString() : QDir(dataRoot).absolutePath())
{
    if (m_settings != nullptr) {
        if (!m_settings->getSetting(kColorModeKey)) {
            m_settings->registerSetting(kColorModeKey, QStringLiteral("system"));
        }
        if (!m_settings->getSetting(kReducedMotionKey)) {
            m_settings->registerSetting(kReducedMotionKey, false);
        }

        const QString savedMode = m_settings->get(kColorModeKey).toString().trimmed().toLower();
        if (savedMode == QLatin1String("system") || savedMode == QLatin1String("light") || savedMode == QLatin1String("dark")) {
            m_colorMode = savedMode;
        }
        m_reducedMotion = m_settings->get(kReducedMotionKey).toBool();
        loadBackgroundSettings();

        m_settings->getOrRegisterSetting(kSidebarBgOpacityKey, m_sidebarBgOpacity);
        m_settings->getOrRegisterSetting(kBottomBarBgOpacityKey, m_bottomBarBgOpacity);
        m_sidebarBgOpacity =
            clampedSettingValue(m_settings->get(kSidebarBgOpacityKey), kMinSurfaceOpacity, kMaxSurfaceOpacity, m_sidebarBgOpacity);
        m_bottomBarBgOpacity =
            clampedSettingValue(m_settings->get(kBottomBarBgOpacityKey), kMinSurfaceOpacity, kMaxSurfaceOpacity, m_bottomBarBgOpacity);
    }

    if (auto* hints = QGuiApplication::styleHints(); hints != nullptr) {
        connect(hints, &QStyleHints::colorSchemeChanged, this, [this](Qt::ColorScheme) { recalculateDarkState(); });
    }
    recalculateDarkState();
}

ThemeBridge::ThemeBridge(SettingsObject* settings, QObject* parent) : ThemeBridge(settings, QString(), parent) {}

void ThemeBridge::setColorMode(const QString& mode)
{
    const QString normalized = mode.trimmed().toLower();
    if (normalized != QLatin1String("system") && normalized != QLatin1String("light") && normalized != QLatin1String("dark")) {
        return;
    }
    if (m_colorMode == normalized) {
        return;
    }
    m_colorMode = normalized;
    if (m_settings != nullptr) {
        m_settings->set(kColorModeKey, m_colorMode);
    }
    recalculateDarkState();
    emit themeChanged();
}

void ThemeBridge::setReducedMotion(bool reduced)
{
    if (m_reducedMotion == reduced) {
        return;
    }
    m_reducedMotion = reduced;
    if (m_settings != nullptr) {
        m_settings->set(kReducedMotionKey, m_reducedMotion);
    }
    emit motionChanged();
}

void ThemeBridge::loadBackgroundSettings()
{
    m_settings->getOrRegisterSetting(kBackgroundImageKey, QString());
    m_settings->getOrRegisterSetting(kBackgroundImageNameKey, QString());
    m_settings->getOrRegisterSetting(kBackgroundScrimOpacityKey, m_backgroundScrimOpacity);
    m_settings->getOrRegisterSetting(kBackgroundBlurKey, m_backgroundBlur);
    m_settings->getOrRegisterSetting(kBackgroundFitModeKey, m_backgroundFitMode);

    m_backgroundScrimOpacity =
        clampedSettingValue(m_settings->get(kBackgroundScrimOpacityKey), 0.0, kMaxBackgroundScrimOpacity, m_backgroundScrimOpacity);
    m_backgroundBlur = clampedSettingValue(m_settings->get(kBackgroundBlurKey), 0.0, kMaxBackgroundBlur, m_backgroundBlur);
    const QString mode = m_settings->get(kBackgroundFitModeKey).toString();
    if (isValidBackgroundFitMode(mode)) {
        m_backgroundFitMode = mode;
    }

    m_backgroundRelativePath = m_settings->get(kBackgroundImageKey).toString();
    if (m_backgroundRelativePath.isEmpty() || m_dataRoot.isEmpty()) {
        return;
    }
    const QFileInfo image(QDir(m_dataRoot).absoluteFilePath(m_backgroundRelativePath));
    if (image.exists() && image.isFile()) {
        m_backgroundAbsolutePath = image.absoluteFilePath();
        m_backgroundImageName = m_settings->get(kBackgroundImageNameKey).toString();
        if (m_backgroundImageName.isEmpty()) {
            m_backgroundImageName = image.fileName();
        }
    }
}

void ThemeBridge::setBackgroundScrimOpacity(double opacity)
{
    opacity = clampedSettingValue(opacity, 0.0, kMaxBackgroundScrimOpacity, m_backgroundScrimOpacity);
    if (m_backgroundScrimOpacity == opacity) {
        return;
    }
    m_backgroundScrimOpacity = opacity;
    if (m_settings != nullptr) {
        m_settings->set(kBackgroundScrimOpacityKey, opacity);
    }
    emit backgroundChanged();
}

void ThemeBridge::setBackgroundBlur(double blur)
{
    blur = clampedSettingValue(blur, 0.0, kMaxBackgroundBlur, m_backgroundBlur);
    if (m_backgroundBlur == blur) {
        return;
    }
    m_backgroundBlur = blur;
    if (m_settings != nullptr) {
        m_settings->set(kBackgroundBlurKey, blur);
    }
    emit backgroundChanged();
}

void ThemeBridge::setBackgroundFitMode(const QString& mode)
{
    if (!isValidBackgroundFitMode(mode) || m_backgroundFitMode == mode) {
        return;
    }
    m_backgroundFitMode = mode;
    if (m_settings != nullptr) {
        m_settings->set(kBackgroundFitModeKey, mode);
    }
    emit backgroundChanged();
}

void ThemeBridge::setSidebarBgOpacity(double opacity)
{
    opacity = clampedSettingValue(opacity, kMinSurfaceOpacity, kMaxSurfaceOpacity, m_sidebarBgOpacity);
    if (m_sidebarBgOpacity == opacity) {
        return;
    }
    m_sidebarBgOpacity = opacity;
    if (m_settings != nullptr) {
        m_settings->set(kSidebarBgOpacityKey, opacity);
    }
    emit surfaceOpacityChanged();
}

void ThemeBridge::setBottomBarBgOpacity(double opacity)
{
    opacity = clampedSettingValue(opacity, kMinSurfaceOpacity, kMaxSurfaceOpacity, m_bottomBarBgOpacity);
    if (m_bottomBarBgOpacity == opacity) {
        return;
    }
    m_bottomBarBgOpacity = opacity;
    if (m_settings != nullptr) {
        m_settings->set(kBottomBarBgOpacityKey, opacity);
    }
    emit surfaceOpacityChanged();
}

bool ThemeBridge::importBackgroundImageFile(const QString& sourceFilePath)
{
    const QFileInfo source(sourceFilePath);
    if (m_dataRoot.isEmpty() || !source.exists() || !source.isFile()) {
        return false;
    }

    QImageReader reader(source.absoluteFilePath());
    if (!reader.canRead()) {
        return false;
    }
    QString extension = source.suffix().toLower();
    if (extension != QLatin1String("png") && extension != QLatin1String("jpg") && extension != QLatin1String("jpeg") &&
        extension != QLatin1String("webp") && extension != QLatin1String("bmp")) {
        extension = QString::fromLatin1(reader.format()).toLower();
    }
    // canRead() checks the format header. Decode the image to catch damaged image data too.
    if (extension.isEmpty() || reader.read().isNull()) {
        return false;
    }

    const QDir dataDir(m_dataRoot);
    if (!dataDir.mkpath(kBackgroundDirectory) || canonicalBackgroundDirectory(dataDir).isEmpty()) {
        return false;
    }
    const QDir backgroundDir(dataDir.filePath(kBackgroundDirectory));
    const QString stem = QStringLiteral("bg-%1").arg(QDateTime::currentMSecsSinceEpoch());
    QString fileName = stem + u'.' + extension;
    QString destination = backgroundDir.filePath(fileName);
    for (int counter = 1; QFileInfo::exists(destination) || QFileInfo(destination).isSymLink(); ++counter) {
        fileName = QStringLiteral("%1-%2.%3").arg(stem).arg(counter).arg(extension);
        destination = backgroundDir.filePath(fileName);
    }
    if (!QFile::copy(source.absoluteFilePath(), destination)) {
        return false;
    }

    const QString previousPath = m_backgroundAbsolutePath;
    m_backgroundRelativePath = dataDir.relativeFilePath(destination);
    m_backgroundAbsolutePath = destination;
    m_backgroundImageName = source.fileName().isEmpty() ? fileName : source.fileName();
    saveBackgroundImage();
    removeManagedBackground(previousPath);
    emit backgroundChanged();
    return true;
}

void ThemeBridge::clearBackgroundImage()
{
    const QString previousPath = m_backgroundAbsolutePath;
    m_backgroundRelativePath.clear();
    m_backgroundAbsolutePath.clear();
    m_backgroundImageName.clear();
    saveBackgroundImage();
    removeManagedBackground(previousPath);
    emit backgroundChanged();
}

void ThemeBridge::saveBackgroundImage()
{
    if (m_settings != nullptr) {
        const SettingsObject::Lock lock(m_settings);
        m_settings->set(kBackgroundImageKey, m_backgroundRelativePath);
        m_settings->set(kBackgroundImageNameKey, m_backgroundImageName);
    }
}

void ThemeBridge::removeManagedBackground(const QString& path) const
{
    if (path.isEmpty() || m_dataRoot.isEmpty()) {
        return;
    }
    const QDir dataDir(m_dataRoot);
    if (!path.startsWith(dataDir.filePath(kBackgroundDirectory) + u'/')) {
        return;
    }
    const QString directory = canonicalBackgroundDirectory(dataDir);
    const QFileInfo image(path);
    if (!directory.isEmpty() && image.isFile() && image.canonicalFilePath().startsWith(directory + u'/')) {
        QFile::remove(path);
    }
}

void ThemeBridge::recalculateDarkState()
{
    bool nextDark = m_isDark;
    if (m_colorMode == QLatin1String("dark")) {
        nextDark = true;
    } else if (m_colorMode == QLatin1String("light")) {
        nextDark = false;
    } else if (auto* hints = QGuiApplication::styleHints(); hints != nullptr) {
        nextDark = hints->colorScheme() == Qt::ColorScheme::Dark;
    }

    if (m_isDark != nextDark) {
        m_isDark = nextDark;
        emit themeChanged();
    }
}

}  // namespace Arin::Qml
