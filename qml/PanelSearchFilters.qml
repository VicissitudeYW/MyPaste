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
    readonly property bool popupOpen: filterPopup.visible
    readonly property bool clearButtonVisible: searchText.length > 0
    readonly property real trailingInset: actionSize + 4
        + (clearButtonVisible ? actionSize + 4 : 0)
    readonly property bool typeActive: contentType !== 0
    readonly property bool sourceActive: sourceApp.length > 0
    readonly property bool periodActive: period !== 0
    readonly property int activeTokenCount: (typeActive ? 1 : 0)
        + (sourceActive ? 1 : 0) + (periodActive ? 1 : 0)
    readonly property real naturalTokenWidth: (typeActive ? typeToken.implicitWidth : 0)
        + (sourceActive ? sourceToken.implicitWidth : 0)
        + (periodActive ? periodToken.implicitWidth : 0)
        + Math.max(0, activeTokenCount - 1) * tokenRow.spacing
    readonly property real tokenViewportWidth: Math.min(naturalTokenWidth,
        Math.max(0, width - tokenStart - trailingInset - minimumQuerySpace))
    readonly property real focusedTokenWidth: Math.max(
        typeToken.activeFocus ? typeToken.width : 0,
        sourceToken.activeFocus ? sourceToken.width : 0,
        periodToken.activeFocus ? periodToken.width : 0)
    readonly property real textInputInset: tokenStart
        + (tokenViewportWidth > 0 ? tokenViewportWidth + 8 : 0)
    signal filtersChanged(int contentType, string sourceApp, int period)
    signal clearRequested()
    signal clearSearchRequested()
    signal sourceOptionsRequested()
    signal globalSearchRequested(bool enabled)
    signal searchExpansionRequested()

    function labelFor(options, value, fallback) {
        for (let index = 0; index < options.length; ++index) {
            if (options[index].value == value) return options[index].label
        }
        return fallback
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
        const rows = []
        for (let index = 0; index < periodOptions.length; ++index) {
            const option = periodOptions[index]
            rows.push({action: "period", value: option.value, label: option.label,
                selected: option.value == period, enabled: true})
        }
        rows.push({action: "typePage", label: qsTr("内容类型"), enabled: true})
        rows.push({action: "sourcePage", label: qsTr("来源应用"), enabled: true})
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
        if (!filterPopup.visible) filterPopup.open()
        Qt.callLater(function() {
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
        if (option.action === "period") {
            filtersChanged(contentType, sourceApp, option.value)
            filterPopup.close()
        } else if (option.action === "type") {
            filtersChanged(option.value, sourceApp, period)
            filterPopup.close()
        } else if (option.action === "source") {
            filtersChanged(contentType, option.value, period)
            filterPopup.close()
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
                background: Rectangle {
                    radius: height / 2
                    color: chip.paletteTokens.highContrast ? chip.paletteTokens.control
                        : chip.down ? chip.paletteTokens.toolbarPressed
                        : chip.hovered ? chip.paletteTokens.toolbarHover
                        : chip.paletteTokens.searchBackground
                    border.width: chip.paletteTokens.highContrast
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
                text: filters.labelFor(filters.periodOptions, filters.period, qsTr("时间"))
                filterPage: "menu"
                accessibleLabel: qsTr("复制时间筛选：%1").arg(text)
                paletteTokens: filters.tokens
            }
        }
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
        background: Rectangle {
            radius: height / 2
            color: filters.tokens.highContrast ? filters.tokens.control
                : filterButton.down ? filters.tokens.toolbarPressed
                : filterButton.hovered ? filters.tokens.toolbarHover : "transparent"
            border.width: filters.tokens.highContrast
                ? (filterButton.down || filterButton.activeFocus ? 2 : 1)
                : filterButton.visualFocus ? 1 : 0
            border.color: filters.tokens.accent
        }
        onClicked: filters.openPopup("menu")
    }

    Popup {
        id: filterPopup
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
                enabled: modelData.enabled !== false && !filters.inputPending
                checkable: modelData.action === "period" || modelData.action === "type"
                    || modelData.action === "source" || modelData.action === "global"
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
                background: Rectangle {
                    radius: 7
                    color: optionDelegate.contrastEmphasis ? filters.tokens.accent
                        : !optionDelegate.enabled ? "transparent"
                        : optionDelegate.down ? filters.tokens.toolbarPressed
                        : optionDelegate.highlighted ? filters.tokens.toolbarHover : "transparent"
                    border.width: filters.tokens.highContrast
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
        onOpened: Qt.callLater(function() {
            optionList.forceActiveFocus()
            optionList.currentIndex = filters.selectedOptionIndex()
        })
        onClosed: Qt.callLater(function() {
            if (filters.expanded && filterButton.visible) filterButton.forceActiveFocus()
        })
        onVisibleChanged: if (visible) Qt.callLater(filters.positionPopup)
    }
}
