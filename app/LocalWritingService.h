// input: A selected saved plain-text item and explicit local engine preferences.
// output: Source-bound rewrite previews and local related-item results with checked navigation.
// pos: Application service owning its loopback client and isolated inference process.
// update: Keep app/README.md, utils/README.md and the focused writing contracts in sync.
#ifndef MPASTE_LOCALWRITINGSERVICE_H
#define MPASTE_LOCALWRITINGSERVICE_H

#include <QObject>
#include <QString>
#include <QVariantMap>
#include <memory>
#ifdef MPASTE_BUILD_TESTS
#include <functional>
#include <QJsonObject>
#endif

class ClipboardApplication;

class LocalWritingService final : public QObject {
    Q_OBJECT
public:
    explicit LocalWritingService(ClipboardApplication *application, QObject *parent = nullptr);
    ~LocalWritingService() override;
    bool isEnabled() const;
    bool isRelatedEnabled() const;
    QString enginePath() const;
    QString modelPath() const;
    bool configure(bool enabled, const QString &enginePath, const QString &modelPath,
                   QString *error = nullptr);
    bool configure(bool writingEnabled, bool relatedEnabled, const QString &enginePath,
                   const QString &modelPath, QString *error = nullptr);
    QVariantMap state() const;
    bool requestRewrite(const QString &boardId, const QString &itemId, quint64 viewGeneration = 0);
    bool requestRelatedItems(const QString &boardId, const QString &itemId, quint64 viewGeneration = 0);
    bool relatedTargetCurrent(const QString &itemId, quint64 viewGeneration = 0) const;
#ifdef MPASTE_BUILD_TESTS
    // Isolated-profile response boundary only. Real reads, snapshots and parser remain active.
    using RelatedInferenceBoundary = std::function<void(
        const QJsonObject &, std::function<void(const QString &)>)>;
    bool setRelatedInferenceBoundaryForTest(RelatedInferenceBoundary boundary);
#endif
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
