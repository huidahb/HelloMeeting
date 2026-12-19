#pragma once

#include <QWidget>

// 无边框窗口基类：去掉系统标题栏和边框，并自己实现"鼠标拖到边缘可拉伸窗口"。
// 子类继承本类即可获得可拖拽缩放的 Frameless 窗口。
class FramelessWindow : public QWidget
{
    Q_OBJECT
public:
    explicit FramelessWindow(QWidget* parent = nullptr);

protected:
    // 拦截 Windows 的 WM_NCHITTEST 消息，把鼠标落在窗口边缘的命中改成"拉伸"。
    bool nativeEvent(const QByteArray& eventType, void* message, qintptr* result) override;

private:
    static constexpr int kBorderWidth = 5;  // 边缘可拖拽宽度（像素）
};
