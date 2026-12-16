#pragma once

#include <QWidget>

class QLabel;

class MainWindow : public QWidget
{
    Q_OBJECT
public:
    explicit MainWindow(QWidget* parent = nullptr);

public slots:
    void setStatus(const QString& text);

private:
    QLabel* m_status = nullptr;
};
