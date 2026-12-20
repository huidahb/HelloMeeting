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

    void onRemoteVideoStateChanged(rtc::uid_t uid, rtc::REMOTE_VIDEO_STATE state,
                                   rtc::REMOTE_VIDEO_STATE_REASON reason, int elapsed) override
    {
        Q_UNUSED(elapsed)
        // 只处理"远端用户关闭/重开摄像头"，网络卡顿等其他状态变化不处理
        if (state == rtc::REMOTE_VIDEO_STATE_STOPPED
            && reason == rtc::REMOTE_VIDEO_STATE_REASON_REMOTE_MUTED)
            emit m_owner->remoteCameraToggled(uid, true);
        else if (state == rtc::REMOTE_VIDEO_STATE_DECODING
                 && reason == rtc::REMOTE_VIDEO_STATE_REASON_REMOTE_UNMUTED)
            emit m_owner->remoteCameraToggled(uid, false);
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
    stopLocalPreview();        // 停摄像头预览
    stopLocalPreview(true);    // 停屏幕流预览（共享中退出程序时兜底）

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
    // 开启视频模块。注意：enableVideo 会重置本地摄像头采集开关（重新开启采集），
    // 因此只在这里调用一次，之后任何切换渲染源的场景都不得再调。
    const int vrc = m_engine->enableVideo();
    if (vrc < 0) {
        m_lastError = QStringLiteral("enableVideo 失败，错误码 %1").arg(vrc);
        m_engine->release();
        m_engine = nullptr;
        delete m_handler;
        m_handler = nullptr;
        return false;
    }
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

bool AgoraEngine::startLocalPreview(void* hwnd, bool screen)
{
    if (!bindLocalView(hwnd, screen))
        return false;

    // 启动对应源的本地预览：屏幕流预览必须用带源参数的 startPreview（官方 API），
    // 否则无参版本默认只预览摄像头。
    const auto source = screen ? rtc::VIDEO_SOURCE_SCREEN_PRIMARY : rtc::VIDEO_SOURCE_CAMERA_PRIMARY;
    const int prc = m_engine->startPreview(source);
    if (prc < 0) {
        m_lastError = QStringLiteral("startPreview 失败，错误码 %1").arg(prc);
        return false;
    }

    return true;
}

bool AgoraEngine::bindLocalView(void* hwnd, bool screen)
{
    if (!m_engine) {
        m_lastError = QStringLiteral("引擎尚未初始化");
        return false;
    }

    if (!hwnd) {
        m_lastError = QStringLiteral("视频窗口句柄为空");
        return false;
    }

    // 视频模块已在 init 中开启，这里只绑定渲染窗口（不得再调 enableVideo，避免重置摄像头采集开关）
    rtc::VideoCanvas canvas;
    canvas.uid = 0;                              // 0 表示本地预览，而非远端 uid
    canvas.view = hwnd;
    canvas.renderMode = media::base::RENDER_MODE_HIDDEN;  // 等比填充，超出部分裁切
    // 本地渲染源：共享期间切到屏幕流，其余时间渲染摄像头
    canvas.sourceType = screen ? rtc::VIDEO_SOURCE_SCREEN_PRIMARY : rtc::VIDEO_SOURCE_CAMERA_PRIMARY;

    const int rc = m_engine->setupLocalVideo(canvas);
    if (rc < 0) {
        m_lastError = QStringLiteral("setupLocalVideo 失败，错误码 %1").arg(rc);
        return false;
    }

    return true;
}

void AgoraEngine::clearLocalView()
{
    if (!m_engine)
        return;

    // 官方支持：view 传空即解除本地渲染绑定，画面清空露出窗口底色
    rtc::VideoCanvas canvas;
    canvas.uid = 0;
    canvas.view = nullptr;
    m_engine->setupLocalVideo(canvas);
}

void AgoraEngine::stopLocalPreview(bool screen)
{
    if (!m_engine)
        return;

    const auto source = screen ? rtc::VIDEO_SOURCE_SCREEN_PRIMARY : rtc::VIDEO_SOURCE_CAMERA_PRIMARY;
    m_engine->stopPreview(source);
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

bool AgoraEngine::clearRemoteVideo(std::uint32_t uid)
{
    if (!m_engine) {
        m_lastError = QStringLiteral("引擎尚未初始化");
        return false;
    }

    rtc::VideoCanvas canvas;
    canvas.uid = uid;
    canvas.view = nullptr;   // 官方支持：view 传空即解除渲染绑定
    const int rc = m_engine->setupRemoteVideo(canvas);
    if (rc < 0) {
        m_lastError = QStringLiteral("取消远端渲染失败，错误码 %1").arg(rc);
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

bool AgoraEngine::enableLocalAudio(bool enabled)
{
    if (!m_engine) {
        m_lastError = QStringLiteral("引擎尚未初始化");
        return false;
    }

    const int rc = m_engine->enableLocalAudio(enabled);
    if (rc < 0) {
        m_lastError = QStringLiteral("enableLocalAudio 失败，错误码 %1").arg(rc);
        return false;
    }
    return true;
}

bool AgoraEngine::enableLocalVideo(bool enabled)
{
    if (!m_engine) {
        m_lastError = QStringLiteral("引擎尚未初始化");
        return false;
    }

    const int rc = m_engine->enableLocalVideo(enabled);
    if (rc < 0) {
        m_lastError = QStringLiteral("enableLocalVideo 失败，错误码 %1").arg(rc);
        return false;
    }
    return true;
}

QVector<AgoraEngine::ScreenSourceInfo> AgoraEngine::screenSources() const
{
    QVector<ScreenSourceInfo> result;
    if (!m_engine)
        return result;

    // 缩略图尺寸传 0，不抓缩略图，只要名称和 ID
    SIZE thumb = {0, 0};    // Windows 原生 SIZE（cx、cy）
    SIZE icon = {0, 0};
    rtc::IScreenCaptureSourceList* list = m_engine->getScreenCaptureSources(thumb, icon, true);
    if (!list)
        return result;

    const unsigned int count = list->getCount();
    result.reserve(static_cast<int>(count));
    for (unsigned int i = 0; i < count; ++i) {
        const rtc::ScreenCaptureSourceInfo info = list->getSourceInfo(i);
        ScreenSourceInfo item;
        item.type = (info.type == rtc::ScreenCaptureSourceType_Screen)
                        ? ScreenSourceInfo::Type::Screen
                        : ScreenSourceInfo::Type::Window;
        item.id = info.sourceId;
        item.name = QString::fromUtf8(info.sourceName ? info.sourceName : "");
        result.append(item);
    }
    list->release();
    return result;
}

bool AgoraEngine::startScreenShare(std::int64_t id, bool isWindow)
{
    if (!m_engine) {
        m_lastError = QStringLiteral("引擎尚未初始化");
        return false;
    }

    // 先开始采集，再切换发布选项（声网官方文档推荐的顺序）
    rtc::Rectangle region;                 // 空矩形 = 共享整个源
    rtc::ScreenCaptureParameters params;   // 默认编码参数
    const int rc = isWindow
        ? m_engine->startScreenCaptureByWindowId(id, region, params)
        : m_engine->startScreenCaptureByDisplayId(id, region, params);
    if (rc < 0) {
        m_lastError = QStringLiteral("启动屏幕共享失败，错误码 %1").arg(rc);
        return false;
    }

    // 视频源二选一：停摄像头轨道，发屏幕轨道
    rtc::ChannelMediaOptions options;
    options.publishCameraTrack = false;
    options.publishScreenTrack = true;
    if (m_engine->updateChannelMediaOptions(options) < 0) {
        m_lastError = QStringLiteral("切换屏幕发布失败");
        return false;
    }
    return true;
}

bool AgoraEngine::stopScreenShare()
{
    if (!m_engine) {
        m_lastError = QStringLiteral("引擎尚未初始化");
        return false;
    }

    m_engine->stopScreenCapture();

    // 恢复摄像头轨道
    rtc::ChannelMediaOptions options;
    options.publishCameraTrack = true;
    options.publishScreenTrack = false;
    if (m_engine->updateChannelMediaOptions(options) < 0) {
        m_lastError = QStringLiteral("恢复摄像头发布失败");
        return false;
    }
    return true;
}
