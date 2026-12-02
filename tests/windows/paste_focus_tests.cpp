// input: The real session lifecycle with a controlled native boundary (no OS injection).
// output: Focus/identity/modifier/send/cancellation regressions.
// pos: Optional Windows QtTest target.
// update: Keep tests/windows/README.md and utils/README.md in sync.
#include <QtTest>
#include <QSignalSpy>
#include <functional>
#include <qt_windows.h>
#include "utils/WindowsPasteSession.h"

using Session = WindowsPasteSession;
class FakeBackend : public Session::Backend {
public:
    Session::Target identity{101, 10, 11};
    quintptr fg = 202;
    bool released = true, allowActivate = true, allowSend = true, escape = false;
    int sent = 0, activated = 0;
    MPasteSettings::PasteShortcutMode sentMode = MPasteSettings::AutoPasteShortcut;
    std::function<void()> afterActivate;
    Session::Target identify(quintptr window) override { return window == identity.window ? identity : Session::Target{}; }
    quintptr foreground() override { return fg; }
    bool keysReleased() override { return released; }
    bool escapePressed() override { return escape; }
    void activate(const Session::Target &target) override {
        ++activated; if (allowActivate) fg = target.window;
        if (afterActivate) afterActivate();
    }
    bool send(const Session::Target &, MPasteSettings::PasteShortcutMode mode) override { ++sent; sentMode = mode; return allowSend; }
};

