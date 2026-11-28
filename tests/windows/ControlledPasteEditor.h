// input: Only controlled synthetic editor events and the current prepare identity.
// output: Bounded key/MIME-consumption/text-change observations without disk I/O.
// pos: Test receiver QTextEdit; preserves all base handlers and MIME semantics.
// update: Keep tests/windows/README.md in sync.
#ifndef MPASTE_CONTROLLED_PASTE_EDITOR_H
#define MPASTE_CONTROLLED_PASTE_EDITOR_H
#include <QKeyEvent>
#include <QTextEdit>
#include <functional>
#include "PasteFocusDiagnostics.h"
class ControlledPasteEditor : public QTextEdit {
public:
    PasteFocusDiagnostics::Journal trace{128};
    QJsonObject context;
    std::function<void()> changed;
    ControlledPasteEditor() {
        connect(this,&QTextEdit::textChanged,this,[this](){observe("text-changed");});
    }
    QJsonArray inputEvents() const {
        QJsonArray result;
        for(const auto &value : trace.events) {
            const auto event=value.toObject();
            if(!event.value("phase").toString().startsWith("key-")) continue;
            auto flat=event.value("details").toObject();
            flat.insert("phase",event.value("phase")); flat.insert("at",event.value("at"));
            flat.insert("tickMs",event.value("tickMs"));
            flat.insert("textLength",flat.value("summary").toObject().value("length"));
            flat.insert("clipboardSequence",flat.value("clipboard").toObject().value("sequence"));
            result.append(flat);
        }
        return result;
    }
    void prepare(const QJsonObject &identity) {
        // Clear under the old context, then start the new round's trace.
        clear(); context=identity; trace=PasteFocusDiagnostics::Journal(128);
        observe("prepared");
    }
    void observe(const QString &phase, QJsonObject details={}) {
        for(auto i=context.begin();i!=context.end();++i) details.insert(i.key(),i.value());
        details.insert("summary",PasteFocusDiagnostics::textSummary(toPlainText()));
        details.insert("editorFocused",hasFocus());
        details.insert("foreground",PasteFocusDiagnostics::handle(GetForegroundWindow()));
        details.insert("clipboard",PasteFocusDiagnostics::clipboard());
        trace.append(phase,details);
        if(changed) changed();
    }
protected:
    void keyPressEvent(QKeyEvent *event) override {
        const QJsonObject key{{"key",event->key()},{"modifiers",int(event->modifiers())},
            {"nativeVirtualKey",int(event->nativeVirtualKey())},{"spontaneous",event->spontaneous()}};
        observe("key-press-before",key);
        QTextEdit::keyPressEvent(event);
        observe("key-press-after",key);
    }
    void keyReleaseEvent(QKeyEvent *event) override {
        observe("key-release",{{"key",event->key()},{"modifiers",int(event->modifiers())},
            {"nativeVirtualKey",int(event->nativeVirtualKey())},{"spontaneous",event->spontaneous()}});
        QTextEdit::keyReleaseEvent(event);
    }
    void insertFromMimeData(const QMimeData *source) override {
        observe("mime-consume-before");
        QTextEdit::insertFromMimeData(source);
        observe("mime-consume-after");
    }
};
#endif
