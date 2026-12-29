#pragma once
#include "render.h"
#include <QFutureWatcher>
#include <QMouseEvent>
#include <QPainter>
#include <QWidget>
#include <QtConcurrentRun>

class Canvas : public QWidget {
    Q_OBJECT
public:
    explicit Canvas(QWidget *parent = nullptr) : QWidget(parent)
    {
        setCursor(Qt::OpenHandCursor);
        connect(&watcher, &QFutureWatcher<QImage>::finished, this, [this] {
            busy = false;
            if (pending) {
                redraw();  // 拖动时只处理最新位置，不堆积任务
                return;
            }
            picture = watcher.result();
            update();
            emit ready(view.zoom);
        });
    }
    void reset() { view.center = View{}.center; view.zoom = 1; redraw(); }
    void setPalette(int index) { view.palette = index; redraw(); }
    const QImage &image() const { return picture; }
signals:
    void rendering();
    void ready(double zoom);
protected:
    void resizeEvent(QResizeEvent *) override { redraw(); }
    void paintEvent(QPaintEvent *) override
    {
        QPainter p(this);
        p.fillRect(rect(), QColor("#080d1f"));
        p.drawImage(rect(), picture);
    }
    void mousePressEvent(QMouseEvent *event) override
    {
        if (event->button() != Qt::LeftButton) return;
        last = event->position();
        setCursor(Qt::ClosedHandCursor);
    }
    void mouseMoveEvent(QMouseEvent *event) override
    {
        if (!(event->buttons() & Qt::LeftButton)) return;
        view.center -= (event->position()-last) * (2.6 / height() / view.zoom);
        last = event->position();
        redraw();
    }
    void mouseReleaseEvent(QMouseEvent *) override { setCursor(Qt::OpenHandCursor); }
    void wheelEvent(QWheelEvent *event) override
    {
        if (!event->angleDelta().y()) return;
        double next = qBound(0.5, view.zoom * (event->angleDelta().y()>0 ? 1.4 : 1/1.4), 1000000.0);
        auto offset = event->position() - QPointF(width()/2.0, height()/2.0);
        view.center += offset * (2.6 / height() * (1/view.zoom - 1/next));
        view.zoom = next;
        redraw();
    }
private:
    void redraw()
    {
        pending = busy;
        if (busy) return;
        busy = true;
        emit rendering();
        // 后台只拿到参数副本，关闭窗口也不访问已释放的控件。
        watcher.setFuture(QtConcurrent::run(renderFractal, view, size()));
    }
    QFutureWatcher<QImage> watcher;
    View view;
    QImage picture;
    QPointF last;
    bool busy = false, pending = false;
};
