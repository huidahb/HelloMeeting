#pragma once

#include <QWidget>

class QLabel;
class QPushButton;

// 自定义标题栏：替代系统标题栏。
// 提供 Logo、标题、最小化/最大化/关闭按钮，并支持拖动窗口、双击最大化。
class TitleBar : public QWidget
{
    Q_OBJECT
public:
    explicit TitleBar(QWidget* parent = nullptr);

signals:
    void closeRequested();  // 点关闭按钮，由主窗口决定是否真的关闭

protected:
    void mousePressEvent(QMouseEvent* event) override;
    void mouseDoubleClickEvent(QMouseEvent* event) override;

private:
    void onMaximizeClicked();

    QPushButton* m_maxButton = nullptr;  // 保留指针以便最大化/还原时切换图标
};
