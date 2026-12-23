// input: Shared board sessions, display models and asynchronous keyword results.
// output: Board-scoped/global filtered rows with original source identities.
// pos: Quick search state owner; independent of window and QML engine lifetimes.
// update: Keep quick/README.md and search contracts in sync.
#pragma once
#include <QDate>
#include <QHash>
#include <QPointer>
#include <QSet>
#include <QSortFilterProxyModel>
#include <QTimer>
#include <atomic>
#include <memory>
#include "data/ContentType.h"
#include "ClipboardQuickModel.h"
class QConcatenateTablesProxyModel;
class ClipboardBoardService;
class ClipboardBoardSession;

class QuickBoardSearchFilter final : public QSortFilterProxyModel {
public:
    enum SearchPeriod { AnyTime, Today, LastSevenDays, Yesterday, LastThirtyDays, ThisWeek, LastWeek, ThisMonth, LastMonth, CustomRange };
    static constexpr int ResultBoardIdRole = ClipboardQuickModel::FileCountRole + 1;

    explicit QuickBoardSearchFilter(QObject *parent);

    ~QuickBoardSearchFilter() override;

    void watchBoard(const QString &boardId, ClipboardBoardSession *board, ClipboardQuickModel *model);

    void setBoard(const QString &boardId);

    void setActiveBoards(const QStringList &boards);

    bool globalSearchEnabled() const;
    ContentType searchType() const;
    const QString &searchSourceApp() const;
    SearchPeriod searchPeriod() const;
    QStringList searchBoards() const;
    QDate searchStartDate() const;
    QDate searchEndDate() const;

    bool searchFiltersActive() const;

    bool hasSearchCriteria() const;

    void setGlobalSearchEnabled(bool enabled);

    void setKeyword(const QString &keyword);

    void setFilters(ContentType type, const QString &sourceApp, SearchPeriod period);
    void setSearchBoards(const QStringList &boardIds);
    bool setCustomDateRange(const QDate &startDate, const QDate &endDate);
    void clearAdditionalFilters();

    void refreshSearchDate();

    QStringList sourceApps() const;

    QHash<int, QByteArray> roleNames() const override;

    QVariant data(const QModelIndex &index, int role) const override;

protected:
    bool filterAcceptsRow(int sourceRow, const QModelIndex &sourceParent) const override;

private:
    struct BoardSource {
        QPointer<ClipboardBoardSession> session;
        ClipboardQuickModel *model = nullptr;
    };

    struct BoardDiskSearch {
        QSet<QString> indexedNames;
        QSet<QString> matchedNames;
    };

    static constexpr int SearchDebounceMs = 120;

    static bool needsDiskSearch(const ClipboardItem &item);

    QModelIndex boardIndex(const QModelIndex &index) const;

    bool updateScope(bool keywordChanged = false);

    void refreshDiskSearch(const QString &boardId);

    void continueDiskSearch();

    void cancelDiskSearch();

    void startDiskSearch();

    QHash<QString, BoardSource> boards_;
    QHash<const QAbstractItemModel *, QString> modelBoardIds_;
    std::unique_ptr<QConcatenateTablesProxyModel> globalSource_;
    QTimer searchTimer_;
    QString currentBoardId_;
    QStringList activeBoardIds_;
    QStringList searchedBoardIds_;
    QString keyword_;
    ContentType type_ = All;
    QString sourceApp_;
    SearchPeriod period_ = AnyTime;
    QDate searchDate_;
    QStringList searchBoards_;
    QDate customStartDate_;
    QDate customEndDate_;
    bool globalSearchEnabled_ = false;
    QHash<QString, BoardDiskSearch> diskSearches_;
    ClipboardBoardService *searchService_ = nullptr;
    QString searchBoardId_;
    std::shared_ptr<std::atomic_bool> searchCancelled_;
    quint64 runningToken_ = 0;
};
