#include "MainWindow.h"
#include <QLabel>
#include <QVBoxLayout>

MainWindow::MainWindow(QWidget* parent)
    : QWidget(parent)
{
    setWindowTitle("HelloMeeting");
    resize(1200, 760);

    auto* hint = new QLabel("S0: 骨架已跑通", this);
    hint->setAlignment(Qt::AlignCenter);

    auto* layout = new QVBoxLayout(this);
    layout->addWidget(hint);
}
