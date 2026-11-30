// input: Versioned image requests and bounded QImage snapshots.
// output: Reentrant cache with stale-token rejection and LRU eviction.
// pos: Quick image boundary; snapshot scaling has a separate request bound.
// update: Keep quick/README.md in sync.
#include "ClipboardImageProvider.h"
#include <QMutexLocker>
#include <algorithm>
#include <limits>

ClipboardImageCache::ClipboardImageCache(qint64 limit):limit_(qMax(qint64(0),limit)) {}
void ClipboardImageCache::erase(const QString &token) {
    const auto it=images_.find(token);
    if(it==images_.end()) return;
    bytes_-=it->image.sizeInBytes(); latest_.remove(it->key); images_.erase(it);
}
QString ClipboardImageCache::publish(const QString &key,const QImage &image) {
    QMutexLocker lock(&mutex_);
    erase(latest_.value(key));
    if(key.isEmpty() || image.isNull() || image.sizeInBytes()>limit_) return {};
    while((bytes_+image.sizeInBytes()>limit_ || images_.size()>=512) && !images_.isEmpty()) {
        auto oldest=images_.cbegin();
        for(auto it=images_.cbegin();it!=images_.cend();++it) if(it->use<oldest->use) oldest=it;
        erase(oldest.key());
    }
    // Tokens do not contain file paths, board names or clipboard text.
    const QString token=QString::number(++version_);
    const auto snapshot=image.copy();
    if(snapshot.isNull()) return {};
    images_.insert(token,{snapshot,key,++clock_}); latest_.insert(key,token);
    bytes_+=snapshot.sizeInBytes(); return token;
}
void ClipboardImageCache::remove(const QString &key) { QMutexLocker lock(&mutex_); erase(latest_.value(key)); }
qint64 ClipboardImageCache::cachedBytes() const { QMutexLocker lock(&mutex_); return bytes_; }
bool ClipboardImageCache::contains(const QString &token) const { QMutexLocker lock(&mutex_); return images_.contains(token); }
QImage ClipboardImageCache::request(const QString &token,QSize *size,const QSize &requestedSize) const {
    if(size) *size=QSize();
    QImage image;
    {
        QMutexLocker lock(&mutex_);
        const auto it=images_.find(token);
        if(it==images_.end()) return {};
        it->use=++clock_; image=it->image;
    }
    if(size) *size=image.size();
    // A malformed/hostile sourceSize must not allocate unbounded memory.
    if(requestedSize.width()>4096 || requestedSize.height()>4096) return {};
    if(requestedSize.isValid() && !requestedSize.isEmpty())
        return image.scaled(requestedSize,Qt::KeepAspectRatio,Qt::SmoothTransformation);
    return image;
}
ClipboardImageProvider::ClipboardImageProvider(qint64 limit)
    :ClipboardImageProvider(std::make_shared<ClipboardImageCache>(limit)) {}
ClipboardImageProvider::ClipboardImageProvider(std::shared_ptr<ClipboardImageCache> cache)
    :QQuickImageProvider(QQuickImageProvider::Image),cache_(std::move(cache)) {}
QImage ClipboardImageProvider::requestImage(const QString &id,QSize *size,const QSize &requestedSize) {
    return cache_->request(id,size,requestedSize);
}
