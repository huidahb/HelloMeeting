#pragma once

#include <QHash>
#include <cstdint>

#include "FramelessWindow.h"

class QLabel;
class QVBoxLayout;
class TitleBar;
class BottomBar;

// 主窗口：无边框窗口，布局为「标题栏 + 状态栏 + 左小窗列表/右大窗 + 底部栏」。
// 只负责组装界面与转发信号，声网逻辑仍留在 AgoraEngine。
class MainWindow : public FramelessWindow
{
    Q_OBJECT
public:
    explicit MainWindow(QWidget* parent = nullptr);

    WId localVideoWinId() const;             // 大窗（本地预览）的原生句柄
    WId addRemoteView(std::uint32_t uid);    // 在左侧列表新增远端小窗，返回句柄
    void removeRemoteView(std::uint32_t uid);

public slots:
    void setStatus(const QString& text);
    void setSharing(bool sharing);           // 更新共享按钮状态（由装配层调用）
    void setMicMuted(bool muted);            // 同步底部栏麦克风按钮状态（由装配层调用）
    void setCameraMuted(bool muted);         // 同步底部栏摄像头按钮状态（由装配层调用）
    void setCameraButtonEnabled(bool enabled);   // 共享期间禁用/恢复摄像头按钮
    void setRemoteCameraOff(std::uint32_t uid, bool off);   // 远端小窗显示/隐藏"已关闭摄像头"占位
    void clearLocalVideo();          // 强制重绘本地大窗，用黑底覆盖 SDK 停止推帧后的残留画面

signals:
    void micMuteRequested(bool muted);
    void cameraMuteRequested(bool muted);
    void shareScreenRequested();
    void stopShareRequested();

private slots:
    void onShareToggled();

private:
    // 远端小窗三件套：渲染区 + 下方 ID 条 + "已关闭摄像头"占位文字
    struct RemoteView {
        QWidget* container = nullptr;   // 小窗整体（渲染区 + ID 条）
        QWidget* videoArea = nullptr;   // 视频渲染区（声网绑定 winId）
        QLabel* offHint = nullptr;      // "已关闭摄像头"占位（默认隐藏）
    };

    TitleBar* m_titleBar = nullptr;
    BottomBar* m_bottomBar = nullptr;
    QLabel* m_status = nullptr;

    QWidget* m_bigView = nullptr;                    // 大窗（本地预览）
    QVBoxLayout* m_remoteListLayout = nullptr;       // 左侧远端小窗列表
    QHash<std::uint32_t, RemoteView> m_remoteViews;  // uid -> 远端小窗

    bool m_sharing = false;                         // 当前是否正在共享
};
