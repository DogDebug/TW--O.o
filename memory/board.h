#pragma once
#include <QElapsedTimer>
#include <QGridLayout>
#include <QTimer>
#include <QWidget>
class Card;

class Board : public QWidget {
    Q_OBJECT
public:
    explicit Board(QWidget *parent = nullptr);
    void restart(int level);
signals:
    void statusChanged(int steps, int pairs, int total, int seconds);
    void hintChanged(QString hint);
    void won(int steps, int seconds);
private:
    QGridLayout *grid;
    QTimer tick;
    QElapsedTimer clock;
    Card *first = nullptr;
    int steps = 0, pairs = 0, total = 0;
    bool locked = false;
    void pick(Card *card);
    void refresh();
};
