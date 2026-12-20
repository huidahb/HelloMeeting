#include "FramelessWindow.h"

#include <QChildEvent>
#include <QCursor>
#include <QMouseEvent>
#include <QWindow>

FramelessWindow::FramelessWindow(QWidget* parent)
    : QWidget(parent)
{
    // FramelessWindowHint：去掉系统标题栏和边框。
    // WindowMinMaxButtonsHint：保留最小化/最大化能力
    setWindowFlags(Qt::FramelessWindowHint | Qt::Window | Qt::WindowMinMaxButtonsHint);
}

void FramelessWindow::childEvent(QChildEvent* event)
{
    QWidget::childEvent(event);

    // 子控件会盖住窗口四条边（顶部标题栏、底部工具栏、左右视频区），
    // 边缘的鼠标事件到不了本窗口，所以给每个新增子控件装上事件过滤器，
    // 并开启鼠标追踪。
    if (event->added() && event->child()->isWidgetType()) {
        auto* child = static_cast<QWidget*>(event->child());
        child->setMouseTracking(true);
        child->installEventFilter(this);
    }
}

bool FramelessWindow::eventFilter(QObject* watched, QEvent* event)
{
    // 只处理鼠标移动与左键按下，其余事件原样放行。
    if (event->type() == QEvent::MouseMove || event->type() == QEvent::MouseButtonPress) {
        auto* mouse = static_cast<QMouseEvent*>(event);
        auto* child = qobject_cast<QWidget*>(watched);
        if (!child)
            return QWidget::eventFilter(watched, event);

        // 事件坐标是子控件本地坐标，先换算成本窗口坐标再判断边缘。
        const Qt::Edges edges = hitEdges(mapFromGlobal(mouse->globalPosition().toPoint()));

        if (event->type() == QEvent::MouseButtonPress) {
            if (mouse->button() == Qt::LeftButton && edges) {
                // 左键在边缘按下：交给系统做拉伸。
                if (!isMaximized() && windowHandle() && windowHandle()->startSystemResize(edges))
                    return true;  
            }
        } else if (!(mouse->buttons() & Qt::LeftButton)) {
            // 悬停时：边缘 -> 方向箭头，非边缘 -> 恢复该子控件默认光标。
            if (edges)
                child->setCursor(QCursor(cursorForEdges(edges)));
            else
                child->unsetCursor();
        }
    }

    return QWidget::eventFilter(watched, event);
}

Qt::Edges FramelessWindow::hitEdges(const QPoint& windowPos) const
{
    Qt::Edges edges;
    if (windowPos.x() <= kBorderWidth)
        edges |= Qt::LeftEdge;
    else if (windowPos.x() >= width() - kBorderWidth)
        edges |= Qt::RightEdge;

    if (windowPos.y() <= kBorderWidth)
        edges |= Qt::TopEdge;
    else if (windowPos.y() >= height() - kBorderWidth)
        edges |= Qt::BottomEdge;

    return edges;
}

Qt::CursorShape FramelessWindow::cursorForEdges(Qt::Edges edges)
{
    const bool left = edges.testFlag(Qt::LeftEdge);
    const bool right = edges.testFlag(Qt::RightEdge);
    const bool top = edges.testFlag(Qt::TopEdge);
    const bool bottom = edges.testFlag(Qt::BottomEdge);

    // 对角：左上/右下 -> "\" 方向；右上/左下 -> "/" 方向。
    if ((left && top) || (right && bottom))
        return Qt::SizeFDiagCursor;
    if ((left && bottom) || (right && top))
        return Qt::SizeBDiagCursor;
    if (left || right)
        return Qt::SizeHorCursor;
    return Qt::SizeVerCursor;  // 只剩上/下边
}
