#include "notes/editor.h"
#include <QtTest>
#include <QLineEdit>
#include <QPlainTextEdit>
#include <QTextBrowser>
#include <QListView>
#include <QPushButton>
#include <QMessageBox>

class NotesTest : public QObject
{
    Q_OBJECT
  private slots:
    void storage()
    {
        QTemporaryDir dir;
        Notebook book;
        QAbstractItemModelTester tester(&book, QAbstractItemModelTester::FailureReportingMode::QtTest);
        book.prepend({"One", "Qt", "## 练习", QDateTime::currentDateTime()});
        book.prepend({"Two", "Git", "多行\n正文", QDateTime::currentDateTime()});
        QString error;
        auto path = dir.filePath("库.json");
        QVERIFY(book.save(path, error));
        Notebook copy;
        QCOMPARE(copy.importFile(path, error), 2);
        QCOMPARE(copy.importFile(path, error), 0);
        QCOMPARE(copy.index(0).data(Notebook::Text).toString(), QString("多行\n正文"));
        QVERIFY(copy.removeRow(0));
        QCOMPARE(copy.index(0).data().toString(), QString("One"));
        QVERIFY(!copy.removeRow(-1));
        QFile bad(path);
        QVERIFY(bad.open(QIODevice::WriteOnly));
        bad.write(
            R"({"version":1,"notes":[{"title":"abc","text":"a","tags":"","updated":"2026-12-28T12:00:00Z"},{}]})");
        bad.close();
        QCOMPARE(copy.importFile(path, error), -1);
        QCOMPARE(copy.rowCount(), 1);
        QVERIFY(!copy.save(dir.path(), error));
        Editor locked(path);
        QVERIFY(!locked.findChild<QPushButton *>("new")->isEnabled());
    }
    void workflow()
    {
        QTemporaryDir dir;
        const auto path = dir.filePath("notes.json");
        Editor w(path);
        w.show();
        auto add = w.findChild<QPushButton *>("new");
        auto title = w.findChild<QLineEdit *>("title");
        auto tags = w.findChild<QLineEdit *>("tags");
        auto search = w.findChild<QLineEdit *>("search");
        auto body = w.findChild<QPlainTextEdit *>();
        auto list = w.findChild<QListView *>();
        add->click();
        QTest::keyClicks(title, "Qt");
        QTest::keyClicks(tags, "Model");
        body->setPlainText("# 练习\n**信号槽**");
        w.findChild<QPushButton *>("mode")->click();
        QCOMPARE(w.findChild<QTextBrowser *>()->toPlainText(), QString("练习\n信号槽"));
        add->click();
        QTest::keyClicks(title, "Git");
        body->setPlainText("push");
        search->setText("model");
        QCOMPARE(list->model()->rowCount(), 1);
        QCOMPARE(title->text(), QString("Qt"));
        search->setText("信号槽");
        QCOMPARE(list->model()->rowCount(), 1);
        body->setPlainText("修改后的内容");
        QTest::qWait(800);
        Editor check(path);
        auto saved = check.findChild<Notebook *>();
        QCOMPARE(saved->rowCount(), 2);
        QCOMPARE(saved->index(1).data(Notebook::Text).toString(), QString("修改后的内容"));
        QCOMPARE(saved->index(0).data(Notebook::Text).toString(), QString("push"));
        search->setText("model");
        QTimer::singleShot(40, &w, [&w] {
            if (auto box = w.findChild<QMessageBox *>())
                box->button(QMessageBox::Yes)->click();
        });
        w.findChild<QPushButton *>("remove")->click();
        QCOMPARE(w.findChild<Notebook *>()->rowCount(), 1);
        search->clear();
        QCOMPARE(title->text(), QString("Git"));
        body->setPlainText("关闭前的修改");
        w.close();
        Editor restarted(path);
        QCOMPARE(restarted.findChild<QPlainTextEdit *>()->toPlainText(), QString("关闭前的修改"));
    }
    void preview()
    {
        QTemporaryDir dir;
        auto path = dir.filePath("demo.json");
        Notebook book;
        QString error;
        QCOMPARE(book.importFile(QFINDTESTDATA("../notes/example.json"), error), 4);
        QVERIFY(book.save(path, error));
        Editor w(path);
        w.show();
        w.findChild<QPushButton *>("mode")->click();
        QTest::qWait(120);
        if (qEnvironmentVariableIsSet("SNAPSHOTS"))
            QVERIFY(w.grab().save("notes.png"));
    }
};
QTEST_MAIN(NotesTest)
#include "NotesTest.moc"
