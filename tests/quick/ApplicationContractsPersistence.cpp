// input: Shared application fixtures and persistence, Widgets, settings, retention and search.
// output: ApplicationContracts slots for persistence, Widgets, standalone retention, settings and search.
// pos: Isolated synthetic contracts; QTest registration stays in ApplicationContracts.h.
// update: Keep tests/quick/README.md and the relevant verification notes in sync.
#include "ApplicationContractsSupport.h"
#include <QGridLayout>
#include <QTranslator>

    void ApplicationContracts::clipboardCapturePauseContracts() { QVERIFY(runCapturePauseContract()); }

    void ApplicationContracts::clipboardMultiPasteContracts() { QVERIFY(runMultiPasteContract()); }

    void ApplicationContracts::compressedLightTextPreservesUtf16AndStateTransitions() {
        QString text(40000, QChar(u'中'));
        text[0] = QChar(0xfeff);
        text[1] = QChar(0);
        text[511] = QChar(0xd83d);
        text[512] = QChar(0xde42);
        text[700] = QChar(0xd800);
        text[701] = QChar(u'x');
        text += QStringLiteral("Full-Tail-Needle");

        ClipboardItem item;
        item.setLightLoaded(Text, text, {});
        item.setTitle(QStringLiteral("Title-only-marker"));
        item.setAlias(QStringLiteral("Alias-only-marker"));
        item.setUrl(QStringLiteral("https://example.com/url-only-marker"));
        int mimeLoads = 0;
        const QString materialized = QStringLiteral("Materialized MIME text");
        item.setMimeDataLoader([&](ClipboardItem &target) {
            ++mimeLoads;
            auto *mime = new QMimeData;
            mime->setText(materialized);
            target.setMimeData(mime);
        });
        QCOMPARE(item.getNormalizedText(), text);
        QCOMPARE(item.normalizedTextLength(), text.size());
        for (qsizetype length : {qsizetype(0), qsizetype(500), qsizetype(512),
                                 qsizetype(513), qsizetype(-1), qsizetype(-2)}) {
            QCOMPARE(item.getNormalizedTextPreview(length), text.left(length));
        }
        QVERIFY(item.contains(QStringLiteral("full-tail-needle")));
        QVERIFY(item.contains(QStringLiteral("TITLE-ONLY-MARKER")));
        QVERIFY(item.contains(QStringLiteral("ALIAS-ONLY-MARKER")));
        QVERIFY(item.contains(QStringLiteral("URL-ONLY-MARKER")));
        QVERIFY(!item.contains(QStringLiteral("absent-marker")));
        QCOMPARE(item.getContentType(), Text);
        QCOMPARE(item.getPreviewKind(), TextPreview);
        QVERIFY(!item.isMimeDataLoaded());
        QCOMPARE(mimeLoads, 0);

        ClipboardItem copied(item);
        ClipboardItem assigned = sample("old-state", "old body");
        assigned = item;
        QCOMPARE(copied.getNormalizedText(), text);
        QCOMPARE(assigned.getNormalizedText(), text);
        QCOMPARE(copied.normalizedTextLength(), text.size());
        QCOMPARE(assigned.getNormalizedTextPreview(512), text.left(512));
        assigned.setLightLoaded(Text, QStringLiteral("short replacement"), {});
        QCOMPARE(assigned.getNormalizedText(), QStringLiteral("short replacement"));
        QCOMPARE(assigned.normalizedTextLength(), qsizetype(17));
        assigned.setLightLoaded(Text, text, {});
        QCOMPARE(assigned.getNormalizedText(), text);
        QCOMPARE(mimeLoads, 0);
        assigned.ensureMimeDataLoaded();
        QCOMPARE(mimeLoads, 1);
        QVERIFY(assigned.isMimeDataLoaded());
        QCOMPARE(assigned.getNormalizedText(), materialized);
        QCOMPARE(assigned.getNormalizedTextPreview(7), materialized.left(7));
        QCOMPARE(assigned.normalizedTextLength(), materialized.size());
        QVERIFY(!item.isMimeDataLoaded());
        QCOMPARE(item.getNormalizedText(), text);

        QMimeData lightMime;
        lightMime.setText(QStringLiteral("in-memory lightweight"));
        const auto lightweight = ClipboardItem::createLightweight(QPixmap(), &lightMime);
        QCOMPARE(lightweight.getNormalizedTextPreview(9), lightMime.text().left(9));
        QCOMPARE(lightweight.normalizedTextLength(), lightMime.text().size());
    }

    void ApplicationContracts::persistedLongLightTextKeepsModelsPreviewMergeAndMime() {
        QVERIFY(RuntimeProfile::isTest());
        QVERIFY(!RuntimeProfile::systemClipboardEnabled());
        QTemporaryDir temporary;
        QVERIFY(temporary.isValid());
        QString text = QStringLiteral("长文正文 ").repeated(12000);
        text += QStringLiteral("Full-Persisted-Tail-Needle");
        QMimeData mime;
        mime.setText(text);
        mime.setData(QStringLiteral("application/x-p14h"), QByteArray("raw\0payload", 11));
        ClipboardItem original(QPixmap(), &mime);
        original.setName(QStringLiteral("p14h-long-text"));
        const QByteArray fingerprint = original.fingerprint();
        LocalSaver saver;
        const QString path = QDir(temporary.path()).filePath(original.getName() + ".mpaste");
        QVERIFY(saver.saveToFile(original, path));
        QFile file(path);
        QVERIFY(file.open(QIODevice::ReadOnly));
        const QByteArray raw = file.readAll();
        file.close();
        auto light = saver.loadFromFileLight(path);
        auto rawLight = saver.loadFromRawDataLight(raw, path);
        for (const auto *loaded : {&light, &rawLight}) {
            QVERIFY(!loaded->isMimeDataLoaded());
            QCOMPARE(loaded->getNormalizedText(), text);
            QCOMPARE(loaded->normalizedTextLength(), text.size());
            QCOMPARE(loaded->fingerprint(), fingerprint);
            QVERIFY(loaded->contains(QStringLiteral("full-persisted-tail-needle")));
        }

        ClipboardBoardSession board("P14h-model-and-merge");
        QVERIFY(board.appendLoaded(light));
        QVERIFY(board.appendLoaded(sample("p14h-second", "second body")));
        auto *model = board.model();
        const QModelIndex first = model->index(0, 0);
        QCOMPARE(model->data(first, ClipboardBoardModel::NormalizedTextRole).toString(), text.left(500));
        QCOMPARE(model->data(first, ClipboardBoardModel::TextLengthRole).toLongLong(), qint64(text.size()));
        QCOMPARE(model->data(first, Qt::DisplayRole).toString(), text);
#ifdef MPASTE_ENABLE_QUICK_UI
        ClipboardQuickModel quickModel(&board);
        QCOMPARE(quickModel.data(quickModel.index(0, 0), ClipboardQuickModel::PreviewTextRole).toString(), text.left(512));
        QCOMPARE(quickModel.data(quickModel.index(0, 0), Qt::DisplayRole).toString(), text.left(512));
#endif
        QString combined;
        const QStringList ids{QStringLiteral("p14h-second"), original.getName()};
        QVERIFY(QMetaObject::invokeMethod(&board, "combinedPlainTextForItems", Qt::DirectConnection,
            Q_RETURN_ARG(QString, combined), Q_ARG(QStringList, ids)));
        QCOMPARE(combined, text + QStringLiteral("\n\nsecond body"));
        QVERIFY(!model->itemPtrAt(0)->isMimeDataLoaded());

        ClipboardItemPreviewDialog dialog;
        const auto closePreview = qScopeGuard([&] { dialog.close(); });
        auto *browser = dialog.findChild<QTextBrowser *>("auroraWell");
        QVERIFY(browser);
        dialog.showItem(light);
        QTRY_COMPARE(browser->toPlainText(), text);
        dialog.close();
        QVERIFY(!light.isMimeDataLoaded());

        QScopedPointer<QMimeData> restored(rawLight.createMimeData());
        QVERIFY(restored);
        QCOMPARE(restored->formats(), mime.formats());
        for (const auto &format : mime.formats()) {
            QCOMPARE(restored->data(format), mime.data(format));
        }
        QCOMPARE(rawLight.getNormalizedText(), text);
        QCOMPARE(rawLight.normalizedTextLength(), text.size());
        QCOMPARE(rawLight.fingerprint(), fingerprint);

        // Keep the valid header and replace only this synthetic file's MIME section.
        const QString fallbackPath = QDir(temporary.path()).filePath("p14h-empty-mime.mpaste");
        QFile fallbackFile(fallbackPath);
        QVERIFY(fallbackFile.open(QIODevice::WriteOnly));
        const QByteArray header = raw.left(qsizetype(light.mimeDataFileOffset()));
        QCOMPARE(fallbackFile.write(header), qint64(header.size()));
        QDataStream fallbackStream(&fallbackFile);
        fallbackStream << quint32(0);
        QCOMPARE(fallbackStream.status(), QDataStream::Ok);
        fallbackFile.close();
        auto fallback = light;
        QVERIFY(LocalSaver::loadMimeSection(fallbackPath, light.mimeDataFileOffset(), fallback));
        QCOMPARE(fallback.getNormalizedText(), text);
        QCOMPARE(fallback.getMimeData()->text(), text);
        QVERIFY(file.open(QIODevice::ReadOnly));
        QCOMPARE(file.readAll(), raw);
    }

    void ApplicationContracts::widgetsPreviewCloseInvalidatesPending_data() {
        QTest::addColumn<int>("action");
        QTest::addColumn<bool>("dropPayload");
        for (int action = 0; action < 4; ++action) {
            QTest::newRow(qPrintable(QStringLiteral("close-%1-result").arg(action))) << action << false;
            QTest::newRow(qPrintable(QStringLiteral("close-%1-fallback").arg(action))) << action << true;
        }
    }

    void ApplicationContracts::widgetsPreviewCloseInvalidatesPending() {
        QVERIFY(RuntimeProfile::isTest());
        QVERIFY(!RuntimeProfile::systemClipboardEnabled());
        QFETCH(int, action);
        QFETCH(bool, dropPayload);
        ClipboardItemPreviewDialog dialog;
        const auto cleanup = qScopeGuard([&] { dialog.close(); });
        struct Observer : QObject {
            int payloads = 0;
            int shows = 0;
            bool drop = false;
            bool eventFilter(QObject *, QEvent *event) override {
                if (event->type() == QEvent::Show) ++shows;
                if (event->type() == QEvent::MetaCall) {
                    ++payloads;
                    return drop;
                }
                return false;
            }
        } observer;
        observer.drop = dropPayload;
        dialog.installEventFilter(&observer);
        auto *browser = dialog.findChild<QTextBrowser *>("auroraWell");
        QVERIFY(browser);
        const auto item = sample("p14m-closing", "closed synthetic body");
        dialog.showItem(item);
        QVERIFY(!dialog.isVisible());
        const QString loading = browser->toPlainText();
        if (action == 0) dialog.reject();
        if (action == 1) QVERIFY(dialog.close());
        if (action == 2) static_cast<QWidget *>(&dialog)->hide();
        if (action == 3) static_cast<QWidget *>(&dialog)->setVisible(false);
        QTRY_VERIFY(observer.payloads > 0);
        QTest::qWait(450);
        QVERIFY(!dialog.isVisible());
        QCOMPARE(observer.shows, 0);
        QCOMPARE(browser->toPlainText(), loading);
        observer.drop = false;
        dialog.showItem(sample("p14m-reopen", "reopened synthetic body"));
        QTRY_VERIFY(dialog.isVisible());
        QTRY_COMPARE(browser->toPlainText(), QStringLiteral("reopened synthetic body"));
        QCOMPARE(observer.shows, 1);
        dialog.hide();
        QTest::qWait(450);
        QVERIFY(!dialog.isVisible());
        QCOMPARE(observer.shows, 1);
    }

    void ApplicationContracts::widgetsPreviewOldResultCannotReplaceNewItem() {
        QVERIFY(RuntimeProfile::isTest());
        QVERIFY(!RuntimeProfile::systemClipboardEnabled());
        ClipboardItemPreviewDialog dialog;
        const auto cleanup = qScopeGuard([&] { dialog.close(); });
        auto *browser = dialog.findChild<QTextBrowser *>("auroraWell");
        QVERIFY(browser);
        dialog.showItem(sample("p14m-old", "old synthetic body"));
        dialog.reject();
        dialog.showItem(sample("p14m-new", "new synthetic body"));
        QTRY_VERIFY(dialog.isVisible());
        QTRY_COMPARE(browser->toPlainText(), QStringLiteral("new synthetic body"));
        QTest::qWait(450);
        QVERIFY(dialog.isVisible());
        QCOMPARE(browser->toPlainText(), QStringLiteral("new synthetic body"));
    }

    void ApplicationContracts::widgetsPreviewClosedImageCallbacksKeepZoom() {
        QVERIFY(RuntimeProfile::isTest());
        QVERIFY(!RuntimeProfile::systemClipboardEnabled());
        ClipboardItemPreviewDialog dialog;
        const auto cleanup = qScopeGuard([&] { dialog.close(); });
        auto *imageView = dialog.findChild<ZoomableImageView *>();
        QVERIFY(imageView);
        QImage image(800, 600, QImage::Format_RGB32);
        image.fill(Qt::cyan);
        QMimeData mime;
        mime.setImageData(image);
        ClipboardItem item(QPixmap(), &mime);
        item.setName("p14m-image");
        QCOMPARE(item.getContentType(), Image);
        dialog.showItem(item);
        // Deliver only the worker result. The two zero-time image fits it
        // posts remain queued until the next delivery, after explicit hide.
        QElapsedTimer wait;
        wait.start();
        while (!imageView->hasImage() && wait.elapsed() < 5000) {
            QThread::msleep(2);
            QCoreApplication::sendPostedEvents(&dialog, QEvent::MetaCall);
        }
        QVERIFY(imageView->hasImage());
        QVERIFY(dialog.isVisible());
        dialog.hide();
        imageView->zoomBy(2.0);
        const QSize zoomed = imageView->widget()->size();
        QCoreApplication::sendPostedEvents(&dialog, QEvent::MetaCall);
        QCOMPARE(imageView->widget()->size(), zoomed);
        QVERIFY(!dialog.isVisible());
        dialog.showItem(sample("p14m-after-image", "text after closed image"));
        auto *browser = dialog.findChild<QTextBrowser *>("auroraWell");
        QTRY_COMPARE(browser->toPlainText(), QStringLiteral("text after closed image"));
        QTRY_VERIFY(dialog.isVisible());
        QTest::qWait(450);
        QCOMPARE(browser->toPlainText(), QStringLiteral("text after closed image"));
    }

    void ApplicationContracts::widgetsDetailsHeaderKeepsLiteralSource() {
        QVERIFY(RuntimeProfile::isTest());
        QVERIFY(!RuntimeProfile::systemClipboardEnabled());
        ClipboardItemDetailsDialog dialog;
        const auto closeDetails = qScopeGuard([&] {
            dialog.close();
            QCoreApplication::sendPostedEvents(nullptr, QEvent::DeferredDelete);
        });
        auto *title = dialog.findChild<QLabel *>("auroraTitle");
        QVERIFY(title);
        const QStringList sources{QString(), QStringLiteral("<b>Editor</b>"), QStringLiteral("Code&lt;Lab")};
        QString typeLabel;
        for (const QString &source : sources) {
            auto item = sample(QStringLiteral("p04x-details-header"), QStringLiteral("Synthetic details body"));
            item.setSourceApp(source);
            QCOMPARE(item.getContentType(), Text);
            dialog.showItem(item);
            QTRY_VERIFY(dialog.isVisible());
            QVERIFY(title->isVisible());
            if (source.isEmpty()) {
                typeLabel = title->text();
                QVERIFY(!typeLabel.isEmpty());
            } else {
                QCOMPARE(title->text(), source + QStringLiteral(" \u00B7 ") + typeLabel);
            }
            QCOMPARE(title->textFormat(), Qt::PlainText);
            QLabel reference;
            reference.setFont(title->font());
            reference.setTextFormat(Qt::PlainText);
            reference.setText(title->text());
            reference.setContentsMargins(title->contentsMargins());
            reference.setMargin(title->margin());
            reference.setIndent(title->indent());
            reference.setWordWrap(title->wordWrap());
            reference.setAlignment(title->alignment());
            QCOMPARE(title->sizeHint(), reference.sizeHint());
            dialog.close();
            QVERIFY(!dialog.isVisible());
        }
    }

    void ApplicationContracts::widgetsPreviewHeadersKeepLiteralAliasAndSource() {
        QVERIFY(RuntimeProfile::isTest());
        QVERIFY(!RuntimeProfile::systemClipboardEnabled());
        ClipboardItemPreviewDialog dialog;
        const auto closePreview = qScopeGuard([&] {
            dialog.close();
            QCoreApplication::sendPostedEvents(nullptr, QEvent::DeferredDelete);
        });
        auto *title = dialog.findChild<QLabel *>("auroraTitle");
        auto *subtitle = dialog.findChild<QLabel *>("auroraSubtitle");
        auto *browser = dialog.findChild<QTextBrowser *>("auroraWell");
        QVERIFY(title && subtitle && browser);
        const QString alias = QStringLiteral("<b>预览别名</b> &amp; <i>保留</i>");
        const QString source = QStringLiteral("<b>来源应用</b> &amp; <i>名称</i>");
        const QString separator = QStringLiteral(" \u00B7 ");
        for (bool hasAlias : {true, false}) {
            const QString body = hasAlias ? QStringLiteral("Synthetic alias preview body")
                                          : QStringLiteral("Synthetic source fallback body");
            auto item = sample(QStringLiteral("p04k-preview-header"), body);
            item.setAlias(hasAlias ? alias : QString());
            item.setSourceApp(source);
            item.setTime(QDateTime());
            QCOMPARE(item.getContentType(), Text);
            dialog.showItem(item);
            QTRY_COMPARE(browser->toPlainText(), body);
            QTRY_VERIFY(dialog.isVisible());
            QCOMPARE(title->text(), hasAlias ? alias : source);
            if (hasAlias) {
                QCOMPARE(subtitle->text().section(separator, 0, 0), source);
            } else {
                QVERIFY(!subtitle->text().contains(source));
            }
            for (QLabel *label : {title, subtitle}) {
                QVERIFY(label->isVisible());
                QVERIFY(!label->text().isEmpty());
                QCOMPARE(label->textFormat(), Qt::PlainText);
                QLabel reference;
                reference.setFont(label->font());
                reference.setTextFormat(Qt::PlainText);
                reference.setText(label->text());
                reference.setContentsMargins(label->contentsMargins());
                reference.setMargin(label->margin());
                reference.setIndent(label->indent());
                reference.setWordWrap(label->wordWrap());
                reference.setAlignment(label->alignment());
                QCOMPARE(label->sizeHint(), reference.sizeHint());
            }
            dialog.close();
            QVERIFY(!dialog.isVisible());
        }
    }

    void ApplicationContracts::widgetsPreviewLongHeadersStayWithinScreen_data() {
        QTest::addColumn<bool>("dark");
        QTest::addColumn<int>("headerCase");
        for (bool dark : {false, true}) {
            for (int headerCase : {0, 1, 2}) {
                const QByteArray name = QByteArray(dark ? "dark-" : "light-") + QByteArray::number(headerCase);
                QTest::newRow(name.constData()) << dark << headerCase;
            }
        }
    }

    void ApplicationContracts::widgetsPreviewLongHeadersStayWithinScreen() {
        QVERIFY(RuntimeProfile::isTest());
        QVERIFY(!RuntimeProfile::systemClipboardEnabled());
        QFETCH(bool, dark);
        QFETCH(int, headerCase);
        ClipboardItemPreviewDialog dialog;
        const auto closePreview = qScopeGuard([&] { dialog.close(); });
        auto *title = dialog.findChild<QLabel *>("auroraTitle");
        auto *subtitle = dialog.findChild<QLabel *>("auroraSubtitle");
        auto *browser = dialog.findChild<QTextBrowser *>("auroraWell");
        auto *actions = dialog.findChild<QWidget *>("auroraSegment");
        auto *close = dialog.findChild<QToolButton *>("auroraClose");
        QVERIFY(title && subtitle && browser && actions && close);
        const QString longName = QStringLiteral("<b>Literal&amp;Header</b>_").repeated(100);
        const QString alias = headerCase == 0 ? longName : headerCase == 1 ? QString() : QStringLiteral("Short alias");
        const QString source = headerCase == 0 ? QStringLiteral("Synthetic source") : longName;
        const QString body = QStringLiteral("Synthetic bounded header body");
        auto item = sample(QStringLiteral("p04o-preview-header"), body);
        item.setAlias(alias);
        item.setSourceApp(source);
        item.setTime(QDateTime());
        dialog.showItem(item);
        QTRY_COMPARE(browser->toPlainText(), body);
        QTRY_VERIFY(dialog.isVisible());
        dialog.applyTheme(dark);
        QVERIFY(dialog.screen());
        const QRect available = dialog.screen()->availableGeometry();
        const int maximumWidth = qMin(980, qMax(1, available.width() - 32));
        qInfo() << "P04o headerCase" << headerCase << "dialog" << dialog.geometry()
                << "minimum" << dialog.minimumSize() << "available" << available;
        QVERIFY2(dialog.width() <= maximumWidth, qPrintable(QStringLiteral("Preview width %1 exceeds screen-bound width %2")
            .arg(dialog.width()).arg(maximumWidth)));
        QVERIFY(available.contains(dialog.frameGeometry()));
        QCOMPARE(title->text(), alias.isEmpty() ? source : alias);
        if (!alias.isEmpty()) QVERIFY(subtitle->text().contains(source));
        for (QWidget *widget : QList<QWidget *>{title, subtitle, actions, close}) {
            QVERIFY(widget->isVisible());
            QVERIFY(widget->width() > 0 && widget->height() > 0);
            QVERIFY(dialog.rect().contains(QRect(widget->mapTo(&dialog, QPoint()), widget->size())));
        }
        const QRect titleRect(title->mapTo(&dialog, QPoint()), title->size());
        const QRect subtitleRect(subtitle->mapTo(&dialog, QPoint()), subtitle->size());
        const QRect actionRect(actions->mapTo(&dialog, QPoint()), actions->size());
        QVERIFY(titleRect.right() < actionRect.left());
        QVERIFY(subtitleRect.right() < actionRect.left());
        for (QLabel *label : {title, subtitle}) {
            QCOMPARE(label->textFormat(), Qt::PlainText);
            QTextDocument tooltip;
            tooltip.setHtml(label->toolTip());
            QCOMPARE(tooltip.toPlainText(), label->text());
            const QString shown = label->fontMetrics().elidedText(label->text(), Qt::ElideRight, label->contentsRect().width());
            if (shown == label->text()) continue;
            QVERIFY(shown.endsWith(QChar(0x2026)));
            const QImage actual = label->grab().toImage();
            QLabel reference(&dialog);
            reference.setObjectName(label->objectName());
            reference.setTextFormat(Qt::PlainText);
            reference.setText(shown);
            reference.setFont(label->font());
            reference.setPalette(label->palette());
            reference.setAlignment(label->alignment());
            reference.setContentsMargins(label->contentsMargins());
            reference.setMargin(label->margin());
            reference.setIndent(label->indent());
            reference.setGeometry(label->geometry());
            reference.show();
            QCOMPARE(actual, reference.grab().toImage());
        }
        const QString imageName = QStringLiteral("artifacts/p04o-%1-%2.png").arg(dark ? "dark" : "light").arg(headerCase);
        QVERIFY(dialog.grab().save(QDir(RuntimeProfile::rootDir()).filePath(imageName)));
        dialog.close();
        item.setAlias(QStringLiteral("Short alias"));
        item.setSourceApp(QStringLiteral("Short source"));
        dialog.showItem(item);
        QTRY_VERIFY(dialog.isVisible());
        QTRY_COMPARE(browser->toPlainText(), body);
        QVERIFY(dialog.width() <= maximumWidth);
        QCOMPARE(title->text(), QStringLiteral("Short alias"));
        QVERIFY(subtitle->text().startsWith(QStringLiteral("Short source")));
        for (QLabel *label : {title, subtitle}) {
            QTextDocument tooltip;
            tooltip.setHtml(label->toolTip());
            QCOMPARE(tooltip.toPlainText(), label->text());
        }
    }

    void ApplicationContracts::widgetsPreviewBodySupportsKeyboardScroll_data() {
        QTest::addColumn<bool>("dark");
        QTest::addColumn<bool>("rich");
        for (bool dark : {false, true}) {
            for (bool rich : {false, true}) {
                const QByteArray name = QByteArray(dark ? "dark-" : "light-") + (rich ? "rich" : "plain");
                QTest::newRow(name.constData()) << dark << rich;
            }
        }
    }

    void ApplicationContracts::widgetsPreviewBodySupportsKeyboardScroll() {
        QVERIFY(RuntimeProfile::isTest());
        QVERIFY(!RuntimeProfile::systemClipboardEnabled());
        QFETCH(bool, dark);
        QFETCH(bool, rich);
        ClipboardItemPreviewDialog dialog;
        const auto cleanup = qScopeGuard([&] { dialog.close(); });
        auto *browser = dialog.findChild<QTextBrowser *>("auroraWell");
        auto *close = dialog.findChild<QToolButton *>("auroraClose");
        QVERIFY(browser && close);
        QMimeData mime;
        QStringList lines;
        for (int line = 0; line < 240; ++line) lines << QStringLiteral("Synthetic body line %1").arg(line);
        const QString text = lines.join('\n');
        mime.setText(text);
        if (rich) mime.setHtml(QStringLiteral("<p>%1</p>").arg(lines.join(QStringLiteral("</p><p>"))));
        ClipboardItem item(QPixmap(), &mime);
        item.setName(QStringLiteral("p04r-body"));
        QCOMPARE(item.getContentType(), rich ? RichText : Text);
        const auto tabToBody = [&] {
            for (int step = 0; step < 16 && QApplication::focusWidget() != browser; ++step) {
                auto *focused = QApplication::focusWidget();
                if (!focused) return false;
                QTest::keyClick(focused, Qt::Key_Tab);
            }
            return QApplication::focusWidget() == browser;
        };
        QSignalSpy paste(&dialog, &ClipboardItemPreviewDialog::pasteRequested);
        dialog.showItem(item);
        QTRY_VERIFY(dialog.isVisible());
        QTRY_VERIFY(browser->toPlainText().contains(QStringLiteral("Synthetic body line 239")));
        dialog.applyTheme(dark);
        QTRY_COMPARE(QApplication::focusWidget(), &dialog);
        QVERIFY(browser->isReadOnly());
        QCOMPARE(browser->textInteractionFlags(), Qt::TextInteractionFlags(Qt::TextSelectableByMouse));
        QCOMPARE(browser->focusPolicy(), Qt::TabFocus);
        QVERIFY(browser->tabChangesFocus());
        auto *scrollbar = browser->verticalScrollBar();
        QTRY_VERIFY(scrollbar->maximum() > 0);
        const QRect geometry = browser->geometry();
        QVERIFY(tabToBody());
        QCOMPARE(browser->geometry(), geometry);
        const auto edge = browser->grab().toImage();
        QCOMPARE(edge.pixelColor(edge.width() / 2, 0), QColor(QStringLiteral("#5B8DEF")));
        QTest::keyClick(QApplication::focusWidget(), Qt::Key_Down);
        QTRY_VERIFY(scrollbar->value() > 0);
        const int afterDown = scrollbar->value();
        QTest::keyClick(QApplication::focusWidget(), Qt::Key_PageDown);
        QTRY_VERIFY(scrollbar->value() > afterDown);
        QTest::keyClick(QApplication::focusWidget(), Qt::Key_End, Qt::ControlModifier);
        QCOMPARE(scrollbar->value(), scrollbar->maximum());
        QTest::keyClick(QApplication::focusWidget(), Qt::Key_Home, Qt::ControlModifier);
        QCOMPARE(scrollbar->value(), scrollbar->minimum());
        QTest::keyClick(QApplication::focusWidget(), Qt::Key_End);
        QCOMPARE(scrollbar->value(), scrollbar->maximum());
        QTest::keyClick(QApplication::focusWidget(), Qt::Key_Home);
        QCOMPARE(scrollbar->value(), scrollbar->minimum());
        QTest::keyClick(QApplication::focusWidget(), Qt::Key_Tab, Qt::ShiftModifier);
        QTRY_COMPARE(QApplication::focusWidget(), close);
        // Even direct stale delivery must not scroll a browser without focus.
        QKeyEvent stale(QEvent::KeyPress, Qt::Key_End, Qt::ControlModifier);
        QCoreApplication::sendEvent(browser, &stale);
        QCOMPARE(scrollbar->value(), scrollbar->minimum());
        QTest::keyClick(QApplication::focusWidget(), Qt::Key_Tab);
        QTRY_COMPARE(QApplication::focusWidget(), browser);
        QTest::keyClick(QApplication::focusWidget(), Qt::Key_Tab);
        QVERIFY(QApplication::focusWidget() != browser);
        QTest::keyClick(QApplication::focusWidget(), Qt::Key_Tab, Qt::ShiftModifier);
        QTRY_COMPARE(QApplication::focusWidget(), browser);
        QCOMPARE(paste.count(), 0);
        QTest::keyClick(QApplication::focusWidget(), Qt::Key_Return);
        QCOMPARE(paste.count(), 1);
        QCOMPARE(qvariant_cast<ClipboardItem>(paste.last().at(0)).getName(), item.getName());
        dialog.close();
        for (int key : {int(Qt::Key_Enter), int(Qt::Key_Space), int(Qt::Key_Escape)}) {
            dialog.showItem(item);
            QTRY_VERIFY(dialog.isVisible());
            QVERIFY(tabToBody());
            const int before = paste.count();
            QTest::keyClick(QApplication::focusWidget(), Qt::Key(key));
            QCOMPARE(paste.count(), before + (key == Qt::Key_Enter ? 1 : 0));
            if (key != Qt::Key_Enter) QTRY_VERIFY(!dialog.isVisible());
            dialog.close();
        }
    }

    void ApplicationContracts::widgetsPreviewActionsSupportKeyboardFocus_data() {
        QTest::addColumn<bool>("dark");
        QTest::addColumn<int>("kind");
        for (bool dark : {false, true}) {
            for (int kind : {int(Text), int(Image), int(Link)}) {
                const QByteArray name = QByteArray(dark ? "dark-" : "light-") + QByteArray::number(kind);
                QTest::newRow(name.constData()) << dark << kind;
            }
        }
    }

    void ApplicationContracts::widgetsPreviewActionsSupportKeyboardFocus() {
        QVERIFY(RuntimeProfile::isTest());
        QVERIFY(!RuntimeProfile::systemClipboardEnabled());
        QFETCH(bool, dark);
        QFETCH(int, kind);
        ClipboardItemPreviewDialog dialog;
        const auto closePreview = qScopeGuard([&] {
            dialog.close();
            QCoreApplication::sendPostedEvents(nullptr, QEvent::DeferredDelete);
        });
        auto *segment = dialog.findChild<QWidget *>("auroraSegment");
        auto *close = dialog.findChild<QToolButton *>("auroraClose");
        QVERIFY(segment && close);
        const auto actions = segment->findChildren<QPushButton *>(QString(), Qt::FindDirectChildrenOnly);
        QCOMPARE(actions.size(), 5);
        for (auto *button : actions) {
            QCOMPARE(button->focusPolicy(), Qt::TabFocus);
            QVERIFY(!button->autoDefault());
            QVERIFY(!button->isDefault());
        }
        QCOMPARE(close->focusPolicy(), Qt::TabFocus);
        auto item = sample(QStringLiteral("p04n-preview-actions"), kind == int(Link)
            ? QStringLiteral("https://example.invalid/p04n") : QStringLiteral("Synthetic keyboard preview"));
        if (kind == int(Image)) {
            QImage pixels(240, 120, QImage::Format_RGB32);
            pixels.fill(QColor(QStringLiteral("#4682b4")));
            QMimeData mime;
            mime.setImageData(pixels);
            item = ClipboardItem(QPixmap(), &mime);
            item.setName(QStringLiteral("p04n-preview-actions"));
        }
        QCOMPARE(int(item.getContentType()), kind);
        QSignalSpy paste(&dialog, &ClipboardItemPreviewDialog::pasteRequested);
        QSignalSpy copy(&dialog, &ClipboardItemPreviewDialog::copyRequested);
        QSignalSpy ocr(&dialog, &ClipboardItemPreviewDialog::ocrRequested);
        QSignalSpy save(&dialog, &ClipboardItemPreviewDialog::saveRequested);
        const auto requestCount = [&] { return paste.count() + copy.count() + ocr.count() + save.count(); };
        const auto edgeColor = [](QWidget *button) {
            const QImage pixels = button->grab().toImage();
            return pixels.pixelColor(pixels.width() / 2, qRound(pixels.devicePixelRatio()));
        };
        const auto tabTo = [](QWidget *target) {
            for (int step = 0; step < 16 && QApplication::focusWidget() != target; ++step) {
                auto *focused = QApplication::focusWidget();
                if (!focused) return false;
                QTest::keyClick(focused, Qt::Key_Tab);
                QCoreApplication::processEvents();
            }
            return QApplication::focusWidget() == target;
        };
        dialog.showItem(item);
        QTRY_VERIFY(dialog.isVisible());
        dialog.applyTheme(dark);
        QTRY_COMPARE(QApplication::focusWidget(), &dialog);
        QTest::mouseMove(&dialog, QPoint(1, 1));
        QList<QWidget *> visible;
        for (int index = 0; index < actions.size(); ++index) {
            const bool expected = index < 2 || (index == 2 && kind == int(Link))
                || (index == 3 && kind == int(Image)) || (index == 4 && kind != int(Link));
            QCOMPARE(actions.at(index)->isVisible(), expected);
            if (expected) {
                QCOMPARE(actions.at(index)->height(), 28);
                visible << actions.at(index);
            }
        }
        visible << close;
        QCOMPARE(close->size(), QSize(32, 32));
        QList<QColor> unfocusedEdges;
        QList<QRect> geometries;
        for (auto *button : visible) {
            unfocusedEdges << edgeColor(button);
            geometries << button->geometry();
        }
        const QColor focusColor(QStringLiteral("#5B8DEF"));
        for (int index = 0; index < visible.size(); ++index) {
            QTest::keyClick(QApplication::focusWidget(), Qt::Key_Tab);
            QTRY_COMPARE(QApplication::focusWidget(), visible.at(index));
            QTRY_COMPARE(edgeColor(visible.at(index)), focusColor);
            QCOMPARE(visible.at(index)->geometry(), geometries.at(index));
            if (index > 0) QTRY_COMPARE(edgeColor(visible.at(index - 1)), unfocusedEdges.at(index - 1));
            if (visible.at(index) == actions.at(1)) {
                const QString name = QStringLiteral("artifacts/p04n-%1-%2.png").arg(dark ? "dark" : "light").arg(kind);
                QVERIFY(dialog.grab().save(QDir(RuntimeProfile::rootDir()).filePath(name)));
            }
        }
        for (int index = visible.size() - 2; index >= 0; --index) {
            QTest::keyClick(QApplication::focusWidget(), Qt::Key_Tab, Qt::ShiftModifier);
            QTRY_COMPARE(QApplication::focusWidget(), visible.at(index));
            QTRY_COMPARE(edgeColor(visible.at(index)), focusColor);
            QTRY_COMPARE(edgeColor(visible.at(index + 1)), unfocusedEdges.at(index + 1));
        }
        dialog.setFocus(Qt::OtherFocusReason);
        QTRY_COMPARE(edgeColor(visible.first()), unfocusedEdges.first());
        QCOMPARE(requestCount(), 0);
        dialog.close();
        for (auto *button : actions) {
            if (!visible.contains(button) || button == actions.at(2)) continue;
            dialog.showItem(item);
            QTRY_VERIFY(dialog.isVisible());
            QTRY_COMPARE(QApplication::focusWidget(), &dialog);
            QVERIFY(tabTo(button));
            const int before = requestCount();
            QSignalSpy clicked(button, &QPushButton::clicked);
            QTest::keyClick(button, Qt::Key_Space);
            QCOMPARE(clicked.count(), 1);
            QCOMPARE(requestCount(), before + 1);
            const auto &requested = button == actions.at(0) ? paste : button == actions.at(1) ? copy
                : button == actions.at(3) ? ocr : save;
            QVERIFY(!requested.isEmpty());
            QCOMPARE(qvariant_cast<ClipboardItem>(requested.last().at(0)).getName(), item.getName());
            QCOMPARE(button->isChecked(), button == actions.at(0));
            dialog.close();
        }
        for (bool focusedCopy : {false, true}) {
            dialog.showItem(item);
            QTRY_VERIFY(dialog.isVisible());
            QTRY_COMPARE(QApplication::focusWidget(), &dialog);
            if (focusedCopy) QVERIFY(tabTo(actions.at(1)));
            const int beforePaste = paste.count();
            const int beforeOther = copy.count() + ocr.count() + save.count();
            QTest::keyClick(QApplication::focusWidget(), Qt::Key_Return);
            QCOMPARE(paste.count(), beforePaste + 1);
            QCOMPARE(copy.count() + ocr.count() + save.count(), beforeOther);
            dialog.close();
        }
        for (int mode = 0; mode < 3; ++mode) {
            dialog.showItem(item);
            QTRY_VERIFY(dialog.isVisible());
            QTRY_COMPARE(QApplication::focusWidget(), &dialog);
            if (mode == 1) QVERIFY(tabTo(actions.at(1)));
            if (mode == 2) QVERIFY(tabTo(close));
            const int before = requestCount();
            QTest::keyClick(QApplication::focusWidget(), mode == 1 ? Qt::Key_Escape : Qt::Key_Space);
            QTRY_VERIFY(!dialog.isVisible());
            QCOMPARE(requestCount(), before);
        }
    }

    void ApplicationContracts::historyRetentionConfigurationAndCheckedSaveContracts() {
        QVERIFY(RuntimeProfile::isTest());
        QVERIFY(!RuntimeProfile::systemClipboardEnabled());
        RetentionContractState restore;
        auto *settings = restore.settings;
        QTemporaryDir temporary;
        QVERIFY(temporary.isValid());
        const QString profile = temporary.filePath(QStringLiteral("p13d1-config-profile"));
        auto loaded = retentionProbe(profile);
        QVERIFY2(!loaded.contains("probeFailure"), qPrintable(loaded.value("probeFailure").toString()));
        QCOMPARE(loaded.value("value").toInt(), 1);
        QCOMPARE(loaded.value("unit").toInt(), int(MPasteSettings::RetentionMonths));
        QVERIFY(loaded.value("error").toString().isEmpty());
        const auto verifyLoad = [&](const QVariantList &raw, int value, int unit, bool invalid) {
            {
                QSettings stored(QDir(profile).filePath("settings.ini"), QSettings::IniFormat);
                stored.setFallbacksEnabled(false);
                for (int i = 0; i < retentionContractKeys.size(); ++i) {
                    if (raw.at(i).isValid()) stored.setValue(retentionContractKeys.at(i), raw.at(i));
                    else stored.remove(retentionContractKeys.at(i));
                }
                stored.setValue("main/playSound", false);
                stored.sync();
                QCOMPARE(stored.status(), QSettings::NoError);
            }
            const auto result = retentionProbe(profile);
            QVERIFY2(!result.contains("probeFailure"), qPrintable(result.value("probeFailure").toString()));
            QCOMPARE(result.value("value").toInt(), value);
            QCOMPARE(result.value("unit").toInt(), unit);
            QCOMPARE(!result.value("error").toString().isEmpty(), invalid);
            QSettings stored(QDir(profile).filePath("settings.ini"), QSettings::IniFormat);
            for (int i = 0; i < retentionContractKeys.size(); ++i) {
                QCOMPARE(stored.contains(retentionContractKeys.at(i)), raw.at(i).isValid());
                if (raw.at(i).isValid()) QCOMPARE(stored.value(retentionContractKeys.at(i)).toString(), raw.at(i).toString());
            }
        };
        verifyLoad({{}, {}, {}, {}}, 1, 2, false);
        verifyLoad({{}, {}, 30, 0}, 30, 0, false);
        verifyLoad({1, 3, 12, 2}, 1, 3, false);
        verifyLoad({9999, 3, 9999, 2}, 9999, 3, false);
        verifyLoad({88, 4, 9999, 2}, 88, 4, false);
        verifyLoad({1, 3, 30, 0}, 30, 0, false);
        verifyLoad({1, 4, 9999, 2}, 1, 4, false);
        verifyLoad({1, 0, 1, 0}, 1, 0, false);
        verifyLoad({9999, 1, 9999, 1}, 9999, 1, false);
        const QList<QVariantList> invalidConfigs{
            {1, {}, 30, 0}, {{}, 2, 30, 0}, {{}, {}, 30, {}}, {{}, {}, {}, 0},
            {1, 2, {}, {}}, {0, 2, 30, 0}, {10000, 2, 30, 0}, {1, 5, 30, 0},
            {QStringLiteral("1.5"), 2, 30, 0}, {1.5, 2, 30, 0}, {true, 2, 30, 0},
            {1, 2, QStringLiteral("oops"), 0}, {{}, {}, -1, 0}, {{}, {}, 1, 3},
            {1, QStringLiteral("1.5"), 30, 0}, {{}, {}, 1, QStringLiteral("1.5")},
            {QStringLiteral("999999999999999999999999"), 2, 30, 0}};
        for (const auto &raw : invalidConfigs) verifyLoad(raw, 1, 4, true);

        const QDateTime monthEnd(QDate(2024, 3, 31), QTime(12, 0), Qt::UTC);
        const QDateTime leapDay(QDate(2024, 2, 29), QTime(12, 0), Qt::UTC);
        QCOMPARE(MPasteSettings::historyRetentionCutoff(1, MPasteSettings::RetentionMonths, monthEnd).date(), QDate(2024, 2, 29));
        QCOMPARE(MPasteSettings::historyRetentionCutoff(1, MPasteSettings::RetentionYears, leapDay).date(), QDate(2023, 2, 28));
        QCOMPARE(MPasteSettings::historyRetentionCutoff(7, MPasteSettings::RetentionDays, monthEnd),
                 MPasteSettings::historyRetentionCutoff(1, MPasteSettings::RetentionWeeks, monthEnd));
        QVERIFY(!MPasteSettings::historyRetentionShortens(7, MPasteSettings::RetentionDays, 1, MPasteSettings::RetentionWeeks, monthEnd));
        QVERIFY(!MPasteSettings::historyRetentionShortens(1, MPasteSettings::RetentionWeeks, 7, MPasteSettings::RetentionDays, monthEnd));
        QVERIFY(MPasteSettings::historyRetentionShortens(1, MPasteSettings::RetentionMonths, 30, MPasteSettings::RetentionDays, monthEnd));
        QVERIFY(!MPasteSettings::historyRetentionShortens(30, MPasteSettings::RetentionDays, 1, MPasteSettings::RetentionMonths, leapDay));
        const QDateTime march29(QDate(2024, 3, 29), QTime(12, 0), Qt::UTC);
        QVERIFY(MPasteSettings::historyRetentionShortens(30, MPasteSettings::RetentionDays, 1, MPasteSettings::RetentionMonths, march29));
        QVERIFY(MPasteSettings::historyRetentionShortens(1, MPasteSettings::RetentionYears, 365, MPasteSettings::RetentionDays, leapDay));
        QVERIFY(MPasteSettings::historyRetentionShortens(1, MPasteSettings::RetentionForever, 1, MPasteSettings::RetentionYears, monthEnd));
        QVERIFY(!MPasteSettings::historyRetentionShortens(1, MPasteSettings::RetentionDays, 1, MPasteSettings::RetentionForever, monthEnd));
        QVERIFY(!MPasteSettings::historyRetentionCutoff(1, MPasteSettings::RetentionForever, monthEnd).isValid());
        QString error;
        for (auto unit : {MPasteSettings::RetentionDays, MPasteSettings::RetentionWeeks,
                          MPasteSettings::RetentionMonths, MPasteSettings::RetentionYears}) {
            QVERIFY(MPasteSettings::validateHistoryRetention(1, unit, monthEnd, &error));
            QVERIFY(MPasteSettings::validateHistoryRetention(9999, unit, monthEnd, &error));
        }
        QVERIFY(!MPasteSettings::validateHistoryRetention(1, MPasteSettings::RetentionDays, {}, &error));
        QVERIFY(!error.isEmpty());
        QVERIFY(!MPasteSettings::historyRetentionCutoff(0, MPasteSettings::RetentionDays, monthEnd).isValid());
        QVERIFY(!MPasteSettings::historyRetentionCutoff(1, static_cast<MPasteSettings::HistoryRetentionUnit>(77), monthEnd).isValid());
        const QDateTime earliest = QDateTime::fromMSecsSinceEpoch(
            (std::numeric_limits<qint64>::min)() + 2 * 86400000LL, Qt::UTC);
        QVERIFY(earliest.isValid());
        QVERIFY(!MPasteSettings::historyRetentionCutoff(9999, MPasteSettings::RetentionYears, earliest).isValid());
        QVERIFY(!MPasteSettings::validateHistoryRetention(9999, MPasteSettings::RetentionYears, earliest, &error));
        QVERIFY(settings->configureHistoryRetention(9999, MPasteSettings::RetentionYears, &error));
        QCOMPARE(retentionStoredValues(), QVariantList({9999, 3, 9999, 2}));
        QVERIFY(settings->configureHistoryRetention(99, MPasteSettings::RetentionForever, &error));
        QCOMPARE(retentionStoredValues(), QVariantList({1, 4, 9999, 2}));
        const auto before = retentionStoredValues();
        settings->saveSettings();
        QCOMPARE(retentionStoredValues(), before);
        QSignalSpy saved(settings, &MPasteSettings::historyRetentionConfigurationChanged);
        QVERIFY(!settings->configureHistoryRetention(0, MPasteSettings::RetentionDays, &error));
        QVERIFY(!settings->configureHistoryRetention(10000, MPasteSettings::RetentionDays, &error));
        QVERIFY(!settings->configureHistoryRetention(1, static_cast<MPasteSettings::HistoryRetentionUnit>(-1), &error));
        QVERIFY(!settings->configureHistoryRetention(1, MPasteSettings::RetentionDays, &error, {}));
        QCOMPARE(saved.count(), 0);
        QCOMPARE(settings->getHistoryRetentionUnit(), MPasteSettings::RetentionForever);
        QCOMPARE(retentionStoredValues(), before);

        HistoryRetentionSettingsWidget content;
        auto *value = content.findChild<QSpinBox *>("historyRetentionValue");
        auto *unit = content.findChild<QComboBox *>("historyRetentionUnit");
        auto *save = content.findChild<QPushButton *>("historyRetentionSave");
        auto *status = content.findChild<QLabel *>("historyRetentionStatus");
        QVERIFY(value && unit && save && status);
        value->setValue(8);
        unit->setCurrentIndex(unit->findData(MPasteSettings::RetentionForever));
        QVERIFY(!value->isEnabled());
        QVERIFY(restore.block());
        save->click();
        QCOMPARE(saved.count(), 0);
        QCOMPARE(settings->getHistoryRetentionValue(), 1);
        QCOMPARE(settings->getHistoryRetentionUnit(), MPasteSettings::RetentionForever);
        QCOMPARE(value->value(), 8);
        QVERIFY(!status->text().isEmpty());
        QVERIFY(restore.unblock());
        save->click();
        QCOMPARE(saved.count(), 1);
        QCOMPARE(value->value(), 1);
        QCOMPARE(retentionStoredValues(), before);
        QVERIFY(status->text().contains("saved", Qt::CaseInsensitive)
            || status->text().contains(QStringLiteral("保存")));
        QVERIFY(settings->configureHistoryRetention(2, MPasteSettings::RetentionYears, &error));
        loaded = retentionProbe(RuntimeProfile::rootDir());
        QVERIFY2(!loaded.contains("probeFailure"), qPrintable(loaded.value("probeFailure").toString()));
        QCOMPARE(loaded.value("value").toInt(), 2);
        QCOMPARE(loaded.value("unit").toInt(), 3);
        QVERIFY(loaded.value("error").toString().isEmpty());
    }

    void ApplicationContracts::settingsShortcutTextRemainsFullyVisible() {
        QVERIFY(RuntimeProfile::isTest());
        QVERIFY(!RuntimeProfile::systemClipboardEnabled());
        auto *settings = MPasteSettings::getInst();
        const auto originalTheme = settings->getThemeMode();
        const QString originalShortcut = settings->getShortcutStr();
        const auto restoreSettings = qScopeGuard([&] {
            settings->setThemeMode(originalTheme);
            settings->setShortcutStr(originalShortcut);
            settings->saveSettings();
        });
        const QKeySequence defaultShortcut(Qt::CTRL | Qt::SHIFT | Qt::Key_V);
        const QKeySequence longShortcut(Qt::CTRL | Qt::META | Qt::SHIFT | Qt::Key_F12);
        const QDir artifacts(QDir(RuntimeProfile::rootDir()).filePath(QStringLiteral("artifacts")));
        QVERIFY(QDir().mkpath(artifacts.path()));
        for (bool dark : {false, true}) {
            const QString themeName = dark ? "dark" : "light";
            settings->setThemeMode(dark ? MPasteSettings::ThemeDark : MPasteSettings::ThemeLight);
            settings->setShortcutStr(defaultShortcut.toString());
            MPasteSettingsWidget widgets;
            const auto closeWidget = qScopeGuard([&] { widgets.close(); });
            auto *shortcut = widgets.findChild<QKeySequenceEdit *>("shortcutEdit");
            auto *editor = shortcut ? shortcut->findChild<QLineEdit *>() : nullptr;
            auto *scroll = widgets.findChild<QScrollArea *>("settingsContentScroll");
            const auto navigation = widgets.findChildren<QToolButton *>("navBtn");
            QVERIFY(shortcut && editor && scroll);
            QCOMPARE(navigation.size(), 6);
            QCOMPARE(shortcut->maximumSequenceLength(), 1);
            const auto textArea = [editor] {
                QStyleOptionFrame option;
                option.initFrom(editor);
                option.rect = editor->contentsRect();
                option.lineWidth = editor->hasFrame()
                                   ? editor->style()->pixelMetric(QStyle::PM_DefaultFrameWidth, &option, editor) : 0;
                option.state |= QStyle::State_Sunken;
                return editor->style()->subElementRect(QStyle::SE_LineEditContents, &option, editor)
                    .marginsRemoved(editor->textMargins());
            };
            const auto fullyRevealed = [scroll](QWidget *control) {
                return scroll->viewport()->rect().contains(
                    QRect(control->mapTo(scroll->viewport(), QPoint()), control->size()));
            };
            const auto tabTo = [](QWidget *target, bool backwards) {
                for (int step = 0; step < 64 && QApplication::focusWidget() != target; ++step) {
                    auto *focused = QApplication::focusWidget();
                    if (!focused) return false;
                    QTest::keyClick(focused, backwards ? Qt::Key_Backtab : Qt::Key_Tab,
                                    backwards ? Qt::ShiftModifier : Qt::NoModifier);
                    QCoreApplication::processEvents();
                }
                return QApplication::focusWidget() == target;
            };
            const auto checkText = [&](const QKeySequence &expected, const QString &stem) {
                const QString nativeText = expected.toString(QKeySequence::NativeText);
                QTRY_COMPARE(editor->displayText(), nativeText);
                const int textWidth = editor->fontMetrics().horizontalAdvance(nativeText);
                const int cursorWidth = editor->style()->pixelMetric(QStyle::PM_TextCursorWidth, nullptr, editor);
                QTRY_VERIFY(textArea().width() >= textWidth + cursorWidth);
                QTRY_COMPARE(scroll->horizontalScrollBar()->maximum(), 0);
                QTRY_VERIFY(fullyRevealed(shortcut));
                QCoreApplication::processEvents();
                editor->setCursorPosition(0);
                QCoreApplication::processEvents();
                const QImage first = editor->grab().toImage();
                const QRectF firstCursor = editor->inputMethodQuery(Qt::ImCursorRectangle).toRectF();
                editor->setCursorPosition(editor->text().size());
                QCoreApplication::processEvents();
                const QImage last = editor->grab().toImage();
                const QRectF lastCursor = editor->inputMethodQuery(Qt::ImCursorRectangle).toRectF();
                QVERIFY(!first.isNull());
                QCOMPARE(first.size(), last.size());
                QVERIFY(first.save(artifacts.filePath(stem + "-start.png")));
                QVERIFY(last.save(artifacts.filePath(stem + "-end.png")));
                const qreal dpr = first.devicePixelRatio();
                int changedPixels = 0;
                for (int y = 0; y < first.height(); ++y) {
                    for (int x = 0; x < first.width(); ++x) {
                        const QPointF logicalPixel((x + 0.5) / dpr, (y + 0.5) / dpr);
                        if (!firstCursor.contains(logicalPixel) && !lastCursor.contains(logicalPixel)
                                && first.pixel(x, y) != last.pixel(x, y)) {
                            ++changedPixels;
                        }
                    }
                }
                qInfo() << "P04v" << stem << "nativeText" << nativeText << "font" << editor->font()
                        << "outer" << shortcut->size() << "editor" << editor->size()
                        << "textArea" << textArea() << "textWidth" << textWidth
                        << "cursor" << firstCursor << lastCursor << "changedPixels" << changedPixels;
                QCOMPARE(changedPixels, 0);
            };
            widgets.show();
            widgets.activateWindow();
            QTRY_VERIFY(widgets.isActiveWindow());
            widgets.applyTheme(dark);
            widgets.showPage(1);
            QCoreApplication::processEvents();
            navigation.at(1)->setFocus(Qt::TabFocusReason);
            QVERIFY(tabTo(shortcut, false));
            checkText(defaultShortcut, "p04v-" + themeName + "-default");
            shortcut->setKeySequence(longShortcut);
            checkText(longShortcut, "p04v-" + themeName + "-long");

            settings->setShortcutStr(longShortcut.toString());
            shortcut->setKeySequence(QKeySequence(Qt::Key_V));
            QCoreApplication::processEvents();
            QSignalSpy restoredShortcut(shortcut, &QKeySequenceEdit::keySequenceChanged);
            // The normal save path rejects a bare key and restores the saved
            // long shortcut while the outer editor's signals are blocked.
            QVERIFY(QMetaObject::invokeMethod(shortcut, "editingFinished", Qt::DirectConnection));
            QCOMPARE(restoredShortcut.count(), 0);
            QCOMPARE(shortcut->keySequence(), longShortcut);
            checkText(longShortcut, "p04v-" + themeName + "-restored");

            const int originalFontPixels = QFontInfo(editor->font()).pixelSize();
            const int enlargedFontPixels = qRound(originalFontPixels * 1.5);
            editor->setStyleSheet(QStringLiteral("font-size: %1px;").arg(enlargedFontPixels));
            QTRY_COMPARE(QFontInfo(editor->font()).pixelSize(), enlargedFontPixels);
            QTRY_VERIFY(QFontInfo(editor->font()).pixelSize() > originalFontPixels);
            checkText(longShortcut, "p04v-" + themeName + "-font");
            QTest::keyClick(shortcut, Qt::Key_Tab);
            QVERIFY(QApplication::focusWidget() != shortcut);
            QCoreApplication::processEvents();
            QTRY_VERIFY(textArea().width() >= editor->fontMetrics().horizontalAdvance(editor->displayText())
                        + editor->style()->pixelMetric(QStyle::PM_TextCursorWidth, nullptr, editor));
            QVERIFY(tabTo(shortcut, true));
            QTRY_VERIFY(fullyRevealed(shortcut));
            QVERIFY(widgets.screen()->availableGeometry().contains(widgets.frameGeometry()));
            QVERIFY(widgets.grab().save(artifacts.filePath("p04v-" + themeName + "-settings.png")));
            widgets.close();
        }
    }

    void ApplicationContracts::settingsFitShortWorkAreaAndRevealFocus() {
        QVERIFY(RuntimeProfile::isTest());
        QVERIFY(!RuntimeProfile::systemClipboardEnabled());
        auto *settings = MPasteSettings::getInst();
        const auto originalTheme = settings->getThemeMode();
        const auto restoreTheme = qScopeGuard([&] {
            settings->setThemeMode(originalTheme);
            settings->saveSettings();
        });
        settings->setThemeMode(MPasteSettings::ThemeLight);
        MPasteSettingsWidget widgets;
        const auto closeWidget = qScopeGuard([&] { widgets.close(); });
        auto *scroll = widgets.findChild<QScrollArea *>("settingsContentScroll");
        auto *stack = widgets.findChild<QStackedWidget *>("settingsStack");
        auto *titleBar = widgets.findChild<QWidget *>("titleBar");
        auto *scale = widgets.findChild<QSlider *>("itemScaleSlider");
        const auto navigation = widgets.findChildren<QToolButton *>("navBtn");
        QVERIFY(scroll && stack && titleBar && scale);
        QCOMPARE(widgets.findChildren<QScrollArea *>().size(), 1);
        QVERIFY(scroll->widget() && scroll->widget()->isAncestorOf(stack));
        QVERIFY(!scroll->isAncestorOf(titleBar));
        QCOMPARE(scroll->frameShape(), QFrame::NoFrame);
        QCOMPARE(stack->count(), 6);
        QCOMPARE(navigation.size(), 6);
        QVERIFY(QGuiApplication::primaryScreen());
        widgets.move(QGuiApplication::primaryScreen()->availableGeometry().bottomRight() + QPoint(60, 60));
        widgets.show();
        widgets.activateWindow();
        QTRY_VERIFY(widgets.isActiveWindow());
        QVERIFY(widgets.screen());
        const QRect available = widgets.screen()->availableGeometry();
        QTRY_VERIFY(available.contains(widgets.frameGeometry()));
        QTRY_COMPARE(scroll->horizontalScrollBar()->maximum(), 0);
        if (widgets.frameGeometry().height() < available.height()) {
            QTRY_COMPARE(scroll->verticalScrollBar()->maximum(), 0);
        }
        const int fittedHeight = widgets.height();
        const int fittedScrollMaximum = scroll->verticalScrollBar()->maximum();
        qInfo() << "P04u screen" << widgets.screen()->name()
                << "geometry" << widgets.screen()->geometry() << "available" << available
                << "dpr" << widgets.devicePixelRatioF() << "font" << QApplication::font()
                << "fittedFrame" << widgets.frameGeometry() << "scrollMaximum" << fittedScrollMaximum
                << "viewport" << scroll->viewport()->size()
                << "contentHint" << scroll->widget()->sizeHint()
                << "horizontalMaximum" << scroll->horizontalScrollBar()->maximum();

        // The same contract exercises overflow on a normal screen as well as a short work area.
        widgets.resize(widgets.width(), qMin(320, fittedHeight - 80));
        QTRY_VERIFY(widgets.height() < fittedHeight);
        QTRY_VERIFY(scroll->verticalScrollBar()->maximum() > 0);
        const QRect fixedTitle = titleBar->geometry();
        const auto fullyRevealed = [scroll](QWidget *control) {
            return scroll->viewport()->rect().contains(
                QRect(control->mapTo(scroll->viewport(), QPoint()), control->size()));
        };
        navigation.at(0)->setFocus(Qt::TabFocusReason);
        QTRY_COMPARE(QApplication::focusWidget(), navigation.at(0));
        for (int page = 1; page < navigation.size(); ++page) {
            QTest::keyClick(navigation.at(page - 1), Qt::Key_Down);
            QTRY_COMPARE(QApplication::focusWidget(), navigation.at(page));
            QCOMPARE(stack->currentIndex(), page);
            QVERIFY(stack->currentWidget()->isVisible());
        }
        for (int page = navigation.size() - 2; page >= 0; --page) {
            QTest::keyClick(navigation.at(page + 1), Qt::Key_Up);
            QTRY_COMPARE(QApplication::focusWidget(), navigation.at(page));
            QCOMPARE(stack->currentIndex(), page);
        }
        scroll->verticalScrollBar()->setValue(0);
        QVERIFY(!fullyRevealed(scale));
        const auto tabTo = [](QWidget *target, bool backwards) {
            for (int step = 0; step < 64 && QApplication::focusWidget() != target; ++step) {
                auto *focused = QApplication::focusWidget();
                if (!focused) return false;
                QTest::keyClick(focused, backwards ? Qt::Key_Backtab : Qt::Key_Tab,
                                backwards ? Qt::ShiftModifier : Qt::NoModifier);
                QCoreApplication::processEvents();
            }
            return QApplication::focusWidget() == target;
        };
        QVERIFY2(tabTo(scale, false), "The lower general-page control must be reachable through Tab");
        QTRY_VERIFY(fullyRevealed(scale));
        QVERIFY(scroll->verticalScrollBar()->value() > 0);
        QTest::keyClick(scale, Qt::Key_Tab);
        QVERIFY(QApplication::focusWidget() != scale);
        scroll->verticalScrollBar()->setValue(0);
        QVERIFY(!fullyRevealed(scale));
        QVERIFY2(tabTo(scale, true), "The lower general-page control must be reachable through Backtab");
        QTRY_VERIFY(fullyRevealed(scale));
        QCOMPARE(titleBar->geometry(), fixedTitle);
        QVERIFY(widgets.rect().contains(titleBar->geometry()));
        QVERIFY(!scroll->viewport()->geometry().isEmpty());
        const int shortHeight = widgets.height();
        widgets.hide();
        widgets.move(available.bottomRight() + QPoint(60, 60));
        widgets.show();
        QTRY_COMPARE(widgets.height(), fittedHeight);
        QTRY_COMPARE(scroll->verticalScrollBar()->maximum(), fittedScrollMaximum);
        QTRY_COMPARE(scroll->horizontalScrollBar()->maximum(), 0);
        QTRY_VERIFY(available.contains(widgets.frameGeometry()));
        qInfo() << "P04u shortHeight" << shortHeight << "restoredFrame" << widgets.frameGeometry()
                << "restoredScrollMaximum" << scroll->verticalScrollBar()->maximum()
                << "viewport" << scroll->viewport()->size()
                << "horizontalMaximum" << scroll->horizontalScrollBar()->maximum();
    }

    void ApplicationContracts::settingsCardStyleColumnsAdaptToAvailableWidth() {
        QVERIFY(RuntimeProfile::isTest());
        QVERIFY(!RuntimeProfile::systemClipboardEnabled());
        MPasteSettingsWidget widgets;
        const auto closeWidget = qScopeGuard([&] { widgets.close(); });
        auto *scroll = widgets.findChild<QScrollArea *>("settingsContentScroll");
        const auto choices = widgets.findChildren<QToolButton *>("cardStyleChoice");
        QVERIFY(scroll);
        QCOMPARE(choices.size(), 5);
        auto *grid = qobject_cast<QGridLayout *>(choices.first()->parentWidget()->layout());
        QVERIFY(grid);

        const auto verifyColumns = [&](int expectedColumns) {
            for (int i = 0; i < choices.size(); ++i) {
                const int idx = grid->indexOf(choices.at(i));
                QVERIFY(idx >= 0);
                int row = -1, col = -1, rowSpan = 0, colSpan = 0;
                grid->getItemPosition(idx, &row, &col, &rowSpan, &colSpan);
                QCOMPARE(row, i / expectedColumns);
                QCOMPARE(col, i % expectedColumns);
            }
        };

        widgets.show();
        QCoreApplication::processEvents();

        // Wide work area: 3 columns, no horizontal scrolling.
        widgets.setTestAvailableGeometry(QRect(0, 0, 1440, 900));
        QCoreApplication::processEvents();
        verifyColumns(3);
        QTRY_COMPARE(scroll->horizontalScrollBar()->maximum(), 0);
        const int threeColWidth = widgets.width();
        QVERIFY(threeColWidth > 0);

        // Work area just narrower than the measured 3-column width (e.g. 900-980 DIP
        // with vertical scrollbar / English copy / scaled font): must drop to 2 columns.
        const QRect narrowForThree(0, 0, qMax(760, threeColWidth - 20), 540);
        widgets.setTestAvailableGeometry(narrowForThree);
        QCoreApplication::processEvents();
        verifyColumns(2);
        QTRY_COMPARE(scroll->horizontalScrollBar()->maximum(), 0);
        QVERIFY(widgets.frameGeometry().width() <= narrowForThree.width());

        // Returning to a wide work area on the same reused dialog restores 3 columns.
        widgets.setTestAvailableGeometry(QRect(0, 0, 1440, 900));
        QCoreApplication::processEvents();
        verifyColumns(3);
        QTRY_COMPARE(scroll->horizontalScrollBar()->maximum(), 0);
    }

    void ApplicationContracts::settingsButtonsSupportKeyboardFocus() {
        QVERIFY(RuntimeProfile::isTest());
        auto *settings = MPasteSettings::getInst();
        const auto originalTheme = settings->getThemeMode();
        const bool originalSound = settings->isPlaySound();
        const auto restoreSettings = qScopeGuard([&] {
            settings->setThemeMode(originalTheme);
            settings->setPlaySound(originalSound);
            settings->saveSettings();
        });
        const QColor focusColor(QStringLiteral("#5B8DEF"));
        const auto edgeColor = [](QWidget *button) {
            const QImage pixels = button->grab().toImage();
            return pixels.pixelColor(pixels.width() / 2, qRound(pixels.devicePixelRatio()));
        };
        const auto tabTo = [](QWidget *target, Qt::KeyboardModifiers modifiers = Qt::NoModifier) {
            for (int step = 0; step < 64 && QApplication::focusWidget() != target; ++step) {
                auto *focused = QApplication::focusWidget();
                if (!focused) return false;
                QTest::keyClick(focused, Qt::Key_Tab, modifiers);
                QCoreApplication::processEvents();
            }
            return QApplication::focusWidget() == target;
        };
        const auto trackTopMatches = [](ToggleSwitch *toggle, const QColor &expected) {
            const QImage pixels = toggle->grab().toImage();
            const qreal dpr = pixels.devicePixelRatio();
            // The straight top center stays clear of the knob and rounded antialiased ends.
            const QRect sample(qRound(18 * dpr), qRound(dpr),
                               qMax(1, qRound(8 * dpr)), qMax(1, static_cast<int>(dpr)));
            if (!pixels.rect().contains(sample)) return false;
            for (int y = sample.top(); y <= sample.bottom(); ++y) {
                for (int x = sample.left(); x <= sample.right(); ++x) {
                    if (pixels.pixelColor(x, y) != expected) return false;
                }
            }
            return true;
        };
        for (bool dark : {false, true}) {
            const auto theme = dark ? MPasteSettings::ThemeDark : MPasteSettings::ThemeLight;
            settings->setThemeMode(theme);
            settings->setPlaySound(originalSound);
            MPasteSettingsWidget widgets;
            auto *stack = widgets.findChild<QStackedWidget *>("settingsStack");
            const auto navigation = widgets.findChildren<QToolButton *>("navBtn");
            auto *segment = widgets.findChild<QWidget *>("auroraSegment");
            QVERIFY(stack && segment);
            QCOMPARE(navigation.size(), 6);
            const auto themes = segment->findChildren<QPushButton *>(QString(), Qt::FindDirectChildrenOnly);
            QCOMPARE(themes.size(), 3);
            // Check before focusInEvent can add TabFocus to a programmatically focused button.
            for (auto *button : navigation) QCOMPARE(button->focusPolicy(), Qt::TabFocus);
            for (auto *button : themes) QCOMPARE(button->focusPolicy(), Qt::TabFocus);
            const auto switches = widgets.findChildren<ToggleSwitch *>();
#ifdef Q_OS_WIN
            QCOMPARE(switches.size(), 6);
#else
            QCOMPARE(switches.size(), 5);
#endif
            for (auto *toggle : switches) {
                QCOMPARE(toggle->focusPolicy(), Qt::TabFocus);
                QCOMPARE(toggle->size(), QSize(44, 22));
            }
            const auto generalSwitches = stack->widget(0)->findChildren<ToggleSwitch *>();
            QCOMPARE(generalSwitches.size(), 2);
            ToggleSwitch *soundSwitch = nullptr;
            ToggleSwitch *startupSwitch = nullptr;
            for (auto *toggle : generalSwitches) {
                if (toggle->isEnabled()) soundSwitch = toggle;
                else startupSwitch = toggle;
            }
            QVERIFY(soundSwitch && startupSwitch);
            QVERIFY(!startupSwitch->isEnabled());
            QVERIFY(!startupSwitch->isChecked());
            QCOMPARE(soundSwitch->isChecked(), originalSound);
            widgets.show();
            widgets.activateWindow();
            QTRY_VERIFY(widgets.isActiveWindow());
            widgets.applyTheme(dark);
            const auto surfaceIsDark = [&] {
                const QImage pixels = widgets.grab().toImage();
                const qreal dpr = pixels.devicePixelRatio();
                return qGray(pixels.pixel(qRound(12 * dpr), qRound(widgets.height() * 0.5 * dpr))) < 128;
            };
            QTRY_COMPARE(surfaceIsDark(), dark);
            auto *closeButton = widgets.findChild<QToolButton *>("auroraClose");
            QVERIFY(closeButton && closeButton->isVisible());
            QVERIFY(!closeButton->accessibleName().isEmpty());
            QCOMPARE(closeButton->accessibleName(), closeButton->toolTip());
            const auto windowPixels = widgets.grab().toImage();
            const auto center = closeButton->mapTo(&widgets, QRectF(closeButton->rect()).center());
            const auto sampleClose = [&](qreal horizontal, qreal vertical) {
                const auto point = (center + QPointF(horizontal, vertical)) * windowPixels.devicePixelRatio();
                return qGray(windowPixels.pixel(qFloor(point.x()), qFloor(point.y())));
            };
            const auto background = sampleClose(0, -5);
            for (qreal column : {-2.5, 2.5}) {
                for (qreal row : {-2.5, 2.5}) {
                    QVERIFY(qAbs(sampleClose(column, row) - background) > 45);
                }
            }
            for (auto *button : navigation) {
                QCOMPARE(button->size(), QSize(180, 40));
            }
            auto *outsideGroup = widgets.findChild<QSlider *>("itemScaleSlider");
            QVERIFY(outsideGroup && outsideGroup->isVisible() && outsideGroup->isEnabled());
            outsideGroup->setFocus(Qt::TabFocusReason);
            QTRY_COMPARE(QApplication::focusWidget(), outsideGroup);
            QVERIFY2(tabTo(navigation.at(0)), "Sidebar is unreachable through Tab navigation");
            // Qt keeps one Tab entry per exclusive group and moves within it with arrows.
            QCOMPARE(navigation.at(0)->focusPolicy(), Qt::TabFocus);
            for (int i = 1; i < navigation.size(); ++i) {
                QCOMPARE(navigation.at(i)->focusPolicy(), Qt::NoFocus);
            }
            QTest::keyClick(navigation.at(0), Qt::Key_Down);
            QCOMPARE(QApplication::focusWidget(), navigation.at(1));
            QTRY_COMPARE(edgeColor(navigation.at(1)), focusColor);
            QTest::keyClick(navigation.at(1), Qt::Key_Space);
            QCOMPARE(stack->currentIndex(), 1);
            QVERIFY(navigation.at(1)->isChecked());
            QCOMPARE(edgeColor(navigation.at(1)), focusColor);
            const QString themeName = dark ? QStringLiteral("dark") : QStringLiteral("light");
            QVERIFY(widgets.grab().save(QDir(RuntimeProfile::rootDir()).filePath("artifacts/p04e-" + themeName + "-nav.png")));
            QTest::keyClick(navigation.at(1), Qt::Key_Up);
            QCOMPARE(QApplication::focusWidget(), navigation.at(0));
            QTRY_VERIFY(edgeColor(navigation.at(1)) != focusColor);
            QCOMPARE(navigation.at(1)->size(), QSize(180, 40));
            QTest::keyClick(navigation.at(0), Qt::Key_Space);
            QCOMPARE(stack->currentIndex(), 0);
            for (int i = 1; i < navigation.size(); ++i) {
                QTest::keyClick(navigation.at(i - 1), Qt::Key_Down);
                QCOMPARE(QApplication::focusWidget(), navigation.at(i));
                QCOMPARE(stack->currentIndex(), i);
                if (i == 3 || i == 4)
                    QVERIFY(widgets.grab().save(QDir(RuntimeProfile::rootDir()).filePath(
                        "artifacts/p04z-" + themeName + "-settings-page-" + QString::number(i) + ".png")));
            }
            for (int i = navigation.size() - 2; i >= 0; --i) {
                QTest::keyClick(navigation.at(i + 1), Qt::Key_Up);
                QCOMPARE(QApplication::focusWidget(), navigation.at(i));
                QCOMPARE(stack->currentIndex(), i);
            }
            const int targetIndex = dark ? 2 : 1;
            QVERIFY2(tabTo(themes.at(0)), "Theme segment is unreachable through Tab navigation");
            QCOMPARE(themes.at(0)->focusPolicy(), Qt::TabFocus);
            QTest::keyClick(themes.at(0), Qt::Key_Space);
            QCOMPARE(settings->getThemeMode(), MPasteSettings::ThemeSystem);
            QTest::keyClick(themes.at(0), Qt::Key_Right);
            QCOMPARE(QApplication::focusWidget(), themes.at(1));
            QCOMPARE(settings->getThemeMode(), MPasteSettings::ThemeLight);
            QTRY_COMPARE(edgeColor(themes.at(1)), focusColor);
            QTest::keyClick(themes.at(1), Qt::Key_Right);
            QCOMPARE(QApplication::focusWidget(), themes.at(2));
            QCOMPARE(settings->getThemeMode(), MPasteSettings::ThemeDark);
            if (!dark) QTest::keyClick(themes.at(2), Qt::Key_Left);
            QCOMPARE(QApplication::focusWidget(), themes.at(targetIndex));
            QTest::keyClick(themes.at(targetIndex), Qt::Key_Space);
            QCOMPARE(settings->getThemeMode(), theme);
            QVERIFY(themes.at(targetIndex)->isChecked());
            QTRY_COMPARE(edgeColor(themes.at(targetIndex)), focusColor);
            const QSize focusedSize = themes.at(targetIndex)->size();
            QCOMPARE(focusedSize.height(), 28);
            QVERIFY(widgets.grab().save(QDir(RuntimeProfile::rootDir()).filePath("artifacts/p04e-" + themeName + "-theme.png")));
            QTest::keyClick(themes.at(targetIndex), Qt::Key_Tab, Qt::ShiftModifier);
            QVERIFY(QApplication::focusWidget() != themes.at(targetIndex));
            QTRY_VERIFY(edgeColor(themes.at(targetIndex)) != focusColor);
            QCOMPARE(themes.at(targetIndex)->size(), focusedSize);

            QSignalSpy soundToggled(soundSwitch, &QAbstractButton::toggled);
            QVERIFY(soundToggled.isValid());
            int enabledSwitchCount = 0;
            for (int pageIndex : {0, 3, 4}) {
                navigation.at(pageIndex)->click();
                QCOMPARE(stack->currentIndex(), pageIndex);
                QTest::mouseMove(&widgets, QPoint(12, 12));
                const auto pageSwitches = stack->currentWidget()->findChildren<ToggleSwitch *>();
                for (auto *toggle : pageSwitches) {
                    if (!toggle->isEnabled()) continue;
                    ++enabledSwitchCount;
                    QVERIFY(toggle->isVisible());
                    navigation.at(pageIndex)->setFocus(Qt::TabFocusReason);
                    QTRY_COMPARE(QApplication::focusWidget(), navigation.at(pageIndex));
                    const bool hovered = toggle->underMouse();
                    const int stateCount = toggle == soundSwitch ? 2 : 1;
                    for (int state = 0; state < stateCount; ++state) {
                        if (state == 1) {
                            QVERIFY2(tabTo(toggle), "Copy sound switch is unreachable before Space activation");
                            QCOMPARE(soundToggled.count(), 0);
                            QTest::keyClick(toggle, Qt::Key_Space);
                            QCOMPARE(soundToggled.count(), 1);
                            QCOMPARE(soundSwitch->isChecked(), !originalSound);
                            QCOMPARE(settings->isPlaySound(), !originalSound);
                            QSettings stored(RuntimeProfile::settingsFile(), QSettings::IniFormat);
                            stored.setFallbacksEnabled(false);
                            QVERIFY(stored.contains("main/playSound"));
                            QCOMPARE(stored.value("main/playSound").toBool(), !originalSound);
                            QTest::keyClick(toggle, Qt::Key_Tab);
                        }
                        const bool checked = toggle->isChecked();
                        QTRY_COMPARE(toggle->property("handlePos").toReal(), checked ? 1.0 : 0.0);
                        const QColor trackColor(checked
                            ? (hovered ? "#006CBC" : "#0078D4")
                            : (hovered ? "#999999" : "#B0B0B0"));
                        const QColor outlineColor(checked ? "#ffffff" : "#26262c");
                        QVERIFY(QApplication::focusWidget() != toggle);
                        QTRY_VERIFY(trackTopMatches(toggle, trackColor));
                        QVERIFY2(tabTo(toggle), "Enabled settings switch is unreachable through Tab navigation");
                        QCOMPARE(toggle->isChecked(), checked);
                        QCOMPARE(toggle->underMouse(), hovered);
                        QTRY_VERIFY(trackTopMatches(toggle, outlineColor));
                        QTest::keyClick(toggle, Qt::Key_Tab);
                        QVERIFY(QApplication::focusWidget() != toggle);
                        QCOMPARE(toggle->isChecked(), checked);
                        QCOMPARE(toggle->underMouse(), hovered);
                        QTRY_VERIFY(trackTopMatches(toggle, trackColor));
                        QVERIFY2(tabTo(toggle, Qt::ShiftModifier),
                                 "Enabled settings switch is unreachable through Shift+Tab navigation");
                        QCOMPARE(toggle->isChecked(), checked);
                        QCOMPARE(toggle->underMouse(), hovered);
                        QTRY_VERIFY(trackTopMatches(toggle, outlineColor));
                        if (toggle == soundSwitch && state == 1) {
                            QVERIFY(widgets.grab().save(QDir(RuntimeProfile::rootDir())
                                .filePath("artifacts/p04m-" + themeName + "-switch.png")));
                        }
                        QTest::keyClick(toggle, Qt::Key_Tab, Qt::ShiftModifier);
                        QVERIFY(QApplication::focusWidget() != toggle);
                        QCOMPARE(toggle->isChecked(), checked);
                        QCOMPARE(toggle->underMouse(), hovered);
                        QTRY_VERIFY(trackTopMatches(toggle, trackColor));
                        QCOMPARE(toggle->size(), QSize(44, 22));
                    }
                }
            }
#ifdef Q_OS_WIN
            QCOMPARE(enabledSwitchCount, 5);
#else
            QCOMPARE(enabledSwitchCount, 4);
#endif
            QCOMPARE(soundToggled.count(), 1);
            QVERIFY(!startupSwitch->isEnabled());
            QVERIFY(!startupSwitch->isChecked());
            QTest::mouseClick(closeButton, Qt::LeftButton);
            QTRY_VERIFY(!widgets.isVisible());
        }
        settings->setThemeMode(originalTheme);
        settings->setPlaySound(originalSound);
        settings->saveSettings();
        QCOMPARE(settings->getThemeMode(), originalTheme);
        QCOMPARE(settings->isPlaySound(), originalSound);
        QSettings restored(RuntimeProfile::settingsFile(), QSettings::IniFormat);
        restored.setFallbacksEnabled(false);
        QVERIFY(restored.contains("main/playSound"));
        QCOMPARE(restored.value("main/playSound").toBool(), originalSound);
    }

    void ApplicationContracts::historyRetentionSharedHostsAndCaptureContracts() {
        QVERIFY(RuntimeProfile::isTest());
        RetentionContractState restore;
        auto *settings = restore.settings;
        const int originalScale = settings->getItemScale();
        const auto restoreScale = qScopeGuard([&] {
            settings->setItemScale(originalScale);
            settings->saveSettings();
        });
        QString error;
        QVERIFY(settings->configureHistoryRetention(30, MPasteSettings::RetentionDays, &error));
        QSignalSpy saved(settings, &MPasteSettings::historyRetentionConfigurationChanged);
        const auto stored = retentionStoredValues();
        MPasteSettingsWidget widgets;
        widgets.show();
        auto *content = widgets.findChild<HistoryRetentionSettingsWidget *>();
        QVERIFY(content);
        auto *value = content->findChild<QSpinBox *>("historyRetentionValue");
        auto *unit = content->findChild<QComboBox *>("historyRetentionUnit");
        auto *save = content->findChild<QPushButton *>("historyRetentionSave");
        QVERIFY(value && unit && save);
        const auto sendSystemHideAndRestore = [&] {
            // Model the spontaneous visibility events sent by window-system minimization.
            QHideEvent hidden;
            QShowEvent restored;
            QSpontaneKeyEvent::setSpontaneous(&hidden);
            QSpontaneKeyEvent::setSpontaneous(&restored);
            const bool hideHandled = qApp->notify(content, &hidden);
            const bool showHandled = qApp->notify(&widgets, &restored);
            return hideHandled && showHandled;
        };
        value->setValue(1);
        unit->setCurrentIndex(unit->findData(MPasteSettings::RetentionDays));
        QVERIFY(sendSystemHideAndRestore());
        QCOMPARE(value->value(), 1);
        QCOMPARE(unit->currentData().toInt(), int(MPasteSettings::RetentionDays));
        QCOMPARE(retentionStoredValues(), stored);
        QCOMPARE(saved.count(), 0);
        auto *scale = widgets.findChild<QSlider *>("itemScaleSlider");
        QVERIFY(scale);
        scale->setValue(scale->value() == scale->maximum() ? scale->minimum() : scale->value() + 1);
        QCOMPARE(value->value(), 1);
        QCOMPARE(retentionStoredValues(), stored);
        QCOMPARE(saved.count(), 0);
        QVERIFY(QMetaObject::invokeMethod(&widgets, "accept", Qt::DirectConnection));
        QCOMPARE(saved.count(), 0);
        QCOMPARE(retentionStoredValues(), stored);
        QCOMPARE(settings->getHistoryRetentionValue(), 30);
        widgets.show();
        QCOMPARE(value->value(), 30);
        value->setValue(1);
        save->click();
        QPointer<QMessageBox> confirmation = widgets.findChild<QMessageBox *>("historyRetentionConfirmation");
        QVERIFY(confirmation && confirmation->isVisible());
        QVERIFY(sendSystemHideAndRestore());
        QVERIFY(confirmation && confirmation->isVisible());
        QCOMPARE(widgets.findChild<QMessageBox *>("historyRetentionConfirmation"), confirmation.data());
        QCOMPARE(value->value(), 1);
        QCOMPARE(saved.count(), 0);
        confirmation->button(QMessageBox::Cancel)->click();
        QTRY_VERIFY(!confirmation);
        QCOMPARE(value->value(), 1);
        QCOMPARE(saved.count(), 0);
        QCOMPARE(retentionStoredValues(), stored);
        save->click();
        confirmation = widgets.findChild<QMessageBox *>("historyRetentionConfirmation");
        QVERIFY(confirmation);
        confirmation->button(QMessageBox::Save)->click();
        QTRY_VERIFY(!confirmation);
        QCOMPARE(saved.count(), 1);
        QCOMPARE(settings->getHistoryRetentionValue(), 1);
        QCOMPARE(settings->getHistoryRetentionUnit(), MPasteSettings::RetentionDays);
        value->setValue(9);
        QVERIFY(settings->configureHistoryRetention(2, MPasteSettings::RetentionWeeks, &error));
        QCOMPARE(value->value(), 9);
        content->beginSession();
        QCOMPARE(value->value(), 2);
        QCOMPARE(unit->currentData().toInt(), int(MPasteSettings::RetentionWeeks));
        QVERIFY(!widgets.findChild<QMessageBox *>("historyRetentionConfirmation"));
        widgets.close();

#ifdef MPASTE_ENABLE_QUICK_UI
        QTemporaryDir metadata;
        QVERIFY(metadata.isValid());
        const QString suffix = QUuid::createUuid().toString(QUuid::Id128);
        ClipboardBoardSession history("p13d1-history-" + suffix);
        BufferedCaptureMonitor *monitor = new BufferedCaptureMonitor;
        ClipboardApplication application({{"history", &history}}, &history, nullptr,
                                         std::unique_ptr<ClipboardMonitor>(monitor));
        auto host = std::make_unique<QuickPanelHost>(&application, nullptr, metadata.filePath("pinboards.json"));
        QVERIFY2(host->initialize(&error), qPrintable(error));
        const auto originalTheme = settings->getThemeMode();
        const auto restoreTheme = qScopeGuard([&] { settings->setThemeMode(originalTheme); });
        settings->setThemeMode(MPasteSettings::ThemeLight);
        host->showPanel();
        host->openHistoryRetentionSettings();
        QPointer<QDialog> dialog = retentionDialog();
        QVERIFY(dialog && dialog->isVisible());
        QVERIFY(!host->window()->isVisible());
        QVERIFY(!host->presentationVisible());
        auto *quickContent = dialog->findChild<HistoryRetentionSettingsWidget *>();
        QVERIFY(quickContent);
        auto *quickValue = quickContent->findChild<QSpinBox *>("historyRetentionValue");
        auto *quickUnit = quickContent->findChild<QComboBox *>("historyRetentionUnit");
        auto *quickSave = quickContent->findChild<QPushButton *>("historyRetentionSave");
        QVERIFY(quickValue && quickUnit && quickSave);
        const auto artifacts = QDir(RuntimeProfile::rootDir()).filePath("artifacts");
        const auto checkViewport = [&] {
            auto *scroll = dialog->findChild<QScrollArea *>("historyRetentionScroll");
            QVERIFY(scroll);
            QTRY_COMPARE(scroll->horizontalScrollBar()->maximum(), 0);
            QTRY_COMPARE(scroll->verticalScrollBar()->maximum(), 0);
            for (QWidget *control : QList<QWidget *>{quickValue, quickUnit, quickSave}) {
                QTRY_VERIFY2(scroll->viewport()->rect().contains(
                    QRect(control->mapTo(scroll->viewport(), QPoint()), control->size())), qPrintable(control->objectName()));
            }
        };
        QTRY_VERIFY(dialog->isVisible() && quickSave->width() > 0 && quickValue->hasFocus());
        checkViewport();
        QVERIFY(dialog->grab().save(artifacts + "/retention-light.png"));
        auto *title = dialog->findChild<QLabel *>("historyRetentionTitle");
        auto *closeButton = dialog->findChild<QToolButton *>("auroraClose");
        auto *tokens = host->window()->property("presentationTokens").value<QObject *>();
        QVERIFY(title && closeButton && tokens);
        QCOMPARE(title->text(), dialog->windowTitle());
        QVERIFY(!closeButton->accessibleName().isEmpty());
        QCOMPARE(dialog->font().family(), host->uiFontFamily());
        QVERIFY(dialog->windowFlags().testFlag(Qt::FramelessWindowHint));
        QVERIFY(dialog->testAttribute(Qt::WA_TranslucentBackground));
        QVERIFY(host->availableWorkArea().contains(dialog->frameGeometry()));
        const auto checkSurface = [&] {
            const QImage frame = dialog->grab().toImage();
            QVERIFY(!frame.isNull());
            QCOMPARE(frame.pixelColor(0, 0).alpha(), 0);
            QCOMPARE(frame.pixelColor(frame.width() / 2, qRound(5 * frame.devicePixelRatio())),
                     tokens->property("formSurface").value<QColor>());
            QCOMPARE(title->palette().color(QPalette::WindowText), tokens->property("ink").value<QColor>());
            for (QWidget *control : QList<QWidget *>{title, closeButton, quickValue, quickUnit, quickSave}) {
                const QRect bounds(control->mapTo(dialog, QPoint()), control->size());
                QVERIFY2(dialog->rect().contains(bounds), qPrintable(control->objectName()));
            }
        };
        checkSurface();
        auto *scroll = dialog->findChild<QScrollArea *>("historyRetentionScroll");
        QVERIFY(scroll);
        scroll->setMaximumHeight(84);
        QTRY_VERIFY(scroll->verticalScrollBar()->maximum() > 0);
        QTest::keyClick(quickValue, Qt::Key_Tab);
        QTRY_VERIFY(quickUnit->hasFocus());
        QTest::keyClick(quickUnit, Qt::Key_Tab);
        QTRY_VERIFY(quickSave->hasFocus());
        QTRY_VERIFY(scroll->viewport()->rect().contains(QRect(quickSave->mapTo(scroll->viewport(), QPoint()), quickSave->size())));
        QCOMPARE(scroll->horizontalScrollBar()->maximum(), 0);
        QVERIFY(dialog->grab().save(artifacts + "/retention-scroll.png"));
        scroll->setMaximumHeight(QWIDGETSIZE_MAX);
        quickValue->setFocus(Qt::TabFocusReason);
        checkViewport();
        quickValue->setValue(1);
        quickUnit->setCurrentIndex(quickUnit->findData(MPasteSettings::RetentionDays));
        settings->setThemeMode(MPasteSettings::ThemeDark);
        QTRY_VERIFY(tokens->property("dark").toBool());
        QTRY_COMPARE(title->palette().color(QPalette::WindowText), tokens->property("ink").value<QColor>());
        checkSurface();
        checkViewport();
        QVERIFY(dialog->grab().save(artifacts + "/retention-dark.png"));
        host->openHistoryRetentionSettings();
        QCOMPARE(retentionDialog(), dialog.data());
        QCOMPARE(quickValue->value(), 1);
        host->showPanel();
        host->togglePanel();
        QVERIFY(!host->window()->isVisible());
        quickSave->click();
        confirmation = dialog->findChild<QMessageBox *>("historyRetentionConfirmation");
        QVERIFY(confirmation && confirmation->isVisible());
        QCOMPARE(confirmation->defaultButton(), confirmation->button(QMessageBox::Cancel));
        QVERIFY(!quickValue->isEnabled() && !quickUnit->isEnabled() && !quickSave->isEnabled());
        QVERIFY(confirmation->grab().save(artifacts + "/retention-confirmation.png"));
        host->showPanel();
        host->togglePanel();
        QVERIFY(!host->window()->isVisible());
        // Changing the applied policy during confirmation requires a fresh decision.
        QVERIFY(settings->configureHistoryRetention(3, MPasteSettings::RetentionWeeks, &error));
        auto *firstConfirmation = confirmation.data();
        firstConfirmation->button(QMessageBox::Save)->click();
        QTRY_VERIFY(!confirmation);
        confirmation = dialog->findChild<QMessageBox *>("historyRetentionConfirmation");
        QVERIFY(confirmation && confirmation->isVisible());
        QCOMPARE(settings->getHistoryRetentionValue(), 3);
        confirmation->button(QMessageBox::Cancel)->click();
        QTRY_VERIFY(!confirmation);
        QCOMPARE(quickValue->value(), 1);
        quickSave->click();
        confirmation = dialog->findChild<QMessageBox *>("historyRetentionConfirmation");
        QVERIFY(confirmation);
        confirmation->button(QMessageBox::Save)->click();
        QTRY_VERIFY(!confirmation);
        QCOMPARE(settings->getHistoryRetentionValue(), 1);
        QCOMPARE(settings->getHistoryRetentionUnit(), MPasteSettings::RetentionDays);
        QVERIFY(dialog->isVisible());
        QVERIFY(!host->window()->isVisible());
        checkViewport();
        QVERIFY(dialog->grab().save(artifacts + "/retention-saved.png"));
        const auto appliedValues = retentionStoredValues();
        quickValue->setValue(7);
        QTest::mouseClick(closeButton, Qt::LeftButton);
        QTRY_VERIFY(!dialog);
        QCOMPARE(retentionStoredValues(), appliedValues);
        QTranslator translation;
        const QDir appDirectory(QCoreApplication::applicationDirPath());
        QVERIFY(translation.load(appDirectory.filePath("translations/MPaste_zh_CN.qm"))
            || translation.load(appDirectory.filePath("../translations/MPaste_zh_CN.qm")));
        QVERIFY(QCoreApplication::installTranslator(&translation));
        const auto removeTranslation = qScopeGuard([&] { QCoreApplication::removeTranslator(&translation); });
        settings->setThemeMode(MPasteSettings::ThemeLight);
        host->showPanel();
        QVERIFY(QMetaObject::invokeMethod(host->window(), "showClipboardSettings"));
        auto *preferences = host->window()->findChild<QObject *>("clipboardSettings");
        QVERIFY(preferences);
        QTRY_VERIFY(preferences->property("opened").toBool());
        auto *entry = preferences->findChild<QQuickItem *>("openHistoryRetentionButton");
        QVERIFY(entry);
        entry->forceActiveFocus(Qt::TabFocusReason);
        QTRY_VERIFY(entry->hasActiveFocus());
        QTest::keyClick(host->window(), Qt::Key_Space);
        QTRY_VERIFY(retentionDialog() && retentionDialog()->isVisible());
        QTRY_VERIFY(!preferences->property("visible").toBool());
        QVERIFY(!host->window()->isVisible());
        dialog = retentionDialog();
        QVERIFY(dialog);
        quickContent = dialog->findChild<HistoryRetentionSettingsWidget *>();
        QVERIFY(quickContent);
        quickValue = quickContent->findChild<QSpinBox *>("historyRetentionValue");
        quickUnit = quickContent->findChild<QComboBox *>("historyRetentionUnit");
        quickSave = quickContent->findChild<QPushButton *>("historyRetentionSave");
        QVERIFY(quickValue && quickUnit && quickSave);
        QCOMPARE(dialog->windowTitle(), QStringLiteral("历史保留设置"));
        QCOMPARE(quickSave->text(), QStringLiteral("保存"));
        QTRY_VERIFY(quickValue->hasFocus());
        checkViewport();
        QVERIFY(dialog->grab().save(artifacts + "/retention-zh.png"));
        QCOMPARE(quickValue->value(), 1);
        QVERIFY(settings->configureHistoryRetention(1, MPasteSettings::RetentionForever, &error));
        quickValue->setValue(1);
        quickUnit->setCurrentIndex(quickUnit->findData(MPasteSettings::RetentionDays));
        quickSave->click();
        confirmation = dialog->findChild<QMessageBox *>("historyRetentionConfirmation");
        QVERIFY(confirmation);
        QVERIFY(confirmation->grab().save(artifacts + "/retention-zh-confirmation.png"));
        host.reset();
        QVERIFY(!dialog);
        QVERIFY(!confirmation);

        settings->setHistoryViewMode(MPasteSettings::ViewModeContinuous);
        QVERIFY(settings->configureHistoryRetention(1, MPasteSettings::RetentionForever, &error));
        auto expired = sample("p13d1-expired-" + suffix, "p13d1 old capture body");
        expired.setTime(QDateTime::currentDateTime().addDays(-5));
        history.service()->saveItemQuiet(expired);
        history.loadFromSaveDirDeferred();
        QTRY_VERIFY(history.service()->isIndexReady());
        QTRY_VERIFY(!history.service()->deferredLoadActive());
        QTRY_VERIFY(history.model()->rowForName(expired.getName()) >= 0);
        const QString expiredPath = history.service()->filePathForName(expired.getName());
        QVERIFY(settings->configureHistoryRetention(1, MPasteSettings::RetentionDays, &error));
        QVERIFY(QFileInfo::exists(expiredPath));
        QVERIFY(history.model()->rowForName(expired.getName()) >= 0);
        monitor->push(sample("p13d1-new-" + suffix, "p13d1 next normal capture"));
        QTRY_VERIFY(!QFileInfo::exists(expiredPath));
        QTRY_VERIFY(history.model()->rowForName(expired.getName()) < 0);
#else
        QSKIP("Quick lifecycle and normal capture connection require the approved Quick-enabled build");
#endif
    }

    void ApplicationContracts::captureExclusionPreferencePersists() {
        auto *settings = MPasteSettings::getInst();
        const bool originalValue = settings->isExcludeFromCapture();
        QVERIFY(!originalValue);
        const auto restore = qScopeGuard([settings, originalValue]() {
            settings->setExcludeFromCapture(originalValue);
            settings->saveSettings();
        });
        settings->setExcludeFromCapture(false);
        settings->setExcludeFromCapture(true);
        settings->saveSettings();

        QSettings persisted(RuntimeProfile::settingsFile(), QSettings::IniFormat);
        persisted.setFallbacksEnabled(false);
        QCOMPARE(persisted.value(QStringLiteral("privacy/excludeFromCapture")).toBool(), true);
    }

    void ApplicationContracts::widgetSearchFiltersLargeLightweightHistories() {
        const QList<int> historySizes{100, 1000, 10000};
        for (const int historySize : historySizes) {
            ClipboardBoardModel model;
            const QString longText = QString(1024, QLatin1Char('x'));
            for (int row = 0; row < historySize; ++row) {
                QMimeData mime;
                mime.setText(longText + (row == historySize - 1
                    ? QStringLiteral(" target-%1").arg(historySize)
                    : QString()));
                ClipboardItem item = ClipboardItem::createLightweight(QPixmap(), &mime);
                item.setName(QStringLiteral("P14a-%1-%2").arg(historySize).arg(row));
                if (row == 0) item.setAlias(QStringLiteral("needle-alias"));
                if (row == 1) item.setTitle(QStringLiteral("needle-title"));
                if (row == 2) item.setUrl(QStringLiteral("https://example.com/needle-url"));
                model.appendItem(item, false);
            }

            if (historySize >= 3) {
                QVERIFY(model.itemPtrAt(0)->contains(QStringLiteral("NEEDLE-ALIAS")));
                QVERIFY(model.itemPtrAt(1)->contains(QStringLiteral("NEEDLE-TITLE")));
                QVERIFY(model.itemPtrAt(2)->contains(QStringLiteral("NEEDLE-URL")));
            }

            ClipboardBoardProxyModel loadedFilter;
            loadedFilter.setSourceModel(&model);
            ClipboardBoardProxyModel visibleFilter;
            visibleFilter.setSourceModel(&loadedFilter);
            const QString keyword = QStringLiteral("TARGET-%1").arg(historySize);
            QVector<qint64> copiedScanTimings;
            QVector<qint64> proxyFilterTimings;
            const auto measureCopiedScan = [&model, historySize](const QString &query) {
                QElapsedTimer timer;
                timer.start();
                int matches = 0;
                for (int row = 0; row < historySize; ++row) {
                    const ClipboardItem copied = model.data(model.index(row, 0), ClipboardBoardModel::ItemRole)
                                                     .value<ClipboardItem>();
                    if (!copied.getName().isEmpty() && copied.contains(query)) {
                        ++matches;
                    }
                }
                return qMakePair(timer.nsecsElapsed(), matches);
            };
            const auto measureProxyFilter = [&visibleFilter, historySize](const QString &query) {
                QElapsedTimer timer;
                timer.start();
                visibleFilter.setKeyword(query);
                const int count = visibleFilter.rowCount();
                const QString matchName = count == 1
                    ? visibleFilter.index(0, 0).data(ClipboardBoardModel::NameRole).toString()
                    : QString();
                return qMakePair(timer.nsecsElapsed(), qMakePair(count, matchName));
            };

            // Prime model, MIME and allocator paths before collecting paired samples.
            measureCopiedScan(keyword);
            measureProxyFilter(keyword);
            measureCopiedScan(keyword.toLower());
            measureProxyFilter(keyword.toLower());
            for (int round = 0; round < 5; ++round) {
                const QString query = round % 2 == 0 ? keyword : keyword.toLower();
                const auto copiedScan = measureCopiedScan(query);
                QCOMPARE(copiedScan.second, 1);
                copiedScanTimings.append(copiedScan.first);

                const auto proxyFilter = measureProxyFilter(query);
                QCOMPARE(proxyFilter.second.first, 1);
                QCOMPARE(proxyFilter.second.second,
                         QStringLiteral("P14a-%1-%2").arg(historySize).arg(historySize - 1));
                proxyFilterTimings.append(proxyFilter.first);
            }
            std::sort(copiedScanTimings.begin(), copiedScanTimings.end());
            std::sort(proxyFilterTimings.begin(), proxyFilterTimings.end());
            qInfo().noquote() << QStringLiteral("[P14a-search] rows=%1 copiedItemScanMs=%2 proxyFilterAndCountMs=%3")
                                     .arg(historySize)
                                     .arg(copiedScanTimings.at(2) / 1000000.0, 0, 'f', 3)
                                     .arg(proxyFilterTimings.at(2) / 1000000.0, 0, 'f', 3);
        }
    }

    void ApplicationContracts::widgetSearchPaginationUsesFilteredProxyRows() {
        ClipboardBoardModel model;
        for (int row = 0; row < 100; ++row) {
            QMimeData mime;
            const bool matchesPageQuery = row == 10 || row == 50 || row == 90;
            mime.setText(matchesPageQuery ? QStringLiteral("page-match") : QStringLiteral("ordinary"));
            ClipboardItem item = ClipboardItem::createLightweight(QPixmap(), &mime);
            item.setName(QStringLiteral("P14a-page-%1").arg(row));
            model.appendItem(item, false);
        }

        ClipboardBoardProxyModel searchFilter;
        searchFilter.setSourceModel(&model);
        searchFilter.setKeyword(QStringLiteral("page-match"));

        ClipboardBoardProxyModel pageFilter;
        pageFilter.setSourceModel(&searchFilter);
        pageFilter.setPageSize(2);
        pageFilter.setPageIndex(1);

        QCOMPARE(searchFilter.rowCount(), 3);
        QCOMPARE(pageFilter.rowCount(), 1);
        QCOMPARE(pageFilter.index(0, 0).data(ClipboardBoardModel::NameRole).toString(),
                 QStringLiteral("P14a-page-90"));
    }

