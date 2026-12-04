// SPDX-License-Identifier: GPL-3.0-only
/*
 *  Arin Launcher - Minecraft Launcher
 *  Copyright (C) 2026 Arin Launcher Contributors
 *
 *  This program is free software: you can redistribute it and/or modify
 *  it under the terms of the GNU General Public License as published by
 *  the Free Software Foundation, version 3.
 */

#include "InstanceGridModel.h"

#include <QHash>

#include "InstanceListModel.h"
#include "settings/SettingsObject.h"

namespace Arin::Qml {

namespace {
constexpr auto kFolderGroupingKey = "ArinFolderGroupingEnabled";
}  // namespace

InstanceGridModel::InstanceGridModel(InstanceListModel* sourceModel, SettingsObject* settings, QObject* parent)
    : QAbstractListModel(parent), m_source(sourceModel), m_settings(settings)
{
    if (m_settings != nullptr) {
        if (!m_settings->getSetting(kFolderGroupingKey)) {
            m_settings->registerSetting(kFolderGroupingKey, true);
        }
        m_folderGroupingEnabled = m_settings->get(kFolderGroupingKey).toBool();
    }

    if (m_source != nullptr) {
        auto triggerRebuild = [this]() { rebuild(); };
        connect(m_source, &QAbstractItemModel::rowsInserted, this, triggerRebuild);
        connect(m_source, &QAbstractItemModel::rowsRemoved, this, triggerRebuild);
        connect(m_source, &QAbstractItemModel::dataChanged, this, triggerRebuild);
        connect(m_source, &QAbstractItemModel::modelReset, this, triggerRebuild);
        connect(m_source, &QAbstractItemModel::layoutChanged, this, triggerRebuild);
        connect(m_source, &InstanceListModel::searchQueryChanged, this, triggerRebuild);
        connect(m_source, &InstanceListModel::favoritesOnlyChanged, this, triggerRebuild);
        connect(m_source, &InstanceListModel::favoritesChanged, this, triggerRebuild);
        connect(m_source, &InstanceListModel::favoritesSettingsChanged, this, triggerRebuild);
        connect(m_source, &InstanceListModel::sortModeChanged, this, triggerRebuild);
        connect(m_source, &InstanceListModel::groupsChanged, this, triggerRebuild);
    }

    rebuild();
}

int InstanceGridModel::rowCount(const QModelIndex& parent) const
{
    if (parent.isValid()) {
        return 0;
    }
    return static_cast<int>(m_items.size());
}

QHash<int, QByteArray> InstanceGridModel::roleNames() const
{
    return {
        { ItemTypeRole, "itemType" },
        { InstanceIdRole, "instanceId" },
        { NameRole, "name" },
        { GroupRole, "group" },
        { IconUrlRole, "iconUrl" },
        { SummaryRole, "summary" },
        { IsRunningRole, "isRunning" },
        { HasCrashedRole, "hasCrashed" },
        { IsFavoriteRole, "isFavorite" },
        { FolderCountRole, "folderCount" },
        { FolderPreviewIconsRole, "folderPreviewIcons" },
        { FolderHasRunningRole, "folderHasRunning" },
        { FolderHasFavoriteRole, "folderHasFavorite" },
    };
}

QVariant InstanceGridModel::data(const QModelIndex& index, int role) const
{
    if (!index.isValid() || index.row() < 0 || index.row() >= m_items.size()) {
        return {};
    }
    const auto& entry = m_items.at(index.row());
    switch (role) {
        case ItemTypeRole:
            return entry.isFolder ? QStringLiteral("folder") : QStringLiteral("instance");
        case InstanceIdRole:
            return entry.instanceId;
        case NameRole:
        case Qt::DisplayRole:
            return entry.name;
        case GroupRole:
            return entry.group;
        case IconUrlRole:
            return entry.iconUrl;
        case SummaryRole:
            return entry.summary;
        case IsRunningRole:
            return entry.isRunning;
        case HasCrashedRole:
            return entry.hasCrashed;
        case IsFavoriteRole:
            return entry.isFavorite;
        case FolderCountRole:
            return entry.folderCount;
        case FolderPreviewIconsRole:
            return entry.previewIcons;
        case FolderHasRunningRole:
            return entry.folderHasRunning;
        case FolderHasFavoriteRole:
            return entry.folderHasFavorite;
        default:
            return {};
    }
}

void InstanceGridModel::setFolderGroupingEnabled(bool enabled)
{
    if (m_folderGroupingEnabled == enabled) {
        return;
    }
    m_folderGroupingEnabled = enabled;
    if (m_settings != nullptr) {
        m_settings->set(kFolderGroupingKey, m_folderGroupingEnabled);
    }
    rebuild();
    emit folderGroupingEnabledChanged();
}

void InstanceGridModel::rebuild()
{
    beginResetModel();
    m_items.clear();

    if (m_source != nullptr) {
        const bool collapseGroups =
            m_folderGroupingEnabled && m_source->searchQuery().isEmpty() && !m_source->favoritesOnly() && m_source->selectedGroup().isEmpty();

        QHash<QString, int> folderIndexByGroup;
        const int rows = m_source->rowCount();
        for (int row = 0; row < rows; ++row) {
            const QModelIndex idx = m_source->index(row, 0);
            const QString id = m_source->data(idx, InstanceListModel::InstanceIdRole).toString();
            const QString name = m_source->data(idx, InstanceListModel::NameRole).toString();
            const QString group = m_source->data(idx, InstanceListModel::GroupRole).toString().trimmed();
            const QString iconUrl = m_source->data(idx, InstanceListModel::IconUrlRole).toString();
            const QString summary = m_source->data(idx, InstanceListModel::SummaryRole).toString();
            const bool isRunning = m_source->data(idx, InstanceListModel::IsRunningRole).toBool();
            const bool hasCrashed = m_source->data(idx, InstanceListModel::HasCrashedRole).toBool();
            const bool isFavorite = m_source->data(idx, InstanceListModel::IsFavoriteRole).toBool();

            if (collapseGroups && !group.isEmpty()) {
                auto it = folderIndexByGroup.constFind(group);
                if (it == folderIndexByGroup.constEnd()) {
                    GridEntry folder;
                    folder.isFolder = true;
                    folder.name = group;
                    folder.group = group;
                    folder.folderCount = 1;
                    if (!iconUrl.isEmpty()) {
                        folder.previewIcons.append(iconUrl);
                    }
                    folder.folderHasRunning = isRunning;
                    folder.folderHasFavorite = isFavorite;
                    folderIndexByGroup.insert(group, static_cast<int>(m_items.size()));
                    m_items.append(std::move(folder));
                } else {
                    auto& folder = m_items[it.value()];
                    ++folder.folderCount;
                    if (folder.previewIcons.size() < 4 && !iconUrl.isEmpty()) {
                        folder.previewIcons.append(iconUrl);
                    }
                    folder.folderHasRunning = folder.folderHasRunning || isRunning;
                    folder.folderHasFavorite = folder.folderHasFavorite || isFavorite;
                }
            } else {
                GridEntry item;
                item.isFolder = false;
                item.instanceId = id;
                item.name = name;
                item.group = group;
                item.iconUrl = iconUrl;
                item.summary = summary;
                item.isRunning = isRunning;
                item.hasCrashed = hasCrashed;
                item.isFavorite = isFavorite;
                m_items.append(std::move(item));
            }
        }
    }

    endResetModel();
    emit countChanged();
}

FolderInstancesProxy::FolderInstancesProxy(InstanceListModel* sourceModel, QObject* parent)
    : QSortFilterProxyModel(parent), m_source(sourceModel)
{
    setDynamicSortFilter(true);
    if (m_source != nullptr) {
        setSourceModel(m_source);
    }

    connect(this, &QAbstractItemModel::rowsInserted, this, &FolderInstancesProxy::countChanged);
    connect(this, &QAbstractItemModel::rowsRemoved, this, &FolderInstancesProxy::countChanged);
    connect(this, &QAbstractItemModel::modelReset, this, &FolderInstancesProxy::countChanged);
    connect(this, &QAbstractItemModel::layoutChanged, this, &FolderInstancesProxy::countChanged);
}

void FolderInstancesProxy::setGroupName(const QString& group)
{
    const QString trimmed = group.trimmed();
    if (m_groupName == trimmed) {
        return;
    }
    m_groupName = trimmed;
    invalidateFilter();
    emit groupNameChanged();
    emit countChanged();
}

bool FolderInstancesProxy::filterAcceptsRow(int sourceRow, const QModelIndex& sourceParent) const
{
    if (m_source == nullptr || m_groupName.isEmpty()) {
        return false;
    }
    const QModelIndex idx = m_source->index(sourceRow, 0, sourceParent);
    if (!idx.isValid()) {
        return false;
    }
    const QString group = m_source->data(idx, InstanceListModel::GroupRole).toString().trimmed();
    return group == m_groupName;
}

}  // namespace Arin::Qml
