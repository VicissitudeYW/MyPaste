// input: RuntimeProfile, real settings INI files, actual IPC and child processes.
// output: Regression coverage for settings and IPC isolation without daily settings.
// pos: Windows-capable app-less Qt Test entry point for P01 profile behavior.
// update: Keep tests/windows/README and the P01 verification record in sync.
#include <QtTest>
#include <QCoreApplication>
#include <QDir>
#include <QFile>
#include <QProcess>
#include <QSettings>
#include <QTemporaryDir>
#include <QTimer>
#include <cstdio>

#include "utils/RuntimeProfile.h"
#include "utils/MPasteSettings.h"
#include "utils/SingleApplication.h"

namespace {
QStringList profileArgs(const QString &path) {
    return {QStringLiteral("profile-tests"), QStringLiteral("--test-profile"), path};
}

void writeFile(const QString &path, const QByteArray &bytes) {
    QFile file(path);
    QVERIFY2(file.open(QIODevice::WriteOnly), qPrintable(file.errorString()));
    QCOMPARE(file.write(bytes), qint64(bytes.size()));
}

int settingsProbe(const QStringList &arguments) {
    const QString path = arguments.value(2);
    QString error;
    if (!RuntimeProfile::configure(profileArgs(path), &error)) return 41;
    auto *settings = MPasteSettings::getInst();
    if (settings->getSaveDir() != QDir(path).filePath(QStringLiteral("history"))) return 42;
    if (arguments.value(3) == QStringLiteral("write")) {
        settings->setItemScale(136);
        settings->setSaveDir(QDir::homePath());
        settings->saveSettings();
        if (settings->getSaveDir() != QDir(path).filePath(QStringLiteral("history"))) return 43;
        // An already-created instance stays bound to its original profile even
        // if another profile is selected later. Both paths remain disposable.
        if (!RuntimeProfile::configure(profileArgs(path + QStringLiteral("-other")), &error)) return 45;
        settings->setItemScale(137);
        settings->saveSettings();
        return 0;
    }
    return settings->getItemScale() == 137 ? 0 : 44;
}

int ipcProbe(QCoreApplication &app) {
    const QStringList arguments = app.arguments();
    QString error;
    if (!RuntimeProfile::configure(profileArgs(arguments.value(2)), &error)) return 51;
    SingleApplication instance(RuntimeProfile::instanceId());
    std::fputs(instance.isPrimaryInstance() ? "primary\n" : "secondary\n", stdout);
    std::fflush(stdout);
    if (arguments.value(3) != QStringLiteral("hold")) return 0;
    if (!instance.isPrimaryInstance()) return 52;
    QTimer::singleShot(15000, &app, &QCoreApplication::quit);
    return app.exec();
}

class OwnedProcess : public QProcess {
public:
    ~OwnedProcess() override {
        if (state() != QProcess::NotRunning) {
            kill();
            waitForFinished(5000);
        }
    }
};
}

class ProfileTests : public QObject {
    Q_OBJECT
private slots:
    void ordinaryModeKeepsItsOriginalIdentity() {
        QString error;
        QVERIFY(RuntimeProfile::configure({QStringLiteral("profile-tests")}, &error));
        QVERIFY(!RuntimeProfile::isTest());
        QVERIFY(RuntimeProfile::systemClipboardEnabled());
        QCOMPARE(RuntimeProfile::instanceId(), QStringLiteral("com.mpaste.app"));
        QVERIFY(RuntimeProfile::settingsFile().isEmpty());
    }

    void rejectsInvalidArguments_data() {
        QTest::addColumn<QStringList>("arguments");
        QTest::newRow("missing-value") << QStringList{"app", "--test-profile"};
        QTest::newRow("relative-path") << QStringList{"app", "--test-profile", "relative"};
        QTest::newRow("clipboard-without-profile") << QStringList{"app", "--test-system-clipboard"};
        QTest::newRow("duplicate-profile") << QStringList{"app", "--test-profile", "a", "--test-profile", "b"};
        QTest::newRow("option-as-value") << QStringList{"app", "--test-profile", "--show"};
        QTest::newRow("empty-value") << QStringList{"app", "--test-profile", ""};
        QTest::newRow("duplicate-clipboard") << QStringList{"app", "--test-system-clipboard", "--test-system-clipboard"};
        QTest::newRow("equals-profile") << QStringList{"app", "--test-profile=C:/isolated"};
        QTest::newRow("equals-clipboard") << QStringList{"app", "--test-system-clipboard=true"};
        QTest::newRow("unknown-test-option") << QStringList{"app", "--test-profiel", "C:/isolated"};
    }

    void rejectsInvalidArguments() {
        QFETCH(QStringList, arguments);
        QString error;
        QVERIFY(!RuntimeProfile::configure(arguments, &error));
        QVERIFY(!error.isEmpty());
    }