#if (defined(Q_OS_WIN))
    void ApplicationContracts::nativeClipboardSmokeRequiresExplicitPermission_data() {
        QTest::addColumn<QStringList>("options");
        QTest::newRow("smoke-without-permission")<<QStringList{"--p02-native-clipboard-smoke"};
        QTest::newRow("reader-without-permission")<<QStringList{"--p02-native-clipboard-readback"};
        QTest::newRow("conflicting-native-modes")<<QStringList{"--test-system-clipboard",
            "--p02-native-clipboard-smoke","--p02-native-clipboard-readback"};
        QTest::newRow("conflicting-fixture")<<QStringList{"--test-system-clipboard",
            "--p02-native-clipboard-smoke","--fixture-smoke"};
        QTest::newRow("conflicting-application-contracts")<<QStringList{"--test-system-clipboard",
            "--p02-native-clipboard-smoke","--application-contracts"};
    }

#endif
#if (defined(Q_OS_WIN))
    void ApplicationContracts::nativeClipboardSmokeRequiresExplicitPermission() {
        QFETCH(QStringList,options);
        const QString profile=QDir(RuntimeProfile::rootDir()).filePath(
            "native-boundary-"+QUuid::createUuid().toString(QUuid::Id128));
        QProcess child;
        child.start(QCoreApplication::applicationFilePath(),
            QStringList{"--test-profile",profile}+options);
        QVERIFY(child.waitForStarted(3000));
        const bool finished=child.waitForFinished(2500);
        if(!finished) { child.kill(); child.waitForFinished(3000); }
        QVERIFY2(finished,"Native clipboard smoke must reject missing system permission before starting a host");
        QCOMPARE(child.exitCode(),2);
        QVERIFY(child.readAllStandardError().contains("Native clipboard checks require"));
        QVERIFY(!QFileInfo::exists(QDir(profile).filePath("settings.ini")));
    }

