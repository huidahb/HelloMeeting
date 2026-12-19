#include "BottomBar.h"

#include <QHBoxLayout>
#include <QIcon>
#include <QPushButton>
#include <QSize>
#include <QToolButton>

namespace {

// 创建带图标+文字的底部工具按钮（可选中，图标在文字上方）。
QToolButton* makeToolButton(const QString& text, const QString& iconPath, QWidget* parent)
{
    auto* btn = new QToolButton(parent);
    btn->setText(text);
    btn->setIcon(QIcon(iconPath));
    btn->setIconSize(QSize(32, 32));
    btn->setToolButtonStyle(Qt::ToolButtonTextUnderIcon);  // 图标在上、文字在下
    btn->setCheckable(true);
    btn->setFixedSize(72, 52);
    btn->setStyleSheet(QStringLiteral(
        "QToolButton{border:none;color:#333333;font-size:13px;}"
        "QToolButton:hover{background-color:rgba(0,0,0,40);border-radius:6px;}"
        "QToolButton:checked{background-color:rgba(0,0,0,60);border-radius:6px;}"));
    return btn;
}

}  // namespace

BottomBar::BottomBar(QWidget* parent)
    : QWidget(parent)
{
    setFixedHeight(64);
    setAttribute(Qt::WA_StyledBackground);
    setStyleSheet(QStringLiteral("background-color:rgb(230,240,250);"));

    m_micButton = makeToolButton(QStringLiteral("静音"), QStringLiteral(":/bottombar/microfeng_open.svg"), this);
    m_cameraButton = makeToolButton(QStringLiteral("关闭摄像头"), QStringLiteral(":/bottombar/camera_open.svg"), this);
    m_shareButton = makeToolButton(QStringLiteral("共享屏幕"), QStringLiteral(":/bottombar/screen_share.svg"), this);

    m_endButton = new QPushButton(QStringLiteral("结束会议"), this);
    m_endButton->setFixedSize(96, 40);
    m_endButton->setStyleSheet(QStringLiteral(
        "QPushButton{background-color:rgb(230,230,230);color:rgb(220,40,40);border-radius:6px;font-size:14px;}"
        "QPushButton:hover{background-color:rgb(240,200,200);}"));

    auto* layout = new QHBoxLayout(this);
    layout->addStretch();
    layout->addWidget(m_micButton);
    layout->addWidget(m_cameraButton);
    layout->addWidget(m_shareButton);
    layout->addStretch();
    layout->addWidget(m_endButton);
    layout->addStretch();

    // checkable 的 QToolButton 被点击时会自动翻转状态，clicked(bool) 携带翻转后的状态。
    connect(m_micButton, &QToolButton::clicked, this, [this](bool checked) {
        setMicMuted(checked);
        emit micToggled(checked);
    });
    connect(m_cameraButton, &QToolButton::clicked, this, [this](bool checked) {
        setCameraMuted(checked);
        emit cameraToggled(checked);
    });
    connect(m_shareButton, &QToolButton::clicked, this, &BottomBar::shareToggled);
    connect(m_endButton, &QPushButton::clicked, this, &BottomBar::endMeetingRequested);
}

void BottomBar::setMicMuted(bool muted)
{
    m_micButton->setChecked(muted);
    m_micButton->setText(muted ? QStringLiteral("取消静音") : QStringLiteral("静音"));
    m_micButton->setIcon(QIcon(muted ? QStringLiteral(":/bottombar/microfeng_close.svg")
                                     : QStringLiteral(":/bottombar/microfeng_open.svg")));
}

void BottomBar::setCameraMuted(bool muted)
{
    m_cameraButton->setChecked(muted);
    m_cameraButton->setText(muted ? QStringLiteral("打开摄像头") : QStringLiteral("关闭摄像头"));
    m_cameraButton->setIcon(QIcon(muted ? QStringLiteral(":/bottombar/camera_close.svg")
                                        : QStringLiteral(":/bottombar/camera_open.svg")));
}

void BottomBar::setSharing(bool sharing)
{
    m_shareButton->setChecked(sharing);
    m_shareButton->setText(sharing ? QStringLiteral("停止共享") : QStringLiteral("共享屏幕"));
}
