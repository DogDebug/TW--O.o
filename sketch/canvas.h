#pragma once
#include <QWidget>
#include <QImage>
#include <QList>

class Canvas : public QWidget {
    Q_OBJECT
public:
    explicit Canvas(QWidget *parent = nullptr);
    const QImage &image() const { return page.image; }
    QRect paper() const;
    bool modified() const { return savedId != page.id; }
    bool load(const QString &path);
    bool save(const QString &path);
    void setInk(QColor color) { ink = color; }
    void setWidth(int value) { penWidth = value; }
    void setEraser(bool enabled) { erasing = enabled; }

public slots:
    void clear();
    void undo();
    void redo();
signals:
    void positionChanged(QPoint point);
    void historyChanged(bool canUndo, bool canRedo);
protected:
    void paintEvent(QPaintEvent *) override;
    void mousePressEvent(QMouseEvent *) override;
    void mouseMoveEvent(QMouseEvent *) override;
    void mouseReleaseEvent(QMouseEvent *) override;
    void leaveEvent(QEvent *) override;
private:
    struct Page { QImage image; quint64 id = 0; };
    Page page;
    QList<Page> past, future;
    quint64 savedId = 0, nextId = 0;
    QColor ink{"#2355da"};
    int penWidth = 12;
    bool drawing = false, erasing = false;
    QPointF last;
    QPointF toImage(QPointF pos) const;
    void snapshot();
    void stroke(QPointF end);
    void notify();
};
