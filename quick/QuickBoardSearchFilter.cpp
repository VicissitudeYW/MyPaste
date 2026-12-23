// input: Board model changes, stable IDs, search criteria and cancellable disk scans.
// output: Filtered rows, source-board roles and single-flight asynchronous search updates.
// pos: Quick search implementation; no host, window or QML dependencies.
// update: Keep quick/README.md and search contracts in sync.
#include "QuickBoardSearchFilter.h"
#include "ClipboardQuickModel.h"
#include "app/ClipboardBoardSession.h"
#include <QConcatenateTablesProxyModel>
#include <algorithm>
#include <utility>

QuickBoardSearchFilter::QuickBoardSearchFilter(QObject *parent) : QSortFilterProxyModel(parent) {
    searchTimer_.setSingleShot(true);
    connect(&searchTimer_, &QTimer::timeout, this, &QuickBoardSearchFilter::startDiskSearch);
}

QuickBoardSearchFilter::~QuickBoardSearchFilter() {
    cancelDiskSearch();
}

void QuickBoardSearchFilter::watchBoard(const QString &boardId, ClipboardBoardSession *board, ClipboardQuickModel *model) {
    boards_.insert(boardId, {board, model});
    modelBoardIds_.insert(model, boardId);
    auto *service = board->service();
    connect(board, &ClipboardBoardSession::itemEdited, this, [this, boardId] {
        refreshDiskSearch(boardId);
    });
    connect(service, &ClipboardBoardService::indexReady, this, [this, boardId] {
        refreshDiskSearch(boardId);
    });
    connect(service, &ClipboardBoardService::localPersistenceChanged, this, [this, boardId] {
        refreshDiskSearch(boardId);
    });
    connect(service, &ClipboardBoardService::pendingItemReady, this,
            [this, boardId](const QString &, const ClipboardItem &item) {
        // Large items can become lazy as soon as their pending save completes.
        if (needsDiskSearch(item)) refreshDiskSearch(boardId);
    });
    connect(board->model(), &QAbstractItemModel::rowsInserted, this,
            [this, boardId, board](const QModelIndex &, int first, int last) {
        if (keyword_.isEmpty() || !searchedBoardIds_.contains(boardId)) return;
        const auto search = diskSearches_.constFind(boardId);
        // Deferred inserts already covered by the index need no second scan.
        for (int row = first; row <= last; ++row) {
            const auto *item = board->model()->itemPtrAt(row);
            if (item && needsDiskSearch(*item)
                && (search == diskSearches_.cend() || !search->indexedNames.contains(item->getName()))) {
                refreshDiskSearch(boardId);
                return;
            }
        }
    });
    connect(board->model(), &QAbstractItemModel::modelReset, this, [this, boardId] {
        refreshDiskSearch(boardId);
    });
    connect(service, &ClipboardBoardService::keywordMatched, this,
            [this, boardId, service](const QSet<QString> &matchedNames, quint64 token) {
        if (searchService_ != service || token != runningToken_) return;
        const bool cancelled = searchCancelled_ && searchCancelled_->load();
        searchService_ = nullptr;
        searchBoardId_.clear();
        searchCancelled_.reset();
        continueDiskSearch();
        if (cancelled) return;
        auto search = diskSearches_.find(boardId);
        if (search == diskSearches_.end()) return;
        const auto previousCount = search->matchedNames.size();
        search->matchedNames.unite(matchedNames);
        if (search->matchedNames.size() != previousCount) invalidateFilter();
    });
    connect(service, &QObject::destroyed, this, [this, boardId, service] {
        diskSearches_.remove(boardId);
        if (searchService_ == service) {
            cancelDiskSearch();
            searchService_ = nullptr;
            searchBoardId_.clear();
            searchCancelled_.reset();
            continueDiskSearch();
        }
    });
}

void QuickBoardSearchFilter::setBoard(const QString &boardId) {
    currentBoardId_ = boardId;
    updateScope();
}

