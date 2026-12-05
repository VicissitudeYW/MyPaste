// input: A selected saved plain-text item and explicit local engine preferences.
// output: Source-bound local rewrite previews and confirmed copy-only publication.
// pos: Application service owning its loopback client and isolated inference process.
// update: Keep app/README.md, utils/README.md and the focused writing contracts in sync.
#ifndef MPASTE_LOCALWRITINGSERVICE_H
#define MPASTE_LOCALWRITINGSERVICE_H

#include <QObject>
#include <QString>
#include <QVariantMap>
#include <memory>

class ClipboardApplication;

class LocalWritingService final : public QObject {
    Q_OBJECT
public:
    explicit LocalWritingService(ClipboardApplication *application, QObject *parent = nullptr);
    ~LocalWritingService() override;
    bool isEnabled() const;
    QString enginePath() const;
    QString modelPath() const;
    bool configure(bool enabled, const QString &enginePath, const QString &modelPath,
                   QString *error = nullptr);
    QVariantMap state() const;
    bool requestRewrite(const QString &boardId, const QString &itemId, quint64 viewGeneration = 0);
    bool copyResult(QObject *context);
    void clear();

signals:
    void stateChanged();
    void configurationChanged();

private:
    class Private;
    std::unique_ptr<Private> d;
};

#endif
