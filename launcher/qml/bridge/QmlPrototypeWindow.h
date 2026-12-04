// SPDX-License-Identifier: GPL-3.0-only
/*
 *  Arin Launcher - Minecraft Launcher
 *  Copyright (C) 2026 Arin Launcher Contributors
 *  Modified 2026-12-04 by Arin Launcher Contributors for live retranslation and shader resources.
 *  Modified 2026-12-04 by Arin Launcher Contributors for the close-after-launch preference.
 *
 *  This program is free software: you can redistribute it and/or modify
 *  it under the terms of the GNU General Public License as published by
 *  the Free Software Foundation, version 3.
 */

#pragma once

#include <QObject>

class Application;
class QQmlApplicationEngine;

namespace Arin::Qml {

class QmlPrototypeWindow : public QObject {
    Q_OBJECT

   public:
    explicit QmlPrototypeWindow(Application* app, QObject* parent = nullptr);
    ~QmlPrototypeWindow() override;

    bool isLoaded() const { return m_loaded; }

   public slots:
    void closeWindow();
    void raiseAndActivate();

   private:
    bool eventFilter(QObject* watched, QEvent* event) override;

    QQmlApplicationEngine* m_engine = nullptr;
    bool m_loaded = false;
};

void ensureShaderResourcesInitialized();
QObject* createPrototypeWindow(Application* app);

}  // namespace Arin::Qml
