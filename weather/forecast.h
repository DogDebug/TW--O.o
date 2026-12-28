#pragma once
#include <QAbstractListModel>
#include <QDateTime>
#include <QSortFilterProxyModel>
#include <QUrl>
#include <QSet>

struct City
{
    QString name, latitude, longitude;
};
struct Reading
{
    QDateTime time;
    double temperature = 0, wind = 0;
    int humidity = 0, code = 0;
};

class Forecast : public QAbstractListModel
{
    Q_OBJECT
  public:
    enum Role
    {
        Temperature = Qt::UserRole + 1,
        Humidity,
        Wind,
        Code,
        Time,
        Favorite
    };
    explicit Forecast(QObject *parent = nullptr);
    int rowCount(const QModelIndex &parent = {}) const override;
    QVariant data(const QModelIndex &index, int role) const override;
    bool setData(const QModelIndex &index, const QVariant &value, int role) override;
    bool apply(const QByteArray &bytes);
    void clearReadings();
    static QUrl url();
    static QString description(int code);

  private:
    QList<Reading> readings;
    QSet<QString> favorites;
};

class CityFilter : public QSortFilterProxyModel
{
  public:
    explicit CityFilter(QObject *parent) : QSortFilterProxyModel(parent) {}
    void onlyFavorites(bool enabled);

  protected:
    bool filterAcceptsRow(int row, const QModelIndex &parent) const override;

  private:
    bool onlyStars = false;
};