    void refusesDailyDataAndDriveRootsWithoutCreatingFiles() {
        QString error;
        QVERIFY(!RuntimeProfile::configure(profileArgs(QDir::rootPath()), &error));
        QVERIFY(!RuntimeProfile::configure(profileArgs(QDir::homePath()), &error));
        QVERIFY(!RuntimeProfile::configure(profileArgs(QDir::home().filePath(".MPaste")), &error));
        QVERIFY(!RuntimeProfile::configure(profileArgs(QDir::home().filePath(".MPaste/test-profile")), &error));
    }

    void refusesUnmarkedNonemptyDirectoryWithoutChangingItsContents() {
        QTemporaryDir temporary;
        QVERIFY(temporary.isValid());
        const QString payload = QDir(temporary.path()).filePath("keep.txt");
        writeFile(payload, "keep me");
        QString error;
        QVERIFY(!RuntimeProfile::configure(profileArgs(temporary.path()), &error));
        QFile file(payload);
        QVERIFY(file.open(QIODevice::ReadOnly));
        QCOMPARE(file.readAll(), QByteArray("keep me"));
        QCOMPARE(QDir(temporary.path()).entryList(QDir::Files | QDir::Hidden | QDir::NoDotAndDotDot).size(), 1);
    }

    void separatesPathsAndIdentitiesAndRequiresExplicitClipboardOptIn() {
        QTemporaryDir temporary;
        QVERIFY(temporary.isValid());
        const QString first = QDir(temporary.path()).filePath("first");
        const QString second = QDir(temporary.path()).filePath("second");
        QString error;
        QVERIFY2(RuntimeProfile::configure(profileArgs(first), &error), qPrintable(error));
        QVERIFY(RuntimeProfile::isTest());
        QVERIFY(!RuntimeProfile::systemClipboardEnabled());
        QCOMPARE(RuntimeProfile::dataDir(), QDir(first).filePath("history"));
        QCOMPARE(RuntimeProfile::logDir(), QDir(first).filePath("logs"));
        QCOMPARE(RuntimeProfile::settingsFile(), QDir(first).filePath("settings.ini"));
        QVERIFY(QFileInfo::exists(QDir(first).filePath(".mypaste-test-profile")));
        const QString firstId = RuntimeProfile::instanceId();
        QVERIFY(firstId != QStringLiteral("com.mpaste.app"));
        QVERIFY(RuntimeProfile::configure(profileArgs(first + "/"), &error));
        QCOMPARE(RuntimeProfile::instanceId(), firstId);
#ifdef Q_OS_WIN
        QVERIFY(RuntimeProfile::configure(profileArgs(first.toUpper()), &error));
        QCOMPARE(RuntimeProfile::instanceId(), firstId);
#endif
        QVERIFY(RuntimeProfile::configure(profileArgs(second), &error));
        QVERIFY(RuntimeProfile::instanceId() != firstId);
        auto enabled = profileArgs(first);
        enabled << QStringLiteral("--test-system-clipboard");
        QVERIFY(RuntimeProfile::configure(enabled, &error));
        QVERIFY(RuntimeProfile::systemClipboardEnabled());
    }

    void refusesAnInvalidMarker() {
        QTemporaryDir temporary;
        QVERIFY(temporary.isValid());
        writeFile(QDir(temporary.path()).filePath(".mypaste-test-profile"), "not a profile");
        QString error;
        QVERIFY(!RuntimeProfile::configure(profileArgs(temporary.path()), &error));
        QVERIFY(!QFileInfo::exists(QDir(temporary.path()).filePath("history")));
    }

    void refusesWindowsTrailingDotAndSpaceAliases() {
#ifdef Q_OS_WIN
        QTemporaryDir temporary;
        QVERIFY(temporary.isValid());
        const QString plain = QDir(temporary.path()).filePath("alias");
        QString error;
        QVERIFY(!RuntimeProfile::configure(profileArgs(plain + "."), &error));
        QVERIFY(!RuntimeProfile::configure(profileArgs(plain + " "), &error));
        QVERIFY(!QFileInfo::exists(plain));
#else
        QSKIP("Windows path alias regression");
#endif
    }

    void refusesJunctionAncestorsAndLinkedProfileChildren() {
#ifdef Q_OS_WIN
        QTemporaryDir temporary;
        QVERIFY(temporary.isValid());
        QDir dir(temporary.path());
        QVERIFY(dir.mkdir("outside"));
        QProcess junction;
        junction.start(QStringLiteral("cmd.exe"), {"/c", "mklink", "/J", QDir::toNativeSeparators(dir.filePath("link")), QDir::toNativeSeparators(dir.filePath("outside"))});
        QVERIFY(junction.waitForFinished());
        QVERIFY2(junction.exitCode() == 0, junction.readAllStandardError().constData());
        QString error;
        QVERIFY(!RuntimeProfile::configure(profileArgs(dir.filePath("link/profile")), &error));
        QVERIFY(!QFileInfo::exists(dir.filePath("outside/profile")));
        const QString profile = dir.filePath("valid");
        QVERIFY(RuntimeProfile::configure(profileArgs(profile), &error));
        QVERIFY(QDir(QDir(profile).filePath("history")).removeRecursively());
        junction.start(QStringLiteral("cmd.exe"), {"/c", "mklink", "/J", QDir::toNativeSeparators(QDir(profile).filePath("history")), QDir::toNativeSeparators(dir.filePath("outside"))});
        QVERIFY(junction.waitForFinished());
        QVERIFY2(junction.exitCode() == 0, junction.readAllStandardError().constData());
        QVERIFY(!RuntimeProfile::configure(profileArgs(profile), &error));
#else
        QSKIP("Windows junction regression");
#endif
    }

