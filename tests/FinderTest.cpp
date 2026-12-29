#include "finder/results.h"
#include "finder/scanner.h"
#include <QtTest>

class FinderTest : public QObject {
    Q_OBJECT
private slots:
    void scanAndCancel()
    {
        QTemporaryDir dir;
        QVERIFY(dir.isValid());
        QVERIFY(QDir(dir.path()).mkdir("sub"));
        for (int i=0; i<105; ++i) {
            QFile file(dir.filePath(QString("sub/%1.CpP").arg(i)));
            QVERIFY(file.open(QIODevice::WriteOnly));
        }
        QFile extra(dir.filePath("readme.txt"));
        QVERIFY(extra.open(QIODevice::WriteOnly));
        Results model;
        QAbstractItemModelTester check(&model,QAbstractItemModelTester::FailureReportingMode::QtTest);
        Scanner scanner;
        QSignalSpy done(&scanner,&Scanner::done);
        QSignalSpy batches(&scanner,&Scanner::batch);
        connect(&scanner,&Scanner::batch,&model,&Results::append);
        connect(&scanner,&Scanner::batch,this,[&](const QStringList &,int count,qint64){
            if (count>=100) scanner.cancel();
        },Qt::SingleShotConnection);
        scanner.prepare();
        scanner.scan(dir.path(),".cpp");
        QVERIFY(done.last().first().toBool());
        QCOMPARE(model.rowCount(),100);
        model.clear();
        scanner.prepare();
        scanner.scan(dir.path(),".cpp");
        QVERIFY(!done.last().first().toBool());
        QCOMPARE(batches.last()[1].toInt(),106);
        QCOMPARE(model.rowCount(),105);
        QCOMPARE(model.index(0,1).data().toString(),dir.filePath("sub"));
        model.clear();
        scanner.cancel();  // 上次完成后迟到的取消不影响下一次
        scanner.prepare();
        scanner.scan(dir.path(),"不存在");
        QVERIFY(!done.last().first().toBool());
        QCOMPARE(model.rowCount(),0);
    }
};
QTEST_MAIN(FinderTest)
#include "FinderTest.moc"
