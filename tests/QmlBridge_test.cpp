// SPDX-License-Identifier: GPL-3.0-only
/*
 *  Arin Launcher - Minecraft Launcher
 *  Copyright (C) 2026 Arin Launcher Contributors
 */

#include <cmath>

#include <QDir>
#include <QFile>
#include <QTemporaryDir>
#include <QTest>

#include "InstanceList.h"
#include "qml/bridge/InstanceListModel.h"
#include "qml/bridge/PlatformWindowBridge.h"
#include "qml/bridge/ThemeBridge.h"
#include "settings/INISettingsObject.h"

namespace {

double linearChannel(double c)
{
    return (c <= 0.03928) ? (c / 12.92) : std::pow((c + 0.055) / 1.055, 2.4);
}

double relativeLuminance(const QColor& color)
{
    return 0.2126 * linearChannel(color.redF()) + 0.7152 * linearChannel(color.greenF()) + 0.0722 * linearChannel(color.blueF());
}

double contrastRatio(const QColor& a, const QColor& b)
{
    const double l1 = relativeLuminance(a);
    const double l2 = relativeLuminance(b);
    const double hi = std::max(l1, l2);
    const double lo = std::min(l1, l2);
    return (hi + 0.05) / (lo + 0.05);
}

}  // namespace

class QmlBridgeTest : public QObject {
    Q_OBJECT

   private slots:
    void testThemeBridgeModesPersistenceAndMotion()
    {
        QTemporaryDir tempDir;
        QVERIFY(tempDir.isValid());
        const QString cfgPath = tempDir.filePath(QStringLiteral("arinlauncher.cfg"));

        {
            INISettingsObject settings(cfgPath);
            Arin::Qml::ThemeBridge theme(&settings);

            theme.setColorMode(QStringLiteral("dark"));
            QCOMPARE(theme.colorMode(), QStringLiteral("dark"));
            QVERIFY(theme.isDark());

            theme.setColorMode(QStringLiteral("light"));
            QCOMPARE(theme.colorMode(), QStringLiteral("light"));
            QVERIFY(!theme.isDark());

            // Invalid values are ignored safely
            theme.setColorMode(QStringLiteral("invalid-mode"));
            QCOMPARE(theme.colorMode(), QStringLiteral("light"));

            // Motion durations drop to 0ms when reducedMotion is enabled
            QVERIFY(theme.motionFast() > 0);
            QVERIFY(theme.motionNormal() > 0);
            theme.setReducedMotion(true);
            QCOMPARE(theme.motionFast(), 0);
            QCOMPARE(theme.motionNormal(), 0);
            QCOMPARE(theme.motionSlow(), 0);
        }

        // Reload from disk and verify preferences persisted
        {
            INISettingsObject reloaded(cfgPath);
            Arin::Qml::ThemeBridge theme(&reloaded);
            QCOMPARE(theme.colorMode(), QStringLiteral("light"));
            QVERIFY(!theme.isDark());
            QVERIFY(theme.reducedMotion());
            QCOMPARE(theme.motionFast(), 0);
        }
    }

    void testThemeBridgeWcagAAContrast()
    {
        Arin::Qml::ThemeBridge theme;
        for (const QString& mode : { QStringLiteral("dark"), QStringLiteral("light") }) {
            theme.setColorMode(mode);

            // Primary & secondary text on core backgrounds must meet WCAG AA (>= 4.5:1)
            QVERIFY2(contrastRatio(theme.textPrimary(), theme.windowBg()) >= 4.5, qPrintable(mode + " textPrimary/windowBg"));
            QVERIFY2(contrastRatio(theme.textPrimary(), theme.surfaceBg()) >= 4.5, qPrintable(mode + " textPrimary/surfaceBg"));
            QVERIFY2(contrastRatio(theme.textPrimary(), theme.sidebarBg()) >= 4.5, qPrintable(mode + " textPrimary/sidebarBg"));
            QVERIFY2(contrastRatio(theme.textSecondary(), theme.surfaceBg()) >= 4.5, qPrintable(mode + " textSecondary/surfaceBg"));
            QVERIFY2(contrastRatio(theme.textSecondary(), theme.surfaceElevated()) >= 4.5, qPrintable(mode + " textSecondary/surfaceElevated"));
            QVERIFY2(contrastRatio(theme.textMuted(), theme.surfaceBg()) >= 4.5, qPrintable(mode + " textMuted/surfaceBg"));

            // Button text on semantic fills must meet WCAG AA (>= 4.5:1)
            QVERIFY2(contrastRatio(theme.accentText(), theme.accent()) >= 4.5, qPrintable(mode + " accentText/accent"));
            QVERIFY2(contrastRatio(theme.accentText(), theme.danger()) >= 4.5, qPrintable(mode + " accentText/danger"));
            QVERIFY2(contrastRatio(theme.accentText(), theme.success()) >= 4.5, qPrintable(mode + " accentText/success"));
            QVERIFY2(contrastRatio(theme.accentText(), theme.warning()) >= 4.5, qPrintable(mode + " accentText/warning"));

            // Tonal badge text/background pairs must meet WCAG AA (>= 4.5:1)
            QVERIFY2(contrastRatio(theme.badgeText(), theme.badgeBg()) >= 4.5, qPrintable(mode + " badge"));
            QVERIFY2(contrastRatio(theme.successText(), theme.successSoftBg()) >= 4.5, qPrintable(mode + " success badge"));
            QVERIFY2(contrastRatio(theme.warningText(), theme.warningSoftBg()) >= 4.5, qPrintable(mode + " warning badge"));
            QVERIFY2(contrastRatio(theme.dangerText(), theme.dangerSoftBg()) >= 4.5, qPrintable(mode + " danger badge"));
        }
    }

