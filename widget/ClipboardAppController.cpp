// input: Legacy Widgets host and shared application events.
// output: Maps presentation intents and host visibility without duplicating services.
// pos: Compatibility adapter, preserving existing fixture/controller hierarchy.
// update: Keep widget/README.md and app/README.md in sync.
#include "ClipboardAppController.h"
#include "ScrollItemsWidget.h"
#include <QEvent>
#include <QWidget>
namespace {
QMap<QString,ClipboardBoardSession*> sessions(const QMap<QString,ScrollItemsWidget*> &boards) {
    QMap<QString,ClipboardBoardSession*> result;
    for(auto it=boards.cbegin();it!=boards.cend();++it) result.insert(it.key(),it.value()->boardSession());
    return result;
}
}
ClipboardAppController::ClipboardAppController(const QMap<QString,ScrollItemsWidget*> &boards,
        ScrollItemsWidget *history,ScrollItemsWidget *favorites,QWidget *host,QObject *parent)
    :ClipboardApplication(sessions(boards),history->boardSession(),favorites->boardSession(),parent) {
    connect(this,&ClipboardApplication::pasteRequested,this,[this,boards](const ClipboardItem &item,bool plain,ClipboardBoardSession *session) {
        ScrollItemsWidget *view=nullptr;
        for(auto *candidate:boards) if(candidate->boardSession()==session) { view=candidate; break; }
        emit pasteRequested(item,plain,view);
    });
    host->installEventFilter(this);
    setHostVisible(host->isVisible());
}
bool ClipboardAppController::eventFilter(QObject *object,QEvent *event) {
    if(event->type()==QEvent::Show) setHostVisible(true);
    else if(event->type()==QEvent::Hide) setHostVisible(false);
    return QObject::eventFilter(object,event);
}
