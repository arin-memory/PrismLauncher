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
#include <QSortFilterProxyModel>
#include <QStringList>

class SettingsObject;

namespace Arin::Qml {

class InstanceListModel;

class InstanceGridModel : public QAbstractListModel {
    Q_OBJECT
    Q_PROPERTY(bool folderGroupingEnabled READ folderGroupingEnabled WRITE setFolderGroupingEnabled NOTIFY folderGroupingEnabledChanged)
    Q_PROPERTY(int count READ count NOTIFY countChanged)

   public:
    enum Roles {
        ItemTypeRole = Qt::UserRole + 200,  // "instance" or "folder"
        InstanceIdRole,
        NameRole,
        GroupRole,
        IconUrlRole,
        SummaryRole,
        IsRunningRole,
        HasCrashedRole,
        IsFavoriteRole,
        FolderCountRole,
        FolderPreviewIconsRole,
        FolderHasRunningRole,
        FolderHasFavoriteRole
    };

    explicit InstanceGridModel(InstanceListModel* sourceModel, SettingsObject* settings = nullptr, QObject* parent = nullptr);

    int rowCount(const QModelIndex& parent = QModelIndex()) const override;
    QVariant data(const QModelIndex& index, int role = Qt::DisplayRole) const override;
    QHash<int, QByteArray> roleNames() const override;

    bool folderGroupingEnabled() const { return m_folderGroupingEnabled; }
    void setFolderGroupingEnabled(bool enabled);

    int count() const { return static_cast<int>(m_items.size()); }

   signals:
    void folderGroupingEnabledChanged();
    void countChanged();

   private:
    struct GridEntry {
        bool isFolder = false;
        QString instanceId;
        QString name;
        QString group;
        QString iconUrl;
        QString summary;
        bool isRunning = false;
        bool hasCrashed = false;
        bool isFavorite = false;
        int folderCount = 0;
        QStringList previewIcons;
        bool folderHasRunning = false;
        bool folderHasFavorite = false;
    };

    void rebuild();

    InstanceListModel* m_source = nullptr;
    SettingsObject* m_settings = nullptr;
    bool m_folderGroupingEnabled = true;
    QList<GridEntry> m_items;
};

class FolderInstancesProxy : public QSortFilterProxyModel {
    Q_OBJECT
    Q_PROPERTY(QString groupName READ groupName WRITE setGroupName NOTIFY groupNameChanged)
    Q_PROPERTY(int count READ count NOTIFY countChanged)

   public:
    explicit FolderInstancesProxy(InstanceListModel* sourceModel, QObject* parent = nullptr);

    QString groupName() const { return m_groupName; }
    void setGroupName(const QString& group);
    int count() const { return rowCount(); }

   signals:
    void groupNameChanged();
    void countChanged();

   protected:
    bool filterAcceptsRow(int sourceRow, const QModelIndex& sourceParent) const override;

   private:
    InstanceListModel* m_source = nullptr;
    QString m_groupName;
};

}  // namespace Arin::Qml
