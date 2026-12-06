// input: Real LinkPreviewPane/UrlTidy sources and Qt text layouts in offscreen QApplication.
// output: P04q full-text wrapping, plain text, selection, geometry and copy contracts.
// pos: Standalone synthetic Widgets regression for link body long tokens.
// update: Keep run_link_preview_wrapping.ps1 and the P04q verification report in sync.
#include "widget/LinkPreviewPane.h"
#include "widget/AuroraChrome.h"
#include <QAbstractTextDocumentLayout>
#include <QDialog>
#include <QDir>
#include <QFontDatabase>
#include <QLabel>
#include <QPushButton>
#include <QScrollArea>
#include <QScrollBar>
#include <QSignalSpy>
#include <QTest>
#include <QTextBlock>
#include <QTextBrowser>
#include <QTextLayout>
#include <QVBoxLayout>

class LinkPreviewWrappingContracts : public QObject {
    Q_OBJECT
private slots:
    void initTestCase() {
        QCOMPARE(QGuiApplication::platformName(), QStringLiteral("offscreen"));
#ifdef Q_OS_WIN
        QVERIFY(QFontDatabase::addApplicationFont(QDir(qEnvironmentVariable("WINDIR")).filePath(QStringLiteral("Fonts/msyh.ttc"))) >= 0);
        QApplication::setFont(QFont(QStringLiteral("Microsoft YaHei"), 9));
#endif
    }
    void completeLongTokens_data() {
        QTest::addColumn<bool>("dark");
        QTest::addColumn<int>("width");
        QTest::addColumn<int>("token");
        for (bool dark : {false,true})
            for (int width : {768,600})
                for (int token=0;token<3;++token)
                    QTest::newRow(qPrintable(QStringLiteral("%1-%2-token%3").arg(dark?"dark":"light").arg(width).arg(token))) << dark << width << token;
    }
    void completeLongTokens() {
        QFETCH(bool,dark);
        QFETCH(int,width);
        QFETCH(int,token);
        QDialog window;
        window.setStyleSheet(QStringLiteral("QDialog { background: %1; }").arg(dark?"#121319":"#FBFBFD") + AuroraChrome::styleSheet(dark));
        auto *layout = new QVBoxLayout(&window);
        auto *pane = new LinkPreviewPane(&window);
        layout->addWidget(pane);
        const QString title(180,QLatin1Char('W'));
        const QString key(120,QLatin1Char('k'));
        const QString value = QString(500,QLatin1Char('V')) + QStringLiteral("_VALUE_END");
        QUrl url(QStringLiteral("https://example.invalid/p04q?%1=%2&utm_source=synthetic").arg(key,value));
        pane->setLink(url,title,{},{},QColor("#5B8DEF"),true);
        pane->applyTheme(dark);
        window.resize(width,560);
        window.show();
        QTRY_VERIFY(window.isVisible());
        QCOMPARE(window.size(),QSize(width,560));
        auto *scroll = pane->findChild<QScrollArea *>(QStringLiteral("linkScroll"));
        QVERIFY(scroll);
        QTRY_VERIFY(scroll->verticalScrollBar()->maximum()>0);
        QStringList expected{title,key,value};
        for (const QString &text : QStringList{expected.at(token)}) {
            QLabel *label = nullptr;
            for (auto *candidate : pane->findChildren<QLabel *>())
                if (candidate->text()==text) { label=candidate; break; }
            QVERIFY(label);
            QCOMPARE(label->textFormat(),Qt::PlainText);
            QVERIFY(label->toolTip().isEmpty());
            QTextDocument required;
            required.setDocumentMargin(0);
            required.setDefaultFont(label->font());
            QTextOption wrapping;
            wrapping.setWrapMode(QTextOption::WrapAtWordBoundaryOrAnywhere);
            required.setDefaultTextOption(wrapping);
            required.setPlainText(text);
            required.setTextWidth(label->width());
            QVERIFY2(label->height()+1>=required.size().height(),"Allocated body height clips the complete wrapped token");
            auto *body=label->findChild<QTextBrowser *>();
            QVERIFY2(body,"Full wrapping requires the actual selectable document, instead of a clipped label");
            QCOMPARE(body->focusPolicy(),Qt::NoFocus);
            QCOMPARE(body->palette().color(QPalette::Text),QColor(dark?"#ECEDF2":"#1C1E25"));
            QCOMPARE(body->font(),label->font());
            QCOMPARE(body->document()->toPlainText(),text);
            QVERIFY(body->toolTip().isEmpty());
            QVERIFY(!body->openExternalLinks());
            QTRY_VERIFY(body->viewport()->height()+1 >= body->document()->size().height());
            int covered=0;
            int lines=0;
            for (QTextBlock block=body->document()->begin();block.isValid();block=block.next()) {
                auto *textLayout=block.layout();
                for (int lineIndex=0;lineIndex<textLayout->lineCount();++lineIndex) {
                    const QTextLine line=textLayout->lineAt(lineIndex);
                    covered+=line.textLength();
                    ++lines;
                    QVERIFY2(line.naturalTextWidth()<=body->viewport()->width()+1,"Wrapped line exceeds allocated viewport width");
                }
            }
            QCOMPARE(covered,text.size());
            QVERIFY(lines>1);
            QTextCursor cursor=body->textCursor();
            cursor.select(QTextCursor::Document);
            body->setTextCursor(cursor);
            QCOMPARE(body->textCursor().selectedText(),text);
            QVERIFY(body->textInteractionFlags().testFlag(Qt::TextSelectableByMouse));
            cursor.clearSelection();
            body->setTextCursor(cursor);
            window.setFocus();
            QCoreApplication::processEvents();
            scroll->verticalScrollBar()->setValue(qMax(0,label->mapTo(scroll->widget(),QPoint()).y()-8));
            QTest::qWait(20);
            const QString directory=qEnvironmentVariable("MPASTE_P04Q_ARTIFACT_DIR");
            const int tokenIndex=expected.indexOf(text);
            QVERIFY(window.grab().save(QDir(directory).filePath(QStringLiteral("p04q-%1-%2-token%3.png").arg(dark?"dark":"light").arg(width).arg(tokenIndex))));
        }
        QSignalSpy copied(pane,&LinkPreviewPane::copyTextRequested);
        for (auto *button : pane->findChildren<QPushButton *>()) {
            if (!button->isVisible()) continue;
            button->setFocus();
            QTRY_COMPARE(QApplication::focusWidget(),button);
            QTest::keyClick(button,Qt::Key_Space);
            const int count=copied.count();
            QVERIFY(count>0);
            QTest::keyClick(button,Qt::Key_Return);
            QCOMPARE(copied.count(),count);
        }
        QVERIFY(copied.count()==4);
        QVERIFY(copied.last().at(0).toString()==title);
        QCOMPARE(pane->url(),url);
        QCOMPARE(window.size(),QSize(width,560));
        // Reuse the existing title instance with literal markup and Unicode.
        const QString literal=QStringLiteral("<b>& literal 😀 é 尾</b>");
        pane->setLink(url,literal,{},{},QColor("#5B8DEF"),true);
        auto *titleLabel=pane->findChild<QLabel *>(QStringLiteral("linkTitle"));
        QCOMPARE(titleLabel->text(),literal);
        QCOMPARE(titleLabel->findChild<QTextBrowser *>()->toPlainText(),literal);
        window.close();
    }
};
QTEST_MAIN(LinkPreviewWrappingContracts)
#include "tst_linkPreviewWrapping.moc"
