#include <QApplication>
#include <QDir>
#include <QFile>
#include <QIcon>
#include <QMessageBox>
#include <QPair>
#include <QPixmap>
#include <QPushButton>
#include <QRegularExpression>
#include <QSettings>
#include <QStringList>
#include <QTimer>

#include "rtc/AgoraEngine.h"
#include "ui/JoinDialog.h"
#include "ui/MainWindow.h"
#include "ui/ShareDialog.h"
#include "ui/ShareNoticeBar.h"

namespace {

// 读取本地凭据文件（不入库）。查找顺序：
// 环境变量 HELLOMEETING_CONFIG -> exe 同级 config/ -> 当前工作目录 config/
QSettings loadConfig()
{
    const QString fromEnv = qEnvironmentVariable("HELLOMEETING_CONFIG");
    if (!fromEnv.isEmpty() && QFile::exists(fromEnv))
        return QSettings(fromEnv, QSettings::IniFormat);

    const QString besideExe = QCoreApplication::applicationDirPath() + QStringLiteral("/config/agora.ini");
    if (QFile::exists(besideExe))
        return QSettings(besideExe, QSettings::IniFormat);

    return QSettings(QDir::currentPath() + QStringLiteral("/config/agora.ini"), QSettings::IniFormat);
}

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

int main(int argc, char* argv[])
{
    QApplication app(argc, argv);

    // 加载全局样式表：界面配色统一集中在 resources/style.qss，便于集中管理。
    QFile styleFile(QStringLiteral(":/style.qss"));
    if (styleFile.open(QIODevice::ReadOnly | QIODevice::Text))
        app.setStyleSheet(QString::fromUtf8(styleFile.readAll()));

    // 先读配置：appId、token 是凭据，频道号作为入会框默认值
    QSettings config = loadConfig();
    const QString appId = config.value(QStringLiteral("agora/appId")).toString();
    const QString token = config.value(QStringLiteral("agora/token")).toString();
    const QString defaultChannel =
        config.value(QStringLiteral("agora/channel"), QStringLiteral("3728091")).toString();

    // 先弹入会框：用户输入频道号和用户 ID，取消则直接退出
    JoinDialog joinDialog(defaultChannel);
    if (joinDialog.exec() != QDialog::Accepted)
        return 0;

    const QString channel = joinDialog.channel();
    const std::uint32_t uid = joinDialog.uid();

    MainWindow window;
    window.show();

    // 共享屏幕期间的悬浮提示条（主窗口最小化时的提示与操作入口）
    ShareNoticeBar noticeBar;
    QObject::connect(&noticeBar, &ShareNoticeBar::stopRequested, &window, &MainWindow::stopShareRequested);

    // 装配层：只接收引擎的状态信号
    AgoraEngine engine;
    QObject::connect(&engine, &AgoraEngine::statusChanged, &window, &MainWindow::setStatus);
    QObject::connect(&engine, &AgoraEngine::errorOccurred, &window,
                     [&window](int code, const QString& message) {
                         window.setStatus(QStringLiteral("错误 [%1] %2").arg(code).arg(message));
                     });
    QObject::connect(&engine, &AgoraEngine::remoteUserJoined, &window,
                     [&window, &engine](std::uint32_t uid) {
                         WId wid = window.addRemoteView(uid);
                         if (engine.setupRemoteVideo(uid, reinterpret_cast<void*>(wid)))
                             window.setStatus(QStringLiteral("远端用户 %1 已进入频道").arg(uid));
                         else
                             window.setStatus(QStringLiteral("远端用户 %1 视频渲染失败：%2")
                                                  .arg(uid).arg(engine.lastError()));
                     });
    QObject::connect(&engine, &AgoraEngine::remoteUserOffline, &window,
                     [&window](std::uint32_t uid) {
                         window.removeRemoteView(uid);
                         window.setStatus(QStringLiteral("远端用户 %1 已离开").arg(uid));
                     });
    // 远端开关摄像头：关 → 清渲染 + 显示占位文字；开 → 恢复渲染 + 隐藏占位
    QObject::connect(&engine, &AgoraEngine::remoteCameraToggled, &window,
                     [&window, &engine](std::uint32_t uid, bool muted) {
                         if (muted) {
                             engine.clearRemoteVideo(uid);
                             window.setRemoteCameraOff(uid, true);
                         } else if (engine.setupRemoteVideo(
                                        uid, reinterpret_cast<void*>(window.addRemoteView(uid)))) {
                             window.setRemoteCameraOff(uid, false);
                         } else {
                             window.setStatus(QStringLiteral("恢复远端视频失败：%1").arg(engine.lastError()));
                         }
                     });
    // 摄像头状态：共享开始时记住、结束后恢复（共享与摄像头互斥）
    bool cameraMuted = true;             // 当前摄像头是否关闭（入会默认关闭）
    bool cameraMutedBeforeShare = true;  // 共享前的摄像头关闭状态快照

    // 麦克风 / 摄像头开关：UI 信号 -> 引擎设备开关（muted=true 即关闭设备）
    QObject::connect(&window, &MainWindow::micMuteRequested, &engine,
                     [&engine, &window](bool muted) {
                         if (engine.enableLocalAudio(!muted))
                             window.setStatus(muted ? QStringLiteral("麦克风已关闭") : QStringLiteral("麦克风已开启"));
                         else
                             window.setStatus(QStringLiteral("麦克风切换失败：%1").arg(engine.lastError()));
                     });
    QObject::connect(&window, &MainWindow::cameraMuteRequested, &engine,
                     [&engine, &window, &cameraMuted](bool muted) {
                         if (!engine.enableLocalVideo(!muted)) {
                             window.setStatus(QStringLiteral("摄像头切换失败：%1").arg(engine.lastError()));
                             return;
                         }
                         cameraMuted = muted;
                         if (!muted) {
                             // 打开摄像头：重新绑定渲染并启动预览
                             engine.startLocalPreview(reinterpret_cast<void*>(window.localVideoWinId()));
                         } else {
                             // 关闭摄像头：停预览 + 解绑渲染 + 重绘清屏（否则定格画面残留）
                             engine.stopLocalPreview();
                             engine.clearLocalView();
                             window.clearLocalVideo();
                         }
                         window.setStatus(muted ? QStringLiteral("摄像头已关闭") : QStringLiteral("摄像头已打开"));
                     });
    // 屏幕共享：点「共享屏幕」→ 弹源选择框 → 开始共享
    QObject::connect(&window, &MainWindow::shareScreenRequested, &engine,
                     [&window, &engine, &noticeBar, &cameraMuted, &cameraMutedBeforeShare]() {
                         const auto sources = engine.screenSources();   // 引擎已过滤噪音窗口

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

                         const auto& src = (kind == ShareDialog::SourceKind::Screen)
                                               ? screenSrcs[row]
                                               : windowSrcs[row];
                         const bool isWindow =
                             (kind == ShareDialog::SourceKind::Window);
                         if (engine.startScreenShare(src.id, isWindow)) {
                             window.setSharing(true);
                             window.setStatus(QStringLiteral("已开始共享：%1").arg(src.name));

                             // 记住共享前摄像头状态；共享与摄像头互斥，共享期间关闭摄像头并禁用按钮
                             cameraMutedBeforeShare = cameraMuted;
                             if (!cameraMuted) {
                                 engine.enableLocalVideo(false);
                                 engine.stopLocalPreview();   // 同步停掉摄像头预览，保持状态对称
                                 cameraMuted = true;
                                 window.setCameraMuted(true);
                             }
                             window.setCameraButtonEnabled(false);
                             // 本地大画面切换到屏幕共享流（含启动屏幕流预览）
                             engine.startLocalPreview(reinterpret_cast<void*>(window.localVideoWinId()), true);

                             // 共享整个屏幕时：最小化主窗口（腾讯会议同款），屏幕画面里没有自己，
                             // 避免无限镜嵌套；同时显示悬浮提示条，作为提示与停止入口
                             if (!isWindow) {
                                 window.showMinimized();
                                 noticeBar.showNotice(QStringLiteral("你正在共享屏幕：%1").arg(src.name));
                             }
                         } else {
                             window.setStatus(QStringLiteral("共享失败：%1").arg(engine.lastError()));
                         }
                     });
    QObject::connect(&window, &MainWindow::stopShareRequested, &engine,
                     [&window, &engine, &noticeBar, &cameraMuted, &cameraMutedBeforeShare]() {
                         if (engine.stopScreenShare()) {
                             window.setSharing(false);
                             window.setStatus(QStringLiteral("已停止共享"));

                             // 停屏幕流预览，渲染切回摄像头源（只绑定、不启动预览，
                             // 避免无参 startPreview 把摄像头重新打开）
                             engine.stopLocalPreview(true);
                             engine.bindLocalView(reinterpret_cast<void*>(window.localVideoWinId()));

                             // 恢复共享前摄像头状态
                             if (!cameraMutedBeforeShare) {
                                 engine.enableLocalVideo(true);
                                 engine.startLocalPreview(reinterpret_cast<void*>(window.localVideoWinId()));
                                 cameraMuted = false;
                                 window.setCameraMuted(false);
                             } else {
                                 // 兜底：确保摄像头保持关闭（防停止屏幕采集后采集被意外重开）
                                 engine.enableLocalVideo(false);
                                 // 共享残帧还在窗口表面，强制重绘用黑底覆盖
                                 window.clearLocalVideo();
                             }
                             window.setCameraButtonEnabled(true);

                             // 隐藏悬浮条，恢复主窗口（共享屏幕时被最小化）
                             noticeBar.hideNotice();
                             window.showNormal();
                             window.raise();
                             window.activateWindow();
                         } else {
                             window.setStatus(QStringLiteral("停止共享失败：%1").arg(engine.lastError()));
                         }
                     });

    // 断线重连：SDK 自动重连，这里负责提示用户；超过 15 秒未恢复则弹窗提供手动重连入口
    bool reconnecting = false;   // 是否处于"已提示正在重连"的状态
    QTimer reconnectTimer;
    reconnectTimer.setSingleShot(true);
    reconnectTimer.setInterval(15000);

    QObject::connect(&engine, &AgoraEngine::connectionReconnecting, &window,
                     [&window, &reconnecting, &reconnectTimer]() {
                         reconnecting = true;
                         reconnectTimer.start();
                         window.setStatus(QStringLiteral("网络不稳定，正在重连…"));
                     });
    QObject::connect(&engine, &AgoraEngine::connectionLost, &window,
                     [&window]() {
                         window.setStatus(QStringLiteral("连接已中断，正在继续尝试重连…"));
                     });
    QObject::connect(&engine, &AgoraEngine::connectionRecovered, &window,
                     [&window, &reconnecting, &reconnectTimer]() {
                         reconnectTimer.stop();
                         // 首次连接成功也会触发本信号，仅在提示过重连时才提示恢复
                         if (reconnecting) {
                             reconnecting = false;
                             window.setStatus(QStringLiteral("连接已恢复"));
                         }
                     });
    QObject::connect(&engine, &AgoraEngine::connectionFailed, &window,
                     [&window, &reconnecting, &reconnectTimer]() {
                         reconnectTimer.stop();
                         reconnecting = false;
                         window.setStatus(QStringLiteral("连接失败，SDK 已停止自动重连"));
                     });
    QObject::connect(&engine, &AgoraEngine::rejoinSucceeded, &window,
                     [&window](std::uint32_t uid, int elapsedMs) {
                         window.setStatus(QStringLiteral("已重新加入频道（uid=%1，耗时 %2 ms）")
                                              .arg(uid).arg(elapsedMs));
                     });
    // 重连超时兜底：弹窗询问是否手动重新加入
    QObject::connect(&reconnectTimer, &QTimer::timeout, &window,
                     [&window, &engine, &reconnecting]() {
                         reconnecting = false;
                         QMessageBox box(&window);
                         box.setWindowTitle(QStringLiteral("连接超时"));
                         box.setText(QStringLiteral("网络重连超时，是否重新加入会议？"));
                         auto* rejoinBtn = box.addButton(QStringLiteral("重新加入"), QMessageBox::AcceptRole);
                         box.addButton(QStringLiteral("取消"), QMessageBox::RejectRole);
                         box.exec();
                         if (box.clickedButton() == rejoinBtn) {
                             if (engine.rejoinChannel())
                                 window.setStatus(QStringLiteral("正在重新加入频道…"));
                             else
                                 window.setStatus(QStringLiteral("重新加入失败：%1").arg(engine.lastError()));
                         }
                     });

    if (!engine.init(appId)) {
        window.setStatus(QStringLiteral("S7: 引擎未启动 —— %1（请在 config/agora.ini 填写 appId）")
                             .arg(engine.lastError()));
        return app.exec();
    }

    // 绑定本地渲染窗口（不启动预览：入会默认关摄像头，画面保持黑屏）
    const bool previewOk = engine.bindLocalView(reinterpret_cast<void*>(window.localVideoWinId()));
    if (!previewOk)
        window.setStatus(QStringLiteral("本地视频绑定失败 —— %1（不影响音频通话）")
                             .arg(engine.lastError()));

    // 入会默认关闭麦克风与摄像头（设备级）：不采集、灯灭，用户手动开启才生效。
    engine.enableLocalAudio(false);
    engine.enableLocalVideo(false);
    window.setMicMuted(true);
    window.setCameraMuted(true);

    QObject::connect(&engine, &AgoraEngine::joinSucceeded, &window,
                     [&window, &engine, channel, previewOk](std::uint32_t joinedUid, int elapsedMs) {
                         QString text = QStringLiteral("已加入频道 %1（uid=%2，耗时 %3 ms）")
                                            .arg(channel)
                                            .arg(joinedUid)
                                            .arg(elapsedMs);
                         if (!previewOk)
                             text += QStringLiteral("；本地视频绑定失败：%1").arg(engine.lastError());
                         window.setStatus(text);
                     });

    window.setStatus(QStringLiteral("SDK %1 已初始化，正在加入频道 %2 ...")
                         .arg(engine.sdkVersion(), channel));

    if (!engine.joinChannel(channel, token, uid))
        window.setStatus(QStringLiteral("S7: 入会调用失败 —— %1").arg(engine.lastError()));

    return app.exec();
}
