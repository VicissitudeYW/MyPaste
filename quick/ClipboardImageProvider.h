// input: Detached QImage snapshots published on the application thread.
// output: Bounded versioned image requests, safe across engine/render threads.
// pos: Quick adapter image store; never accesses QWidget, QPixmap or disk.
// update: Keep quick/README.md and application contracts in sync.
#pragma once
#include <QHash>
#include <QMutex>
#include <QQuickImageProvider>
#include <memory>

class ClipboardImageCache {
public:
    explicit ClipboardImageCache(qint64 limit=16*1024*1024);
    QString publish(const QString &key,const QImage &image);
    void remove(const QString &key);
    QImage request(const QString &token,QSize *size,const QSize &requestedSize) const;
    qint64 cachedBytes() const;
    bool contains(const QString &token) const;
private:
    struct Entry { QImage image; QString key; quint64 use=0; };
    void erase(const QString &token);
    mutable QMutex mutex_;
    mutable QHash<QString,Entry> images_;
    QHash<QString,QString> latest_;
    qint64 limit_,bytes_=0;
    quint64 version_=0;
    mutable quint64 clock_=0;
};

class ClipboardImageProvider final : public QQuickImageProvider {
public:
    explicit ClipboardImageProvider(qint64 limit=16*1024*1024);
    explicit ClipboardImageProvider(std::shared_ptr<ClipboardImageCache> cache);
    QString publish(const QString &id,const QImage &image) { return cache_->publish(id,image); }
    void remove(const QString &id) { cache_->remove(id); }
    qint64 cachedBytes() const { return cache_->cachedBytes(); }
    QImage requestImage(const QString &id,QSize *size,const QSize &requestedSize) override;
private:
    std::shared_ptr<ClipboardImageCache> cache_;
};
