#pragma once

#include <QWidget>

class QLabel;

class MainWindow : public QWidget
{
    Q_OBJECT
public:
    explicit MainWindow(QWidget* parent = nullptr);

    // 本地视频渲染区域的原生窗口句柄，供声网 SDK 渲染。
    WId localVideoWinId() const;

public slots:
    void setStatus(const QString& text);

private:
    QLabel* m_status = nullptr;
    QWidget* m_videoView = nullptr;
};
