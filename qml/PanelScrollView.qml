// input: Existing scroll content and the shared motion preference.
// output: Basic ScrollView with preference-aware attached scrollbars.
// pos: Shared Quick scroll surface preserving Basic's bar placement.
// update: Keep qml/README.md and quick/README.md in sync.
// Scrollbar placement follows Qt Quick Controls Basic/ScrollView.qml.
// Copyright (C) 2017 The Qt Company Ltd.
// SPDX-License-Identifier: LicenseRef-Qt-Commercial OR LGPL-3.0-only OR GPL-2.0-only OR GPL-3.0-only
import QtQuick
import QtQuick.Controls.Basic

ScrollView {
    id: control
    property bool motionEnabled: false

    ScrollBar.vertical: PanelScrollBar {
        parent: control
        x: control.mirrored ? 0 : control.width - width
        y: control.topPadding
        height: control.availableHeight
        active: control.ScrollBar.horizontal.active
        motionEnabled: control.motionEnabled
    }
    ScrollBar.horizontal: PanelScrollBar {
        parent: control
        x: control.leftPadding
        y: control.height - height
        width: control.availableWidth
        active: control.ScrollBar.vertical.active
        motionEnabled: control.motionEnabled
    }
}
