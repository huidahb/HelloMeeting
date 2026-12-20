#include "JoinDialog.h"

#include <QDialogButtonBox>
#include <QFormLayout>
#include <QLineEdit>
#include <QPushButton>
#include <QVBoxLayout>

JoinDialog::JoinDialog(const QString& defaultChannel, QWidget* parent)
    : QDialog(parent)
{
    setWindowTitle(QStringLiteral("加入会议"));

    m_channelEdit = new QLineEdit(defaultChannel, this);
    m_channelEdit->setPlaceholderText(QStringLiteral("输入频道号"));

    m_uidEdit = new QLineEdit(this);
    m_uidEdit->setPlaceholderText(QStringLiteral("留空随机分配（推荐）"));
    m_uidEdit->setMinimumWidth(180);   // 占位文字较长，加宽防止截断

    auto* form = new QFormLayout;
    form->addRow(QStringLiteral("频道号"), m_channelEdit);
    form->addRow(QStringLiteral("用户 ID"), m_uidEdit);

    auto* buttons = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, this);
    buttons->button(QDialogButtonBox::Ok)->setText(QStringLiteral("加入"));
    buttons->button(QDialogButtonBox::Cancel)->setText(QStringLiteral("取消"));
    connect(buttons, &QDialogButtonBox::accepted, this, &QDialog::accept);
    connect(buttons, &QDialogButtonBox::rejected, this, &QDialog::reject);

    auto* root = new QVBoxLayout(this);
    root->addLayout(form);
    root->addWidget(buttons);
}

QString JoinDialog::channel() const
{
    return m_channelEdit->text().trimmed();
}

std::uint32_t JoinDialog::uid() const
{
    bool ok = false;
    const std::uint32_t value = m_uidEdit->text().trimmed().toUInt(&ok);
    return ok ? value : 0u;    // 留空或非法输入 → 0 → 服务器随机分配
}
