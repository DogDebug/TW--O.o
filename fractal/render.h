#pragma once
#include <QImage>
#include <QPointF>

struct View {
    QPointF center{-0.55, 0};
    double zoom = 1;
    int palette = 0;
};

QImage renderFractal(View view, QSize size);
