#include "app/MeetingController.h"

#include <QIcon>
#include <QMessageBox>
#include <QPair>
#include <QPixmap>
#include <QPushButton>
#include <QRegularExpression>

#include "rtc/AgoraEngine.h"
#include "ui/MainWindow.h"
#include "ui/ShareDialog.h"
#include "ui/ShareNoticeBar.h"

namespace {

// 屏幕源名友好化："\\DISPLAY1" -> "显示器 1"；解析不出数字则用原名
QString friendlyScreenName(const QString& raw)
{
    static const QRegularExpression re(QStringLiteral("DISPLAY(\\d+)"));
    const auto match = re.match(raw);
    if (match.hasMatch())
        return QStringLiteral("显示器 %1").arg(match.captured(1).toInt());
    return raw;
}

}  // namespace

MeetingController::MeetingController(MainWindow& window, AgoraEngine& engine,
                                     ShareNoticeBar& noticeBar, QObject* parent)
    : QObject(parent)
    , m_window(window)
    , m_engine(engine)
    , m_noticeBar(noticeBar)
{
    m_reconnectTimer.setSingleShot(true);
    m_reconnectTimer.setInterval(15000);

    // 悬浮条「停止共享」→ 主窗口停止共享流程
    connect(&m_noticeBar, &ShareNoticeBar::stopRequested, &m_window, &MainWindow::stopShareRequested);

    // ---- 引擎 → UI ----
    connect(&m_engine, &AgoraEngine::statusChanged, &m_window, &MainWindow::setStatus);
    connect(&m_engine, &AgoraEngine::errorOccurred, this,
            [this](int code, const QString& message) {
                m_window.setStatus(QStringLiteral("错误 [%1] %2").arg(code).arg(message));
            });
    connect(&m_engine, &AgoraEngine::remoteUserJoined, this,
            [this](std::uint32_t uid) { handleRemoteUserJoined(uid); });
    connect(&m_engine, &AgoraEngine::remoteUserOffline, this,
            [this](std::uint32_t uid) {
                m_window.removeRemoteView(uid);
                m_window.setStatus(QStringLiteral("远端用户 %1 已离开").arg(uid));
            });
    // 远端开关摄像头：关 → 清渲染 + 显示占位文字；开 → 恢复渲染 + 隐藏占位
    connect(&m_engine, &AgoraEngine::remoteCameraToggled, this,
            [this](std::uint32_t uid, bool muted) { handleRemoteCameraToggled(uid, muted); });
    connect(&m_engine, &AgoraEngine::joinSucceeded, this,
            [this](std::uint32_t joinedUid, int elapsedMs) { handleJoinSucceeded(joinedUid, elapsedMs); });

    // ---- UI → 引擎 ----
    connect(&m_window, &MainWindow::micMuteRequested, this,
            [this](bool muted) { handleMicMute(muted); });
    connect(&m_window, &MainWindow::cameraMuteRequested, this,
            [this](bool muted) { handleCameraMute(muted); });
    connect(&m_window, &MainWindow::shareScreenRequested, this,
            [this]() { handleShareScreen(); });
    connect(&m_window, &MainWindow::stopShareRequested, this,
            [this]() { handleStopShare(); });

    // ---- 断线重连：SDK 自动重连，这里负责提示用户；超过 15 秒未恢复则弹窗提供手动重连 ----
    connect(&m_engine, &AgoraEngine::connectionReconnecting, this,
            [this]() { handleReconnecting(); });
    connect(&m_engine, &AgoraEngine::connectionLost, this,
            [this]() {
                m_window.setStatus(QStringLiteral("连接已中断，正在继续尝试重连…"));
            });
    connect(&m_engine, &AgoraEngine::connectionRecovered, this,
            [this]() { handleConnectionRecovered(); });
    connect(&m_engine, &AgoraEngine::connectionFailed, this,
            [this]() { handleConnectionFailed(); });
    connect(&m_engine, &AgoraEngine::rejoinSucceeded, this,
            [this](std::uint32_t uid, int elapsedMs) {
                m_window.setStatus(QStringLiteral("已重新加入频道（uid=%1，耗时 %2 ms）")
                                       .arg(uid).arg(elapsedMs));
            });
    connect(&m_reconnectTimer, &QTimer::timeout, this,
            [this]() { handleReconnectTimeout(); });
}