    void testPlatformWindowBridgeDefaultsAndFallback()
    {
        QTemporaryDir tempDir;
        QVERIFY(tempDir.isValid());
        INISettingsObject settings(tempDir.filePath(QStringLiteral("arinlauncher.cfg")));
        Arin::Qml::ThemeBridge theme(&settings);
        Arin::Qml::PlatformWindowBridge platform(&theme, &settings);

        // Always defaults to opaque mode with backdrop inactive until explicitly enabled on a supported window
        QCOMPARE(platform.backdropMode(), QStringLiteral("none"));
        QVERIFY(!platform.backdropActive());
        QVERIFY(!platform.statusSummary().isEmpty());

        // Unknown mode is ignored safely
        platform.setBackdropMode(QStringLiteral("glass-ultra"));
        QCOMPARE(platform.backdropMode(), QStringLiteral("none"));
    }

    void testInstanceListModelRolesAndFiltering()
    {
        QTemporaryDir tempDir;
        QVERIFY(tempDir.isValid());

        const QString settingsPath = tempDir.filePath(QStringLiteral("arinlauncher.cfg"));
        INISettingsObject settings(settingsPath);
        settings.registerSetting(QStringLiteral("SelectedInstance"), QString());
        settings.registerSetting(QStringLiteral("ShowGameTime"), true);
        settings.registerSetting(QStringLiteral("RecordGameTime"), true);
        settings.registerSetting(QStringLiteral("PreLoadCommand"), QString());
        settings.registerSetting(QStringLiteral("PreLaunchCommand"), QString());
        settings.registerSetting(QStringLiteral("WrapperCommand"), QString());
        settings.registerSetting(QStringLiteral("PostExitCommand"), QString());
        settings.registerSetting(QStringLiteral("ShowConsole"), false);
        settings.registerSetting(QStringLiteral("AutoCloseConsole"), false);
        settings.registerSetting(QStringLiteral("ShowConsoleOnError"), true);
        settings.registerSetting(QStringLiteral("LogPrePostOutput"), true);
        settings.registerSetting(QStringLiteral("ConsoleMaxLines"), 100000);
        settings.registerSetting(QStringLiteral("ConsoleOverflowStop"), true);

        const QString instancesRoot = tempDir.filePath(QStringLiteral("instances"));
        QVERIFY(QDir().mkpath(instancesRoot + QStringLiteral("/alpha-pack")));
        QVERIFY(QDir().mkpath(instancesRoot + QStringLiteral("/beta-vanilla")));

        {
            QFile cfg(instancesRoot + QStringLiteral("/alpha-pack/instance.cfg"));
            QVERIFY(cfg.open(QIODevice::WriteOnly | QIODevice::Text));
            cfg.write("InstanceType=OneSix\nname=Alpha Modpack\niconKey=default\n");
        }
        {
            QFile cfg(instancesRoot + QStringLiteral("/beta-vanilla/instance.cfg"));
            QVERIFY(cfg.open(QIODevice::WriteOnly | QIODevice::Text));
            cfg.write("InstanceType=OneSix\nname=Beta Survival\niconKey=flame\n");
        }

        InstanceList list(&settings, QStringList{ instancesRoot });
        QCOMPARE(list.loadList(), InstanceList::NoError);
        QCOMPARE(list.count(), 2);

        list.setInstanceGroup(QStringLiteral("alpha-pack"), QStringLiteral("Modded"));
        list.setInstanceGroup(QStringLiteral("beta-vanilla"), QStringLiteral("Vanilla"));

        Arin::Qml::InstanceListModel proxy(&list);
        QCOMPARE(proxy.count(), 2);

        const auto roles = proxy.roleNames();
        QVERIFY(roles.values().contains("instanceId"));
        QVERIFY(roles.values().contains("name"));
        QVERIFY(roles.values().contains("group"));
        QVERIFY(roles.values().contains("iconUrl"));
        QVERIFY(roles.values().contains("summary"));
        QVERIFY(roles.values().contains("isRunning"));

        QCOMPARE(proxy.data(proxy.index(0, 0), Arin::Qml::InstanceListModel::NameRole).toString(), QStringLiteral("Alpha Modpack"));
        QVERIFY(proxy.data(proxy.index(0, 0), Arin::Qml::InstanceListModel::IconUrlRole)
                    .toString()
                    .startsWith(QStringLiteral("image://instance-icon/default?rev=")));

        proxy.setSelectedGroup(QStringLiteral("Vanilla"));
        QCOMPARE(proxy.count(), 1);
        QCOMPARE(proxy.data(proxy.index(0, 0), Arin::Qml::InstanceListModel::InstanceIdRole).toString(), QStringLiteral("beta-vanilla"));

        proxy.setSelectedGroup(QString());
        proxy.setSearchQuery(QStringLiteral("alpha"));
        QCOMPARE(proxy.count(), 1);
        QCOMPARE(proxy.data(proxy.index(0, 0), Arin::Qml::InstanceListModel::InstanceIdRole).toString(), QStringLiteral("alpha-pack"));
    }
};

QTEST_GUILESS_MAIN(QmlBridgeTest)

#include "QmlBridge_test.moc"
