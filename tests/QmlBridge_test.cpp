// SPDX-License-Identifier: GPL-3.0-only
/*
 *  Arin Launcher - Minecraft Launcher
 *  Copyright (C) 2026 Arin Launcher Contributors
 *  Modified 2026-12-04 by Arin Launcher Contributors to verify QML resources, contrast, and appearance settings.
 *  Modified 2026-12-04 by Arin Launcher Contributors to verify drop import validation and translations.
 */

#include <algorithm>
#include <cmath>
#include <limits>

#include <QCoreApplication>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QImage>
#include <QSignalSpy>
#include <QTemporaryDir>
#include <QTest>
#include <QTranslator>
#include <QUrl>

#include "InstanceList.h"
#include "minecraft/auth/AccountList.h"
#include "minecraft/auth/MinecraftAccount.h"
#include "qml/bridge/AccountBridge.h"
#include "qml/bridge/InstanceGridModel.h"
#include "qml/bridge/InstanceListModel.h"
#include "qml/bridge/LauncherBridge.h"
#include "qml/bridge/PlatformWindowBridge.h"
#include "qml/bridge/QmlPrototypeWindow.h"
#include "qml/bridge/TaskCenterModel.h"
#include "qml/bridge/ThemeBridge.h"
#include "settings/INISettingsObject.h"
#include "tasks/Task.h"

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

void registerInstanceTestSettings(INISettingsObject& settings)
{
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
}

class StubTask : public Task {
    Q_OBJECT
   public:
    explicit StubTask(bool allowAbort = true)
    {
        setAbortable(allowAbort);
    }

    void advance(qint64 current, qint64 total, const QString& text)
    {
        setProgress(current, total);
        setStatus(text);
    }

    void finishOk() { emitSucceeded(); }
    void finishFail(const QString& reason) { emitFailed(reason); }

    bool abort() override
    {
        if (!canAbort()) {
            return false;
        }
        emitAborted();
        return true;
    }

   protected:
    void executeTask() override
    {
        setStatus(QStringLiteral("Working..."));
    }
};

}  // namespace

class QmlBridgeTest : public QObject {
    Q_OBJECT

   private slots:
    void testProgressiveBlurShaderResource()
    {
        Arin::Qml::ensureShaderResourcesInitialized();
        QVERIFY(QFile::exists(QStringLiteral(":/arin/shaders/progressive_blur.frag.qsb")));
    }

    void testDroppedUrlsWithoutApplication()
    {
        Arin::Qml::LauncherBridge bridge(nullptr);
        const QUrl invalidUrl(QStringLiteral("http://[invalid"), QUrl::StrictMode);
        QVERIFY(!invalidUrl.isValid());
        QVERIFY(!bridge.importDroppedUrls({}));
        QVERIFY(!bridge.importDroppedUrls({ QUrl(), invalidUrl }));
        QVERIFY(!bridge.importDroppedUrls({ QUrl::fromLocalFile(QStringLiteral("example.mrpack")) }));
    }

