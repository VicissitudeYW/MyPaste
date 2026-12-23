// input: Isolated test profile and optional compiled Quick host.
// output: Shared-application contracts and bounded real-main startup smoke entry points.
// pos: One stable QTest meta-object split across responsibility-focused implementation files.
// update: Keep tests/quick/README.md and P02 verification in sync.
#pragma once

#include <QObject>

int runApplicationContracts();
void prepareApplicationContractFonts();
#ifdef MPASTE_ENABLE_QUICK_UI
class QApplication;
class ClipboardApplication;
class QuickPanelHost;
void startQuickHostSmoke(QApplication &, ClipboardApplication &, QuickPanelHost &);
#endif

class ApplicationContracts : public QObject {
    Q_OBJECT
private slots:
#if (defined(MPASTE_ENABLE_QUICK_UI))
// input: Real Quick models and Main.qml with counted safe-host snapshot calls.
// output: Cached app-icon accent colors and conservative display-role selection pruning.
// pos: Included in ApplicationContracts private slots; isolated synthetic profiles only.
// update: Keep tests/quick/README.md and the P14l verification report in sync.
    void quickModelPublishesAccentFromTheDisplayedSourceIcon();
#endif
#if (defined(MPASTE_ENABLE_QUICK_UI))
    void quickPresentationChangesAvoidSelectionSnapshots_data();
#endif
#if (defined(MPASTE_ENABLE_QUICK_UI))
    void quickPresentationChangesAvoidSelectionSnapshots();
#endif
    void windowsLocalOcrRecognizesSyntheticText_data();
    void windowsLocalOcrRecognizesSyntheticText();
    void windowsTiltedOcrPersistsAndReopens();
    void clipboardCapturePauseContracts();
    void clipboardMultiPasteContracts();
    void compressedLightTextPreservesUtf16AndStateTransitions();
    void persistedLongLightTextKeepsModelsPreviewMergeAndMime();
    void widgetsPreviewCloseInvalidatesPending_data();
    void widgetsPreviewCloseInvalidatesPending();
    void widgetsPreviewOldResultCannotReplaceNewItem();
    void widgetsPreviewClosedImageCallbacksKeepZoom();
    void widgetsDetailsHeaderKeepsLiteralSource();
    void widgetsPreviewHeadersKeepLiteralAliasAndSource();
    void widgetsPreviewLongHeadersStayWithinScreen_data();
    void widgetsPreviewLongHeadersStayWithinScreen();
    void widgetsPreviewBodySupportsKeyboardScroll_data();
    void widgetsPreviewBodySupportsKeyboardScroll();
    void widgetsPreviewActionsSupportKeyboardFocus_data();
    void widgetsPreviewActionsSupportKeyboardFocus();
    void historyRetentionConfigurationAndCheckedSaveContracts();
    void settingsShortcutTextRemainsFullyVisible();
    void settingsFitShortWorkAreaAndRevealFocus();
    void settingsCardStyleColumnsAdaptToAvailableWidth();
    void settingsButtonsSupportKeyboardFocus();
    void historyRetentionSharedHostsAndCaptureContracts();
    void captureExclusionPreferencePersists();
    void widgetSearchFiltersLargeLightweightHistories();
    void widgetSearchPaginationUsesFilteredProxyRows();
#if (defined(Q_OS_WIN))
    void nativeClipboardSmokeRequiresExplicitPermission_data();
#endif
#if (defined(Q_OS_WIN))
    void nativeClipboardSmokeRequiresExplicitPermission();
#endif
#if (defined(Q_OS_WIN)) && (defined(MPASTE_ENABLE_QUICK_UI))
    void nativeHistoryMarkerRejectsEmptyValueBeforeClipboardAccess();
#endif
#if (defined(Q_OS_WIN)) && (defined(MPASTE_ENABLE_QUICK_UI))
    void nativeHistoryMarkerRejectsMismatchedProfileBeforeClipboardAccess();
#endif
#if (defined(Q_OS_WIN)) && (defined(MPASTE_ENABLE_QUICK_UI))
    void nativeHistoryMarkerRejectsMissingPersistedEntryBeforeClipboardAccess();
#endif
#if (defined(Q_OS_WIN))
    void p02f5HistoryMarkerArgumentsAreScopedAndUnique_data();
#endif
#if (defined(Q_OS_WIN))
    void p02f5HistoryMarkerArgumentsAreScopedAndUnique();
#endif
    void windowsVirtualKeyMappingCoversFunctionAndNavigationKeys();
#if (defined(MPASTE_ENABLE_QUICK_UI))
    void persistedSearchScansLargeMimeAndHtmlAcrossTags();
#endif
#if (defined(MPASTE_ENABLE_QUICK_UI))
    void quickBoardStoreWritesVersionThreeAndRoundTripsItemOrder();
#endif
#if (defined(MPASTE_ENABLE_QUICK_UI))
    void quickBoardStoreRejectsMalformedOrUnsupportedMetadataWithoutOverwrite();
#endif
#if (defined(MPASTE_ENABLE_QUICK_UI))
    void quickBoardStoreDoesNotReplaceExistingDocumentWhenCommitFails();
#endif
#if (defined(MPASTE_ENABLE_QUICK_UI))
    void quickPanelVisibilityPolicyKeepsUnactivatedShowVisible();
#endif
#if (defined(MPASTE_ENABLE_QUICK_UI))
    void quickPanelVisibilityPolicyRejectsStaleHideFromPriorShow();
#endif
#if (defined(MPASTE_ENABLE_QUICK_UI))
    void quickPanelActivationAndInactiveHideContracts();
#endif
#if (defined(MPASTE_ENABLE_QUICK_UI))
    void quickPanelRechecksCurrentActivityBeforeDelayedHide();
#endif
#if (defined(MPASTE_ENABLE_QUICK_UI))
    void quickPanelStaysVisibleWhileTrayContextMenuIsOpen();
#endif
#if (defined(MPASTE_ENABLE_QUICK_UI))
    void quickPanelTrayCloseDoesNotHideNewShowCycle();
#endif
#if (defined(MPASTE_ENABLE_QUICK_UI))
    void quickPanelTrayHoverKeepsMenuAndPanelAlive();
#endif
#if (defined(MPASTE_ENABLE_QUICK_UI))
    void quickPanelKeyboardFocusAndHorizontalSelectionContracts();
#endif
    void legacyHistoryVersionsReadAndRewriteToVersionSeven();
    void quickPasteStackRecognizesHexAndRgbColorText();
    void quickImagePasteAndCopyAsFileContracts();
    void quickWheelScrollsHorizontallyWithReducedMotionSupport();
    void startupPreservesEveryCopyWhileHistoryIndexBuilds();
    void syntheticRenderHasReadableLatinAndChineseGlyphs();
    void hostSelectionRejectsUnavailableInvalidAndDuplicate();
    void sharedSessionIdentityLifetimeAndPendingMetadata();
    void widgetsBindsSharedSessionAndAppliesServiceCompletionOnce();
    void applicationUsesStableIdsAndRetainsMimeWithoutAWindow();
    void originalPublicationKeepsExactSource_data();
    void originalPublicationKeepsExactSource();
    void pasteStackKeepsIndependentSnapshotsAndRestoresConsumedOrder();
    void pasteStackDragConsumesOnlyAnAcceptedCopyAndCanBeUndone();
    void pasteStackCollectsOnlyOptedInLiveCopies();
    void recognizesStandaloneHexColorsWithoutChangingTextMime();
    void applicationCreatesOwnedSessionForNewBoardId();
    void applicationRejectsDuplicateDynamicBoardIds();
    void applicationLoadsRegisteredCustomBoardFromItsOwnCategoryDirectory();
#if (defined(MPASTE_ENABLE_QUICK_UI))
    void quickHostClearsOnlyEligibleHistoryWithCheckedResults();
#endif
#if (defined(MPASTE_ENABLE_QUICK_UI))
    void quickHostRestoresCustomBoardOrderAndSelectsCreatedBoard();
#endif
#if (defined(MPASTE_ENABLE_QUICK_UI))
    void quickHostSaveFailureKeepsNavigationAndSelectionUnchanged();
#endif
#if (defined(MPASTE_ENABLE_QUICK_UI))
    void quickHostRejectsBuiltinTitleMetadataBeforeRestoringAnyCustomBoard();
#endif
    void startupCapturesCurrentContentOnceAfterHistoryIndexReady();
    void captureUpgradePreservesIdentityAndMetadataInBothHosts();
    void duplicateAtFrontKeepsItsExistingTimestampInBothHosts();
    void favoriteStateSurvivesEvictionAndRecaptureInBothHosts();
    void captureAppliesRetentionAndPreservesPinnedAndFavoritesInBothHosts();
    void explicitDeletionCommitsActualResults_data();
    void explicitDeletionCommitsActualResults();
    void unfavoriteWaitsForCheckedCopyRemovalInBothHosts_data();
    void unfavoriteWaitsForCheckedCopyRemovalInBothHosts();
    void checkedHistoryExpiryKeepsLockedItemsAndRetries_data();
    void checkedHistoryExpiryKeepsLockedItemsAndRetries();
    void checkedHistoryExpiryRestoresLockedSelectionAcrossPages_data();
    void checkedHistoryExpiryRestoresLockedSelectionAcrossPages();
    void checkedHistoryExpiryHandlesMissingMainAndSidecarFailure();
    void checkedHistoryExpiryDefersPendingAndInflightSaves_data();
    void checkedHistoryExpiryDefersPendingAndInflightSaves();
    void checkedHistoryExpiryWaitsForIndexAndRawApplication();
    void pagedInsertionRemainsVisibleBeforePersistenceCompletes();
    void secondPageCaptureIsNotClearedBeforePersistence();
#if (defined(MPASTE_ENABLE_QUICK_UI))
    void cardDisplayMetadataDoesNotExposeUrlsOrLoadMime();
#endif
#if (defined(MPASTE_ENABLE_QUICK_UI))
    void cardsMatchLightReferenceGeometryAndContent();
#endif
#if (defined(MPASTE_ENABLE_QUICK_UI))
    void sourceApplicationIconsRetainHighDpiPixels();
#endif
#if (defined(MPASTE_ENABLE_QUICK_UI))
    void cardsUseTypeSpecificLayoutsAndLiteralTitles();
#endif
#if (defined(MPASTE_ENABLE_QUICK_UI))
    void untitledLinksOnSameHostRemainVisuallyDistinguishable();
#endif
#if (defined(MPASTE_ENABLE_QUICK_UI))
    void quickSelectedCardOuterBorderKeepsViewportOwnership();
#endif
#if (defined(MPASTE_ENABLE_QUICK_UI))
    void emptySearchAndLoadingStatesFollowActualHost();
#endif
#if (defined(MPASTE_ENABLE_QUICK_UI))
    void liveThemeAndErrorRecoveryRefreshPresentation();
#endif
#if (defined(MPASTE_ENABLE_QUICK_UI))
    void quickHighContrastPaletteMapsAndRestores();
#endif
#if (defined(MPASTE_ENABLE_QUICK_UI))
    void photoCardsKeepThumbnailEdgesAtDifferentHeights();
#endif
#if (defined(MPASTE_ENABLE_QUICK_UI))
    void normalPhotoCaptionAndSwatchesRemainReadable();
#endif
#if (defined(MPASTE_ENABLE_QUICK_UI))
    void sourceApplicationCardsUseStableAccessibleBrandTint();
#endif
#if (defined(MPASTE_ENABLE_QUICK_UI))
    void previewLoadingAndUnavailableStatesAreVisible();
#endif
#if (defined(MPASTE_ENABLE_QUICK_UI))
    void entranceMotionNeverDelaysHideAndCanBeDisabled();
#endif
#if (defined(MPASTE_ENABLE_QUICK_UI))
    void panelAnimationOffPreferenceDisablesHostMotion();
#endif
#if (defined(MPASTE_ENABLE_QUICK_UI))
    void dismissalMotionCanReverseBeforeNativeHide();
#endif
#if (defined(MPASTE_ENABLE_QUICK_UI))
    void quickScrollFadesFollowMotionPreference();
#endif
#if (defined(MPASTE_ENABLE_QUICK_UI))
    void missingProviderImageShowsUnavailableInsteadOfBlank();
#endif
#if (defined(MPASTE_ENABLE_QUICK_UI))
    void frontEndVisualMatrixUsesOnlySyntheticContent();
#endif
#if (defined(MPASTE_ENABLE_QUICK_UI))
    void bottomPanelGeometryUsesDipsAndBoundsTinyWorkAreas();
#endif
#if (defined(MPASTE_ENABLE_QUICK_UI))
    void quickFontChoicePrefersInstalledPingFangAliases();
#endif
#if (defined(MPASTE_ENABLE_QUICK_UI))
    void quickHostUsesTransparentFramelessSurface();
#endif
#if (defined(MPASTE_ENABLE_QUICK_UI))
    void quickHostBindsItsOwnFontWithoutChangingWidgets();
#endif
#if (defined(MPASTE_ENABLE_QUICK_UI))
    void quickHostRestoresBottomGeometryAfterShowing();
#endif
#if (defined(MPASTE_ENABLE_QUICK_UI))
    void quickAcrylicBackdropCopiesRoundedNativeRegion();
#endif
#if (defined(MPASTE_ENABLE_QUICK_UI))
    void quickPanelCapturesFixedLightDarkAndNarrowLayouts();
#endif
#if (defined(MPASTE_ENABLE_QUICK_UI))
    void shortCardsKeepHeaderTimeAndBodyVisible();
#endif
#if (defined(MPASTE_ENABLE_QUICK_UI))
    void quickPanelPlusOpensAndCancelsCreateBoardDialogWithoutPaste();
#endif
#if (defined(MPASTE_ENABLE_QUICK_UI))
    void quickPanelCreatesBoardFromChineseTitleAndPaletteWithoutPaste();
#endif
#if (defined(MPASTE_ENABLE_QUICK_UI))
    void quickPanelEditsCustomBoardTitleAndColorFromContextMenu();
#endif
#if (defined(MPASTE_ENABLE_QUICK_UI))
    void quickPanelArchivesAndRestoresCustomBoardWithoutMovingItems();
#endif
#if (defined(MPASTE_ENABLE_QUICK_UI))
    void quickPanelReordersCustomBoardsAndPreservesArchivedEntries();
#endif
#if (defined(MPASTE_ENABLE_QUICK_UI))
    void quickPanelAddsCardToActiveCustomBoard();
#endif
#if (defined(MPASTE_ENABLE_QUICK_UI))
    void checkedBoardCopiesPreserveIdentityPayloadAndOwnerBoundaries();
#endif
#if (defined(MPASTE_ENABLE_QUICK_UI))
    void quickPanelAddsSelectedSnapshotToCustomBoard();
#endif
#if (defined(MPASTE_ENABLE_QUICK_UI))
    void quickBatchBoardCopiesAggregateResultsAndIgnoreLateStatus();
#endif
#if (defined(MPASTE_ENABLE_QUICK_UI))
    void quickCardCanBeDraggedToActiveCustomBoard();
#endif
#if (defined(MPASTE_ENABLE_QUICK_UI))
    void quickPanelReordersCardsAndPersistsCustomBoardOrder();
#endif
#if (defined(MPASTE_ENABLE_QUICK_UI))
    void toolbarNavigationPreservesOpaqueBoardIds();
#endif
#if (defined(MPASTE_ENABLE_QUICK_UI))
    void toolbarSearchEntryExpandsClearsAndRetainsFocus();
#endif
#if (defined(MPASTE_ENABLE_QUICK_UI))
    void quickNarrowSearchFiltersRemainReadableAndKeyboardReachable();
#endif
#if (defined(MPASTE_ENABLE_QUICK_UI))
    void toolbarControlsRemainReachableAtNarrowSizes();
#endif
#if (defined(MPASTE_ENABLE_QUICK_UI))
    void toolbarContentStaysCenteredAndShowsFullBoardTitlesWhenSpaceAllows();
#endif
#if (defined(MPASTE_ENABLE_QUICK_UI))
    void toolbarSelectedBoardTitlesStayReadableInCompactSearchLayout();
#endif
#if (defined(MPASTE_ENABLE_QUICK_UI))
    void toolbarOmitsShortcutFooterWhenNoStatusMessageExists();
#endif
#if (defined(MPASTE_ENABLE_QUICK_UI))
    void toolbarKeyboardFocusRevealsClippedBoardsWithoutSelecting();
#endif
#if (defined(MPASTE_ENABLE_QUICK_UI))
    void toolbarBacktabShowsCompactSearchFocus();
#endif
#if (defined(MPASTE_ENABLE_QUICK_UI))
    void toolbarTitlesAndTooltipsDisplayLiteralMarkup();
#endif
#if (defined(MPASTE_ENABLE_QUICK_UI))
    void toolbarTitleMarkupNeverLoadsImages();
#endif
#if (defined(MPASTE_ENABLE_QUICK_UI))
    void toolbarCapturesLightDarkAndInteractionStates();
#endif
#if (defined(MPASTE_ENABLE_QUICK_UI))
    void focusedSearchRoutesShiftEnterToPlainTextCommand();
    void quickClipboardPreferencesAndFloatingQueue();
#ifdef Q_OS_WIN
    void quickFloatingStackConfirmsEachConsumption();
#endif
#endif
#if (defined(MPASTE_ENABLE_QUICK_UI))
    void quickSelectionRangesFollowStableDisplayedIdentities();
#endif
#if (defined(MPASTE_ENABLE_QUICK_UI))
    void quickSelectionKeysRespectTextFocusImeAndPopupScope();
#endif
#if (defined(MPASTE_ENABLE_QUICK_UI))
    void quickEditKeysUseStableItemTargets();
#endif
#if (defined(MPASTE_ENABLE_QUICK_UI))
    void quickEditKeysRespectFocusImeAndSelection();
#endif
#if (defined(MPASTE_ENABLE_QUICK_UI))
    void quickItemMenuKeepsIconAndLabelColumns();
#endif
#if (defined(MPASTE_ENABLE_QUICK_UI))
    void quickFloatingSurfacesFitWorkAreaAndCloseWithPanel();
#endif
#if (defined(MPASTE_ENABLE_QUICK_UI))
    void quickSpaceOpensReadOnlyPreviewAndRestoresCardFocus();
#endif
#if (defined(MPASTE_ENABLE_QUICK_UI))
    void quickOriginalImagePreviewLoadsPixelsAndReleasesClosedRequests();
#endif
#if (defined(MPASTE_ENABLE_QUICK_UI))
    void quickOriginalImagePreviewZoomsAndPans();
#endif
#if (defined(MPASTE_ENABLE_QUICK_UI))
    void quickImagePreviewBlocksGesturesWhileOriginalLoads();
#endif
#if (defined(MPASTE_ENABLE_QUICK_UI))
    void quickOcrGeometryMapsUtf16AndValidatesSidecars();
#endif
#if (defined(MPASTE_ENABLE_QUICK_UI))
    void quickOcrCachedResultKeepsBoardIdentityAndCopyFailureVisible();
#endif
#if (defined(MPASTE_ENABLE_QUICK_UI))
    void quickOcrSidecarRefreshesActiveSearchAndRejectsStaleFingerprint();
#endif
#if (defined(MPASTE_ENABLE_QUICK_UI))
    void quickContentSaveExportsOriginalsAndPreservesFailedTargets();
#endif
#if (defined(MPASTE_ENABLE_QUICK_UI))
    void persistedSearchPerformanceBaseline();
#endif
#if (defined(MPASTE_ENABLE_QUICK_UI))
    void persistedPanelPresentationBaseline();
#endif
#if (defined(MPASTE_ENABLE_QUICK_UI))
    void asyncKeywordCancellationKeepsOriginalCompletionAndQueuedBoundary();
#endif
#if (defined(MPASTE_ENABLE_QUICK_UI))
    void quickKeywordSearchCancelsObsoleteFileScans_data();
#endif
#if (defined(MPASTE_ENABLE_QUICK_UI))
    void quickKeywordSearchCancelsObsoleteFileScans();
#endif
#if (defined(MPASTE_ENABLE_QUICK_UI))
    void quickSearchFindsFullMemoryAndPersistedMime();
#endif
#if (defined(MPASTE_ENABLE_QUICK_UI))
    void quickDragUsesOriginalBoardMimeInIsolatedProfile();
#endif
#if (defined(MPASTE_ENABLE_QUICK_UI))
    void quickGlobalSearchKeepsDuplicateItemIdsScopedToTheirBoards();
#endif
#if (defined(MPASTE_ENABLE_QUICK_UI))
    void quickJumpToHistoryRequiresMatchingContentAndKeepsFailedSearch();
#endif
#if (defined(MPASTE_ENABLE_QUICK_UI))
    void quickLocatedResultKeepsIdentityAcrossDeferredChanges_data();
#endif
#if (defined(MPASTE_ENABLE_QUICK_UI))
    void quickLocatedResultKeepsIdentityAcrossDeferredChanges();
#endif
#if (defined(MPASTE_ENABLE_QUICK_UI))
    void quickPlainTextEditorRejectsStaleRevision_data();
#endif
#if (defined(MPASTE_ENABLE_QUICK_UI))
    void quickPlainTextEditorRejectsStaleRevision();
#endif
#if (defined(MPASTE_ENABLE_QUICK_UI))
    void quickTextEditorPersistsTheSelectedBoardAndCompleteText();
#endif
#if (defined(MPASTE_ENABLE_QUICK_UI))
    void quickTextEditUndoRestoresMimeAndKeepsLaterMetadata();
#endif
#if (defined(MPASTE_ENABLE_QUICK_UI))
    void quickLinkMenuPublishesDerivedTextAndKeepsSource();
#endif
#if (defined(MPASTE_ENABLE_QUICK_UI))
    void quickColorEditorKeepsSourceAlphaAndExactMimeUndo();
#endif
#if (defined(MPASTE_ENABLE_QUICK_UI))
    void quickImageTransformsKeepOriginalPixelsMetadataAndExactUndo();
#endif
#if (defined(MPASTE_ENABLE_QUICK_UI))
    void quickRichTextEditorPreservesMimeAndRejectsStaleRevision();
#endif
#if (defined(MPASTE_ENABLE_QUICK_UI))
    void quickSearchCombinesTypeSourceAndLocalCopyDate();
#endif
#if (defined(MPASTE_ENABLE_QUICK_UI))
    void independentQuickHostRendersAndDefersImeSearchAndFailedPaste();
#endif
#if (defined(MPASTE_ENABLE_QUICK_UI))
    void quickRolesTrackRealRowsAndDoNotExposeMime();
#endif
#if (defined(MPASTE_ENABLE_QUICK_UI))
    void lightImageLoadsThumbnailFromDiskOnceOnDemand();
#endif
#if (defined(MPASTE_ENABLE_QUICK_UI))
    void imageCacheRejectsStaleVersionsAndEvicts();
#endif
#if (defined(MPASTE_ENABLE_QUICK_UI))
    void imageCacheAlsoBoundsTinyEntryOverhead();
#endif
#if (defined(MPASTE_ENABLE_QUICK_UI))
    void quickStartupUsesRealIndependentHostAndExitsCleanly();
#endif
};
