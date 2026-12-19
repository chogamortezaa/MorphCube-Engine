#include <QApplication>
#include "editor/MainWindow.h"

int main(int argc, char *argv[])
{
    QApplication app(argc, argv);
    QApplication::setApplicationName("MorphCube");
    QApplication::setOrganizationName("MorphCube");

    MainWindow window;
    window.show();
    return app.exec();
}
