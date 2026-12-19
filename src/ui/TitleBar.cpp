#include "TitleBar.h"

#include <QHBoxLayout>
#include <QLabel>
#include <QMouseEvent>
#include <QPixmap>
#include <QPushButton>
#include <QWindow>

namespace {

constexpr int kButtonSize = 32;
constexpr int kTitleBarHeight = 42;

// 创建标题栏按钮：图标 + hover 时换图标并加深背景。
QPushButton* makeTitleButton(const QString& iconPath, const QString& hoverIconPath, QWidget* parent)
{
    auto* btn = new QPushButton(parent);
    btn->setFixedSize(kButtonSize, kButtonSize);
    btn->setStyleSheet(QStringLiteral("QPushButton{border:none;background-image:url(%1);}"
                                      "QPushButton:hover{background-color:rgb(99,99,99);background-image:url(%2);}")
                           .arg(iconPath, hoverIconPath));
    return btn;
}

}  // namespace

TitleBar::TitleBar(QWidget* parent)
    : QWidget(parent)
{
    setFixedHeight(kTitleBarHeight);
    setAttribute(Qt::WA_StyledBackground); 
    setStyleSheet(QStringLiteral("background-color:rgb(54,54,54);"));

    auto* logo = new QLabel(this);
    logo->setFixedSize(32, 32);
    logo->setPixmap(QPixmap(QStringLiteral(":/titlebar/logo.png"))
                        .scaled(32, 32, Qt::KeepAspectRatio, Qt::SmoothTransformation));

    auto* title = new QLabel(QStringLiteral("HelloMeeting"), this);
    title->setStyleSheet(QStringLiteral("QLabel{font-family:'Microsoft YaHei';font-size:16px;"
                                        "color:#BDC8E2;background-color:transparent;}"));

    auto* minButton = makeTitleButton(QStringLiteral(":/titlebar/min.svg"),
                                      QStringLiteral(":/titlebar/min_hover.svg"), this);
    m_maxButton = makeTitleButton(QStringLiteral(":/titlebar/maximize.svg"),
                                  QStringLiteral(":/titlebar/maximize_hover.svg"), this);
    auto* closeButton = makeTitleButton(QStringLiteral(":/titlebar/close.svg"),
                                        QStringLiteral(":/titlebar/close_hover.svg"), this);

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

    // 最大化/还原时切换按钮图标。
    const QString icon = maximized ? QStringLiteral(":/titlebar/maximize.svg")
                                   : QStringLiteral(":/titlebar/restore.svg");
    const QString hover = maximized ? QStringLiteral(":/titlebar/maximize_hover.svg")
                                    : QStringLiteral(":/titlebar/restore_hover.svg");
    m_maxButton->setStyleSheet(QStringLiteral("QPushButton{border:none;background-image:url(%1);}"
                                              "QPushButton:hover{background-color:rgb(99,99,99);background-image:url(%2);}")
                                   .arg(icon, hover));
}
