// input: Real application hosts, synthetic saved items and the Windows clipboard.
// output: Owner-checked cross-process MIME digests and repeat-run history evidence.
// pos: Opt-in Windows regression; no keyboard injection or daily profile access.
// update: Keep tests/windows/README.md, tools/windows/README.md and P02 verification in sync.
#include "NativeClipboardSmoke.h"
#include "app/ClipboardApplication.h"
#include "data/LocalSaver.h"
#include "utils/ClipboardExportService.h"
#include "utils/ClipboardMonitor.h"
#include "utils/MPasteSettings.h"
#include "utils/RuntimeProfile.h"
#include "widget/ClipboardAppController.h"
#include "widget/MPasteWidget.h"
#ifdef MPASTE_ENABLE_QUICK_UI
#include "quick/QuickPanelHost.h"
#endif
#include <QApplication>
#include <QClipboard>
#include <QCryptographicHash>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QImage>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QProcess>
#include <QSaveFile>
#include <QRegularExpression>
#include <QScopeGuard>
#include <QSignalSpy>
#include <QUuid>
#include <utility>
#include <QtTest/QTest>
#include <qt_windows.h>

namespace {
const QString customFormat=QStringLiteral("application/x-mypaste-p02-native-json");
QString digest(const QByteArray &bytes) {
    return QString::fromLatin1(QCryptographicHash::hash(bytes,QCryptographicHash::Sha256).toHex());
}
QString imageDigest(const QImage &source) {
    const auto image=source.convertToFormat(QImage::Format_RGBA8888);
    return digest(QByteArray(reinterpret_cast<const char *>(image.constBits()),image.sizeInBytes()));
}
bool save(const QString &path,const QJsonObject &object) {
    QDir().mkpath(QFileInfo(path).absolutePath());
    QSaveFile file(path);
    const auto bytes=QJsonDocument(object).toJson();
    return file.open(QIODevice::WriteOnly) && file.write(bytes)==bytes.size() && file.commit();
}
QList<ClipboardItem> samples() {
    QList<ClipboardItem> items;
    for(const QString &name:{QStringLiteral("native-text"),QStringLiteral("native-rich"),QStringLiteral("native-image")}) {
        QMimeData mime;
        if(name=="native-text") mime.setText(QStringLiteral("P02 native 中文\n完整第二行"));
        if(name=="native-rich") {
            mime.setText(QStringLiteral("P02 native 富文本\n完整第二段"));
            mime.setHtml(QStringLiteral("<html><body><p><b>P02 native 富文本</b></p><p>完整第二段</p></body></html>"));
        }
        if(name=="native-image") {
            QImage image(120,80,QImage::Format_RGBA8888);
            image.fill(QColor("#2365b8"));
            for(int y=40;y<80;++y)
                for(int x=60;x<120;++x) image.setPixelColor(x,y,QColor("#e8a847"));
            mime.setImageData(image);
        }
        mime.setData(customFormat,QByteArray("P02 native original MIME: ")+name.toUtf8());
        ClipboardItem item(QPixmap(),&mime);
        item.setName(name); item.setAlias(name); item.setSourceApp("MyPaste synthetic native check");
        items.append(item);
    }
    return items;
}
DWORD ownerProcess() {
    DWORD process=0;
    GetWindowThreadProcessId(GetClipboardOwner(),&process);
    return process;
}
}

bool parseP02f5HistoryMarkerArguments(const QStringList &arguments, bool smokeEnabled,
                                     QString *marker, QString *error) {
    const QString option = QStringLiteral("--p02f5-history-marker");
    const int occurrences = arguments.count(option);
    if (marker) marker->clear();
    if (error) error->clear();
    if (occurrences == 0) return true;
    const auto fail = [error](const QString &message) {
        if (error) *error = message;
        return false;
    };
    if (!smokeEnabled) return fail(QStringLiteral("--p02f5-history-marker requires --p02-native-clipboard-smoke"));
    if (occurrences != 1) return fail(QStringLiteral("--p02f5-history-marker can only be specified once"));
    const int index = arguments.indexOf(option);
    if (index + 1 >= arguments.size() || arguments.at(index + 1).isEmpty()) {
        return fail(QStringLiteral("history marker must be a non-empty unique value"));
    }
    const QString value = arguments.at(index + 1);
    static const QRegularExpression uniqueMarker(
        QStringLiteral("^P02f5-MYPASTE-TO-WIN-[0-9a-fA-F]{32}$"));
    if (!uniqueMarker.match(value).hasMatch()) {
        return fail(QStringLiteral("history marker must be a non-empty unique value"));
    }
    if (marker) *marker = value;
    return true;
}

