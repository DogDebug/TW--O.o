#pragma once
#include <QAbstractTableModel>
#include <QFileInfo>

class Results : public QAbstractTableModel {
public:
    using QAbstractTableModel::QAbstractTableModel;

    int rowCount(const QModelIndex &parent = {}) const override
    {
        return parent.isValid() ? 0 : paths.size();
    }
    int columnCount(const QModelIndex &parent = {}) const override
    {
        return parent.isValid() ? 0 : 2;
    }
    QVariant headerData(int column, Qt::Orientation orientation, int role) const override
    {
        if (orientation == Qt::Horizontal && role == Qt::DisplayRole)
            return column == 0 ? "文件名" : "所在目录";
        return {};
    }
    QVariant data(const QModelIndex &index, int role) const override
    {
        if (!index.isValid() || index.row() >= paths.size()) return {};
        QFileInfo file(paths.at(index.row()));
        if (role == Qt::ToolTipRole) return file.filePath();
        if (role == Qt::DisplayRole) return index.column() == 0 ? file.fileName() : file.path();
        return {};
    }
    void append(const QStringList &batch)
    {
        if (batch.isEmpty()) return;
        beginInsertRows({}, rowCount(), rowCount() + batch.size() - 1);
        paths.append(batch);
        endInsertRows();
    }
    void clear()
    {
        beginResetModel();
        paths.clear();
        endResetModel();
    }
private:
    QStringList paths;
};
