pragma ComponentBehavior: Bound

import QtQuick
import Ooze.Files

Item {
    id: root

    property var pane: App.primaryPane
    property int paneIndex: 0

    signal focusGained()
    signal activated(int row)
    signal newTabRequested(int row)
    signal contextRequested(int row, real x, real y)
    signal dropRequested(var urls, string targetUrl, real x, real y)

    function resolveDrop(targetUrl, drop, area) {
        var scene = area.mapToItem(null, drop.x, drop.y)
        var action = (drop.supportedActions & Qt.CopyAction) ? Qt.CopyAction : drop.proposedAction
        drop.accept(action)
        root.dropRequested(drop.urls, targetUrl, scene.x, scene.y)
    }

    property alias currentIndex: grid.currentIndex
    property alias currentItem: grid.currentItem
    property alias count: grid.count
    property bool suppressSelection: false
    property var marqueeBaseline: []

    function focusFirst() {
        grid.forceActiveFocus()
    }

    function finishMarquee(rows) {
        for (var i = 0; i < rows.length; ++i) {
            if (root.pane.isSelected(rows[i])) {
                root.setCurrentRow(rows[i])
                return
            }
        }
    }

    function cancelMarquee() {
        root.pane.selectRows(root.marqueeBaseline, 0)
    }

    function clearViewSelection() {
        root.suppressSelection = true
        grid.currentIndex = -1
        root.suppressSelection = false
        root.pane.clearSelection()
    }

    function setCurrentRow(row) {
        if (row < 0 || row >= grid.count)
            return
        root.suppressSelection = true
        grid.currentIndex = row
        root.suppressSelection = false
    }

    function itemAtRow(row) {
        return grid.itemAtIndex(row)
    }

    function resetView() {
        root.suppressSelection = true
        grid.currentIndex = -1
        grid.positionViewAtBeginning()
        root.suppressSelection = false
    }

    function selectRow(row) {
        if (row < 0 || row >= grid.count)
            return
        root.setCurrentRow(row)
        grid.positionViewAtIndex(row, GridView.Contain)
        grid.forceActiveFocus()
        root.pane.selectRow(row, false, false)
    }

    function handleKey(event) {
        if (marquee.active && event.key === Qt.Key_Escape) {
            marquee.cancel()
            event.accepted = true
            return
        }

        var ctrl = (event.modifiers & Qt.ControlModifier) !== 0
        var shift = (event.modifiers & Qt.ShiftModifier) !== 0

        if (ctrl && (event.key === Qt.Key_Return || event.key === Qt.Key_Enter)) {
            if (grid.currentIndex >= 0)
                root.newTabRequested(grid.currentIndex)
            event.accepted = true
        } else if (ctrl && event.key === Qt.Key_A) {
            root.pane.selectAll()
            event.accepted = true
        } else if (ctrl && event.key === Qt.Key_C) {
            App.copySelection()
            event.accepted = true
        } else if (ctrl && event.key === Qt.Key_X) {
            App.cutSelection()
            event.accepted = true
        } else if (ctrl && event.key === Qt.Key_V) {
            App.paste()
            event.accepted = true
        } else if (event.key === Qt.Key_Escape) {
            root.pane.clearSelection()
            root.pane.filterText = ""
            event.accepted = true
        } else if (event.key === Qt.Key_Backspace) {
            root.pane.goUp()
            event.accepted = true
        } else if (shift && (event.key === Qt.Key_Left || event.key === Qt.Key_Right
                             || event.key === Qt.Key_Up || event.key === Qt.Key_Down)) {
            var columns = Math.max(1, Math.floor(grid.width / grid.cellWidth))
            var delta = event.key === Qt.Key_Left ? -1
                      : event.key === Qt.Key_Right ? 1
                      : event.key === Qt.Key_Up ? -columns
                      : columns
            var target = Math.max(0, Math.min(grid.count - 1, grid.currentIndex + delta))
            if (grid.count > 0) {
                root.setCurrentRow(target)
                root.pane.selectRow(target, ctrl, true)
            }
            event.accepted = true
        }
    }

    GridView {
        id: grid
        anchors.fill: parent
        anchors.margins: Theme.pad
        anchors.rightMargin: Theme.pad + 10
        clip: true
        focus: true
        onActiveFocusChanged: {
            if (activeFocus)
                root.focusGained()
        }
        currentIndex: -1
        model: root.pane.files

        readonly property int columns: Math.max(1, Math.floor(width / Theme.gridCellWidth))
        cellWidth: width > 0 ? Math.floor(width / columns) : Theme.gridCellWidth
        cellHeight: Theme.gridCellHeight
        boundsBehavior: Flickable.StopAtBounds
        keyNavigationWraps: false
        cacheBuffer: 400
        acceptedButtons: Qt.LeftButton

        Keys.onReturnPressed: root.activated(grid.currentIndex)
        Keys.onEnterPressed: root.activated(grid.currentIndex)
        onCountChanged: {
            if (grid.currentIndex >= grid.count)
                grid.currentIndex = -1
        }
        onCurrentIndexChanged: {
            if (!root.suppressSelection && grid.currentIndex >= 0)
                root.pane.selectRow(grid.currentIndex, false, false)
        }
        Keys.onPressed: function (event) {
            root.handleKey(event)
        }

        delegate: Item {
            id: cell

            required property int index
            required property string name
            required property string url
            required property string iconName
            required property bool isDir
            required property bool isSymlink
            required property bool hidden
            required property string mimeType
            required property var size

            property string entryName: name
            property bool entryIsDir: isDir
            property bool selected: root.pane.selectionRevision >= 0 && root.pane.isSelected(cell.index)
            property bool dragSuppressClick: false
            readonly property int clipMark: (App.hasClipboard, App.clipboardMark(url))
            readonly property real contentOpacity: clipMark === 2 ? Theme.cutOpacity : (hidden ? Theme.hiddenOpacity : 1)
            readonly property color folderColor: Theme.folderAccent(name)
            readonly property bool isHovered: cellHover.hovered
            readonly property bool showActions: selected && isDir && root.pane.selectionCount === 1
            readonly property bool cards: Theme.cards
            readonly property bool wantsCount: isDir && (cards || isHovered || selected)
            readonly property real previewTop: 13
            readonly property real previewWidth: grid.cellWidth - 26
            readonly property real previewHeight: Theme.cardPreviewHeight
            readonly property int mediaSize: cards ? Theme.gridFolderSize : Theme.gridIconSize
            readonly property real folderTop: cards
                ? previewTop + (previewHeight - Theme.gridFolderSize) / 2
                : 12
            readonly property real iconTop: cards
                ? previewTop + (previewHeight - mediaSize) / 2
                : 12 + (Theme.gridFolderSize - Theme.gridIconSize) / 2
            readonly property string sizeText: !isDir && size > 0
                ? Qt.locale().formattedDataSize(size, 1)
                : ""
            readonly property string subtitle: isDir
                ? (countText.length === 0 ? ""
                    : (countText === "1" ? qsTr("1 elemento") : qsTr("%1 elementos").arg(countText)))
                : sizeText
            property string countText: ""

            width: grid.cellWidth
            height: grid.cellHeight

            onUrlChanged: cell.countText = ""
            Component.onCompleted: {
                if (wantsCount)
                    countLoader.restart()
            }
            onWantsCountChanged: {
                if (wantsCount && countText.length === 0)
                    countLoader.restart()
            }

            function runAction(kind) {
                if (kind === "open") {
                    root.activated(cell.index)
                } else if (kind === "tab") {
                    root.newTabRequested(cell.index)
                } else {
                    var point = cell.mapToItem(root, cell.width / 2, cell.height / 2)
                    root.contextRequested(cell.index, point.x, point.y)
                }
            }

            Timer {
                id: countLoader

                interval: 140
                onTriggered: {
                    if (!cell.wantsCount)
                        return
                    var info = root.pane.previewRow(cell.index)
                    cell.countText = info.itemCountText !== undefined ? String(info.itemCountText) : ""
                }
            }

            Drag.dragType: Drag.Automatic
            Drag.supportedActions: Qt.CopyAction | Qt.MoveAction
            Drag.hotSpot: Qt.point(Theme.dragHotSpot, Theme.dragHotSpot)
            Drag.onDragFinished: {
                cell.dragSuppressClick = true
                cell.Drag.imageSource = ""
            }

            Gradient {
                id: selectedGradient

                GradientStop { position: 0.0; color: Theme.accentFillTop }
                GradientStop { position: 1.0; color: Theme.accentFillBottom }
            }

            Rectangle {
                anchors.fill: card
                anchors.margins: -3
                radius: card.radius + 3
                color: "transparent"
                border.width: 3
                border.color: Theme.accentGlow
                visible: cell.selected && App.activeStyle === "gradient"
            }

            Rectangle {
                id: card

                anchors.fill: parent
                anchors.margins: 5
                radius: Theme.radiusCard
                border.width: cell.selected ? (App.activeStyle === "flat" ? 0 : 2) : ((cell.clipMark === 1 || cell.cards) ? 1 : 0)
                border.color: (cell.selected || cell.clipMark === 1)
                    ? Theme.accent
                    : (cellHover.hovered ? Theme.accentHairline : Theme.hairline)
                antialiasing: true
                gradient: (cell.selected && App.activeStyle === "gradient" && !(cellDrop.containsDrag && cell.isDir)) ? selectedGradient : null

                color: (cellDrop.containsDrag && cell.isDir)
                    ? Theme.selectionBg
                    : cell.selected && App.activeStyle !== "gradient" ? Theme.accentFillTop
                    : (grid.currentIndex === cell.index && !cell.selected
                        ? Theme.surfaceActive
                        : (cellHover.hovered
                            ? Theme.cardFillHover
                            : (cell.cards ? Theme.cardFill : "transparent")))

                Behavior on color {
                    ColorAnimation { duration: 100 }
                }
            }

            Rectangle {
                visible: cell.cards
                x: 13
                y: cell.previewTop
                width: cell.previewWidth
                height: cell.previewHeight
                radius: Theme.radiusCard - 4
                opacity: cell.contentOpacity
                color: Theme.withAlpha(Theme.fg, 0.04)
            }

            FileIcon {
                anchors.horizontalCenter: parent.horizontalCenter
                anchors.top: parent.top
                anchors.topMargin: cell.isDir ? cell.folderTop : cell.iconTop
                visible: thumbnail.status !== Image.Ready
                opacity: cell.contentOpacity
                icon: cell.iconName
                emblem: cell.isSymlink ? "link" : ""
                tint: cell.isDir ? cell.folderColor : "transparent"
                tintStrength: cell.isDir ? Theme.folderTintStrength : 0
                size: cell.isDir ? Theme.gridFolderSize : cell.mediaSize
            }

            Item {
                id: coverFrame

                visible: cover.status === Image.Ready
                anchors.horizontalCenter: parent.horizontalCenter
                anchors.top: parent.top
                anchors.topMargin: cell.folderTop + Theme.gridFolderSize * 0.37
                width: Theme.gridFolderSize * 0.82
                height: Theme.gridFolderSize * 0.49
                opacity: cell.contentOpacity

                Image {
                    id: cover

                    anchors.fill: parent
                    clip: true
                    source: (App.thumbnails && cell.isDir && cell.url.indexOf("file:") === 0)
                        ? "image://foldercover/" + encodeURIComponent(cell.url)
                        : ""
                    sourceSize.width: Theme.gridCellWidth * 2
                    sourceSize.height: Theme.gridCellWidth * 2
                    fillMode: Image.PreserveAspectCrop
                    asynchronous: true
                    smooth: true
                }
            }

            Image {
                id: thumbnail

                readonly property bool isImage: cell.mimeType.indexOf("image/") === 0
                readonly property bool isVideo: cell.mimeType.indexOf("video/") === 0
                readonly property bool wanted: App.thumbnails && !cell.isDir
                    && cell.url.indexOf("file:") === 0
                    && (isImage || isVideo)
                    && cell.size > 0
                    && cell.size <= (isVideo ? 4 * 1024 * 1024 * 1024
                                             : 30 * 1024 * 1024)

                anchors.horizontalCenter: parent.horizontalCenter
                anchors.top: parent.top
                anchors.topMargin: cell.cards ? cell.previewTop + 6 : cell.iconTop
                width: cell.cards ? cell.previewWidth - 12 : Theme.gridIconSize
                height: cell.cards ? cell.previewHeight - 12 : Theme.gridIconSize
                visible: status === Image.Ready
                opacity: cell.contentOpacity
                source: !wanted
                    ? ""
                    : (isVideo
                        ? "image://thumbnails/" + encodeURIComponent(cell.url)
                        : cell.url)
                sourceSize.width: (cell.cards ? Theme.gridCellWidth : Theme.gridIconSize) * 2
                sourceSize.height: (cell.cards ? Theme.cardPreviewHeight : Theme.gridIconSize) * 2
                fillMode: isVideo && cell.cards ? Image.PreserveAspectCrop : Image.PreserveAspectFit
                clip: true
                asynchronous: true
                autoTransform: true
                smooth: true
            }

            Rectangle {
                visible: cell.cards && thumbnail.isVideo && thumbnail.status === Image.Ready && !cell.showActions
                anchors.right: thumbnail.right
                anchors.bottom: thumbnail.bottom
                anchors.margins: 4
                width: badge.implicitWidth + 12
                height: badge.implicitHeight + 4
                radius: height / 2
                color: Theme.withAlpha(Theme.bg, 0.8)

                Text {
                    id: badge
                    anchors.centerIn: parent
                    text: "▶ " + cell.name.split(".").pop().toUpperCase()
                    color: Theme.fg
                    font.family: Theme.fontFamily
                    font.pixelSize: Theme.fontSize - 4
                }
            }

            Row {
                id: caption

                x: cell.cards ? 13 : (cell.width - width) / 2
                y: Theme.gridTextTop
                spacing: 6
                opacity: cell.contentOpacity

                Rectangle {
                    visible: cell.isDir
                    width: 8
                    height: 8
                    radius: 4
                    anchors.verticalCenter: parent.verticalCenter
                    color: cell.folderColor
                }

                Text {
                    width: cell.cards
                        ? cell.previewWidth - (cell.isDir ? 14 : 0)
                        : Math.min(implicitWidth, grid.cellWidth - 30 - (cell.isDir ? 14 : 0))
                    text: cell.name
                    color: Theme.fg
                    font.family: Theme.fontFamily
                    font.pixelSize: cell.cards ? Theme.fontSize : Theme.fontSize - 1
                    font.weight: cell.selected ? Font.DemiBold : (cell.cards ? Font.Medium : Font.Normal)
                    horizontalAlignment: Text.AlignLeft
                    wrapMode: Text.NoWrap
                    maximumLineCount: 1
                    elide: Text.ElideMiddle
                }
            }

            Text {
                visible: cell.subtitle.length > 0
                         && (cell.cards
                             || (cell.isDir && !cell.showActions && (cell.isHovered || cell.selected)))
                x: cell.cards ? 13 : (cell.width - width) / 2
                y: Theme.gridTextTop + Theme.gridCaptionHeight - (cell.cards ? 2 : 0)
                width: cell.cards ? cell.previewWidth : implicitWidth
                opacity: cell.contentOpacity
                text: cell.subtitle
                elide: Text.ElideRight
                color: Theme.fgMuted
                font.family: Theme.fontFamily
                font.pixelSize: Theme.fontSize - 2
            }

            HoverHandler {
                id: cellHover
            }

            MouseArea {
                id: cellMouse
                anchors.fill: parent
                acceptedButtons: Qt.LeftButton | Qt.RightButton | Qt.MiddleButton
                cursorShape: Qt.PointingHandCursor

                onPressed: function (mouse) {
                    cell.dragSuppressClick = false
                    if (mouse.button === Qt.RightButton) {
                        var point = cell.mapToItem(root, mouse.x, mouse.y)
                        root.contextRequested(cell.index, point.x, point.y)
                    }
                }

                onClicked: function (mouse) {
                    if (mouse.button === Qt.MiddleButton) {
                        if (!cell.dragSuppressClick)
                            root.newTabRequested(cell.index)
                        return
                    }

                    if (mouse.button !== Qt.LeftButton || cell.dragSuppressClick)
                        return

                    grid.forceActiveFocus()

                    var ctrl = (mouse.modifiers & Qt.ControlModifier) !== 0
                    var shift = (mouse.modifiers & Qt.ShiftModifier) !== 0

                    root.setCurrentRow(cell.index)
                    root.pane.selectRow(cell.index, ctrl, shift)

                    if (App.singleClickOpen && !ctrl && !shift)
                        root.activated(cell.index)
                }

                onDoubleClicked: function (mouse) {
                    if (mouse.button === Qt.LeftButton)
                        root.activated(cell.index)
                }

                DragHandler {
                    target: null

                    onActiveChanged: {
                        if (!active)
                            return

                        var uriList = root.pane.dragUriList(cell.index)
                        if (uriList.length === 0)
                            return

                        cell.Drag.imageSource = Theme.dragImageUrl(
                            cell.name, cell.iconName, cell.isSymlink ? "link" : "",
                            root.pane.isSelected(cell.index) ? root.pane.selectionCount : 1)
                        cell.Drag.mimeData = { "text/uri-list": uriList }
                        cell.Drag.active = true
                    }
                }
            }

            Rectangle {
                visible: cell.showActions && cell.cards
                x: quickActions.x - 3
                y: quickActions.y - 2
                width: quickActions.width + 6
                height: quickActions.height + 4
                radius: height / 2
                color: Theme.popup
                border.width: 1
                border.color: Theme.accentHairline
            }

            Row {
                id: quickActions

                visible: cell.showActions
                x: cell.cards ? 13 + cell.previewWidth - width - 8 : (cell.width - width) / 2
                y: cell.cards
                    ? cell.previewTop + cell.previewHeight - height - 8
                    : Theme.gridTextTop + Theme.gridCaptionHeight
                spacing: 2

                Repeater {
                    model: cell.cards
                        ? [
                            { glyph: "→", kind: "open", tip: qsTr("Abrir") },
                            { glyph: "↗", kind: "tab", tip: qsTr("Abrir en pestaña nueva") }
                        ]
                        : [
                            { glyph: "→", kind: "open", tip: qsTr("Abrir") },
                            { glyph: "↗", kind: "tab", tip: qsTr("Abrir en pestaña nueva") },
                            { glyph: "⋯", kind: "menu", tip: qsTr("Más acciones") }
                        ]

                    delegate: Item {
                        id: action

                        required property var modelData

                        width: 28
                        height: 22

                        Accessible.role: Accessible.Button
                        Accessible.name: action.modelData.tip

                        Rectangle {
                            anchors.fill: parent
                            radius: height / 2
                            color: actionMouse.containsMouse ? Theme.accentSoft : "transparent"
                        }

                        Text {
                            anchors.centerIn: parent
                            text: action.modelData.glyph
                            color: Theme.accent
                            font.family: Theme.fontFamily
                            font.pixelSize: Theme.fontSize + 2
                        }

                        MouseArea {
                            id: actionMouse

                            anchors.fill: parent
                            hoverEnabled: true
                            cursorShape: Qt.PointingHandCursor
                            onClicked: cell.runAction(action.modelData.kind)
                        }
                    }
                }
            }

            Item {
                id: moreButton

                visible: cell.cards
                x: 13 + cell.previewWidth - width - 8
                y: cell.previewTop + 8
                width: 28
                height: 28
                opacity: (cell.isHovered || cell.selected) ? 1 : 0

                Accessible.role: Accessible.Button
                Accessible.name: qsTr("Más acciones")

                Behavior on opacity {
                    NumberAnimation { duration: 110 }
                }

                Rectangle {
                    anchors.fill: parent
                    radius: height / 2
                    color: moreMouse.containsMouse ? Theme.accentSoft : Theme.withAlpha(Theme.bg, 0.55)
                    border.width: 1
                    border.color: moreMouse.containsMouse ? Theme.accentHairline : Theme.hairline
                }

                Row {
                    anchors.centerIn: parent
                    spacing: 3

                    Repeater {
                        model: 3

                        delegate: Rectangle {
                            width: 3.5
                            height: 3.5
                            radius: 2
                            color: moreMouse.containsMouse ? Theme.accent : Theme.fg
                        }
                    }
                }

                MouseArea {
                    id: moreMouse

                    anchors.fill: parent
                    enabled: moreButton.opacity > 0.5
                    hoverEnabled: true
                    cursorShape: Qt.PointingHandCursor
                    onClicked: cell.runAction("menu")
                }
            }

            DropArea {
                id: cellDrop
                anchors.fill: parent

                onEntered: function (drag) {
                    drag.accepted = drag.hasUrls
                }

                onDropped: function (drop) {
                    if (!drop.hasUrls) {
                        drop.accepted = false
                        return
                    }

                    var target = cell.isDir ? cell.url : root.pane.currentUrl.toString()
                    root.resolveDrop(target, drop, cellDrop)
                }
            }
        }
    }

    MarqueeSelection {
        id: marquee

        view: grid
        gridMode: true
        cellWidth: grid.cellWidth
        cellHeight: grid.cellHeight

        onStarted: root.marqueeBaseline = root.pane.selectedRows()
        onSelectionRequested: function (rows, mode) { root.pane.selectRows(rows, mode) }
        onFinished: function (rows) { root.finishMarquee(rows) }
        onCancelled: root.cancelMarquee()
        onEmptyClicked: root.clearViewSelection()
    }

    DropArea {
        id: viewDrop
        anchors.fill: grid
        z: -1

        onEntered: function (drag) {
            drag.accepted = drag.hasUrls
        }

        onDropped: function (drop) {
            if (!drop.hasUrls) {
                drop.accepted = false
                return
            }

            root.resolveDrop(root.pane.currentUrl.toString(), drop, viewDrop)
        }
    }

    MouseArea {
        anchors.fill: grid
        acceptedButtons: Qt.RightButton
        z: -1

        onPressed: function (mouse) {
            root.contextRequested(-1, mouse.x, mouse.y)
        }
    }

    SmoothScroll {
        anchors.fill: grid
        flickable: grid
        step: grid.cellHeight * 0.55
    }

    ScrollIndicator {
        anchors.top: parent.top
        anchors.right: parent.right
        anchors.bottom: parent.bottom
        anchors.topMargin: Theme.pad
        anchors.bottomMargin: Theme.pad
        anchors.rightMargin: 2
        flickable: grid
        autoHide: true
    }
}