#endif

#if (defined(Q_OS_WIN)) && (defined(MPASTE_ENABLE_QUICK_UI))
    void ApplicationContracts::nativeHistoryMarkerRejectsEmptyValueBeforeClipboardAccess() {
        QTemporaryDir temporary;
        QVERIFY(temporary.isValid());
        const QString profile=QDir(temporary.path()).filePath("empty-history-marker");
        QProcessEnvironment environment=QProcessEnvironment::systemEnvironment();
        environment.insert("QT_QPA_PLATFORM", "offscreen");
        environment.insert("QT_QUICK_BACKEND", "software");
        QProcess child;
        child.setProcessEnvironment(environment);
        child.start(QCoreApplication::applicationFilePath(), {
            "--test-profile", profile,
            "--test-system-clipboard",
            "--ui=quick",
            "--p02-native-clipboard-smoke",
            "--p02f5-history-marker", ""
        });
        QVERIFY(child.waitForStarted(3000));
        const bool finished=child.waitForFinished(3000);
        if(!finished) {
            child.kill();
            child.waitForFinished(3000);
        }
        QVERIFY2(finished, "An empty history marker must be rejected before a clipboard host starts");
        QCOMPARE(child.exitCode(), 2);
        QVERIFY(child.readAllStandardError().contains("history marker must be a non-empty unique value"));
        QVERIFY(!QFileInfo::exists(QDir(profile).filePath("settings.ini")));
        QVERIFY(!QFileInfo::exists(QDir(profile).filePath("native-clipboard-profile.json")));
    }

