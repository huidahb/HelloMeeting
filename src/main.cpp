#include <QApplication>
#include <QDir>
#include <QFile>
#include <QSettings>

#include "rtc/AgoraEngine.h"
#include "ui/JoinDialog.h"
#include "ui/MainWindow.h"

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

}  // namespace

int main(int argc, char* argv[])
{
    QApplication app(argc, argv);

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
    // 麦克风 / 摄像头开关：UI 信号 -> 引擎 mute 调用
    QObject::connect(&window, &MainWindow::micMuteRequested, &engine,
                     [&engine, &window](bool muted) {
                         if (engine.muteLocalAudio(muted))
                             window.setStatus(muted ? QStringLiteral("已静音") : QStringLiteral("已取消静音"));
                         else
                             window.setStatus(QStringLiteral("静音切换失败：%1").arg(engine.lastError()));
                     });
    QObject::connect(&window, &MainWindow::cameraMuteRequested, &engine,
                     [&engine, &window](bool muted) {
                         if (engine.muteLocalVideo(muted))
                             window.setStatus(muted ? QStringLiteral("已关闭摄像头") : QStringLiteral("已打开摄像头"));
                         else
                             window.setStatus(QStringLiteral("摄像头切换失败：%1").arg(engine.lastError()));
                     });

    if (!engine.init(appId)) {
        window.setStatus(QStringLiteral("S5: 引擎未启动 —— %1（请在 config/agora.ini 填写 appId）")
                             .arg(engine.lastError()));
        return app.exec();
    }

    // 启动本地摄像头预览。失败不中止：音频通话仍可用。
    const bool previewOk = engine.startLocalPreview(reinterpret_cast<void*>(window.localVideoWinId()));
    if (!previewOk)
        window.setStatus(QStringLiteral("本地预览启动失败 —— %1（不影响音频通话）")
                             .arg(engine.lastError()));

    QObject::connect(&engine, &AgoraEngine::joinSucceeded, &window,
                     [&window, &engine, channel, previewOk](std::uint32_t joinedUid, int elapsedMs) {
                         QString text = QStringLiteral("已加入频道 %1（uid=%2，耗时 %3 ms）")
                                            .arg(channel)
                                            .arg(joinedUid)
                                            .arg(elapsedMs);
                         if (!previewOk)
                             text += QStringLiteral("；本地预览失败：%1").arg(engine.lastError());
                         window.setStatus(text);
                     });

    window.setStatus(QStringLiteral("SDK %1 已初始化，正在加入频道 %2 ...")
                         .arg(engine.sdkVersion(), channel));

    if (!engine.joinChannel(channel, token, uid))
        window.setStatus(QStringLiteral("S5: 入会调用失败 —— %1").arg(engine.lastError()));

    return app.exec();
}
