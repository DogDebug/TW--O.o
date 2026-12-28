# 晴窗 · 城市天气

![晴窗演示模式](../docs/weather.png)

运行目标为 `Skyline`。打开应用时读取上次模式。在线模式立即获取 12 个预设城市的天气，此后每 15 分钟刷新一次。天气来自 [Open-Meteo](https://open-meteo.com/)，城市坐标固定，程序不获取设备位置。

## 课堂演示

1. 单击一张城市卡片，点「只看收藏」，再输入城市名，观察两个条件的交集。重新启动，收藏仍在。
2. 点击「刷新天气」，请求期间按钮暂时禁用。观察右上角的状态和北京时间。蓝色、绿色和橙色温度条分别对应低于 5°C、5 至不足 18°C、18°C 及以上，条长按 −20 至 40°C 截断显示。
3. 成功联网一次后断网刷新，检查状态栏是否提示缓存时间。没有缓存时显示「暂无数据」。点击「离线演示」可以使用随程序打包的模拟数据，不写入真实缓存。

## 代码导读

- `forecast.cpp` 中的 `Forecast` 继承 `QAbstractListModel`，每一行对应一个城市。城市集合固定，刷新只改角色数据并发出 `dataChanged`。收藏操作经代理模型写回源模型，`QSettings` 记录城市名。
- `CityFilter` 综合城市名和收藏状态过滤。`WeatherTile` 在 `QListView` 中用 `QPainter` 绘制天气图标、星标和温度条。
- `Dashboard::refresh` 通过 `QNetworkAccessManager` 异步请求。回复在 `finished` 后调用 `deleteLater`，超时或切换演示时取消请求，过期回复不会覆盖新界面。
- `Forecast::apply` 先验证整批 JSON，再更新模型。成功后用 `QSaveFile` 写入应用数据目录的 `weather.json`，避免错误响应破坏已有数据。

本地测试用回环地址模拟网络，不需要外部服务。运行 `WEATHER_LIVE=1 ./build/WeatherTest -platform offscreen` 可额外检查真实接口。