#endif

#if (defined(Q_OS_WIN)) && (defined(MPASTE_ENABLE_QUICK_UI))
    void ApplicationContracts::nativeHistoryMarkerRejectsMismatchedProfileBeforeClipboardAccess() {
        QTemporaryDir temporary;
        QVERIFY(temporary.isValid());
        const QString profile = QDir(temporary.path()).filePath("mismatched-history-marker");
        QVERIFY(QDir().mkpath(QDir(profile).filePath("history")));
        QVERIFY(QDir().mkpath(QDir(profile).filePath("logs")));
        QFile runtimeMarker(QDir(profile).filePath(".mypaste-test-profile"));
        QVERIFY(runtimeMarker.open(QIODevice::WriteOnly));
        QCOMPARE(runtimeMarker.write("MyPaste test profile v1\n"), qint64(24));
        runtimeMarker.close();
        QSaveFile nativeMarker(QDir(profile).filePath("native-clipboard-profile.json"));
        QVERIFY(nativeMarker.open(QIODevice::WriteOnly));
        const QByteArray nativeMarkerBytes = QJsonDocument(QJsonObject{
            {"kind", "p02-native-clipboard"},
            {"schemaVersion", 1},
            {"initialSamples", 1},
            {"historyMarkerSha256", QString(64, QLatin1Char('0'))}
        }).toJson();
        QCOMPARE(nativeMarker.write(nativeMarkerBytes), qint64(nativeMarkerBytes.size()));
        QVERIFY(nativeMarker.commit());

        QProcessEnvironment environment = QProcessEnvironment::systemEnvironment();
        environment.insert("QT_QPA_PLATFORM", "offscreen");
        environment.insert("QT_QUICK_BACKEND", "software");
        QProcess child;
        child.setProcessEnvironment(environment);
        child.start(QCoreApplication::applicationFilePath(), {
            "--test-profile", profile,
            "--test-system-clipboard",
            "--ui=quick",
            "--p02-native-clipboard-smoke",
            "--p02f5-history-marker", "P02f5-MYPASTE-TO-WIN-0123456789abcdef0123456789abcdef"
        });
        QVERIFY(child.waitForStarted(3000));
        QVERIFY2(child.waitForFinished(3000), "A marker-mismatched profile must be rejected promptly");
        QCOMPARE(child.exitCode(), 1);
        const QStringList reports = QDir(QDir(profile).filePath("artifacts")).entryList(
            {"native-clipboard-quick-*.json"}, QDir::Files, QDir::Name);
        QCOMPARE(reports.size(), 1);
        QFile reportFile(QDir(QDir(profile).filePath("artifacts")).filePath(reports.first()));
        QVERIFY(reportFile.open(QIODevice::ReadOnly));
        const QJsonObject report = QJsonDocument::fromJson(reportFile.readAll()).object();
        bool markerRejected = false;
        for (const QJsonValue &value : report.value("checks").toArray()) {
            const QJsonObject check = value.toObject();
            if (check.value("name").toString() == "validate-marker")
                markerRejected = !check.value("passed").toBool();
        }
        QVERIFY(markerRejected);
        QVERIFY(!QFileInfo::exists(QDir(profile).filePath("settings.ini")));
        QVERIFY(QDir(QDir(profile).filePath("history")).entryList(QDir::Files | QDir::NoDotAndDotDot).isEmpty());
    }

