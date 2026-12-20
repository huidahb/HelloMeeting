#include "MainWindow.h"

#include <QHBoxLayout>
#include <QLabel>
#include <QVBoxLayout>

#include "BottomBar.h"
#include "TitleBar.h"

MainWindow::MainWindow(QWidget* parent)
    : FramelessWindow(parent)
{
    setWindowTitle("HelloMeeting");
    resize(1200, 760);

    m_titleBar = new TitleBar(this);
    m_bottomBar = new BottomBar(this);

    m_status = new QLabel(QStringLiteral("S7: 等待引擎初始化"), this);
    m_status->setAlignment(Qt::AlignCenter);
    m_status->setWordWrap(true);

    // 大窗：本地预览
    m_bigView = new QWidget(this);
    m_bigView->setObjectName(QStringLiteral("bigView"));
    m_bigView->setMinimumSize(480, 360);

    // 左侧远端小窗列表容器
    auto* remoteList = new QWidget(this);
    remoteList->setFixedWidth(240);
    m_remoteListLayout = new QVBoxLayout(remoteList);
    m_remoteListLayout->setAlignment(Qt::AlignTop);
    m_remoteListLayout->setContentsMargins(4, 4, 4, 4);
    m_remoteListLayout->setSpacing(4);

    // 中央：左小窗列表 + 右大窗
    auto* center = new QHBoxLayout;
    center->addWidget(remoteList);
    center->addWidget(m_bigView, 1);

    // 整体：标题栏 + 状态栏 + 中央 + 底部栏
    auto* root = new QVBoxLayout(this);
    root->setContentsMargins(0, 0, 0, 0);
    root->setSpacing(0);
    root->addWidget(m_titleBar);
    root->addWidget(m_status);
    root->addLayout(center, 1);
    root->addWidget(m_bottomBar);

    connect(m_titleBar, &TitleBar::closeRequested, this, &MainWindow::close);
    connect(m_bottomBar, &BottomBar::endMeetingRequested, this, &MainWindow::close);

    // 麦克风 / 摄像头：信号直连转发（信号连信号，无需中转槽）。
    connect(m_bottomBar, &BottomBar::micToggled, this, &MainWindow::micMuteRequested);
    connect(m_bottomBar, &BottomBar::cameraToggled, this, &MainWindow::cameraMuteRequested);

    // 共享按钮：根据当前是否在共享，决定发"开始"还是"停止"。
    connect(m_bottomBar, &BottomBar::shareToggled, this, &MainWindow::onShareToggled);
}

WId MainWindow::localVideoWinId() const
{
    return m_bigView->winId();
}

WId MainWindow::addRemoteView(std::uint32_t uid)
{
    // 同一用户重复加入时复用已有窗口
    const auto existing = m_remoteViews.constFind(uid);
    if (existing != m_remoteViews.constEnd())
        return existing->videoArea->winId();

    RemoteView view;

    view.container = new QWidget(this);
    view.container->setObjectName(QStringLiteral("remoteView"));
    view.container->setFixedSize(220, 178);
    m_remoteListLayout->addWidget(view.container);

    // 渲染区：声网绑定 videoArea 的 winId，与下方 ID 条分开（原生渲染层会盖住 Qt 控件）
    view.videoArea = new QWidget(view.container);
    view.videoArea->setObjectName(QStringLiteral("remoteVideoArea"));
    view.videoArea->setGeometry(0, 0, 220, 156);

    // "已关闭摄像头"占位：渲染解除后显示，恢复渲染前隐藏
    view.offHint = new QLabel(QStringLiteral("已关闭摄像头"), view.videoArea);
    view.offHint->setObjectName(QStringLiteral("remoteOffHint"));
    view.offHint->setAlignment(Qt::AlignCenter);
    view.offHint->setGeometry(view.videoArea->rect());
    view.offHint->hide();

    // 常驻 ID 条
    auto* idLabel = new QLabel(QString::number(uid), view.container);
    idLabel->setObjectName(QStringLiteral("remoteIdLabel"));
    idLabel->setAlignment(Qt::AlignCenter);
    idLabel->setGeometry(0, 156, 220, 22);

    m_remoteViews.insert(uid, view);
    view.container->show();
    return view.videoArea->winId();
}

void MainWindow::removeRemoteView(std::uint32_t uid)
{
    const auto it = m_remoteViews.constFind(uid);
    if (it == m_remoteViews.constEnd())
        return;
    m_remoteListLayout->removeWidget(it->container);
    it->container->deleteLater();
    m_remoteViews.erase(it);
}

void MainWindow::setRemoteCameraOff(std::uint32_t uid, bool off)
{
    const auto it = m_remoteViews.constFind(uid);
    if (it != m_remoteViews.constEnd())
        it->offHint->setVisible(off);
}

void MainWindow::onShareToggled()
{
    if (!m_sharing)
        emit shareScreenRequested();
    else
        emit stopShareRequested();
}

void MainWindow::setSharing(bool sharing)
{
    m_sharing = sharing;
    m_bottomBar->setSharing(sharing);
}

void MainWindow::setMicMuted(bool muted)
{
    m_bottomBar->setMicMuted(muted);
}

void MainWindow::setCameraMuted(bool muted)
{
    m_bottomBar->setCameraMuted(muted);
}

void MainWindow::setCameraButtonEnabled(bool enabled)
{
    m_bottomBar->setCameraButtonEnabled(enabled);
}

void MainWindow::clearLocalVideo()
{
    // SDK 停止推帧后，最后一帧仍留在窗口表面，SDK 不会主动擦除；
    // 强制 Qt 重绘，用黑底（qss #bigView）覆盖残留帧。
    m_bigView->repaint();
}

void MainWindow::setStatus(const QString& text)
{
    m_status->setText(text);
}
