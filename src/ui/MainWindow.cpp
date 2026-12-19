#include "MainWindow.h"

#include <QGridLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QPushButton>
#include <QVBoxLayout>

MainWindow::MainWindow(QWidget* parent)
    : QWidget(parent)
{
    setWindowTitle("HelloMeeting");
    resize(1200, 760);

    m_status = new QLabel(QStringLiteral("S4: 等待引擎初始化"), this);
    m_status->setAlignment(Qt::AlignCenter);
    m_status->setWordWrap(true);    // 自动换行，避免文字过长超出窗口

    // 控制按钮行：麦克风 / 摄像头 / 屏幕共享
    m_micButton = new QPushButton(QStringLiteral("静音"), this);
    m_cameraButton = new QPushButton(QStringLiteral("关闭摄像头"), this);
    m_shareButton = new QPushButton(QStringLiteral("共享屏幕"), this);
    auto* controls = new QHBoxLayout;
    controls->addWidget(m_micButton);
    controls->addWidget(m_cameraButton);
    controls->addWidget(m_shareButton);
    controls->addStretch();

    connect(m_micButton, &QPushButton::clicked, this, &MainWindow::onMicClicked);
    connect(m_cameraButton, &QPushButton::clicked, this, &MainWindow::onCameraClicked);
    connect(m_shareButton, &QPushButton::clicked, this, &MainWindow::onShareClicked);

    // 本地视频渲染区
    m_videoView = new QWidget(this);
    m_videoView->setMinimumSize(320, 240);
    m_videoView->setStyleSheet(QStringLiteral("background-color: black;"));

    auto* root = new QVBoxLayout(this);
    root->addWidget(m_status);
    root->addLayout(controls);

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

void MainWindow::onMicClicked()
{
    m_micMuted = !m_micMuted;
    m_micButton->setText(m_micMuted ? QStringLiteral("取消静音") : QStringLiteral("静音"));
    emit micMuteRequested(m_micMuted);
}

void MainWindow::onCameraClicked()
{
    m_cameraMuted = !m_cameraMuted;
    m_cameraButton->setText(m_cameraMuted ? QStringLiteral("打开摄像头") : QStringLiteral("关闭摄像头"));
    emit cameraMuteRequested(m_cameraMuted);
}

void MainWindow::onShareClicked()
{
    if (!m_sharing)
        emit shareScreenRequested();
    else
        emit stopShareRequested();
}

void MainWindow::setSharing(bool sharing)
{
    m_sharing = sharing;
    m_shareButton->setText(sharing ? QStringLiteral("停止共享") : QStringLiteral("共享屏幕"));
}

void MainWindow::setStatus(const QString& text)
{
    m_status->setText(text);
}