#endif

#if (defined(Q_OS_WIN)) && (defined(MPASTE_ENABLE_QUICK_UI))
    void ApplicationContracts::nativeHistoryMarkerRejectsMissingPersistedEntryBeforeClipboardAccess() {
        QTemporaryDir temporary;
        QVERIFY(temporary.isValid());
        const QString profile = QDir(temporary.path()).filePath("missing-history-marker-entry");
        QVERIFY(QDir().mkpath(QDir(profile).filePath("history")));
        QVERIFY(QDir().mkpath(QDir(profile).filePath("logs")));
        QFile runtimeMarker(QDir(profile).filePath(".mypaste-test-profile"));
        QVERIFY(runtimeMarker.open(QIODevice::WriteOnly));
        QCOMPARE(runtimeMarker.write("MyPaste test profile v1\n"), qint64(24));
        runtimeMarker.close();

        const QString markerText = QStringLiteral("P02f5-MYPASTE-TO-WIN-0123456789abcdef0123456789abcdef");
        const QString markerSha256 = QString::fromLatin1(
            QCryptographicHash::hash(markerText.toUtf8(), QCryptographicHash::Sha256).toHex());
        QSaveFile nativeMarker(QDir(profile).filePath("native-clipboard-profile.json"));
        QVERIFY(nativeMarker.open(QIODevice::WriteOnly));
        const QByteArray nativeMarkerBytes = QJsonDocument(QJsonObject{
            {"kind", "p02-native-clipboard"},
            {"schemaVersion", 1},
            {"initialSamples", 1},
            {"historyMarkerSha256", markerSha256}
        }).toJson();
        QCOMPARE(nativeMarker.write(nativeMarkerBytes), qint64(nativeMarkerBytes.size()));
        QVERIFY(nativeMarker.commit());

        QProcessEnvironment environment = QProcessEnvironment::systemEnvironment();
        environment.insert("QT_QPA_PLATFORM", "offscreen");
        environment.insert("QT_QUICK_BACKEND", "software");
        QProcess child;
        child.setProcessEnvironment(environment);
        child.start(QCoreApplication::applicationFilePath(), {
            "--test-profile", profile,
            "--test-system-clipboard",
            "--ui=quick",
            "--p02-native-clipboard-smoke",
            "--p02f5-history-marker", markerText
        });
        QVERIFY(child.waitForStarted(3000));
        QVERIFY2(child.waitForFinished(3000), "A marker profile with a missing persisted entry must be rejected promptly");
        QCOMPARE(child.exitCode(), 1);

        const QStringList reports = QDir(QDir(profile).filePath("artifacts")).entryList(
            {"native-clipboard-quick-*.json"}, QDir::Files, QDir::Name);
        QCOMPARE(reports.size(), 1);
        QFile reportFile(QDir(QDir(profile).filePath("artifacts")).filePath(reports.first()));
        QVERIFY(reportFile.open(QIODevice::ReadOnly));
        const QJsonObject report = QJsonDocument::fromJson(reportFile.readAll()).object();
        bool persistedEntryRejected = false;
        for (const QJsonValue &value : report.value("checks").toArray()) {
            const QJsonObject check = value.toObject();
            if (check.value("name").toString() == "validate-persisted-marker")
                persistedEntryRejected = !check.value("passed").toBool();
        }
        QVERIFY(persistedEntryRejected);
        QVERIFY(report.value("readbacks").toArray().isEmpty());
        QVERIFY(!QFileInfo::exists(QDir(profile).filePath("settings.ini")));
        QVERIFY(QDir(QDir(profile).filePath("history")).entryList(QDir::Files | QDir::NoDotAndDotDot).isEmpty());
    }

