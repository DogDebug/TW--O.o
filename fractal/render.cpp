#include "render.h"
#include <cmath>
#include <algorithm>

// 反复计算 z = z² + c，数值增长越快，颜色越靠近色带起点。
static QRgb colorAt(double cx, double cy, int palette)
{
    static const QColor colors[][5] = {
        {"#0b183b", "#235db1", "#26c7cb", "#fff1ab", "#0b183b"},
        {"#260f36", "#9e3660", "#ff814f", "#ffeab0", "#260f36"}
    };
    double x = 0, y = 0;
    for (int n = 0; n < 140; ++n) {
        double nextX = x*x - y*y + cx;
        y = 2*x*y + cy;
        x = nextX;
        double r2 = x*x + y*y;
        if (r2 > 65536) {
            // 越过逃逸半径 2 后多迭代几次，再平滑插值。
            double value = n + 2 - std::log2(std::log(std::sqrt(r2)));
            double pos = std::fmod(std::log1p(std::max(0.0, value)) * 1.65, 4.0);
            int i = int(pos);
            const QColor *band = colors[palette == 1];
            auto mix = [t = pos-i](int a, int b) { return qRound(a + (b-a)*t); };
            return qRgb(mix(band[i].red(), band[i+1].red()),
                        mix(band[i].green(), band[i+1].green()),
                        mix(band[i].blue(), band[i+1].blue()));
        }
    }
    return qRgb(8, 13, 31);
}

QImage renderFractal(View view, QSize size)
{
    QImage image(size, QImage::Format_RGB32);
    if (image.isNull()) return {};
    const double unit = 2.6 / (size.height() * view.zoom);
    for (int row = 0; row < size.height(); ++row) {
        auto line = reinterpret_cast<QRgb *>(image.scanLine(row));
        for (int col = 0; col < size.width(); ++col) {
            line[col] = colorAt(view.center.x() + (col-size.width()/2.0)*unit,
                                view.center.y() + (row-size.height()/2.0)*unit, view.palette);
        }
    }
    return image;
}
