#include "dashboard.h"
#include <QApplication>

int main(int argc, char **argv)
{
    QApplication app(argc, argv);
    app.setOrganizationName("QtPractice");
    app.setApplicationName("Skyline");
    Dashboard window;
    window.show();
    return app.exec();
}