int runNativeClipboardReadback() {
    const auto arguments=QCoreApplication::arguments();
    const int ownerIndex=arguments.indexOf("--native-owner");
    const int sequenceIndex=arguments.indexOf("--native-sequence");
    const DWORD expectedOwner=arguments.value(ownerIndex+1).toULong();
    const DWORD expectedSequence=arguments.value(sequenceIndex+1).toULong();
    if(ownerIndex<0 || sequenceIndex<0 || !expectedOwner || !expectedSequence) return 2;
    QJsonObject report{{"expectedOwner",QString::number(expectedOwner)},
        {"expectedSequence",QString::number(expectedSequence)},
        {"readerProcess",QString::number(GetCurrentProcessId())},{"passed",false}};
    const auto path=QDir(RuntimeProfile::rootDir()).filePath("artifacts/native-clipboard-readback.json");
    const DWORD beforeOwner=ownerProcess(),beforeSequence=GetClipboardSequenceNumber();
    report.insert("ownerBefore",QString::number(beforeOwner));
    report.insert("sequenceBefore",QString::number(beforeSequence));
    // Do not request MIME payloads unless they still belong to this test's publisher.
    if(beforeOwner!=expectedOwner || beforeSequence!=expectedSequence) {
        report.insert("error","clipboard publication identity changed before readback");
        save(path,report); return 1;
    }
    const QMimeData *mime=QGuiApplication::clipboard()->mimeData();
    if(!mime) { report.insert("error","native clipboard has no MIME data"); save(path,report); return 1; }
    report.insert("hasText",mime->hasText()); report.insert("hasHtml",mime->hasHtml());
    report.insert("hasImage",mime->hasImage());
    report.insert("textSha256",digest(mime->text().toUtf8()));
    report.insert("htmlSha256",digest(mime->html().toUtf8()));
    report.insert("customSha256",digest(mime->data(customFormat)));
    const QImage image=qvariant_cast<QImage>(mime->imageData());
    report.insert("imageWidth",image.width()); report.insert("imageHeight",image.height());
    report.insert("imageSha256",imageDigest(image));
    const DWORD afterOwner=ownerProcess(),afterSequence=GetClipboardSequenceNumber();
    report.insert("ownerAfter",QString::number(afterOwner));
    report.insert("sequenceAfter",QString::number(afterSequence));
    const bool samePublisher=afterOwner==expectedOwner;
    report.insert("passed",samePublisher);
    return save(path,report) && samePublisher ? 0 : 1;
}