    void refusesLinksBelowHistoryAndLogsWithoutWritingOutside() {
#ifdef Q_OS_WIN
        QTemporaryDir temporary;
        QVERIFY(temporary.isValid());
        QDir dir(temporary.path());
        QVERIFY(dir.mkdir("outside"));
        const QString sentinel = dir.filePath("outside/keep.txt");
        writeFile(sentinel, "outside unchanged");
        for (const QString &relative : {QStringLiteral("history/Clipboard"), QStringLiteral("logs/nested")}) {
            const QString profile = dir.filePath(relative.startsWith("history") ? "history-profile" : "log-profile");
            QString error;
            QVERIFY(RuntimeProfile::configure(profileArgs(profile), &error));
            QProcess junction;
            junction.start(QStringLiteral("cmd.exe"), {"/c", "mklink", "/J",
                QDir::toNativeSeparators(QDir(profile).filePath(relative)),
                QDir::toNativeSeparators(dir.filePath("outside"))});
            QVERIFY(junction.waitForFinished());
            QVERIFY2(junction.exitCode() == 0, junction.readAllStandardError().constData());
            QVERIFY(!RuntimeProfile::configure(profileArgs(profile), &error));
            QCOMPARE(QDir(dir.filePath("outside")).entryList(QDir::AllEntries | QDir::NoDotAndDotDot), QStringList{"keep.txt"});
            QFile file(sentinel);
            QVERIFY(file.open(QIODevice::ReadOnly));
            QCOMPARE(file.readAll(), QByteArray("outside unchanged"));
        }
#else
        QSKIP("Windows nested junction regression");
#endif
    }

    void settingsPersistAcrossProcessesAndCannotEscapeTheProfile() {
        QTemporaryDir temporary;
        QVERIFY(temporary.isValid());
        const QString profile = QDir(temporary.path()).filePath("profile");
        QString error;
        QVERIFY(RuntimeProfile::configure(profileArgs(profile), &error));
        {
            QSettings ini(QDir(profile).filePath("settings.ini"), QSettings::IniFormat);
            ini.setValue("main/saveDir", QDir::homePath());
            ini.sync();
            QCOMPARE(ini.status(), QSettings::NoError);
        }
        for (const QString &mode : {QStringLiteral("write"), QStringLiteral("read")}) {
            QProcess probe;
            probe.start(QCoreApplication::applicationFilePath(), {"--settings-probe", profile, mode});
            QVERIFY2(probe.waitForFinished(10000), qPrintable(probe.errorString()));
            QCOMPARE(probe.exitStatus(), QProcess::NormalExit);
            QCOMPARE(probe.exitCode(), 0);
        }
        QSettings ini(QDir(profile).filePath("settings.ini"), QSettings::IniFormat);
        QCOMPARE(ini.value("main/itemScale").toInt(), 137);
        QCOMPARE(ini.value("main/saveDir").toString(), QDir(profile).filePath("history"));
    }

    void actualSingleApplicationSeparatesProfilesAndLocksTheSameProfile() {
        QTemporaryDir temporary;
        QVERIFY(temporary.isValid());
        const QString first = QDir(temporary.path()).filePath("first");
        const QString second = QDir(temporary.path()).filePath("second");
        OwnedProcess holder;
        holder.start(QCoreApplication::applicationFilePath(), {"--ipc-probe", first, "hold"});
        QVERIFY2(holder.waitForReadyRead(5000), qPrintable(holder.errorString()));
        QCOMPARE(holder.readAllStandardOutput().trimmed(), QByteArray("primary"));

        const auto verifyRole = [](const QString &path, const QByteArray &expected) {
            OwnedProcess probe;
            probe.start(QCoreApplication::applicationFilePath(), {"--ipc-probe", path, "check"});
            QVERIFY2(probe.waitForFinished(5000), qPrintable(probe.errorString()));
            QCOMPARE(probe.exitStatus(), QProcess::NormalExit);
            QCOMPARE(probe.exitCode(), 0);
            QCOMPARE(probe.readAllStandardOutput().trimmed(), expected);
        };
        verifyRole(first + QLatin1Char('/'), "secondary");
#ifdef Q_OS_WIN
        verifyRole(first.toUpper(), "secondary");
#endif
        verifyRole(second, "primary");
        QCOMPARE(holder.state(), QProcess::Running);
    }
};

int main(int argc, char **argv) {
    QCoreApplication app(argc, argv);
    if (app.arguments().value(1) == QStringLiteral("--settings-probe")) return settingsProbe(app.arguments());
    if (app.arguments().value(1) == QStringLiteral("--ipc-probe")) return ipcProbe(app);
    ProfileTests tests;
    return QTest::qExec(&tests, argc, argv);
}

#include "profile_tests.moc"