#endif

#if (defined(Q_OS_WIN))
    void ApplicationContracts::p02f5HistoryMarkerArgumentsAreScopedAndUnique_data() {
        QTest::addColumn<QStringList>("arguments");
        QTest::addColumn<bool>("smokeEnabled");
        QTest::addColumn<bool>("accepted");
        QTest::newRow("marker-absent") << QStringList{"--ui=quick"} << true << true;
        QTest::newRow("single-marker") << QStringList{"--p02-native-clipboard-smoke", "--p02f5-history-marker",
            "P02f5-MYPASTE-TO-WIN-0123456789abcdef0123456789abcdef"} << true << true;
        QTest::newRow("marker-outside-smoke") << QStringList{"--p02f5-history-marker",
            "P02f5-MYPASTE-TO-WIN-0123456789abcdef0123456789abcdef"} << false << false;
        QTest::newRow("missing-value") << QStringList{"--p02-native-clipboard-smoke", "--p02f5-history-marker"}
            << true << false;
        QTest::newRow("empty-value") << QStringList{"--p02-native-clipboard-smoke", "--p02f5-history-marker", ""}
            << true << false;
        QTest::newRow("duplicate-option") << QStringList{"--p02-native-clipboard-smoke", "--p02f5-history-marker",
            "P02f5-MYPASTE-TO-WIN-0123456789abcdef0123456789abcdef", "--p02f5-history-marker",
            "P02f5-MYPASTE-TO-WIN-fedcba9876543210fedcba9876543210"} << true << false;
        QTest::newRow("not-unique-marker") << QStringList{"--p02-native-clipboard-smoke", "--p02f5-history-marker",
            "P02f5-MYPASTE-TO-WIN-short"} << true << false;
    }