void MeetingController::start(const QString& appId, const QString& channel, const QString& token,
                              std::uint32_t uid)
{
    m_channel = channel;

    if (!m_engine.init(appId)) {
        m_window.setStatus(QStringLiteral("S7: 引擎未启动 —— %1（请在 config/agora.ini 填写 appId）")
                               .arg(m_engine.lastError()));
        return;
    }

    // 绑定本地渲染窗口（不启动预览：入会默认关摄像头，画面保持黑屏）
    m_previewOk = m_engine.bindLocalView(reinterpret_cast<void*>(m_window.localVideoWinId()));
    if (!m_previewOk)
        m_window.setStatus(QStringLiteral("本地视频绑定失败 —— %1（不影响音频通话）")
                               .arg(m_engine.lastError()));

    // 入会默认关闭麦克风与摄像头（设备级）：不采集、灯灭，用户手动开启才生效。
    m_engine.enableLocalAudio(false);
    m_engine.enableLocalVideo(false);
    m_window.setMicMuted(true);
    m_window.setCameraMuted(true);

    m_window.setStatus(QStringLiteral("SDK %1 已初始化，正在加入频道 %2 ...")
                           .arg(m_engine.sdkVersion(), channel));

    if (!m_engine.joinChannel(channel, token, uid))
        m_window.setStatus(QStringLiteral("S7: 入会调用失败 —— %1").arg(m_engine.lastError()));
}

void MeetingController::handleRemoteUserJoined(std::uint32_t uid)
{
    WId wid = m_window.addRemoteView(uid);
    if (m_engine.setupRemoteVideo(uid, reinterpret_cast<void*>(wid)))
        m_window.setStatus(QStringLiteral("远端用户 %1 已进入频道").arg(uid));
    else
        m_window.setStatus(QStringLiteral("远端用户 %1 视频渲染失败：%2")
                               .arg(uid).arg(m_engine.lastError()));
}

void MeetingController::handleRemoteCameraToggled(std::uint32_t uid, bool muted)
{
    if (muted) {
        m_engine.clearRemoteVideo(uid);
        m_window.setRemoteCameraOff(uid, true);
    } else if (m_engine.setupRemoteVideo(uid, reinterpret_cast<void*>(m_window.addRemoteView(uid)))) {
        m_window.setRemoteCameraOff(uid, false);
    } else {
        m_window.setStatus(QStringLiteral("恢复远端视频失败：%1").arg(m_engine.lastError()));
    }
}

void MeetingController::handleMicMute(bool muted)
{
    if (m_engine.enableLocalAudio(!muted))
        m_window.setStatus(muted ? QStringLiteral("麦克风已关闭") : QStringLiteral("麦克风已开启"));
    else
        m_window.setStatus(QStringLiteral("麦克风切换失败：%1").arg(m_engine.lastError()));
}

void MeetingController::handleCameraMute(bool muted)
{
    if (!m_engine.enableLocalVideo(!muted)) {
        m_window.setStatus(QStringLiteral("摄像头切换失败：%1").arg(m_engine.lastError()));
        return;
    }
    m_cameraMuted = muted;
    if (!muted) {
        // 打开摄像头：重新绑定渲染并启动预览
        m_engine.startLocalPreview(reinterpret_cast<void*>(m_window.localVideoWinId()));
    } else {
        // 关闭摄像头：停预览 + 解绑渲染 + 重绘清屏（否则定格画面残留）
        m_engine.stopLocalPreview();
        m_engine.clearLocalView();
        m_window.clearLocalVideo();
    }
    m_window.setStatus(muted ? QStringLiteral("摄像头已关闭") : QStringLiteral("摄像头已打开"));
}

void MeetingController::handleShareScreen()
{
    const auto sources = m_engine.screenSources();   // 引擎已过滤噪音窗口

    // 按屏幕 / 应用窗口分组，列表项 = 标题 + 缩略图；源数组与列表同步，选中后映射回源
    QList<QPair<QString, QIcon>> screens;
    QList<QPair<QString, QIcon>> windows;
    QVector<AgoraEngine::ScreenSourceInfo> screenSrcs;
    QVector<AgoraEngine::ScreenSourceInfo> windowSrcs;
    for (const auto& s : sources) {
        const QIcon icon(QPixmap::fromImage(s.thumbnail));
        if (s.type == AgoraEngine::ScreenSourceInfo::Type::Screen) {
            screenSrcs.append(s);
            screens.append(qMakePair(friendlyScreenName(s.name), icon));
        } else {
            windowSrcs.append(s);
            windows.append(qMakePair(s.name, icon));
        }
    }

    ShareDialog dialog(screens, windows);
    if (dialog.exec() != QDialog::Accepted)
        return;

    const auto kind = dialog.selectedKind();
    const int row = dialog.selectedRow();
    if (row < 0)
        return;

    const auto& src = (kind == ShareDialog::SourceKind::Screen) ? screenSrcs[row] : windowSrcs[row];
    const bool isWindow = (kind == ShareDialog::SourceKind::Window);
    if (m_engine.startScreenShare(src.id, isWindow)) {
        m_window.setSharing(true);
        m_window.setStatus(QStringLiteral("已开始共享：%1").arg(src.name));

        // 记住共享前摄像头状态；共享与摄像头互斥，共享期间关闭摄像头并禁用按钮
        m_cameraMutedBeforeShare = m_cameraMuted;
        if (!m_cameraMuted) {
            m_engine.enableLocalVideo(false);
            m_engine.stopLocalPreview();   // 同步停掉摄像头预览，保持状态对称
            m_cameraMuted = true;
            m_window.setCameraMuted(true);
        }
        m_window.setCameraButtonEnabled(false);
        // 本地大画面切换到屏幕共享流（含启动屏幕流预览）
        m_engine.startLocalPreview(reinterpret_cast<void*>(m_window.localVideoWinId()), true);

        // 共享整个屏幕时：最小化主窗口（腾讯会议同款），屏幕画面里没有自己，
        // 避免无限镜嵌套；同时显示悬浮提示条，作为提示与停止入口
        if (!isWindow) {
            m_window.showMinimized();
            m_noticeBar.showNotice(QStringLiteral("你正在共享屏幕：%1").arg(src.name));
        }
    } else {
        m_window.setStatus(QStringLiteral("共享失败：%1").arg(m_engine.lastError()));
    }
}

