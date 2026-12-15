#include <QApplication>
#include "MainWindow.h"
#include "Theme.h"

int main(int argc, char* argv[]) {
    QApplication app(argc, argv);
    applyTheme(app);
    MainWindow w;
    w.showMaximized();
    return app.exec();
}
