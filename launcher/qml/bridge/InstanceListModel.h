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

#include <QSortFilterProxyModel>
#include <QStringList>

class IconList;
class InstanceList;

namespace Arin::Qml {

class InstanceListModel : public QSortFilterProxyModel {
    Q_OBJECT
    Q_PROPERTY(QString searchQuery READ searchQuery WRITE setSearchQuery NOTIFY searchQueryChanged)
    Q_PROPERTY(QString selectedGroup READ selectedGroup WRITE setSelectedGroup NOTIFY selectedGroupChanged)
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
        IsManagedPackRole
    };

    explicit InstanceListModel(InstanceList* instances, IconList* icons = nullptr, QObject* parent = nullptr);

    QHash<int, QByteArray> roleNames() const override;
    QVariant data(const QModelIndex& index, int role = Qt::DisplayRole) const override;

    QString searchQuery() const { return m_searchQuery; }
    void setSearchQuery(const QString& query);

    QString selectedGroup() const { return m_selectedGroup; }
    void setSelectedGroup(const QString& group);

    QStringList groups() const;
    int count() const { return rowCount(); }

   signals:
    void searchQueryChanged();
    void selectedGroupChanged();
    void groupsChanged();
    void countChanged();

   protected:
    bool filterAcceptsRow(int sourceRow, const QModelIndex& sourceParent) const override;
    bool lessThan(const QModelIndex& sourceLeft, const QModelIndex& sourceRight) const override;

   private:
    InstanceList* m_instances = nullptr;
    QString m_searchQuery;
    QString m_selectedGroup;
    quint64 m_iconRevision = 1;
};

}  // namespace Arin::Qml
