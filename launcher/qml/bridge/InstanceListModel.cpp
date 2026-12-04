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

#include <QDateTime>
#include <QFileInfo>
#include <QJsonArray>
#include <QJsonDocument>
#include <QUrl>

#include "InstanceList.h"
#include "icons/IconList.h"
#include "minecraft/MinecraftInstance.h"
#include "minecraft/PackProfile.h"
#include "settings/SettingsObject.h"

namespace Arin::Qml {

namespace {

constexpr auto kSortModeKey = "ArinInstanceSortMode";
constexpr auto kFavoritesKey = "ArinFavoriteInstances";
constexpr auto kPinFavoritesKey = "ArinPinFavoritesFirst";
constexpr auto kShowFavoritesToggleKey = "ArinShowFavoritesFilterToggle";
constexpr auto kLastLaunchedKey = "ArinLastLaunchedInstance";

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

qint64 instanceAddedTimestamp(const MinecraftInstance* inst)
{
    if (inst == nullptr) {
        return 0;
    }
    const QFileInfo info(inst->instanceRoot());
    if (!info.exists()) {
        return 0;
    }
    const QDateTime birth = info.birthTime();
    if (birth.isValid()) {
        return birth.toMSecsSinceEpoch();
    }
    const QDateTime modified = info.lastModified();
    return modified.isValid() ? modified.toMSecsSinceEpoch() : 0;
}

bool isValidSortMode(const QString& mode)
{
    return mode == QLatin1String("lastPlayed") || mode == QLatin1String("name") || mode == QLatin1String("playTime") ||
           mode == QLatin1String("recentlyAdded");
}

}  // namespace

InstanceListModel::InstanceListModel(InstanceList* instances, IconList* icons, SettingsObject* settings, QObject* parent)
    : QSortFilterProxyModel(parent), m_instances(instances), m_settings(settings)
{
    setDynamicSortFilter(true);
    setSortCaseSensitivity(Qt::CaseInsensitive);

    loadPreferences();

    if (m_instances != nullptr) {
        setSourceModel(m_instances);
        connect(m_instances, &InstanceList::groupsChanged, this, [this](const QSet<QString>&) { emit groupsChanged(); });
        connect(m_instances, &QAbstractItemModel::dataChanged, this,
                [this](const QModelIndex&, const QModelIndex&, const QList<int>&) { refreshDerivedState(); });
        connect(m_instances, &QAbstractItemModel::rowsInserted, this,
                [this](const QModelIndex&, int, int) { refreshDerivedState(); });
        connect(m_instances, &QAbstractItemModel::rowsRemoved, this,
                [this](const QModelIndex&, int, int) { refreshDerivedState(); });
        connect(m_instances, &QAbstractItemModel::modelReset, this, [this]() { refreshDerivedState(); });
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

    refreshDerivedState();
    sort(0, Qt::AscendingOrder);
}

void InstanceListModel::loadPreferences()
{
    if (m_settings == nullptr) {
        return;
    }

    if (!m_settings->getSetting(kSortModeKey)) {
        m_settings->registerSetting(kSortModeKey, QStringLiteral("lastPlayed"));
    }
    if (!m_settings->getSetting(kFavoritesKey)) {
        m_settings->registerSetting(kFavoritesKey, QStringLiteral("[]"));
    }
    if (!m_settings->getSetting(kPinFavoritesKey)) {
        m_settings->registerSetting(kPinFavoritesKey, true);
    }
    if (!m_settings->getSetting(kShowFavoritesToggleKey)) {
        m_settings->registerSetting(kShowFavoritesToggleKey, true);
    }
    if (!m_settings->getSetting(kLastLaunchedKey)) {
        m_settings->registerSetting(kLastLaunchedKey, QString());
    }

    const QString savedSort = m_settings->get(kSortModeKey).toString().trimmed();
    if (isValidSortMode(savedSort)) {
        m_sortMode = savedSort;
    }

    m_pinFavoritesFirst = m_settings->get(kPinFavoritesKey).toBool();
    m_showFavoritesFilterToggle = m_settings->get(kShowFavoritesToggleKey).toBool();
    m_recordedLastLaunchId = m_settings->get(kLastLaunchedKey).toString().trimmed();

    m_favoriteIds.clear();
    const QString rawFavorites = m_settings->get(kFavoritesKey).toString();
    const QJsonDocument doc = QJsonDocument::fromJson(rawFavorites.toUtf8());
    if (doc.isArray()) {
        for (const auto& entry : doc.array()) {
            const QString id = entry.toString().trimmed();
            if (!id.isEmpty()) {
                m_favoriteIds.insert(id);
            }
        }
    }
}

void InstanceListModel::persistFavorites()
{
    if (m_settings == nullptr) {
        return;
    }
    QStringList sortedIds = m_favoriteIds.values();
    sortedIds.sort();
    QJsonArray arr;
    for (const auto& id : sortedIds) {
        arr.append(id);
    }
    m_settings->set(kFavoritesKey, QString::fromUtf8(QJsonDocument(arr).toJson(QJsonDocument::Compact)));
}

void InstanceListModel::refreshDerivedState()
{
    int running = 0;
    QString bestId;
    qint64 bestLaunch = 0;

    if (m_instances != nullptr) {
        for (int i = 0; i < m_instances->count(); ++i) {
            auto* inst = m_instances->at(i);
            if (inst == nullptr) {
                continue;
            }
            if (inst->isRunning()) {
                ++running;
            }
            const qint64 launched = inst->lastLaunch();
            if (launched > bestLaunch) {
                bestLaunch = launched;
                bestId = inst->id();
            }
        }

        if (bestId.isEmpty() && !m_recordedLastLaunchId.isEmpty() &&
            m_instances->getInstanceById(m_recordedLastLaunchId) != nullptr) {
            bestId = m_recordedLastLaunchId;
        }
        if (bestId.isEmpty() && m_settings != nullptr) {
            const QString savedSelected = m_settings->get(QStringLiteral("SelectedInstance")).toString();
            if (!savedSelected.isEmpty() && m_instances->getInstanceById(savedSelected) != nullptr) {
                bestId = savedSelected;
            }
        }
        if (bestId.isEmpty() && m_instances->count() > 0) {
            bestId = m_instances->at(0)->id();
        }
    }

    if (m_runningCount != running) {
        m_runningCount = running;
        emit runningCountChanged();
    }
    if (m_lastPlayedInstanceId != bestId) {
        m_lastPlayedInstanceId = bestId;
        emit lastPlayedChanged();
    }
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
        { LastLaunchRole, "lastLaunch" },
        { IsManagedPackRole, "isManagedPack" },
        { IsFavoriteRole, "isFavorite" },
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
        case LastLaunchRole:
            return inst->lastLaunch();
        case IsManagedPackRole:
            return inst->isManagedPack();
        case IsFavoriteRole:
            return m_favoriteIds.contains(inst->id());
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

void InstanceListModel::setSortMode(const QString& mode)
{
    const QString trimmed = mode.trimmed();
    if (!isValidSortMode(trimmed) || m_sortMode == trimmed) {
        return;
    }
    m_sortMode = trimmed;
    if (m_settings != nullptr) {
        m_settings->set(kSortModeKey, m_sortMode);
    }
    invalidate();
    sort(0, Qt::AscendingOrder);
    emit sortModeChanged();
}

void InstanceListModel::setPinFavoritesFirst(bool pin)
{
    if (m_pinFavoritesFirst == pin) {
        return;
    }
    m_pinFavoritesFirst = pin;
    if (m_settings != nullptr) {
        m_settings->set(kPinFavoritesKey, m_pinFavoritesFirst);
    }
    invalidate();
    sort(0, Qt::AscendingOrder);
    emit favoritesSettingsChanged();
}

void InstanceListModel::setShowFavoritesFilterToggle(bool show)
{
    if (m_showFavoritesFilterToggle == show) {
        return;
    }
    m_showFavoritesFilterToggle = show;
    if (m_settings != nullptr) {
        m_settings->set(kShowFavoritesToggleKey, m_showFavoritesFilterToggle);
    }
    if (!m_showFavoritesFilterToggle && m_favoritesOnly) {
        setFavoritesOnly(false);
    }
    emit favoritesSettingsChanged();
}

void InstanceListModel::setFavoritesOnly(bool only)
{
    if (m_favoritesOnly == only) {
        return;
    }
    m_favoritesOnly = only;
    invalidateFilter();
    emit favoritesOnlyChanged();
    emit countChanged();
}

bool InstanceListModel::isFavorite(const QString& instanceId) const
{
    return m_favoriteIds.contains(instanceId);
}

void InstanceListModel::setFavorite(const QString& instanceId, bool favorite)
{
    const QString trimmed = instanceId.trimmed();
    if (trimmed.isEmpty()) {
        return;
    }
    const bool already = m_favoriteIds.contains(trimmed);
    if (already == favorite) {
        return;
    }
    if (favorite) {
        m_favoriteIds.insert(trimmed);
    } else {
        m_favoriteIds.remove(trimmed);
    }
    persistFavorites();

    if (m_favoritesOnly || m_pinFavoritesFirst) {
        invalidate();
        sort(0, Qt::AscendingOrder);
    } else if (const int rows = rowCount(); rows > 0) {
        emit dataChanged(index(0, 0), index(rows - 1, 0), { IsFavoriteRole });
    }
    emit favoritesChanged();
    emit countChanged();
}

void InstanceListModel::toggleFavorite(const QString& instanceId)
{
    setFavorite(instanceId, !isFavorite(instanceId));
}

QVariantMap InstanceListModel::instanceInfo(const QString& instanceId) const
{
    QVariantMap info;
    if (m_instances == nullptr || instanceId.isEmpty()) {
        return info;
    }
    auto* inst = m_instances->getInstanceById(instanceId);
    if (inst == nullptr) {
        return info;
    }
    const QString encodedKey = QString::fromUtf8(QUrl::toPercentEncoding(inst->iconKey()));
    info.insert(QStringLiteral("instanceId"), inst->id());
    info.insert(QStringLiteral("name"), inst->name());
    info.insert(QStringLiteral("group"), m_instances->getInstanceGroup(inst->id()));
    info.insert(QStringLiteral("summary"), pureInstanceSummary(inst));
    info.insert(QStringLiteral("iconUrl"), QStringLiteral("image://instance-icon/%1?rev=%2").arg(encodedKey).arg(m_iconRevision));
    info.insert(QStringLiteral("isRunning"), inst->isRunning());
    info.insert(QStringLiteral("isFavorite"), m_favoriteIds.contains(inst->id()));
    return info;
}

void InstanceListModel::recordLaunchedInstance(const QString& instanceId)
{
    const QString trimmed = instanceId.trimmed();
    if (trimmed.isEmpty()) {
        return;
    }
    m_recordedLastLaunchId = trimmed;
    if (m_settings != nullptr) {
        m_settings->set(kLastLaunchedKey, m_recordedLastLaunchId);
    }
    refreshDerivedState();
    if (m_sortMode == QLatin1String("lastPlayed")) {
        invalidate();
        sort(0, Qt::AscendingOrder);
    }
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

    if (m_favoritesOnly && !m_favoriteIds.contains(id)) {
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

    const QString leftId = m_instances->data(sourceLeft, InstanceList::InstanceIDRole).toString();
    const QString rightId = m_instances->data(sourceRight, InstanceList::InstanceIDRole).toString();
    auto* leftInst = m_instances->getInstanceById(leftId);
    auto* rightInst = m_instances->getInstanceById(rightId);

    if (m_pinFavoritesFirst) {
        const bool leftFav = m_favoriteIds.contains(leftId);
        const bool rightFav = m_favoriteIds.contains(rightId);
        if (leftFav != rightFav) {
            return leftFav && !rightFav;
        }
    }

    if (leftInst != nullptr && rightInst != nullptr) {
        if (m_sortMode == QLatin1String("lastPlayed")) {
            const qint64 leftLaunch = leftInst->lastLaunch();
            const qint64 rightLaunch = rightInst->lastLaunch();
            if (leftLaunch != rightLaunch) {
                return leftLaunch > rightLaunch;
            }
        } else if (m_sortMode == QLatin1String("playTime")) {
            const int64_t leftPlay = leftInst->totalTimePlayed();
            const int64_t rightPlay = rightInst->totalTimePlayed();
            if (leftPlay != rightPlay) {
                return leftPlay > rightPlay;
            }
        } else if (m_sortMode == QLatin1String("recentlyAdded")) {
            const qint64 leftAdded = instanceAddedTimestamp(leftInst);
            const qint64 rightAdded = instanceAddedTimestamp(rightInst);
            if (leftAdded != rightAdded) {
                return leftAdded > rightAdded;
            }
        }
    }

    const QString leftName = m_instances->data(sourceLeft, Qt::DisplayRole).toString();
    const QString rightName = m_instances->data(sourceRight, Qt::DisplayRole).toString();
    return QString::localeAwareCompare(leftName, rightName) < 0;
}

}  // namespace Arin::Qml
