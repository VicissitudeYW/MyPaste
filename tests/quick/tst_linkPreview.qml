// input: Synthetic link metadata and user actions.
// output: Link preview content, local-only media policy and action routing contracts.
// pos: Hidden offscreen/software coverage for the expanded Quick link component.
import QtQuick
import QtTest
import "../../qml" as Panel

Item {
    id: fixture
    width: 620
    height: 340
    Panel.PanelTokens { id: tokens; uiFontFamily: "Segoe UI" }
    Panel.PanelLinkPreview {
        id: preview
        anchors.fill: parent
        tokens: tokens
        url: "https://example.test/path?q=1"
        domain: "example.test"
        title: "Example title"
        description: "Saved description"
        coverUrl: "data:image/png;base64,iVBORw0KGgoAAAANSUhEUgAAAAEAAAABCAQAAAC1HAwCAAAAC0lEQVR42mNk+A8AAQUBAScY42YAAAAASUVORK5CYII="
        faviconUrl: coverUrl
    }
    SignalSpy { id: actionSpy; target: preview; signalName: "actionRequested" }
    TestCase {
        name: "LinkPreview"
        when: windowShown
        function test_metadataAndSafeImages() {
            compare(preview.domain, "example.test")
            compare(findChild(preview, "linkPreviewTitle").text, "Example title")
            compare(findChild(preview, "linkPreviewAddress").text, preview.url)
            compare(findChild(preview, "linkPreviewDescription").text, "Saved description")
            compare(findChild(preview, "linkPreviewCover").source.toString(), preview.coverUrl)
            preview.coverUrl = "https://example.test/remote.png"
            compare(findChild(preview, "linkPreviewCover").source.toString(), "")
            verify(!findChild(preview, "linkPreviewCover").visible)
            compare(preview.localImage("file://server/share/cover.png"), "")
        }
        function test_actions() {
            const button = findChild(preview, "linkPreviewAction_copyClean")
            verify(button)
            mouseClick(button)
            compare(actionSpy.count, 1)
            compare(actionSpy.signalArguments[0][0], "copyClean")
        }
    }
}
