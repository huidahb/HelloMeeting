#include <QApplication>
#include "ui/MainWindow.h"

int main(int argc, char* argv[])
{
    //看一下豆包最新的上两条内容，还没完全搞明白
    QApplication app(argc, argv);
    MainWindow w;
    w.show();
    return app.exec();
}
