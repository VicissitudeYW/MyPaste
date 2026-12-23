// input: Host theme, optional system contrast palette and an installed Quick-only font family.
// output: Shared dimensions, typography, floating surfaces and base surface colors.
// pos: Quick presentation foundation, toolbar, type-card and transient-surface palette.
// update: Keep qml/README.md in sync.
import QtQuick

QtObject {
    // Mirrors data/ContentType.h enum values (keep in sync with on-disk order).
    readonly property int contentTypeAll: 0
    readonly property int contentTypeText: 1
    readonly property int contentTypeLink: 2
    readonly property int contentTypeImage: 3
    readonly property int contentTypeRichText: 4
    readonly property int contentTypeFile: 5
    readonly property int contentTypeColor: 6
    readonly property int contentTypeOffice: 7

    function contentTypeName(kind) {
        if (kind === contentTypeLink) return qsTr("链接")
        if (kind === contentTypeImage) return qsTr("图片")
        if (kind === contentTypeFile) return qsTr("文件")
        if (kind === contentTypeColor) return qsTr("颜色")
        if (kind === contentTypeOffice) return qsTr("文档")
        if (kind === contentTypeRichText) return qsTr("富文本")
        return qsTr("文本")
    }

    property bool dark: false
    property var contrastPalette: ({})
    readonly property bool highContrast: !!contrastPalette.active
    property string uiFontFamily: ""
    property bool motionEnabled: false
    property bool regularLayout: false
    property bool compactLayout: false
    readonly property bool regularPresentationLayout: regularLayout && !highContrast
    readonly property bool compactPresentationLayout: compactLayout && !highContrast
    readonly property bool lightReferenceLayout: regularLayout && !dark && !highContrast
    readonly property int shadowInset: 8
    readonly property int panelRadius: 32
    readonly property int panelPadding: regularPresentationLayout ? 25 : 18
    readonly property int panelTopPadding: regularPresentationLayout ? 17 : panelPadding
    readonly property int panelBottomPadding: regularPresentationLayout ? 26 : panelPadding
    readonly property int floatingRadius: 28
    readonly property int floatingInnerRadius: 18
    readonly property int floatingPadding: 10
    readonly property int floatingMargin: 12
    // Transient form surfaces keep their compact card role; larger previews
    // and rich-text bubbles use the separate floating tokens above.
    readonly property int formRadius: floatingInnerRadius
    readonly property int formPadding: 14
    readonly property int formRelaxedPadding: 16
    readonly property int formDialogPadding: 12
    readonly property int formCompactPadding: 8
    readonly property color formSurface: mainPanelCard
    readonly property color formSurfaceBorder: mainPanelCardBorder
    readonly property color stackSurface: mainPanelCard
    readonly property color stackSurfaceBorder: mainPanelCardBorder
    readonly property int stackRadius: floatingInnerRadius
    readonly property int stackPadding: 11
    readonly property int stackCompactPadding: formCompactPadding
    readonly property int stackRowRadius: 8
    readonly property int stackFloatingRowHeight: 34
    readonly property int menuRadius: 16
    readonly property int menuPadding: 6
    readonly property int menuRowHeight: 34
    readonly property int groupGap: 16
    readonly property int panelSectionGap: regularPresentationLayout ? 24 : groupGap
    readonly property int cardGap: regularPresentationLayout ? 25 : groupGap
    readonly property int cardWidth: 320
    readonly property int cardMinimumWidth: 184
    readonly property int cardRadius: regularPresentationLayout ? 20 : 18
    readonly property int cardSectionGap: 8
    readonly property int cardContentGap: 10
    readonly property int cardHeaderHeight: regularPresentationLayout ? 56 : 48
    readonly property int cardTypeSize: 16
    readonly property int cardTimeSize: 13
    readonly property int cardBodySize: 17
    readonly property int cardTitleSize: 19
    readonly property int cardTextSize: regularPresentationLayout ? 15 : compactPresentationLayout ? 16 : cardBodySize
    readonly property int cardLinkTitleSize: regularPresentationLayout ? 15 : compactPresentationLayout ? 16 : cardTitleSize
    // Keep card content on the host's installed PingFang-first family. Segoe UI
    // has no CJK glyphs, so forcing it makes Qt fall back to a serif face.
    readonly property string cardContentFontFamily: uiFontFamily
    readonly property int cardTextLineHeight: 19
    readonly property int compactTextLineHeight: 20
    readonly property int cardFileLabelSize: 15
    readonly property int smallSize: 12
    readonly property int bodySize: 14
    readonly property int titleSize: 16
    readonly property int brandSize: 18
    // P03m shares P03l geometry across ordinary themes as an engineering choice.
    readonly property int toolbarHeight: regularPresentationLayout ? 30 : 36
    readonly property int toolbarPillHeight: regularPresentationLayout ? 30 : 36
    readonly property int toolbarIconSize: 20
    readonly property int toolbarGap: 10
    readonly property int toolbarTextSize: regularPresentationLayout ? 14 : 16
    readonly property int searchMaximumWidth: 280
    readonly property real bodyLineHeight: lightReferenceLayout ? 1.0 : 1.3
    readonly property real disabledOpacity: 0.4
    readonly property color surface: highContrast ? contrastPalette.window : dark ? "#d02b2b30" : "#c8f2f2f5"
    readonly property color surfaceBorder: highContrast ? contrastPalette.windowText : dark ? "#24ffffff" : "#70ffffff"
    readonly property color floatingSurface: highContrast ? contrastPalette.window : dark ? "#ee303036" : "#eef7f7fa"
    readonly property color floatingBorder: highContrast ? contrastPalette.windowText : dark ? "#40ffffff" : "#ccffffff"
    readonly property color richTextEditorBubble: highContrast ? contrastPalette.window
        : lightReferenceLayout ? "#eaf2ddc2" : floatingSurface
    readonly property color richTextEditorBubbleBorder: highContrast ? contrastPalette.windowText
        : lightReferenceLayout ? "#aafff8eb" : floatingBorder
    readonly property color richTextEditorBody: highContrast ? contrastPalette.window
        : lightReferenceLayout ? "#fffdf9" : card
    readonly property color richTextEditorBodyBorder: highContrast ? contrastPalette.windowText
        : lightReferenceLayout ? mainPanelCardBorder : cardBorder
    readonly property color editorSelection: "#c2e2ff"
    readonly property color editorCursor: "#0088ff"
    readonly property color expandedPreviewSurface: richTextEditorBubble
    readonly property color expandedPreviewBorder: richTextEditorBubbleBorder
    readonly property color expandedPreviewBody: richTextEditorBody
    readonly property color expandedPreviewBodyBorder: richTextEditorBodyBorder
    readonly property color card: highContrast ? contrastPalette.window : dark ? "#35353b" : "#ffffff"
    readonly property color cardBorder: highContrast ? contrastPalette.windowText : dark ? "#5c5c65" : "#d7d7dd"
    readonly property color mainPanelSurface: lightReferenceLayout ? "#9ef2e6d5" : surface
    readonly property color mainPanelSurfaceBorder: lightReferenceLayout ? "#a8fff8ed" : surfaceBorder
    readonly property color mainPanelCard: lightReferenceLayout ? "#fffdf9" : card
    readonly property color mainPanelCardBorder: lightReferenceLayout ? "#e8dfd3" : cardBorder
    readonly property color note: highContrast ? contrastPalette.window : dark ? "#3c392f" : "#fff4d0"
    readonly property color richNote: highContrast ? contrastPalette.window : dark ? "#35313e" : "#f3effc"
    readonly property color wechatCard: highContrast ? contrastPalette.window : dark ? "#185A38" : "#D9F4E1"
    readonly property color wechatInk: highContrast ? contrastPalette.windowText : dark ? "#F4F8F5" : "#173823"
    readonly property color wechatMuted: highContrast ? contrastPalette.windowText : dark ? "#DCEBE0" : "#315B40"
    readonly property color cardHover: highContrast ? "transparent" : dark ? "#12ffffff" : "#08000000"
    readonly property color previewWell: highContrast ? contrastPalette.window : dark ? "#25252b" : "#ebedf0"
    readonly property color mainPanelPreviewWell: lightReferenceLayout ? mainPanelCard : previewWell
    readonly property color ink: highContrast ? contrastPalette.windowText : dark ? "#f6f6f8" : "#26262c"
    readonly property color muted: highContrast ? contrastPalette.windowText : dark ? "#bdbdc6" : "#60606c"
    readonly property color accent: highContrast ? contrastPalette.highlight : dark ? "#62adff" : "#0076e8"
    readonly property color highlightedText: highContrast ? contrastPalette.highlightedText : card
    readonly property color control: highContrast ? contrastPalette.window : dark ? "#45454c" : "#e2e2e8"
    readonly property color navigationSelected: highContrast ? contrastPalette.window : dark ? "#20ffffff" : "#14000000"
    readonly property color toolbarHover: highContrast ? contrastPalette.window : dark ? "#14ffffff" : "#0b000000"
    readonly property color toolbarPressed: highContrast ? contrastPalette.window : dark ? "#30ffffff" : "#24000000"
    readonly property color searchBackground: highContrast ? contrastPalette.window : dark ? "#2cffffff" : "#80ffffff"
    readonly property color tooltipSurface: highContrast ? contrastPalette.window : dark ? "#38383f" : "#fffaf1"
    readonly property color tooltipBorder: highContrast ? contrastPalette.windowText : dark ? "#70ffffff" : "#c8b99f"
    readonly property color tooltipInk: highContrast ? contrastPalette.windowText : dark ? "#f6f6f8" : "#342f2a"
    readonly property color error: highContrast ? contrastPalette.windowText : dark ? "#ffb4b8" : "#a22735"
}