void MeetingController::handleStopShare()
{
    if (m_engine.stopScreenShare()) {
        m_window.setSharing(false);
        m_window.setStatus(QStringLiteral("已停止共享"));

        // 停屏幕流预览，渲染切回摄像头源（只绑定、不启动预览，
        // 避免无参 startPreview 把摄像头重新打开）
        m_engine.stopLocalPreview(true);
        m_engine.bindLocalView(reinterpret_cast<void*>(m_window.localVideoWinId()));

        // 恢复共享前摄像头状态
        if (!m_cameraMutedBeforeShare) {
            m_engine.enableLocalVideo(true);
            m_engine.startLocalPreview(reinterpret_cast<void*>(m_window.localVideoWinId()));
            m_cameraMuted = false;
            m_window.setCameraMuted(false);
        } else {
            // 兜底：确保摄像头保持关闭（防停止屏幕采集后采集被意外重开）
            m_engine.enableLocalVideo(false);
            // 共享残帧还在窗口表面，强制重绘用黑底覆盖
            m_window.clearLocalVideo();
        }
        m_window.setCameraButtonEnabled(true);

        // 隐藏悬浮条，恢复主窗口（共享屏幕时被最小化）
        m_noticeBar.hideNotice();
        m_window.showNormal();
        m_window.raise();
        m_window.activateWindow();
    } else {
        m_window.setStatus(QStringLiteral("停止共享失败：%1").arg(m_engine.lastError()));
    }
}

void MeetingController::handleReconnecting()
{
    m_reconnecting = true;
    m_reconnectTimer.start();
    m_window.setStatus(QStringLiteral("网络不稳定，正在重连…"));
}

void MeetingController::handleConnectionRecovered()
{
    m_reconnectTimer.stop();
    // 首次连接成功也会触发本信号，仅在提示过重连时才提示恢复
    if (m_reconnecting) {
        m_reconnecting = false;
        m_window.setStatus(QStringLiteral("连接已恢复"));
    }
}

void MeetingController::handleConnectionFailed()
{
    m_reconnectTimer.stop();
    m_reconnecting = false;
    m_window.setStatus(QStringLiteral("连接失败，SDK 已停止自动重连"));
}

void MeetingController::handleReconnectTimeout()
{
    m_reconnecting = false;
    QMessageBox box(&m_window);
    box.setWindowTitle(QStringLiteral("连接超时"));
    box.setText(QStringLiteral("网络重连超时，是否重新加入会议？"));
    auto* rejoinBtn = box.addButton(QStringLiteral("重新加入"), QMessageBox::AcceptRole);
    box.addButton(QStringLiteral("取消"), QMessageBox::RejectRole);
    box.exec();
    if (box.clickedButton() == rejoinBtn) {
        if (m_engine.rejoinChannel())
            m_window.setStatus(QStringLiteral("正在重新加入频道…"));
        else
            m_window.setStatus(QStringLiteral("重新加入失败：%1").arg(m_engine.lastError()));
    }
}

void MeetingController::handleJoinSucceeded(std::uint32_t joinedUid, int elapsedMs)
{
    QString text = QStringLiteral("已加入频道 %1（uid=%2，耗时 %3 ms）")
                       .arg(m_channel)
                       .arg(joinedUid)
                       .arg(elapsedMs);
    if (!m_previewOk)
        text += QStringLiteral("；本地视频绑定失败：%1").arg(m_engine.lastError());
    m_window.setStatus(text);
}
