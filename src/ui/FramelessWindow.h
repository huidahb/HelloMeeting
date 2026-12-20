#pragma once

#include <QWidget>

// 无边框窗口基类：支持鼠标拖到窗口边缘拉伸
class FramelessWindow : public QWidget
{
    Q_OBJECT
public:
    explicit FramelessWindow(QWidget* parent = nullptr);

protected:
    void childEvent(QChildEvent* event) override;                      // 子控件统一挂事件过滤器 + 鼠标追踪
    bool eventFilter(QObject* watched, QEvent* event) override;        // 边缘光标提示与边缘拉伸

private:
    Qt::Edges hitEdges(const QPoint& windowPos) const;                 // 窗口坐标 -> 命中的边缘
    static Qt::CursorShape cursorForEdges(Qt::Edges edges);            // 边缘组合 -> 方向箭头光标

    static constexpr int kBorderWidth = 8;                             // 边缘热区宽度（逻辑像素）
};
