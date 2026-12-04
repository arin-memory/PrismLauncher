// SPDX-License-Identifier: GPL-3.0-only
/*
 *  Arin Launcher - Minecraft Launcher
 *  Copyright (C) 2026 Arin Launcher Contributors
 *
 *  This program is free software: you can redistribute it and/or modify
 *  it under the terms of the GNU General Public License as published by
 *  the Free Software Foundation, version 3.
 */

#include "TaskCenterModel.h"

#include <QTimer>
#include <QUuid>

#include "tasks/Task.h"

namespace Arin::Qml {

TaskCenterModel::TaskCenterModel(QObject* parent) : QAbstractListModel(parent) {}

int TaskCenterModel::rowCount(const QModelIndex& parent) const
{
    if (parent.isValid()) {
        return 0;
    }
    return static_cast<int>(m_tasks.size());
}

QHash<int, QByteArray> TaskCenterModel::roleNames() const
{
    return {
        { TaskIdRole, "taskId" },
        { TitleRole, "title" },
        { StatusRole, "status" },
        { DetailsRole, "details" },
        { ProgressRole, "progress" },
        { IndeterminateRole, "indeterminate" },
        { CanAbortRole, "canAbort" },
        { StateRole, "state" },
        { ErrorTextRole, "errorText" },
    };
}

QVariant TaskCenterModel::data(const QModelIndex& index, int role) const
{
    if (!index.isValid() || index.row() < 0 || index.row() >= m_tasks.size()) {
        return {};
    }
    const auto& entry = m_tasks.at(index.row());
    switch (role) {
        case TaskIdRole:
            return entry.id;
        case TitleRole:
        case Qt::DisplayRole:
            return entry.title;
        case StatusRole:
            return entry.status;
        case DetailsRole:
            return entry.details;
        case ProgressRole:
            return entry.progress;
        case IndeterminateRole:
            return entry.indeterminate;
        case CanAbortRole:
            return entry.canAbort;
        case StateRole:
            return entry.state;
        case ErrorTextRole:
            return entry.errorText;
        default:
            return {};
    }
}

QString TaskCenterModel::trackTask(Task* task, const QString& title, bool takeOwnership, int autoDismissSucceededMs)
{
    if (task == nullptr) {
        return {};
    }

    if (takeOwnership && task->parent() == nullptr) {
        task->setParent(this);
    }

    const QString id = task->getUid().isNull() ? QUuid::createUuid().toString(QUuid::WithoutBraces)
                                               : task->getUid().toString(QUuid::WithoutBraces);

    TaskEntry entry;
    entry.id = id;
    entry.title = title.trimmed().isEmpty() ? tr("Background Task") : title.trimmed();
    entry.status = task->getStatus().isEmpty() ? tr("Preparing...") : task->getStatus();
    entry.details = task->getDetails();
    entry.canAbort = task->canAbort();
    entry.task = task;
    entry.owned = takeOwnership;

    const qint64 total = task->getTotalProgress();
    const qint64 current = task->getProgress();
    if (total > 0) {
        entry.indeterminate = false;
        entry.progress = qBound(0.0, static_cast<double>(current) / static_cast<double>(total), 1.0);
    }

    const int insertRow = static_cast<int>(m_tasks.size());
    beginInsertRows(QModelIndex(), insertRow, insertRow);
    m_tasks.append(entry);
    endInsertRows();
    emit countChanged();
    updateActiveCount();

    connect(task, &Task::progress, this, [this, id](qint64 currentVal, qint64 totalVal) {
        const int row = findIndexById(id);
        if (row < 0) {
            return;
        }
        auto& item = m_tasks[row];
        if (totalVal > 0) {
            item.indeterminate = false;
            item.progress = qBound(0.0, static_cast<double>(currentVal) / static_cast<double>(totalVal), 1.0);
        } else {
            item.indeterminate = true;
            item.progress = 0.0;
        }
        notifyRowChanged(row, { ProgressRole, IndeterminateRole });
    });

    connect(task, &Task::status, this, [this, id](const QString& statusText) {
        const int row = findIndexById(id);
        if (row < 0) {
            return;
        }
        m_tasks[row].status = statusText;
        notifyRowChanged(row, { StatusRole });
    });

    connect(task, &Task::details, this, [this, id](const QString& detailsText) {
        const int row = findIndexById(id);
        if (row < 0) {
            return;
        }
        m_tasks[row].details = detailsText;
        notifyRowChanged(row, { DetailsRole });
    });

    connect(task, &Task::abortStatusChanged, this, [this, id](bool canAbortFlag) {
        const int row = findIndexById(id);
        if (row < 0) {
            return;
        }
        m_tasks[row].canAbort = canAbortFlag;
        notifyRowChanged(row, { CanAbortRole });
    });

    connect(task, &Task::succeeded, this, [this, id, autoDismissSucceededMs]() {
        const int row = findIndexById(id);
        if (row < 0) {
            return;
        }
        auto& item = m_tasks[row];
        item.state = QStringLiteral("succeeded");
        item.progress = 1.0;
        item.indeterminate = false;
        item.canAbort = false;
        if (item.status.isEmpty()) {
            item.status = tr("Completed");
        }
        const QString doneTitle = item.title;
        notifyRowChanged(row, { StateRole, ProgressRole, IndeterminateRole, CanAbortRole, StatusRole });
        updateActiveCount();
        emit taskCompleted(id, doneTitle, true, QString());

        if (autoDismissSucceededMs > 0) {
            QTimer::singleShot(autoDismissSucceededMs, this, [this, id]() { dismissTask(id); });
        }
    });

    connect(task, &Task::failed, this, [this, id](const QString& reason) {
        const int row = findIndexById(id);
        if (row < 0) {
            return;
        }
        auto& item = m_tasks[row];
        item.state = QStringLiteral("failed");
        item.indeterminate = false;
        item.canAbort = false;
        item.errorText = reason.trimmed().isEmpty() ? tr("Task failed.") : reason.trimmed();
        item.status = item.errorText;
        const QString failedTitle = item.title;
        const QString err = item.errorText;
        notifyRowChanged(row, { StateRole, IndeterminateRole, CanAbortRole, ErrorTextRole, StatusRole });
        updateActiveCount();
        emit taskCompleted(id, failedTitle, false, err);
    });

    connect(task, &Task::aborted, this, [this, id]() {
        const int row = findIndexById(id);
        if (row < 0) {
            return;
        }
        auto& item = m_tasks[row];
        item.state = QStringLiteral("aborted");
        item.indeterminate = false;
        item.canAbort = false;
        item.status = tr("Cancelled");
        const QString abortedTitle = item.title;
        notifyRowChanged(row, { StateRole, IndeterminateRole, CanAbortRole, StatusRole });
        updateActiveCount();
        emit taskCompleted(id, abortedTitle, false, tr("Cancelled"));
    });

    if (task->getState() == Task::State::Inactive) {
        task->start();
    }

    return id;
}

void TaskCenterModel::abortTask(const QString& taskId)
{
    const int row = findIndexById(taskId);
    if (row < 0) {
        return;
    }
    const auto& item = m_tasks.at(row);
    if (item.task && item.task->isRunning() && item.task->canAbort()) {
        item.task->abort();
    }
}

void TaskCenterModel::dismissTask(const QString& taskId)
{
    const int row = findIndexById(taskId);
    if (row < 0) {
        return;
    }
    if (m_tasks.at(row).state == QLatin1String("running")) {
        return;
    }
    QPointer<Task> ownedTask = m_tasks.at(row).owned ? m_tasks.at(row).task : QPointer<Task>();
    beginRemoveRows(QModelIndex(), row, row);
    m_tasks.removeAt(row);
    endRemoveRows();
    if (ownedTask) {
        ownedTask->deleteLater();
    }
    emit countChanged();
    updateActiveCount();
}

void TaskCenterModel::clearFinished()
{
    for (int i = static_cast<int>(m_tasks.size()) - 1; i >= 0; --i) {
        if (m_tasks.at(i).state != QLatin1String("running")) {
            dismissTask(m_tasks.at(i).id);
        }
    }
}

int TaskCenterModel::findIndexById(const QString& taskId) const
{
    for (int i = 0; i < m_tasks.size(); ++i) {
        if (m_tasks.at(i).id == taskId) {
            return i;
        }
    }
    return -1;
}

void TaskCenterModel::updateActiveCount()
{
    int running = 0;
    for (const auto& item : m_tasks) {
        if (item.state == QLatin1String("running")) {
            ++running;
        }
    }
    if (m_activeCount != running) {
        m_activeCount = running;
        emit activeCountChanged();
    }
}

void TaskCenterModel::notifyRowChanged(int row, const QList<int>& roles)
{
    const QModelIndex idx = index(row, 0);
    emit dataChanged(idx, idx, roles);
}

}  // namespace Arin::Qml
