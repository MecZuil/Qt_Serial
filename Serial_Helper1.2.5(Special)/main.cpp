#include "mainwindow.h"

#include <QApplication>
#include <QFile>

int main(int argc, char *argv[])
{
    QApplication a(argc, argv);
    QFile file(":/style.qss");
    if(file.exists()){
        file.open(QFile::ReadOnly);
        QString styleqss = QLatin1String(file.readAll());
        qApp->setStyleSheet(styleqss);
        file.close();
    }
    MainWindow w;
    w.show();
    w.first_check();
    //w.on_pushButton_checkserial_2_clicked();
    //w.on_pushButton_openserial_clicked();

    return a.exec();
}