void QuickBoardSearchFilter::setActiveBoards(const QStringList &boards) {
    activeBoardIds_ = boards;
    searchBoards_.erase(std::remove_if(searchBoards_.begin(), searchBoards_.end(), [this](const QString &boardId) {
        return !activeBoardIds_.contains(boardId);
    }), searchBoards_.end());
    updateScope();
}

bool QuickBoardSearchFilter::globalSearchEnabled() const { return globalSearchEnabled_; }

ContentType QuickBoardSearchFilter::searchType() const { return type_; }

const QString &QuickBoardSearchFilter::searchSourceApp() const { return sourceApp_; }

QuickBoardSearchFilter::SearchPeriod QuickBoardSearchFilter::searchPeriod() const { return period_; }

QStringList QuickBoardSearchFilter::searchBoards() const { return searchBoards_; }

QDate QuickBoardSearchFilter::searchStartDate() const { return customStartDate_; }

QDate QuickBoardSearchFilter::searchEndDate() const { return customEndDate_; }

bool QuickBoardSearchFilter::searchFiltersActive() const {
    return type_ != All || !sourceApp_.isEmpty() || period_ != AnyTime || !searchBoards_.isEmpty();
}

bool QuickBoardSearchFilter::hasSearchCriteria() const {
    return !keyword_.isEmpty() || searchFiltersActive();
}

void QuickBoardSearchFilter::setGlobalSearchEnabled(bool enabled) {
    globalSearchEnabled_ = enabled;
    updateScope();
}

void QuickBoardSearchFilter::setKeyword(const QString &keyword) {
    keyword_ = keyword;
    updateScope(true);
}

void QuickBoardSearchFilter::setFilters(ContentType type, const QString &sourceApp, SearchPeriod period) {
    type_ = type;
    sourceApp_ = sourceApp;
    period_ = period;
    if (period_ != AnyTime) searchDate_ = QDate::currentDate();
    if (!updateScope()) invalidateFilter();
}

void QuickBoardSearchFilter::setSearchBoards(const QStringList &boardIds) {
    QStringList valid;
    for (const auto &boardId : boardIds) {
        if (boards_.contains(boardId) && activeBoardIds_.contains(boardId) && !valid.contains(boardId))
            valid.append(boardId);
    }
    const auto activeOrder = activeBoardIds_;
    std::sort(valid.begin(), valid.end(), [&activeOrder](const QString &left, const QString &right) {
        return activeOrder.indexOf(left) < activeOrder.indexOf(right);
    });
    if (valid == searchBoards_) return;
    searchBoards_ = valid;
    updateScope();
    invalidateFilter();
}

bool QuickBoardSearchFilter::setCustomDateRange(const QDate &startDate, const QDate &endDate) {
    if (!startDate.isValid() || !endDate.isValid() || startDate > endDate) return false;
    customStartDate_ = startDate;
    customEndDate_ = endDate;
    period_ = CustomRange;
    updateScope();
    invalidateFilter();
    return true;
}

void QuickBoardSearchFilter::clearAdditionalFilters() {
    searchBoards_.clear();
    customStartDate_ = {};
    customEndDate_ = {};
    updateScope();
    invalidateFilter();
}

void QuickBoardSearchFilter::refreshSearchDate() {
    if (period_ == AnyTime) return;
    const auto today = QDate::currentDate();
    if (today == searchDate_) return;
    searchDate_ = today;
    invalidateFilter();
}

QStringList QuickBoardSearchFilter::sourceApps() const {
    QHash<QString, QString> names;
    if (!sourceApp_.isEmpty()) names.insert(sourceApp_.toCaseFolded(), sourceApp_);
    const auto scope = !searchBoards_.isEmpty() ? searchBoards_
        : globalSearchEnabled_ ? activeBoardIds_ : QStringList{currentBoardId_};
    for (const auto &boardId : scope) {
        const auto board = boards_.value(boardId).session;
        if (!board) continue;
        const auto *model = board->model();
        for (int row = 0; row < model->rowCount(); ++row) {
            const auto *item = model->itemPtrAt(row);
            if (!item) continue;
            const auto name = item->getSourceApp().trimmed();
            const auto key = name.toCaseFolded();
            if (!key.isEmpty() && !names.contains(key)) names.insert(key, name);
        }
    }
    auto apps = names.values();
    std::sort(apps.begin(), apps.end(), [](const QString &left, const QString &right) {
        return left.localeAwareCompare(right) < 0;
    });
    return apps;
}

