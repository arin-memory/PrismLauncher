// SPDX-License-Identifier: GPL-3.0-only
/*
 *  Arin Launcher - Minecraft Launcher
 *  Copyright (C) 2026 Arin Launcher Contributors
 *  Modified 2026-12-04 by Arin Launcher Contributors for live retranslation, custom backgrounds, and shader resources.
 *  Modified 2026-12-04 by Arin Launcher Contributors for the close-after-launch preference.
 *
 *  This program is free software: you can redistribute it and/or modify
 *  it under the terms of the GNU General Public License as published by
 *  the Free Software Foundation, version 3.
 */

#include "QmlPrototypeWindow.h"

#include <QCoreApplication>
#include <QDebug>
#include <QEvent>
#include <QQmlApplicationEngine>
#include <QQmlContext>
#include <QQmlExtensionPlugin>
#include <QQuickStyle>
#include <QQuickWindow>
#include <QResource>
#include <QUrl>

#include "AccountAvatarProvider.h"
#include "AccountBridge.h"
#include "Application.h"
#include "IconImageProvider.h"
#include "InstanceGridModel.h"
#include "InstanceListModel.h"
#include "LauncherBridge.h"
#include "PlatformWindowBridge.h"
#include "TaskCenterModel.h"
#include "ThemeBridge.h"

Q_IMPORT_QML_PLUGIN(Arin_UIPlugin)

// Q_INIT_RESOURCE must resolve the generated symbol in the global namespace.
static bool initArinQmlShaderResources()
{
    Q_INIT_RESOURCE(arin_qml_shaders);
    return true;
}

namespace Arin::Qml {

void ensureShaderResourcesInitialized()
{
    static const bool initialized = initArinQmlShaderResources();
    Q_UNUSED(initialized);
}

QmlPrototypeWindow::QmlPrototypeWindow(Application* app, QObject* parent) : QObject(parent)
{
    ensureShaderResourcesInitialized();
    if (QQuickStyle::name() != QStringLiteral("Basic")) {
        QQuickStyle::setStyle(QStringLiteral("Basic"));
    }

    m_engine = new QQmlApplicationEngine(this);
    m_engine->addImageProvider(QStringLiteral("instance-icon"), new IconImageProvider(app != nullptr ? app->icons() : nullptr));
    m_engine->addImageProvider(QStringLiteral("account-avatar"),
                               new AccountAvatarProvider(app != nullptr ? app->accounts() : nullptr));

    auto* settings = app != nullptr ? app->settings() : nullptr;
    auto* instanceModel = new InstanceListModel(app != nullptr ? app->instances() : nullptr,
                                                app != nullptr ? app->icons() : nullptr, settings, this);
    auto* taskCenterModel = new TaskCenterModel(this);
    // Install translations before the grid caches summaries and QML evaluates bindings.
    auto* launcherBridge = new LauncherBridge(app, instanceModel, taskCenterModel, this);
    auto* instanceGridModel = new InstanceGridModel(instanceModel, settings, this);
    auto* folderInstanceModel = new FolderInstancesProxy(instanceModel, this);
    auto* accountBridge = new AccountBridge(app, app != nullptr ? app->accounts() : nullptr, this);
    auto* themeBridge = new ThemeBridge(settings, app != nullptr ? app->dataRoot() : QString(), this);
    launcherBridge->setThemeBridge(themeBridge);
    auto* platformWindowBridge = new PlatformWindowBridge(themeBridge, settings, this);

    connect(launcherBridge, &LauncherBridge::uiLanguageChanged, accountBridge, &AccountBridge::accountChanged);
    connect(launcherBridge, &LauncherBridge::uiLanguageChanged, instanceModel, [instanceModel]() {
        if (const int rows = instanceModel->rowCount(); rows > 0) {
            emit instanceModel->dataChanged(instanceModel->index(0, 0), instanceModel->index(rows - 1, 0),
                                            { InstanceListModel::SummaryRole });
        }
    });

    m_engine->rootContext()->setContextProperty(QStringLiteral("instanceModel"), instanceModel);
    m_engine->rootContext()->setContextProperty(QStringLiteral("instanceGridModel"), instanceGridModel);
    m_engine->rootContext()->setContextProperty(QStringLiteral("folderInstanceModel"), folderInstanceModel);
    m_engine->rootContext()->setContextProperty(QStringLiteral("taskCenterModel"), taskCenterModel);
    m_engine->rootContext()->setContextProperty(QStringLiteral("accountBridge"), accountBridge);
    m_engine->rootContext()->setContextProperty(QStringLiteral("launcherBridge"), launcherBridge);
    m_engine->rootContext()->setContextProperty(QStringLiteral("themeBridge"), themeBridge);
    m_engine->rootContext()->setContextProperty(QStringLiteral("platformWindowBridge"), platformWindowBridge);

    if (auto* coreApp = QCoreApplication::instance(); coreApp != nullptr) {
        coreApp->installEventFilter(this);
    }

    connect(m_engine, &QQmlApplicationEngine::warnings, this, [](const QList<QQmlError>& warnings) {
        for (const auto& warning : warnings) {
            qWarning().noquote() << "[QML]" << warning.toString();
        }
    });

    const QUrl entryUrl(QStringLiteral("qrc:/qt/qml/Arin/UI/views/PrototypeWindow.qml"));
    m_engine->load(entryUrl);

    if (m_engine->rootObjects().isEmpty()) {
        qCritical() << "[QML] Failed to load prototype window from" << entryUrl;
        return;
    }

    m_loaded = true;
    if (auto* window = qobject_cast<QQuickWindow*>(m_engine->rootObjects().constFirst()); window != nullptr) {
        platformWindowBridge->attachWindow(window);
        connect(window, &QQuickWindow::closing, this, [this](QQuickCloseEvent*) { deleteLater(); });
    }
}

QmlPrototypeWindow::~QmlPrototypeWindow()
{
    if (auto* coreApp = QCoreApplication::instance(); coreApp != nullptr) {
        coreApp->removeEventFilter(this);
    }
}

bool QmlPrototypeWindow::eventFilter(QObject* watched, QEvent* event)
{
    if (watched == QCoreApplication::instance() && event->type() == QEvent::LanguageChange) {
        m_engine->retranslate();
    }
    return QObject::eventFilter(watched, event);
}

void QmlPrototypeWindow::closeWindow()
{
    if (m_engine != nullptr && !m_engine->rootObjects().isEmpty()) {
        if (auto* window = qobject_cast<QQuickWindow*>(m_engine->rootObjects().constFirst()); window != nullptr) {
            window->close();
        }
    }
}

void QmlPrototypeWindow::raiseAndActivate()
{
    if (m_engine == nullptr || m_engine->rootObjects().isEmpty()) {
        return;
    }
    if (auto* window = qobject_cast<QQuickWindow*>(m_engine->rootObjects().constFirst()); window != nullptr) {
        window->setWindowStates(window->windowStates() & ~Qt::WindowMinimized);
        window->raise();
        window->requestActivate();
    }
}

QObject* createPrototypeWindow(Application* app)
{
    auto* window = new QmlPrototypeWindow(app);
    if (!window->isLoaded()) {
        delete window;
        return nullptr;
    }
    return window;
}

}  // namespace Arin::Qml
