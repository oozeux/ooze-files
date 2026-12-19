pragma ComponentBehavior: Bound

import QtQuick
import Ooze.Files

Rectangle {
    id: root

    property var parentMenu: null
    property Component submenuComponent: null
    property var items: parentMenu ? parentMenu.openSubItems : []
    property int menuWidth: parentMenu ? 260 : 236
    property real boundsWidth: parentMenu ? parentMenu.boundsWidth : 0
    property real boundsHeight: parentMenu ? parentMenu.boundsHeight : 0
    property int edgeMargin: parentMenu ? parentMenu.edgeMargin : 8
    property int openSubIndex: -1
    property real subRowY: 0
    property var header: null

    readonly property var actionIcons: ({
        "open": "document-open", "openWith": "document-open-with",
        "openTerminal": "utilities-terminal", "terminalHere": "utilities-terminal",
        "preview": "document-preview", "cut": "edit-cut", "copy": "edit-copy",
        "paste": "edit-paste", "copyPath": "edit-copy", "tabCopyPath": "edit-copy",
        "rename": "edit-rename", "bulkRename": "edit-rename",
        "trash": "user-trash", "delete": "user-trash", "deleteForever": "edit-delete",
        "emptyTrash": "user-trash", "restore": "edit-undo",
        "newFolder": "folder-new", "newFile": "document-new",
        "compress": "archive-insert", "compressAs": "archive-insert",
        "extract": "archive-extract", "properties": "document-properties",
        "selectAll": "edit-select-all", "reload": "view-refresh",
        "showInFolder": "folder-open", "searchRecursive": "edit-find",
        "settings": "preferences-system", "addPlace": "bookmark-new",
        "addCurrentPlace": "bookmark-new", "tabNew": "tab-new",
        "tabDuplicate": "tab-new", "tabReopen": "edit-undo",
        "deviceOpen": "document-open", "placeOpen": "document-open",
        "placeOpenTab": "tab-new", "openInTab": "tab-new",
        "placeOpenWindow": "window-new", "openInWindow": "window-new",
        "placeRestoreAll": "edit-undo", "placeEmptyTrash": "user-trash",
        "removePlace": "list-remove", "placeUp": "go-up", "placeDown": "go-down",
        "execute": "system-run", "executeTerminal": "utilities-terminal",
        "makeExecutable": "application-x-executable",
        "window.new": "window-new", "tab.new": "tab-new",
        "edit.undo": "edit-undo", "edit.redo": "edit-redo",
        "tools.terminal": "utilities-terminal", "view.settings": "preferences-system",
        "more": "open-menu-symbolic"
    })
    readonly property var optionIcons: ({
        "view.grid": "view-grid", "view.list": "view-list",
        "sort.ascending": "view-sort-ascending", "sort.descending": "view-sort-descending"
    })
    readonly property int quickHeight: Theme.controlSize + Theme.fontSize + 16

    function iconFor(entry) {
        if (!entry)
            return ""
        if (entry.icon !== undefined && String(entry.icon).length > 0)
            return String(entry.icon)
        if (entry.id !== undefined && actionIcons[entry.id] !== undefined)
            return actionIcons[entry.id]
        return ""
    }

    readonly property bool hasIcons: {
        for (var i = 0; i < items.length; ++i) {
            if (iconFor(items[i]).length > 0)
                return true
        }
        return false
    }

    readonly property real windowX: (parentMenu ? parentMenu.windowX : 0) + x
    readonly property real windowY: (parentMenu ? parentMenu.windowY : 0) + y
    readonly property var openSubItems: openSubIndex >= 0 && openSubIndex < items.length
        && items[openSubIndex] && items[openSubIndex].submenu
        ? items[openSubIndex].submenu
        : []
    readonly property int padding: Math.round(Theme.pad * 0.6)
    readonly property int headerHeight: header ? Math.round(Theme.rowHeight * 1.5) : 0
    readonly property real fullHeight: column.implicitHeight + 2 * padding
                                       + (header ? headerHeight + 6 : 0)
    readonly property real maxWidth: boundsWidth > 0 ? Math.max(120, boundsWidth - 2 * edgeMargin) : menuWidth
    readonly property real maxHeight: boundsHeight > 0 ? Math.max(Theme.rowHeight + 2 * padding, boundsHeight - 2 * edgeMargin) : fullHeight
    readonly property bool scrollable: fullHeight > height

    signal triggered(int index)
    signal triggeredItem(var item)
    signal closed()

    width: Math.min(menuWidth, maxWidth)
    height: Math.min(fullHeight, maxHeight)
    radius: Theme.radiusCard + 2
    color: Theme.popup
    border.width: Theme.borderWidth
    border.color: Theme.hairline
    visible: parentMenu !== null

    x: {
        if (!parentMenu)
            return 0
        var right = parentMenu.windowX + parentMenu.width - 4
        var left = parentMenu.windowX - width + 4
        var target = (boundsWidth > 0 && right + width > boundsWidth - edgeMargin) ? left : right
        return Math.max(edgeMargin, target) - parentMenu.windowX
    }

    y: {
        if (!parentMenu)
            return 0
        var top = parentMenu.windowY + parentMenu.subRowY - parentMenu.padding
        var limit = boundsHeight > 0 ? boundsHeight - height - edgeMargin : top
        return Math.max(edgeMargin, Math.min(limit, top)) - parentMenu.windowY
    }

    function hoverRow(row) {
        if (row.hasSubmenu && row.modelData.enabled !== false) {
            root.subRowY = row.mapToItem(root, 0, 0).y
            root.openSubIndex = row.index
        } else {
            root.openSubIndex = -1
        }
    }

    onVisibleChanged: {
        if (visible) {
            flick.contentY = 0
            fadeIn.restart()
        } else {
            root.openSubIndex = -1
        }
    }

    NumberAnimation {
        id: fadeIn

        target: root
        property: "opacity"
        from: 0
        to: 1
        duration: 120
        easing.type: Easing.OutCubic
    }

    onItemsChanged: {
        flick.contentY = 0
        root.openSubIndex = -1
    }

    MouseArea {
        anchors.fill: parent
        acceptedButtons: Qt.LeftButton | Qt.RightButton
        hoverEnabled: true
        onWheel: function (wheel) { wheel.accepted = true }
    }

    Item {
        id: headerBlock

        visible: root.header !== null
        anchors.top: parent.top
        anchors.left: parent.left
        anchors.right: parent.right
        anchors.topMargin: root.header ? root.padding : 0
        anchors.leftMargin: root.padding + 4
        anchors.rightMargin: root.padding + 4
        height: root.headerHeight

        Rectangle {
            id: headerIcon

            anchors.left: parent.left
            anchors.verticalCenter: parent.verticalCenter
            width: Math.round(root.headerHeight * 0.82)
            height: width
            radius: Math.round(width * 0.34)
            color: Theme.controlFill

            FileIcon {
                anchors.centerIn: parent
                icon: root.header ? (root.header.icon || "") : ""
                size: Math.round(parent.width * 0.62)
            }
        }

        Column {
            anchors.left: headerIcon.right
            anchors.leftMargin: 10
            anchors.right: parent.right
            anchors.verticalCenter: parent.verticalCenter
            spacing: 1

            Text {
                width: parent.width
                text: root.header ? (root.header.title || "") : ""
                color: Theme.fg
                font.family: Theme.fontFamily
                font.pixelSize: Theme.fontSize + 1
                font.weight: Font.DemiBold
                elide: Text.ElideMiddle
            }

            Text {
                visible: text.length > 0
                width: parent.width
                text: root.header ? (root.header.subtitle || "") : ""
                color: Theme.fgMuted
                font.family: Theme.fontFamily
                font.pixelSize: Theme.fontSize - 2
                elide: Text.ElideRight
            }
        }

        Rectangle {
            anchors.left: parent.left
            anchors.right: parent.right
            anchors.bottom: parent.bottom
            anchors.bottomMargin: -3
            height: 1
            color: Theme.hairline
        }
    }

    Flickable {
        id: flick

        anchors.top: headerBlock.bottom
        anchors.left: parent.left
        anchors.right: parent.right
        anchors.bottom: parent.bottom
        anchors.margins: root.padding
        anchors.topMargin: root.header ? 6 : root.padding
        contentWidth: width
        contentHeight: column.implicitHeight
        clip: root.scrollable
        interactive: root.scrollable
        boundsBehavior: Flickable.StopAtBounds

        onMovementStarted: root.openSubIndex = -1

        Column {
            id: column
            width: flick.width
            spacing: 1

            Repeater {
                model: root.items

                delegate: Item {
                    id: row
                    required property int index
                    required property var modelData

                    readonly property bool valid: modelData !== undefined && modelData !== null
                    readonly property string kind: valid && modelData.kind !== undefined ? modelData.kind : ""
                    readonly property bool isSeparator: valid && modelData.separator === true
                    readonly property bool isPlain: valid && kind === "" && !isSeparator
                    readonly property bool isToggle: isPlain && modelData.toggle === true
                    readonly property bool isEnabled: valid && modelData.enabled !== false
                    readonly property bool isDanger: valid && modelData.danger === true
                    readonly property string iconName: isPlain ? root.iconFor(modelData) : ""

                    readonly property bool hasSubmenu: valid
                        && modelData.submenu !== undefined && modelData.submenu.length > 0

                    readonly property bool stacked: kind === "segmented"
                        && segmentLabelMetrics.advanceWidth + segmentTrack.width + 36 > column.width

                    readonly property bool lit: isPlain && isEnabled
                        && (rowMouse.hovered || (hasSubmenu && root.openSubIndex === index))

                    width: column.width
                    height: isSeparator ? 9
                        : (kind === "quick" ? root.quickHeight
                           : (stacked ? Math.round(Theme.rowHeight * 1.8) : Theme.rowHeight))
                    visible: valid

                    Rectangle {
                        visible: row.isSeparator
                        anchors.verticalCenter: parent.verticalCenter
                        anchors.left: parent.left
                        anchors.right: parent.right
                        anchors.leftMargin: 8
                        anchors.rightMargin: 8
                        height: 1
                        color: Theme.hairline
                    }

                    AccentFill {
                        visible: row.lit
                        anchors.fill: parent
                        radius: height / 2
                        capsule: true
                    }

                    FileIcon {
                        id: check
                        visible: row.isPlain && !row.isToggle && row.valid && row.modelData.checked === true
                        anchors.left: parent.left
                        anchors.leftMargin: 12
                        anchors.verticalCenter: parent.verticalCenter
                        icon: "object-select"
                        size: 14
                    }

                    FileIcon {
                        id: actionIcon

                        visible: !check.visible && row.iconName.length > 0
                        anchors.left: parent.left
                        anchors.leftMargin: 12
                        anchors.verticalCenter: parent.verticalCenter
                        icon: row.iconName
                        tint: !row.isEnabled ? Theme.fgMuted
                            : (row.isDanger ? Theme.danger : Theme.accent)
                        tintStrength: 92
                        opacity: row.isEnabled ? 1 : 0.6
                        size: 16
                    }

                    Text {
                        anchors.left: check.visible ? check.right : (root.hasIcons ? actionIcon.right : parent.left)
                        anchors.leftMargin: check.visible ? 8 : 10
                        anchors.right: tail.left
                        anchors.rightMargin: 8
                        anchors.verticalCenter: parent.verticalCenter
                        visible: row.isPlain
                        text: row.valid ? (row.modelData.label || "") : ""
                        color: !row.isEnabled ? Theme.fgMuted
                            : (row.isDanger ? Theme.danger : Theme.fg)
                        font.family: Theme.fontFamily
                        font.pixelSize: Theme.fontSize
                        font.weight: row.lit ? Font.DemiBold : Font.Normal
                        elide: Text.ElideRight
                    }

                    Row {
                        id: tail

                        visible: row.isPlain
                        anchors.right: parent.right
                        anchors.rightMargin: 12
                        anchors.verticalCenter: parent.verticalCenter
                        spacing: 8

                        Rectangle {
                            visible: !row.hasSubmenu && row.valid && row.modelData.hint !== undefined
                                     && String(row.modelData.hint).length > 0
                            anchors.verticalCenter: parent.verticalCenter
                            width: hintText.implicitWidth + 14
                            height: hintText.implicitHeight + 4
                            radius: height / 2
                            color: Theme.controlFill

                            Text {
                                id: hintText
                                anchors.centerIn: parent
                                text: row.valid && row.modelData.hint ? row.modelData.hint : ""
                                color: Theme.fgMuted
                                font.family: Theme.fontFamily
                                font.pixelSize: Theme.fontSize - 2
                            }
                        }

                        Text {
                            visible: row.hasSubmenu
                            anchors.verticalCenter: parent.verticalCenter
                            text: "›"
                            color: Theme.fgMuted
                            font.family: Theme.fontFamily
                            font.pixelSize: Theme.fontSize + 3
                        }

                        Rectangle {
                            id: switchTrack

                            readonly property bool on: row.valid && row.modelData.checked === true

                            visible: row.isToggle
                            anchors.verticalCenter: parent.verticalCenter
                            width: 34
                            height: 20
                            radius: 10
                            color: on ? Theme.accent : Theme.controlFillHover

                            Rectangle {
                                width: 14
                                height: 14
                                radius: 7
                                y: 3
                                x: switchTrack.on ? 17 : 3
                                color: switchTrack.on ? Theme.textOnAccent : Theme.fg

                                Behavior on x {
                                    NumberAnimation { duration: 90 }
                                }
                            }
                        }
                    }

                    Row {
                        id: quickRow

                        visible: row.kind === "quick"
                        anchors.fill: parent
                        anchors.leftMargin: 4
                        anchors.rightMargin: 4

                        Repeater {
                            model: row.kind === "quick" ? row.modelData.buttons : []

                            delegate: Item {
                                id: quick
                                required property var modelData

                                readonly property bool isEnabled: modelData.enabled !== false

                                width: quickRow.width / Math.max(1, row.modelData.buttons.length)
                                height: quickRow.height

                                Column {
                                    anchors.centerIn: parent
                                    spacing: 4
                                    opacity: quick.isEnabled ? 1 : 0.4

                                    Rectangle {
                                        anchors.horizontalCenter: parent.horizontalCenter
                                        width: Theme.controlSize
                                        height: Theme.controlSize
                                        radius: height / 2
                                        color: quickHover.hovered && quick.isEnabled
                                            ? Theme.controlFillHover
                                            : (quick.modelData.danger === true
                                               ? Theme.withAlpha(Theme.danger, 0.14) : Theme.controlFill)

                                        FileIcon {
                                            anchors.centerIn: parent
                                            icon: root.iconFor(quick.modelData)
                                            size: 18
                                            tint: quick.modelData.danger === true ? Theme.danger : Theme.accent
                                            tintStrength: 92
                                        }
                                    }

                                    Text {
                                        anchors.horizontalCenter: parent.horizontalCenter
                                        width: quick.width - 6
                                        horizontalAlignment: Text.AlignHCenter
                                        text: quick.modelData.label || ""
                                        color: Theme.fgMuted
                                        font.family: Theme.fontFamily
                                        font.pixelSize: Theme.fontSize - 2
                                        fontSizeMode: Text.HorizontalFit
                                        minimumPixelSize: 8
                                        elide: Text.ElideRight
                                    }
                                }

                                Accessible.role: Accessible.Button
                                Accessible.name: quick.modelData.label || ""

                                HoverHandler {
                                    id: quickHover
                                    enabled: quick.isEnabled
                                }

                                MouseArea {
                                    anchors.fill: parent
                                    enabled: quick.isEnabled
                                    cursorShape: Qt.PointingHandCursor
                                    onClicked: {
                                        root.triggeredItem(quick.modelData)
                                        root.closed()
                                    }
                                }
                            }
                        }
                    }

                    TextMetrics {
                        id: segmentLabelMetrics

                        font.family: Theme.fontFamily
                        font.pixelSize: Theme.fontSize
                        text: row.valid && row.kind === "segmented" ? (row.modelData.label || "") : ""
                    }

                    Text {
                        visible: row.kind === "segmented"
                        anchors.left: parent.left
                        anchors.leftMargin: 12
                        anchors.right: row.stacked ? parent.right : segmentTrack.left
                        anchors.rightMargin: 8
                        y: row.stacked ? 4 : Math.round((parent.height - height) / 2)
                        text: row.valid ? (row.modelData.label || "") : ""
                        color: Theme.fg
                        font.family: Theme.fontFamily
                        font.pixelSize: Theme.fontSize
                        elide: Text.ElideRight
                    }

                    Rectangle {
                        id: segmentTrack

                        visible: row.kind === "segmented"
                        anchors.right: parent.right
                        anchors.rightMargin: 8
                        y: row.stacked ? parent.height - height - 2 : Math.round((parent.height - height) / 2)
                        width: segmentRow.implicitWidth + 6
                        height: Theme.rowHeight - 6
                        radius: height / 2
                        color: Theme.controlFill

                        Row {
                            id: segmentRow

                            x: 3
                            y: 3
                            spacing: 2

                            Repeater {
                                model: row.kind === "segmented" ? row.modelData.options : []

                                delegate: Item {
                                    id: option
                                    required property var modelData

                                    readonly property string iconName: root.optionIcons[modelData.id] || ""
                                    readonly property bool selected: modelData.checked === true

                                    width: iconName.length > 0 ? 30 : optionText.implicitWidth + 18
                                    height: segmentTrack.height - 6

                                    Accessible.role: Accessible.Button
                                    Accessible.name: option.modelData.label || ""
                                    Accessible.checked: option.selected

                                    Rectangle {
                                        anchors.fill: parent
                                        radius: height / 2
                                        visible: !option.selected && optionHover.hovered
                                        color: Theme.controlFillHover
                                    }

                                    AccentFill {
                                        anchors.fill: parent
                                        radius: height / 2
                                        capsule: true
                                        visible: option.selected
                                    }

                                    FileIcon {
                                        anchors.centerIn: parent
                                        visible: option.iconName.length > 0
                                        icon: option.iconName
                                        size: 14
                                        tint: option.selected ? Theme.accent : "transparent"
                                        tintStrength: option.selected ? 75 : 0
                                    }

                                    Text {
                                        id: optionText
                                        anchors.centerIn: parent
                                        visible: option.iconName.length === 0
                                        text: option.modelData.label || ""
                                        color: option.selected ? Theme.fg : Theme.fgMuted
                                        font.family: Theme.fontFamily
                                        font.pixelSize: Theme.fontSize - 1
                                        font.weight: option.selected ? Font.DemiBold : Font.Normal
                                    }

                                    HoverHandler {
                                        id: optionHover
                                    }

                                    MouseArea {
                                        anchors.fill: parent
                                        cursorShape: Qt.PointingHandCursor
                                        onClicked: root.triggeredItem(option.modelData)
                                    }
                                }
                            }
                        }
                    }

                    HoverHandler {
                        id: rowMouse
                        enabled: row.isPlain
                        onHoveredChanged: {
                            if (hovered)
                                root.hoverRow(row)
                        }
                    }

                    MouseArea {
                        anchors.fill: parent
                        enabled: row.isPlain && row.isEnabled
                        cursorShape: Qt.PointingHandCursor
                        onClicked: {
                            if (row.hasSubmenu) {
                                root.hoverRow(row)
                                return
                            }
                            root.triggered(row.index)
                            root.triggeredItem(row.modelData)
                            if (!row.isToggle)
                                root.closed()
                        }
                    }
                }
            }
        }
    }

    Loader {
        id: subLoader
        active: root.submenuComponent !== null && root.openSubIndex >= 0
                && root.openSubItems.length > 0
        sourceComponent: root.submenuComponent
        z: 2

        onLoaded: {
            item.parentMenu = root
            item.triggeredItem.connect(root.triggeredItem)
            item.closed.connect(root.closed)
        }
    }

    ScrollIndicator {
        flickable: flick
        anchors.right: parent.right
        anchors.top: parent.top
        anchors.bottom: parent.bottom
        anchors.topMargin: root.header ? root.headerHeight + root.padding + 6 : root.padding
        anchors.bottomMargin: root.padding
        anchors.rightMargin: 1
        visible: root.scrollable
    }
}
