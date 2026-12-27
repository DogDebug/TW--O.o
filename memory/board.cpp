#include "board.h"
#include "card.h"
#include <QRandomGenerator>
#include <algorithm>

Board::Board(QWidget *parent) : QWidget(parent), grid(new QGridLayout(this))
{
    grid->setContentsMargins(0,0,0,0);
    grid->setSpacing(10);
    tick.setInterval(200);
    connect(&tick, &QTimer::timeout, this, &Board::refresh);
}
void Board::restart(int level)
{
    tick.stop();
    clock.invalidate();
    first = nullptr;
    locked = false;
    steps = pairs = 0;
    // 删除旧牌时，绑定在牌上的 singleShot 回调也会失效。
    while (auto item = grid->takeAt(0)) {
        delete item->widget();
        delete item;
    }
    const int cols = level == 2 ? 5 : 4;
    const int rows = level == 0 ? 3 : 4;
    total = cols * rows / 2;
    QList<int> deck;
    for (int id = 0; id < total; ++id)
        deck << id << id;
    std::shuffle(deck.begin(), deck.end(), *QRandomGenerator::global());
    for (int i = 0; i < deck.size(); ++i) {
        auto card = new Card(deck[i],this);
        grid->addWidget(card,i/cols,i%cols);
        connect(card,&Card::clicked,this,[this,card]{ pick(card); });
    }
    emit hintChanged("翻开第一张牌开始计时");
    refresh();
}

void Board::refresh()
{
    emit statusChanged(steps,pairs,total,clock.isValid() ? int(clock.elapsed()/1000) : 0);
}
void Board::pick(Card *card)
{
    if (locked || card->isOpen()) return;
    if (!clock.isValid()) {
        clock.start();
        tick.start();
    }
    card->flip(true);
    if (!first) {
        first = card;
        emit hintChanged("寻找相同的图案");
        return;
    }

    ++steps;
    auto other = first;
    first = nullptr;
    if (card->symbol() != other->symbol()) {
        locked = true;
        emit hintChanged("记住它们的位置");
        QTimer::singleShot(850,card,[this,card,other]{
            card->flip(false);
            other->flip(false);
            locked = false;
            emit hintChanged("再试一对");
        });
    } else {
        ++pairs;
        card->markMatched();
        other->markMatched();
        emit hintChanged("配对成功！");
        if (pairs == total) {
            locked = true;
            tick.stop();
            const int seconds = int(clock.elapsed()/1000);
            emit hintChanged("全部配对成功！");
            QTimer::singleShot(230,card,[this,seconds]{ emit won(steps,seconds); });
        }
    }
    refresh();
}
