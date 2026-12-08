#include "MainWindow.h"

#include <QApplication>

int main(int argc, char *argv[])
{
    QApplication::setAttribute(Qt::AA_EnableHighDpiScaling);
    QApplication::setAttribute(Qt::AA_UseHighDpiPixmaps);
    QApplication app(argc, argv);
    QApplication::setApplicationName(QStringLiteral("校园智能快递柜"));

#ifdef CAMPUS_LOCKER_WITH_SERVICE
    MainWindow window(makeLockerServicePort);
#else
    MainWindow window;
#endif
    window.show();
    return QApplication::exec();
}
