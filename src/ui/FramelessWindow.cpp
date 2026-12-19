#include "FramelessWindow.h"

#include <qt_windows.h>
#include <windowsx.h>

FramelessWindow::FramelessWindow(QWidget* parent)
    : QWidget(parent)
{
    // FramelessWindowHint：去掉系统标题栏和边框。
    // WindowMinMaxButtonsHint：保留最小化/最大化能力（配合自定义标题栏使用）。
    setWindowFlags(Qt::FramelessWindowHint | Qt::Window | Qt::WindowMinMaxButtonsHint);
}

bool FramelessWindow::nativeEvent(const QByteArray& eventType, void* message, qintptr* result)
{
    Q_UNUSED(eventType)

    auto* msg = static_cast<MSG*>(message);
    if (msg->message != WM_NCHITTEST)
        return false;

    // 鼠标是屏幕坐标，减去窗口左上角得到窗口内坐标。
    const int x = GET_X_LPARAM(msg->lParam) - geometry().x();
    const int y = GET_Y_LPARAM(msg->lParam) - geometry().y();

    const bool left = x < kBorderWidth;
    const bool right = x > width() - kBorderWidth;
    const bool top = y < kBorderWidth;
    const bool bottom = y > height() - kBorderWidth;

    // 用 else-if 链判断，避免左上角等位置同时命中两条边（教程原代码的 bug）。
    if (top && left)
        *result = HTTOPLEFT;
    else if (top && right)
        *result = HTTOPRIGHT;
    else if (bottom && left)
        *result = HTBOTTOMLEFT;
    else if (bottom && right)
        *result = HTBOTTOMRIGHT;
    else if (left)
        *result = HTLEFT;
    else if (right)
        *result = HTRIGHT;
    else if (top)
        *result = HTTOP;
    else if (bottom)
        *result = HTBOTTOM;
    else
        return false;  // 不在边缘：交给 Qt 默认处理，子控件才能正常接收鼠标。

    return true;
}