    void testSimplifiedChineseTranslations()
    {
        Arin::Qml::ensureI18nResourcesInitialized();

        QTranslator translator;
        QVERIFY(translator.load(QStringLiteral(":/arin/i18n/arin_qml_zh_CN.qm")));
        QCOMPARE(translator.translate("MainShell", "Drop to Import"), QStringLiteral("\u653e\u5f00\u4ee5\u5bfc\u5165"));
        QCOMPARE(translator.translate("MainShell", "Modpacks (.mrpack, .zip), mods (.jar), resource packs, shaders, or worlds"),
                 QStringLiteral("\u6574\u5408\u5305\uff08.mrpack\u3001.zip\uff09\u3001\u6a21\u7ec4\uff08.jar\uff09\u3001"
                                "\u8d44\u6e90\u5305\u3001\u5149\u5f71\u5305\u6216\u4e16\u754c\u5b58\u6863"));
        QCOMPARE(translator.translate("BottomLaunchBar", "Launch Game"), QStringLiteral("\u542f\u52a8\u6e38\u620f"));
        QCOMPARE(translator.translate("InstanceContextMenu", "Copy..."), QStringLiteral("\u590d\u5236..."));
        QCOMPARE(translator.translate("Arin::Qml::TaskCenterModel", "Completed"), QStringLiteral("\u5df2\u5b8c\u6210"));
        QCOMPARE(translator.translate("QObject", "Minecraft Instance"), QStringLiteral("Minecraft \u5b9e\u4f8b"));

        Arin::Qml::LauncherBridge bridge(nullptr);
        QCOMPARE(bridge.uiLanguage(), QStringLiteral("zh_CN"));
        QCOMPARE(QCoreApplication::translate("FolderTile", "%n instance(s)", nullptr, 1), QStringLiteral("1 \u4e2a\u5b9e\u4f8b"));
        QCOMPARE(QCoreApplication::translate("FolderTile", "%n instance(s)", nullptr, 3), QStringLiteral("3 \u4e2a\u5b9e\u4f8b"));

        bridge.setUiLanguage(QStringLiteral("en_US"));
        QCOMPARE(QCoreApplication::translate("BottomLaunchBar", "Launch Game"), QStringLiteral("Launch Game"));
        bridge.setUiLanguage(QStringLiteral("zh_CN"));
        QCOMPARE(QCoreApplication::translate("BottomLaunchBar", "Launch Game"), QStringLiteral("\u542f\u52a8\u6e38\u620f"));
    }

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

            theme.setColorMode(QStringLiteral("invalid-mode"));
            QCOMPARE(theme.colorMode(), QStringLiteral("light"));

