#include "forecast.h"
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QSettings>
#include <QUrlQuery>

static const QList<City> cities{
    {"北京", "39.90", "116.40"}, {"上海", "31.23", "121.47"}, {"广州", "23.13", "113.26"},
    {"成都", "30.57", "104.07"}, {"杭州", "30.27", "120.15"}, {"深圳", "22.54", "114.06"},
    {"武汉", "30.59", "114.31"}, {"西安", "34.27", "108.94"}, {"南京", "32.06", "118.80"},
    {"重庆", "29.56", "106.55"}, {"长沙", "28.23", "112.94"}, {"哈尔滨", "45.80", "126.53"}};

Forecast::Forecast(QObject *parent) : QAbstractListModel(parent)
{
    const auto stored = QSettings().value("favorites").toStringList();
    favorites = QSet<QString>(stored.cbegin(), stored.cend());
    readings.resize(cities.size());
}

int Forecast::rowCount(const QModelIndex &parent) const
{
    return parent.isValid() ? 0 : cities.size();
}
QVariant Forecast::data(const QModelIndex &index, int role) const
{
    if (!index.isValid() || index.model() != this || index.row() >= rowCount())
        return {};
    const auto &name = cities[index.row()].name;
    const auto &reading = readings[index.row()];
    if (role == Qt::DisplayRole)
        return name;
    if (role == Favorite)
        return favorites.contains(name);
    if (!reading.time.isValid())
        return {};
    switch (role)
    {
    case Temperature:
        return reading.temperature;
    case Humidity:
        return reading.humidity;
    case Wind:
        return reading.wind;
    case Code:
        return reading.code;
    case Time:
        return reading.time;
    default:
        return {};
    }
}

bool Forecast::setData(const QModelIndex &index, const QVariant &value, int role)
{
    if (role != Favorite || !index.isValid() || index.model() != this)
        return false;
    const auto name = index.data().toString();
    if (value.toBool())
        favorites.insert(name);
    else
        favorites.remove(name);
    QSettings().setValue("favorites", favorites.values());
    emit dataChanged(index, index, {Favorite});
    return true;
}

QUrl Forecast::url()
{
    QStringList latitudes, longitudes;
    for (const City &city : cities)
    {
        latitudes << city.latitude;
        longitudes << city.longitude;
    }
    QUrlQuery query;
    query.addQueryItem("latitude", latitudes.join(','));
    query.addQueryItem("longitude", longitudes.join(','));
    query.addQueryItem("current", "temperature_2m,relative_humidity_2m,wind_speed_10m,weather_code");
    query.addQueryItem("timezone", "Asia/Shanghai");
    QUrl url("https://api.open-meteo.com/v1/forecast");
    url.setQuery(query);
    return url;
}

// 按 location_id 对应城市。只有所有城市都合法才整批替换，避免半份响应污染缓存。
bool Forecast::apply(const QByteArray &bytes)
{
    const auto array = QJsonDocument::fromJson(bytes).array();
    if (array.size() != cities.size())
        return false;
    QList<Reading> next(cities.size());
    for (int i = 0; i < array.size(); ++i)
    {
        auto item = array[i].toObject();
        const int id = item.contains("location_id") ? item.value("location_id").toInt(-1) : i;
        if (id < 0 || id >= cities.size() || next[id].time.isValid())
            return false;
        auto current = item.value("current").toObject();
        Reading reading;
        reading.time = QDateTime::fromString(current.value("time").toString(), Qt::ISODate);
        reading.temperature = current.value("temperature_2m").toDouble(-999);
        reading.wind = current.value("wind_speed_10m").toDouble(-1);
        reading.humidity = current.value("relative_humidity_2m").toInt(-1);
        reading.code = current.value("weather_code").toInt(-1);
        if (!reading.time.isValid() || reading.temperature < -100 || reading.temperature > 80 ||
            reading.wind < 0 || reading.humidity < 0 || reading.humidity > 100 || reading.code < 0 ||
            reading.code > 99)
            return false;
        next[id] = reading;
    }
    readings.swap(next);
    emit dataChanged(index(0), index(rowCount() - 1));
    return true;
}

void Forecast::clearReadings()
{
    readings.fill(Reading{});
    emit dataChanged(index(0), index(rowCount() - 1));
}

QString Forecast::description(int code)
{
    if (code == 0)
        return "晴";
    if (code <= 2)
        return "少云";
    if (code == 3)
        return "阴";
    if (code <= 48)
        return "雾";
    if (code < 60)
        return "毛毛雨";
    if (code < 70)
        return "雨";
    if (code < 80 || code == 85 || code == 86)
        return "雪";
    if (code < 90)
        return "阵雨";
    return "雷雨";
}

void CityFilter::onlyFavorites(bool enabled)
{
    onlyStars = enabled;
    invalidate();
}
bool CityFilter::filterAcceptsRow(int row, const QModelIndex &parent) const
{
    auto index = sourceModel()->index(row, 0, parent);
    return (!onlyStars || index.data(Forecast::Favorite).toBool()) &&
           QSortFilterProxyModel::filterAcceptsRow(row, parent);
}
