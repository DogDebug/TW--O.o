#include "weather/dashboard.h"
#include <QtTest>
#include <QLabel>
#include <QPushButton>
#include <QListView>
#include <QTcpServer>
#include <QTcpSocket>

class WeatherTest : public QObject
{
    Q_OBJECT
    QTemporaryDir temp;
    QByteArray sample;
  private slots:
    void initTestCase()
    {
        QVERIFY(temp.isValid());
        qApp->setOrganizationName("QtPracticeTests");
        qApp->setApplicationName("Weather" + QFileInfo(temp.path()).fileName());
        QStandardPaths::setTestModeEnabled(true);
        QSettings::setDefaultFormat(QSettings::IniFormat);
        QSettings::setPath(QSettings::IniFormat, QSettings::UserScope, temp.path());
        QFile file(":/weather/demo.json");
        QVERIFY(file.open(QIODevice::ReadOnly));
        sample = file.readAll();
    }
    void parseAndFilter()
    {
        Forecast model;
        QAbstractItemModelTester tester(&model, QAbstractItemModelTester::FailureReportingMode::QtTest);
        QVERIFY(model.apply(sample));
        QVERIFY(!model.apply("{}"));
        QVERIFY(!model.apply(QByteArray(sample).replace("temperature_2m", "bad")));
        QCOMPARE(model.index(0).data(Forecast::Temperature).toInt(), 5);
        CityFilter proxy(this);
        proxy.setSourceModel(&model);
        proxy.setFilterFixedString("上海");
        QCOMPARE(proxy.rowCount(), 1);
        QVERIFY(proxy.setData(proxy.index(0, 0), true, Forecast::Favorite));
        proxy.setFilterFixedString("");
        proxy.onlyFavorites(true);
        QCOMPARE(proxy.rowCount(), 1);
        QCOMPARE(proxy.index(0, 0).data().toString(), QString("上海"));
        Forecast reopened;
        QVERIFY(reopened.index(1).data(Forecast::Favorite).toBool());
        proxy.setData(proxy.index(0, 0), false, Forecast::Favorite);
        QCOMPARE(proxy.rowCount(), 0);
    }
    void onlineAndCache()
    {
        QTcpServer server;
        QVERIFY(server.listen(QHostAddress::LocalHost));
        const QUrl local(QString("http://127.0.0.1:%1/").arg(server.serverPort()));
        connect(&server, &QTcpServer::newConnection, this, [&] {
            auto socket = server.nextPendingConnection();
            connect(socket, &QTcpSocket::readyRead, socket, [this, socket] {
                socket->readAll();
                socket->write("HTTP/1.1 200 OK\r\nContent-Length: " + QByteArray::number(sample.size()) +
                              "\r\nConnection: close\r\n\r\n" + sample);
                socket->disconnectFromHost();
            });
        });
        Dashboard window(local);
        auto button = window.findChild<QPushButton *>("reload");
        QVERIFY(!button->isEnabled());
        QTRY_VERIFY(button->isEnabled());
        QVERIFY(window.findChild<QLabel *>("status")->text().contains("在线"));
        server.close();
        Dashboard restarted(local);
        QTRY_VERIFY(restarted.findChild<QPushButton *>("reload")->isEnabled());
        QVERIFY(restarted.findChild<QLabel *>("status")->text().contains("缓存"));
        auto demo = restarted.findChild<QPushButton *>("demo");
        demo->click();
        demo->click();
        demo->click();
        QTest::qWait(80);
        QVERIFY(restarted.findChild<QLabel *>("status")->text().contains("模拟"));
    }
    void preview()
    {
        QSettings().setValue("demo", true);
        Dashboard window;
        window.show();
        auto model = window.findChild<Forecast *>();
        model->setData(model->index(0), true, Forecast::Favorite);
        model->setData(model->index(4), true, Forecast::Favorite);
        QTest::qWait(150);
        if (qEnvironmentVariableIsSet("SNAPSHOTS"))
            QVERIFY(window.grab().save("weather.png"));
    }
    void live()
    {
        if (!qEnvironmentVariableIsSet("WEATHER_LIVE"))
            QSKIP("可选在线测试");
        QSettings().setValue("demo", false);
        Dashboard window;
        QTRY_VERIFY_WITH_TIMEOUT(window.findChild<QPushButton *>("reload")->isEnabled(), 18000);
        auto result = window.findChild<QLabel *>("status")->text();
        QVERIFY2(result.startsWith("在线"), qPrintable(result));
    }
};
QTEST_MAIN(WeatherTest)
#include "WeatherTest.moc"