class PasteFocusTests : public QObject {
    Q_OBJECT
private slots:
    void nativeShortcutMapping_data() {
        QTest::addColumn<int>("mode"); QTest::addColumn<bool>("terminal"); QTest::addColumn<QList<int>>("keys");
        QTest::newRow("auto-editor") << 0 << false << QList<int>{VK_CONTROL,'V'};
        QTest::newRow("auto-terminal") << 0 << true << QList<int>{VK_CONTROL,VK_SHIFT,'V'};
        QTest::newRow("ctrl-v") << 1 << false << QList<int>{VK_CONTROL,'V'};
        QTest::newRow("shift-insert") << 2 << false << QList<int>{VK_SHIFT,VK_INSERT};
        QTest::newRow("ctrl-shift-v") << 3 << false << QList<int>{VK_CONTROL,VK_SHIFT,'V'};
        QTest::newRow("alt-insert") << 4 << false << QList<int>{VK_MENU,VK_INSERT};
    }
    void nativeShortcutMapping() {
        QFETCH(int,mode); QFETCH(bool,terminal); QFETCH(QList<int>,keys);
        const auto strokes=Session::keySequence(static_cast<MPasteSettings::PasteShortcutMode>(mode),terminal);
        QCOMPARE(strokes.size(),keys.size()*2);
        for(int i=0;i<keys.size();++i) {
            QCOMPARE(int(strokes[i].key),keys[i]); QVERIFY(!strokes[i].up);
            QCOMPARE(int(strokes[strokes.size()-1-i].key),keys[i]); QVERIFY(strokes[strokes.size()-1-i].up);
        }
    }
    void rejectsInvalidTargetWithoutSending() {
        auto native = std::make_unique<FakeBackend>(); auto *b = native.get();
        Session session(std::move(native), nullptr, 70, 5); QSignalSpy done(&session, &Session::completed);
        session.start(999, MPasteSettings::CtrlVShortcut);
        QVERIFY(done.wait(400)); QCOMPARE(done[0][0].value<Session::Result>(), Session::Result::InvalidTarget);
        QCOMPARE(b->sent, 0); QVERIFY(!session.active());
    }
    void nativeBoundaryRefusesNullAndHiddenWindows() {
        QVERIFY(!Session::sendToForeground(0, MPasteSettings::CtrlVShortcut));
        HWND owned=CreateWindowExW(0,L"STATIC",L"MyPaste P01b unshown unit target",WS_OVERLAPPEDWINDOW,
                                  0,0,100,100,nullptr,nullptr,GetModuleHandleW(nullptr),nullptr);
        QVERIFY(owned);
        Session session; QSignalSpy done(&session,&Session::completed);
        session.start(reinterpret_cast<quintptr>(owned),MPasteSettings::CtrlVShortcut);
        const bool completed=done.wait(400);
        DestroyWindow(owned);
        QVERIFY(completed); QCOMPARE(done[0][0].value<Session::Result>(),Session::Result::InvalidTarget);
    }
    void restoresAndSendsExactlyOnce_data() {
        QTest::addColumn<int>("mode");
        for (int i = 0; i < 5; ++i) QTest::newRow(qPrintable(QString::number(i))) << i;
    }
    void restoresAndSendsExactlyOnce() {
        QFETCH(int, mode);
        auto native=std::make_unique<FakeBackend>(); auto *b=native.get();
        Session session(std::move(native), nullptr,70,5); QSignalSpy done(&session,&Session::completed);
        session.start(101, static_cast<MPasteSettings::PasteShortcutMode>(mode));
        QVERIFY(done.wait(400)); QCOMPARE(done[0][0].value<Session::Result>(), Session::Result::Sent);
        QCOMPARE(b->activated, 1); QCOMPARE(b->sent, 1); QCOMPARE(int(b->sentMode), mode);
        QTest::qWait(30); QCOMPARE(done.size(), 1); QCOMPARE(b->sent, 1); QVERIFY(!session.active());
    }
    void refusesDestroyedOrReusedIdentity() {
        auto native=std::make_unique<FakeBackend>(); auto *b=native.get();
        Session session(std::move(native), nullptr,70,5); QSignalSpy done(&session,&Session::completed);
        session.start(101, MPasteSettings::CtrlVShortcut); b->identity.process=88;
        QVERIFY(done.wait(400)); QCOMPARE(done[0][0].value<Session::Result>(), Session::Result::TargetChanged); QCOMPARE(b->sent,0);
    }
    void preservesIdentityCapturedBeforePublication() {
        auto native=std::make_unique<FakeBackend>(); auto *b=native.get();
        const auto captured=b->identity;
        b->identity.process=88;
        Session session(std::move(native),nullptr,70,5); QSignalSpy done(&session,&Session::completed);
        session.start(captured,MPasteSettings::CtrlVShortcut);
        QVERIFY(done.wait(400)); QCOMPARE(done[0][0].value<Session::Result>(),Session::Result::TargetChanged);
        QCOMPARE(b->sent,0);
    }
    void stopsAfterFocusTimeout() {
        auto native=std::make_unique<FakeBackend>(); auto *b=native.get(); b->allowActivate=false;
        Session session(std::move(native), nullptr,70,5); QSignalSpy done(&session,&Session::completed);
        session.start(101, MPasteSettings::CtrlVShortcut);
        QVERIFY(done.wait(400)); QCOMPARE(done[0][0].value<Session::Result>(), Session::Result::FocusTimeout); QCOMPARE(b->sent,0);
    }
    void waitsForHeldModifiersThenCancels() {
        auto native=std::make_unique<FakeBackend>(); auto *b=native.get(); b->released=false;
        Session session(std::move(native), nullptr,70,5); QSignalSpy done(&session,&Session::completed);
        session.start(101, MPasteSettings::CtrlVShortcut);
        QVERIFY(done.wait(400)); QCOMPARE(done[0][0].value<Session::Result>(), Session::Result::ModifiersTimeout); QCOMPARE(b->sent,0);
    }
    void escapeCancelsModifierWaitWithoutSending() {
        auto native=std::make_unique<FakeBackend>(); auto *b=native.get(); b->released=false;
        Session session(std::move(native), nullptr,150,5); QSignalSpy done(&session,&Session::completed);
        session.start(101, MPasteSettings::CtrlVShortcut);
        QTimer::singleShot(25,&session,[b](){b->escape=true;});
        QVERIFY(done.wait(400)); QCOMPARE(done[0][0].value<Session::Result>(),Session::Result::Cancelled);
        QCOMPARE(b->sent,0); QVERIFY(!session.active());
    }
    void canSendAfterModifiersRelease() {
        auto native=std::make_unique<FakeBackend>(); auto *b=native.get(); b->released=false;
        Session session(std::move(native), nullptr,150,5); QSignalSpy done(&session,&Session::completed);
        session.start(101, MPasteSettings::CtrlVShortcut); QTimer::singleShot(25,&session,[b](){b->released=true;});
        QVERIFY(done.wait(400)); QCOMPARE(done[0][0].value<Session::Result>(), Session::Result::Sent); QCOMPARE(b->sent,1);
    }
    void foregroundChangeBeforeDispatchCancels() {
        auto native=std::make_unique<FakeBackend>(); auto *b=native.get();
        Session session(std::move(native), nullptr,70,5); QSignalSpy done(&session,&Session::completed);
        b->afterActivate = [&session,b]() { QTimer::singleShot(0,&session,[b](){b->fg=303;}); };
        session.start(101, MPasteSettings::CtrlVShortcut);
        QVERIFY(done.wait(400)); QCOMPARE(done[0][0].value<Session::Result>(), Session::Result::ForegroundChanged); QCOMPARE(b->sent,0);
    }
    void reportsSendFailureWithoutRetry() {
        auto native=std::make_unique<FakeBackend>(); auto *b=native.get(); b->allowSend=false;
        Session session(std::move(native), nullptr,70,5); QSignalSpy done(&session,&Session::completed);
        session.start(101, MPasteSettings::CtrlVShortcut);
        QVERIFY(done.wait(400)); QCOMPARE(done[0][0].value<Session::Result>(), Session::Result::InputFailed); QCOMPARE(b->sent,1); QVERIFY(!session.active());
    }
    void replacementAndCancelRetireOldTimers() {
        auto native=std::make_unique<FakeBackend>(); auto *b=native.get();
        Session session(std::move(native),nullptr,70,5); QSignalSpy done(&session,&Session::completed);
        session.start(101,MPasteSettings::CtrlVShortcut); session.start(101,MPasteSettings::ShiftInsertShortcut);
        QCOMPARE(done.size(),1); QCOMPARE(done[0][0].value<Session::Result>(),Session::Result::Cancelled);
        QVERIFY(done.wait(400)); QCOMPARE(done.size(),2); QCOMPARE(b->sent,1); QCOMPARE(b->sentMode,MPasteSettings::ShiftInsertShortcut);
        session.start(101,MPasteSettings::CtrlVShortcut); session.cancel(); QTest::qWait(100);
        QCOMPARE(done.size(),3); QCOMPARE(b->sent,1); QVERIFY(!session.active());
    }
};
QTEST_GUILESS_MAIN(PasteFocusTests)
#include "paste_focus_tests.moc"
