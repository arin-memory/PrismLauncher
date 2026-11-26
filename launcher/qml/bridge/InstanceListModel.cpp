// SPDX-License-Identifier: GPL-3.0-only
/*
 *  Arin Launcher - Minecraft Launcher
 *  Copyright (C) 2026 Arin Launcher Contributors
 *
 *  This program is free software: you can redistribute it and/or modify
 *  it under the terms of the GNU General Public License as published by
 *  the Free Software Foundation, version 3.
 */

#include "InstanceListModel.h"

#include <QUrl>

#include "InstanceList.h"
#include "icons/IconList.h"
#include "minecraft/MinecraftInstance.h"
#include "minecraft/PackProfile.h"

namespace Arin::Qml {

namespace {

QString pureInstanceSummary(const MinecraftInstance* inst)
{
    if (inst == nullptr) {
        return {};
    }
    if (auto* profile = inst->getPackProfile(); profile != nullptr) {
        if (const QString mcVersion = profile->getComponentVersion(QStringLiteral("net.minecraft")); !mcVersion.isEmpty()) {
            return QObject::tr("Minecraft %1").arg(mcVersion);
        }
    }
    if (inst->isManagedPack()) {
        if (const QString packName = inst->getManagedPackName(); !packName.isEmpty()) {
            return packName;
        }
    }
    return QObject::tr("Minecraft Instance");
}

}  // namespace

InstanceListModel::InstanceListModel(InstanceList* instances, IconList* icons, QObject* parent)
    : QSortFilterProxyModel(parent), m_instances(instances)
{
    setDynamicSortFilter(true);
    setSortCaseSensitivity(Qt::CaseInsensitive);

    if (m_instances != nullptr) {
        setSourceModel(m_instances);
        connect(m_instances, &InstanceList::groupsChanged, this, [this](const QSet<QString>&) { emit groupsChanged(); });
    }

    if (icons != nullptr) {
        connect(icons, &IconList::iconUpdated, this, [this](const QString&) {
            ++m_iconRevision;
            if (const int rows = rowCount(); rows > 0) {
                emit dataChanged(index(0, 0), index(rows - 1, 0), { IconUrlRole });
            }
        });
    }

    connect(this, &QAbstractItemModel::rowsInserted, this, &InstanceListModel::countChanged);
    connect(this, &QAbstractItemModel::rowsRemoved, this, &InstanceListModel::countChanged);
    connect(this, &QAbstractItemModel::modelReset, this, &InstanceListModel::countChanged);
    connect(this, &QAbstractItemModel::layoutChanged, this, &InstanceListModel::countChanged);

    sort(0, Qt::AscendingOrder);
}

QHash<int, QByteArray> InstanceListModel::roleNames() const
{
    return {
        { InstanceIdRole, "instanceId" },
        { NameRole, "name" },
        { GroupRole, "group" },
        { IconKeyRole, "iconKey" },
        { IconUrlRole, "iconUrl" },
        { SummaryRole, "summary" },
        { IsRunningRole, "isRunning" },
        { HasCrashedRole, "hasCrashed" },
        { TotalTimePlayedRole, "totalTimePlayed" },
        { LastTimePlayedRole, "lastTimePlayed" },
        { IsManagedPackRole, "isManagedPack" },
    };
}

QVariant InstanceListModel::data(const QModelIndex& index, int role) const
{
    if (!index.isValid() || m_instances == nullptr) {
        return {};
    }

    const QModelIndex sourceIdx = mapToSource(index);
    if (!sourceIdx.isValid()) {
        return {};
    }

    const QString id = m_instances->data(sourceIdx, InstanceList::InstanceIDRole).toString();
    auto* inst = m_instances->getInstanceById(id);
    if (inst == nullptr) {
        return {};
    }

    switch (role) {
        case InstanceIdRole:
            return inst->id();
        case NameRole:
        case Qt::DisplayRole:
            return inst->name();
        case GroupRole:
            return m_instances->getInstanceGroup(inst->id());
        case IconKeyRole:
            return inst->iconKey();
        case IconUrlRole: {
            const QString encodedKey = QString::fromUtf8(QUrl::toPercentEncoding(inst->iconKey()));
            return QStringLiteral("image://instance-icon/%1?rev=%2").arg(encodedKey).arg(m_iconRevision);
        }
        case SummaryRole:
            return pureInstanceSummary(inst);
        case IsRunningRole:
            return inst->isRunning();
        case HasCrashedRole:
            return inst->hasCrashed();
        case TotalTimePlayedRole:
            return static_cast<qint64>(inst->totalTimePlayed());
        case LastTimePlayedRole:
            return static_cast<qint64>(inst->lastTimePlayed());
        case IsManagedPackRole:
            return inst->isManagedPack();
        default:
            return QSortFilterProxyModel::data(index, role);
    }
}

void InstanceListModel::setSearchQuery(const QString& query)
{
    const QString trimmed = query.trimmed();
    if (m_searchQuery == trimmed) {
        return;
    }
    m_searchQuery = trimmed;
    invalidateFilter();
    emit searchQueryChanged();
    emit countChanged();
}

void InstanceListModel::setSelectedGroup(const QString& group)
{
    if (m_selectedGroup == group) {
        return;
    }
    m_selectedGroup = group;
    invalidateFilter();
    emit selectedGroupChanged();
    emit countChanged();
}

QStringList InstanceListModel::groups() const
{
    if (m_instances == nullptr) {
        return {};
    }
    QStringList list = m_instances->getGroups();
    list.removeAll(QString());
    list.sort(Qt::CaseInsensitive);
    return list;
}

bool InstanceListModel::filterAcceptsRow(int sourceRow, const QModelIndex& sourceParent) const
{
    if (m_instances == nullptr) {
        return false;
    }

    const QModelIndex sourceIdx = m_instances->index(sourceRow, 0, sourceParent);
    if (!sourceIdx.isValid()) {
        return false;
    }

    const QString id = m_instances->data(sourceIdx, InstanceList::InstanceIDRole).toString();
    auto* inst = m_instances->getInstanceById(id);
    if (inst == nullptr) {
        return false;
    }

    const QString group = m_instances->getInstanceGroup(id);
    if (!m_selectedGroup.isEmpty() && group != m_selectedGroup) {
        return false;
    }

    if (!m_searchQuery.isEmpty()) {
        const bool matchName = inst->name().contains(m_searchQuery, Qt::CaseInsensitive);
        const bool matchId = id.contains(m_searchQuery, Qt::CaseInsensitive);
        const bool matchGroup = group.contains(m_searchQuery, Qt::CaseInsensitive);
        const bool matchSummary = pureInstanceSummary(inst).contains(m_searchQuery, Qt::CaseInsensitive);
        return matchName || matchId || matchGroup || matchSummary;
    }

    return true;
}

bool InstanceListModel::lessThan(const QModelIndex& sourceLeft, const QModelIndex& sourceRight) const
{
    if (m_instances == nullptr) {
        return false;
    }
    const QString leftName = m_instances->data(sourceLeft, Qt::DisplayRole).toString();
    const QString rightName = m_instances->data(sourceRight, Qt::DisplayRole).toString();
    return QString::localeAwareCompare(leftName, rightName) < 0;
}

}  // namespace Arin::Qml
