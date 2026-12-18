#pragma once

#include <QDialog>
#include <QString>
#include <cstdint>

class QLineEdit;

// 入会对话框：输入频道号和用户 ID。
// 点「加入」后通过 channel() / uid() 读取结果。
class JoinDialog : public QDialog
{
    Q_OBJECT
public:
    explicit JoinDialog(const QString& defaultChannel, QWidget* parent = nullptr);

    // 用户输入的频道号
    QString channel() const;
    // 用户输入的用户 ID；留空或非法时返回 0（由服务器随机分配）
    std::uint32_t uid() const;

private:
    QLineEdit* m_channelEdit = nullptr;
    QLineEdit* m_uidEdit = nullptr;
};
