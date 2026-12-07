// input: Safe navigation metadata, selected board and shared panel tokens.
// output: Toolbar intents and read-only search synchronization/IME state for input gates.
// pos: P02b compact Paste-style search and navigation, no data publication.
// update: Keep qml/README.md and tests/quick/README.md in sync.
import QtQuick
import QtQuick.Controls.Basic

Item {
    id: toolbar
    objectName: "panelToolbar"
    required property var navigationBoards
    required property string selectedBoard
    required property var tokens
    property int pasteStackCount: 0
    property bool searchRequested: false
    readonly property bool searchExpanded: searchRequested || search.text.length > 0
        || search.preeditText.length > 0 || search.inputMethodComposing
    readonly property bool inputMethodComposing: search.inputMethodComposing
    readonly property bool selectionInputPending: search.inputMethodComposing || search.preeditText.length > 0
    readonly property string searchText: search.text
    readonly property string selectedBoardTitle: {
        for (let i = 0; i < navigationBoards.length; ++i)
            if (navigationBoards[i].boardId === selectedBoard) return navigationBoards[i].title
        return ""
    }
    readonly property string selectedBoardKind: {
        for (let i = 0; i < navigationBoards.length; ++i)
            if (navigationBoards[i].boardId === selectedBoard) return navigationBoards[i].kind
        return ""
    }
    readonly property bool compactToolbar: width <= 240
    readonly property real toolbarGap: compactToolbar ? 4 : tokens.toolbarGap
    readonly property real navigationButtonPadding: compactToolbar ? 8 : 14
    readonly property real navigationButtonSpacing: compactToolbar ? 4 : 8
    readonly property int pillHeight: compactToolbar ? 32 : tokens.toolbarPillHeight
    readonly property int iconSize: compactToolbar ? 18 : tokens.toolbarIconSize
    readonly property int textSize: compactToolbar ? tokens.bodySize : tokens.toolbarTextSize
    readonly property int boardDotSize: compactToolbar ? 9 : 11
    readonly property int trailingButtonCount: createTextButton.visible ? 3 : 2
    readonly property real selectedBoardButtonWidth: selectedBoardTitleMetrics.width
        + 2 * navigationButtonPadding + navigationButtonSpacing
        + (selectedBoardKind === "history" ? toolbar.iconSize : boardDotSize) + 2
    readonly property real searchMinimumWidth: search.text.length > 0
        || search.preeditText.length > 0 || search.inputMethodComposing
        ? search.leftPadding + search.rightPadding + toolbar.iconSize
        : toolbar.pillHeight
    readonly property real searchWidth: searchExpanded
        ? Math.max(searchMinimumWidth, Math.min(tokens.searchMaximumWidth, width * 0.43,
            Math.max(toolbar.pillHeight, width - Math.min(selectedBoardButtonWidth, width * 0.5)
                - trailingButtonCount * toolbar.pillHeight - (trailingButtonCount + 1) * toolbarGap)))
        : toolbar.pillHeight
    readonly property real availableNavigationWidth: Math.max(0,
        width - searchWidth - trailingButtonCount * toolbar.pillHeight
            - (trailingButtonCount + 1) * toolbarGap)
    signal boardSelected(string boardId)
    signal searchCommitted(string text)
    signal searchReturnRequested(string text)
    signal pasteRequested(bool plainText)
    signal moveToCards()
    signal createBoardRequested()
    signal createTextItemRequested()
    signal pasteStackRequested()
    signal editBoardRequested(string boardId, point position)
    signal itemDropped(string sourceBoardId, string itemId, string targetBoardId)
    implicitHeight: tokens.toolbarHeight

    function forceSearchFocus() { search.forceActiveFocus() }
    function clearSearch() { search.clear(); searchCommitted(""); search.forceActiveFocus() }
    function revealCurrentBoard() {
        // Deferred layout changes must not scroll back away from Tab focus.
        for (let i = 0; i < navigationBoards.length; ++i) {
            const button = navigation.itemAtIndex(i)
            if (button && button.activeFocus) {
                navigation.positionViewAtIndex(i, ListView.Contain)
                return
            }
        }
        for (let i = 0; i < navigationBoards.length; ++i) {
            if (navigationBoards[i].boardId === selectedBoard) {
                navigation.positionViewAtIndex(i, ListView.Contain)
                break
            }
        }
    }
    onSelectedBoardChanged: Qt.callLater(revealCurrentBoard)
    Component.onCompleted: Qt.callLater(revealCurrentBoard)

    TextMetrics {
        id: selectedBoardTitleMetrics
        text: toolbar.selectedBoardTitle
        font.family: toolbar.tokens.uiFontFamily
        font.pixelSize: toolbar.textSize
        font.weight: Font.Medium
    }

    Row {
        id: contentRow
        objectName: "toolbarContentRow"
        anchors.centerIn: parent
        spacing: toolbar.toolbarGap
        TextField {
            id: search
            objectName: "searchField"
            anchors.verticalCenter: parent.verticalCenter
            width: toolbar.searchWidth
            height: toolbar.pillHeight
            font.family: toolbar.tokens.uiFontFamily
            font.pixelSize: toolbar.textSize
            color: toolbar.tokens.ink
            placeholderText: toolbar.searchExpanded ? qsTr("搜索已载入条目") : ""
            placeholderTextColor: toolbar.tokens.muted
            selectByMouse: true
            focus: true
            leftPadding: toolbar.pillHeight
            rightPadding: clearSearch.visible ? clearSearch.width + 4 : 8
            topPadding: 0
            bottomPadding: 0
            cursorVisible: activeFocus && toolbar.searchExpanded
            hoverEnabled: true
            Accessible.name: qsTr("搜索剪贴板已载入条目")
            background: Rectangle {
                radius: height / 2
                color: toolbar.tokens.highContrast || toolbar.searchExpanded
                    ? toolbar.tokens.searchBackground : "transparent"
                border.width: toolbar.tokens.highContrast
                    ? (search.activeFocus ? 2 : search.hovered ? 1 : 0)
                    : search.activeFocus && (search.focusReason === Qt.TabFocusReason
                        || search.focusReason === Qt.BacktabFocusReason) ? 1 : 0
                border.color: toolbar.tokens.accent
            }
            PanelIcon {
                anchors.left: parent.left
                anchors.leftMargin: (toolbar.pillHeight - width) / 2
                anchors.verticalCenter: parent.verticalCenter
                size: toolbar.iconSize
                color: toolbar.tokens.ink
                name: "search"
            }
            TapHandler {
                onTapped: { toolbar.searchRequested = true; toolbar.forceSearchFocus() }
            }
            function commitSearch() {
                if (!inputMethodComposing) toolbar.searchCommitted(text)
            }
            onTextChanged: commitSearch()
            onInputMethodComposingChanged: if (!inputMethodComposing) Qt.callLater(commitSearch)
            function acceptSearchKey(event) {
                event.accepted = true
                if (inputMethodComposing) return
                const modifiers = event.modifiers & ~Qt.KeypadModifier
                if (modifiers === Qt.NoModifier)
                    toolbar.searchReturnRequested(text)
                else
                    toolbar.pasteRequested((modifiers & Qt.ShiftModifier) !== 0)
            }
            Keys.onReturnPressed: function(event) { acceptSearchKey(event) }
            Keys.onEnterPressed: function(event) { acceptSearchKey(event) }
            Keys.onDownPressed: function(event) {
                event.accepted = true
                if (!inputMethodComposing) toolbar.moveToCards()
            }
            Button {
                id: clearSearch
                objectName: "clearSearchButton"
                anchors.right: parent.right
                anchors.rightMargin: 2
                anchors.verticalCenter: parent.verticalCenter
                width: 28
                height: 28
                visible: search.text.length > 0
                enabled: !search.inputMethodComposing
                focusPolicy: Qt.TabFocus
                hoverEnabled: true
                Accessible.name: qsTr("清除搜索")
                contentItem: PanelIcon {
                    name: "clear"
                    color: toolbar.tokens.muted
                    size: toolbar.iconSize
                    opacity: clearSearch.enabled ? 1 : toolbar.tokens.disabledOpacity
                }
                padding: 5
                background: Rectangle {
                    radius: height / 2
                    color: toolbar.tokens.highContrast ? toolbar.tokens.control
                        : clearSearch.down ? toolbar.tokens.toolbarPressed
                        : clearSearch.hovered ? toolbar.tokens.toolbarHover : "transparent"
                    border.width: toolbar.tokens.highContrast
                        ? (clearSearch.down || clearSearch.activeFocus ? 2 : clearSearch.hovered ? 1 : 0)
                        : clearSearch.visualFocus ? 1 : 0
                    border.color: toolbar.tokens.accent
                }
                onClicked: { search.text = ""; toolbar.searchRequested = false; toolbar.forceSearchFocus() }
            }
        }
        ListView {
            id: navigation
            objectName: "boardNavigation"
            anchors.verticalCenter: parent.verticalCenter
            // Defer measurement so delegate relayout during model publication
            // cannot synchronously feed the viewport width back into itself.
            property real measuredContentWidth: toolbar.availableNavigationWidth
            function measureContent() { measuredContentWidth = contentWidth }
            width: Math.min(toolbar.availableNavigationWidth, measuredContentWidth)
            height: toolbar.pillHeight
            orientation: ListView.Horizontal
            spacing: toolbar.toolbarGap
            // Buffer against the last deferred content measurement so clipped
            // boards can participate in the Tab chain without feeding the
            // ListView's contentWidth back into its own layout synchronously.
            cacheBuffer: Math.max(toolbar.availableNavigationWidth, measuredContentWidth)
            clip: true
            boundsBehavior: Flickable.StopAtBounds
            model: toolbar.navigationBoards
            Component.onCompleted: Qt.callLater(measureContent)
            onWidthChanged: Qt.callLater(toolbar.revealCurrentBoard)
            onContentWidthChanged: { Qt.callLater(measureContent); Qt.callLater(toolbar.revealCurrentBoard) }
            delegate: Button {
                id: boardButton
                required property var modelData
                objectName: "boardButton:" + modelData.boardId
                width: Math.min(implicitWidth, toolbar.availableNavigationWidth)
                height: toolbar.pillHeight
                leftPadding: toolbar.navigationButtonPadding
                rightPadding: toolbar.navigationButtonPadding
                topPadding: 0
                bottomPadding: 0
                spacing: toolbar.navigationButtonSpacing
                checkable: true
                autoExclusive: true
                checked: toolbar.selectedBoard === modelData.boardId
                property bool dropTargeted: false
                enabled: !search.inputMethodComposing
                focusPolicy: Qt.TabFocus
                hoverEnabled: true
                text: modelData.title
                Accessible.name: text
                ToolTip {
                    id: boardTip
                    visible: boardButton.hovered
                    delay: 600
                    text: boardButton.text
                    font.family: toolbar.tokens.uiFontFamily
                    contentItem: Text {
                        text: boardTip.text
                        textFormat: Text.PlainText
                        font: boardTip.font
                        wrapMode: Text.Wrap
                        color: boardTip.palette.toolTipText
                    }
                }
                contentItem: Row {
                    spacing: boardButton.spacing
                    opacity: boardButton.enabled ? 1 : toolbar.tokens.disabledOpacity
                    PanelIcon {
                        visible: boardButton.modelData.kind === "history"
                        anchors.verticalCenter: parent.verticalCenter
                        size: toolbar.iconSize
                        color: toolbar.tokens.ink
                        name: "history"
                    }
                    Rectangle {
                        visible: boardButton.modelData.kind !== "history"
                        anchors.verticalCenter: parent.verticalCenter
                        width: toolbar.boardDotSize; height: toolbar.boardDotSize; radius: width / 2
                        color: boardButton.modelData.color
                    }
                    Text {
                        id: boardTitle
                        width: Math.max(0, boardButton.availableWidth - (boardButton.modelData.kind === "history"
                            ? toolbar.iconSize : toolbar.boardDotSize) - boardButton.spacing)
                        anchors.verticalCenter: parent.verticalCenter
                        text: boardButton.text
                        textFormat: Text.PlainText
                        font.family: toolbar.tokens.uiFontFamily
                        font.pixelSize: toolbar.textSize
                        font.weight: boardButton.checked ? Font.Medium : Font.Normal
                        color: toolbar.tokens.ink
                        elide: Text.ElideRight
                    }
                }
                // Keep a small rasterization margin so a selected title whose
                // measured width lands on a fractional pixel is not marked
                // truncated at the compact navigation boundary.
                implicitWidth: boardTitle.implicitWidth + leftPadding + rightPadding + spacing
                    + (modelData.kind === "history" ? toolbar.iconSize : toolbar.boardDotSize) + 2
                background: Rectangle {
                    objectName: "boardButtonBackground:" + boardButton.modelData.boardId
                    radius: height / 2
                    color: toolbar.tokens.highContrast ? toolbar.tokens.control
                        : boardButton.dropTargeted ? toolbar.tokens.navigationSelected
                        : boardButton.down ? toolbar.tokens.toolbarPressed
                        : boardButton.checked ? toolbar.tokens.navigationSelected
                        : boardButton.hovered ? toolbar.tokens.toolbarHover : "transparent"
                    border.width: toolbar.tokens.highContrast
                        ? (boardButton.dropTargeted || boardButton.down || boardButton.checked
                            || boardButton.activeFocus ? 2 : boardButton.hovered ? 1 : 0)
                        : boardButton.dropTargeted ? 2 : boardButton.visualFocus ? 1 : 0
                    border.color: toolbar.tokens.accent
                    Rectangle {
                        objectName: "boardKeyboardFocusRing:" + boardButton.modelData.boardId
                        anchors.fill: parent
                        anchors.margins: 4
                        radius: Math.max(0, parent.radius - 4)
                        color: "transparent"
                        border.width: 1
                        border.color: toolbar.tokens.ink
                        visible: toolbar.tokens.highContrast && boardButton.checked && boardButton.visualFocus
                    }
                }
                TapHandler {
                    objectName: "boardContextClickHandler:" + boardButton.modelData.boardId
                    enabled: !search.inputMethodComposing
                    acceptedButtons: Qt.RightButton
                    onTapped: function(eventPoint) {
                        const position = boardButton.mapToItem(toolbar,
                            eventPoint.position.x, eventPoint.position.y)
                        toolbar.editBoardRequested(boardButton.modelData.boardId, position)
                    }
                }
                DropArea {
                    objectName: "boardDropArea:" + boardButton.modelData.boardId
                    anchors.fill: parent
                    enabled: boardButton.enabled && boardButton.modelData.kind === "board"
                    keys: ["mpaste-card"]
                    onEntered: function(drag) {
                        if (!drag.source || drag.source.sourceBoardId === boardButton.modelData.boardId)
                            return
                        boardButton.dropTargeted = true
                        drag.acceptProposedAction()
                    }
                    onExited: boardButton.dropTargeted = false
                    onDropped: function(drag) {
                        boardButton.dropTargeted = false
                        if (!drag.source || drag.source.sourceBoardId === boardButton.modelData.boardId)
                            return
                        toolbar.itemDropped(drag.source.sourceBoardId, drag.source.stableId,
                            boardButton.modelData.boardId)
                        drag.acceptProposedAction()
                    }
                }
                onActiveFocusChanged: if (activeFocus) Qt.callLater(toolbar.revealCurrentBoard)
                onClicked: { toolbar.boardSelected(modelData.boardId); toolbar.forceSearchFocus() }
            }
        }
        Button {
            id: createTextButton
            objectName: "createTextItemButton"
            anchors.verticalCenter: parent.verticalCenter
            visible: toolbar.width >= 480
            width: toolbar.pillHeight
            height: toolbar.pillHeight
            enabled: !search.inputMethodComposing
            focusPolicy: Qt.TabFocus
            hoverEnabled: true
            padding: (width - toolbar.iconSize) / 2
            Accessible.name: qsTranslate("PanelItemEditor", "新建文本")
            ToolTip {
                visible: createTextButton.hovered
                delay: 600
                text: qsTranslate("PanelItemEditor", "新建文本")
                font.family: toolbar.tokens.uiFontFamily
            }
            contentItem: PanelIcon {
                name: "file"
                color: toolbar.tokens.muted
                size: toolbar.iconSize
                opacity: createTextButton.enabled ? 1 : toolbar.tokens.disabledOpacity
            }
            background: Rectangle {
                radius: height / 2
                color: toolbar.tokens.highContrast ? toolbar.tokens.control
                    : createTextButton.down ? toolbar.tokens.toolbarPressed
                    : createTextButton.hovered ? toolbar.tokens.toolbarHover : "transparent"
                border.width: toolbar.tokens.highContrast
                    ? (createTextButton.down || createTextButton.activeFocus ? 2 : createTextButton.hovered ? 1 : 0)
                    : createTextButton.visualFocus ? 1 : 0
                border.color: toolbar.tokens.accent
            }
            onClicked: toolbar.createTextItemRequested()
        }
        Button {
            id: createButton
            objectName: "createBoardButton"
            anchors.verticalCenter: parent.verticalCenter
            width: toolbar.pillHeight
            height: toolbar.pillHeight
            focusPolicy: Qt.TabFocus
            hoverEnabled: true
            padding: (width - toolbar.iconSize) / 2
            Accessible.name: qsTr("新建看板")
            ToolTip {
                visible: createButton.hovered
                delay: 600
                text: qsTr("新建看板")
                font.family: toolbar.tokens.uiFontFamily
            }
            contentItem: Text {
                text: "+"
                font.family: toolbar.tokens.uiFontFamily
                font.pixelSize: 24
                color: toolbar.tokens.muted
                horizontalAlignment: Text.AlignHCenter
                verticalAlignment: Text.AlignVCenter
            }
            background: Rectangle {
                radius: height / 2
                color: toolbar.tokens.highContrast ? toolbar.tokens.control
                    : createButton.down ? toolbar.tokens.toolbarPressed
                    : createButton.hovered ? toolbar.tokens.toolbarHover : "transparent"
                border.width: toolbar.tokens.highContrast
                    ? (createButton.down || createButton.activeFocus ? 2 : createButton.hovered ? 1 : 0)
                    : createButton.visualFocus ? 1 : 0
                border.color: toolbar.tokens.accent
            }
            onClicked: toolbar.createBoardRequested()
        }
        Button {
            id: pasteStackButton
            objectName: "pasteStackButton"
            anchors.verticalCenter: parent.verticalCenter
            width: toolbar.pillHeight
            height: toolbar.pillHeight
            focusPolicy: Qt.TabFocus
            hoverEnabled: true
            padding: 4
            Accessible.name: qsTr("Paste Stack，%1 项").arg(toolbar.pasteStackCount)
            ToolTip {
                visible: pasteStackButton.hovered
                delay: 600
                text: qsTr("Paste Stack（%1 项）").arg(toolbar.pasteStackCount)
                font.family: toolbar.tokens.uiFontFamily
            }
            contentItem: Item {
                PanelIcon {
                    anchors.centerIn: parent
                    size: toolbar.iconSize
                    color: toolbar.tokens.ink
                    name: "clipboard"
                }
                Rectangle {
                    anchors.right: parent.right
                    anchors.top: parent.top
                    width: Math.max(14, countLabel.implicitWidth + 6)
                    height: 14
                    radius: 7
                    color: toolbar.tokens.accent
                    visible: toolbar.pasteStackCount > 0
                    Text {
                        id: countLabel
                        anchors.centerIn: parent
                        text: toolbar.pasteStackCount > 99 ? "99+" : toolbar.pasteStackCount
                        font.family: toolbar.tokens.uiFontFamily
                        font.pixelSize: 9
                        color: toolbar.tokens.highContrast ? toolbar.tokens.highlightedText : toolbar.tokens.surface
                    }
                }
            }
            background: Rectangle {
                radius: height / 2
                color: toolbar.tokens.highContrast ? toolbar.tokens.control
                    : pasteStackButton.down ? toolbar.tokens.toolbarPressed
                    : pasteStackButton.hovered ? toolbar.tokens.toolbarHover : "transparent"
                border.width: toolbar.tokens.highContrast
                    ? (pasteStackButton.down || pasteStackButton.activeFocus ? 2 : pasteStackButton.hovered ? 1 : 0)
                    : pasteStackButton.visualFocus ? 1 : 0
                border.color: toolbar.tokens.accent
            }
            onClicked: toolbar.pasteStackRequested()
        }
    }
}