QHash<int, QByteArray> QuickBoardSearchFilter::roleNames() const {
    const auto *model = boards_.value(currentBoardId_).model;
    auto roles = model ? model->roleNames() : QSortFilterProxyModel::roleNames();
    roles.insert(ResultBoardIdRole, "resultBoardId");
    return roles;
}

QVariant QuickBoardSearchFilter::data(const QModelIndex &index, int role) const {
    if (role == ResultBoardIdRole) {
        const auto entry = boardIndex(mapToSource(index));
        return modelBoardIds_.value(entry.model());
    }
    return QSortFilterProxyModel::data(index, role);
}

bool QuickBoardSearchFilter::filterAcceptsRow(int sourceRow, const QModelIndex &sourceParent) const {
    if (!hasSearchCriteria()) return true;
    if (sourceParent.isValid()) return false;
    const auto entry = boardIndex(sourceModel()->index(sourceRow, 0));
    const auto boardId = modelBoardIds_.value(entry.model());
    if (!searchBoards_.isEmpty() && !searchBoards_.contains(boardId)) return false;
    const auto board = boards_.constFind(boardId);
    if (board == boards_.cend() || !board->session) return false;
    const auto *item = board->session->model()->itemPtrAt(entry.row());
    if (!item) return false;
    if (type_ != All && item->getContentType() != type_) return false;
    if (!sourceApp_.isEmpty() && item->getSourceApp().trimmed().compare(sourceApp_, Qt::CaseInsensitive) != 0)
        return false;
    if (period_ != AnyTime) {
        const auto copiedDate = item->getTime().toLocalTime().date();
        QDate firstDate;
        QDate lastDate = searchDate_;
        switch (period_) {
        case Today: firstDate = searchDate_; break;
        case Yesterday: firstDate = searchDate_.addDays(-1); lastDate = firstDate; break;
        case LastSevenDays: firstDate = searchDate_.addDays(-6); break;
        case LastThirtyDays: firstDate = searchDate_.addDays(-29); break;
        case ThisWeek:
            firstDate = searchDate_.addDays(1 - searchDate_.dayOfWeek());
            break;
        case LastWeek:
            firstDate = searchDate_.addDays(1 - searchDate_.dayOfWeek() - 7);
            lastDate = firstDate.addDays(6);
            break;
        case ThisMonth:
            firstDate = QDate(searchDate_.year(), searchDate_.month(), 1);
            break;
        case LastMonth:
            firstDate = QDate(searchDate_.year(), searchDate_.month(), 1).addMonths(-1);
            lastDate = firstDate.addMonths(1).addDays(-1);
            break;
        case CustomRange:
            firstDate = customStartDate_;
            lastDate = customEndDate_;
            break;
        case AnyTime:
            break;
        }
        if (!copiedDate.isValid() || !firstDate.isValid() || copiedDate < firstDate || copiedDate > lastDate) return false;
    }
    if (keyword_.isEmpty()) return true;
    const auto search = diskSearches_.constFind(boardId);
    return (search != diskSearches_.cend() && search->matchedNames.contains(item->getName()))
        || item->contains(keyword_);
}

bool QuickBoardSearchFilter::needsDiskSearch(const ClipboardItem &item) {
    if (item.isMimeDataLoaded() || item.sourceFilePath().isEmpty()) return false;
    const auto type = item.getContentType();
    return type == Text || type == RichText;
}

