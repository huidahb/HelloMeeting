# HelloMeeting

基于 Qt 与声网 RTC SDK 的多人视频会议客户端。

**核心目标**：多人音视频实时互动；会议中共享桌面与应用窗口。

## 运行截图

| 双人会议主界面 | 屏幕共享 |
| --- | --- |
| ![双人会议主界面](screenshots/camera-chat.png) | ![屏幕共享](screenshots/screen-share.png) |

## 功能进度

- [x] 引擎初始化与频道加入
- [x] 本地摄像头预览
- [x] 多路远端画面
- [x] 麦克风 / 摄像头开关
- [x] 入会界面与真实用户 ID
- [x] 屏幕共享（桌面 / 应用窗口）
- [x] 无边框窗口 UI
- [x] 断线重连与错误恢复

## 环境要求

| 依赖 | 要求 |
| --- | --- |
| 系统 | Windows 10 / 11 x64 |
| 编译器 | MSVC 2017 及以上 |
| Qt | 6.5 及以上，MSVC 套件（如 `msvc2022_64`） |
| CMake | 3.21 及以上（VS 内置版即可） |
| 声网 RTC SDK | 4.x，Windows 版 |

> Qt 必须用 MSVC 套件（MinGW 套件无法链接声网 SDK）。MSVC 2015 起二进制兼容，
> 用更新版本的 VS 编译时，链接的仍是 `msvc2022_64` 套件即可。

## 准备工作

### 1. 放置声网 SDK

从[声网文档中心](https://docs.shengwang.cn/)下载 Windows 版 Native SDK 后，按下列结构摆放：

```
third_party/agora/
├── include/    ← SDK 包中的 sdk\high_level_api\include
└── x86_64/     ← SDK 包中的 sdk\x86_64
```

### 2. 设置环境变量 QT_ROOT

指向 Qt 的 MSVC 套件目录，例如 `D:\Qt\6.8.3\msvc2022_64`。

`CMakePresets.json` 通过 `$env{QT_ROOT}` 定位 Qt，无需改动任何配置文件。

> 该环境变量需在启动 Visual Studio **之前**设置。

### 3. 创建本地配置

```bat
copy config\agora.ini.example config\agora.ini
```

在 `config\agora.ini` 中填入声网控制台的 App ID。该文件已被 `.gitignore` 忽略，不会提交。

## 构建运行

用 Visual Studio 2022 的「打开文件夹」方式加载本工程，VS 会自动读取 `CMakePresets.json`：

1. 顶部工具栏选择预设 `x64-debug`
2. 「生成」→「全部生成」
3. 启动项选择 `HelloMeeting.exe`，按 `F5`

修改 `config\agora.ini` 后重新生成即可，配置会自动同步到输出目录。

## 目录结构

```
├── cmake/AgoraSDK.cmake       声网 SDK 的 CMake 导入模块
├── config/agora.ini.example   配置模板
├── src/
│   ├── main.cpp               程序入口
│   ├── app/                   装配层（UI 与引擎信号接线）
│   ├── rtc/                   声网引擎封装
│   └── ui/                    界面
├── third_party/agora/         第三方 SDK（不入库）
└── CMakeLists.txt
```

## 已知问题

- **用户 ID 冲突**：同一频道内两个用户使用相同用户 ID 时，后加入者会把先加入者踢下线（声网 SDK 机制，本地无法提前检测）。建议入会时**留空随机分配**，或使用唯一 ID。彻底解决需服务端生成 Token 绑定 uid 鉴权，超出本项目DEMO范围。

## 许可证

[MIT](LICENSE.txt)
