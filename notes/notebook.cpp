#include "notebook.h"
#include <QFile>
#include <QSaveFile>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QSet>

int Notebook::rowCount(const QModelIndex &parent) const
{
    return parent.isValid() ? 0 : notes.size();
}

QVariant Notebook::data(const QModelIndex &index, int role) const
{
    if (!index.isValid() || index.model() != this || index.row() >= notes.size())
        return {};
    const auto &note = notes[index.row()];
    switch (role)
    {
    case Qt::DisplayRole:
        return note.title;
    case Tags:
        return note.tags;
    case Text:
        return note.text;
    case Updated:
        return note.updated;
    case Search:
        return note.title + '\n' + note.tags + '\n' + note.text;
    default:
        return {};
    }
}

void Notebook::prepend(Note note)
{
    beginInsertRows({}, 0, 0);
    notes.prepend(note);
    endInsertRows();
}

void Notebook::update(int row, QString title, QString tags, QString text)
{
    if (row < 0 || row >= notes.size())
        return;
    notes[row] = {title, tags, text, QDateTime::currentDateTime()};
    emit dataChanged(index(row), index(row));
}

bool Notebook::removeRows(int row, int count, const QModelIndex &parent)
{
    if (parent.isValid() || row < 0 || count < 1 || count > notes.size() - row)
        return false;
    beginRemoveRows({}, row, row + count - 1);
    notes.remove(row, count);
    endRemoveRows();
    return true;
}

bool Notebook::save(const QString &path, QString &error) const
{
    QJsonArray array;
    for (const auto &note : notes)
        array.append(QJsonObject{{"title", note.title},
                                 {"tags", note.tags},
                                 {"text", note.text},
                                 {"updated", note.updated.toUTC().toString(Qt::ISODateWithMs)}});
    auto bytes = QJsonDocument(QJsonObject{{"version", 1}, {"notes", array}}).toJson();
    QSaveFile out(path);
    if (!out.open(QIODevice::WriteOnly) || out.write(bytes) != bytes.size() || !out.commit())
    {
        error = out.errorString();
        return false;
    }
    return true;
}

int Notebook::importFile(const QString &path, QString &error)
{
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly))
    {
        error = file.errorString();
        return -1;
    }
    auto object = QJsonDocument::fromJson(file.readAll()).object();
    if (object.value("version").toInt() != 1 || !object.value("notes").isArray())
    {
        error = "无法识别笔记库格式，请选择本程序导出的 JSON。";
        return -1;
    }
    // 先完成校验，再合并。相同标题但内容不同的笔记保留两份。
    auto identity = [](const Note &n) {
        return QJsonDocument(
                   QJsonArray{n.title, n.tags, n.text, n.updated.toUTC().toString(Qt::ISODateWithMs)})
            .toJson(QJsonDocument::Compact);
    };
    QSet<QByteArray> known;
    for (const auto &note : notes)
        known.insert(identity(note));
    QList<Note> additions;
    const auto array = object.value("notes").toArray();
    for (auto value : array)
    {
        auto item = value.toObject();
        auto when = QDateTime::fromString(item.value("updated").toString(), Qt::ISODateWithMs);
        if (!item.value("title").isString() || !item.value("tags").isString() ||
            !item.value("text").isString() || !when.isValid())
        {
            error = "笔记字段缺失或时间无效，已取消整批导入。";
            return -1;
        }
        Note n{item.value("title").toString(), item.value("tags").toString(),
               item.value("text").toString(), when.toLocalTime()};
        auto key = identity(n);
        if (!known.contains(key))
        {
            additions.append(n);
            known.insert(key);
        }
    }
    if (!additions.isEmpty())
    {
        beginInsertRows({}, notes.size(), notes.size() + additions.size() - 1);
        notes.append(additions);
        endInsertRows();
    }
    return additions.size();
}
