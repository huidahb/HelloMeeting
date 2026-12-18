#include "AgoraEngine.h"

#include "AgoraBase.h"
#include "AgoraMediaBase.h"
#include "IAgoraRtcEngine.h"

using namespace agora;


// 事件回调：SDK 在内部线程触发，这里只做转发。
class AgoraEngine::EventHandler : public rtc::IRtcEngineEventHandler
{
public:
    explicit EventHandler(AgoraEngine* owner) : m_owner(owner) {}
    void onJoinChannelSuccess(const char* channel, rtc::uid_t uid, int elapsed) override
    {
        Q_UNUSED(channel)
        emit m_owner->joinSucceeded(uid, elapsed);
    }

    void onUserJoined(rtc::uid_t uid, int elapsed) override
    {
        Q_UNUSED(elapsed)
        emit m_owner->remoteUserJoined(uid);
    }

    void onUserOffline(rtc::uid_t uid, rtc::USER_OFFLINE_REASON_TYPE reason) override
    {
        Q_UNUSED(reason)
        emit m_owner->remoteUserOffline(uid);
    }

    void onError(int err, const char* msg) override
    {
        emit m_owner->errorOccurred(err, QString::fromUtf8(msg ? msg : ""));
    }

private:
    AgoraEngine* m_owner;
};

AgoraEngine::AgoraEngine(QObject* parent)
    : QObject(parent)
{
}

AgoraEngine::~AgoraEngine()
{
    leaveChannel();
    stopLocalPreview();

    if (m_engine) {
        m_engine->release();
        m_engine = nullptr;
    }
    delete m_handler;
    m_handler = nullptr;
}

bool AgoraEngine::init(const QString& appId)
{
    if (m_engine)
        return true;

    m_lastError.clear();

    // 初始化引擎
    if (appId.trimmed().isEmpty()) {
        m_lastError = QStringLiteral("App ID 为空");
        return false;
    }

    m_appId = appId.trimmed().toUtf8();

    m_engine = createAgoraRtcEngine();
    if (!m_engine) {
        m_lastError = QStringLiteral("createAgoraRtcEngine 失败");
        return false;
    }

    // 设置事件回调
    m_handler = new EventHandler(this);

    rtc::RtcEngineContext context;
    context.appId = m_appId.constData();
    context.eventHandler = m_handler;
    context.channelProfile = CHANNEL_PROFILE_COMMUNICATION;

    const int rc = m_engine->initialize(context);
    if (rc < 0) {
        m_lastError = QStringLiteral("initialize 失败，错误码 %1").arg(rc);
        m_engine->release();
        m_engine = nullptr;
        delete m_handler;
        m_handler = nullptr;
        return false;
    }

    m_engine->enableAudio();    // 开启音频模块
    return true;
}

bool AgoraEngine::joinChannel(const QString& channel, const QString& token, std::uint32_t uid)
{
    if (!m_engine) {
        m_lastError = QStringLiteral("引擎尚未初始化");
        return false;
    }

    m_channel = channel.toUtf8();
    m_token = token.toUtf8();

    //设置频道属性：通信模式、主播角色、发布音频轨道、订阅音频轨道等
    rtc::ChannelMediaOptions options;
    options.channelProfile = CHANNEL_PROFILE_COMMUNICATION;
    options.clientRoleType = rtc::CLIENT_ROLE_BROADCASTER;
    options.publishMicrophoneTrack = true;
    options.publishCameraTrack = true;    // S3: 发布摄像头视频流给远端
    options.autoSubscribeAudio = true;
    options.autoSubscribeVideo = true;

    const int rc = m_engine->joinChannel(m_token.constData(), m_channel.constData(), uid, options);
    if (rc < 0) {
        m_lastError = QStringLiteral("joinChannel 失败，错误码 %1").arg(rc);
        return false;
    }
    return true;
}

bool AgoraEngine::startLocalPreview(void* hwnd)
{
    if (!m_engine) {
        m_lastError = QStringLiteral("引擎尚未初始化");
        return false;
    }

    if (!hwnd) {
        m_lastError = QStringLiteral("视频窗口句柄为空");
        return false;
    }

    //先开视频模块，再绑定窗口，最后启动预览。
    m_engine->enableVideo();

    rtc::VideoCanvas canvas;
    canvas.uid = 0;                              // 0 表示本地预览，而非远端 uid
    canvas.view = hwnd;                          
    canvas.renderMode = media::base::RENDER_MODE_HIDDEN;  // 等比填充，超出部分裁切

    const int rc = m_engine->setupLocalVideo(canvas);
    if (rc < 0) {
        m_lastError = QStringLiteral("setupLocalVideo 失败，错误码 %1").arg(rc);
        return false;
    }

    const int prc = m_engine->startPreview();
    if (prc < 0) {
        m_lastError = QStringLiteral("startPreview 失败，错误码 %1（请检查摄像头）").arg(prc);
        return false;
    }

    return true;
}

void AgoraEngine::stopLocalPreview()
{
    if (m_engine)
        m_engine->stopPreview();
}

bool AgoraEngine::setupRemoteVideo(std::uint32_t uid, void* hwnd)
{
    if (!m_engine) {
        m_lastError = QStringLiteral("引擎尚未初始化");
        return false;
    }

    if (!hwnd) {
        m_lastError = QStringLiteral("视频窗口句柄为空");
        return false;
    }

    rtc::VideoCanvas canvas;
    canvas.uid = uid;                              // 远端用户的 uid，区别于本地的 0
    canvas.view = hwnd;
    canvas.renderMode = media::base::RENDER_MODE_HIDDEN;

    const int rc = m_engine->setupRemoteVideo(canvas);
    if (rc < 0) {
        m_lastError = QStringLiteral("setupRemoteVideo 失败，错误码 %1").arg(rc);
        return false;
    }

    return true;
}

void AgoraEngine::leaveChannel()
{
    if (m_engine)
        m_engine->leaveChannel();
}

QString AgoraEngine::sdkVersion() const
{
    if (!m_engine)
        return QString();

    int build = 0;
    const char* version = m_engine->getVersion(&build);
    return QString::fromUtf8(version ? version : "");
}

bool AgoraEngine::muteLocalAudio(bool mute)
{
    if (!m_engine) {
        m_lastError = QStringLiteral("引擎尚未初始化");
        return false;
    }

    const int rc = m_engine->muteLocalAudioStream(mute);
    if (rc < 0) {
        m_lastError = QStringLiteral("muteLocalAudioStream 失败，错误码 %1").arg(rc);
        return false;
    }
    return true;
}

bool AgoraEngine::muteLocalVideo(bool mute)
{
    if (!m_engine) {
        m_lastError = QStringLiteral("引擎尚未初始化");
        return false;
    }

    const int rc = m_engine->muteLocalVideoStream(mute);
    if (rc < 0) {
        m_lastError = QStringLiteral("muteLocalVideoStream 失败，错误码 %1").arg(rc);
        return false;
    }
    return true;
}
