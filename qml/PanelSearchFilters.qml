// input: Quick search filter values, option labels, theme tokens and the inline search width.
// output: Selected condition chips and one compact, keyboard-accessible filter popup.
// pos: Search capsule controls; matching remains in the C++ result proxy.
// update: Keep qml/README.md in sync.
import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts

Item {
    id: filters
    required property var tokens
    required property var typeOptions
    required property var sourceOptions
    required property var periodOptions
    property var boardOptions: []
    property var searchBoards: []
    property string startDate: ""
    property string endDate: ""
    required property int contentType
    required property string sourceApp
    required property int period
    required property bool filtersActive
    required property bool globalSearchEnabled
    required property string searchText
    property bool searchFiltersAvailable: false
    property bool inputPending: false
    property bool expanded: true
    property real tokenStart: 32
    property real actionSize: 28
    property real minimumQuerySpace: 44
    property string popupPage: "menu"
    property var optionModel: []
    readonly property alias popup: filterPopup
    readonly property bool popupOpen: filterPopup.visible || dateRangeDialog.visible
    readonly property bool clearButtonVisible: searchText.length > 0
    readonly property real actionInset: (searchFiltersAvailable ? actionSize + 4 : 0)
        + (clearButtonVisible ? actionSize + 4 : 0)
    readonly property real trailingInset: actionInset + (suggestionButton.visible ? suggestionButton.width + 4 : 0)
    readonly property var suggestion: {
        const query = searchText.trim().toLowerCase()
        if (!searchFiltersAvailable || inputPending || !query) return null
        const aliases = ["", "text", "link", "image", "rich text", "file", "color", "office"]
        for (const option of typeOptions) {
            if (option.value && option.value !== contentType
                && (option.label.toLowerCase().startsWith(query) || aliases[option.value] === query))
                return {action: "type", value: option.value, label: qsTr("类型 · %1").arg(option.label)}
        }
        for (const option of periodOptions) {
            if (option.value && option.value !== 9 && option.value !== period && option.label.toLowerCase().startsWith(query))
                return {action: "period", value: option.value, label: qsTr("时间 · %1").arg(option.label)}
        }
        for (const option of boardOptions) {
            if (!searchBoards.includes(option.value) && option.label.toLowerCase().startsWith(query))
                return {action: "board", value: option.value, label: qsTr("看板 · %1").arg(option.label)}
        }
        for (const option of sourceOptions) {
            if (option.value && option.value !== sourceApp && option.label.toLowerCase().startsWith(query))
                return {action: "source", value: option.value, label: qsTr("来源 · %1").arg(option.label)}
        }
        return null
    }
    readonly property bool typeActive: contentType !== 0
    readonly property bool sourceActive: sourceApp.length > 0
    readonly property bool periodActive: period !== 0
    readonly property bool boardsActive: searchBoards.length > 0
    readonly property int activeTokenCount: (typeActive ? 1 : 0)
        + (sourceActive ? 1 : 0) + (periodActive ? 1 : 0) + (boardsActive ? 1 : 0)
    readonly property real naturalTokenWidth: (typeActive ? typeToken.implicitWidth : 0)
        + (sourceActive ? sourceToken.implicitWidth : 0)
        + (periodActive ? periodToken.implicitWidth : 0)
        + (boardsActive ? boardToken.implicitWidth : 0)
        + Math.max(0, activeTokenCount - 1) * tokenRow.spacing
    readonly property real tokenViewportWidth: Math.min(naturalTokenWidth,
        Math.max(0, width - tokenStart - trailingInset - minimumQuerySpace))
    readonly property real focusedTokenWidth: Math.max(
        typeToken.activeFocus ? typeToken.width : 0,
        sourceToken.activeFocus ? sourceToken.width : 0,
        periodToken.activeFocus ? periodToken.width : 0,
        boardToken.activeFocus ? boardToken.width : 0)
    readonly property real textInputInset: tokenStart
        + (tokenViewportWidth > 0 ? tokenViewportWidth + 8 : 0)
    signal filtersChanged(int contentType, string sourceApp, int period)
    signal boardFiltersChanged(var boardIds)
    signal dateRangeChanged(string startDate, string endDate)
    signal clearRequested()
    signal clearSearchRequested()
    signal sourceOptionsRequested()
    signal globalSearchRequested(bool enabled)
    signal searchExpansionRequested()
    signal suggestionAccepted()

    function labelFor(options, value, fallback) {
        for (let index = 0; index < options.length; ++index) {
            if (options[index].value == value) return options[index].label
        }
        return fallback
    }
    function validIsoDate(value) {
        if (!/^\d{4}-\d{2}-\d{2}$/.test(value)) return false
        const parts = value.split("-")
        const date = new Date(Date.UTC(Number(parts[0]), Number(parts[1]) - 1, Number(parts[2])))
        return date.getUTCFullYear() === Number(parts[0])
            && date.getUTCMonth() === Number(parts[1]) - 1
            && date.getUTCDate() === Number(parts[2])
    }
    function optionsForPage(page) {
        if (page === "type") {
            const rows = [{action: "back", label: qsTr("返回筛选"), enabled: true}]
            for (let index = 0; index < typeOptions.length; ++index) {
                const option = typeOptions[index]
                rows.push({action: "type", value: option.value, label: option.label,
                    selected: option.value == contentType, enabled: true})
            }
            return rows
        }
        if (page === "source") {
            const rows = [{action: "back", label: qsTr("返回筛选"), enabled: true}]
            for (let index = 0; index < sourceOptions.length; ++index) {
                const option = sourceOptions[index]
                rows.push({action: "source", value: option.value, label: option.label,
                    selected: option.value === sourceApp, enabled: true})
            }
            return rows
        }
        if (page === "boards") {
            const rows = [{action: "back", label: qsTr("返回筛选"), enabled: true}]
            for (let index = 0; index < boardOptions.length; ++index) {
                const option = boardOptions[index]
                rows.push({action: "board", value: option.value, label: option.label,
                    selected: searchBoards.indexOf(option.value) >= 0, enabled: true})
            }
            return rows
        }
        const rows = []
        if (suggestion) rows.push({action: "suggestion", label: suggestion.label, enabled: true})
        for (let index = 0; index < periodOptions.length; ++index) {
            const option = periodOptions[index]
            rows.push({action: "period", value: option.value, label: option.label,
                selected: option.value == period, enabled: true})
        }
        rows.push({action: "typePage", label: qsTr("内容类型"), enabled: true})
        rows.push({action: "sourcePage", label: qsTr("来源应用"), enabled: true})
        rows.push({action: "boardsPage", label: searchBoards.length
            ? qsTr("指定看板（%1）").arg(searchBoards.length) : qsTr("指定看板"), enabled: boardOptions.length > 0})
        rows.push({action: "global", label: qsTr("搜索所有看板"),
            selected: globalSearchEnabled, enabled: true})
        rows.push({action: "clearFilters", label: qsTr("清除筛选"),
            enabled: filtersActive})
        return rows
    }
    function positionPopup() {
        const target = filterPopup.parent
        if (!target || !filterButton) return
        const point = filterButton.mapToItem(target, 0, filterButton.height)
        filterPopup.x = Math.max(8, Math.min(target.width - filterPopup.width - 8,
            point.x + filterButton.width - filterPopup.width))
        filterPopup.y = Math.max(8, Math.min(target.height - filterPopup.height - 8, point.y + 4))
    }
    function openPopup(page) {
        if (inputPending) return
        searchExpansionRequested()
        popupPage = page
        if (page === "menu" || page === "source") sourceOptionsRequested()
        optionModel = optionsForPage(popupPage)
        positionPopup()
        filterPopup.open()
        Qt.callLater(function() {
            if (!filterPopup.visible) return
            optionList.forceActiveFocus()
            optionList.currentIndex = selectedOptionIndex()
        })
    }
    function selectedOptionIndex() {
        for (let index = 0; index < optionModel.length; ++index) {
            if (optionModel[index].selected) return index
        }
        return 0
    }
    function revealToken(token) {
        if (!token || tokenViewport.width <= 0) return
        if (token.x < tokenViewport.contentX) tokenViewport.contentX = token.x
        else if (token.x + token.width > tokenViewport.contentX + tokenViewport.width)
            tokenViewport.contentX = token.x + token.width - tokenViewport.width
    }
    function activateOption(option, checkedValue) {
        if (inputPending || !option || option.enabled === false) return
        if (option.action === "suggestion") {
            const match = suggestion
            if (!match) return
            filterPopup.close()
            if (match.action === "board") boardFiltersChanged(searchBoards.concat([match.value]))
            else activateOption(match)
            suggestionAccepted()
        } else if (option.action === "period") {
            if (option.value === 9) {
                filterPopup.close()
                dateRangeDialog.open()
                return
            }
            filtersChanged(contentType, sourceApp, option.value)
            filterPopup.close()
        } else if (option.action === "type") {
            filtersChanged(option.value, sourceApp, period)
            filterPopup.close()
        } else if (option.action === "source") {
            filtersChanged(contentType, option.value, period)
            filterPopup.close()
        } else if (option.action === "board") {
            const next = searchBoards.slice()
            const index = next.indexOf(option.value)
            if (index >= 0) next.splice(index, 1)
            else next.push(option.value)
            boardFiltersChanged(next)
            optionModel = optionsForPage("boards")
        } else if (option.action === "boardsPage") {
            openPopup("boards")
        } else if (option.action === "typePage") {
            openPopup("type")
        } else if (option.action === "sourcePage") {
            openPopup("source")
        } else if (option.action === "global") {
            globalSearchRequested(typeof checkedValue === "boolean" ? checkedValue : !globalSearchEnabled)
            filterPopup.close()
        } else if (option.action === "clearFilters") {
            clearRequested()
            filterPopup.close()
        } else if (option.action === "back") {
            openPopup("menu")
        }
    }

    Flickable {
        id: tokenViewport
        objectName: "searchFilterTokens"
        x: filters.tokenStart
        width: filters.tokenViewportWidth
        height: filters.height
        visible: filters.activeTokenCount > 0 && width > 0
        clip: true
        contentWidth: tokenRow.implicitWidth
        contentHeight: height
        flickableDirection: Flickable.HorizontalFlick
        boundsBehavior: Flickable.StopAtBounds
        Row {
            id: tokenRow
            height: filters.height
            spacing: 4

            component FilterChip: Button {
                id: chip
                required property string filterPage
                required property string accessibleLabel
                required property var paletteTokens
                height: filters.height - 8
                enabled: !filters.inputPending
                leftPadding: 8
                rightPadding: 8
                topPadding: 2
                bottomPadding: 2
                implicitWidth: Math.min(132, Math.max(42, contentItem.implicitWidth + 16))
                focusPolicy: Qt.TabFocus
                hoverEnabled: true
                Accessible.name: accessibleLabel
                contentItem: Text {
                    text: chip.text
                    textFormat: Text.PlainText
                    color: chip.paletteTokens.ink
                    font.family: chip.paletteTokens.uiFontFamily
                    font.pixelSize: chip.paletteTokens.bodySize
                    font.weight: Font.Medium
                    elide: Text.ElideRight
                    horizontalAlignment: Text.AlignHCenter
                    verticalAlignment: Text.AlignVCenter
                }
                background: PanelMotion.Surface {
                    paletteTokens: chip.paletteTokens
                    pressed: chip.down
                    radius: height / 2
                    fillColor: chip.paletteTokens.highContrast ? chip.paletteTokens.control
                        : chip.down ? chip.paletteTokens.toolbarPressed
                        : chip.hovered ? chip.paletteTokens.toolbarHover
                        : chip.paletteTokens.searchBackground
                    outlineWidth: chip.paletteTokens.highContrast
                        ? (chip.activeFocus || chip.down ? 2 : 1)
                        : chip.visualFocus ? 1 : 0
                    border.color: chip.paletteTokens.accent
                }
                onActiveFocusChanged: if (activeFocus) Qt.callLater(function() { filters.revealToken(chip) })
                onClicked: filters.openPopup(filterPage)
            }

            FilterChip {
                id: typeToken
                objectName: "searchTypeFilter"
                visible: filters.typeActive
                text: filters.labelFor(filters.typeOptions, filters.contentType, qsTr("类型"))
                filterPage: "type"
                accessibleLabel: qsTr("内容类型筛选：%1").arg(text)
                paletteTokens: filters.tokens
            }
            FilterChip {
                id: sourceToken
                objectName: "searchSourceFilter"
                visible: filters.sourceActive
                text: filters.labelFor(filters.sourceOptions, filters.sourceApp, filters.sourceApp)
                filterPage: "source"
                accessibleLabel: qsTr("来源应用筛选：%1").arg(text)
                paletteTokens: filters.tokens
            }
            FilterChip {
                id: periodToken
                objectName: "searchPeriodFilter"
                visible: filters.periodActive
                text: filters.period === 9 && filters.startDate && filters.endDate
                    ? filters.startDate + " – " + filters.endDate
                    : filters.labelFor(filters.periodOptions, filters.period, qsTr("时间"))
                filterPage: "menu"
                accessibleLabel: qsTr("复制时间筛选：%1").arg(text)
                paletteTokens: filters.tokens
            }
            FilterChip {
                id: boardToken
                objectName: "searchBoardFilter"
                visible: filters.boardsActive
                text: qsTr("看板 %1").arg(filters.searchBoards.length)
                filterPage: "boards"
                accessibleLabel: qsTr("指定看板筛选：%1 个").arg(filters.searchBoards.length)
                paletteTokens: filters.tokens
            }
        }
    }

    Button {
        id: suggestionButton
        objectName: "searchFilterSuggestion"
        anchors.right: parent.right
        anchors.rightMargin: filters.actionInset
        anchors.verticalCenter: parent.verticalCenter
        width: Math.min(124, implicitContentWidth + 16)
        height: filters.height - 8
        visible: !!filters.suggestion && filters.width >= filters.tokenStart + filters.actionInset
            + width + filters.minimumQuerySpace + 12 + (filters.activeTokenCount ? 44 : 0)
        text: filters.suggestion ? filters.suggestion.label : ""
        Accessible.name: qsTr("应用筛选建议 %1").arg(text)
        focusPolicy: Qt.TabFocus
        hoverEnabled: true
        contentItem: Text {
            text: suggestionButton.text
            textFormat: Text.PlainText
            font.pixelSize: filters.tokens.smallSize
            font.family: filters.tokens.uiFontFamily
            color: filters.tokens.ink
            elide: Text.ElideRight
            verticalAlignment: Text.AlignVCenter
            horizontalAlignment: Text.AlignHCenter
        }
        background: PanelMotion.Surface {
            paletteTokens: filters.tokens
            radius: height / 2
            pressed: suggestionButton.down
            fillColor: suggestionButton.hovered ? filters.tokens.toolbarHover : filters.tokens.navigationSelected
            outlineWidth: suggestionButton.visualFocus || filters.tokens.highContrast ? 1 : 0
            border.color: filters.tokens.ink
        }
        onClicked: filters.activateOption({action: "suggestion"})
    }
    Button {
        id: filterButton
        objectName: "searchFiltersToggle"
        anchors.right: parent.right
        anchors.rightMargin: 2
        anchors.verticalCenter: parent.verticalCenter
        width: filters.actionSize
        height: filters.actionSize
        visible: filters.expanded && filters.searchFiltersAvailable
        enabled: !filters.inputPending
        focusPolicy: Qt.TabFocus
        hoverEnabled: true
        Accessible.name: qsTr("搜索筛选")
        contentItem: PanelIcon {
            name: "filter"
            color: filters.tokens.ink
            size: 18
        }
        background: PanelMotion.Surface {
            paletteTokens: filters.tokens
            pressed: filterButton.down
            radius: height / 2
            fillColor: filters.tokens.highContrast ? filters.tokens.control
                : filterButton.down ? filters.tokens.toolbarPressed
                : filterPopup.visible ? filters.tokens.navigationSelected
                : filterButton.hovered ? filters.tokens.toolbarHover : "transparent"
            outlineWidth: filters.tokens.highContrast
                ? (filterButton.down || filterButton.activeFocus ? 2 : 1)
                : filterButton.visualFocus ? 1 : 0
            border.color: filters.tokens.accent
        }
        onClicked: filters.openPopup("menu")
    }

    PanelMotion.AnimatedPopup {
        id: filterPopup
        motionEnabled: filters.tokens.motionEnabled
        objectName: "searchFilterPopup"
        parent: Overlay.overlay
        popupType: Popup.Item
        modal: false
        focus: true
        padding: 6
        width: 224
        height: Math.min(optionList.contentHeight + padding * 2,
            Math.max(48, (parent ? parent.height : filters.height) - 16))
        closePolicy: Popup.CloseOnEscape | Popup.CloseOnPressOutside
        background: Rectangle {
            radius: filters.tokens.menuRadius
            color: filters.tokens.floatingSurface
            border.width: filters.tokens.highContrast ? 2 : 1
            border.color: filters.tokens.highContrast
                ? filters.tokens.ink : filters.tokens.floatingBorder
        }
        contentItem: ListView {
            id: optionList
            objectName: "searchFilterOptions"
            clip: true
            focus: true
            model: filters.optionModel
            currentIndex: -1
            boundsBehavior: Flickable.StopAtBounds
            ScrollIndicator.vertical: PanelScrollIndicator {
                motionEnabled: filters.tokens.motionEnabled
            }
            delegate: ItemDelegate {
                id: optionDelegate
                required property var modelData
                required property int index
                objectName: modelData.action === "global" ? "globalSearchToggle"
                    : "searchFilterOption:" + modelData.action + ":" + index
                readonly property bool contrastEmphasis: filters.tokens.highContrast && enabled
                    && (highlighted || down || visualFocus)
                width: optionList.width
                height: 32
                hoverEnabled: true
                enabled: modelData.enabled !== false && !filters.inputPending
                checkable: modelData.action === "period" || modelData.action === "type"
                    || modelData.action === "source" || modelData.action === "global" || modelData.action === "board"
                checked: !!modelData.selected
                highlighted: ListView.isCurrentItem
                Accessible.name: modelData.label
                Accessible.description: modelData.selected ? qsTr("已选中") : ""
                Accessible.selectable: checkable && modelData.action !== "global"
                Accessible.selected: !!modelData.selected
                Accessible.checkable: modelData.action === "global"
                Accessible.checked: modelData.action === "global" && checked
                contentItem: Item {
                    Text {
                        anchors.left: parent.left
                        anchors.right: selectedMark.left
                        anchors.rightMargin: 8
                        anchors.verticalCenter: parent.verticalCenter
                        text: optionDelegate.modelData.label
                        textFormat: Text.PlainText
                        color: optionDelegate.contrastEmphasis
                            ? filters.tokens.highlightedText : filters.tokens.ink
                        font.family: filters.tokens.uiFontFamily
                        font.pixelSize: filters.tokens.bodySize
                        font.weight: optionDelegate.highlighted ? Font.Medium : Font.Normal
                        elide: Text.ElideRight
                    }
                    Rectangle {
                        id: selectedMark
                        anchors.right: parent.right
                        anchors.rightMargin: 8
                        anchors.verticalCenter: parent.verticalCenter
                        width: 7
                        height: 7
                        radius: width / 2
                        color: filters.tokens.accent
                        visible: !!optionDelegate.modelData.selected
                    }
                }
                background: PanelMotion.Surface {
                    paletteTokens: filters.tokens
                    pressed: optionDelegate.down
                    radius: 7
                    fillColor: optionDelegate.contrastEmphasis ? filters.tokens.accent
                        : !optionDelegate.enabled ? "transparent"
                        : optionDelegate.down ? filters.tokens.toolbarPressed
                        : optionDelegate.highlighted || optionDelegate.hovered ? filters.tokens.toolbarHover : "transparent"
                    outlineWidth: filters.tokens.highContrast
                        ? (optionDelegate.down || optionDelegate.visualFocus ? 2 : 0)
                        : optionDelegate.visualFocus ? 1 : 0
                    border.color: filters.tokens.accent
                }
                onClicked: filters.activateOption(modelData, checked)
            }
            Keys.onReturnPressed: function(event) {
                event.accepted = true
                filters.activateOption(filters.optionModel[currentIndex])
            }
            Keys.onEnterPressed: function(event) {
                event.accepted = true
                filters.activateOption(filters.optionModel[currentIndex])
            }
            Keys.onSpacePressed: function(event) {
                event.accepted = true
                filters.activateOption(filters.optionModel[currentIndex])
            }
            Keys.onEscapePressed: function(event) {
                event.accepted = true
                filterPopup.close()
            }
        }
        onClosed: Qt.callLater(function() {
            if (!filterPopup.visible && filters.expanded && filterButton.visible) filterButton.forceActiveFocus()
        })
        onVisibleChanged: if (visible) Qt.callLater(filters.positionPopup)
    }

    Dialog {
        id: dateRangeDialog
        objectName: "searchDateRangeDialog"
        font.family: filters.tokens.uiFontFamily
        font.pixelSize: filters.tokens.bodySize
        parent: Overlay.overlay
        modal: true
        focus: true
        title: qsTr("自定义日期范围")
        standardButtons: Dialog.NoButton
        x: Math.max(8, (parent ? parent.width - width : 0) / 2)
        y: Math.max(8, (parent ? parent.height - height : 0) / 2)
        contentItem: Column {
            spacing: 8
            TextField { id: startDateInput; objectName: "searchStartDateInput"; placeholderText: "YYYY-MM-DD"; text: filters.startDate }
            TextField { id: endDateInput; objectName: "searchEndDateInput"; placeholderText: "YYYY-MM-DD"; text: filters.endDate }
            Label {
                text: qsTr("日期格式为 YYYY-MM-DD，开始日期不得晚于结束日期")
                color: filters.tokens.muted
                wrapMode: Text.Wrap
            }
            Row {
                spacing: 8
                Button { text: qsTr("取消"); onClicked: dateRangeDialog.close() }
                Button {
                    text: qsTr("应用")
                    enabled: filters.validIsoDate(startDateInput.text)
                        && filters.validIsoDate(endDateInput.text)
                        && startDateInput.text <= endDateInput.text
                    onClicked: { filters.dateRangeChanged(startDateInput.text, endDateInput.text); dateRangeDialog.close() }
                }
            }
        }
        onOpened: Qt.callLater(function() { startDateInput.forceActiveFocus() })
        onClosed: Qt.callLater(function() {
            if (!dateRangeDialog.visible && filters.expanded && filterButton.visible)
                filterButton.forceActiveFocus()
        })
    }
}
