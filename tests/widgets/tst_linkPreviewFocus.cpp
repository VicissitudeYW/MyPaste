// input: Real LinkPreviewPane/UrlTidy sources and AuroraChrome styles in an offscreen QApplication.
// output: P04p keyboard, copy-intent, scroll-reveal and unchanged-size contracts.
// pos: Standalone Widgets regression with synthetic links only.
// update: Keep run_link_preview_focus.ps1 and docs/verification/p04p-link-copy-focus.md in sync.
#include "widget/LinkPreviewPane.h"
#include "widget/AuroraChrome.h"
#include <QDialog>
#include <QDir>
#include <QFontDatabase>
#include <QLineEdit>
#include <QPushButton>
#include <QScrollArea>
#include <QScrollBar>
#include <QSignalSpy>
#include <QTest>
#include <QVBoxLayout>

namespace {
struct PreviewFixture {
    QDialog window;
    QLineEdit *before;
    LinkPreviewPane *pane;
    QLineEdit *after;
    PreviewFixture(bool dark, int parameters, bool title = true, bool tracking = true) {
        window.setStyleSheet(QStringLiteral("QDialog { background: %1; }")
            .arg(dark ? QStringLiteral("#121319") : QStringLiteral("#FBFBFD"))
            + AuroraChrome::styleSheet(dark));
        auto *layout = new QVBoxLayout(&window);
        before = new QLineEdit(QStringLiteral("Before pane"), &window);
        layout->addWidget(before);
        pane = new LinkPreviewPane(&window);
        layout->addWidget(pane, 1);
        after = new QLineEdit(QStringLiteral("After pane"), &window);
        layout->addWidget(after);
        QString address = QStringLiteral("https://example.invalid/p04p?keep=article");
        if (tracking) address += QStringLiteral("&utm_source=synthetic");
        for (int index = 0; index < parameters; ++index)
            address += QStringLiteral("&key%1=value%1").arg(index);
        pane->setLink(QUrl(address), title ? QStringLiteral("Synthetic link title") : QString(),
                      {}, {}, QColor(QStringLiteral("#5B8DEF")), true);
        pane->applyTheme(dark);
        window.resize(768, 560);
        window.show();
    }
    QList<QPushButton *> actions() const {
        QList<QPushButton *> result;
        for (auto *button : pane->findChildren<QPushButton *>())
            if (button->isVisible()) result << button;
        return result;
    }
    ~PreviewFixture() { window.close(); }
};
QColor topEdge(QWidget *widget) {
    const QImage image = widget->grab().toImage();
    return image.pixelColor(image.width() / 2, qRound(image.devicePixelRatio()));
}
void tab(bool backward = false) {
    QTest::keyClick(QApplication::focusWidget(), Qt::Key_Tab,
                    backward ? Qt::ShiftModifier : Qt::NoModifier);
    QCoreApplication::processEvents();
}
}
class LinkPreviewFocusContracts : public QObject {
    Q_OBJECT
private slots:
    void initTestCase() {
        QCOMPARE(QGuiApplication::platformName(), QStringLiteral("offscreen"));
#ifdef Q_OS_WIN
        const QString fonts = QDir(qEnvironmentVariable("WINDIR")).filePath(QStringLiteral("Fonts"));
        QVERIFY(QFontDatabase::addApplicationFont(QDir(fonts).filePath(QStringLiteral("msyh.ttc"))) >= 0);
        QApplication::setFont(QFont(QStringLiteral("Microsoft YaHei"), 9));
#endif
    }
    void keyboardFocusAndCopy_data() {
        QTest::addColumn<bool>("dark");
        QTest::addColumn<int>("parameters");
        for (bool dark : {false, true})
            for (int parameters : {0, 20}) {
                const QByteArray name = QByteArray(dark ? "dark-" : "light-") + QByteArray::number(parameters);
                QTest::newRow(name.constData()) << dark << parameters;
            }
    }
    void keyboardFocusAndCopy() {
        QFETCH(bool, dark);
        QFETCH(int, parameters);
        PreviewFixture fixture(dark, parameters);
        QTRY_VERIFY(fixture.window.isVisible());
        const auto actions = fixture.actions();
        QCOMPARE(actions.size(), 4);
        for (auto *button : actions) {
            QCOMPARE(button->focusPolicy(), Qt::TabFocus);
            QVERIFY(!button->autoDefault());
            QVERIFY(!button->isDefault());
        }
        auto *scroll = fixture.pane->findChild<QScrollArea *>(QStringLiteral("linkScroll"));
        QVERIFY(scroll);
        if (parameters > 0) QTRY_VERIFY(scroll->verticalScrollBar()->maximum() > 0);
        fixture.before->setFocus();
        QTRY_COMPARE(QApplication::focusWidget(), fixture.before);
        QTest::mouseMove(&fixture.window, QPoint(1, 1));
        QList<QColor> unfocused;
        QList<QSize> sizes;
        for (auto *button : actions) {
            unfocused << topEdge(button);
            sizes << button->size();
        }
        QSignalSpy copied(fixture.pane, &LinkPreviewPane::copyTextRequested);
        const QStringList expected{fixture.pane->cleanAddress(), fixture.pane->url().toString(QUrl::FullyEncoded),
                                   fixture.pane->markdown(), fixture.pane->title()};
        for (int index = 0; index < actions.size(); ++index) {
            tab();
            auto *button = actions.at(index);
            QTRY_COMPARE(QApplication::focusWidget(), button);
            QTRY_COMPARE(topEdge(button), QColor(QStringLiteral("#5B8DEF")));
            QCOMPARE(button->size(), sizes.at(index));
            const QRect visible(button->mapTo(scroll->viewport(), QPoint()), button->size());
            QVERIFY2(scroll->viewport()->rect().contains(visible), qPrintable(QStringLiteral("Focused copy action outside viewport: %1,%2 %3x%4")
                .arg(visible.x()).arg(visible.y()).arg(visible.width()).arg(visible.height())));
            if (index > 0) QTRY_COMPARE(topEdge(actions.at(index - 1)), unfocused.at(index - 1));
            QSignalSpy clicked(button, &QPushButton::clicked);
            QTest::keyClick(button, Qt::Key_Space);
            QCOMPARE(clicked.count(), 1);
            QCOMPARE(copied.count(), index + 1);
            QCOMPARE(copied.last().at(0).toString(), expected.at(index));
            QVERIFY(fixture.window.isVisible());
            QTest::keyClick(button, Qt::Key_Return);
            QCOMPARE(clicked.count(), 1);
            QCOMPARE(copied.count(), index + 1);
            QVERIFY(fixture.window.isVisible());
        }
        const QString artifactDir = qEnvironmentVariable("MPASTE_P04P_ARTIFACT_DIR");
        QVERIFY(!artifactDir.isEmpty());
        QVERIFY(fixture.window.grab().save(QDir(artifactDir).filePath(QStringLiteral("p04p-%1-%2.png")
            .arg(dark ? QStringLiteral("dark") : QStringLiteral("light")).arg(parameters))));
        tab();
        QTRY_COMPARE(QApplication::focusWidget(), fixture.after);
        QTRY_COMPARE(topEdge(actions.last()), unfocused.last());
        for (int index = actions.size() - 1; index >= 0; --index) {
            tab(true);
            QTRY_COMPARE(QApplication::focusWidget(), actions.at(index));
            QTRY_COMPARE(topEdge(actions.at(index)), QColor(QStringLiteral("#5B8DEF")));
            QCOMPARE(actions.at(index)->size(), sizes.at(index));
        }
        tab(true);
        QTRY_COMPARE(QApplication::focusWidget(), fixture.before);
        QTRY_COMPARE(topEdge(actions.first()), unfocused.first());
        QCOMPARE(copied.count(), 4);
    }
    void outerSizesMatchExistingChrome_data() {
        QTest::addColumn<bool>("dark");
        QTest::newRow("light") << false;
        QTest::newRow("dark") << true;
    }
    void outerSizesMatchExistingChrome() {
        QFETCH(bool, dark);
        PreviewFixture fixture(dark, 0);
        QTRY_VERIFY(fixture.window.isVisible());
        for (auto *button : fixture.actions()) {
            QPushButton reference(button->text(), &fixture.window);
            reference.setObjectName(button->objectName());
            reference.setFont(button->font());
            reference.ensurePolished();
            qInfo() << "P04p" << button->text() << "sizeHint" << button->sizeHint()
                    << "existing chrome" << reference.sizeHint() << "actual" << button->size();
            QCOMPARE(button->sizeHint(), reference.sizeHint());
            QCOMPARE(button->height(), 32);
        }
    }
    void hiddenCopyActionsLeaveTabChain_data() {
        QTest::addColumn<bool>("dark");
        QTest::newRow("light") << false;
        QTest::newRow("dark") << true;
    }
    void hiddenCopyActionsLeaveTabChain() {
        QFETCH(bool, dark);
        PreviewFixture fixture(dark, 0, false, false);
        QTRY_VERIFY(fixture.window.isVisible());
        const auto actions = fixture.actions();
        QCOMPARE(actions.size(), 2);
        QCOMPARE(actions.at(0)->property("linkRole").toString(), QStringLiteral("address"));
        QCOMPARE(actions.at(1)->property("linkRole").toString(), QStringLiteral("markdown"));
        fixture.before->setFocus();
        QTRY_COMPARE(QApplication::focusWidget(), fixture.before);
        for (auto *button : actions) {
            tab();
            QTRY_COMPARE(QApplication::focusWidget(), button);
        }
        tab();
        QTRY_COMPARE(QApplication::focusWidget(), fixture.after);
        for (int index = actions.size() - 1; index >= 0; --index) {
            tab(true);
            QTRY_COMPARE(QApplication::focusWidget(), actions.at(index));
        }
    }
};
QTEST_MAIN(LinkPreviewFocusContracts)
#include "tst_linkPreviewFocus.moc"
