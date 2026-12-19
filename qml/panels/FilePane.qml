pragma ComponentBehavior: Bound

import QtQuick
import Ooze.Files

Item {
    id: root

    property var pane: null
    property int paneIndex: 0

    readonly property bool splitMode: App.splitActive
    readonly property bool paneFocused: !root.splitMode || App.focusedPane === root.paneIndex
    readonly property Item view: App.viewMode === "list" ? listView : gridView
    readonly property var crumbs: {
        var all = root.pane ? root.pane.breadcrumb : []
        if (all.length <= 3)
            return all
        var out = [all[0], { name: "…", url: "" }]
        for (var i = all.length - 2; i < all.length; ++i)
            out.push(all[i])
        return out
    }

    signal activated(int row)
    signal newTabRequested(int row)
    signal contextRequested(int row, real x, real y)
    signal dropRequested(var urls, string targetUrl, real x, real y)
    signal countChanged()

    function requestFocus() {
        App.focusPane(root.paneIndex)
        root.view.focusFirst()
    }

    function resetView() {
        gridView.resetView()
        listView.resetView()
    }

    Rectangle {
        id: paneHeader

        anchors.top: parent.top
        anchors.left: parent.left
        anchors.right: parent.right
        height: root.splitMode ? Theme.rowHeight + Theme.pad : 0
        visible: root.splitMode
        color: root.paneFocused ? Theme.accentSoft : "transparent"

        Behavior on color {
            ColorAnimation { duration: 120 }
        }

        Rectangle {
            anchors.top: parent.top
            anchors.left: parent.left
            anchors.right: parent.right
            height: 2
            color: Theme.accent
            visible: root.paneFocused
        }

        Rectangle {
            anchors.bottom: parent.bottom
            anchors.left: parent.left
            anchors.right: parent.right
            height: 1
            color: Theme.hairline
        }

        Row {
            id: crumbRow

            anchors.left: parent.left
            anchors.leftMargin: Theme.pad + 4
            anchors.right: closeButton.visible ? closeButton.left : parent.right
            anchors.rightMargin: Theme.pad
            anchors.verticalCenter: parent.verticalCenter
            spacing: 4
            clip: true

            Repeater {
                model: root.crumbs

                Row {
                    id: crumb

                    required property int index
                    required property var modelData

                    spacing: 4

                    Text {
                        visible: crumb.index > 0
                        anchors.verticalCenter: parent.verticalCenter
                        text: "›"
                        color: Theme.fgMuted
                        font.family: Theme.fontFamily
                        font.pixelSize: Theme.fontSize
                    }

                    Text {
                        id: crumbLabel

                        anchors.verticalCenter: parent.verticalCenter
                        text: crumb.modelData.name
                        color: crumb.index === root.crumbs.length - 1 ? Theme.fg : Theme.fgMuted
                        font.family: Theme.fontFamily
                        font.pixelSize: Theme.fontSize
                        font.bold: crumb.index === root.crumbs.length - 1
                        elide: Text.ElideRight
                        width: Math.min(implicitWidth, 180)

                        MouseArea {
                            anchors.fill: parent
                            enabled: crumb.modelData.url !== ""
                            cursorShape: enabled ? Qt.PointingHandCursor : Qt.ArrowCursor
                            onClicked: {
                                App.focusPane(root.paneIndex)
                                App.goTo(crumb.modelData.url)
                                root.view.focusFirst()
                            }
                        }
                    }
                }
            }
        }

        IconButton {
            id: closeButton

            anchors.right: parent.right
            anchors.rightMargin: Theme.pad
            anchors.verticalCenter: parent.verticalCenter
            visible: root.paneIndex === 1
            icon: "window-close"
            label: qsTr("Cerrar panel")
            buttonSize: Theme.rowHeight
            onClicked: App.closeSplit()
        }
    }

    Item {
        id: body

        anchors.top: paneHeader.bottom
        anchors.left: parent.left
        anchors.right: parent.right
        anchors.bottom: parent.bottom

        Rectangle {
            id: trashBar

            readonly property bool shown: !!root.pane && root.pane.inTrash

            anchors.top: parent.top
            anchors.left: parent.left
            anchors.right: parent.right
            height: shown ? Theme.rowHeight + Theme.pad : 0
            visible: shown
            color: "transparent"

            Rectangle {
                anchors.bottom: parent.bottom
                anchors.left: parent.left
                anchors.right: parent.right
                anchors.leftMargin: Theme.pad
                anchors.rightMargin: Theme.pad
                height: 1
                color: Theme.hairline
            }

            Text {
                anchors.left: parent.left
                anchors.leftMargin: Theme.pad + 6
                anchors.right: emptyButton.left
                anchors.rightMargin: Theme.pad
                anchors.verticalCenter: parent.verticalCenter
                text: qsTr("Papelera")
                color: Theme.fgMuted
                font.family: Theme.fontFamily
                font.pixelSize: Theme.fontSize
                elide: Text.ElideRight
            }

            PillButton {
                id: emptyButton

                anchors.right: parent.right
                anchors.rightMargin: Theme.pad + 6
                anchors.verticalCenter: parent.verticalCenter
                height: Theme.rowHeight
                icon: "user-trash"
                text: qsTr("Vaciar papelera")
                danger: true
                enabled: !!root.pane && root.pane.itemCount > 0
                onClicked: {
                    App.focusPane(root.paneIndex)
                    App.emptyTrash()
                }
            }
        }

        FileGridView {
            id: gridView

            anchors.top: trashBar.bottom
            anchors.left: parent.left
            anchors.right: parent.right
            anchors.bottom: parent.bottom
            pane: root.pane
            paneIndex: root.paneIndex
            visible: App.viewMode !== "list"
            onFocusGained: App.focusPane(root.paneIndex)
            onCountChanged: {
                if (root.paneFocused)
                    root.countChanged()
            }
            onActivated: function (row) { root.activated(row) }
            onNewTabRequested: function (row) { root.newTabRequested(row) }
            onContextRequested: function (row, x, y) {
                App.focusPane(root.paneIndex)
                root.contextRequested(row, x, y)
            }
            onDropRequested: function (urls, targetUrl, x, y) {
                root.dropRequested(urls, targetUrl, x, y)
            }
        }

        FileListView {
            id: listView

            anchors.top: trashBar.bottom
            anchors.left: parent.left
            anchors.right: parent.right
            anchors.bottom: parent.bottom
            pane: root.pane
            paneIndex: root.paneIndex
            visible: App.viewMode === "list"
            onFocusGained: App.focusPane(root.paneIndex)
            onCountChanged: {
                if (root.paneFocused)
                    root.countChanged()
            }
            onActivated: function (row) { root.activated(row) }
            onNewTabRequested: function (row) { root.newTabRequested(row) }
            onContextRequested: function (row, x, y) {
                App.focusPane(root.paneIndex)
                root.contextRequested(row, x, y)
            }
            onDropRequested: function (urls, targetUrl, x, y) {
                root.dropRequested(urls, targetUrl, x, y)
            }
        }

        Text {
            anchors.horizontalCenter: parent.horizontalCenter
            anchors.verticalCenter: parent.verticalCenter
            anchors.verticalCenterOffset: trashBar.height / 2
            visible: !!root.pane && !root.pane.loading && root.pane.itemCount === 0
            text: root.pane && root.pane.filterText.length > 0
                ? qsTr("Sin coincidencias")
                : (root.pane && root.pane.inTrash && root.pane.infoColumns
                    ? qsTr("La papelera está vacía")
                    : (root.pane && root.pane.inRecents ? qsTr("No hay archivos recientes") : qsTr("Esta carpeta está vacía")))
            color: Theme.fgMuted
            font.family: Theme.fontFamily
            font.pixelSize: Theme.fontSize + 1
        }
    }

    TapHandler {
        acceptedButtons: Qt.AllButtons
        gesturePolicy: TapHandler.WithinBounds
        onPressedChanged: {
            if (pressed && !root.paneFocused)
                root.requestFocus()
        }
    }
}
