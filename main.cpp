#include <QApplication>
#include "mainwindow.h"

int main(int argc, char *argv[])
{
    QApplication a(argc, argv);
    MainWindow w;
    w.setWindowTitle("EmbedAI_Studio");
    w.resize(600, 500);
    w.show();
    return a.exec();
}
