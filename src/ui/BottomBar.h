#pragma once

#include <QWidget>

class QToolButton;
class QPushButton;

// 底部工具栏：静音 / 摄像头 / 共享屏幕 / 结束会议。
// 只负责 UI 与按钮状态切换，不接触声网逻辑；通过信号通知上层。
class BottomBar : public QWidget
{
    Q_OBJECT
public:
    explicit BottomBar(QWidget* parent = nullptr);

    // 由上层调用，更新按钮的"开/关"视觉状态（不触发信号）。
    void setMicMuted(bool muted);
    void setCameraMuted(bool muted);
    void setSharing(bool sharing);
    void setCameraButtonEnabled(bool enabled);   // 共享期间禁用摄像头按钮（共享与摄像头互斥）

signals:
    void micToggled(bool muted);       // 用户点了麦克风，muted=点击后的状态
    void cameraToggled(bool muted);    // 用户点了摄像头，muted=点击后的状态
    void shareToggled();               // 用户点了共享（开始/停止由上层判断）
    void endMeetingRequested();        // 用户点"结束会议"

private:
    QToolButton* m_micButton = nullptr;
    QToolButton* m_cameraButton = nullptr;
    QToolButton* m_shareButton = nullptr;
    QPushButton* m_endButton = nullptr;
};
