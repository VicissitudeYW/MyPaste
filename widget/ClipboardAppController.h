// input: Existing board widgets and their shared sessions.
// output: Compatibility adapter for legacy MPasteWidget signals.
// pos: Widgets host binding; services live in ClipboardApplication.
// update: Keep widget/README.md and app/README.md in sync.
#pragma once
#include "app/ClipboardApplication.h"
class ScrollItemsWidget;
class QWidget;
class ClipboardAppController final : public ClipboardApplication {
    Q_OBJECT
public:
    explicit ClipboardAppController(const QMap<QString,ScrollItemsWidget*> &boards,
        ScrollItemsWidget *history,ScrollItemsWidget *favorites,QWidget *host,QObject *parent=nullptr);
signals:
    void pasteRequested(const ClipboardItem &,bool,ScrollItemsWidget *);
protected:
    bool eventFilter(QObject *,QEvent *) override;
};
