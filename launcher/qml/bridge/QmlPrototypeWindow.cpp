// SPDX-License-Identifier: GPL-3.0-only
/*
 *  Arin Launcher - Minecraft Launcher
 *  Copyright (C) 2026 Arin Launcher Contributors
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
#include <QUrl>

#include "Application.h"
#include "IconImageProvider.h"
#include "InstanceListModel.h"
#include "LauncherBridge.h"
#include "PlatformWindowBridge.h"
#include "ThemeBridge.h"

Q_IMPORT_QML_PLUGIN(Arin_UIPlugin)

namespace Arin::Qml {

namespace {

class LanguageRetranslateFilter : public QObject {
   public:
    explicit LanguageRetranslateFilter(QQmlApplicationEngine* engine, QObject* parent = nullptr) : QObject(parent), m_engine(engine) {}

   protected:
    bool eventFilter(QObject* watched, QEvent* event) override
    {
        if (event->type() == QEvent::LanguageChange && m_engine != nullptr) {
            m_engine->retranslate();
        }
        return QObject::eventFilter(watched, event);
    }

   private:
    QQmlApplicationEngine* m_engine = nullptr;
};

}  // namespace

QmlPrototypeWindow::QmlPrototypeWindow(Application* app, QObject* parent) : QObject(parent)
{
    QQuickStyle::setStyle(QStringLiteral("Basic"));

    m_engine = new QQmlApplicationEngine(this);
    m_engine->addImageProvider(QStringLiteral("instance-icon"), new IconImageProvider(app != nullptr ? app->icons() : nullptr));

    auto* settings = app != nullptr ? app->settings() : nullptr;
    auto* instanceModel =
        new InstanceListModel(app != nullptr ? app->instances() : nullptr, app != nullptr ? app->icons() : nullptr, this);
    auto* launcherBridge = new LauncherBridge(app, this);
    auto* themeBridge = new ThemeBridge(settings, this);
    auto* platformWindowBridge = new PlatformWindowBridge(themeBridge, settings, this);

    m_engine->rootContext()->setContextProperty(QStringLiteral("instanceModel"), instanceModel);
    m_engine->rootContext()->setContextProperty(QStringLiteral("launcherBridge"), launcherBridge);
    m_engine->rootContext()->setContextProperty(QStringLiteral("themeBridge"), themeBridge);
    m_engine->rootContext()->setContextProperty(QStringLiteral("platformWindowBridge"), platformWindowBridge);

    if (auto* coreApp = QCoreApplication::instance(); coreApp != nullptr) {
        coreApp->installEventFilter(new LanguageRetranslateFilter(m_engine, this));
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

QmlPrototypeWindow::~QmlPrototypeWindow() = default;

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
