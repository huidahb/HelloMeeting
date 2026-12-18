#pragma once

#include <QHash>
#include <QWidget>
#include <cstdint>

class QLabel;
class QGridLayout;
class QPushButton;

class MainWindow : public QWidget
{
    Q_OBJECT
public:
    explicit MainWindow(QWidget* parent = nullptr);

    // 本地视频渲染区域的原生窗口句柄，供声网 SDK 渲染。
    WId localVideoWinId() const;

    // 新增远端视频窗口，返回其原生句柄；uid 已存在时返回已有句柄。
    WId addRemoteView(std::uint32_t uid);
    // 移除远端视频窗口。
    void removeRemoteView(std::uint32_t uid);

public slots:
    void setStatus(const QString& text);

signals:
    void micMuteRequested(bool muted);      // 用户点击麦克风按钮后的请求
    void cameraMuteRequested(bool muted);   // 用户点击摄像头按钮后的请求

private slots:
    void onMicClicked();
    void onCameraClicked();

private:
    QLabel* m_status = nullptr;
    QWidget* m_videoView = nullptr;                 // 本地预览
    QGridLayout* m_grid = nullptr;                  // 视频网格布局
    QHash<std::uint32_t, QWidget*> m_remoteViews;   // uid -> 远端窗口

    QPushButton* m_micButton = nullptr;
    QPushButton* m_cameraButton = nullptr;
    bool m_micMuted = false;      // 当前是否已静音
    bool m_cameraMuted = false;   // 当前是否已停止发视频
};
