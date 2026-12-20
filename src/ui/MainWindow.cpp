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
    if (auto* existing = m_remoteViews.value(uid, nullptr))
        return existing->winId();

    auto* view = new QWidget(this);
    view->setObjectName(QStringLiteral("remoteView"));
    view->setFixedSize(220, 160);
    m_remoteListLayout->addWidget(view);

    m_remoteViews.insert(uid, view);
    view->show();
    return view->winId();
}

void MainWindow::removeRemoteView(std::uint32_t uid)
{
    auto* view = m_remoteViews.take(uid);
    if (!view)
        return;
    m_remoteListLayout->removeWidget(view);
    view->deleteLater();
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

void MainWindow::setStatus(const QString& text)
{
    m_status->setText(text);
}
