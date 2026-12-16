#include <QApplication>
#include <QDir>
#include <QFile>
#include <QSettings>

#include "rtc/AgoraEngine.h"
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
                     [&window](std::uint32_t uid) {
                         window.setStatus(QStringLiteral("远端用户 %1 已进入频道").arg(uid));
                     });

    // 读取配置文件，获取 appId、token、channel、uid
    QSettings config = loadConfig();
    const QString appId = config.value(QStringLiteral("agora/appId")).toString();
    const QString token = config.value(QStringLiteral("agora/token")).toString();
    const QString channel =
        config.value(QStringLiteral("agora/channel"), QStringLiteral("3728091")).toString();
    const std::uint32_t uid = config.value(QStringLiteral("agora/uid"), 0u).toUInt();

    if (!engine.init(appId)) {
        window.setStatus(QStringLiteral("S1: 引擎未启动 —— %1（请在 config/agora.ini 填写 appId）")
                             .arg(engine.lastError()));
        return app.exec();
    }

    QObject::connect(&engine, &AgoraEngine::joinSucceeded, &window,
                     [&window, channel](std::uint32_t joinedUid, int elapsedMs) {
                         window.setStatus(QStringLiteral("已加入频道 %1（uid=%2，耗时 %3 ms）")
                                              .arg(channel)
                                              .arg(joinedUid)
                                              .arg(elapsedMs));
                     });

    window.setStatus(QStringLiteral("SDK %1 已初始化，正在加入频道 %2 ...")
                         .arg(engine.sdkVersion(), channel));

    if (!engine.joinChannel(channel, token, uid))
        window.setStatus(QStringLiteral("S1: 入会调用失败 —— %1").arg(engine.lastError()));

    return app.exec();
}
