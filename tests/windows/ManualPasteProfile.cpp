// input: RuntimeProfile paths and synthetic MIME constants.
// output: Marked manual history with Win+Alt+V plus an explicit confirmed synthetic startup publication.
// pos: Test-only manual acceptance helper; prepare() never touches the OS clipboard.
// update: Keep tests/windows/README.md and manual-entry validation in sync.
#include "ManualPasteProfile.h"
#include "utils/RuntimeProfile.h"
#include "utils/MPasteSettings.h"
#include "data/ClipboardItem.h"
#include "data/LocalSaver.h"
#include <QClipboard>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QGuiApplication>
#include <QImage>
#include <QJsonDocument>
#include <QJsonObject>
#include <QMimeData>
#include <QPointer>
#include <QSaveFile>

namespace ManualPasteProfile {
bool prepare(QString *error) {
    const auto fail=[&](const QString &message) { if(error) *error=message; return false; };
    if (!RuntimeProfile::isTest()) return fail(QStringLiteral("Manual preparation requires an isolated profile"));
    const QString marker=QDir(RuntimeProfile::rootDir()).filePath("manual-profile.json");
    const QString history=QDir(RuntimeProfile::dataDir()).filePath(MPasteSettings::CLIPBOARD_CATEGORY_NAME);
    const QStringList names={"p01e-manual-a","p01e-manual-b","p01e-manual-html","p01e-manual-image"};
    if (QFileInfo::exists(marker)) {
        QFile file(marker);
        if (!file.open(QIODevice::ReadOnly)) return fail(QStringLiteral("Cannot read manual marker"));
        const auto saved=QJsonDocument::fromJson(file.readAll()).object();
        if (saved.value("schemaVersion").toInt()!=1 || saved.value("kind").toString()!="mypaste-manual")
            return fail(QStringLiteral("Invalid manual marker"));
        return true; // User may have deliberately edited/deleted synthetic items; never reseed.
    }
    if (QFileInfo::exists(RuntimeProfile::settingsFile())
        || !QDir(RuntimeProfile::dataDir()).entryList(QDir::AllEntries|QDir::NoDotAndDotDot).isEmpty())
        return fail(QStringLiteral("Refusing to seed an existing non-manual profile"));
    if (!QDir().mkpath(history)) return fail(QStringLiteral("Cannot create manual history"));
    LocalSaver saver;
    for (int index=0;index<names.size();++index) {
        QMimeData mime;
        if(index==0) mime.setText(QStringLiteral("P01e-A-中文"));
        if(index==1) mime.setText(QStringLiteral("P01e-B-第二条"));
        if(index==2) {
            mime.setText(QStringLiteral("P01e 富文本\n第二段"));
            mime.setHtml(QStringLiteral("<html><body><p><b>P01e 富文本</b></p><p>第二段</p></body></html>"));
        }
        if(index==3) {
            QImage image(120,80,QImage::Format_ARGB32); image.fill(QColor("#2365b8"));
            mime.setImageData(image);
        }
        mime.setData("application/x-mypaste-manual",names[index].toUtf8());
        ClipboardItem item(QPixmap(),&mime);
        item.setName(names[index]);
        item.setSourceApp(QStringLiteral("MyPaste 手动验收样本"));
        if(!saver.saveToFile(item,QDir(history).filePath(names[index]+".mpaste")))
            return fail(QStringLiteral("Cannot save manual sample: ")+names[index]);
    }
    auto *settings=MPasteSettings::getInst();
    settings->setShortcutStr(QStringLiteral("Meta+Alt+V"));
    settings->setAutoPaste(true);
    settings->setPasteShortcutMode(MPasteSettings::CtrlVShortcut);
    settings->saveSettings();
    QSaveFile file(marker);
    const QByteArray payload=QJsonDocument(QJsonObject{{"schemaVersion",1},{"kind","mypaste-manual"},
        {"shortcut","Meta+Alt+V"},{"initialSamples",4},{"desktopAcceptance","not_run"}}).toJson();
    if(!file.open(QIODevice::WriteOnly) || file.write(payload)!=payload.size() || !file.commit())
        return fail(QStringLiteral("Cannot save manual marker"));
    return true;
}

bool publishStartupSeed(QString *error) {
    if(!RuntimeProfile::isInteractive() || !RuntimeProfile::systemClipboardEnabled()) {
        if(error) *error=QStringLiteral("Manual clipboard seed requires interactive permission");
        return false;
    }
    auto *mime=new QMimeData;
    mime->setText(QStringLiteral("P01e 手动验收启动样本"));
    QPointer<QMimeData> expected(mime);
    auto *clipboard=QGuiApplication::clipboard();
    clipboard->setMimeData(mime);
    if(expected && clipboard->ownsClipboard() && clipboard->mimeData()==expected.data()) return true;
    if(error) *error=QStringLiteral("Cannot publish synthetic startup seed; manual session aborted before capture");
    return false;
}
}
