// input: Synthetic display roles, ordinary light tokens and dynamic viewport sizes.
// output: Source contracts for paragraph rhythm, original text and fixed overflow fade gates.
// pos: Hidden offscreen/software Qt Quick Test; no clipboard or production profile access.
import QtQuick
import QtTest
import "../../qml" as Panel

Item {
    id: fixture
    width: 360
    height: 420
    readonly property string prose: "Paste extends system clipboard capacity and stores everything you copy on your Mac, iPhone, and iPad so you can use it whenever you need it again.\n\nAll data is securely stored locally on your devices and in your private iCloud for a real-time sync."
    FontLoader { source: "file:///C:/Windows/Fonts/msyh.ttc" }
    FontLoader { source: "file:///C:/Windows/Fonts/segoeui.ttf" }
    FontLoader { source: "file:///C:/Windows/Fonts/seguisb.ttf" }
    Panel.PanelTokens { id: presentationTokens; regularLayout: true; uiFontFamily: "Microsoft YaHei UI" }
    function roles(text, kind, image) {
        return {itemId: "polish", contentType: kind || 1, imageUrl: image || "", iconUrl: "",
            previewState: 0, title: "", alias: "", previewText: text, characterCount: text.length,
            itemColor: "#000000", sourceApp: "Notes", copiedAt: new Date(0), pinned: false,
            displayDetail: "example.com", fileCount: 0}
    }
    Panel.ClipboardCard {
        id: card
        x: 12; y: 12; width: 255; height: 255
        tokens: presentationTokens
        sourceBoardId: "synthetic"
        entry: fixture.roles(fixture.prose)
        displayTimeMs: 180000
    }
    TestCase {
        name: "CardLightPolish"
        when: windowShown
        function viewport() { return findChild(card, "cardContentViewport") }
        function fade() {
            const item = findChild(card, "cardTextOverflowFade")
            verify(item !== null, "Production fixed viewport fade must exist")
            return item
        }
        function init() {
            presentationTokens.regularLayout = true
            presentationTokens.dark = false
            presentationTokens.contrastPalette = ({})
            card.compact = false
            card.height = 255
            card.entry = fixture.roles(fixture.prose)
            card.current = false
            card.keyboardFocused = false
            viewport().contentY = 0
            wait(20)
        }
        function test_horizontalPadding_data() {
            return [{tag:"ordinary-light", regular:true, dark:false, contrast:false, padding:25},
                {tag:"compact-panel", regular:false, dark:false, contrast:false, padding:18},
                {tag:"dark", regular:true, dark:true, contrast:false, padding:18},
                {tag:"high-contrast", regular:true, dark:false, contrast:true, padding:18}]
        }
        function test_horizontalPadding(data) {
            presentationTokens.regularLayout = data.regular; presentationTokens.dark = data.dark
            if (data.contrast) presentationTokens.contrastPalette = ({active:true, window:"#000000", windowText:"#ffffff", highlight:"#ffff00", highlightedText:"#000000"})
            compare(presentationTokens.panelPadding, data.padding)
        }
        function test_originalParagraphsAndRhythm() {
            const text = findChild(card, "cardText")
            compare(text.text, fixture.prose)
            compare(text.textFormat, Text.PlainText)
            compare(text.lineHeightMode, Text.FixedHeight)
            compare(text.lineHeight, 19)
            compare(text.font.pixelSize, 15)
            compare(findChild(card,"cardCharacterCount").text, "248 个字符")
            // Compare actual layout heights with the same text/font/width and no line callback.
            const control = Qt.createQmlObject('import QtQuick; Text {}', fixture)
            control.font = text.font; control.width = text.width
            control.wrapMode = Text.Wrap; control.maximumLineCount = 9; control.elide = Text.ElideRight
            control.lineHeightMode = Text.FixedHeight; control.lineHeight = 19; control.text = fixture.prose
            tryVerify(function() { return control.implicitHeight > text.implicitHeight + 9 })
            verify(Math.abs(control.implicitHeight - text.implicitHeight - 9.5) <= 0.6)
            control.destroy()
        }
        function test_textTopInset_data() {
            return [{tag:"plain-body", inset:11}, {tag:"rich-summary", kind:4, inset:11},
                {tag:"with-alias", alias:"Synthetic caption", inset:14},
                {tag:"rich-with-media", kind:4, image:true, inset:14},
                {tag:"link", kind:2, inset:14}, {tag:"dark", dark:true, inset:14},
                {tag:"high-contrast", contrast:true, inset:14},
                {tag:"compact", compact:true, inset:20}, {tag:"short", height:160, inset:6}]
        }
        function test_textTopInset(data) {
            if (data.height) card.height = data.height
            if (data.compact) card.compact = true
            if (data.dark) presentationTokens.dark = true
            if (data.contrast) presentationTokens.contrastPalette = ({active:true, window:"#000000", windowText:"#ffffff", highlight:"#ffff00", highlightedText:"#000000"})
            const image = data.image ? "data:image/x-portable-pixmap;base64,UDYKMSAxCjI1NQr/AAA=" : ""
            const entry = fixture.roles(fixture.prose, data.kind || 1, image)
            entry.alias = data.alias || ""
            card.entry = entry
            if (data.image) tryCompare(card, "imageAvailable", true)
            tryVerify(function() {
                return Math.abs(viewport().mapToItem(card, 0, 0).y - card.headerHeight - data.inset) < 0.1
            })
            compare(findChild(card, "cardText").text, fixture.prose)
        }
        function test_fadeFixedAndScrollsThrough() {
            const v = viewport(), f = fade()
            tryVerify(function() { return f.visible })
            compare(f.parent, v); compare(f.enabled, false)
            compare(f.x, 0); compare(f.y + f.height, v.height)
            compare(f.width, v.width)
            const initialY = f.y
            mouseWheel(v, v.width / 2, v.height - 5, 0, -120)
            tryVerify(function() { return v.contentY > 0 })
            compare(f.y, initialY)
            v.contentY = Math.max(0, v.contentHeight - v.height)
            tryCompare(v, "atYEnd", true); tryCompare(f, "visible", false)
            v.contentY = 0
            tryCompare(f, "visible", true)
            card.current = true; card.keyboardFocused = true
            compare(card.border.width, 3)
            compare(f.visible, true)
        }
        function test_dynamicContentAndHeight() {
            const f = fade()
            tryCompare(f, "visible", true)
            card.height = 390
            tryCompare(f, "visible", false)
            card.height = 255
            tryCompare(f, "visible", true)
            card.entry = fixture.roles("Short paragraph.\n\n中文与 English 🙂")
            tryCompare(f, "visible", false)
            compare(findChild(card, "cardText").text, card.entry.previewText)
            card.entry = fixture.roles(fixture.prose)
            tryCompare(f, "visible", true)
        }
        function test_exclusions_data() {
            return [{tag:"short", height:160}, {tag:"compact", compact:true},
                {tag:"dark", dark:true}, {tag:"high-contrast", contrast:true},
                {tag:"empty", text:""}, {tag:"link", kind:2}, {tag:"photo", kind:3},
                {tag:"file", kind:5}, {tag:"swatch", kind:6},
                {tag:"rich-with-media", kind:4, image:true}, {tag:"rich-summary", kind:4, show:true}]
        }
        function test_exclusions(data) {
            if (data.height) card.height = data.height
            if (data.compact) card.compact = true
            if (data.dark) presentationTokens.dark = true
            if (data.contrast) presentationTokens.contrastPalette = ({active:true, window:"#000000", windowText:"#ffffff", highlight:"#ffff00", highlightedText:"#000000"})
            const image = data.image ? "data:image/x-portable-pixmap;base64,UDYKMSAxCjI1NQr/AAA=" : ""
            card.entry = fixture.roles(data.text === undefined ? fixture.prose : data.text, data.kind || 1, image)
            if (data.image) tryCompare(card, "imageAvailable", true)
            tryCompare(fade(), "visible", !!data.show)
            compare(findChild(card,"cardText").text, card.entry.previewText)
            if (data.height || data.compact || data.dark || data.contrast) {
                compare(findChild(card,"cardText").lineHeightMode, Text.ProportionalHeight)
                compare(findChild(card,"cardText").font.family, presentationTokens.uiFontFamily)
            }
        }
    }
}
