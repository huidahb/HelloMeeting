#pragma once

#include <QByteArray>
#include <QImage>
#include <QObject>
#include <QString>
#include <QVector>
#include <cstdint>

namespace agora {
namespace rtc {
class IRtcEngine;
}
}

// 声网引擎封装。UI 层只与本类交互，不接触任何 SDK 类型。
// 职责：创建 / 初始化 / 本地预览 / 远端渲染 / 加入频道 / 离开频道 / 麦克风摄像头开关 / 屏幕共享 / 销毁。
class AgoraEngine : public QObject
{
    Q_OBJECT
public:
    explicit AgoraEngine(QObject* parent = nullptr);
    ~AgoraEngine() override;

    // 创建引擎并初始化。appId 为空时返回 false。
    bool init(const QString& appId);

    // 加入频道。调试模式下 token 可留空；安全模式必须填。
    bool joinChannel(const QString& channel, const QString& token, std::uint32_t uid);

    // 启动本地预览渲染到 hwnd。screen=true 预览本地屏幕共享流（需先 startScreenShare），
    // 否则预览摄像头（会启动摄像头采集）。
    bool startLocalPreview(void* hwnd, bool screen = false);

    // 只把渲染窗口绑定到本地视频源，不启动预览。
    // 用于"摄像头保持关闭但要切回摄像头渲染"的场景（停止共享后恢复黑屏画面）。
    bool bindLocalView(void* hwnd, bool screen = false);

    // 解除本地渲染绑定（画面清空，露出窗口底色）。关闭摄像头时调用，清除定格画面。
    void clearLocalView();

    // 把远端用户 uid 的视频画面渲染到 hwnd 指定的窗口。
    bool setupRemoteVideo(std::uint32_t uid, void* hwnd);

    // 取消远端视频渲染（画面清空，露出窗口底色）。远端关闭摄像头时调用。
    bool clearRemoteVideo(std::uint32_t uid);

    // 停止本地预览。screen=true 停止屏幕流预览，否则停止摄像头预览。离开频道或析构前调用。
    void stopLocalPreview(bool screen = false);

    // 启用/禁用本地麦克风设备。false 时停止采集，远端也听不到。
    bool enableLocalAudio(bool enabled);

    // 启用/禁用本地摄像头设备。false 时停止采集（摄像头灯灭），本地预览黑屏。
    bool enableLocalVideo(bool enabled);

    // 可共享的屏幕 / 窗口源信息
    struct ScreenSourceInfo {
        enum class Type { Screen, Window };
        Type type = Type::Screen;
        std::int64_t id = 0;
        QString name;
        QImage thumbnail;   // 源缩略图（未抓到则为空图）
    };

    // 枚举可共享的屏幕和窗口
    QVector<ScreenSourceInfo> screenSources() const;

    // 开始共享屏幕 / 窗口。id 为源 ID，isWindow=true 表示共享窗口。
    bool startScreenShare(std::int64_t id, bool isWindow);

    // 停止共享，恢复发布摄像头
    bool stopScreenShare();

    // 手动重连：用上次入会的频道/Token/uid 重新入会（断线超时兜底）。
    bool rejoinChannel();

    void leaveChannel();

    // SDK 版本号；未初始化时返回空串。
    QString sdkVersion() const;

    QString lastError() const { return m_lastError; }

signals:
    void statusChanged(const QString& text);
    void joinSucceeded(std::uint32_t uid, int elapsedMs);
    void errorOccurred(int code, const QString& message);
    void remoteUserJoined(std::uint32_t uid);
    void remoteUserOffline(std::uint32_t uid);
    void remoteCameraToggled(std::uint32_t uid, bool muted);  // 远端关闭(muted=true)/重开摄像头

    // 断线重连：SDK 会自动重连，这些信号只用于 UI 提示与超时兜底
    void connectionReconnecting();          // 网络中断，SDK 开始自动重连
    void connectionLost();                  // 10 秒内未能重新入会（SDK 仍继续尝试）
    void connectionRecovered();             // 连接恢复（首次连接成功也会触发）
    void connectionFailed();                // 重连彻底失败（SDK 停止重连，约 20 分钟后）
    void connectionDisconnected();          // 连接已断开（含主动 leave 与手动重连的中间态）
    void rejoinSucceeded(std::uint32_t uid, int elapsedMs);   // SDK 自动重连成功重新入会

private:
    class EventHandler;

    agora::rtc::IRtcEngine* m_engine = nullptr;
    EventHandler* m_handler = nullptr;

    QByteArray m_appId;
    QByteArray m_token;
    QByteArray m_channel;
    std::uint32_t m_uid = 0;
    bool m_pendingRejoin = false;   // 手动重连：leave 后等待 DISCONNECTED 再重新 join

    QString m_lastError;
};
