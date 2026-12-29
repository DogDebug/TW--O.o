#include "fractal/canvas.h"
#include <QtTest>

class FractalTest : public QObject {
    Q_OBJECT
private slots:
    void renderAndSave()
    {
        QImage image = renderFractal({}, {300,200});
        QCOMPARE(image.pixel(150,100), qRgb(8,13,31));
        QVERIFY(image.pixel(0,0) != image.pixel(150,100));
        QTemporaryDir dir;
        QString path = dir.filePath("test.png");
        QVERIFY(image.save(path));
        QCOMPARE(QImage(path).pixel(30,40), image.pixel(30,40));
    }
    void interact()
    {
        Canvas canvas;
        canvas.resize(400,300);
        QSignalSpy ready(&canvas,&Canvas::ready);
        canvas.show();
        QTRY_VERIFY(!ready.isEmpty());
        auto before = canvas.image();
        QWheelEvent wheel({200,150},{200,150},{},{0,120},Qt::NoButton,Qt::NoModifier,Qt::NoScrollPhase,false);
        QApplication::sendEvent(&canvas,&wheel);
        QTRY_COMPARE(ready.last()[0].toDouble(),1.4);
        auto zoomed = canvas.image();
        QVERIFY(zoomed != before);
        QTest::mousePress(&canvas,Qt::LeftButton,{},QPoint(100,100));
        QTest::mouseMove(&canvas,QPoint(130,120));
        QTest::mouseRelease(&canvas,Qt::LeftButton,{},QPoint(130,120));
        QTRY_VERIFY(canvas.image()!=zoomed);
        canvas.reset();
        canvas.setPalette(1);
        QTRY_COMPARE(ready.last()[0].toDouble(),1.0);
        QVERIFY(canvas.image()!=before);
        canvas.setPalette(0);
        QTRY_COMPARE(canvas.image(),before);
    }
};
QTEST_MAIN(FractalTest)
#include "FractalTest.moc"