int runNativeClipboardSmoke(const QString &uiHost, const QString &historyMarker) {
    const auto directory=QDir(RuntimeProfile::rootDir()).filePath("artifacts");
    const QString reportPath=directory+"/native-clipboard-"+uiHost+"-"+QUuid::createUuid().toString(QUuid::Id128)+".json";
    QJsonArray checks,readbacks;
    QJsonObject report{{"scope","p02-native-clipboard-export"},{"ui",uiHost},{"passed",false},
        {"physicalHotkeyAcceptance","not_run"},{"targetPasteAcceptance","not_run"},
        {"systemClipboardRequested",true}};
    const auto check=[&](const QString &name,bool passed) {
        checks.append(QJsonObject{{"name",name},{"passed",passed}});
        qInfo().noquote()<<"[p02-native]"<<name<<(passed ? "PASS" : "FAIL");
        return passed;
    };
    const auto finish=[&](bool passed) {
        report.insert("passed",passed); report.insert("checks",checks); report.insert("readbacks",readbacks);
        qInfo().noquote()<<"[p02-native] report"<<reportPath;
        return save(reportPath,report) && passed ? 0 : 1;
    };
    QList<ClipboardItem> fixtures;
    const QString markerName=QStringLiteral("p02f5-history-marker");
    if(!historyMarker.isEmpty()) {
        QMimeData mime;
        mime.setText(historyMarker);
        mime.setData(customFormat,historyMarker.toUtf8());
        ClipboardItem item(QPixmap(),&mime);
        item.setName(markerName);
        item.setAlias(markerName);
        item.setSourceApp(QStringLiteral("MyPaste synthetic Windows history check"));
        fixtures.append(item);
        report.insert("historyMarkerName",markerName);
        report.insert("historyMarkerSha256",digest(historyMarker.toUtf8()));
    } else {
        fixtures=samples();
    }
    const QString marker=QDir(RuntimeProfile::rootDir()).filePath("native-clipboard-profile.json");
    const bool existing=QFileInfo::exists(marker);
    report.insert("seedCreated",!existing);
    LocalSaver saver;
    const QString historyDirectory=QDir(RuntimeProfile::dataDir()).filePath(MPasteSettings::CLIPBOARD_CATEGORY_NAME);
    if(!existing) {
        if(!check("fresh-profile",!QFileInfo::exists(RuntimeProfile::settingsFile())
            && QDir(RuntimeProfile::dataDir()).entryList(QDir::AllEntries|QDir::NoDotAndDotDot).isEmpty())) return finish(false);
        if(!check("history-directory",QDir().mkpath(historyDirectory))) return finish(false);
        for(const auto &item:fixtures)
            if(!check("save-"+item.getName(),saver.saveToFile(item,QDir(historyDirectory).filePath(item.getName()+".mpaste"))))
                return finish(false);
        QJsonObject profileMarker{{"kind","p02-native-clipboard"},{"schemaVersion",1},
            {"initialSamples",fixtures.size()}};
        if(!historyMarker.isEmpty())
            profileMarker.insert("historyMarkerSha256",digest(historyMarker.toUtf8()));
        if(!check("save-marker",save(marker,profileMarker)))
            return finish(false);
    } else {
        QFile file(marker);
        if(!check("read-marker",file.open(QIODevice::ReadOnly))) return finish(false);
        const auto object=QJsonDocument::fromJson(file.readAll()).object();
        const bool markerMatches=object.value("kind").toString()=="p02-native-clipboard"
            && object.value("schemaVersion").toInt()==1
            && object.value("initialSamples").toInt()==fixtures.size()
            && (historyMarker.isEmpty()
                ? !object.contains("historyMarkerSha256")
                : object.value("historyMarkerSha256").toString()==digest(historyMarker.toUtf8()));
        if(!check("validate-marker",markerMatches)) return finish(false);
    }
    if(historyMarker.isEmpty()) {
        // Publish only known content before any application monitor exists.
        QGuiApplication::clipboard()->setMimeData(ClipboardExportService::buildMimeData(fixtures.first()));
        if(!check("synthetic-startup-publication",QGuiApplication::clipboard()->ownsClipboard())) return finish(false);
    } else {
        const QString markerPath=QDir(historyDirectory).filePath(markerName+QStringLiteral(".mpaste"));
        ClipboardItem persisted=saver.loadFromFile(markerPath);
        persisted.ensureMimeDataLoaded();
        const QMimeData *persistedMime=persisted.getMimeData();
        if(!check("validate-persisted-marker",persisted.getName()==markerName
            && persisted.getText()==historyMarker && persistedMime
            && persistedMime->data(customFormat)==historyMarker.toUtf8())) return finish(false);
    }
    auto *settings=MPasteSettings::getInst();
    settings->setAutoPaste(false); settings->setPlaySound(false); settings->saveSettings();
    std::unique_ptr<MPasteWidget> widgets;
    std::unique_ptr<ClipboardBoardSession> history,favorites;
    std::unique_ptr<ClipboardApplication> quickApplication;
#ifdef MPASTE_ENABLE_QUICK_UI
    std::unique_ptr<QuickPanelHost> quick;
#endif
    ClipboardApplication *application=nullptr;
    std::function<void()> show,hide;
    std::function<bool(const QString &,bool)> publish;
    if(uiHost=="widgets") {
        if(!historyMarker.isEmpty()) return finish(false);
        widgets=std::make_unique<MPasteWidget>();
        widgets->setWindowTitle("MyPaste P02 synthetic export check");
        application=widgets->findChild<ClipboardAppController*>();
        show=[&] { widgets->show(); };
        hide=[&] { widgets->hide(); };
        publish=[&](const QString &id,bool plainText) {
            auto *board=application->board(MPasteSettings::CLIPBOARD_CATEGORY_NAME);
            const auto item=application->resolveItem(board->getCategory(),id);
            return QMetaObject::invokeMethod(board,plainText ? "plainTextPasteRequested" : "doubleClicked",
                Qt::DirectConnection,Q_ARG(ClipboardItem,item));
        };
    } else {
#ifdef MPASTE_ENABLE_QUICK_UI
        history=std::make_unique<ClipboardBoardSession>(MPasteSettings::CLIPBOARD_CATEGORY_NAME);
        favorites=std::make_unique<ClipboardBoardSession>(MPasteSettings::STAR_CATEGORY_NAME);
        std::unique_ptr<ClipboardMonitor> monitor;
        if(!historyMarker.isEmpty()) {
            monitor=std::make_unique<ClipboardMonitor>();
            monitor->setCapturePaused(true);
        }
        quickApplication=std::make_unique<ClipboardApplication>(QMap<QString,ClipboardBoardSession*>{
            {history->getCategory(),history.get()},{favorites->getCategory(),favorites.get()}},history.get(),favorites.get(),
            std::move(monitor));
        application=quickApplication.get();
        quick=std::make_unique<QuickPanelHost>(application);
        QString error;
        if(!check("initialize-quick-host",quick->initialize(&error))) return finish(false);
        show=[&] { quick->showPanel(); };
        hide=[&] { quick->hidePanel(); };
        publish=[&](const QString &id,bool plainText) { return quick->pasteItem(id,plainText); };
        application->loadFromSaveDir();
#else
        return finish(false);
#endif
    }
    const auto closeWindows=qScopeGuard([&] { if(hide) hide(); });
    if(!check("application-host",application!=nullptr)) return finish(false);
    show();
    auto *board=application->board(MPasteSettings::CLIPBOARD_CATEGORY_NAME);
    if(!check("persisted-history-loaded",board && QTest::qWaitFor([&] {
        if(!board->service()->isIndexReady() || board->service()->deferredLoadActive()) return false;
        for(const auto &item:fixtures) if(board->model()->rowForName(item.getName())<0) return false;
        return true;
    },10000))) return finish(false);
    auto *paste=application->findChild<ClipboardPasteController*>();
    if(!check("shared-paste-controller",paste!=nullptr)) return finish(false);
    QSignalSpy attempts(paste,&ClipboardPasteController::publicationAttemptFinished);
    QSignalSpy starts(paste,&ClipboardPasteController::pastingStarted);
    QSignalSpy failures(application,&ClipboardApplication::publicationFailed);
    const QList<QPair<QString,bool>> cases=historyMarker.isEmpty()
        ? QList<QPair<QString,bool>>{{"native-text",false},{"native-rich",false},
            {"native-rich",true},{"native-image",false}}
        : QList<QPair<QString,bool>>{{markerName,false}};
    for(const auto &entry:cases) {
        const QString label=entry.first+(entry.second ? "-plain" : "-original");
        auto item=application->resolveItem(board->getCategory(),entry.first);
        item.ensureMimeDataLoaded();
        const bool markerCase=entry.first==markerName && !historyMarker.isEmpty();
        const bool originalMime=markerCase
            ? item.getText()==historyMarker
            : item.getAlias()==entry.first && item.getMimeData()
                && item.getMimeData()->data(customFormat)==QByteArray("P02 native original MIME: ")+entry.first.toUtf8();
        if(!check(label+(markerCase ? "-synthetic-body" : "-original-mime"),originalMime)) return finish(false);
        show();
        QCoreApplication::processEvents();
        const int before=attempts.size();
        if(!check(label+"-host-command",publish(entry.first,entry.second))) return finish(false);
        if(!check(label+"-publication-confirmed",QTest::qWaitFor([&] {
            return attempts.size()>before && attempts.last().at(2).toBool();
        },2000) && QGuiApplication::clipboard()->ownsClipboard())) return finish(false);
        const DWORD sequence=GetClipboardSequenceNumber();
        const QString readerProfile=QDir(RuntimeProfile::rootDir()).filePath("reader-"+QUuid::createUuid().toString(QUuid::Id128));
        QProcess reader;
        reader.start(QCoreApplication::applicationFilePath(),{"--test-profile",readerProfile,
            "--test-system-clipboard","--p02-native-clipboard-readback",
            "--native-owner",QString::number(GetCurrentProcessId()),"--native-sequence",QString::number(sequence)});
        const auto stopReader=qScopeGuard([&] {
            if(reader.state()!=QProcess::NotRunning) { reader.kill(); reader.waitForFinished(3000); }
        });
        if(!check(label+"-reader-started",reader.waitForStarted(3000))) return finish(false);
        const auto readerProcess=reader.processId();
        if(!check(label+"-reader-exited",QTest::qWaitFor([&] {return reader.state()==QProcess::NotRunning;},6000)
            && reader.exitStatus()==QProcess::NormalExit && reader.exitCode()==0)) return finish(false);
        QFile file(QDir(readerProfile).filePath("artifacts/native-clipboard-readback.json"));
        if(!check(label+"-reader-report",file.open(QIODevice::ReadOnly))) return finish(false);
        const auto actual=QJsonDocument::fromJson(file.readAll()).object();
        const bool image=item.getContentType()==Image;
        const bool rich=item.getContentType()==RichText && !entry.second;
        // Qt 6.11.2's CF_HTML converter wraps the complete original HTML in
        // fragment comments. Compare every resulting byte, including both paragraphs.
        const QByteArray nativeHtml=rich ? QByteArray("<!--StartFragment-->")+item.getHtml().toUtf8()+"<!--EndFragment-->" : QByteArray();
        const QJsonObject expected{{"textSha256",digest(image ? QByteArray() : item.getText().toUtf8())},
            {"htmlSha256",digest(nativeHtml)},
            {"customSha256",digest(entry.second || !item.getMimeData()
                ? QByteArray() : item.getMimeData()->data(customFormat))}};
        readbacks.append(QJsonObject{{"case",label},{"readerProfile",readerProfile},{"expected",expected},{"result",actual}});
        const bool matches=actual.value("passed").toBool()
            && readerProcess!=GetCurrentProcessId()
            && actual.value("readerProcess").toString()==QString::number(readerProcess)
            && actual.value("expectedOwner").toString()==QString::number(GetCurrentProcessId())
            && actual.value("expectedSequence").toString()==QString::number(sequence)
            && actual.value("hasHtml").toBool()==rich
            && actual.value("hasImage").toBool()==image
            && actual.value("textSha256")==expected.value("textSha256")
            && actual.value("htmlSha256")==expected.value("htmlSha256")
            && actual.value("customSha256")==expected.value("customSha256")
            && (!image || (actual.value("imageWidth").toInt()==120 && actual.value("imageHeight").toInt()==80
                && actual.value("imageSha256").toString()==imageDigest(item.getImage().toImage())));
        if(!check(label+"-native-mime-matches",matches)) return finish(false);
    }
    if(!historyMarker.isEmpty()) report.insert("historyMarkerHostPublications",cases.size());
    if(!check("copy-only-no-keyboard-send",starts.isEmpty() && failures.isEmpty() && !paste->isPasting())) return finish(false);
    hide();
    return finish(true);
}
