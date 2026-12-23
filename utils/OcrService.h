// input: Image snapshots and opaque request identities supplied by the application layer.
// output: Background OCR text, input-pixel word geometry and versioned sidecar caches.
// pos: Shared OCR backends; each Windows request owns its temporary directory.
// update: Keep utils/README.md in sync.
#ifndef MPASTE_OCR_SERVICE_H
#define MPASTE_OCR_SERVICE_H

#include <QObject>
#include <QString>
#include <QImage>
#include <QJsonObject>
#include <QList>
#include <QPolygonF>
#include <QSize>

/// Lightweight OCR service.
///
///   - Manual and optional automatic recognition share the same backends.
///   - Results stored in sidecar `.ocr.json` next to the `.mpaste` file.
///   - OCR text is merged into the search index but never into the
///     original MIME payload.
///   - On Windows: calls Windows.Media.Ocr via PowerShell (zero deps).
///   - On Linux: starts `mpaste-ocr` (PaddleOCR through ONNX Runtime, which
///     is installed apart), else the `tesseract` CLI.
class OcrService : public QObject {
    Q_OBJECT

public:
    enum Status { None = 0, Pending, Ready, Failed };

    struct WordBox {
        int start = 0;
        int length = 0;
        int line = 0;
        QPolygonF polygon;
    };

    struct Result {
        Status status = None;
        QString text;
        QString errorMessage;
        QByteArray contentFingerprint;
        QSize imageSize;
        QByteArray imageSha256;
        QList<WordBox> words;
    };

    /// Pure Windows JSON parsing, available on every platform for fixed-data contracts.
    static Result parseWindowsResult(const QByteArray &json, const QSize &inputSize);
    /// SHA-256 of dimensions and RGBA8888 pixels, excluding scanline padding.
    static QByteArray imageDigest(const QImage &image);

    explicit OcrService(QObject *parent = nullptr);

    /// Run OCR on \a image asynchronously.  The result is delivered via
    /// the \c ocrFinished signal, tagged with the opaque \a requestId.
    void requestOcr(const QString &requestId, const QImage &image, bool localOnly = false);

    // ---- sidecar file helpers ----

    /// Return the sidecar path for a given `.mpaste` path.
    static QString sidecarPath(const QString &mpastePath);

    /// Read a previously cached result.  Returns a result with
    /// status == None if the sidecar does not exist.
    static Result readSidecar(const QString &mpastePath);

    /// Write a result to the sidecar file.
    static bool writeSidecar(const QString &mpastePath, const Result &result);

    /// Remove the sidecar file (called when an item is deleted).
    static bool removeSidecar(const QString &mpastePath);

    /// Linux: whether recognition on this computer works, and if not, what
    /// is missing. Starts `mpaste-ocr --check`, so call it off the main thread.
    enum LocalState { LocalReady = 0, LocalNoHelper, LocalNoRuntime };
    static LocalState localState();
    /// The command that installs ONNX Runtime: "sudo apt install libonnxruntime1.23".
    static QString runtimeInstallCommand();

    /// Linux: the models recognition on this computer can use. "tiny" comes
    /// in the package; "small" is downloaded into userModelsDir().
    struct ModelFile {
        QString name;     // PP-OCRv6_det_small.onnx
        QString url;
        QByteArray sha256;   // hex
        qint64 size = 0;
    };
    static QList<ModelFile> modelFiles(const QString &model);
    static QString userModelsDir();
    /// Every file of \a model is in userModelsDir() at its size.
    static bool isModelDownloaded(const QString &model);

signals:
    /// Emitted on the main thread when OCR completes or fails.
    void ocrFinished(const QString &requestId, const OcrService::Result &result);

private:
    static Result runOcrWindows(const QImage &image);
    static Result runOcrLinux(const QImage &image, const QString &model);
    static Result runOcrBaidu(const QImage &image,
                              const QString &apiKey,
                              const QString &secretKey);
};

#endif // MPASTE_OCR_SERVICE_H
