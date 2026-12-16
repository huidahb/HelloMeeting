#include "MainWindow.h"

#include <QLabel>
#include <QVBoxLayout>

MainWindow::MainWindow(QWidget* parent)
    : QWidget(parent)
{
    setWindowTitle("HelloMeeting");
    resize(1200, 760);

    m_status = new QLabel(QStringLiteral("S1: 等待引擎初始化"), this);
    m_status->setAlignment(Qt::AlignCenter);
    m_status->setWordWrap(true);    // 自动换行，避免文字过长超出窗口


    auto* layout = new QVBoxLayout(this);
    layout->addWidget(m_status);
}

void MainWindow::setStatus(const QString& text)
{
    m_status->setText(text);
}