#endif

#if (defined(Q_OS_WIN))
    void ApplicationContracts::p02f5HistoryMarkerArgumentsAreScopedAndUnique() {
        QFETCH(QStringList, arguments);
        QFETCH(bool, smokeEnabled);
        QFETCH(bool, accepted);
        QString marker = QStringLiteral("sentinel");
        QString error;
        const bool actual = parseP02f5HistoryMarkerArguments(arguments, smokeEnabled, &marker, &error);
        QCOMPARE(actual, accepted);
        if (accepted && arguments.contains(QStringLiteral("--p02f5-history-marker"))) {
            QCOMPARE(marker, arguments.at(arguments.indexOf(QStringLiteral("--p02f5-history-marker")) + 1));
        } else if (accepted) {
            QVERIFY(marker.isEmpty());
        } else {
            QVERIFY(!error.isEmpty());
            QVERIFY(marker.isEmpty());
        }
    }

#endif

    void ApplicationContracts::windowsVirtualKeyMappingCoversFunctionAndNavigationKeys() {
        const auto assertMapping = [](int qtKey, unsigned int expectedVirtualKey) {
            const auto actual = WindowsHotkeyKey::virtualKeyFromQtKey(qtKey);
            QVERIFY(actual.has_value());
            QCOMPARE(*actual, expectedVirtualKey);
        };

        assertMapping(Qt::Key_F1, 0x70);
        assertMapping(Qt::Key_F12, 0x7B);
        assertMapping(Qt::Key_F24, 0x87);
        assertMapping(Qt::Key_Escape, 0x1B);
        assertMapping(Qt::Key_PageUp, 0x21);
        assertMapping(Qt::Key_Left, 0x25);
        assertMapping(Qt::Key_Print, 0x2C);
        assertMapping(Qt::Key_V, 0x56);
        QVERIFY(!WindowsHotkeyKey::virtualKeyFromQtKey(Qt::Key_unknown).has_value());
    }

