#include <QApplication>
#include "signwidget.h"

int main(int argc, char *argv[])
{
    QApplication a(argc, argv);

    SignWidget w;
    w.show();

    return a.exec();
}
