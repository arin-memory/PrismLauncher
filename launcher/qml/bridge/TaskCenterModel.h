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

#include <QAbstractListModel>
#include <QList>
#include <QPointer>
#include <QString>

class Task;

namespace Arin::Qml {

class TaskCenterModel : public QAbstractListModel {
    Q_OBJECT
    Q_PROPERTY(int count READ count NOTIFY countChanged)
    Q_PROPERTY(int activeCount READ activeCount NOTIFY activeCountChanged)
    Q_PROPERTY(bool hasActiveTasks READ hasActiveTasks NOTIFY activeCountChanged)
    Q_PROPERTY(bool hasVisibleTasks READ hasVisibleTasks NOTIFY countChanged)

   public:
    enum Roles {
        TaskIdRole = Qt::UserRole + 300,
        TitleRole,
        StatusRole,
        DetailsRole,
        ProgressRole,
        IndeterminateRole,
        CanAbortRole,
        StateRole,  // "running", "succeeded", "failed", "aborted"
        ErrorTextRole
    };

    explicit TaskCenterModel(QObject* parent = nullptr);

    int rowCount(const QModelIndex& parent = QModelIndex()) const override;
    QVariant data(const QModelIndex& index, int role = Qt::DisplayRole) const override;
    QHash<int, QByteArray> roleNames() const override;

    int count() const { return static_cast<int>(m_tasks.size()); }
    int activeCount() const { return m_activeCount; }
    bool hasActiveTasks() const { return m_activeCount > 0; }
    bool hasVisibleTasks() const { return !m_tasks.isEmpty(); }

    QString trackTask(Task* task, const QString& title, bool takeOwnership = true, int autoDismissSucceededMs = 2800);

    Q_INVOKABLE void abortTask(const QString& taskId);
    Q_INVOKABLE void dismissTask(const QString& taskId);
    Q_INVOKABLE void clearFinished();

   signals:
    void countChanged();
    void activeCountChanged();
    void taskCompleted(const QString& taskId, const QString& title, bool succeeded, const QString& errorText);

   private:
    struct TaskEntry {
        QString id;
        QString title;
        QString status;
        QString details;
        double progress = 0.0;
        bool indeterminate = true;
        bool canAbort = false;
        QString state = QStringLiteral("running");
        QString errorText;
        QPointer<Task> task;
        bool owned = false;
    };

    int findIndexById(const QString& taskId) const;
    void updateActiveCount();
    void notifyRowChanged(int row, const QList<int>& roles);

    QList<TaskEntry> m_tasks;
    int m_activeCount = 0;
};

}  // namespace Arin::Qml
