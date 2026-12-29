#include "canvas.h"
#include <QtWidgets>

int main(int argc, char **argv)
{
    QApplication app(argc, argv);
    QWidget window;
    window.setWindowTitle("分形渲染器");
    window.resize(900, 640);
    window.setStyleSheet(R"(
        QWidget { background:#101931; color:#e4eaff; font-size:14px; }
        QPushButton,QComboBox { background:#233356; border-radius:6px; padding:8px 14px; }
        QPushButton:hover { background:#344978; }
        QPushButton:disabled { color:#8d99b5; }
        QLabel#title { font-size:18px; font-weight:bold; }
    )");
    auto layout = new QVBoxLayout(&window);
    layout->setContentsMargins(14,12,14,10);
    layout->setSpacing(12);
    auto bar = new QHBoxLayout;
    auto title = new QLabel("曼德勃罗集");
    title->setObjectName("title");
    auto palette = new QComboBox;
    palette->addItems({"海蓝", "日落"});
    auto reset = new QPushButton("复位");
    auto save = new QPushButton("保存 PNG");
    save->setEnabled(false);
    bar->addWidget(title);
    bar->addStretch();
    bar->addWidget(palette);
    bar->addWidget(reset);
    bar->addWidget(save);
    layout->addLayout(bar);
    auto canvas = new Canvas;
    layout->addWidget(canvas, 1);
    auto footer = new QHBoxLayout;
    footer->addWidget(new QLabel("左键拖动平移   ·   滚轮缩放"));
    footer->addStretch();
    auto status = new QLabel;
    footer->addWidget(status);
    layout->addLayout(footer);

    QObject::connect(reset, &QPushButton::clicked, canvas, &Canvas::reset);
    QObject::connect(palette, &QComboBox::currentIndexChanged, canvas, &Canvas::setPalette);
    QObject::connect(canvas, &Canvas::rendering, &window, [=] {
        save->setEnabled(false);
        status->setText("正在计算…");
    });
    QObject::connect(canvas, &Canvas::ready, &window, [=](double zoom) {
        save->setEnabled(!canvas->image().isNull());
        status->setText(QString("缩放  %1 ×").arg(zoom, 0, 'f', 2));
    });
    QObject::connect(save, &QPushButton::clicked, &window, [&window, canvas] {
        QFileDialog dialog(&window, "保存分形", "fractal.png", "PNG (*.png)");
        dialog.setAcceptMode(QFileDialog::AcceptSave);
        dialog.setDefaultSuffix("png");
        if (!dialog.exec()) return;
        QSaveFile out(dialog.selectedFiles().first());
        if (!out.open(QIODevice::WriteOnly) || !canvas->image().save(&out, "PNG") || !out.commit())
            QMessageBox::warning(&window, "保存失败", "请检查目标路径和写入权限。");
    });
    window.show();
    return app.exec();
}
