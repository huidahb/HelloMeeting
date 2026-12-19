#include "TitleBar.h"

#include <QHBoxLayout>
#include <QLabel>
#include <QMouseEvent>
#include <QPixmap>
#include <QPushButton>
#include <QSize>
#include <QWindow>

namespace {

constexpr int kButtonSize = 32;
constexpr int kTitleBarHeight = 42;

// 创建标题栏窗口控制按钮：图标用 QIcon 设置，边框与悬停背景交给 style.qss。
QPushButton* makeTitleButton(const QIcon& icon, QWidget* parent)
{
    auto* btn = new QPushButton(parent);
    btn->setFixedSize(kButtonSize, kButtonSize);
    btn->setIcon(icon);
    btn->setIconSize(QSize(32, 32));
    return btn;
}

}  // namespace

TitleBar::TitleBar(QWidget* parent)
    : QWidget(parent)
{
    setObjectName(QStringLiteral("titleBar"));
    setFixedHeight(kTitleBarHeight);
    setAttribute(Qt::WA_StyledBackground);

    auto* logo = new QLabel(this);
    logo->setFixedSize(32, 32);
    logo->setPixmap(QPixmap(QStringLiteral(":/titlebar/logo.png"))
                        .scaled(32, 32, Qt::KeepAspectRatio, Qt::SmoothTransformation));

    auto* title = new QLabel(QStringLiteral("HelloMeeting"), this);
    title->setObjectName(QStringLiteral("titleLabel"));

    // 预存两个图标，供最大化/还原时切换。
    m_maximizeIcon = QIcon(QStringLiteral(":/titlebar/maximize.svg"));
    m_restoreIcon = QIcon(QStringLiteral(":/titlebar/restore.svg"));

    auto* minButton = makeTitleButton(QIcon(QStringLiteral(":/titlebar/min.svg")), this);
    m_maxButton = makeTitleButton(m_maximizeIcon, this);
    auto* closeButton = makeTitleButton(QIcon(QStringLiteral(":/titlebar/close.svg")), this);

    auto* layout = new QHBoxLayout(this);
    layout->setContentsMargins(8, 0, 8, 0);
    layout->setSpacing(4);
    layout->addWidget(logo);
    layout->addSpacing(8);
    layout->addWidget(title);
    layout->addStretch();
    layout->addWidget(minButton);
    layout->addWidget(m_maxButton);
    layout->addWidget(closeButton);

    connect(minButton, &QPushButton::clicked, this, [this] { window()->showMinimized(); });
    connect(m_maxButton, &QPushButton::clicked, this, &TitleBar::onMaximizeClicked);
    connect(closeButton, &QPushButton::clicked, this, &TitleBar::closeRequested);
}

void TitleBar::mousePressEvent(QMouseEvent* event)
{
    if (event->button() == Qt::LeftButton) {
        // Qt 5.15+ 官方推荐的无边框窗口拖动方式，比老式 SendMessage 更干净。
        if (auto* handle = window()->windowHandle())
            handle->startSystemMove();
    }
}

void TitleBar::mouseDoubleClickEvent(QMouseEvent* event)
{
    if (event->button() == Qt::LeftButton)
        onMaximizeClicked();
}

void TitleBar::onMaximizeClicked()
{
    const bool maximized = window()->isMaximized();
    if (maximized)
        window()->showNormal();
    else
        window()->showMaximized();

    // 点击前已最大化 -> 即将还原 -> 显示"最大化"图标；反之显示"还原"图标。
    m_maxButton->setIcon(maximized ? m_maximizeIcon : m_restoreIcon);
}
