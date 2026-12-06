// input: Quick search filters, available source applications and viewport width.
// output: Metadata filter changes and a clear-filters intent.
// pos: Single-row scrollable search controls; matching stays in the C++ result proxy.
// update: Keep qml/README.md in sync.
import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts

Flickable {
    id: filters
    property bool motionEnabled: false
    property bool highContrast: false
    required property int controlHeight
    required property var typeOptions
    required property var sourceOptions
    required property var periodOptions
    required property int contentType
    required property string sourceApp
    required property int period
    required property bool filtersActive
    readonly property bool popupOpen: typeFilter.popup.visible || sourceFilter.popup.visible || periodFilter.popup.visible
    signal filtersChanged(int contentType, string sourceApp, int period)
    signal clearRequested()
    signal sourceOptionsRequested()
    property real spacing: 6
    implicitWidth: filterRow.implicitWidth
    implicitHeight: controlHeight
    contentWidth: filterRow.width
    contentHeight: height
    flickableDirection: Flickable.HorizontalFlick
    boundsBehavior: Flickable.StopAtBounds
    clip: true
    onWidthChanged: Qt.callLater(filterRow.revealFocusedControl)
    onContentWidthChanged: Qt.callLater(filterRow.revealFocusedControl)
    ScrollIndicator.horizontal: PanelScrollIndicator {
        motionEnabled: filters.motionEnabled
    }

    component FilterBox: ComboBox {
        id: box
        required property int controlHeight
        required property real filterRowWidth
        readonly property real viewportX: box.x - filters.contentX
        Layout.fillWidth: true
        Layout.minimumWidth: Layout.preferredWidth
        Layout.preferredWidth: 120
        Layout.maximumWidth: 170
        Layout.preferredHeight: controlHeight
        textRole: "label"
        valueRole: "value"
        popup.width: Math.min(box.filterRowWidth, Math.max(box.width, 170))
        popup.x: Math.max(0, Math.min(box.viewportX,
            box.filterRowWidth - box.popup.width)) - box.viewportX
        popup.contentItem.ScrollIndicator.vertical: PanelScrollIndicator {
            motionEnabled: filters.motionEnabled
        }
        Binding {
            target: box.background
            property: "color"
            when: filters.highContrast
            value: box.enabled && box.down ? box.palette.highlight : box.palette.button
        }
        Binding {
            target: box.background
            property: "border.width"
            when: filters.highContrast
            value: box.activeFocus ? 2 : 1
        }
        Binding {
            target: box.background
            property: "border.color"
            when: filters.highContrast
            value: box.enabled && box.down ? box.palette.highlightedText : box.palette.buttonText
        }
        Binding {
            target: box.indicator
            property: "color"
            when: filters.highContrast
            value: box.contentItem.color
        }
        contentItem: Text {
            text: box.displayText
            textFormat: Text.PlainText
            color: filters.highContrast && box.enabled && box.down
                ? box.palette.highlightedText : box.palette.buttonText
            font: box.font
            elide: Text.ElideRight
            verticalAlignment: Text.AlignVCenter
        }
        delegate: ItemDelegate {
            id: option
            required property int index
            required property var modelData
            width: box.popup.width
            text: modelData.label
            highlighted: box.highlightedIndex === index
            readonly property bool contrastEmphasis: filters.highContrast && enabled
                && (highlighted || down || visualFocus)
            Binding {
                target: option.background
                property: "color"
                value: option.contrastEmphasis ? option.palette.highlight : option.palette.button
            }
            Binding {
                target: option.background
                property: "border.width"
                when: filters.highContrast
                value: option.contrastEmphasis ? 1 : 0
            }
            Binding {
                target: option.background
                property: "border.color"
                when: filters.highContrast
                value: option.palette.highlightedText
            }
            contentItem: Text {
                text: option.text
                textFormat: Text.PlainText
                color: option.contrastEmphasis ? option.palette.highlightedText : option.palette.buttonText
                font: option.font
                elide: Text.ElideRight
                verticalAlignment: Text.AlignVCenter
            }
        }
        onActiveFocusChanged: if (activeFocus) Qt.callLater(filterRow.revealFocusedControl)
    }

    RowLayout {
        id: filterRow
        width: Math.max(filters.width, implicitWidth)
        height: filters.controlHeight
        spacing: filters.spacing

        function revealFocusedControl() {
            const controls = [typeFilter, sourceFilter, periodFilter, clearFilters]
            for (let i = 0; i < controls.length; ++i) {
                const control = controls[i]
                if (!control.activeFocus) continue
                if (control.x < filters.contentX)
                    filters.contentX = control.x
                else if (control.x + control.width > filters.contentX + filters.width)
                    filters.contentX = control.x + control.width - filters.width
                return
            }
        }

        FilterBox {
            id: typeFilter
            objectName: "searchTypeFilter"
            Accessible.name: qsTr("内容类型")
            controlHeight: filters.controlHeight
            filterRowWidth: filters.width
            model: filters.typeOptions
            currentIndex: filters.typeOptions.findIndex(option => option.value === filters.contentType)
            onActivated: function(index) { filters.filtersChanged(valueAt(index), filters.sourceApp, filters.period) }
        }
        FilterBox {
            id: sourceFilter
            objectName: "searchSourceFilter"
            Accessible.name: qsTr("来源应用")
            controlHeight: filters.controlHeight
            filterRowWidth: filters.width
            model: filters.sourceOptions
            currentIndex: filters.sourceOptions.findIndex(option => option.value === filters.sourceApp)
            onPressedChanged: if (pressed) filters.sourceOptionsRequested()
            onActivated: function(index) { filters.filtersChanged(filters.contentType, valueAt(index), filters.period) }
        }
        FilterBox {
            id: periodFilter
            objectName: "searchPeriodFilter"
            Accessible.name: qsTr("复制时间")
            controlHeight: filters.controlHeight
            filterRowWidth: filters.width
            model: filters.periodOptions
            currentIndex: filters.periodOptions.findIndex(option => option.value === filters.period)
            onActivated: function(index) { filters.filtersChanged(filters.contentType, filters.sourceApp, valueAt(index)) }
        }
        Button {
            id: clearFilters
            objectName: "clearSearchFilters"
            text: qsTr("清除筛选")
            Layout.preferredHeight: filters.controlHeight
            enabled: filters.filtersActive
            onActiveFocusChanged: if (activeFocus) Qt.callLater(filterRow.revealFocusedControl)
            onClicked: filters.clearRequested()
        }
    }
}
