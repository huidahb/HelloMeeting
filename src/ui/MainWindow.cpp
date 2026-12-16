#include "MainWindow.h"

#include <QLabel>
#include <QVBoxLayout>

MainWindow::MainWindow(QWidget* parent)
    : QWidget(parent)
{
    setWindowTitle("HelloMeeting");
    resize(1200, 760);

    m_status = new QLabel(QStringLiteral("S2: 等待引擎初始化"), this);
    m_status->setAlignment(Qt::AlignCenter);
    m_status->setWordWrap(true);    // 自动换行，避免文字过长超出窗口

    // 本地视频渲染区
    m_videoView = new QWidget(this);
    m_videoView->setMinimumSize(640, 360);
    m_videoView->setStyleSheet(QStringLiteral("background-color: black;"));

    auto* layout = new QVBoxLayout(this);
    layout->addWidget(m_status);
    layout->addWidget(m_videoView, 1); 
}

WId MainWindow::localVideoWinId() const
{
    return m_videoView->winId();
}

void MainWindow::setStatus(const QString& text)
{
    m_status->setText(text);
}
