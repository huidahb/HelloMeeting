#include "ShareDialog.h"

#include <QLabel>
#include <QListWidget>
#include <QListWidgetItem>
#include <QVBoxLayout>

namespace {

// 向列表填充"缩略图 + 标题"项，并统一缩略图显示尺寸
void fillList(QListWidget* list, const QList<QPair<QString, QIcon>>& items, const QSize& thumbSize)
{
    list->setIconSize(thumbSize);
    for (const auto& item : items)
        list->addItem(new QListWidgetItem(item.second, item.first));
}

}  // namespace

ShareDialog::ShareDialog(const QList<QPair<QString, QIcon>>& screens,
                         const QList<QPair<QString, QIcon>>& windows,
                         QWidget* parent)
    : QDialog(parent)
{
    setWindowTitle(QStringLiteral("选择要共享的内容"));
    resize(560, 560);

    const QSize thumbSize(200, 112);   // 缩略图显示尺寸（16:9）

    // 「屏幕」组：标题说明含义，双击列表项即选中
    auto* screenTitle = new QLabel(QStringLiteral("屏幕（共享整个显示器画面）"), this);
    screenTitle->setObjectName(QStringLiteral("shareGroupTitle"));
    m_screenList = new QListWidget(this);
    fillList(m_screenList, screens, thumbSize);
    connect(m_screenList, &QListWidget::itemDoubleClicked, this, [this](QListWidgetItem*) {
        m_selectedKind = SourceKind::Screen;
        accept();
    });

    // 「应用窗口」组
    auto* windowTitle = new QLabel(QStringLiteral("应用窗口（仅共享该应用）"), this);
    windowTitle->setObjectName(QStringLiteral("shareGroupTitle"));
    m_windowList = new QListWidget(this);
    fillList(m_windowList, windows, thumbSize);
    connect(m_windowList, &QListWidget::itemDoubleClicked, this, [this](QListWidgetItem*) {
        m_selectedKind = SourceKind::Window;
        accept();
    });

    auto* hint = new QLabel(QStringLiteral("提示：双击列表项开始共享"), this);
    hint->setObjectName(QStringLiteral("shareHint"));

    auto* root = new QVBoxLayout(this);
    root->addWidget(screenTitle);
    root->addWidget(m_screenList, 1);
    root->addWidget(windowTitle);
    root->addWidget(m_windowList, 1);
    root->addWidget(hint);
}

ShareDialog::SourceKind ShareDialog::selectedKind() const
{
    return m_selectedKind;
}

int ShareDialog::selectedRow() const
{
    switch (m_selectedKind) {
    case SourceKind::Screen:
        return m_screenList->currentRow();
    case SourceKind::Window:
        return m_windowList->currentRow();
    default:
        return -1;
    }
}
