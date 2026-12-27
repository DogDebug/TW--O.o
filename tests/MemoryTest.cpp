#include "memory/game.h"
#include "memory/board.h"
#include "memory/card.h"
#include <QtTest>
#include <QMessageBox>
#include <QPushButton>
#include <QSettings>
#include <QTemporaryDir>

class MemoryTest : public QObject {
    Q_OBJECT
    using Deck = QMap<int,QList<Card *>>;
    static Deck deck(Board *board)
    {
        Deck result;
        for (auto card : board->findChildren<Card *>())
            result[card->symbol()].append(card);
        return result;
    }
    QTemporaryDir config;
private slots:
    void initTestCase()
    {
        QVERIFY(config.isValid());
        QSettings::setPath(QSettings::NativeFormat, QSettings::UserScope, config.path());
        QSettings::setPath(QSettings::IniFormat, QSettings::UserScope, config.path());
    }
    void levels()
    {
        Board board;
        for (int i : {0,1,2,0}) {
            board.restart(i);
            auto cards = deck(&board);
            QCOMPARE(cards.size(),6+2*i);
            for (const auto &pair : cards) QCOMPARE(pair.size(),2);
        }
    }
    void missedPair()
    {
        Board board;
        QSignalSpy status(&board,&Board::statusChanged);
        board.restart(0);
        auto cards = deck(&board);
        auto a = cards[0][0], b = cards[1][0], c = cards[2][0];
        QTest::mouseClick(a,Qt::LeftButton);
        a->click();
        QCOMPARE(status.last()[0].toInt(),0);
        b->click();
        c->click();
        QVERIFY(a->isOpen() && b->isOpen() && !c->isOpen());
        QCOMPARE(status.last()[0].toInt(),1);
        QTRY_VERIFY_WITH_TIMEOUT(!a->isOpen() && !b->isOpen(),1800);
        c->click();
        QVERIFY(c->isOpen());
        QTRY_VERIFY_WITH_TIMEOUT(status.last()[3].toInt() >= 1,1800);
    }
    void restartDuringDelay()
    {
        Board board;
        QSignalSpy status(&board,&Board::statusChanged);
        board.restart(0);
        auto cards = deck(&board);
        cards[0][0]->click();
        cards[1][0]->click();
        board.restart(2);
        QTest::qWait(1050);
        QCOMPARE(status.last()[0].toInt(),0);
        QCOMPARE(status.last()[1].toInt(),0);
        QCOMPARE(status.last()[2].toInt(),10);
        QCOMPARE(status.last()[3].toInt(),0);
        auto current = deck(&board);
        current[1][0]->click();
        QVERIFY(current[1][0]->isOpen());
    }
    void victory()
    {
        Board board;
        QSignalSpy won(&board,&Board::won);
        board.restart(1);
        for (const auto &pair : deck(&board)) {
            pair[0]->click();
            pair[1]->click();
            QVERIFY(pair[0]->isMatched() && pair[1]->isMatched());
            pair[0]->click();
        }
        QTRY_COMPARE(won.size(),1);
        QCOMPARE(won.first()[0].toInt(),8);
        board.restart(0);
        for (auto c : board.findChildren<Card *>()) QVERIFY(!c->isOpen());
    }
    void playAgain()
    {
        Game game;
        game.show();
        auto board = game.findChild<Board *>();
        QVERIFY(board);
        auto settings = game.findChild<QSettings *>();
        QVERIFY(settings);
#ifdef Q_OS_LINUX
        QVERIFY(settings->fileName().startsWith(config.path()));
#else
        QSKIP("此测试仅在 Linux 的隔离配置目录中写入纪录");
#endif
        bool dialogSeen = false;
        QTimer dismiss;
        connect(&dismiss,&QTimer::timeout,&game,[&]{
            auto box = game.findChild<QMessageBox *>();
            if (!box) return;
            for (auto button : box->buttons()) {
                if (box->buttonRole(button) == QMessageBox::AcceptRole) {
                    dialogSeen = true;
                    button->click();
                    return;
                }
            }
            box->reject();
        });
        dismiss.start(30);
        for (const auto &pair : deck(board)) {
            pair[0]->click();
            pair[1]->click();
        }
        QTRY_VERIFY(dialogSeen);
        QTRY_VERIFY(!deck(board)[0][0]->isOpen());
        settings->sync();
        QSettings saved("QtPractice","StarPairs");
        QCOMPARE(saved.value("best/1").toInt(),8);
        QVERIFY(!saved.contains("best/0") && !saved.contains("best/2"));
    }
    void preview()
    {
        Game game;
        game.show();
        auto board = game.findChild<Board *>();
        QVERIFY(board);
        auto cards = deck(board);
        for (int id : {0,1,2}) {
            cards[id][0]->click();
            cards[id][1]->click();
        }
        cards[6][0]->click();
        QTest::qWait(350);
        QVERIFY(cards[6][0]->isOpen());
        if (qEnvironmentVariableIsSet("SNAPSHOTS"))
            QVERIFY(game.grab().save("memory.png"));
    }
};
QTEST_MAIN(MemoryTest)
#include "MemoryTest.moc"
