#include "editor.h"
#include <QApplication>
#include <QDir>
#include <QLockFile>
#include <QMessageBox>
#include <QStandardPaths>

int main(int argc, char **argv)
{
    QApplication app(argc, argv);
    app.setOrganizationName("QtPractice");
    app.setApplicationName("InkNotes");
    auto dir = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
    QLockFile lock(dir + "/notes.lock");
    lock.setStaleLockTime(0);
    if (!QDir().mkpath(dir) || !lock.tryLock())
    {
        QMessageBox::warning(nullptr, "拾页",
                             "笔记库正在使用或无法写入，请检查已有窗口及数据目录权限。");
        return 1;
    }
    Editor editor(dir + "/notes.json");
    editor.show();
    return app.exec();
}