            QVERIFY(theme.motionFast() > 0);
            QVERIFY(theme.motionNormal() > 0);
            theme.setReducedMotion(true);
            QCOMPARE(theme.motionFast(), 0);
            QCOMPARE(theme.motionNormal(), 0);
            QCOMPARE(theme.motionSlow(), 0);
        }

        {
            INISettingsObject reloaded(cfgPath);
            Arin::Qml::ThemeBridge theme(&reloaded);
            QCOMPARE(theme.colorMode(), QStringLiteral("light"));
            QVERIFY(!theme.isDark());
            QVERIFY(theme.reducedMotion());
            QCOMPARE(theme.motionFast(), 0);
        }
    }

    void testThemeBridgeSurfaceOpacities()
    {
        QTemporaryDir tempDir;
        QVERIFY(tempDir.isValid());
        const QString cfgPath = tempDir.filePath(QStringLiteral("arinlauncher.cfg"));
        const QString sidebarKey = QStringLiteral("ArinSidebarBgOpacity");
        const QString bottomBarKey = QStringLiteral("ArinBottomBarBgOpacity");

        {
            INISettingsObject settings(cfgPath);
            Arin::Qml::ThemeBridge theme(&settings);
            QSignalSpy opacityChanges(&theme, &Arin::Qml::ThemeBridge::surfaceOpacityChanged);
            QSignalSpy themeChanges(&theme, &Arin::Qml::ThemeBridge::themeChanged);
            QCOMPARE(theme.sidebarBgOpacity(), 0.92);
            QCOMPARE(theme.bottomBarBgOpacity(), 0.93);

            theme.setSidebarBgOpacity(-0.5);
            QCOMPARE(theme.sidebarBgOpacity(), 0.15);
            QCOMPARE(theme.bottomBarBgOpacity(), 0.93);
            QCOMPARE(opacityChanges.count(), 1);
            theme.setSidebarBgOpacity(2.0);
            QCOMPARE(theme.sidebarBgOpacity(), 1.0);
            theme.setSidebarBgOpacity(0.65);
            QCOMPARE(theme.sidebarBgOpacity(), 0.65);
            QCOMPARE(opacityChanges.count(), 3);

            theme.setBottomBarBgOpacity(2.0);
            QCOMPARE(theme.bottomBarBgOpacity(), 1.0);
            QCOMPARE(theme.sidebarBgOpacity(), 0.65);
            QCOMPARE(opacityChanges.count(), 4);
            theme.setBottomBarBgOpacity(-0.5);
            QCOMPARE(theme.bottomBarBgOpacity(), 0.15);
            theme.setBottomBarBgOpacity(0.77);
            QCOMPARE(theme.bottomBarBgOpacity(), 0.77);
            QCOMPARE(opacityChanges.count(), 6);

            const double nan = std::numeric_limits<double>::quiet_NaN();
            theme.setSidebarBgOpacity(nan);
            theme.setBottomBarBgOpacity(nan);
            theme.setSidebarBgOpacity(0.65);
            theme.setBottomBarBgOpacity(0.77);
            QCOMPARE(theme.sidebarBgOpacity(), 0.65);
            QCOMPARE(theme.bottomBarBgOpacity(), 0.77);
            QCOMPARE(opacityChanges.count(), 6);
            QCOMPARE(themeChanges.count(), 0);
        }

        {
            INISettingsObject settings(cfgPath);
            Arin::Qml::ThemeBridge theme(&settings);
            QCOMPARE(theme.sidebarBgOpacity(), 0.65);
            QCOMPARE(theme.bottomBarBgOpacity(), 0.77);
            settings.set(sidebarKey, -0.5);
            settings.set(bottomBarKey, 2.0);
        }

        {
            INISettingsObject settings(cfgPath);
            Arin::Qml::ThemeBridge theme(&settings);
            QCOMPARE(theme.sidebarBgOpacity(), 0.15);
            QCOMPARE(theme.bottomBarBgOpacity(), 1.0);
            settings.set(sidebarKey, QStringLiteral("nan"));
            settings.set(bottomBarKey, QStringLiteral("nan"));
        }

        INISettingsObject settings(cfgPath);
        Arin::Qml::ThemeBridge theme(&settings);
        QCOMPARE(theme.sidebarBgOpacity(), 0.92);
        QCOMPARE(theme.bottomBarBgOpacity(), 0.93);
    }

    void testThemeBridgeWcagAAContrast()
    {
        Arin::Qml::ThemeBridge theme;
        for (const QString& mode : { QStringLiteral("dark"), QStringLiteral("light") }) {
            theme.setColorMode(mode);

            QVERIFY2(contrastRatio(theme.textPrimary(), theme.windowBg()) >= 4.5, qPrintable(mode + " textPrimary/windowBg"));
            QVERIFY2(contrastRatio(theme.textPrimary(), theme.surfaceBg()) >= 4.5, qPrintable(mode + " textPrimary/surfaceBg"));
            QVERIFY2(contrastRatio(theme.textPrimary(), theme.sidebarBg()) >= 4.5, qPrintable(mode + " textPrimary/sidebarBg"));
            QVERIFY2(contrastRatio(theme.textSecondary(), theme.surfaceBg()) >= 4.5, qPrintable(mode + " textSecondary/surfaceBg"));
            QVERIFY2(contrastRatio(theme.textSecondary(), theme.surfaceElevated()) >= 4.5, qPrintable(mode + " textSecondary/surfaceElevated"));
            QVERIFY2(contrastRatio(theme.textMuted(), theme.surfaceBg()) >= 4.5, qPrintable(mode + " textMuted/surfaceBg"));

            QVERIFY2(contrastRatio(theme.accentText(), theme.accent()) >= 4.5, qPrintable(mode + " accentText/accent"));
            QVERIFY2(contrastRatio(theme.accentText(), theme.accentHover()) >= 4.5, qPrintable(mode + " accentText/accentHover"));
            QVERIFY2(contrastRatio(theme.accentForeground(), theme.surfaceBg()) >= 4.5, qPrintable(mode + " accentForeground/surfaceBg"));
            QVERIFY2(contrastRatio(theme.accentForeground(), theme.windowBg()) >= 4.5, qPrintable(mode + " accentForeground/windowBg"));
            QVERIFY2(contrastRatio(theme.accentText(), theme.danger()) >= 4.5, qPrintable(mode + " accentText/danger"));
            QVERIFY2(contrastRatio(theme.accentText(), theme.success()) >= 4.5, qPrintable(mode + " accentText/success"));
            QVERIFY2(contrastRatio(theme.accentText(), theme.warning()) >= 4.5, qPrintable(mode + " accentText/warning"));

            QVERIFY2(contrastRatio(theme.badgeText(), theme.badgeBg()) >= 4.5, qPrintable(mode + " badge"));
            QVERIFY2(contrastRatio(theme.successText(), theme.successSoftBg()) >= 4.5, qPrintable(mode + " success badge"));
            QVERIFY2(contrastRatio(theme.warningText(), theme.warningSoftBg()) >= 4.5, qPrintable(mode + " warning badge"));
            QVERIFY2(contrastRatio(theme.dangerText(), theme.dangerSoftBg()) >= 4.5, qPrintable(mode + " danger badge"));
        }
    }

    void testThemeBridgeCustomBackgroundPersistence()
    {
        QTemporaryDir dataRoot;
        QTemporaryDir sourceDir;
        QVERIFY(dataRoot.isValid());
        QVERIFY(sourceDir.isValid());
        const QString configPath = dataRoot.filePath(QStringLiteral("arinlauncher.cfg"));
        const QString backgroundDir = dataRoot.filePath(QStringLiteral("backgrounds"));
        const QString firstSource = sourceDir.filePath(QStringLiteral("first.png"));
        const QString secondSource = sourceDir.filePath(QStringLiteral("second.PNG"));
        const QString invalidSource = sourceDir.filePath(QStringLiteral("invalid.png"));

        QImage image(4, 4, QImage::Format_ARGB32);
        image.fill(Qt::red);
        QVERIFY(image.save(firstSource, "PNG"));
        image.fill(Qt::blue);
        QVERIFY(image.save(secondSource, "PNG"));
        {
            QFile invalidFile(invalidSource);
            QVERIFY(invalidFile.open(QIODevice::WriteOnly));
            QCOMPARE(invalidFile.write("Not a PNG"), qint64(9));
        }

        QString firstManagedFile;
        {
            INISettingsObject settings(configPath);
            Arin::Qml::ThemeBridge theme(&settings, dataRoot.path());
            QCOMPARE(theme.backgroundScrimOpacity(), 0.35);
            QCOMPARE(theme.backgroundBlur(), 0.0);
            QCOMPARE(theme.backgroundFitMode(), QStringLiteral("fill"));
            QVERIFY(!theme.importBackgroundImageFile(invalidSource));
            QVERIFY(!theme.hasBackgroundImage());

            QVERIFY(theme.importBackgroundImageFile(firstSource));
            QVERIFY(theme.hasBackgroundImage());
            QVERIFY(theme.backgroundImageUrl().isLocalFile());
            QCOMPARE(theme.backgroundImageName(), QStringLiteral("first.png"));
            firstManagedFile = theme.backgroundImageUrl().toLocalFile();
            QCOMPARE(QFileInfo(firstManagedFile).absolutePath(), backgroundDir);
            QVERIFY(QFileInfo(firstManagedFile).isFile());
            QVERIFY(QFileInfo(firstSource).isFile());
            QCOMPARE(settings.get(QStringLiteral("ArinBackgroundImage")).toString(), QDir(dataRoot.path()).relativeFilePath(firstManagedFile));

            QVERIFY(!theme.importBackgroundImageFile(invalidSource));
            QCOMPARE(theme.backgroundImageUrl().toLocalFile(), firstManagedFile);
            QVERIFY(QFileInfo(firstManagedFile).isFile());

            theme.setBackgroundScrimOpacity(-0.5);
            QCOMPARE(theme.backgroundScrimOpacity(), 0.0);
            theme.setBackgroundScrimOpacity(1.5);
            QCOMPARE(theme.backgroundScrimOpacity(), 0.85);
            theme.setBackgroundScrimOpacity(0.45);
            QCOMPARE(theme.backgroundScrimOpacity(), 0.45);

            theme.setBackgroundBlur(-1.0);
            QCOMPARE(theme.backgroundBlur(), 0.0);
            theme.setBackgroundBlur(2.0);
            QCOMPARE(theme.backgroundBlur(), 1.0);
            theme.setBackgroundBlur(0.6);
            QCOMPARE(theme.backgroundBlur(), 0.6);

            theme.setBackgroundFitMode(QStringLiteral("contain"));
            QCOMPARE(theme.backgroundFitMode(), QStringLiteral("contain"));
            theme.setBackgroundFitMode(QStringLiteral("stretch"));
            QCOMPARE(theme.backgroundFitMode(), QStringLiteral("contain"));
        }

        {
            INISettingsObject reloaded(configPath);
            Arin::Qml::ThemeBridge theme(&reloaded, dataRoot.path());
            QVERIFY(theme.hasBackgroundImage());
            QCOMPARE(theme.backgroundImageUrl().toLocalFile(), firstManagedFile);
            QCOMPARE(theme.backgroundImageName(), QStringLiteral("first.png"));
            QCOMPARE(theme.backgroundScrimOpacity(), 0.45);
            QCOMPARE(theme.backgroundBlur(), 0.6);
            QCOMPARE(theme.backgroundFitMode(), QStringLiteral("contain"));

            QVERIFY(theme.importBackgroundImageFile(secondSource));
            const QString secondManagedFile = theme.backgroundImageUrl().toLocalFile();
            QCOMPARE(QFileInfo(secondManagedFile).absolutePath(), backgroundDir);
            QCOMPARE(QFileInfo(secondManagedFile).suffix(), QStringLiteral("png"));
            QCOMPARE(theme.backgroundImageName(), QStringLiteral("second.PNG"));
            QVERIFY(secondManagedFile != firstManagedFile);
            QVERIFY(!QFileInfo::exists(firstManagedFile));
            QVERIFY(QFileInfo(secondManagedFile).isFile());
            QVERIFY(QFileInfo(firstSource).isFile());

            theme.clearBackgroundImage();
            QVERIFY(!QFileInfo::exists(secondManagedFile));
            QVERIFY(QFileInfo(secondSource).isFile());
            QVERIFY(!theme.hasBackgroundImage());
            QVERIFY(theme.backgroundImageUrl().isEmpty());
            QVERIFY(theme.backgroundImageName().isEmpty());
        }

        {
            INISettingsObject settings(configPath);
            Arin::Qml::ThemeBridge clearedTheme(&settings, dataRoot.path());
            QVERIFY(settings.get(QStringLiteral("ArinBackgroundImage")).toString().isEmpty());
            QVERIFY(settings.get(QStringLiteral("ArinBackgroundImageName")).toString().isEmpty());
            QVERIFY(!clearedTheme.hasBackgroundImage());

            settings.set(QStringLiteral("ArinBackgroundImage"), firstSource);
            Arin::Qml::ThemeBridge externalTheme(&settings, dataRoot.path());
            QVERIFY(externalTheme.hasBackgroundImage());
            QCOMPARE(externalTheme.backgroundImageUrl().toLocalFile(), firstSource);
            QCOMPARE(externalTheme.backgroundImageName(), QStringLiteral("first.png"));
            externalTheme.clearBackgroundImage();
            QVERIFY(!externalTheme.hasBackgroundImage());
            QVERIFY(QFileInfo(firstSource).isFile());
        }
    }

    void testPlatformWindowBridgeDefaultsAndFallback()
    {
        QTemporaryDir tempDir;
        QVERIFY(tempDir.isValid());
        INISettingsObject settings(tempDir.filePath(QStringLiteral("arinlauncher.cfg")));
        Arin::Qml::ThemeBridge theme(&settings);
        Arin::Qml::PlatformWindowBridge platform(&theme, &settings);

        QCOMPARE(platform.backdropMode(), QStringLiteral("none"));
        QVERIFY(!platform.backdropActive());
        QVERIFY(!platform.statusSummary().isEmpty());

        platform.setBackdropMode(QStringLiteral("glass-ultra"));
        QCOMPARE(platform.backdropMode(), QStringLiteral("none"));
    }

    void testInstanceListModelRolesFavoritesSortingAndGridFolders()
    {
        QTemporaryDir tempDir;
        QVERIFY(tempDir.isValid());

        const QString previousCwd = QDir::currentPath();
        struct CwdRestore {
            QString dir;
            ~CwdRestore() { QDir::setCurrent(dir); }
        } restoreCwd{ previousCwd };
        QVERIFY(QDir::setCurrent(tempDir.path()));

        const QString settingsPath = tempDir.filePath(QStringLiteral("arinlauncher.cfg"));
        const QString instancesRoot = tempDir.filePath(QStringLiteral("instances"));
        QVERIFY(QDir().mkpath(instancesRoot + QStringLiteral("/alpha-pack")));
        QVERIFY(QDir().mkpath(instancesRoot + QStringLiteral("/beta-vanilla")));
        QVERIFY(QDir().mkpath(instancesRoot + QStringLiteral("/gamma-modded")));

        {
            QFile cfg(instancesRoot + QStringLiteral("/alpha-pack/instance.cfg"));
            QVERIFY(cfg.open(QIODevice::WriteOnly | QIODevice::Text));
            cfg.write("InstanceType=OneSix\nname=Alpha Modpack\niconKey=default\nlastLaunchTime=1000\ntotalTimePlayed=120\n");
        }
        {
            QFile cfg(instancesRoot + QStringLiteral("/beta-vanilla/instance.cfg"));
            QVERIFY(cfg.open(QIODevice::WriteOnly | QIODevice::Text));
            cfg.write("InstanceType=OneSix\nname=Beta Survival\niconKey=flame\nlastLaunchTime=5000\ntotalTimePlayed=60\n");
        }
        {
            QFile cfg(instancesRoot + QStringLiteral("/gamma-modded/instance.cfg"));
            QVERIFY(cfg.open(QIODevice::WriteOnly | QIODevice::Text));
            cfg.write("InstanceType=OneSix\nname=Gamma Tech\niconKey=grass\nlastLaunchTime=2000\ntotalTimePlayed=900\n");
        }

        {
            INISettingsObject settings(settingsPath);
            registerInstanceTestSettings(settings);

            InstanceList list(&settings, QStringList{ instancesRoot });
            QCOMPARE(list.loadList(), InstanceList::NoError);
            QCOMPARE(list.count(), 3);

            list.setInstanceGroup(QStringLiteral("alpha-pack"), QStringLiteral("Modded"));
            list.setInstanceGroup(QStringLiteral("gamma-modded"), QStringLiteral("Modded"));

            Arin::Qml::InstanceListModel proxy(&list, nullptr, &settings);
            QCOMPARE(proxy.count(), 3);

            // Default sortMode is lastPlayed -> Beta (5000), Gamma (2000), Alpha (1000)
            QCOMPARE(proxy.sortMode(), QStringLiteral("lastPlayed"));
            QCOMPARE(proxy.lastPlayedInstanceId(), QStringLiteral("beta-vanilla"));
            QCOMPARE(proxy.data(proxy.index(0, 0), Arin::Qml::InstanceListModel::InstanceIdRole).toString(), QStringLiteral("beta-vanilla"));

            // Sort by playTime -> Gamma (900), Alpha (120), Beta (60)
            proxy.setSortMode(QStringLiteral("playTime"));
            QCOMPARE(proxy.data(proxy.index(0, 0), Arin::Qml::InstanceListModel::InstanceIdRole).toString(), QStringLiteral("gamma-modded"));

            // Sort by name -> Alpha, Beta, Gamma
            proxy.setSortMode(QStringLiteral("name"));
            QCOMPARE(proxy.data(proxy.index(0, 0), Arin::Qml::InstanceListModel::InstanceIdRole).toString(), QStringLiteral("alpha-pack"));

            // Favorite pinning pins Beta to index 0 when pinFavoritesFirst is true
            proxy.toggleFavorite(QStringLiteral("beta-vanilla"));
            QVERIFY(proxy.isFavorite(QStringLiteral("beta-vanilla")));
            QCOMPARE(proxy.data(proxy.index(0, 0), Arin::Qml::InstanceListModel::InstanceIdRole).toString(), QStringLiteral("beta-vanilla"));

            // Turning off pinFavoritesFirst restores alphabetical order
            proxy.setPinFavoritesFirst(false);
            QCOMPARE(proxy.data(proxy.index(0, 0), Arin::Qml::InstanceListModel::InstanceIdRole).toString(), QStringLiteral("alpha-pack"));

            // Favorites-only filter shows only favorited instances
            proxy.setFavoritesOnly(true);
            QCOMPARE(proxy.count(), 1);
            QCOMPARE(proxy.data(proxy.index(0, 0), Arin::Qml::InstanceListModel::InstanceIdRole).toString(), QStringLiteral("beta-vanilla"));
            proxy.setFavoritesOnly(false);

            // instanceInfo returns structured metadata without raw role magic numbers
            const QVariantMap info = proxy.instanceInfo(QStringLiteral("alpha-pack"));
            QCOMPARE(info.value(QStringLiteral("name")).toString(), QStringLiteral("Alpha Modpack"));
            QCOMPARE(info.value(QStringLiteral("group")).toString(), QStringLiteral("Modded"));

            // Mobile-style folder grid model collapses 2 "Modded" instances into 1 folder + 1 ungrouped Beta = 2 tiles
            Arin::Qml::InstanceGridModel grid(&proxy, &settings);
            QCOMPARE(grid.count(), 2);

            int folderTiles = 0;
            int instanceTiles = 0;
            for (int r = 0; r < grid.count(); ++r) {
                const QModelIndex idx = grid.index(r, 0);
                const QString type = grid.data(idx, Arin::Qml::InstanceGridModel::ItemTypeRole).toString();
                if (type == QLatin1String("folder")) {
                    ++folderTiles;
                    QCOMPARE(grid.data(idx, Arin::Qml::InstanceGridModel::GroupRole).toString(), QStringLiteral("Modded"));
                    QCOMPARE(grid.data(idx, Arin::Qml::InstanceGridModel::FolderCountRole).toInt(), 2);
                    QCOMPARE(grid.data(idx, Arin::Qml::InstanceGridModel::FolderPreviewIconsRole).toStringList().size(), 2);
                } else {
                    ++instanceTiles;
                    QCOMPARE(grid.data(idx, Arin::Qml::InstanceGridModel::InstanceIdRole).toString(), QStringLiteral("beta-vanilla"));
                }
            }
            QCOMPARE(folderTiles, 1);
            QCOMPARE(instanceTiles, 1);

            // Searching flattens folders automatically so matches inside folders appear directly
            proxy.setSearchQuery(QStringLiteral("gamma"));
            QCOMPARE(grid.count(), 1);
            QCOMPARE(grid.data(grid.index(0, 0), Arin::Qml::InstanceGridModel::ItemTypeRole).toString(), QStringLiteral("instance"));
            QCOMPARE(grid.data(grid.index(0, 0), Arin::Qml::InstanceGridModel::InstanceIdRole).toString(), QStringLiteral("gamma-modded"));
            proxy.setSearchQuery(QString());

            // FolderInstancesProxy shows live instances inside the opened folder
            Arin::Qml::FolderInstancesProxy folderProxy(&proxy);
            folderProxy.setGroupName(QStringLiteral("Modded"));
            QCOMPARE(folderProxy.count(), 2);
        }

        // Verify favorites & settings persist across reload in arinlauncher.cfg
        {
            INISettingsObject reloaded(settingsPath);
            registerInstanceTestSettings(reloaded);
            InstanceList list(&reloaded, QStringList{ instancesRoot });
            QCOMPARE(list.loadList(), InstanceList::NoError);

            Arin::Qml::InstanceListModel proxy(&list, nullptr, &reloaded);
            QVERIFY(proxy.isFavorite(QStringLiteral("beta-vanilla")));
            QCOMPARE(proxy.sortMode(), QStringLiteral("name"));
            QVERIFY(!proxy.pinFavoritesFirst());
        }
    }

    void testTaskCenterModelLifecycleAndAbort()
    {
        Arin::Qml::TaskCenterModel center;
        QCOMPARE(center.count(), 0);
        QVERIFY(!center.hasActiveTasks());

        auto* okTask = new StubTask(true);
        const QString okId = center.trackTask(okTask, QStringLiteral("Import Pack"), true, 0);
        QCOMPARE(center.count(), 1);
        QCOMPARE(center.activeCount(), 1);

        okTask->advance(50, 100, QStringLiteral("Extracting files..."));
        QCOMPARE(center.data(center.index(0, 0), Arin::Qml::TaskCenterModel::ProgressRole).toDouble(), 0.5);
        QCOMPARE(center.data(center.index(0, 0), Arin::Qml::TaskCenterModel::StatusRole).toString(), QStringLiteral("Extracting files..."));

        okTask->finishOk();
        QCOMPARE(center.activeCount(), 0);
        QCOMPARE(center.data(center.index(0, 0), Arin::Qml::TaskCenterModel::StateRole).toString(), QStringLiteral("succeeded"));
        center.dismissTask(okId);
        QCOMPARE(center.count(), 0);

        auto* failTask = new StubTask(true);
        const QString failId = center.trackTask(failTask, QStringLiteral("Download Mod"), true, 0);
        failTask->finishFail(QStringLiteral("Network unreachable"));
        QCOMPARE(center.data(center.index(0, 0), Arin::Qml::TaskCenterModel::StateRole).toString(), QStringLiteral("failed"));
        QCOMPARE(center.data(center.index(0, 0), Arin::Qml::TaskCenterModel::ErrorTextRole).toString(), QStringLiteral("Network unreachable"));
        center.dismissTask(failId);

        auto* abortTask = new StubTask(true);
        const QString abortId = center.trackTask(abortTask, QStringLiteral("Copy Instance"), true, 0);
        center.abortTask(abortId);
        QCOMPARE(center.data(center.index(0, 0), Arin::Qml::TaskCenterModel::StateRole).toString(), QStringLiteral("aborted"));
        center.clearFinished();
        QCOMPARE(center.count(), 0);
    }

    void testAccountBridgeReadOnlyAndSwitch()
    {
        AccountList accounts;
        auto acc1 = MinecraftAccount::createOffline(QStringLiteral("Steve"));
        auto acc2 = MinecraftAccount::createOffline(QStringLiteral("Alex"));
        accounts.addAccount(acc1);
        accounts.addAccount(acc2);
        accounts.setDefaultAccount(acc1);

        Arin::Qml::AccountBridge bridge(nullptr, &accounts);
        QVERIFY(bridge.hasAccount());
        QCOMPARE(bridge.accountCount(), 2);
        QCOMPARE(bridge.profileName(), QStringLiteral("Steve"));
        QCOMPARE(bridge.accounts().size(), 2);

        bridge.selectAccount(acc2->internalId());
        QCOMPARE(bridge.profileName(), QStringLiteral("Alex"));
    }
};

QTEST_GUILESS_MAIN(QmlBridgeTest)

#include "QmlBridge_test.moc"
