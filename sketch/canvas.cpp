#include <algorithm>
#include "canvas.h"
#include <QMouseEvent>
#include <QPainter>
#include <QImageReader>
#include <QSaveFile>

Canvas::Canvas(QWidget *parent) : QWidget(parent)
{
    page.image = QImage(1200, 900, QImage::Format_ARGB32_Premultiplied);
    page.image.fill(Qt::white);
    setMouseTracking(true);
    setCursor(Qt::CrossCursor);
    setMinimumSize(250, 200);
}

// 窗口缩放只改变纸张的显示范围，始终在原图坐标中落笔。
QRect Canvas::paper() const
{
    auto size = image().size().scaled(this->size() - QSize(48, 48), Qt::KeepAspectRatio);
    size = size.expandedTo(QSize(1, 1));
    return QRect((width()-size.width())/2, (height()-size.height())/2,
                 size.width(), size.height());
}

QPointF Canvas::toImage(QPointF pos) const
{
    QRect r = paper();
    pos -= r.topLeft();
    return {pos.x()*image().width()/r.width(), pos.y()*image().height()/r.height()};
}

void Canvas::paintEvent(QPaintEvent *)
{
    QPainter p(this);
    p.fillRect(rect(), QColor("#e9eef5"));
    p.fillRect(paper().adjusted(-1, 1, 1, 3), QColor("#d5dfea"));
    p.fillRect(paper(), Qt::white);
    p.setRenderHint(QPainter::SmoothPixmapTransform);
    p.drawImage(paper(), image());
}

void Canvas::notify()
{
    emit historyChanged(!past.isEmpty(), !future.isEmpty());
}

void Canvas::snapshot()
{
    // QImage 写时复制。一次按下到释放只产生一个历史版本。
    future.clear();
    past.append(page);
    page.id = ++nextId;
    const auto limit = std::clamp<qsizetype>(1, (96 * 1024 * 1024) / image().sizeInBytes(), 30);
    while (past.size() > limit)
        past.removeFirst();
    notify();
}

void Canvas::stroke(QPointF end)
{
    QPainter p(&page.image);
    p.setRenderHint(QPainter::Antialiasing);
    p.setPen(QPen(erasing ? QColor(Qt::white) : ink, penWidth,
                  Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
    if (last == end) p.drawPoint(end);
    else p.drawLine(last, end);
    const QRect r = paper();
    const double sx = double(r.width())/image().width(), sy = double(r.height())/image().height();
    const int margin = qCeil((penWidth/2.0 + 2)*qMax(sx,sy)) + 2;
    auto dirty = QRectF(last.x()*sx, last.y()*sy, (end.x()-last.x())*sx,
                        (end.y()-last.y())*sy).normalized().translated(r.topLeft());
    update(dirty.toAlignedRect().adjusted(-margin,-margin,margin,margin));
    last = end;
}

void Canvas::mousePressEvent(QMouseEvent *e)
{
    if (e->button() != Qt::LeftButton || !paper().contains(e->pos())) return;
    drawing = true;
    snapshot();
    last = toImage(e->position());
    stroke(last);
}
void Canvas::mouseMoveEvent(QMouseEvent *e)
{
    const auto pos = toImage(e->position());
    emit positionChanged(paper().contains(e->pos()) ? QPoint(qFloor(pos.x()), qFloor(pos.y()))
                                                   : QPoint(-1,-1));
    if (drawing && e->buttons().testFlag(Qt::LeftButton)) stroke(pos);
}
void Canvas::mouseReleaseEvent(QMouseEvent *e)
{
    if (drawing && e->button() == Qt::LeftButton) {
        if (toImage(e->position()) != last) stroke(toImage(e->position()));
        drawing = false;
    }
}
void Canvas::leaveEvent(QEvent *) { emit positionChanged({-1,-1}); }

void Canvas::clear()
{
    drawing = false;
    snapshot();
    page.image.fill(Qt::white);
    update();
}
void Canvas::undo()
{
    if (past.isEmpty()) return;
    drawing = false;
    future.append(page);
    page = past.takeLast();
    notify();
    update();
}
void Canvas::redo()
{
    if (future.isEmpty()) return;
    drawing = false;
    past.append(page);
    page = future.takeLast();
    notify();
    update();
}
bool Canvas::load(const QString &path)
{
    QImageReader reader(path, "png");
    reader.setAutoDetectImageFormat(false);
    const auto size = reader.size();
    if (size.isEmpty() || qint64(size.width())*size.height() > 16000000) return false;
    QImage decoded = reader.read().convertToFormat(QImage::Format_ARGB32_Premultiplied);
    if (decoded.isNull()) return false;
    drawing = false;
    past.clear();
    future.clear();
    page = {decoded, ++nextId};
    savedId = page.id;
    notify();
    update();
    return true;
}
bool Canvas::save(const QString &path)
{
    QSaveFile out(path);
    if (!out.open(QIODevice::WriteOnly) || !image().save(&out, "PNG") || !out.commit())
        return false;
    savedId = page.id;
    notify();
    return true;
}
