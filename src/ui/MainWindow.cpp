#include "MainWindow.h"

#include <QGridLayout>
#include <QLabel>
#include <QVBoxLayout>

MainWindow::MainWindow(QWidget* parent)
    : QWidget(parent)
{
    setWindowTitle("HelloMeeting");
    resize(1200, 760);

    m_status = new QLabel(QStringLiteral("S3: 等待引擎初始化"), this);
    m_status->setAlignment(Qt::AlignCenter);
    m_status->setWordWrap(true);    // 自动换行，避免文字过长超出窗口

    // 本地视频渲染区
    m_videoView = new QWidget(this);
    m_videoView->setMinimumSize(320, 240);
    m_videoView->setStyleSheet(QStringLiteral("background-color: black;"));

    auto* root = new QVBoxLayout(this);
    root->addWidget(m_status);

    // 本地预览 + 远端窗口共用网格
    m_grid = new QGridLayout;
    m_grid->addWidget(m_videoView, 0, 0);
    root->addLayout(m_grid, 1);
}

WId MainWindow::localVideoWinId() const
{
    return m_videoView->winId();
}

WId MainWindow::addRemoteView(std::uint32_t uid)
{
    // 同一用户重复加入时复用已有窗口
    if (auto* existing = m_remoteViews.value(uid, nullptr))
        return existing->winId();

    auto* view = new QWidget(this);
    view->setMinimumSize(320, 240);
    view->setStyleSheet(QStringLiteral("background-color: black;"));

    // 本地占 0 号位，远端从 1 号位起，每行 2 个
    const int index = m_remoteViews.size() + 1;
    m_grid->addWidget(view, index / 2, index % 2);

    m_remoteViews.insert(uid, view);
    view->show();         
    return view->winId();
}

void MainWindow::removeRemoteView(std::uint32_t uid)
{
    auto* view = m_remoteViews.take(uid);
    if (!view)
        return;
    m_grid->removeWidget(view);
    view->deleteLater();
}

void MainWindow::setStatus(const QString& text)
{
    m_status->setText(text);
}
