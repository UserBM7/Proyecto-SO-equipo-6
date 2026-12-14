#include "mainwindow.h"

#include <QApplication>

int main(int argc, char *argv[])
{
    // El diseno usa posiciones fijas para una ventana de 1920x1080.
    // Sin esto, con escala de Windows > 100% Qt agranda todo y la interfaz se encima.
    qputenv("QT_ENABLE_HIGHDPI_SCALING", "0");
    QApplication a(argc, argv);
    MainWindow w;
    w.show();
    return QApplication::exec();
}
