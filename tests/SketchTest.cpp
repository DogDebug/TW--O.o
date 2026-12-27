#include "sketch/canvas.h"
#include "sketch/window.h"
#include <QtTest>
#include <QTemporaryDir>

class SketchTest : public QObject {
    Q_OBJECT
private slots:
    void drawing()
    {
        Canvas c;
        c.resize(640,480);
        c.show();
        const auto blank = c.image();
        QTest::mouseClick(&c, Qt::LeftButton, {}, {8,8});
        QVERIFY(!c.modified());
        auto mid = c.paper().center();
        QTest::mousePress(&c,Qt::LeftButton,{},mid-QPoint(60,0));
        QTest::mouseMove(&c,mid);
        QTest::mouseRelease(&c,Qt::LeftButton,{},mid+QPoint(60,0));
        const auto line = c.image();
        QCOMPARE(line.pixelColor(600,450), QColor("#2355da"));
        c.resize(800,350);
        QCOMPARE(c.image(), line);
        c.undo();
        QCOMPARE(c.image(), blank);
        QVERIFY(!c.modified());
        c.redo();
        QCOMPARE(c.image(), line);
        c.clear();
        QCOMPARE(c.image(), blank);
        c.undo();
        QCOMPARE(c.image(), line);
        c.setEraser(true);
        c.setWidth(60);
        QTest::mouseClick(&c,Qt::LeftButton,{},c.paper().center());
        QCOMPARE(c.image().pixelColor(600,450), QColor(Qt::white));
        const auto erased = c.image();
        c.redo();
        QCOMPARE(c.image(), erased);
    }
    void files()
    {
        QTemporaryDir dir;
        const auto path = dir.filePath("画布.png");
        Canvas c;
        QTest::mouseClick(&c, Qt::LeftButton, {}, c.paper().center());
        QVERIFY(c.modified());
        const auto dot = c.image();
        QVERIFY(!c.save(dir.path()));
        QVERIFY(c.save(path));
        QVERIFY(!c.modified());
        c.clear();
        QVERIFY(c.modified());
        QVERIFY(c.load(path));
        QCOMPARE(c.image(), dot);
        QVERIFY(!c.load(dir.filePath("missing.png")));
        c.undo();
        QCOMPARE(c.image(), dot);
    }
    void preview()
    {
        Window w;
        w.show();
        QTest::qWait(40);
        auto c = w.findChild<Canvas *>();
        QVERIFY(c);
        auto r = c->paper();
        auto draw = [c,r](int color, int width, QList<QPoint> points){
            c->setInk(QColor::fromRgb(color));
            c->setWidth(width);
            auto map = [r](QPoint pt){ return r.topLeft()+QPoint(pt.x()*r.width()/1200,pt.y()*r.height()/900); };
            QTest::mousePress(c, Qt::LeftButton, {}, map(points.first()));
            for (auto pt : points) QTest::mouseMove(c, map(pt));
            QTest::mouseRelease(c, Qt::LeftButton, {}, map(points.last()));
        };
        draw(0xf6bc35,148,{{780,284}});
        draw(0x2355da,20,{{140,614},{324,368},{426,480},{594,247},{886,611}});
        draw(0x2355da,20,{{304,644},{426,480}});
        draw(0x2355da,20,{{748,442},{824,376},{1060,636}});
        draw(0x2355da,16,{{521,349},{560,373},{591,347},{640,378},{668,347}});
        draw(0x15adac,17,{{116,652},{298,652},{376,628},{525,620},{699,651},{907,651},{1014,672}});
        draw(0x15adac,15,{{390,686},{628,686}});
        draw(0x15adac,13,{{508,724},{742,724}});
        draw(0x182839,12,{{289,253},{312,265},{334,245}});
        draw(0x182839,12,{{356,210},{378,222},{401,200}});
        c->setInk(QColor("#2355da"));
        c->setWidth(12);
        QTest::mouseMove(c, r.center());
        QTest::qWait(30);
        if (qEnvironmentVariableIsSet("SNAPSHOTS"))
            QVERIFY(w.grab().save("sketch.png"));
    }
};
QTEST_MAIN(SketchTest)
#include "SketchTest.moc"
