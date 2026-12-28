#pragma once
#include <QAbstractListModel>
#include <QDateTime>

struct Note
{
    QString title, tags, text;
    QDateTime updated;
};

class Notebook : public QAbstractListModel
{
    Q_OBJECT
  public:
    enum Role
    {
        Tags = Qt::UserRole + 1,
        Text,
        Updated,
        Search
    };
    explicit Notebook(QObject *parent = nullptr) : QAbstractListModel(parent) {}
    int rowCount(const QModelIndex &parent = {}) const override;
    QVariant data(const QModelIndex &index, int role) const override;
    void prepend(Note note);
    void update(int row, QString title, QString tags, QString text);
    bool removeRows(int row, int count, const QModelIndex &parent = {}) override;
    bool save(const QString &path, QString &error) const;
    int importFile(const QString &path, QString &error);

  private:
    QList<Note> notes;
};
