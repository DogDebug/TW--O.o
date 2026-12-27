#pragma once
#include <QAbstractButton>
#include <QVariantAnimation>

class Card : public QAbstractButton {
    Q_OBJECT
public:
    explicit Card(int symbol, QWidget *parent);
    int symbol() const { return iconId; }
    bool isOpen() const { return open; }
    bool isMatched() const { return matched; }
    void flip(bool faceUp);
    void markMatched();
protected:
    void paintEvent(QPaintEvent *) override;
private:
    const int iconId;
    bool open = false;
    bool matched = false;
    qreal progress = 0;
    QVariantAnimation animation;
};
