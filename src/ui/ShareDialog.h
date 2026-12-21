#pragma once

#include <QDialog>
#include <QIcon>
#include <QList>
#include <QPair>
#include <QString>

class QListWidget;

// 屏幕共享源选择框：分「屏幕」「应用窗口」两组，列表项为缩略图 + 标题，双击即选中。
class ShareDialog : public QDialog
{
    Q_OBJECT
public:
    // 用户双击的源类别；None 表示未选中
    enum class SourceKind { None, Screen, Window };

    // 每个列表项 = 标题 + 缩略图图标
    explicit ShareDialog(const QList<QPair<QString, QIcon>>& screens,
                         const QList<QPair<QString, QIcon>>& windows,
                         QWidget* parent = nullptr);

    SourceKind selectedKind() const;   // 双击的是哪一组
    int selectedRow() const;           // 组内行号；未选中返回 -1

private:
    QListWidget* m_screenList = nullptr;
    QListWidget* m_windowList = nullptr;
    SourceKind m_selectedKind = SourceKind::None;   // 双击时记录，避免依赖当前行状态
};