QModelIndex QuickBoardSearchFilter::boardIndex(const QModelIndex &index) const {
    if (const auto *aggregate = qobject_cast<const QConcatenateTablesProxyModel *>(index.model())) {
        return aggregate->mapToSource(index);
    }
    return index;
}

bool QuickBoardSearchFilter::updateScope(bool keywordChanged) {
    const bool aggregate = hasSearchCriteria() && (globalSearchEnabled_ || !searchBoards_.isEmpty());
    const QStringList scope = !searchBoards_.isEmpty() ? searchBoards_
        : aggregate ? activeBoardIds_ : QStringList{currentBoardId_};
    const bool scopeChanged = scope != searchedBoardIds_ || aggregate != bool(globalSource_);
    if (!scopeChanged && !keywordChanged) return false;

    cancelDiskSearch();
    searchedBoardIds_ = scope;
    diskSearches_.clear();
    searchTimer_.stop();
    if (!keyword_.isEmpty()) searchTimer_.start(SearchDebounceMs);
    if (!scopeChanged) {
        invalidateFilter();
        return true;
    }

    // Keep the old aggregate alive until the filter detaches from it.
    const auto oldSource = std::move(globalSource_);
    if (aggregate) {
        globalSource_ = std::make_unique<QConcatenateTablesProxyModel>();
        for (const auto &boardId : searchedBoardIds_) {
            if (auto *model = boards_.value(boardId).model) globalSource_->addSourceModel(model);
        }
        setSourceModel(globalSource_.get());
    } else {
        setSourceModel(boards_.value(currentBoardId_).model);
    }
    return true;
}

void QuickBoardSearchFilter::refreshDiskSearch(const QString &boardId) {
    if (keyword_.isEmpty() || !searchedBoardIds_.contains(boardId)) return;
    if (searchBoardId_ == boardId) cancelDiskSearch();
    const bool hadMatches = !diskSearches_.take(boardId).matchedNames.isEmpty();
    searchTimer_.start(SearchDebounceMs);
    if (hadMatches) invalidateFilter();
}

void QuickBoardSearchFilter::continueDiskSearch() {
    if (!keyword_.isEmpty() && !searchTimer_.isActive()) searchTimer_.start(0);
}

void QuickBoardSearchFilter::cancelDiskSearch() {
    if (searchCancelled_) searchCancelled_->store(true);
}

void QuickBoardSearchFilter::startDiskSearch() {
    // Keep one scan in flight across boards, even when the query changes.
    if (searchService_ || keyword_.isEmpty()) return;
    for (const auto &boardId : searchedBoardIds_) {
        const auto board = boards_.value(boardId).session;
        if (!board || diskSearches_.contains(boardId)) continue;
        auto *service = board->service();
        const auto &index = service->indexedItemsMeta();
        // Newly created boards acquire index entries as items are saved,
        // before any startup index load has occurred for that board.
        if (index.isEmpty() && !service->isIndexReady()) continue;

        const QString lowerKeyword = keyword_.toLower();
        QList<QPair<QString, quint64>> candidates;
        auto &search = diskSearches_[boardId];
        // The complete index also covers rows waiting for deferred loading.
        search.indexedNames.reserve(index.size());
        for (const auto &meta : index) {
            search.indexedNames.insert(meta.name);
            if (meta.searchableText.contains(lowerKeyword)) {
                search.matchedNames.insert(meta.name);
            } else if ((meta.contentType == Text || meta.contentType == RichText) && !meta.filePath.isEmpty()) {
                candidates.append(qMakePair(meta.filePath, meta.mimeDataOffset));
            }
        }
        if (candidates.isEmpty()) {
            continueDiskSearch();
        } else {
            searchService_ = service;
            searchBoardId_ = boardId;
            searchCancelled_ = std::make_shared<std::atomic_bool>(false);
            service->startAsyncKeywordSearch(candidates, keyword_, ++runningToken_, searchCancelled_);
        }
        if (!search.matchedNames.isEmpty()) invalidateFilter();
        return;
    }
}
