#pragma once

#include <QWidget>

class QLabel;
class QPushButton;

// 共享屏幕期间的悬浮提示条：置顶显示在屏幕顶部居中，告知"正在共享"并可停止共享。
// （腾讯会议同款交互：共享屏幕时主窗口最小化，由悬浮条提供提示与操作入口）
class ShareNoticeBar : public QWidget
{
    Q_OBJECT
public:
    explicit ShareNoticeBar(QWidget* parent = nullptr);

    void showNotice(const QString& text);   // 显示提示条并定位到主屏幕顶部居中
    void hideNotice();                      // 隐藏提示条

signals:
    void stopRequested();   // 用户点击「停止共享」

private:
    QLabel* m_text = nullptr;
    QPushButton* m_stopButton = nullptr;
};
