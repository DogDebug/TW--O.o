#include "dashboard.h"
#include <QtWidgets>
#include <QNetworkReply>

namespace
{
void drawSky(QPainter &p, int code)
{
    p.setPen(Qt::NoPen);
    if (code <= 2)
    {
        p.setBrush(QColor("#ffbd39"));
        p.drawEllipse(QPointF(0, 0), 14, 14);
        p.setPen(QPen(QColor("#ffaf18"), 2.8, Qt::SolidLine, Qt::RoundCap));
        for (int i = 0; i < 8; ++i)
        {
            p.drawLine(0, -20, 0, -23);
            p.rotate(45);
        }
        if (code == 0)
            return;
        p.translate(7, 9);
        p.scale(0.8, 0.8);
    }
    p.setPen(Qt::NoPen);
    p.setBrush(code == 3 ? QColor("#94a6be") : QColor("#739dda"));
    p.drawRoundedRect(QRectF(-22, -6, 44, 16), 8, 8);
    p.drawEllipse(QPoint(-6, -5), 12, 12);
    p.drawEllipse(QPoint(7, -2), 10, 10);
    if (code <= 3)
        return;
    p.setPen(QPen(QColor("#3672cd"), 3, Qt::SolidLine, Qt::RoundCap));
    if (code <= 48)
    {
        p.drawLine(-16, 15, 12, 15);
        p.drawLine(-10, 21, 16, 21);
    }
    else if (code >= 95)
    {
        p.setPen(Qt::NoPen);
        p.setBrush(QColor("#ffa800"));
        p.drawPolygon(QPolygonF{{1, 3}, {-7, 16}, {0, 16}, {-3, 26}, {11, 11}, {4, 11}, {8, 3}});
    }
    else
    {
        for (int x : {-11, 0, 11})
        {
            if (Forecast::description(code) == "雪")
                p.drawPoint(x, 18);
            else
                p.drawLine(x, 15, x - 3, 21);
        }
    }
}

class Cities : public QListView
{
  public:
    explicit Cities(QWidget *parent) : QListView(parent)
    {
        setViewMode(IconMode);
        setMovement(Static);
        setResizeMode(Adjust);
        setSelectionMode(NoSelection);
        setUniformItemSizes(true);
        setVerticalScrollMode(ScrollPerPixel);
        setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
        setFrameShape(QFrame::NoFrame);
        setCursor(Qt::PointingHandCursor);
        setMouseTracking(true);
    }

  protected:
    void resizeEvent(QResizeEvent *event) override
    {
        QListView::resizeEvent(event);
        int width = this->width() - style()->pixelMetric(QStyle::PM_ScrollBarExtent) - 6;
        setGridSize({width / qBound(1, width / 230, 4), 184});
    }
};

class WeatherTile : public QStyledItemDelegate
{
  public:
    using QStyledItemDelegate::QStyledItemDelegate;
    QSize sizeHint(const QStyleOptionViewItem &opt, const QModelIndex &) const override
    {
        auto view = qobject_cast<const QListView *>(opt.widget);
        return view && view->gridSize().isValid() ? view->gridSize() : QSize(230, 184);
    }
    void paint(QPainter *p, const QStyleOptionViewItem &opt, const QModelIndex &index) const override
    {
        p->save();
        p->setRenderHint(QPainter::Antialiasing);
        p->translate(opt.rect.topLeft() + QPoint(6, 6));
        int w = opt.rect.width() - 12;
        bool star = index.data(Forecast::Favorite).toBool();
        p->setBrush(Qt::white);
        p->setPen(QPen(QColor(opt.state & QStyle::State_MouseOver ? "#5386d9" : "#d9e4ed")));
        p->drawRoundedRect(QRect(1, 1, w - 2, 170), 15, 15);
        auto label = [&](int x, int y, int size, QString text, QColor color, bool bold = false) {
            QFont font = opt.font;
            font.setPixelSize(size);
            font.setBold(bold);
            p->setFont(font);
            p->setPen(color);
            p->drawText(x, y, text);
        };
        const QColor dark("#173350"), dim("#526d85");
        label(18, 32, 18, index.data().toString(), dark, true);
        label(w - 40, 34, 25, star ? "★" : "☆", star ? QColor("#ee9804") : QColor("#8597ac"));
        if (!index.data(Forecast::Time).isValid())
        {
            label(18, 95, 16, "暂无数据", dim);
        }
        else
        {
            const auto t = index.data(Forecast::Temperature).toDouble();
            int code = index.data(Forecast::Code).toInt();
            label(18, 83, 33, QString::number(qRound(t)) + "°", dark, true);
            label(18, 107, 14, Forecast::description(code), dim);
            p->save();
            p->translate(w - 52, 79);
            drawSky(*p, code);
            p->restore();
            p->setPen(Qt::NoPen);
            p->setBrush(QColor("#e8eff6"));
            p->drawRoundedRect(QRectF(18, 119, w - 36, 5), 2.5, 2.5);
            p->setBrush(QColor(t < 5 ? "#5999ff" : t < 18 ? "#27b5a0" : "#f5aa3a"));
            p->drawRoundedRect(QRectF(18, 119, (w - 36) * qBound(0.04, (t + 20) / 60, 1.0), 5), 2.5,
                               2.5);
            label(18, 151, 13, QString("湿度 %1%").arg(index.data(Forecast::Humidity).toInt()), dim);
            label(w - 116, 151, 13,
                  QString("风速 %1 km/h").arg(qRound(index.data(Forecast::Wind).toDouble())), dim);
        }
        p->restore();
    }
};
} // namespace