#if (defined(MPASTE_ENABLE_QUICK_UI))
    void ApplicationContracts::persistedSearchScansLargeMimeAndHtmlAcrossTags() {
        QTemporaryDir temporary;
        QVERIFY(temporary.isValid());
        LocalSaver saver;

        const QByteArray largeNeedle = QByteArrayLiteral("P06-LARGE-TAIL-NEEDLE");
        constexpr int chunkSize = 64 * 1024;
        QByteArray largeText(2 * 1024 * 1024 + chunkSize - 8, 'x');
        largeText += largeNeedle;
        QMimeData largeMime;
        largeMime.setData(QStringLiteral("text/plain"), largeText);
        ClipboardItem largeItem(QPixmap(), &largeMime);
        largeItem.setName(QStringLiteral("large-search-payload"));
        const QString largePath = QDir(temporary.path()).filePath(QStringLiteral("large-search-payload.mpaste"));
        QVERIFY(saver.saveToFile(largeItem, largePath));
        const auto savedLarge = saver.loadFromFileLight(largePath, false);
        QVERIFY(!savedLarge.getName().isEmpty());
        QVERIFY(LocalSaver::mimeSectionContainsKeyword(savedLarge.sourceFilePath(),
            savedLarge.mimeDataFileOffset(), QStringLiteral("P06-LARGE-TAIL-NEEDLE")));

        QMimeData htmlMime;
        htmlMime.setHtml(QStringLiteral("<html><body><p>Across<b>Inline</b>Tags</p>"
                                        "<span title=\">hidden-attribute\">visible</span>"
                                        "<!-- author's note -->CommentAfterHtmlComment</body></html>"));
        ClipboardItem htmlItem(QPixmap(), &htmlMime);
        htmlItem.setName(QStringLiteral("html-search-payload"));
        const QString htmlPath = QDir(temporary.path()).filePath(QStringLiteral("html-search-payload.mpaste"));
        QVERIFY(saver.saveToFile(htmlItem, htmlPath));
        const auto savedHtml = saver.loadFromFileLight(htmlPath, false);
        QVERIFY(!savedHtml.getName().isEmpty());
        QVERIFY(LocalSaver::mimeSectionContainsKeyword(savedHtml.sourceFilePath(),
            savedHtml.mimeDataFileOffset(), QStringLiteral("AcrossInlineTags")));
        QVERIFY(!LocalSaver::mimeSectionContainsKeyword(savedHtml.sourceFilePath(),
            savedHtml.mimeDataFileOffset(), QStringLiteral("hidden-attribute")));
        QVERIFY(LocalSaver::mimeSectionContainsKeyword(savedHtml.sourceFilePath(),
            savedHtml.mimeDataFileOffset(), QStringLiteral("CommentAfterHtmlComment")));
    }

#endif

#if (defined(MPASTE_ENABLE_QUICK_UI))
    void ApplicationContracts::quickBoardStoreWritesVersionThreeAndRoundTripsItemOrder() {
        QTemporaryDir temporary;
        QVERIFY(temporary.isValid());
        const QString path=QDir(temporary.path()).filePath("pinboards.json");
        QuickBoardMetadataStore store(path);
        QCOMPARE(QuickBoardMetadataStore::colorPalette(),QStringList({
            "#E96766","#E8A847","#DBBF45","#69A77A",
            "#42A9A5","#518FC8","#8071BD","#B56B9D"}));

        const QList<QuickBoardMetadata> expected{
            {"11111111-1111-4111-8111-111111111111",QStringLiteral("工作"),"#518FC8",false,
                {QStringLiteral("work-item-b"),QStringLiteral("work-item-a")}},
            {"22222222-2222-4222-8222-222222222222",QStringLiteral("稍后阅读"),"#69A77A"}};
        QString error;
        QVERIFY2(store.save(expected,&error),qPrintable(error));

        QFile file(path);
        QVERIFY(file.open(QIODevice::ReadOnly));
        const auto serialized=QJsonDocument::fromJson(file.readAll());
        QVERIFY(serialized.isObject());
        QCOMPARE(serialized.object().size(),2);
        QCOMPARE(serialized.object().value(QStringLiteral("version")).toInt(),3);
        const auto serializedBoards=serialized.object().value(QStringLiteral("boards")).toArray();
        QCOMPARE(serializedBoards.size(),expected.size());
        for(int index=0;index<expected.size();++index) {
            const auto entry=serializedBoards.at(index).toObject();
            QCOMPARE(entry.size(),5);
            QCOMPARE(entry.value(QStringLiteral("id")).toString(),expected.at(index).id);
            QCOMPARE(entry.value(QStringLiteral("title")).toString(),expected.at(index).title);
            QCOMPARE(entry.value(QStringLiteral("color")).toString(),expected.at(index).color);
            QCOMPARE(entry.value(QStringLiteral("archived")).toBool(),expected.at(index).archived);
            QStringList itemOrder;
            for(const auto &itemId:entry.value(QStringLiteral("itemOrder")).toArray())
                itemOrder.append(itemId.toString());
            QCOMPARE(itemOrder,expected.at(index).itemOrder);
        }
        file.close();

        QList<QuickBoardMetadata> loaded{{"ffffffff-ffff-4fff-8fff-ffffffffffff","stale","#E96766"}};
        QVERIFY2(store.load(&loaded,&error),qPrintable(error));
        QCOMPARE(loaded.size(),2);
        QCOMPARE(loaded.at(0).id,expected.at(0).id);
        QCOMPARE(loaded.at(0).title,expected.at(0).title);
        QCOMPARE(loaded.at(0).color,expected.at(0).color);
        QCOMPARE(loaded.at(1).id,expected.at(1).id);
        QCOMPARE(loaded.at(1).title,expected.at(1).title);
        QCOMPARE(loaded.at(1).color,expected.at(1).color);
        QCOMPARE(loaded.at(0).itemOrder,expected.at(0).itemOrder);
        QCOMPARE(loaded.at(1).itemOrder,expected.at(1).itemOrder);

        const QJsonObject versionTwoBoard{{QStringLiteral("id"),expected.at(0).id},
            {QStringLiteral("title"),expected.at(0).title},{QStringLiteral("color"),expected.at(0).color},
            {QStringLiteral("archived"),false}};
        const QJsonDocument versionTwo(QJsonObject{{QStringLiteral("version"),2},
            {QStringLiteral("boards"),QJsonArray{versionTwoBoard}}});
        QVERIFY(file.open(QIODevice::WriteOnly|QIODevice::Truncate));
        const QByteArray versionTwoBytes=versionTwo.toJson(QJsonDocument::Compact);
        QCOMPARE(file.write(versionTwoBytes),versionTwoBytes.size());
        file.close();
        QVERIFY2(store.load(&loaded,&error),qPrintable(error));
        QCOMPARE(loaded.size(),1);
        QVERIFY(loaded.first().itemOrder.isEmpty());

        QuickBoardMetadataStore missing(QDir(temporary.path()).filePath("missing.json"));
        loaded=expected;
        QVERIFY2(missing.load(&loaded,&error),qPrintable(error));
        QVERIFY(loaded.isEmpty());
    }

#endif

#if (defined(MPASTE_ENABLE_QUICK_UI))
    void ApplicationContracts::quickBoardStoreRejectsMalformedOrUnsupportedMetadataWithoutOverwrite() {
        QTemporaryDir temporary;
        QVERIFY(temporary.isValid());
        const QString path=QDir(temporary.path()).filePath("pinboards.json");
        QuickBoardMetadataStore store(path);
        const auto record=[](const QString &id,const QString &title,const QString &color) {
            return QJsonObject{{QStringLiteral("id"),id},{QStringLiteral("title"),title},{QStringLiteral("color"),color}};
        };
        const auto json=[](const QJsonArray &boards,int version=1) {
            return QJsonDocument(QJsonObject{{QStringLiteral("version"),version},{QStringLiteral("boards"),boards}}).toJson();
        };
        const QString firstId=QStringLiteral("11111111-1111-4111-8111-111111111111");
        const QList<QByteArray> rejected{
            QByteArrayLiteral("{not-json"),
            json({},4),
            json(QJsonArray{record(QStringLiteral("not-a-uuid"),QStringLiteral("Alpha"),QStringLiteral("#E96766"))}),
            json(QJsonArray{record(firstId,QStringLiteral("　\t"),QStringLiteral("#E96766"))}),
            json(QJsonArray{record(firstId,QString(41,QLatin1Char('x')),QStringLiteral("#E96766"))}),
            json(QJsonArray{record(firstId,QStringLiteral("Alpha"),QStringLiteral("#ffffff"))}),
            json(QJsonArray{record(firstId,QStringLiteral("Alpha"),QStringLiteral("#E96766")),
                record(firstId,QStringLiteral("Beta"),QStringLiteral("#E8A847"))}),
            json(QJsonArray{record(firstId,QStringLiteral("Alpha"),QStringLiteral("#E96766")),
                record(QStringLiteral("22222222-2222-4222-8222-222222222222"),QStringLiteral("alpha"),QStringLiteral("#E8A847"))})};

        for(const QByteArray &bytes:rejected) {
            QFile file(path);
            QVERIFY(file.open(QIODevice::WriteOnly|QIODevice::Truncate));
            QCOMPARE(file.write(bytes),bytes.size());
            file.close();
            QList<QuickBoardMetadata> boards{{"ffffffff-ffff-4fff-8fff-ffffffffffff","sentinel","#B56B9D"}};
            QString error;
            QVERIFY2(!store.load(&boards,&error),bytes.constData());
            QVERIFY2(!error.isEmpty(),bytes.constData());
            QCOMPARE(boards.size(),1);
            QCOMPARE(boards.constFirst().title,QString("sentinel"));
            QVERIFY(file.open(QIODevice::ReadOnly));
            QCOMPARE(file.readAll(),bytes);
        }
    }

#endif

#if (defined(MPASTE_ENABLE_QUICK_UI))
    void ApplicationContracts::quickBoardStoreDoesNotReplaceExistingDocumentWhenCommitFails() {
#ifndef Q_OS_WIN
        QSKIP("Windows delete-sharing semantics are required to force QSaveFile replacement failure");
#else
        QTemporaryDir temporary;
        QVERIFY(temporary.isValid());
        const QString target=QDir(temporary.path()).filePath("pinboards.json");
        const QByteArray original=QByteArrayLiteral("existing bytes must survive");
        QFile marker(target);
        QVERIFY(marker.open(QIODevice::WriteOnly));
        QCOMPARE(marker.write(original),original.size());
        marker.close();

        const HANDLE locked=CreateFileW(reinterpret_cast<LPCWSTR>(target.utf16()),GENERIC_READ,
            FILE_SHARE_READ|FILE_SHARE_WRITE,nullptr,OPEN_EXISTING,FILE_ATTRIBUTE_NORMAL,nullptr);
        QVERIFY2(locked!=INVALID_HANDLE_VALUE,
            qPrintable(QStringLiteral("CreateFileW failed: %1").arg(GetLastError())));
        const auto closeLocked=qScopeGuard([locked] { CloseHandle(locked); });

        // Prove this fixture reaches the atomic replacement stage: creating and
        // writing the sibling temporary file succeeds, while commit cannot
        // replace the regular destination held without FILE_SHARE_DELETE.
        {
            QSaveFile probe(target);
            probe.setDirectWriteFallback(false);
            QVERIFY2(probe.open(QIODevice::WriteOnly),qPrintable(probe.errorString()));
            const QByteArray replacement=QByteArrayLiteral("replacement must not become visible");
            QCOMPARE(probe.write(replacement),replacement.size());
            QVERIFY2(!probe.commit(),"Locked regular target unexpectedly allowed atomic replacement");
        }
        QVERIFY(marker.open(QIODevice::ReadOnly));
        QCOMPARE(marker.readAll(),original);
        marker.close();

        QuickBoardMetadataStore store(target);
        QString error;
        const QList<QuickBoardMetadata> boards{
            {"11111111-1111-4111-8111-111111111111","Alpha","#E96766"}};
        QVERIFY(!store.save(boards,&error));
        QVERIFY(!error.isEmpty());
        QVERIFY(QFileInfo(target).isFile());
        QVERIFY(marker.open(QIODevice::ReadOnly));
        QCOMPARE(marker.readAll(),original);
#endif
    }

#endif
