#include <QApplication>
#include <QDir>
#include <QFile>
#include <QSettings>

#include "app/MeetingController.h"
#include "rtc/AgoraEngine.h"
#include "ui/JoinDialog.h"
#include "ui/MainWindow.h"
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

    MainWindow window;
    window.show();

    // 装配器：UI 与引擎的信号接线、共享/摄像头互斥、断线重连提示都封装在 MeetingController
    ShareNoticeBar noticeBar;
    AgoraEngine engine;
    MeetingController controller(window, engine, noticeBar);

    controller.start(appId, joinDialog.channel(), token, joinDialog.uid());

    return app.exec();
}
