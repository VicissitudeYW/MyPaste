// input: Safe display roles, a shared text fallback icon and stable-ID commands from QuickPanelHost.
// output: Reversible panel and cache-safe card motion with identity-stable icon/menu-label actions.
// pos: Quick presentation only; original clipboard payloads remain in C++.
// update: Keep qml/README.md and quick/README.md in sync.
import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts
import QtQuick.Effects

ApplicationWindow {
    id: root
    objectName: "quickPanel"
    property string textFallbackIconUrl: ""
    property string textFallbackIconAccent: ""
    title: "MyPaste — Qt Quick"
    visible: false
    flags: Qt.Tool | Qt.FramelessWindowHint | Qt.WindowStaysOnTopHint
    width: 1100
    height: 360
    minimumWidth: 1
    minimumHeight: 1
    color: "transparent"
    font.family: tokens.uiFontFamily
    font.pixelSize: tokens.bodySize
    font.weight: Font.Medium
    readonly property bool motionSupported: !tokens.highContrast && GraphicsInfo.api !== GraphicsInfo.Software
        && (typeof panel.systemMotionEnabled === "undefined" || panel.systemMotionEnabled)
    property bool motionEnabled: motionSupported && panel.animationsEnabled && panel.panelAnimationStyle !== 0
    readonly property int panelAnimationStyle: motionEnabled ? panel.panelAnimationStyle : 0
    readonly property bool shortPanel: height < 240
    readonly property bool compactContentLayout: shortPanel
    readonly property bool presentationVisible: panel.presentationVisible
    readonly property rect localAvailableWorkArea: {
        const area = !panel || typeof panel.availableWorkArea === "undefined"
            ? Qt.rect(root.x, root.y, root.width, root.height) : panel.availableWorkArea
        return Qt.rect(area.x - root.x, area.y - root.y,
            Math.max(1, area.width), Math.max(1, area.height))
    }
    property real displayTimeMs: Date.now()
    readonly property bool entering: motionEnabled && presentationVisible && panelLayer.opacity < 0.999
    readonly property bool popupOpen: itemContextMenu.visible || otherPopupOpen
    readonly property bool otherPopupOpen: createBoardDialog.visible || archivedBoardsDialog.visible
        || boardContextMenu.visible || pasteStackDialog.visible
        || expandedPreviewDialog.visible || itemEditorDialog.visible || colorEditorDialog.visible
        || ocrResultDialog.visible
        || toolbar.searchFiltersPopupOpen || motionSettings.visible || clipboardSettings.visible
    readonly property var clipboardOptions: panel.clipboardPreferences || ({})
    readonly property int numberModifier: clipboardOptions.control ? Qt.ControlModifier : Qt.AltModifier
    readonly property int numberKey: clipboardOptions.control ? Qt.Key_Control : Qt.Key_Alt
    property bool numberHints: false
    onActiveChanged: if (!active) numberHints = false
    onPopupOpenChanged: if (popupOpen) numberHints = false
    onNumberKeyChanged: numberHints = false
    property var selectedItemIds: []
    property var selectionAnchor: null
    property var selectionLead: null
    property bool selectionPruneScheduled: false
    property int locatedItemGeneration: 0
    property var programmaticLocationIdentity: null
    readonly property bool searchFiltersAvailable: !!panel.searchTypeOptions
    readonly property bool hasSearchCriteria: panel.searchQuery.length > 0 || !!panel.searchFiltersActive
    readonly property bool showingGlobalResults: (!!panel.globalSearchEnabled || !!(panel.searchBoards || []).length) && hasSearchCriteria
    function resultAt(index) {
        return {
            boardId: showingGlobalResults ? panel.resultBoardId(index) : panel.selectedBoard,
            itemId: panel.itemIdAtFilteredIndex(index)
        }
    }
    function revealLocatedItem(row) {
        ++locatedItemGeneration
        if (row < 0) return
        const identity = selectionIdentity(panel.selectionEntries()[row])
        if (!identity) return
        clearSelectedItems()
        toolbar.searchRequested = false
        toolbar.clearSearch()
        const generation = locatedItemGeneration
        Qt.callLater(function() {
            if (generation !== root.locatedItemGeneration || !root.canChangeSelection(false)) return
            cards.forceLayout()
            const entries = panel.selectionEntries()
            const currentRow = selectionRow(entries, identity)
            if (currentRow < 0) return
            setSelectionCurrent(entries, currentRow, true)
            cards.forceActiveFocus()
        })
    }
    function selectionIndex(boardId, itemId) {
        return selectedItemIds.findIndex(function(entry) {
            return entry.boardId === boardId && entry.itemId === itemId
        })
    }
    function pasteEntry(entry, plainText) {
        if (!entry.itemId) return
        plainText = !!clipboardOptions.plain !== !!plainText
        if (showingGlobalResults) panel.pasteBoardItem(entry.boardId, entry.itemId, plainText)
        else panel.pasteItem(entry.itemId, plainText)
    }
    readonly property string boardKind: {
        const board = panel.navigationBoards.find(function(value) { return value.boardId === panel.selectedBoard })
        return board ? board.kind : "history"
    }
    function clearSelectedItems() {
        ++locatedItemGeneration
        if (selectedItemIds.length > 0)
            selectedItemIds = []
        selectionAnchor = null
        selectionLead = null
    }
    function selectionIdentity(entry) {
        return entry && entry.boardId && entry.itemId
            ? {boardId: entry.boardId, itemId: entry.itemId} : null
    }
    function selectionRow(entries, identity) {
        if (!identity) return -1
        return entries.findIndex(function(entry) {
            return entry.boardId === identity.boardId && entry.itemId === identity.itemId
        })
    }
    function selectionEligible(entry) {
        return entry && (entry.contentType === tokens.contentTypeText || entry.contentType === tokens.contentTypeLink
            || entry.contentType === tokens.contentTypeRichText || entry.contentType === tokens.contentTypeFile)
    }
    function canChangeSelection(requireListFocus) {
        return root.visible && root.presentationVisible && !root.popupOpen
            && !toolbar.selectionInputPending && toolbar.searchText === panel.searchQuery
            && (!requireListFocus || cards.activeFocus)
    }
    function displayedEditTarget(identity) {
        const entries = panel.selectionEntries()
        const row = selectionRow(entries, identity)
        return row >= 0 ? entries[row] : null
    }
    function anchorForItem(identity, overlayItem) {
        const target = identity || (cards.currentIndex >= 0 ? resultAt(cards.currentIndex) : null)
        const row = selectionRow(panel.selectionEntries(), target)
        cards.forceLayout()
        const cardItem = row >= 0 ? cards.itemAtIndex(row) : null
        return cardItem ? cardItem.mapToItem(overlayItem, cardItem.width / 2, 0)
            : cards.mapToItem(overlayItem, cards.width / 2, 0)
    }
    function restoreFloatingSurfaceFocus(previousFocus) {
        if (!panel || !root.visible || !root.presentationVisible || root.popupOpen) return
        const focusAtClose = root.activeFocusItem
        root.requestActivate()
        Qt.callLater(function() {
            if (!panel || !root.visible || !root.presentationVisible || root.popupOpen) return
            // Closing a popup can restore focus before this callback runs.
            // Preserve any focus the user has chosen since then.
            const currentFocus = root.activeFocusItem
            if (currentFocus && currentFocus !== focusAtClose && currentFocus !== previousFocus) return
            if (previousFocus && previousFocus.visible && previousFocus.enabled)
                previousFocus.forceActiveFocus()
            else
                toolbar.forceSearchFocus()
        })
    }
    function keyboardItemTarget(requireListFocus) {
        if (!canChangeSelection(requireListFocus) || selectedItemIds.length > 1) return null
        const entries = panel.selectionEntries()
        const row = selectedItemIds.length === 1
            ? selectionRow(entries, selectedItemIds[0]) : cards.currentIndex
        return row >= 0 && row < entries.length ? entries[row] : null
    }
    function textEditAvailable(entry) {
        return entry && (entry.contentType === tokens.contentTypeText || entry.contentType === tokens.contentTypeLink
            || entry.contentType === tokens.contentTypeRichText || entry.contentType === tokens.contentTypeColor)
    }
    function itemEditUndoAvailable(entry) {
        return entry && (textEditAvailable(entry) || entry.contentType === tokens.contentTypeImage)
            && panel.canUndoBoardItemEdit(entry.boardId, entry.itemId)
            && (entry.contentType !== tokens.contentTypeImage || !panel.boardItemImageTransformBusy(entry.boardId))
    }
    function requestItemEdit(action, entry, previousFocus, requireListFocus) {
        const identity = selectionIdentity(entry)
        if (!identity) return
        Qt.callLater(function() {
            if (requireListFocus) {
                if (!canChangeSelection(true) || selectedItemIds.length > 1) return
            } else if (!root.visible || !root.presentationVisible || root.otherPopupOpen) return
            const target = displayedEditTarget(identity)
            if (!target) return
            // A window menu can leave the panel inactive before an in-scene editor opens.
            root.requestActivate()
            itemEditorDialog.anchorPoint = root.anchorForItem(target, itemEditorDialog.parent)
            if (action === "rename") {
                itemEditorDialog.openRename(target.boardId, target.itemId, target.alias, previousFocus)
            } else if (action === "text" && textEditAvailable(target)) {
                itemEditorDialog.openText(target.boardId, target.itemId, previousFocus)
            } else if (action === "undo" && itemEditUndoAvailable(target)) {
                panel.undoBoardItemEdit(target.boardId, target.itemId)
                root.restoreFloatingSurfaceFocus(previousFocus)
            }
        })
    }
    function pruneSelection(entries) {
        const selected = Object.create(null)
        selectedItemIds.forEach(function(entry) {
            selected[JSON.stringify([entry.boardId, entry.itemId])] = true
        })
        selectedItemIds = entries.filter(function(entry) {
            return selectionEligible(entry) && selected[JSON.stringify([entry.boardId, entry.itemId])]
        }).map(selectionIdentity)
        if (selectionRow(entries, selectionAnchor) < 0) selectionAnchor = null
        const leadRow = selectionRow(entries, selectionLead)
        if (leadRow >= 0)
            cards.currentIndex = leadRow
        else {
            selectionLead = null
            if (entries.length === 0) cards.currentIndex = -1
            else if (cards.currentIndex < 0 || cards.currentIndex >= entries.length)
                cards.currentIndex = 0
        }
    }
    function scheduleSelectionPrune() {
        if (selectionPruneScheduled) return
        selectionPruneScheduled = true
        Qt.callLater(function() {
            selectionPruneScheduled = false
            const entries = panel.selectionEntries()
            pruneSelection(entries)
            const identity = root.programmaticLocationIdentity
            if (!identity) return
            if (selectionRow(entries, identity) < 0) {
                cancelProgrammaticLocation()
                return
            }
            if (locationAnimation.running) requestProgrammaticLocation(identity, true)
        })
    }
    function cancelProgrammaticLocation() {
        locationAnimation.stop()
        programmaticLocationIdentity = null
    }
    function completeProgrammaticLocation() {
        const identity = programmaticLocationIdentity
        cancelProgrammaticLocation()
        if (!identity) return
        const entries = panel.selectionEntries()
        const row = selectionRow(entries, identity)
        if (row < 0) return
        cards.currentIndex = row
        cards.positionViewAtIndex(row, ListView.Contain)
    }
    function requestProgrammaticLocation(identity, animate) {
        wheelScrollAnimation.stop()
        locationAnimation.stop()
        programmaticLocationIdentity = null
        const entries = panel.selectionEntries()
        const row = selectionRow(entries, identity)
        if (row < 0) return
        const startX = cards.contentX
        cards.currentIndex = row
        if (!animate || !motionEnabled || !panel.interactionMotion) {
            cards.positionViewAtIndex(row, ListView.Contain)
            return
        }
        cards.positionViewAtIndex(row, ListView.Contain)
        cards.forceLayout()
        const destinationX = cards.contentX
        cards.contentX = startX
        cards.forceLayout()
        if (Math.abs(destinationX - startX) < 1) return
        programmaticLocationIdentity = identity
        locationAnimation.from = startX
        locationAnimation.to = destinationX
        locationAnimation.duration = Math.min(900, Math.max(1, panel.motionDuration)
            + Math.round(Math.min(720, Math.abs(destinationX - startX) * 0.06)))
        locationAnimation.start()
    }
    function scrollToRow(row, animate) {
        const entries = panel.selectionEntries()
        if (row < 0 || row >= entries.length) {
            cancelProgrammaticLocation()
            return
        }
        requestProgrammaticLocation(selectionIdentity(entries[row]), animate)
    }
    function setSelectionCurrent(entries, row, animateLocation) {
        ++locatedItemGeneration
        selectionLead = selectionIdentity(entries[row])
        requestProgrammaticLocation(selectionLead, animateLocation === true)
    }
    function chooseSelectionItem(boardId, itemId) {
        if (!canChangeSelection(false)) return
        const entries = panel.selectionEntries()
        const row = selectionRow(entries, {boardId: boardId, itemId: itemId})
        if (row < 0) return
        clearSelectedItems()
        setSelectionCurrent(entries, row)
        selectionAnchor = selectionLead
        toolbar.forceSearchFocus()
    }
    function toggleSelectedItem(boardId, itemId) {
        if (!canChangeSelection(false)) return
        const entries = panel.selectionEntries()
        pruneSelection(entries)
        const row = selectionRow(entries, {boardId: boardId, itemId: itemId})
        if (row < 0 || !selectionEligible(entries[row])) return
        const next = selectedItemIds.slice()
        const selectedIndex = selectionIndex(boardId, itemId)
        if (selectedIndex >= 0)
            next.splice(selectedIndex, 1)
        else
            next.push({boardId: boardId, itemId: itemId})
        selectedItemIds = next
        setSelectionCurrent(entries, row)
        selectionAnchor = selectionLead
        // Consumers receive the same order as the displayed result model.
        pruneSelection(entries)
        cards.forceActiveFocus()
    }
    function selectRangeTo(entries, targetRow, animateLocation) {
        if (targetRow < 0 || targetRow >= entries.length) return
        let anchorRow = selectionRow(entries, selectionAnchor)
        if (anchorRow < 0) {
            anchorRow = cards.currentIndex >= 0 && cards.currentIndex < entries.length
                ? cards.currentIndex : targetRow
            selectionAnchor = selectionIdentity(entries[anchorRow])
        }
        const first = Math.min(anchorRow, targetRow)
        const last = Math.max(anchorRow, targetRow)
        selectedItemIds = entries.slice(first, last + 1).filter(selectionEligible).map(selectionIdentity)
        setSelectionCurrent(entries, targetRow, animateLocation === true)
    }
    function selectRangeItem(boardId, itemId) {
        if (!canChangeSelection(false)) return
        const entries = panel.selectionEntries()
        pruneSelection(entries)
        selectRangeTo(entries, selectionRow(entries, {boardId: boardId, itemId: itemId}), true)
        cards.forceActiveFocus()
    }
    function moveSelection(direction, extend) {
        if (!canChangeSelection(true)) return
        const entries = panel.selectionEntries()
        pruneSelection(entries)
        if (entries.length === 0) return
        const leadRow = selectionRow(entries, selectionLead)
        const currentRow = leadRow >= 0 ? leadRow : cards.currentIndex
        const targetRow = currentRow >= 0 && currentRow < entries.length
            ? Math.max(0, Math.min(entries.length - 1, currentRow + direction)) : 0
        if (extend) {
            selectRangeTo(entries, targetRow, true)
        } else {
            clearSelectedItems()
            setSelectionCurrent(entries, targetRow, false)
            selectionAnchor = selectionLead
        }
    }
    function selectAllItems() {
        if (!canChangeSelection(true)) return
        ++locatedItemGeneration
        const entries = panel.selectionEntries()
        pruneSelection(entries)
        selectedItemIds = entries.filter(selectionEligible).map(selectionIdentity)
        if (!selectionAnchor) {
            const currentRow = cards.currentIndex
            selectionAnchor = selectionIdentity(currentRow >= 0 && currentRow < entries.length
                ? entries[currentRow] : entries.find(selectionEligible))
        }
        if (!selectionLead && cards.currentIndex >= 0 && cards.currentIndex < entries.length)
            selectionLead = selectionIdentity(entries[cards.currentIndex])
    }
    function pasteSelectedOrCurrent(plainText) {
        if (selectedItemIds.length > 1) {
            if (showingGlobalResults) panel.pasteSearchResults(selectedItemIds.slice())
            else panel.pasteItems(selectedItemIds.map(function(entry) { return entry.itemId }))
        } else if (selectedItemIds.length === 1) {
            pasteEntry(selectedItemIds[0], plainText)
        } else if (cards.count > 0) {
            const index = cards.currentIndex >= 0 && cards.currentIndex < cards.count ? cards.currentIndex : 0
            pasteEntry(resultAt(index), plainText)
        }
    }
    PanelTokens {
        id: tokens
        dark: panel.dark
        contrastPalette: typeof panel.contrastPalette === "undefined" ? ({}) : panel.contrastPalette
        uiFontFamily: panel.uiFontFamily
        motionEnabled: root.motionEnabled && panel.interactionMotion !== false
        regularLayout: root.height >= 320 && !root.compactContentLayout
        compactLayout: root.height < 320
    }
    readonly property var presentationTokens: tokens
    readonly property color ink: tokens.ink
    readonly property color muted: tokens.muted
    readonly property color accent: tokens.accent
    palette.windowText: ink
    palette.text: ink
    palette.buttonText: ink
    palette.base: tokens.card
    palette.button: tokens.control
    palette.highlight: accent
    Binding {
        target: root
        property: "palette.window"
        when: tokens.highContrast
        value: tokens.surface
        restoreMode: Binding.RestoreBindingOrValue
    }
    Binding {
        target: root
        property: "palette.toolTipBase"
        when: tokens.highContrast
        value: tokens.card
        restoreMode: Binding.RestoreBindingOrValue
    }
    Binding {
        target: root
        property: "palette.toolTipText"
        when: tokens.highContrast
        value: tokens.ink
        restoreMode: Binding.RestoreBindingOrValue
    }
    Binding {
        target: root
        property: "palette.highlightedText"
        when: tokens.highContrast
        value: tokens.highlightedText
        restoreMode: Binding.RestoreBindingOrValue
    }
    onClosing: function(close) { close.accepted = false; panel.hidePanel() }
    function showClipboardSettings() {
        if (!root.presentationVisible || !root.visible || root.popupOpen) return
        clipboardSettings.returnFocusItem = root.activeFocusItem
        clipboardSettings.open()
    }
    Shortcut {
        sequence: "Ctrl+Shift+,"
        autoRepeat: false
        enabled: root.presentationVisible && !root.popupOpen && !toolbar.selectionInputPending
        onActivated: root.showClipboardSettings()
    }
    PanelClipboardSettings {
        id: clipboardSettings
        parent: Overlay.overlay
        host: panel
        tokens: root.presentationTokens
        onRestoreFocusRequested: function(previousFocus) { root.restoreFloatingSurfaceFocus(previousFocus) }
    }
    FloatingPasteStack {
        id: floatingStack
        host: panel
        tokens: root.presentationTokens
    }
    function showMotionSettings() {
        if (!root.presentationVisible || !root.visible || root.popupOpen) return
        motionSettings.returnFocusItem = root.activeFocusItem
        motionSettings.open()
    }
    Shortcut {
        sequence: "Ctrl+,"
        autoRepeat: false
        enabled: root.presentationVisible && !root.popupOpen && !toolbar.selectionInputPending
        onActivated: root.showMotionSettings()
    }
    PanelMotionSettings {
        id: motionSettings
        parent: Overlay.overlay
        host: panel
        tokens: root.presentationTokens
        motionSupported: root.motionSupported
        onRestoreFocusRequested: function(previousFocus) { root.restoreFloatingSurfaceFocus(previousFocus) }
    }
    onVisibleChanged: {
        if (!visible) clearSelectedItems()
        if (!visible && expandedPreviewDialog.visible) expandedPreviewDialog.close()
        if (!visible && itemEditorDialog.visible) itemEditorDialog.close()
        if (!visible && ocrResultDialog.visible) ocrResultDialog.close()
        if (!visible && colorEditorDialog.visible) colorEditorDialog.close()
    }
    Timer {
        objectName: "cardTimeClock"
        interval: 60000
        repeat: true
        running: root.visible && root.presentationVisible
        triggeredOnStart: true
        onTriggered: root.displayTimeMs = Date.now()
    }
    Shortcut {
        sequence: "Ctrl+F"
        enabled: root.visible && root.presentationVisible && !root.popupOpen && !toolbar.selectionInputPending
        onActivated: {
            toolbar.searchRequested = true
            toolbar.forceSearchFocus()
        }
    }
    Shortcut {
        sequence: "Ctrl+G"
        autoRepeat: false
        enabled: root.hasSearchCriteria && root.canChangeSelection(false)
            && (cards.activeFocus || toolbar.searchFocused) && root.selectedItemIds.length < 2
        onActivated: {
            const target = root.keyboardItemTarget(false)
            if (target) root.revealLocatedItem(panel.showSearchResultInBoard(target.boardId, target.itemId))
        }
    }
    Shortcut {
        sequence: "Escape"
        enabled: !root.popupOpen && !toolbar.selectionInputPending
        onActivated: {
            if (toolbar.clearSearchForEscape()) return
            panel.hidePanel()
        }
    }
    Shortcut {
        sequence: "Ctrl+N"
        enabled: root.visible && root.presentationVisible && !root.popupOpen
            && !toolbar.inputMethodComposing
        onActivated: {
            itemEditorDialog.anchorPoint = root.anchorForItem(null, itemEditorDialog.parent)
            itemEditorDialog.openNew(panel.selectedBoard, root.activeFocusItem)
        }
    }
    PanelItemEditor {
        id: itemEditorDialog
        parent: Overlay.overlay
        host: panel
        tokens: root.presentationTokens
        panelWidth: root.width
        panelHeight: root.height
        separateTextWindow: true
        availableWorkArea: root.localAvailableWorkArea
        onRestoreFocusRequested: function(previousFocus) {
            root.restoreFloatingSurfaceFocus(previousFocus)
        }
    }
    PanelColorEditor {
        id: colorEditorDialog
        parent: Overlay.overlay
        host: panel
        tokens: root.presentationTokens
        panelWidth: root.width
        panelHeight: root.height
        onRestoreFocusRequested: function(previousFocus) {
            Qt.callLater(function() {
                if (!root.visible || !root.presentationVisible || root.popupOpen) return
                if (previousFocus && previousFocus.visible && previousFocus.enabled)
                    previousFocus.forceActiveFocus()
                else
                    toolbar.forceSearchFocus()
            })
        }
    }
    PanelOcrResultDialog {
        id: ocrResultDialog
        parent: Overlay.overlay
        host: panel
        tokens: root.presentationTokens
        panelWidth: root.width
        panelHeight: root.height
        onRestoreFocusRequested: function(previousFocus) {
            Qt.callLater(function() {
                if (!root.visible || !root.presentationVisible || root.popupOpen) return
                if (previousFocus && previousFocus.visible && previousFocus.enabled)
                    previousFocus.forceActiveFocus()
                else
                    toolbar.forceSearchFocus()
            })
        }
    }
    PanelMotion.AnimatedDialog {
        id: createBoardDialog
        motionEnabled: tokens.motionEnabled
        font.family: tokens.uiFontFamily
        font.pixelSize: tokens.bodySize
        objectName: "createBoardDialog"
        parent: Overlay.overlay
        x: Math.max(8, Math.min(root.width - width - 8,
            toolbar.mapToItem(parent, toolbar.width, 0).x - width))
        y: Math.max(8, Math.min(root.height - height - 8,
            toolbar.mapToItem(parent, 0, toolbar.height).y + 4))
        width: Math.min(340, root.width - 16)
        height: Math.min(implicitHeight, root.height - 16)
        padding: root.shortPanel ? tokens.formCompactPadding : tokens.formPadding
        modal: true
        focus: true
        closePolicy: Popup.CloseOnEscape
        property string selectedColor: panel.boardPalette[0]
        property bool attempted: false
        property string editingBoardId: ""
        readonly property bool editing: editingBoardId.length > 0
        function openForBoard(boardId) {
            const board = panel.navigationBoards.find(function(value) { return value.boardId === boardId })
            if (!board || board.kind !== "board") return
            editingBoardId = boardId
            open()
        }
        function submit() {
            if (boardTitle.inputMethodComposing || boardTitle.text.trim().length === 0) return
            attempted = true
            const saved = editing
                ? panel.updateBoardMetadata(editingBoardId, boardTitle.text, selectedColor)
                : panel.createBoard(boardTitle.text, selectedColor)
            if (saved) close()
        }
        onOpened: {
            const board = editing
                ? panel.navigationBoards.find(function(value) { return value.boardId === editingBoardId })
                : null
            boardTitle.text = board ? board.title : ""
            selectedColor = board ? board.color : panel.boardPalette[0]
            attempted = false
            boardTitle.forceActiveFocus()
        }
        onClosed: { editingBoardId = ""; toolbar.forceSearchFocus() }
        background: Rectangle {
            objectName: "createBoardSurface"
            color: tokens.formSurface
            radius: tokens.formRadius
            border.color: tokens.formSurfaceBorder
        }
        contentItem: ColumnLayout {
            spacing: root.shortPanel ? 4 : 10
            Label {
                visible: !root.shortPanel
                text: createBoardDialog.editing ? qsTr("编辑看板") : qsTr("新建看板")
                color: tokens.ink
                font.pixelSize: tokens.titleSize
                font.weight: Font.Medium
            }
            TextField {
                id: boardTitle
                objectName: "boardTitleField"
                Layout.fillWidth: true
                Layout.preferredHeight: root.shortPanel ? 28 : 36
                maximumLength: 40
                selectByMouse: true
                placeholderText: qsTr("看板名称")
                Accessible.name: qsTr("看板名称")
                color: tokens.ink
                placeholderTextColor: tokens.muted
                background: PanelMotion.Field {
                    paletteTokens: tokens
                    focused: boardTitle.activeFocus
                }
                Keys.onReturnPressed: function(event) { event.accepted = true; createBoardDialog.submit() }
                Keys.onEnterPressed: function(event) { event.accepted = true; createBoardDialog.submit() }
            }
            Row {
                Layout.alignment: Qt.AlignHCenter
                spacing: 4
                Repeater {
                    model: panel.boardPalette
                    delegate: Button {
                        id: swatch
                        required property string modelData
                        required property int index
                        objectName: "boardColor:" + index
                        width: 24; height: 24
                        focusPolicy: Qt.TabFocus
                        checkable: true
                        autoExclusive: true
                        checked: createBoardDialog.selectedColor === modelData
                        Accessible.name: qsTr("看板颜色 %1").arg(modelData)
                        background: PanelMotion.Surface {
                            paletteTokens: tokens
                            pressed: swatch.down
                            radius: 12
                            fillColor: swatch.modelData
                            outlineWidth: swatch.checked || swatch.visualFocus ? 2 : 0
                            border.color: tokens.ink
                            Rectangle {
                                objectName: "boardColorKeyboardFocusRing:" + swatch.index
                                anchors.fill: parent
                                anchors.margins: 4
                                radius: Math.max(0, parent.radius - 4)
                                color: "transparent"
                                border.width: 1
                                border.color: "#15151b"
                                visible: swatch.checked && swatch.visualFocus
                            }
                        }
                        contentItem: Item {
                            Rectangle {
                                anchors.centerIn: parent
                                width: 6; height: 6; radius: 3
                                color: "#15151b"
                                visible: swatch.checked
                            }
                        }
                        onClicked: createBoardDialog.selectedColor = modelData
                    }
                }
            }
            Label {
                objectName: "createBoardStatus"
                Layout.fillWidth: true
                visible: createBoardDialog.attempted && panel.status.length > 0
                text: panel.status
                textFormat: Text.PlainText
                color: tokens.error
                font.pixelSize: tokens.smallSize
                wrapMode: Text.Wrap
                maximumLineCount: 2
                elide: Text.ElideRight
                Accessible.role: Accessible.StaticText
            }
            PanelMotion.Action {
                paletteTokens: tokens
                objectName: "openArchivedBoardsButton"
                Layout.fillWidth: true
                visible: !createBoardDialog.editing && panel.archivedBoards.length > 0
                text: qsTr("归档看板")
                Layout.preferredHeight: 28
                onClicked: archivedBoardsDialog.open()
            }
            RowLayout {
                Layout.alignment: Qt.AlignRight
                PanelMotion.Action {
                    paletteTokens: tokens
                    objectName: "cancelCreateBoardButton"
                    text: qsTr("取消")
                    Layout.preferredHeight: 28
                    onClicked: createBoardDialog.close()
                }
                PanelMotion.Action {
                    paletteTokens: tokens
                    objectName: "confirmCreateBoardButton"
                    text: createBoardDialog.editing ? qsTr("保存") : qsTr("创建")
                    Layout.preferredHeight: 28
                    enabled: boardTitle.text.trim().length > 0 && !boardTitle.inputMethodComposing
                    onClicked: createBoardDialog.submit()
                }
            }
        }
    }
    component StyledMenuItem: MenuItem {
        id: menuItem
        property string menuIcon: subMenu ? "pin" : ""
        property string shortcutHint: ""
        property string shortcutAction: ""
        readonly property bool actionColumns: menu ? menu.actionColumns : false
        readonly property bool hasShortcutHint: actionColumns && shortcutHint.length > 0
        readonly property bool selectedSurface: enabled && (highlighted || hovered || checked)
        readonly property color foreground: selectedSurface ? tokens.highlightedText : tokens.ink
        readonly property real textInset: actionColumns ? 28
            : checkable ? indicator.width + spacing : 0
        readonly property real arrowInset: subMenu ? arrow.width + spacing : 0
        implicitWidth: Math.max(actionColumns ? 248 : 236,
            implicitContentWidth + leftPadding + rightPadding)
        implicitHeight: tokens.menuRowHeight
        hoverEnabled: true
        leftPadding: 12
        rightPadding: 12
        topPadding: 5
        bottomPadding: 5
        spacing: 8
        font.family: tokens.uiFontFamily
        font.pixelSize: tokens.bodySize
        Shortcut {
            objectName: "menuItemShortcut"
            sequence: menuItem.shortcutHint
            context: Qt.ApplicationShortcut
            autoRepeat: false
            enabled: menuItem.visible && menuItem.enabled && menuItem.shortcutAction.length > 0
                && menuItem.menu && menuItem.menu.visible
                && menuItem.menu.objectName === "itemContextMenu"
            onActivated: {
                if (menuItem.menu && menuItem.menu.triggerItemShortcut)
                    menuItem.menu.triggerItemShortcut(menuItem.shortcutAction)
            }
        }
        indicator: Item {
            x: menuItem.leftPadding
            y: (menuItem.height - height) / 2
            implicitWidth: menuItem.checkable ? 16 : 0
            implicitHeight: 16
            Text {
                anchors.centerIn: parent
                visible: menuItem.checked
                text: "✓"
                textFormat: Text.PlainText
                color: menuItem.foreground
                font.pixelSize: 14
            }
        }
        arrow: Text {
            objectName: "menuActionArrow"
            x: menuItem.width - width - menuItem.rightPadding
            y: (menuItem.height - height) / 2
            width: menuItem.subMenu ? 14 : 0
            height: 20
            visible: !!menuItem.subMenu
            text: "›"
            textFormat: Text.PlainText
            color: menuItem.foreground
            font.pixelSize: 22
            horizontalAlignment: Text.AlignHCenter
            verticalAlignment: Text.AlignVCenter
            opacity: menuItem.enabled ? 1 : tokens.disabledOpacity
        }
        contentItem: Item {
            implicitWidth: menuItem.textInset + menuLabel.implicitWidth + menuItem.arrowInset
                + (menuItem.hasShortcutHint ? menuShortcut.implicitWidth + 24 : 0)
            implicitHeight: Math.max(menuLabel.implicitHeight, 18)
            opacity: menuItem.enabled ? 1 : tokens.disabledOpacity
            PanelIcon {
                objectName: "menuActionIcon"
                anchors.left: parent.left
                anchors.verticalCenter: parent.verticalCenter
                visible: menuItem.actionColumns && !menuItem.checkable
                    && menuItem.menuIcon.length > 0
                name: menuItem.menuIcon
                size: 18
                color: menuItem.foreground
            }
            Text {
                id: menuLabel
                objectName: "menuActionLabel"
                anchors.left: parent.left
                anchors.leftMargin: menuItem.textInset
                anchors.right: parent.right
                anchors.rightMargin: menuItem.arrowInset
                    + (menuItem.hasShortcutHint ? menuShortcut.implicitWidth + 24 : 0)
                anchors.verticalCenter: parent.verticalCenter
                text: menuItem.text
                textFormat: Text.PlainText
                font: menuItem.font
                color: menuItem.foreground
                elide: Text.ElideRight
            }
            Text {
                id: menuShortcut
                objectName: "menuActionShortcut"
                anchors.right: parent.right
                anchors.rightMargin: menuItem.arrowInset
                anchors.verticalCenter: parent.verticalCenter
                visible: menuItem.hasShortcutHint
                text: menuItem.shortcutHint
                textFormat: Text.PlainText
                font: menuItem.font
                color: menuItem.selectedSurface ? tokens.highlightedText : tokens.muted
                opacity: tokens.highContrast || !menuItem.selectedSurface ? 1 : 0.72
                horizontalAlignment: Text.AlignRight
            }
        }
        background: PanelMotion.Surface {
            paletteTokens: tokens
            pressed: menuItem.down
            radius: tokens.menuRadius - tokens.menuPadding
            fillColor: menuItem.down && !tokens.highContrast ? Qt.darker(tokens.accent, 1.12)
                : menuItem.selectedSurface ? tokens.accent : "transparent"
            outlineWidth: tokens.highContrast && menuItem.visualFocus ? 1 : 0
            border.color: tokens.ink
        }
    }
    component StyledMenuSeparator: MenuSeparator {
        topPadding: 5
        bottomPadding: 5
        leftPadding: 12
        rightPadding: 12
        height: visible ? implicitHeight : 0
        contentItem: Rectangle {
            implicitWidth: 212
            implicitHeight: 1
            color: tokens.cardBorder
        }
    }
    component StyledMenu: PanelMotion.AnimatedMenu {
        id: styledMenu
        property bool actionColumns: false
        motionEnabled: tokens.motionEnabled
        popupType: Popup.Window
        padding: tokens.menuPadding
        overlap: -2
        delegate: StyledMenuItem {}
        background: Rectangle {
            implicitWidth: 248
            radius: tokens.menuRadius
            color: tokens.floatingSurface
            border.width: 1
            border.color: tokens.floatingBorder
        }
    }
    StyledMenu {
        id: boardContextMenu
        objectName: "boardContextMenu"
        parent: Overlay.overlay
        property string boardId: ""
        property Item returnFocusItem: null
        readonly property bool customBoard: panel.navigationBoards.some(function(board) {
            return board.boardId === boardContextMenu.boardId && board.kind === "board"
        })
        StyledMenuItem {
            objectName: "createTextItemInBoardMenuItem"
            text: qsTranslate("PanelItemEditor", "新建文本")
            onTriggered: {
                const boardId = boardContextMenu.boardId
                const previousFocus = boardContextMenu.returnFocusItem
                Qt.callLater(function() {
                    if (!root.visible || !root.presentationVisible) return
                    itemEditorDialog.anchorPoint = root.anchorForItem(null, itemEditorDialog.parent)
                    itemEditorDialog.openNew(boardId, previousFocus)
                })
            }
        }
        StyledMenuItem {
            objectName: "openPasteStackMenuItem"
            text: qsTr("Paste Stack（%1 项）").arg(panel.pasteStackCount)
            onTriggered: pasteStackDialog.open()
        }
        StyledMenuItem {
            objectName: "openClipboardSettingsMenuItem"
            text: qsTr("剪贴板设置…")
            onTriggered: Qt.callLater(root.showClipboardSettings)
        }
        StyledMenuItem {
            objectName: "openMotionSettingsMenuItem"
            text: qsTr("动效设置…")
            onTriggered: Qt.callLater(root.showMotionSettings)
        }
        StyledMenuSeparator { visible: boardContextMenu.customBoard }
        StyledMenuItem {
            objectName: "editBoardMenuItem"
            text: qsTr("重命名和配色")
            visible: boardContextMenu.customBoard
            height: visible ? implicitHeight : 0
            onTriggered: {
                const boardId = boardContextMenu.boardId
                Qt.callLater(function() {
                    if (!root.visible || !root.presentationVisible || root.popupOpen) return
                    root.requestActivate()
                    createBoardDialog.openForBoard(boardId)
                })
            }
        }
        StyledMenuItem {
            objectName: "moveBoardUpMenuItem"
            text: qsTr("上移")
            visible: boardContextMenu.customBoard
            height: visible ? implicitHeight : 0
            enabled: panel.canMoveBoard(boardContextMenu.boardId, -1)
            onTriggered: panel.moveBoard(boardContextMenu.boardId, -1)
        }
        StyledMenuItem {
            objectName: "moveBoardDownMenuItem"
            text: qsTr("下移")
            visible: boardContextMenu.customBoard
            height: visible ? implicitHeight : 0
            enabled: panel.canMoveBoard(boardContextMenu.boardId, 1)
            onTriggered: panel.moveBoard(boardContextMenu.boardId, 1)
        }
        StyledMenuItem {
            objectName: "archiveBoardMenuItem"
            text: qsTr("归档看板")
            visible: boardContextMenu.customBoard
            height: visible ? implicitHeight : 0
            onTriggered: panel.archiveBoard(boardContextMenu.boardId)
        }
    }
    StyledMenu {
        id: itemContextMenu
        objectName: "itemContextMenu"
        actionColumns: true
        parent: Overlay.overlay
        property string sourceBoardId: ""
        property string itemId: ""
        property int contentType: 0
        property var itemIds: []
        property bool globalResult: false
        property Item returnFocusItem: null
        property bool imageTransformBusy: false
        property var linkCapabilities: ({})
        readonly property bool canTransformImage: contentType === tokens.contentTypeImage && itemId.length > 0
            && !imageTransformBusy
        function refreshEditUndo() {
            undoItemEditMenuItem.enabled = root.itemEditUndoAvailable({
                boardId: sourceBoardId, itemId: itemId, contentType: contentType
            })
        }
        function refreshImageTransformState() {
            imageTransformBusy = panel.boardItemImageTransformBusy(sourceBoardId)
            refreshEditUndo()
        }
        function refreshLinkActions() {
            linkCapabilities = contentType === tokens.contentTypeLink && itemId.length > 0 && panel.itemLinkActionDetails
                ? panel.itemLinkActionDetails(sourceBoardId, itemId) : ({})
        }
        function performLinkAction(action) {
            const boardId = sourceBoardId
            const targetItemId = itemId
            const requestedAction = action
            const previousFocus = returnFocusItem
            Qt.callLater(function() {
                panel.performItemLinkAction(boardId, targetItemId, requestedAction)
                if (root.visible && root.presentationVisible && previousFocus
                    && previousFocus.visible && previousFocus.enabled)
                    previousFocus.forceActiveFocus()
            })
        }
        function triggerItemShortcut(action) {
            if (!visible || !itemId.length) return
            const target = {boardId: sourceBoardId, itemId: itemId}
            const previousFocus = returnFocusItem
            close()
            if (action === "locate") {
                root.revealLocatedItem(panel.showSearchResultInBoard(target.boardId, target.itemId))
                return
            }
            root.requestItemEdit(action, target, previousFocus, false)
        }
        function transformImage(operation) {
            const boardId = sourceBoardId
            const targetItemId = itemId
            const requestedOperation = operation
            const previousFocus = returnFocusItem
            Qt.callLater(function() {
                panel.transformItemImage(boardId, targetItemId, requestedOperation)
                if (root.visible && previousFocus) previousFocus.forceActiveFocus()
            })
        }
        onAboutToShow: {
            refreshImageTransformState()
            refreshLinkActions()
        }
        Connections {
            target: panel
            ignoreUnknownSignals: true
            function onItemEditUndoChanged() {
                if (itemContextMenu.visible) itemContextMenu.refreshEditUndo()
            }
            function onItemImageTransformStateChanged() {
                if (itemContextMenu.visible) itemContextMenu.refreshImageTransformState()
            }
            function onLinkActionPendingChanged() {
                if (itemContextMenu.visible) itemContextMenu.refreshLinkActions()
            }
        }
        StyledMenuItem {
            objectName: "renameItemMenuItem"
            menuIcon: "rename"
            shortcutHint: "F2"
            shortcutAction: "rename"
            text: qsTranslate("PanelItemEditor", "重命名")
            enabled: itemContextMenu.itemId.length > 0
            onTriggered: root.requestItemEdit("rename", {
                boardId: itemContextMenu.sourceBoardId, itemId: itemContextMenu.itemId
            }, itemContextMenu.returnFocusItem, false)
        }
        StyledMenuItem {
            objectName: "editItemTextMenuItem"
            menuIcon: "edit"
            shortcutHint: "Ctrl+E"
            shortcutAction: "text"
            text: qsTranslate("PanelItemEditor", "编辑正文")
            visible: root.textEditAvailable({contentType: itemContextMenu.contentType})
            height: visible ? implicitHeight : 0
            enabled: itemContextMenu.itemId.length > 0
            onTriggered: root.requestItemEdit("text", {
                boardId: itemContextMenu.sourceBoardId, itemId: itemContextMenu.itemId
            }, itemContextMenu.returnFocusItem, false)
        }
        StyledMenuItem {
            objectName: "editItemColorMenuItem"
            menuIcon: "swatch"
            text: qsTranslate("PanelColorEditor", "编辑颜色")
            visible: itemContextMenu.contentType === tokens.contentTypeColor
            height: visible ? implicitHeight : 0
            enabled: itemContextMenu.itemId.length > 0
            onTriggered: {
                const boardId = itemContextMenu.sourceBoardId
                const itemId = itemContextMenu.itemId
                const previousFocus = itemContextMenu.returnFocusItem
                Qt.callLater(function() { colorEditorDialog.openColor(boardId, itemId, previousFocus) })
            }
        }
        StyledMenuItem {
            objectName: "copyCleanLinkMenuItem"
            menuIcon: "link"
            text: qsTr("复制干净链接")
            visible: itemContextMenu.contentType === tokens.contentTypeLink
            height: visible ? implicitHeight : 0
            enabled: !panel.linkActionPending && !!itemContextMenu.linkCapabilities.canCopyClean
            onTriggered: itemContextMenu.performLinkAction("copyClean")
        }
        StyledMenuItem {
            objectName: "copyLinkMarkdownMenuItem"
            menuIcon: "copy"
            text: qsTr("复制为 Markdown")
            visible: itemContextMenu.contentType === tokens.contentTypeLink
            height: visible ? implicitHeight : 0
            enabled: !panel.linkActionPending && !!itemContextMenu.linkCapabilities.canCopyMarkdown
            onTriggered: itemContextMenu.performLinkAction("copyMarkdown")
        }
        StyledMenuItem {
            objectName: "copyLinkTitleMenuItem"
            menuIcon: "text"
            text: qsTr("复制标题")
            visible: itemContextMenu.contentType === tokens.contentTypeLink
            height: visible ? implicitHeight : 0
            enabled: !panel.linkActionPending && !!itemContextMenu.linkCapabilities.canCopyTitle
            onTriggered: itemContextMenu.performLinkAction("copyTitle")
        }
        StyledMenuItem {
            objectName: "pasteLinkMarkdownMenuItem"
            menuIcon: "clipboard"
            text: qsTr("粘贴为 Markdown")
            visible: itemContextMenu.contentType === tokens.contentTypeLink
            height: visible ? implicitHeight : 0
            enabled: !panel.linkActionPending && !!itemContextMenu.linkCapabilities.canPasteMarkdown
            onTriggered: itemContextMenu.performLinkAction("pasteMarkdown")
        }
        StyledMenuItem {
            objectName: "pasteImageAsFileMenuItem"
            menuIcon: "clipboard"
            text: qsTr("作为文件粘贴")
            visible: itemContextMenu.contentType === tokens.contentTypeImage
            height: visible ? implicitHeight : 0
            enabled: itemContextMenu.itemId.length > 0 && !panel.linkActionPending
            onTriggered: panel.pasteImageAsFile(itemContextMenu.sourceBoardId, itemContextMenu.itemId)
        }
        StyledMenuItem {
            objectName: "copyImageAsFileMenuItem"
            menuIcon: "copy"
            text: qsTr("作为文件复制")
            visible: itemContextMenu.contentType === tokens.contentTypeImage
            height: visible ? implicitHeight : 0
            enabled: itemContextMenu.itemId.length > 0 && !panel.linkActionPending
            onTriggered: panel.copyImageAsFile(itemContextMenu.sourceBoardId, itemContextMenu.itemId)
        }
        StyledMenuItem {
            objectName: "rotateImageClockwiseMenuItem"
            menuIcon: "rotateRight"
            text: qsTr("顺时针旋转 90°")
            visible: itemContextMenu.contentType === tokens.contentTypeImage
            height: visible ? implicitHeight : 0
            enabled: itemContextMenu.canTransformImage
            onTriggered: itemContextMenu.transformImage("rotateClockwise")
        }
        StyledMenuItem {
            objectName: "rotateImageCounterclockwiseMenuItem"
            menuIcon: "rotateLeft"
            text: qsTr("逆时针旋转 90°")
            visible: itemContextMenu.contentType === tokens.contentTypeImage
            height: visible ? implicitHeight : 0
            enabled: itemContextMenu.canTransformImage
            onTriggered: itemContextMenu.transformImage("rotateCounterclockwise")
        }
        StyledMenuItem {
            objectName: "flipImageHorizontalMenuItem"
            menuIcon: "flipHorizontal"
            text: qsTr("水平翻转")
            visible: itemContextMenu.contentType === tokens.contentTypeImage
            height: visible ? implicitHeight : 0
            enabled: itemContextMenu.canTransformImage
            onTriggered: itemContextMenu.transformImage("flipHorizontal")
        }
        StyledMenuItem {
            objectName: "flipImageVerticalMenuItem"
            menuIcon: "flipVertical"
            text: qsTr("垂直翻转")
            visible: itemContextMenu.contentType === tokens.contentTypeImage
            height: visible ? implicitHeight : 0
            enabled: itemContextMenu.canTransformImage
            onTriggered: itemContextMenu.transformImage("flipVertical")
        }
        StyledMenuItem {
            id: undoItemEditMenuItem
            objectName: "undoItemEditMenuItem"
            menuIcon: "undo"
            shortcutHint: "Ctrl+Z"
            shortcutAction: "undo"
            text: itemContextMenu.contentType === tokens.contentTypeImage ? qsTr("撤销图片编辑")
                : itemContextMenu.contentType === tokens.contentTypeColor ? qsTr("撤销颜色编辑") : qsTr("撤销正文编辑")
            visible: root.textEditAvailable({contentType: itemContextMenu.contentType})
                || itemContextMenu.contentType === tokens.contentTypeImage
            height: visible ? implicitHeight : 0
            enabled: false
            onTriggered: root.requestItemEdit("undo", {
                boardId: itemContextMenu.sourceBoardId, itemId: itemContextMenu.itemId
            }, itemContextMenu.returnFocusItem, false)
        }
        StyledMenuItem {
            objectName: "saveItemToFileMenuItem"
            menuIcon: "save"
            text: qsTr("保存到文件")
            visible: itemContextMenu.contentType === tokens.contentTypeText
                || itemContextMenu.contentType === tokens.contentTypeImage
                || itemContextMenu.contentType === tokens.contentTypeRichText
            height: visible ? implicitHeight : 0
            enabled: itemContextMenu.itemId.length > 0
            onTriggered: {
                const boardId = itemContextMenu.sourceBoardId
                const itemId = itemContextMenu.itemId
                const previousFocus = itemContextMenu.returnFocusItem
                Qt.callLater(function() {
                    panel.saveBoardItemToFile(boardId, itemId)
                    if (root.visible && previousFocus) previousFocus.forceActiveFocus()
                })
            }
        }
        StyledMenuItem {
            objectName: "recognizeImageTextMenuItem"
            menuIcon: "scanText"
            text: qsTr("识别图片文字")
            visible: itemContextMenu.contentType === tokens.contentTypeImage
            height: visible ? implicitHeight : 0
            enabled: itemContextMenu.itemId.length > 0
            onTriggered: {
                const boardId = itemContextMenu.sourceBoardId
                const itemId = itemContextMenu.itemId
                const previousFocus = itemContextMenu.returnFocusItem
                Qt.callLater(function() { ocrResultDialog.openForItem(boardId, itemId, previousFocus) })
            }
        }
        StyledMenuItem {
            objectName: "expandedPreviewMenuItem"
            menuIcon: "preview"
            text: qsTr("预览")
            enabled: itemContextMenu.itemId.length > 0
            onTriggered: {
                const itemId = itemContextMenu.itemId
                const boardId = itemContextMenu.sourceBoardId
                const returnFocusItem = itemContextMenu.returnFocusItem
                Qt.callLater(function() {
                    expandedPreviewDialog.openForItem(boardId, itemId, returnFocusItem)
                })
            }
        }
        StyledMenuItem {
            objectName: "addItemsToPasteStackMenuItem"
            menuIcon: "stack"
            text: itemContextMenu.itemIds.length > 1
                ? qsTr("加入 Paste Stack（%1 项）").arg(itemContextMenu.itemIds.length)
                : qsTr("加入 Paste Stack")
            enabled: itemContextMenu.itemIds.length > 0
            onTriggered: {
                if (itemContextMenu.globalResult) panel.addSearchResultsToPasteStack(itemContextMenu.itemIds)
                else panel.addItemsToPasteStack(itemContextMenu.itemIds.map(function(entry) { return entry.itemId }))
            }
        }
        StyledMenuItem {
            objectName: "showSearchResultInBoard"
            menuIcon: "pin"
            shortcutHint: "Ctrl+G"
            shortcutAction: "locate"
            text: qsTr("前往来源看板")
            visible: root.hasSearchCriteria
            height: visible ? implicitHeight : 0
            onTriggered: {
                root.revealLocatedItem(panel.showSearchResultInBoard(
                    itemContextMenu.sourceBoardId, itemContextMenu.itemId))
            }
        }
        StyledMenuItem {
            objectName: "showSearchResultInHistory"
            menuIcon: "history"
            text: qsTr("前往历史记录")
            visible: root.hasSearchCriteria && panel.navigationBoards.some(function(board) {
                return board.boardId === itemContextMenu.sourceBoardId
                    && (board.kind === "favorites" || board.kind === "board")
            })
            height: visible ? implicitHeight : 0
            onTriggered: {
                root.revealLocatedItem(panel.showSearchResultInHistory(
                    itemContextMenu.sourceBoardId, itemContextMenu.itemId))
            }
        }
        StyledMenuSeparator {}
        readonly property var targetBoards: panel.navigationBoards.filter(function(board) {
            return board.kind === "board" && itemContextMenu.itemIds.some(function(entry) {
                return entry.boardId !== board.boardId
            })
        })
        StyledMenu {
            id: addItemToBoardMenu
            objectName: "addItemToBoardMenu"
            actionColumns: true
            title: itemContextMenu.itemIds.length > 1
                ? qsTr("加入到看板（%1 项）").arg(itemContextMenu.itemIds.length)
                : qsTr("加入到看板")
            enabled: itemContextMenu.targetBoards.length > 0
            Instantiator {
                model: itemContextMenu.targetBoards
                delegate: StyledMenuItem {
                    required property var modelData
                    objectName: "addItemToBoardMenuItem:" + modelData.boardId
                    menuIcon: "pin"
                    text: modelData.title
                    onTriggered: {
                        if (itemContextMenu.itemIds.length > 1)
                            panel.addItemsToBoard(itemContextMenu.itemIds.slice(), modelData.boardId)
                        else
                            panel.addItemToBoard(itemContextMenu.sourceBoardId,
                                itemContextMenu.itemId, modelData.boardId)
                    }
                }
                onObjectAdded: function(index, object) { addItemToBoardMenu.insertItem(index, object) }
                onObjectRemoved: function(index, object) { addItemToBoardMenu.removeItem(object) }
            }
        }
    }
    PanelMotion.AnimatedPopup {
        id: expandedPreviewDialog
        motionEnabled: tokens.motionEnabled
        objectName: "expandedPreviewDialog"
        parent: Overlay.overlay
        popupType: Popup.Window
        margins: -1
        readonly property rect workArea: root.localAvailableWorkArea
        readonly property real edgeMargin: Math.min(tokens.floatingMargin,
            Math.max(0, (workArea.width - 1) / 2), Math.max(0, (workArea.height - 1) / 2))
        readonly property real heightLimit: Math.max(1, Math.min(560, workArea.height - edgeMargin * 2))
        readonly property bool compact: heightLimit < 340 || width < 360
        readonly property int bodyInset: compact ? 10 : 16
        readonly property bool fitText: (kind === tokens.contentTypeText || kind === tokens.contentTypeRichText) && !hasImage
        readonly property bool pasteReferenceStyle: tokens.lightReferenceLayout && !compact
        property point anchorPoint: Qt.point(0, 0)
        implicitWidth: Math.max(1, Math.min(820, workArea.width - edgeMargin * 2))
        implicitHeight: fitText ? Math.min(heightLimit, Math.ceil(topPadding + bottomPadding + previewHeader.implicitHeight
            + previewMetadata.implicitHeight + 2 * previewLayout.spacing + 2 * bodyInset
            + Math.max(3 * expandedPreviewBody.font.pixelSize, expandedPreviewBody.contentHeight))) : heightLimit
        width: implicitWidth
        height: implicitHeight
        x: Math.max(workArea.x + edgeMargin, Math.min(workArea.x + workArea.width - edgeMargin - width,
            anchorPoint.x - width / 2))
        y: Math.max(workArea.y + edgeMargin, Math.min(workArea.y + workArea.height - edgeMargin - height,
            anchorPoint.y - height - tokens.floatingMargin))
        padding: tokens.floatingPadding
        modal: true
        dim: false
        focus: true
        closePolicy: Popup.CloseOnEscape
        property Item returnFocusItem: null
        readonly property var details: panel.expandedPreview || ({})
        readonly property int kind: details.contentType || 0
        readonly property string typeName: tokens.contentTypeName(kind)
        readonly property bool isLink: kind === tokens.contentTypeLink && !!details.linkUrl
        readonly property bool hasImage: !isLink && (!!details.imageUrl || !!details.originalImageUrl
            || !!details.imageLoading || !!details.imageError || kind === tokens.contentTypeImage)
        readonly property bool hasBody: expandedPreviewBody.text.length > 0

        function openForItem(boardId, itemId, previousFocus) {
            if (!itemId || !root.visible || !root.presentationVisible || root.popupOpen
                || toolbar.inputMethodComposing)
                return
            const opened = root.showingGlobalResults ? panel.openBoardExpandedPreview(boardId, itemId)
                : boardId === panel.selectedBoard && panel.openExpandedPreview(itemId)
            if (!opened) return
            anchorPoint = root.anchorForItem({boardId: boardId, itemId: itemId}, parent)
            returnFocusItem = previousFocus
            open()
        }
        function restoreFocus() {
            if (visible) return
            const previousFocus = returnFocusItem
            returnFocusItem = null
            root.restoreFloatingSurfaceFocus(previousFocus)
        }
        onOpened: {
            if (hasImage || isLink) closeExpandedPreviewButton.forceActiveFocus()
            else expandedPreviewBody.forceActiveFocus()
        }
        onClosed: {
            expandedPreviewImageViewer.resetView()
            panel.clearExpandedPreview()
            restoreFocus()
        }
        background: Rectangle {
            objectName: "expandedPreviewSurface"
            radius: tokens.floatingRadius
            color: expandedPreviewDialog.pasteReferenceStyle
                ? tokens.expandedPreviewSurface : tokens.floatingSurface
            border.width: 1
            border.color: expandedPreviewDialog.pasteReferenceStyle
                ? tokens.expandedPreviewBorder : tokens.floatingBorder
        }

        contentItem: ColumnLayout {
            id: previewLayout
            spacing: expandedPreviewDialog.compact ? 6 : 10
            RowLayout {
                id: previewHeader
                Layout.fillWidth: true
                Rectangle {
                    objectName: "expandedPreviewSwatch"
                    Layout.preferredWidth: 22
                    Layout.preferredHeight: 22
                    visible: expandedPreviewDialog.kind === tokens.contentTypeColor
                    radius: 5
                    color: expandedPreviewDialog.details.itemColor || "transparent"
                    border.color: tokens.cardBorder
                }
                Label {
                    objectName: "expandedPreviewTitle"
                    Layout.fillWidth: true
                    text: expandedPreviewDialog.details.title || qsTr("预览")
                    textFormat: Text.PlainText
                    elide: Text.ElideRight
                    color: tokens.ink
                    font.pixelSize: expandedPreviewDialog.compact ? tokens.titleSize : tokens.brandSize
                    font.weight: Font.Medium
                    leftPadding: 8
                }
                PanelMotion.Action {
                    id: closeExpandedPreviewButton
                    paletteTokens: tokens
                    objectName: "closeExpandedPreviewButton"
                    text: qsTr("关闭")
                    Layout.preferredHeight: expandedPreviewDialog.compact ? 28 : 34
                    horizontalPadding: 16
                    contentItem: Text {
                        text: closeExpandedPreviewButton.text
                        textFormat: Text.PlainText
                        font: closeExpandedPreviewButton.font
                        color: tokens.ink
                        horizontalAlignment: Text.AlignHCenter
                        verticalAlignment: Text.AlignVCenter
                    }
                    background: PanelMotion.Surface {
                        paletteTokens: tokens
                        pressed: closeExpandedPreviewButton.down
                        radius: height / 2
                        fillColor: closeExpandedPreviewButton.down ? tokens.toolbarPressed
                            : closeExpandedPreviewButton.hovered ? tokens.toolbarHover : tokens.control
                        outlineWidth: closeExpandedPreviewButton.visualFocus || tokens.highContrast ? 1 : 0
                        border.color: tokens.ink
                    }
                    onClicked: expandedPreviewDialog.close()
                }
            }
            Label {
                id: previewMetadata
                objectName: "expandedPreviewMetadata"
                Layout.fillWidth: true
                visible: !expandedPreviewDialog.hasImage || !expandedPreviewDialog.compact
                text: {
                    const details = expandedPreviewDialog.details
                    const time = details.copiedAt ? Qt.formatDateTime(details.copiedAt, "yyyy-MM-dd HH:mm") : ""
                    return [expandedPreviewDialog.typeName, details.sourceApp || qsTr("剪贴板"), time]
                        .filter(function(value) { return value.length > 0 }).join(" · ")
                }
                textFormat: Text.PlainText
                elide: Text.ElideRight
                color: tokens.muted
                font.pixelSize: tokens.smallSize
            }
            PanelScrollView {
                Layout.fillWidth: true
                Layout.fillHeight: true
                Layout.minimumHeight: 0
                visible: expandedPreviewDialog.isLink
                motionEnabled: tokens.motionEnabled
                clip: true
                contentWidth: availableWidth
                ScrollBar.horizontal.policy: ScrollBar.AlwaysOff
                PanelLinkPreview {
                    width: parent.width
                    tokens: root.presentationTokens
                    url: expandedPreviewDialog.details.linkUrl || ""
                    domain: expandedPreviewDialog.details.linkDomain || ""
                    title: expandedPreviewDialog.details.linkTitle || ""
                    faviconUrl: expandedPreviewDialog.details.linkFaviconUrl || ""
                    coverUrl: expandedPreviewDialog.isLink ? expandedPreviewDialog.details.imageUrl || "" : ""
                    enabled: !panel.linkActionPending
                    onActionRequested: function(action) {
                        const entry = expandedPreviewDialog.details
                        if (panel.performItemLinkAction(entry.boardId, entry.itemId, action)) expandedPreviewDialog.close()
                    }
                }
            }
            PanelImagePreview {
                id: expandedPreviewImageViewer
                Layout.fillWidth: true
                Layout.fillHeight: true
                Layout.preferredHeight: expandedPreviewDialog.availableHeight
                    * (expandedPreviewDialog.hasBody ? 0.62 : 1)
                Layout.minimumHeight: 0
                visible: expandedPreviewDialog.hasImage
                tokens: root.presentationTokens
                previewActive: expandedPreviewDialog.visible && visible
                itemKey: (expandedPreviewDialog.details.boardId || "") + "/"
                    + (expandedPreviewDialog.details.itemId || "")
                thumbnailUrl: expandedPreviewDialog.details.imageUrl || ""
                originalImageUrl: expandedPreviewDialog.details.originalImageUrl || ""
                imageLoading: !!expandedPreviewDialog.details.imageLoading
                imageError: expandedPreviewDialog.details.imageError || ""
                imageWidth: expandedPreviewDialog.details.imageWidth || 0
                imageHeight: expandedPreviewDialog.details.imageHeight || 0
            }
            Rectangle {
                objectName: "expandedPreviewBodySurface"
                Layout.fillWidth: true
                Layout.fillHeight: true
                Layout.preferredHeight: expandedPreviewDialog.availableHeight
                    * (expandedPreviewDialog.hasImage ? 0.28 : 1)
                Layout.minimumHeight: 0
                visible: !expandedPreviewDialog.isLink && (!expandedPreviewDialog.hasImage || expandedPreviewDialog.hasBody)
                radius: tokens.floatingInnerRadius
                color: expandedPreviewDialog.pasteReferenceStyle
                    ? tokens.expandedPreviewBody : tokens.card
                border.width: expandedPreviewDialog.pasteReferenceStyle || tokens.highContrast ? 1 : 0
                border.color: expandedPreviewDialog.pasteReferenceStyle
                    ? tokens.expandedPreviewBodyBorder : tokens.cardBorder
                PanelScrollView {
                    objectName: "expandedPreviewScrollView"
                    anchors.fill: parent
                    anchors.margins: Math.min(expandedPreviewDialog.bodyInset,
                        parent.width / 4, parent.height / 4)
                    motionEnabled: tokens.motionEnabled
                    clip: true
                    contentWidth: availableWidth
                    ScrollBar.horizontal.policy: ScrollBar.AlwaysOff
                    TextArea {
                        id: expandedPreviewBody
                        objectName: "expandedPreviewBody"
                        text: expandedPreviewDialog.details.body || ""
                        placeholderText: qsTr("没有可预览的正文")
                        textFormat: TextEdit.PlainText
                        wrapMode: TextEdit.Wrap
                        readOnly: true
                        selectByMouse: true
                        padding: 0
                        color: tokens.ink
                        placeholderTextColor: tokens.muted
                        font.family: tokens.uiFontFamily
                        font.pixelSize: expandedPreviewDialog.compact ? tokens.bodySize : tokens.cardBodySize
                        background: null
                        Accessible.name: qsTr("预览正文")
                    }
                }
            }
        }
    }
    PanelMotion.AnimatedDialog {
        id: pasteStackDialog
        motionEnabled: tokens.motionEnabled
        objectName: "pasteStackDialog"
        parent: Overlay.overlay
        anchors.centerIn: parent
        width: Math.min(520, root.width - 24)
        height: Math.min(430, root.height - 24)
        padding: root.shortPanel || narrow ? tokens.stackCompactPadding : tokens.stackPadding
        modal: true
        focus: true
        closePolicy: nativeEntryDragInProgress ? Popup.NoAutoClose
                                                : Popup.CloseOnEscape | Popup.CloseOnPressOutside
        readonly property bool narrow: width < 290
        property bool preserveQueueOnClose: false
        function detach() {
            preserveQueueOnClose = true
            close()
            panel.hidePanel()
            floatingStack.present()
        }
        onAboutToShow: floatingStack.dismiss()
        property bool nativeEntryDragInProgress: false
        function startEntryDrag(entryId, handle) {
            nativeEntryDragInProgress = true
            try {
                panel.startNativePasteStackEntryDrag(entryId, handle)
            } finally {
                nativeEntryDragInProgress = false
            }
        }
        onClosed: {
            if (!preserveQueueOnClose) panel.clearPasteStack()
            preserveQueueOnClose = false
            toolbar.forceSearchFocus()
        }
        background: Rectangle {
            objectName: "pasteStackDialogSurface"
            color: tokens.stackSurface
            radius: tokens.stackRadius
            border.color: tokens.stackSurfaceBorder
        }

        component StackButton: PanelMotion.Action {
            paletteTokens: tokens
            implicitWidth: Math.max(32, implicitContentWidth + leftPadding + rightPadding)
            implicitHeight: Math.max(28, implicitContentHeight + topPadding + bottomPadding)
            padding: 4
            horizontalPadding: 8
        }

        contentItem: ColumnLayout {
            spacing: root.shortPanel ? 4 : 8
            RowLayout {
                Layout.fillWidth: true
                Label {
                    objectName: "pasteStackTitle"
                    text: qsTr("Paste Stack（%1 项）").arg(panel.pasteStackCount)
                    color: tokens.ink
                    font.family: tokens.uiFontFamily
                    font.pixelSize: tokens.titleSize
                    font.weight: Font.Medium
                    Layout.fillWidth: true
                    elide: Text.ElideRight
                }
                StackButton {
                    objectName: "reversePasteStackButton"
                    text: qsTr("逆序")
                    enabled: panel.pasteStackCount > 1
                    onClicked: panel.reversePasteStack()
                }
                StackButton {
                    objectName: "undoPasteStackButton"
                    text: qsTr("撤销")
                    enabled: panel.pasteStackCanUndo
                    onClicked: panel.undoPasteStackConsumption()
                }
            }
            RowLayout {
                Layout.fillWidth: true
                StackButton {
                    objectName: "collectPasteStackButton"
                    text: panel.pasteStackCollecting ? qsTr("停止收集") : qsTr("开始收集")
                    highlighted: panel.pasteStackCollecting
                    onClicked: {
                        if (panel.pasteStackCollecting) {
                            panel.setPasteStackCollecting(false)
                        } else if (panel.setPasteStackCollecting(true)) {
                            pasteStackDialog.detach()
                        }
                    }
                }
                StackButton {
                    objectName: "stackTextModeButton"
                    text: [qsTr("跟随设置"), qsTr("纯文本"), qsTr("原格式")][panel.stackTextMode || 0]
                    onClicked: panel.stackTextMode = (panel.stackTextMode + 1) % 3
                }
                StackButton {
                    objectName: "detachStackButton"
                    text: qsTr("悬浮")
                    onClicked: pasteStackDialog.detach()
                }
            }
            ListView {
                id: pasteStackList
                objectName: "pasteStackList"
                Layout.fillWidth: true
                Layout.fillHeight: true
                clip: true
                spacing: 4
                model: panel.pasteStackModel
                currentIndex: count > 0 ? 0 : -1
                delegate: Rectangle {
                    required property int index
                    required property string entryId
                    required property string name
                    required property string previewText
                    width: pasteStackList.width
                    height: Math.max(48, rowLayout.implicitHeight + 8)
                    radius: tokens.stackRowRadius
                    color: index === pasteStackList.currentIndex ? tokens.navigationSelected : tokens.control
                    border.width: tokens.highContrast && index === pasteStackList.currentIndex ? 2 : 1
                    border.color: tokens.highContrast && index === pasteStackList.currentIndex
                        ? tokens.accent : tokens.cardBorder
                    RowLayout {
                        id: rowLayout
                        anchors.fill: parent
                        anchors.margins: 6
                        Rectangle {
                            visible: !!panel.nativeItemDragEnabled
                            Layout.preferredWidth: 24
                            Layout.fillHeight: true
                            color: stackDragHandle.containsMouse ? tokens.navigationSelected : "transparent"
                            radius: 4
                            border.width: tokens.highContrast
                                ? (stackDragHandle.pressed ? 2 : stackDragHandle.containsMouse ? 1 : 0) : 0
                            border.color: tokens.accent
                            Accessible.name: stackDragTip.text
                            PanelMotion.Hint {
                                id: stackDragTip
                                objectName: "pasteStackDragTip:" + entryId
                                paletteTokens: tokens
                                requested: stackDragHandle.containsMouse && !stackDragHandle.pressed
                                delay: 600
                                text: qsTr("拖动条目到其他应用")
                            }
                            Text {
                                anchors.centerIn: parent
                                text: "⋮⋮"
                                color: tokens.muted
                                font.family: tokens.uiFontFamily
                            }
                            MouseArea {
                                id: stackDragHandle
                                objectName: "pasteStackDragHandle:" + entryId
                                anchors.fill: parent
                                acceptedButtons: Qt.LeftButton
                                hoverEnabled: true
                                preventStealing: true
                                cursorShape: pressed ? Qt.ClosedHandCursor : Qt.OpenHandCursor
                                property point pressPosition: Qt.point(0, 0)
                                property string pressedEntryId: ""
                                onPressed: function(mouse) {
                                    pressPosition = Qt.point(mouse.x, mouse.y)
                                    pressedEntryId = entryId
                                }
                                onReleased: pressedEntryId = ""
                                onCanceled: pressedEntryId = ""
                                onPositionChanged: function(mouse) {
                                    if (!pressed || pressedEntryId.length === 0) return
                                    const distance = Math.abs(mouse.x - pressPosition.x)
                                                   + Math.abs(mouse.y - pressPosition.y)
                                    if (distance <= Qt.styleHints.startDragDistance) return

                                    const draggedEntryId = pressedEntryId
                                    pressedEntryId = ""
                                    // Leave MouseArea's event handler before handing off to QDrag.
                                    Qt.callLater(function() {
                                        if (stackDragHandle.pressed && draggedEntryId === entryId)
                                            pasteStackDialog.startEntryDrag(draggedEntryId, stackDragHandle)
                                    })
                                }
                            }
                        }
                        ColumnLayout {
                            Layout.fillWidth: true
                            spacing: 2
                            Text {
                                Layout.fillWidth: true
                                text: name
                                textFormat: Text.PlainText
                                color: tokens.ink
                                font.family: tokens.uiFontFamily
                                elide: Text.ElideRight
                                Accessible.name: name
                            }
                            Text {
                                Layout.fillWidth: true
                                text: previewText
                                textFormat: Text.PlainText
                                color: tokens.muted
                                font.family: tokens.uiFontFamily
                                font.pixelSize: tokens.smallSize
                                elide: Text.ElideRight
                                maximumLineCount: 1
                            }
                        }
                        StackButton {
                            objectName: "movePasteStackUpButton:" + entryId
                            text: "↑"
                            enabled: index > 0
                            Accessible.name: qsTr("上移")
                            onClicked: panel.movePasteStackEntry(index, index - 1)
                        }
                        StackButton {
                            objectName: "movePasteStackDownButton:" + entryId
                            text: "↓"
                            enabled: index + 1 < panel.pasteStackCount
                            Accessible.name: qsTr("下移")
                            onClicked: panel.movePasteStackEntry(index, index + 1)
                        }
                    }
                }
                Label {
                    parent: pasteStackList
                    anchors.centerIn: parent
                    visible: pasteStackList.count === 0
                    text: qsTr("Paste Stack 为空")
                    color: tokens.muted
                }
            }
            GridLayout {
                Layout.fillWidth: true
                columns: pasteStackDialog.narrow ? 2 : 5
                rowSpacing: 4
                StackButton {
                    objectName: "pasteNextFromStackButton"
                    text: panel.autoPasteEnabled ? qsTr("Paste Next") : qsTr("复制下一项")
                    Layout.fillWidth: pasteStackDialog.narrow
                    enabled: panel.pasteStackCount > 0
                    onClicked: {
                        if (!panel.pasteNextFromStack()) return
                        pasteStackDialog.preserveQueueOnClose = true
                        pasteStackDialog.close()
                    }
                }
                StackButton {
                    objectName: "pasteAllFromStackButton"
                    text: qsTr("Paste All")
                    Layout.fillWidth: pasteStackDialog.narrow
                    enabled: panel.pasteStackCount > 0 && panel.autoPasteEnabled
                    onClicked: {
                        if (!panel.pasteAllFromStack()) return
                        pasteStackDialog.preserveQueueOnClose = true
                        pasteStackDialog.close()
                    }
                }
                Item {
                    visible: !pasteStackDialog.narrow
                    Layout.fillWidth: true
                }
                StackButton {
                    objectName: "clearPasteStackButton"
                    text: qsTr("清空")
                    Layout.fillWidth: pasteStackDialog.narrow
                    enabled: panel.pasteStackCount > 0 || panel.pasteStackCollecting
                    onClicked: panel.clearPasteStack()
                }
                StackButton {
                    objectName: "closePasteStackButton"
                    text: qsTr("关闭")
                    Layout.fillWidth: pasteStackDialog.narrow
                    onClicked: pasteStackDialog.close()
                }
            }
        }
    }
    PanelMotion.AnimatedDialog {
        id: archivedBoardsDialog
        motionEnabled: tokens.motionEnabled
        font.family: tokens.uiFontFamily
        font.pixelSize: tokens.bodySize
        objectName: "archivedBoardsDialog"
        parent: Overlay.overlay
        anchors.centerIn: parent
        width: Math.min(360, root.width - 16)
        height: Math.min(implicitHeight, root.height - 16)
        padding: tokens.formPadding
        modal: true
        focus: true
        closePolicy: Popup.CloseOnEscape | Popup.CloseOnPressOutside
        property bool attempted: false
        onOpened: attempted = false
        onClosed: {
            if (createBoardDialog.visible) boardTitle.forceActiveFocus()
            else toolbar.forceSearchFocus()
        }
        background: Rectangle {
            objectName: "archivedBoardsSurface"
            color: tokens.formSurface
            radius: tokens.formRadius
            border.color: tokens.formSurfaceBorder
        }
        contentItem: ColumnLayout {
            spacing: 10
            Label {
                text: qsTr("归档看板")
                color: tokens.ink
                font.pixelSize: tokens.titleSize
                font.weight: Font.Medium
            }
            ListView {
                id: archivedBoardsList
                objectName: "archivedBoardsList"
                Layout.fillWidth: true
                Layout.preferredHeight: Math.min(contentHeight, Math.max(48, root.height - 160))
                Layout.minimumHeight: Math.min(count * 44, 44)
                clip: true
                model: panel.archivedBoards
                spacing: 4
                delegate: RowLayout {
                    required property var modelData
                    width: archivedBoardsList.width
                    height: 40
                    spacing: 8
                    Rectangle {
                        Layout.preferredWidth: 16
                        Layout.preferredHeight: 16
                        radius: 8
                        color: modelData.color
                        border.color: tokens.cardBorder
                    }
                    Label {
                        objectName: "archivedBoardTitle:" + modelData.boardId
                        Layout.fillWidth: true
                        text: modelData.title
                        textFormat: Text.PlainText
                        color: tokens.ink
                        elide: Text.ElideRight
                    }
                    PanelMotion.Action {
                        paletteTokens: tokens
                        objectName: "restoreBoard:" + modelData.boardId
                        text: qsTr("恢复")
                        Layout.preferredHeight: 28
                        onClicked: {
                            archivedBoardsDialog.attempted = true
                            panel.restoreBoard(modelData.boardId)
                        }
                    }
                }
            }
            Label {
                objectName: "archivedBoardsStatus"
                Layout.fillWidth: true
                visible: archivedBoardsDialog.attempted && panel.status.length > 0
                text: panel.status
                textFormat: Text.PlainText
                color: tokens.error
                font.pixelSize: tokens.smallSize
                wrapMode: Text.Wrap
                maximumLineCount: 2
                elide: Text.ElideRight
            }
        }
        Connections {
            target: panel
            function onNavigationBoardsChanged() {
                if (archivedBoardsDialog.visible && panel.archivedBoards.length === 0)
                    archivedBoardsDialog.close()
            }
        }
    }
    onMotionEnabledChanged: {
        if (!motionEnabled) completeProgrammaticLocation()
        if (panelLayer) panelLayer.updateMotion(motionEnabled)
        if (!motionEnabled && !presentationVisible) panel.completeAnimatedHide()
    }
    onPresentationVisibleChanged: {
        if (panelLayer) panelLayer.updateMotion(motionEnabled)
        if (!presentationVisible) {
            numberHints = false
            if (clipboardSettings && clipboardSettings.visible) clipboardSettings.close()
            if (motionSettings && motionSettings.visible) motionSettings.close()
            if (itemEditorDialog && itemEditorDialog.visible) itemEditorDialog.close()
            if (expandedPreviewDialog && expandedPreviewDialog.visible) expandedPreviewDialog.close()
        }
    }
    Connections {
        target: panel.itemModel
        function onRowsInserted() { root.scheduleSelectionPrune() }
        function onRowsRemoved() { root.scheduleSelectionPrune() }
        function onRowsMoved() { root.scheduleSelectionPrune() }
        function onModelReset() { root.scheduleSelectionPrune() }
        function onLayoutChanged() { root.scheduleSelectionPrune() }
        function onDataChanged(topLeft, bottomRight, roles) {
            if (typeof panel.selectionChangeNeedsPrune !== "function"
                || panel.selectionChangeNeedsPrune(roles))
                root.scheduleSelectionPrune()
        }
    }
    Connections {
        target: panel
        ignoreUnknownSignals: true
        function onMotionSettingsRequested() { root.showMotionSettings() }
        function onClipboardSettingsRequested() { root.showClipboardSettings() }
        function onInteractionMotionChanged() {
            if (!panel.interactionMotion) root.completeProgrammaticLocation()
        }
        function onFloatingStackRequested() {
            if (pasteStackDialog.visible) pasteStackDialog.detach()
            else floatingStack.present()
        }
        function onBoardChanged() {
            root.clearSelectedItems()
            toolbar.refreshSourceOptions()
        }
        function onSearchChanged() { root.clearSelectedItems() }
        function onSearchFiltersChanged() {
            root.clearSelectedItems()
            if (!toolbar.activeSourceOptions.some(option => option.value === panel.searchSourceApp))
                toolbar.refreshSourceOptions()
        }
        function onGlobalSearchEnabledChanged() {
            root.clearSelectedItems()
            toolbar.refreshSourceOptions()
        }
        function onNavigationBoardsChanged() {
            if (root.showingGlobalResults) root.clearSelectedItems()
            toolbar.refreshSourceOptions()
        }
        function onPresentationVisibilityChanged() {
            if (!panel.presentationVisible) {
                root.clearSelectedItems()
            }
        }
    }
    Item {
    id: panelLayer
    objectName: "panelLayer"
    anchors.fill: parent
    enabled: root.presentationVisible
    scale: root.panelAnimationStyle === 3 ? 0.96 + 0.04 * opacity : 1
    transformOrigin: Item.Bottom
    function updateMotion(animate) {
        if (!opacityAnimation) return
        opacityAnimation.stop()
        opacityAnimation.to = !root.motionEnabled || root.presentationVisible ? 1 : 0
        if (animate && opacity !== opacityAnimation.to && (root.visible || root.presentationVisible))
            opacityAnimation.start()
        else opacity = opacityAnimation.to
    }
    Component.onCompleted: updateMotion(false)
    NumberAnimation {
        id: opacityAnimation
        target: panelLayer
        property: "opacity"
        duration: panel.motionDuration
        easing.type: Easing.OutCubic
        onFinished: if (!root.presentationVisible && panelLayer.opacity === 0) panel.completeAnimatedHide()
    }
    Loader {
        anchors.fill: panelSurface
        anchors.margins: 0
        // Windows clips the native window to the same rounded extent as panelSurface.
        active: Qt.platform.os !== "windows" && !tokens.highContrast
            && GraphicsInfo.api !== GraphicsInfo.Software
        sourceComponent: standardShadow
        Component {
            id: standardShadow
            RectangularShadow {
                radius: tokens.panelRadius
                blur: 6
                offset: Qt.vector2d(0, 2)
                color: "#30000000"
            }
        }
    }
    Rectangle {
        id: panelSurface
        objectName: "panelSurface"
        anchors.fill: parent
        anchors.margins: Qt.platform.os === "windows"
            ? 0 : Math.min(tokens.shadowInset, root.width / 8, root.height / 8)
        radius: Math.min(tokens.panelRadius, width / 2, height / 2)
        color: tokens.mainPanelSurface
        border.width: 1
        border.color: tokens.mainPanelSurfaceBorder
    }
    MouseArea {
        id: resizeHandle
        objectName: "quickPanelResizeHandle"
        anchors.top: parent.top
        anchors.left: panelSurface.left
        anchors.right: panelSurface.right
        height: panelContent.y
        acceptedButtons: Qt.LeftButton
        hoverEnabled: true
        cursorShape: Qt.SizeVerCursor
        property real pressGlobalY: 0
        property int pressPanelHeight: 0
        onPressed: function(mouse) {
            pressGlobalY = mapToGlobal(mouse.x, mouse.y).y
            pressPanelHeight = root.height
        }
        onPositionChanged: function(mouse) {
            if (pressed) {
                const globalY = mapToGlobal(mouse.x, mouse.y).y
                panel.resizePanelHeight(Math.round(pressPanelHeight + pressGlobalY - globalY))
            }
        }
    }
    Rectangle {
        objectName: "quickPanelResizeGrip"
        anchors.horizontalCenter: panelSurface.horizontalCenter
        anchors.top: panelSurface.top
        anchors.topMargin: Math.max(0, (panelContent.y - panelSurface.y - height) / 2)
        width: Math.min(32, panelSurface.width)
        height: Math.min(3, Math.max(0, panelContent.y - panelSurface.y))
        radius: height / 2
        color: gripTint.value
        opacity: gripReveal.value
        PanelMotion.Tint {
            id: gripTint
            motionEnabled: tokens.motionEnabled
            destination: resizeHandle.pressed ? tokens.accent : tokens.muted
        }
        PanelMotion.Amount {
            id: gripReveal
            motionEnabled: tokens.motionEnabled
            destination: resizeHandle.containsMouse || resizeHandle.pressed ? 1 : 0
        }
    }
    ColumnLayout {
        id: panelContent
        objectName: "panelContent"
        transform: Translate { y: root.panelAnimationStyle === 2 ? 8 * (1 - panelLayer.opacity) : 0 }
        anchors.fill: panelSurface
        anchors.margins: Math.min(root.compactContentLayout ? 10 : tokens.panelPadding, panelSurface.width / 8, panelSurface.height / 8)
        anchors.topMargin: Math.min(root.compactContentLayout ? 10 : tokens.panelTopPadding, panelSurface.width / 8, panelSurface.height / 8)
        anchors.bottomMargin: Math.min(root.compactContentLayout ? 10 : tokens.panelBottomPadding, panelSurface.width / 8, panelSurface.height / 8)
        spacing: root.compactContentLayout ? 8 : tokens.panelSectionGap
        PanelToolbar {
            id: toolbar
            Layout.fillWidth: true
            Layout.preferredHeight: root.compactContentLayout ? 36 : tokens.toolbarHeight
            Layout.minimumHeight: 0
            tokens: root.presentationTokens
            navigationBoards: panel.navigationBoards
            selectedBoard: panel.selectedBoard
            searchFiltersAvailable: root.searchFiltersAvailable
            typeOptions: panel.searchTypeOptions || []
            periodOptions: panel.searchPeriodOptions || []
            boardOptions: panel.searchBoardOptions || []
            searchBoards: panel.searchBoards || []
            searchStartDate: panel.searchStartDate || ""
            searchEndDate: panel.searchEndDate || ""
            contentType: panel.searchType || 0
            sourceApp: panel.searchSourceApp || ""
            period: panel.searchPeriod || 0
            filtersActive: !!panel.searchFiltersActive
            globalSearchEnabled: !!panel.globalSearchEnabled
            onSearchTextChanged: ++root.locatedItemGeneration
            onSelectionInputPendingChanged: ++root.locatedItemGeneration
            onBoardSelected: function(boardId) {
                root.clearSelectedItems()
                if ((panel.searchBoards || []).length) panel.setSearchBoards([])
                if (panel.globalSearchEnabled) panel.setGlobalSearchEnabled(false)
                panel.selectBoard(boardId)
            }
            onSearchCommitted: function(text) { panel.setSearch(text) }
            onFiltersChanged: function(type, app, period) { panel.setSearchFilters(type, app, period) }
            onBoardFiltersChanged: function(boards) { panel.setSearchBoards(boards) }
            onDateRangeChanged: function(start, end) {
                panel.setCustomSearchDateRange(start, end)
            }
            onClearSearchFiltersRequested: panel.clearSearchFilters()
            onSourceOptionsRequested: function() { toolbar.sourceOptions = panel.searchSourceOptions() }
            onGlobalSearchRequested: function(enabled) {
                if ((panel.searchBoards || []).length) panel.setSearchBoards([])
                panel.setGlobalSearchEnabled(enabled)
            }
            PanelMotion.Action {
                id: queueShortcut
                objectName: "openStackShortcut"
                anchors.right: parent.right
                anchors.verticalCenter: parent.verticalCenter
                width: toolbar.pillHeight
                height: width
                visible: toolbar.width - toolbar.rowWidth >= 2 * (width + 8)
                paletteTokens: root.presentationTokens
                Accessible.name: qsTr("粘贴队列")
                PanelMotion.Hint {
                    objectName: "openStackTip"
                    paletteTokens: tokens
                    requested: queueShortcut.hovered && !queueShortcut.down
                    delay: 550
                    text: qsTr("粘贴队列（%1 项）").arg(panel.pasteStackCount || 0)
                }
                padding: Math.max(4, (width - toolbar.iconSize) / 2)
                contentItem: PanelIcon { name: "stack"; color: panel.pasteStackCollecting ? tokens.accent : tokens.muted }
                background: PanelMotion.Surface {
                    paletteTokens: root.presentationTokens
                    pressed: queueShortcut.down
                    radius: height / 2
                    fillColor: queueShortcut.hovered ? tokens.toolbarHover : "transparent"
                }
                onClicked: pasteStackDialog.open()
            }
            onSearchExpansionRequested: toolbar.searchRequested = true
            onSearchReturnRequested: function(text) {
                // An IME commit can reach the field before its deferred search update.
                if (text !== panel.searchQuery) panel.setSearch(text)
                if (!root.hasSearchCriteria) {
                    root.pasteSelectedOrCurrent(false)
                    return
                }
                cards.forceLayout()
                if (cards.count === 0) return
                if (cards.currentIndex < 0 || cards.currentIndex >= cards.count)
                    cards.currentIndex = 0
                root.scrollToRow(cards.currentIndex, true)
                cards.forceActiveFocus()
            }
            onPasteRequested: function(plainText) { root.pasteSelectedOrCurrent(plainText) }
            onMoveToCards: cards.forceActiveFocus()
            onHorizontalNavigateRequested: function(delta, extendSelection) {
                if (root.popupOpen) return
                cards.forceActiveFocus()
                root.moveSelection(delta, extendSelection)
            }
            onCreateBoardRequested: createBoardDialog.open()
            onEditBoardRequested: function(boardId,position) {
                boardContextMenu.boardId=boardId
                boardContextMenu.returnFocusItem = root.activeFocusItem
                const mapped=boardContextMenu.parent.mapFromItem(toolbar,position.x,position.y)
                boardContextMenu.popup(mapped.x,mapped.y)
            }
            onItemDropped: function(sourceBoardId,itemId,targetBoardId) {
                panel.addItemToBoard(sourceBoardId,itemId,targetBoardId)
            }
        }
        Item {
            id: cardListSlot
            objectName: "cardListSlot"
            Layout.fillWidth: true
            Layout.fillHeight: true
            Layout.minimumHeight: 1

            // Give the view a two-DIP safety band on every side.  The view
            // keeps its original geometry while this item owns the final
            // clipping boundary for the card's outer selection stroke.
            Item {
                id: clipListViewport
                objectName: "clipListViewport"
                readonly property real selectionOutset: tokens.lightReferenceLayout ? 2 : 0
                anchors.fill: parent
                anchors.margins: -selectionOutset
                clip: true

                ListView {
                    id: cards
                    objectName: "clipList"
                    Layout.fillWidth: true
                    Layout.fillHeight: true
                    orientation: ListView.Horizontal
                    spacing: tokens.cardGap
                    anchors.fill: parent
                    anchors.margins: clipListViewport.selectionOutset
                    anchors.bottomMargin: clipListViewport.selectionOutset + 12
                    clip: false
                    model: panel.itemModel
                    currentIndex: count > 0 ? 0 : -1
                    highlightFollowsCurrentItem: false
                    boundsBehavior: Flickable.StopAtBounds
                    flickDeceleration: 2400
                    maximumFlickVelocity: 3200
                    property real wheelTargetX: 0
                    function scrollCardsByWheel(pixelDelta, angleDelta) {
                        const maxX = Math.max(cards.originX, cards.originX + cards.contentWidth - cards.width)
                        if (maxX <= cards.originX) return false
                        const hasPixel = pixelDelta && (pixelDelta.x !== 0 || pixelDelta.y !== 0)
                        let delta = 0
                        if (hasPixel) {
                            const raw = pixelDelta.x !== 0 ? pixelDelta.x : pixelDelta.y
                            delta = -raw
                        } else if (angleDelta && (angleDelta.x !== 0 || angleDelta.y !== 0)) {
                            const raw = angleDelta.x !== 0 ? angleDelta.x : angleDelta.y
                            const step = Math.max(120, Math.round(cards.width * 0.28))
                            delta = -(raw / 120.0) * step
                        } else {
                            return false
                        }
                        const base = wheelScrollAnimation.running ? cards.wheelTargetX : cards.contentX
                        const next = Math.max(cards.originX, Math.min(maxX, base + delta))
                        root.cancelProgrammaticLocation()
                        if (tokens.motionEnabled && !hasPixel) {
                            cards.wheelTargetX = next
                            wheelScrollAnimation.stop()
                            wheelScrollAnimation.to = next
                            wheelScrollAnimation.start()
                        } else {
                            wheelScrollAnimation.stop()
                            cards.wheelTargetX = next
                            cards.contentX = next
                        }
                        return true
                    }
                    onDraggingChanged: if (dragging) {
                        wheelScrollAnimation.stop()
                        root.cancelProgrammaticLocation()
                    }
                    TapHandler {
                        acceptedButtons: Qt.AllButtons
                        onPressedChanged: if (pressed) {
                            wheelScrollAnimation.stop()
                            root.cancelProgrammaticLocation()
                        }
                    }
                    WheelHandler {
                        target: null
                        blocking: false
                        onWheel: function(event) {
                            if (cards.scrollCardsByWheel(event.pixelDelta, event.angleDelta))
                                event.accepted = true
                            else
                                event.accepted = false
                        }
                    }
                    WheelHandler {
                        orientation: Qt.Horizontal
                        target: null
                        blocking: false
                        onWheel: function(event) {
                            if (cards.scrollCardsByWheel(event.pixelDelta, event.angleDelta))
                                event.accepted = true
                            else
                                event.accepted = false
                        }
                    }
                    NumberAnimation {
                        id: wheelScrollAnimation
                        objectName: "cardWheelScrollAnimation"
                        target: cards
                        property: "contentX"
                        duration: 140
                        easing.type: Easing.OutCubic
                    }
                    NumberAnimation {
                        id: locationAnimation
                        objectName: "cardLocationAnimation"
                        target: cards
                        property: "contentX"
                        easing.type: Easing.OutCubic
                        onFinished: root.programmaticLocationIdentity = null
                    }
                    add: Transition {
                        enabled: tokens.motionEnabled
                        PropertyAction { property: "showTransition"; value: true }
                        NumberAnimation {
                            property: "transitionOpacity"
                            from: 0
                            to: 1
                            duration: panel.motionDuration
                            easing.type: Easing.OutCubic
                        }
                        NumberAnimation {
                            property: "transitionOffset"
                            from: 18
                            to: 0
                            duration: panel.motionDuration
                            easing.type: Easing.OutCubic
                        }
                    }
                    remove: Transition {
                        id: cardRemoveTransition
                        enabled: tokens.motionEnabled
                        PropertyAction { property: "showTransition"; value: true }
                        PropertyAction { property: "leaving"; value: true }
                        NumberAnimation {
                            property: "transitionOpacity"
                            from: cardRemoveTransition.ViewTransition.item.opacity
                            to: 0
                            duration: panel.motionDuration
                            easing.type: Easing.InCubic
                        }
                        NumberAnimation {
                            property: "transitionOffset"
                            from: cardRemoveTransition.ViewTransition.item.visibleOffset
                            to: cardRemoveTransition.ViewTransition.item.visibleOffset - 18
                            duration: panel.motionDuration
                            easing.type: Easing.InCubic
                        }
                    }
                    displaced: Transition {
                        id: cardDisplacedTransition
                        enabled: tokens.motionEnabled
                        PropertyAction { property: "showTransition"; value: true }
                        NumberAnimation {
                            property: "transitionOffset"
                            from: cardDisplacedTransition.ViewTransition.item.x
                                + cardDisplacedTransition.ViewTransition.item.visibleOffset
                                - cardDisplacedTransition.ViewTransition.destination.x
                            to: 0
                            duration: panel.motionDuration
                            easing.type: Easing.OutCubic
                        }
                        NumberAnimation {
                            property: "transitionOpacity"
                            from: cardDisplacedTransition.ViewTransition.item.opacity
                            to: 1
                            duration: panel.motionDuration
                            easing.type: Easing.OutCubic
                        }
                    }
                    ScrollBar.horizontal: PanelScrollBar {
                        id: horizontalBar
                        objectName: "clipListHorizontalScrollBar"
                        parent: clipListViewport
                        x: cards.x
                        y: cards.y + cards.height + 4
                        width: cards.width
                        height: 8
                        policy: ScrollBar.AsNeeded
                        motionEnabled: tokens.motionEnabled
                        onPressedChanged: if (pressed) root.cancelProgrammaticLocation()
                    }
                    function pasteFromKey(event) {
                        if (toolbar.inputMethodComposing || (root.selectedItemIds.length === 0 && count === 0))
                        return
                        event.accepted = true
                        if (event.isAutoRepeat && root.hasSearchCriteria
                        && (event.modifiers & ~Qt.KeypadModifier) === Qt.NoModifier)
                        return
                        root.pasteSelectedOrCurrent((event.modifiers & Qt.ShiftModifier) !== 0)
                    }
                    Keys.onReturnPressed: function(event) { pasteFromKey(event) }
                    Keys.onEnterPressed: function(event) { pasteFromKey(event) }
                    onActiveFocusChanged: if (!activeFocus) root.numberHints = false
                    Keys.onReleased: function(event) {
                        if (event.key === root.numberKey && !event.isAutoRepeat) root.numberHints = false
                    }
                    Keys.onPressed: function(event) {
                        if (activeFocus && (event.key === Qt.Key_Home || event.key === Qt.Key_End
                        || event.key === Qt.Key_PageUp || event.key === Qt.Key_PageDown)) {
                            root.cancelProgrammaticLocation()
                            if (event.key === Qt.Key_Home) currentIndex = 0
                            else if (event.key === Qt.Key_End) currentIndex = count - 1
                            else {
                                const currentCard = itemAtIndex(currentIndex)
                                const pageSize = currentCard
                                    ? Math.max(1, Math.floor(width / Math.max(1, currentCard.width + spacing)) - 1) : 1
                                currentIndex = event.key === Qt.Key_PageUp
                                    ? Math.max(0, currentIndex - pageSize)
                                    : Math.min(count - 1, currentIndex + pageSize)
                            }
                            root.setSelectionCurrent(panel.selectionEntries(), currentIndex)
                            event.accepted = true
                            return
                        }
                        if (event.key === root.numberKey && activeFocus && !toolbar.selectionInputPending && !root.popupOpen) {
                            root.numberHints = true
                            event.accepted = true
                            return
                        }
                        const editAction = event.key === Qt.Key_F2 && event.modifiers === Qt.NoModifier ? "rename"
                        : event.key === Qt.Key_E && event.modifiers === Qt.ControlModifier ? "text"
                        : event.key === Qt.Key_Z && event.modifiers === Qt.ControlModifier ? "undo" : ""
                        if (editAction) {
                            event.accepted = true
                            if (!event.isAutoRepeat)
                            root.requestItemEdit(editAction, root.keyboardItemTarget(true), root.activeFocusItem, true)
                            return
                        }
                        if (event.key === Qt.Key_Left || event.key === Qt.Key_Right) {
                            event.accepted = true
                            if (event.modifiers === Qt.NoModifier || event.modifiers === Qt.ShiftModifier)
                            root.moveSelection(event.key === Qt.Key_Left ? -1 : 1,
                            event.modifiers === Qt.ShiftModifier)
                            return
                        }
                        if (event.key === Qt.Key_A && event.modifiers === Qt.ControlModifier) {
                            event.accepted = true
                            root.selectAllItems()
                            return
                        }
                        if (!activeFocus || toolbar.inputMethodComposing || root.popupOpen)
                        return
                        if (event.key === Qt.Key_Space && event.modifiers === Qt.NoModifier) {
                            event.accepted = true
                            if (!event.isAutoRepeat) {
                                const entry = root.resultAt(currentIndex)
                                expandedPreviewDialog.openForItem(entry.boardId, entry.itemId, root.activeFocusItem)
                            }
                            return
                        }
                        if (toolbar.selectionInputPending || !(event.modifiers & root.numberModifier)
                        || (event.modifiers & ~(root.numberModifier | Qt.ShiftModifier)))
                        return
                        const index = event.key - Qt.Key_1
                        if (index < 0 || index > 8 || index >= count) return
                        event.accepted = true
                        if (!event.isAutoRepeat) root.pasteEntry(root.resultAt(index), (event.modifiers & Qt.ShiftModifier) !== 0)
                    }
                    delegate: ClipboardCard {
                        id: cardDelegate
                        required property var model
                        required property int index
                        entry: model
                        property bool showTransition: false
                        property bool leaving: false
                        property real transitionOffset: 0
                        property real transitionOpacity: 1
                        readonly property real visibleOffset: showTransition ? transitionOffset : 0
                        transform: Translate { x: cardDelegate.visibleOffset }
                        opacity: showTransition ? transitionOpacity : leaving ? 0 : 1
                        enabled: !leaving
                        onMotionEnabledChanged: if (!motionEnabled) showTransition = false
                        onIndexChanged: {
                            if (!showTransition || leaving || index < 0) return
                            const left = cards.contentX - clipListViewport.selectionOutset
                            const right = cards.contentX + cards.width + clipListViewport.selectionOutset
                            if (x + Math.max(0, visibleOffset) + width <= left
                                || x + Math.min(0, visibleOffset) >= right)
                                showTransition = false
                        }
                        Rectangle {
                            objectName: "pasteNumberHint:" + index
                            anchors.top: parent.top
                            anchors.right: parent.right
                            anchors.margins: 10
                            z: 50
                            width: 26
                            height: 26
                            radius: 8
                            color: tokens.accent
                            border.color: tokens.highlightedText
                            visible: opacity > 0
                            opacity: root.numberHints && index < 9 && cards.activeFocus && !root.popupOpen && !toolbar.selectionInputPending ? 1 : 0
                            Behavior on opacity { enabled: tokens.motionEnabled; NumberAnimation { duration: 100 } }
                            Text { anchors.centerIn: parent; text: index + 1; color: tokens.highlightedText; font.weight: Font.DemiBold }
                        }
                        textFallbackIconUrl: root.textFallbackIconUrl
                        textFallbackIconAccent: root.textFallbackIconAccent
                        displayTimeMs: root.displayTimeMs
                        sourceBoardId: model.resultBoardId || panel.selectedBoard
                        sourceBoardTitle: {
                            if (!root.showingGlobalResults) return ""
                            const board = panel.navigationBoards.find(function(value) { return value.boardId === sourceBoardId })
                            return board ? board.title : ""
                        }
                        multiSelected: root.selectionIndex(sourceBoardId, stableId) >= 0
                        selectionEnabled: root.canChangeSelection(false)
                        compact: root.height < 320
                        reorderEnabled: !root.showingGlobalResults && root.boardKind === "board"
                        nativeDragEnabled: !!panel.nativeItemDragEnabled
                        tokens: root.presentationTokens
                        current: ListView.isCurrentItem
                        keyboardFocused: cards.activeFocus
                        width: Math.min(tokens.cardWidth, cards.width,
                        Math.max(tokens.cardMinimumWidth, cards.height))
                        height: Math.max(1, cards.height)
                        function requestCardPreview() {
                            if (root.showingGlobalResults) panel.prepareBoardPreview(sourceBoardId, stableId)
                            else panel.preparePreview(stableId)
                        }
                        Component.onCompleted: requestCardPreview()
                        onStableIdChanged: requestCardPreview()
                        onSourceBoardIdChanged: requestCardPreview()
                        onChosen: root.chooseSelectionItem(sourceBoardId, stableId)
                        onSelectionToggleRequested: function(itemId) {
                            root.toggleSelectedItem(sourceBoardId, itemId)
                        }
                        onSelectionRangeRequested: function(itemId) { root.selectRangeItem(sourceBoardId, itemId) }
                        onActivated: root.pasteEntry({boardId: sourceBoardId, itemId: stableId}, false)
                        onExternalDragRequested: function(boardId, itemId) { panel.startNativeItemDrag(boardId, itemId) }
                        onReorderRequested: function(itemId,targetItemId,before) {
                            if (root.boardKind === "board")
                            panel.moveItemWithinBoard(panel.selectedBoard,itemId,targetItemId,before)
                        }
                        onContextMenuRequested: function(itemId,position,sourceItem) {
                            itemContextMenu.sourceBoardId=sourceBoardId
                            itemContextMenu.itemId=itemId
                            itemContextMenu.contentType = model.contentType
                            itemContextMenu.globalResult=root.showingGlobalResults
                            itemContextMenu.itemIds=root.selectionIndex(sourceBoardId, itemId)>=0
                            ? root.selectedItemIds.slice() : [{boardId: sourceBoardId, itemId: itemId}]
                            itemContextMenu.returnFocusItem = root.activeFocusItem
                            const mapped=itemContextMenu.parent.mapFromItem(sourceItem,position.x,position.y)
                            itemContextMenu.popup(mapped.x,mapped.y)
                        }
                    }
                    PanelEmptyState {
                        parent: cards
                        anchors.fill: parent
                        visible: cards.count === 0
                        tokens: root.presentationTokens
                        searching: root.hasSearchCriteria
                        boardKind: root.boardKind
                        loading: panel.loading
                        onClearSearch: {
                            if (root.searchFiltersAvailable) panel.clearSearchCriteria()
                            toolbar.searchRequested = false
                            toolbar.clearSearch()
                        }
                    }
                }
            }
        }
        Label {
            objectName: "panelStatus"
            visible: panel.status.length > 0
            Layout.fillWidth: true
            text: panel.status
            textFormat: Text.PlainText
            color: panel.statusIsError ? tokens.error : tokens.muted
            font.pixelSize: tokens.smallSize
            wrapMode: Text.Wrap
            maximumLineCount: 2
            elide: Text.ElideRight
            Accessible.role: Accessible.StaticText
        }
    }
    }
}