Dashboard::Dashboard(QUrl endpoint) : model(new Forecast(this)), endpoint(endpoint)
{
    setWindowTitle("晴窗 · 城市天气");
    resize(1060, 748);
    setMinimumSize(710, 490);
    setStyleSheet(R"(
        QWidget {background:#f2f6fa;color:#183451;font-size:14px;}
        #heading {font-size:26px;font-weight:bold;}
        #status, #help, #credit {color:#526b82;font-size:13px;}
        QPushButton,QLineEdit {background:white;border:1px solid #d3dfeb;border-radius:9px;padding:9px 15px;}
        QPushButton:hover,QLineEdit:focus {border-color:#417cca;}
        QPushButton:checked {background:#deeafa;color:#144fa1;border-color:#accbea;}
        #reload {background:#225ebe;color:white;font-weight:bold;border:none;padding:10px 23px;}
        #reload:disabled {background:#7b97bd;}
        QListView {border:none;}
    )");
    auto layout = new QVBoxLayout(this);
    layout->setContentsMargins(24, 20, 24, 16);
    layout->setSpacing(10);
    auto header = new QHBoxLayout;
    auto title = new QLabel("晴窗   /   城市天气");
    title->setObjectName("heading");
    header->addWidget(title);
    header->addStretch();
    demo = new QPushButton("离线演示");
    demo->setCheckable(true);
    demo->setObjectName("demo");
    reload = new QPushButton("刷新天气");
    reload->setObjectName("reload");
    header->addWidget(demo);
    header->addWidget(reload);
    layout->addLayout(header);
    auto tools = new QHBoxLayout;
    auto search = new QLineEdit;
    search->setPlaceholderText("搜索城市");
    search->setClearButtonEnabled(true);
    search->setMaximumWidth(215);
    auto favorites = new QPushButton("★  只看收藏");
    favorites->setCheckable(true);
    status = new QLabel;
    status->setObjectName("status");
    tools->addWidget(search);
    tools->addWidget(favorites);
    tools->addStretch();
    tools->addWidget(status);
    layout->addLayout(tools);
    auto proxy = new CityFilter(this);
    proxy->setSourceModel(model);
    auto list = new Cities(this);
    list->setModel(proxy);
    list->setItemDelegate(new WeatherTile(list));
    auto empty = new QLabel("没有匹配的城市，请调整搜索或收藏筛选。");
    empty->setAlignment(Qt::AlignCenter);
    auto pages = new QStackedWidget;
    pages->addWidget(list);
    pages->addWidget(empty);
    layout->addWidget(pages, 1);
    auto updatePage = [pages, proxy] { pages->setCurrentIndex(proxy->rowCount() ? 0 : 1); };
    connect(proxy, &QAbstractItemModel::rowsRemoved, this, updatePage);
    connect(proxy, &QAbstractItemModel::rowsInserted, this, updatePage);
    connect(proxy, &QAbstractItemModel::modelReset, this, updatePage);
    connect(search, &QLineEdit::textChanged, proxy, &CityFilter::setFilterFixedString);
    connect(favorites, &QPushButton::toggled, proxy, &CityFilter::onlyFavorites);
    auto toggle = [proxy](const QModelIndex &idx) {
        if (idx.isValid())
            proxy->setData(idx, !idx.data(Forecast::Favorite).toBool(), Forecast::Favorite);
    };
    connect(list, &QListView::clicked, this, toggle);
    auto shortcut = new QShortcut(Qt::Key_Space, list);
    connect(shortcut, &QShortcut::activated, this, [list, toggle] { toggle(list->currentIndex()); });
    auto footer = new QHBoxLayout;
    auto help =
        new QLabel("点击卡片切换收藏    ·    温度 °C    ·    北京时间    ·    在线每 15 分钟刷新");
    help->setObjectName("help");
    auto credit =
        new QLabel("<a style='color:#3267aa' href='https://open-meteo.com/'>数据源 Open-Meteo</a>");
    credit->setOpenExternalLinks(true);
    credit->setObjectName("credit");
    footer->addWidget(help);
    footer->addStretch();
    footer->addWidget(credit);
    layout->addLayout(footer);

    auto dir = QStandardPaths::writableLocation(QStandardPaths::AppLocalDataLocation);
    QDir().mkpath(dir);
    cache = dir + "/weather.json";
    connect(reload, &QPushButton::clicked, this, &Dashboard::refresh);
    connect(&interval, &QTimer::timeout, this, &Dashboard::refresh);
    interval.setInterval(15 * 60 * 1000);
    connect(demo, &QPushButton::toggled, this, [this](bool checked) {
        QSettings().setValue("demo", checked);
        if (checked)
        {
            interval.stop();
            if (active)
            {
                auto old = active;
                active = nullptr;
                old->abort();
            }
            reload->setText("刷新天气");
            reload->setEnabled(true);
            demo->setText("返回在线");
        }
        else
        {
            demo->setText("离线演示");
            loadCache();
            interval.start();
        }
        refresh();
    });
    if (QSettings().value("demo", false).toBool())
        demo->setChecked(true);
    else
    {
        loadCache();
        interval.start();
        refresh();
    }
}

void Dashboard::loadCache()
{
    QFile file(cache);
    if (!file.open(QIODevice::ReadOnly) || !model->apply(file.readAll()))
        model->clearReadings();
}

void Dashboard::showError(const QString &reason)
{
    auto time = model->index(0).data(Forecast::Time).toDateTime();
    status->setText(
        reason + (time.isValid() ? "  ·  缓存 " + time.toString("MM-dd HH:mm") : "  ·  可切换离线演示"));
}

void Dashboard::refresh()
{
    if (active)
        return;
    if (demo->isChecked())
    {
        QFile file(":/weather/demo.json");
        if (file.open(QIODevice::ReadOnly) && model->apply(file.readAll()))
            status->setText("离线演示  ·  模拟数据");
        else
            status->setText("演示数据不可用");
        return;
    }
    reload->setEnabled(false);
    reload->setText("更新中…");
    status->setText(model->index(0).data(Forecast::Time).isValid() ? "正在更新  ·  显示上次数据"
                                                                   : "正在获取城市天气…");
    QNetworkRequest request(endpoint);
    request.setTransferTimeout(12000);
    auto reply = network.get(request);
    active = reply;
    QTimer::singleShot(16000, reply, [reply] {
        if (reply->isRunning())
            reply->abort();
    });
    connect(reply, &QNetworkReply::finished, this, [this, reply] {
        reply->deleteLater();
        if (active != reply)
            return; // 已切换到离线演示
        active = nullptr;
        reload->setEnabled(true);
        reload->setText("刷新天气");
        if (reply->error() != QNetworkReply::NoError)
        {
            showError("网络请求失败");
            return;
        }
        auto bytes = reply->readAll();
        if (!model->apply(bytes))
        {
            showError("数据格式异常");
            return;
        }
        QSaveFile out(cache);
        bool saved = out.open(QIODevice::WriteOnly) && out.write(bytes) == bytes.size() && out.commit();
        status->setText(
            QString("在线  ·  %1%2")
                .arg(model->index(0).data(Forecast::Time).toDateTime().toString("MM-dd HH:mm"),
                     saved ? "" : "  ·  缓存写入失败"));
    });
}
