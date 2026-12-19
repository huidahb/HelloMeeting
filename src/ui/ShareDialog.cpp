#include "ShareDialog.h"

#include <QListWidget>
#include <QVBoxLayout>

ShareDialog::ShareDialog(const QStringList& items, QWidget* parent)
    : QDialog(parent)
{
    setWindowTitle(QStringLiteral("选择要共享的内容"));
    resize(420, 360);

    m_list = new QListWidget(this);
    m_list->addItems(items);
    connect(m_list, &QListWidget::itemDoubleClicked, this, &QDialog::accept);

    auto* root = new QVBoxLayout(this);
    root->addWidget(m_list);
}

int ShareDialog::selectedIndex() const
{
    const int row = m_list->currentRow();
    return row >= 0 ? row : -1;
}
