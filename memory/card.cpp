#include "card.h"
#include <QPainter>
#include <QPainterPath>
#include <QtMath>

namespace {
const QStringList names{"太阳","月亮","土星","星星","彗星","星座","火箭","地球","闪电","彩虹"};

void star(QPainter &p, QPointF center, double radius, int count, QColor color)
{
    QPolygonF points;
    for (int i=0; i<2*count; ++i) {
        const double angle = qDegreesToRadians(180.0*i/count);
        const double r = i%2 == 0 ? radius : radius * (count == 4 ? 0.30 : 0.5);
        points << center + QPointF(r*qSin(angle), -r*qCos(angle));
    }
    p.setPen(Qt::NoPen);
    p.setBrush(color);
    p.drawPolygon(points);
}

// 图案使用以中心为原点的 100 × 100 坐标系。
void drawSymbol(QPainter &p, int id)
{
    const QColor gold("#ffb13c"), purple("#7961ce"), teal("#189e9b"),
                 red("#ed6354"), blue("#4275dd"), navy("#203456");
    auto disk = [&p](int x,int y,int r,QColor color){
        p.setPen(Qt::NoPen);
        p.setBrush(color);
        p.drawEllipse(QPoint(x,y),r,r);
    };
    auto line = [&p](QColor c,int w) {
        p.setBrush(Qt::NoBrush);
        p.setPen(QPen(c,w,Qt::SolidLine,Qt::RoundCap,Qt::RoundJoin));
    };
    switch (id) {
    case 0:
        disk(0,0,16,gold);
        line(red,4);
        for (int i=0;i<8;++i) {
            p.drawLine(0,-23,0,-29);
            p.rotate(45);
        }
        break;
    case 1: {
        QPainterPath moon,cut;
        moon.addEllipse(QRectF(-25,-24,48,48));
        cut.addEllipse(QRectF(-8,-33,43,43));
        p.fillPath(moon.subtracted(cut),purple);
        star(p,{14,-12},12,4,gold);
        break;
    }
    case 2:
        p.rotate(-24);
        disk(0,0,21,blue);
        line(gold,5);
        p.drawArc(-32,-10,64,20,155*16,230*16);
        star(p,{20,-20},6,4,purple);
        break;
    case 3:
        star(p,{0,0},29,5,red);
        star(p,{0,0},13,5,gold);
        break;
    case 4:
        line(red,5);
        p.drawLine(-14,1,8,-21);
        line(gold,5);
        p.drawLine(-3,6,24,-21);
        p.drawLine(1,17,20,-2);
        disk(-11,11,15,red);
        disk(-11,11,8,gold);
        break;
    case 5: {
        QPolygonF dots{{-26,12},{-13,-14},{7,-5},{22,-20},{14,18}};
        line(blue,3);
        p.drawPolyline(dots);
        for (const auto &pt : dots) disk(int(pt.x()),int(pt.y()),5,purple);
        break;
    }
    case 6: {
        p.rotate(35);
        disk(0,16,9,gold);
        p.setBrush(red);
        p.drawPolygon(QPolygonF{{-19,16},{0,-13},{19,16}});
        QPainterPath body;
        body.moveTo(0,-30);
        body.quadTo(16,-17,11,13);
        body.lineTo(-11,13);
        body.quadTo(-16,-17,0,-30);
        p.fillPath(body,navy);
        disk(0,-9,6,QColor("#83e6e1"));
        break;
    }
    case 7:
        disk(0,0,25,blue);
        line(QColor("#93e9d7"),3);
        p.drawEllipse(-12,-24,24,48);
        p.drawLine(-23,-7,23,-7);
        p.drawLine(-23,7,23,7);
        break;
    case 8:
        p.setPen(Qt::NoPen);
        p.setBrush(gold);
        p.drawPolygon(QPolygonF{{0,-27},{-21,4},{-3,4},{-10,29},{21,-7},{4,-7},{15,-27}});
        break;
    case 9:
        for (int i=0; i<3; ++i) {
            const QColor bands[]{red,gold,teal};
            line(bands[i],6);
            int r = 28-i*9;
            p.drawArc(-r,10-r,2*r,2*r,0,180*16);
        }
        break;
    }
}
}

Card::Card(int symbol, QWidget *parent) : QAbstractButton(parent), iconId(symbol)
{
    setSizePolicy(QSizePolicy::Expanding,QSizePolicy::Expanding);
    setMinimumSize(64,64);
    setFocusPolicy(Qt::StrongFocus);
    setCursor(Qt::PointingHandCursor);
    setAccessibleName("未翻开");
    animation.setDuration(180);
    animation.setEasingCurve(QEasingCurve::InOutSine);
    connect(&animation,&QVariantAnimation::valueChanged,this,[this](const QVariant &v){
        progress = v.toReal();
        update();
    });
}

void Card::flip(bool faceUp)
{
    open = faceUp;
    setAccessibleName(open ? names[iconId] : "未翻开");
    animation.stop();
    animation.setStartValue(progress);
    animation.setEndValue(open ? 1.0 : 0.0);
    animation.start();
}
void Card::markMatched()
{
    matched = true;
    setAccessibleName("已配对 " + names[iconId]);
    setCursor(Qt::ArrowCursor);
    setFocusPolicy(Qt::NoFocus);
    update();
}
void Card::paintEvent(QPaintEvent *)
{
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing);
    p.translate(width()/2.0,height()/2.0);
    p.scale(qMax(0.04,qAbs(1.0-2*progress)),1);
    const bool face = progress >= 0.5;
    QRectF tile(-width()/2.0+2,-height()/2.0+2,width()-4,height()-5);
    const bool hover = (underMouse() || hasFocus()) && !matched;
    p.setPen(Qt::NoPen);
    p.setBrush(QColor("#0c1325"));
    p.drawRoundedRect(tile.translated(0,3),14,14);
    if (face) {
        p.setBrush(matched ? QColor("#c6f5e4") : QColor("#fff3d3"));
        p.setPen(QPen(matched ? QColor("#77d6bd") : QColor("#ffcb71"),2));
    } else {
        QLinearGradient gradient(tile.topLeft(), tile.bottomRight());
        gradient.setColorAt(0,QColor("#314777"));
        gradient.setColorAt(1,QColor("#273459"));
        p.setBrush(gradient);
        p.setPen(QPen(hover ? QColor("#9befe3") : QColor("#435783"),hover ? 2 : 1));
    }
    p.drawRoundedRect(tile,14,14);
    if (face && matched) {
        const auto corner = tile.topRight() + QPointF(-15,15);
        p.setPen(QPen(QColor("#278c75"),2.2,Qt::SolidLine,Qt::RoundCap));
        p.drawPolyline(QPolygonF{corner+QPointF(-4,0),corner+QPointF(-1,3),corner+QPointF(4,-3)});
    }
    const auto scale = qMin(width(),height())/100.0;
    p.scale(scale,scale);
    if (face) {
        drawSymbol(p,iconId);
    } else {
        p.setPen(QPen(QColor("#657fb4"),1.4));
        p.setBrush(Qt::NoBrush);
        p.save();
        p.rotate(-35);
        p.drawEllipse(QRectF(-26,-10,52,20));
        p.restore();
        star(p,{0,0},19,4,QColor("#bad5ff"));
        star(p,{18,-15},5,4,QColor("#83dfd1"));
        star(p,{-17,16},3,4,QColor("#ffcf79"));
    }
}
