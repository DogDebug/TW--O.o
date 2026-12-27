#pragma once
#include <QMainWindow>
class Canvas;
class Window : public QMainWindow {
    Q_OBJECT
public:
    Window();
protected:
    void closeEvent(QCloseEvent *) override;
private:
    Canvas *canvas;
    QString fileName;
    bool save();
    bool mayDiscard();
    void open();
    void updateTitle();
};
