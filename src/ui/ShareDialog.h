#pragma once

#include <QDialog>

class QListWidget;

// 屏幕共享源选择框：传入显示文本列表，双击选中后返回该行索引。
class ShareDialog : public QDialog
{
    Q_OBJECT
public:
    explicit ShareDialog(const QStringList& items, QWidget* parent = nullptr);

    // 用户双击选中的行号；未选中返回 -1
    int selectedIndex() const;

private:
    QListWidget* m_list = nullptr;
};
