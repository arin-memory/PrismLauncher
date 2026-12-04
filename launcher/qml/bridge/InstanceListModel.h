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

#include <QSet>
#include <QSortFilterProxyModel>
#include <QStringList>
#include <QVariantMap>

class IconList;
class InstanceList;
class SettingsObject;

namespace Arin::Qml {

class InstanceListModel : public QSortFilterProxyModel {
    Q_OBJECT
    Q_PROPERTY(QString searchQuery READ searchQuery WRITE setSearchQuery NOTIFY searchQueryChanged)
    Q_PROPERTY(QString selectedGroup READ selectedGroup WRITE setSelectedGroup NOTIFY selectedGroupChanged)
    Q_PROPERTY(QString sortMode READ sortMode WRITE setSortMode NOTIFY sortModeChanged)
    Q_PROPERTY(bool pinFavoritesFirst READ pinFavoritesFirst WRITE setPinFavoritesFirst NOTIFY favoritesSettingsChanged)
    Q_PROPERTY(bool showFavoritesFilterToggle READ showFavoritesFilterToggle WRITE setShowFavoritesFilterToggle NOTIFY favoritesSettingsChanged)
    Q_PROPERTY(bool favoritesOnly READ favoritesOnly WRITE setFavoritesOnly NOTIFY favoritesOnlyChanged)
    Q_PROPERTY(QString lastPlayedInstanceId READ lastPlayedInstanceId NOTIFY lastPlayedChanged)
    Q_PROPERTY(int runningCount READ runningCount NOTIFY runningCountChanged)
    Q_PROPERTY(QStringList groups READ groups NOTIFY groupsChanged)
    Q_PROPERTY(int count READ count NOTIFY countChanged)

   public:
    enum Roles {
        InstanceIdRole = Qt::UserRole + 100,
        NameRole,
        GroupRole,
        IconKeyRole,
        IconUrlRole,
        SummaryRole,
        IsRunningRole,
        HasCrashedRole,
        TotalTimePlayedRole,
        LastTimePlayedRole,
        LastLaunchRole,
        IsManagedPackRole,
        IsFavoriteRole
    };

    explicit InstanceListModel(InstanceList* instances,
                               IconList* icons = nullptr,
                               SettingsObject* settings = nullptr,
                               QObject* parent = nullptr);

    QHash<int, QByteArray> roleNames() const override;
    QVariant data(const QModelIndex& index, int role = Qt::DisplayRole) const override;

    QString searchQuery() const { return m_searchQuery; }
    void setSearchQuery(const QString& query);

    QString selectedGroup() const { return m_selectedGroup; }
    void setSelectedGroup(const QString& group);

    QString sortMode() const { return m_sortMode; }
    void setSortMode(const QString& mode);

    bool pinFavoritesFirst() const { return m_pinFavoritesFirst; }
    void setPinFavoritesFirst(bool pin);

    bool showFavoritesFilterToggle() const { return m_showFavoritesFilterToggle; }
    void setShowFavoritesFilterToggle(bool show);

    bool favoritesOnly() const { return m_favoritesOnly; }
    void setFavoritesOnly(bool only);

    Q_INVOKABLE bool isFavorite(const QString& instanceId) const;
    Q_INVOKABLE void setFavorite(const QString& instanceId, bool favorite);
    Q_INVOKABLE void toggleFavorite(const QString& instanceId);
    Q_INVOKABLE QVariantMap instanceInfo(const QString& instanceId) const;

    QString lastPlayedInstanceId() const { return m_lastPlayedInstanceId; }
    void recordLaunchedInstance(const QString& instanceId);

    int runningCount() const { return m_runningCount; }
    QStringList groups() const;
    int count() const { return rowCount(); }

   signals:
    void searchQueryChanged();
    void selectedGroupChanged();
    void sortModeChanged();
    void favoritesSettingsChanged();
    void favoritesOnlyChanged();
    void favoritesChanged();
    void lastPlayedChanged();
    void runningCountChanged();
    void groupsChanged();
    void countChanged();

   protected:
    bool filterAcceptsRow(int sourceRow, const QModelIndex& sourceParent) const override;
    bool lessThan(const QModelIndex& sourceLeft, const QModelIndex& sourceRight) const override;

   private:
    void loadPreferences();
    void persistFavorites();
    void refreshDerivedState();

    InstanceList* m_instances = nullptr;
    SettingsObject* m_settings = nullptr;
    QString m_searchQuery;
    QString m_selectedGroup;
    QString m_sortMode = QStringLiteral("lastPlayed");
    bool m_pinFavoritesFirst = true;
    bool m_showFavoritesFilterToggle = true;
    bool m_favoritesOnly = false;
    QSet<QString> m_favoriteIds;
    QString m_lastPlayedInstanceId;
    QString m_recordedLastLaunchId;
    int m_runningCount = 0;
    quint64 m_iconRevision = 1;
};

}  // namespace Arin::Qml
