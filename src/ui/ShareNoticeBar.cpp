#include "ShareNoticeBar.h"

#include <QApplication>
#include <QHBoxLayout>
#include <QLabel>
#include <QPushButton>
#include <QScreen>

ShareNoticeBar::ShareNoticeBar(QWidget* parent)
    : QWidget(parent, Qt::Tool | Qt::FramelessWindowHint | Qt::WindowStaysOnTopHint)
{
    setObjectName(QStringLiteral("shareNoticeBar"));
    setAttribute(Qt::WA_TranslucentBackground);   // 让样式表圆角生效
    setAttribute(Qt::WA_ShowWithoutActivating);   // 显示时不抢输入焦点

    m_text = new QLabel(this);
    m_text->setObjectName(QStringLiteral("shareNoticeText"));

    m_stopButton = new QPushButton(QStringLiteral("停止共享"), this);
    m_stopButton->setObjectName(QStringLiteral("shareNoticeStop"));
    connect(m_stopButton, &QPushButton::clicked, this, &ShareNoticeBar::stopRequested);

    auto* layout = new QHBoxLayout(this);
    layout->setContentsMargins(16, 6, 12, 6);
    layout->setSpacing(12);
    layout->addWidget(m_text);
    layout->addWidget(m_stopButton);
}

void ShareNoticeBar::showNotice(const QString& text)
{
    m_text->setText(text);
    adjustSize();

    // 定位：主屏幕顶部水平居中
    if (const QScreen* screen = QApplication::primaryScreen()) {
        const QRect area = screen->availableGeometry();
        move(area.center().x() - width() / 2, area.top() + 8);
    }
    show();
    raise();
}

void ShareNoticeBar::hideNotice()
{
    hide();
}
