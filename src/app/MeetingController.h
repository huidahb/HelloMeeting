#pragma once

#include <QObject>
#include <QString>
#include <QTimer>
#include <cstdint>

class AgoraEngine;
class MainWindow;
class ShareNoticeBar;

// 装配器（Controller）：负责 UI 与引擎之间的信号接线、共享/摄像头互斥状态机、
// 断线重连提示与超时兜底。main 只负责创建对象与启动流程。
class MeetingController : public QObject
{
    Q_OBJECT

public:
    MeetingController(MainWindow& window, AgoraEngine& engine, ShareNoticeBar& noticeBar,
                      QObject* parent = nullptr);

    // 初始化引擎并入会（入会默认关麦克风与摄像头）。失败时仅状态栏提示，不中断窗口运行。
    void start(const QString& appId, const QString& channel, const QString& token, std::uint32_t uid);

private:
    // ---- 信号处理（原 main.cpp 中各 connect 的长 lambda 体） ----
    void handleRemoteUserJoined(std::uint32_t uid);
    void handleRemoteCameraToggled(std::uint32_t uid, bool muted);
    void handleMicMute(bool muted);
    void handleCameraMute(bool muted);
    void handleShareScreen();
    void handleStopShare();
    void handleReconnecting();
    void handleConnectionRecovered();
    void handleConnectionFailed();
    void handleReconnectTimeout();
    void handleJoinSucceeded(std::uint32_t joinedUid, int elapsedMs);

    MainWindow& m_window;
    AgoraEngine& m_engine;
    ShareNoticeBar& m_noticeBar;

    QString m_channel;                     // 本次入会频道（状态栏提示用）
    bool m_previewOk = false;              // 本地渲染绑定结果
    bool m_cameraMuted = true;             // 当前摄像头是否关闭（入会默认关闭）
    bool m_cameraMutedBeforeShare = true;  // 共享前的摄像头状态快照
    bool m_reconnecting = false;           // 是否处于"已提示正在重连"状态
    QTimer m_reconnectTimer;               // 重连超时兜底
};
