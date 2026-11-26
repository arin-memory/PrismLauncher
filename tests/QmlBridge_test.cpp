// SPDX-License-Identifier: GPL-3.0-only
/*
 *  Arin Launcher - Minecraft Launcher
 *  Copyright (C) 2026 Arin Launcher Contributors
 */

#include <QDir>
#include <QFile>
#include <QTemporaryDir>
#include <QTest>

#include "InstanceList.h"
#include "qml/bridge/InstanceListModel.h"
#include "qml/bridge/ThemeBridge.h"
#include "settings/INISettingsObject.h"

class QmlBridgeTest : public QObject {
    Q_OBJECT

   private slots:
    void testThemeBridgeModes()
    {
        Arin::Qml::ThemeBridge theme;

        theme.setColorMode(QStringLiteral("dark"));
        QCOMPARE(theme.colorMode(), QStringLiteral("dark"));
        QVERIFY(theme.isDark());
        QVERIFY(theme.windowBg() != theme.textPrimary());

        theme.setColorMode(QStringLiteral("light"));
        QCOMPARE(theme.colorMode(), QStringLiteral("light"));
        QVERIFY(!theme.isDark());
        QVERIFY(theme.windowBg() != theme.textPrimary());

        // Invalid values are ignored safely
        theme.setColorMode(QStringLiteral("invalid-mode"));
        QCOMPARE(theme.colorMode(), QStringLiteral("light"));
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

        // Verify sorted alphabetical order and image:// icon URL format
        QCOMPARE(proxy.data(proxy.index(0, 0), Arin::Qml::InstanceListModel::NameRole).toString(), QStringLiteral("Alpha Modpack"));
        QVERIFY(proxy.data(proxy.index(0, 0), Arin::Qml::InstanceListModel::IconUrlRole)
                    .toString()
                    .startsWith(QStringLiteral("image://instance-icon/default?rev=")));

        // Group filter
        proxy.setSelectedGroup(QStringLiteral("Vanilla"));
        QCOMPARE(proxy.count(), 1);
        QCOMPARE(proxy.data(proxy.index(0, 0), Arin::Qml::InstanceListModel::InstanceIdRole).toString(), QStringLiteral("beta-vanilla"));

        // Search filter
        proxy.setSelectedGroup(QString());
        proxy.setSearchQuery(QStringLiteral("alpha"));
        QCOMPARE(proxy.count(), 1);
        QCOMPARE(proxy.data(proxy.index(0, 0), Arin::Qml::InstanceListModel::InstanceIdRole).toString(), QStringLiteral("alpha-pack"));
    }
};

QTEST_GUILESS_MAIN(QmlBridgeTest)

#include "QmlBridge_test.moc"
