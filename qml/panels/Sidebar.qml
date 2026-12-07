pragma ComponentBehavior: Bound

import QtQuick
import Ooze.Files

Rectangle {
    id: sidebar

    color: Theme.sidebarFill

    component SectionLabel: Text {
        width: parent.width
        height: 28
        leftPadding: Theme.pad + 10
        verticalAlignment: Text.AlignVCenter
        color: Theme.fgMuted
        font.family: Theme.fontFamily
        font.pixelSize: Theme.fontSize - 3
        font.letterSpacing: 1.4
        font.weight: Font.DemiBold
        opacity: 0.85
    }

    component SectionBreak: Item {
        width: parent.width
        height: 17

        Rectangle {
            anchors.verticalCenter: parent.verticalCenter
            x: Theme.pad + 8
            width: parent.width - (Theme.pad + 8) * 2
            height: 1
            color: Theme.hairline
        }
    }

    signal dropRequested(var urls, string targetUrl, real x, real y)
    signal contextRequested(string kind, var item, real x, real y)
    signal connectRequested()

    function resolveDrop(targetUrl, drop, area) {
        var scene = area.mapToItem(null, drop.x, drop.y)
        var action = (drop.supportedActions & Qt.CopyAction) ? Qt.CopyAction : drop.proposedAction
        drop.accept(action)
        sidebar.dropRequested(drop.urls, targetUrl, scene.x, scene.y)
    }

    readonly property var placeItems: App.places.filter(function (p) { return p.section === "places" })
    readonly property var recentItems: App.places.filter(function (p) { return p.section === "recent" })
    readonly property var systemItems: App.places.filter(function (p) { return p.section === "system" })
    readonly property var deviceItems: App.devices
    readonly property var networkList: App.networkItems

    property string dragPlaceId: ""
    property int dragInsertIndex: -1
    property real ghostY: 0
    property string ghostName: ""
    property string ghostIcon: ""

    function insertIndexAt(columnY) {
        var count = placesRepeater.count
        for (var i = 0; i < count; ++i) {
            var item = placesRepeater.itemAt(i)
            if (item && columnY < item.y + item.height / 2)
                return i
        }
        return count
    }

    function insertLineY(index) {
        var count = placesRepeater.count
        if (count === 0)
            return 0
        if (index >= count) {
            var last = placesRepeater.itemAt(count - 1)
            return last ? last.y + last.height : 0
        }
        var item = placesRepeater.itemAt(index)
        return item ? item.y : 0
    }

    function beginPlaceDrag(place) {
        sidebar.dragPlaceId = place.id
        sidebar.ghostName = place.name
        sidebar.ghostIcon = place.icon
    }

    function updatePlaceDrag(sceneX, sceneY) {
        var local = sidebar.mapFromItem(null, sceneX, sceneY)
        sidebar.ghostY = local.y - Theme.rowHeight / 2

        if (local.x < 0 || local.x > sidebar.width) {
            sidebar.dragInsertIndex = -1
            return
        }

        var edge = Theme.rowHeight
        if (local.y < flick.y + edge)
            flick.contentY = Math.max(0, flick.contentY - 8)
        else if (local.y > flick.y + flick.height - edge)
            flick.contentY = Math.max(0, Math.min(flick.contentHeight - flick.height, flick.contentY + 8))

        var inColumn = column.mapFromItem(null, sceneX, sceneY)
        sidebar.dragInsertIndex = sidebar.insertIndexAt(inColumn.y)
    }

    function endPlaceDrag() {
        var id = sidebar.dragPlaceId
        var index = sidebar.dragInsertIndex
        sidebar.dragPlaceId = ""
        sidebar.dragInsertIndex = -1
        if (id !== "" && index >= 0)
            App.movePlace(id, index)
    }

    Rectangle {
        anchors.right: parent.right
        width: 1
        height: parent.height
        color: Theme.hairline
    }

    Flickable {
        id: flick
        anchors.fill: parent
        anchors.topMargin: Theme.pad + 2
        anchors.bottomMargin: Theme.pad
        clip: true
        contentHeight: column.height
        boundsBehavior: Flickable.StopAtBounds

        Column {
            id: column
            width: parent.width
            spacing: 2

            SectionLabel { text: qsTr("LUGARES") }

            Repeater {
                id: placesRepeater
                model: sidebar.placeItems
                delegate: placeDelegate
            }

            SectionBreak {}

            SectionLabel { text: qsTr("RECIENTES") }

            Repeater {
                model: sidebar.recentItems
                delegate: placeDelegate
            }

            SectionBreak {}

            SectionLabel { text: qsTr("SISTEMA") }

            Repeater {
                model: sidebar.systemItems
                delegate: placeDelegate
            }

            SectionBreak {
                visible: sidebar.deviceItems.length > 0
                height: visible ? 17 : 0
            }

            SectionLabel {
                visible: sidebar.deviceItems.length > 0
                height: visible ? 28 : 0
                text: qsTr("DISPOSITIVOS")
            }

            Repeater {
                model: sidebar.deviceItems
                delegate: deviceDelegate
            }

            SectionBreak {
                visible: App.networkEnabled
                height: visible ? 17 : 0
            }

            SectionLabel {
                visible: App.networkEnabled
                height: visible ? 28 : 0
                text: qsTr("RED")
            }

            Repeater {
                model: App.networkEnabled ? sidebar.networkList : []
                delegate: networkDelegate
            }

            Loader {
                active: App.networkEnabled
                visible: active
                width: parent.width
                height: active ? Theme.sidebarRowHeight : 0
                sourceComponent: connectRow
            }
        }
    }

    Rectangle {
        id: insertLine

        visible: sidebar.dragPlaceId !== "" && sidebar.dragInsertIndex >= 0
        parent: flick.contentItem
        x: Theme.pad
        width: sidebar.width - Theme.pad * 2
        height: 2
        radius: 1
        y: sidebar.insertLineY(sidebar.dragInsertIndex) - 1
        color: Theme.accent
        z: 10
    }

    Rectangle {
        id: dragGhost

        visible: sidebar.dragPlaceId !== ""
        x: Theme.pad * 0.5
        y: sidebar.ghostY
        width: sidebar.width - Theme.pad
        height: Theme.sidebarRowHeight
        radius: height / 2
        color: Theme.surfaceActive
        opacity: 0.9
        z: 20

        FileIcon {
            id: ghostIconItem
            anchors.left: parent.left
            anchors.leftMargin: Theme.pad + 6
            anchors.verticalCenter: parent.verticalCenter
            icon: sidebar.ghostIcon
            size: Theme.sidebarIconSize
        }

        Text {
            anchors.left: ghostIconItem.right
            anchors.leftMargin: 10
            anchors.right: parent.right
            anchors.rightMargin: Theme.pad
            anchors.verticalCenter: parent.verticalCenter
            text: sidebar.ghostName
            color: Theme.fg
            font.family: Theme.fontFamily
            font.pixelSize: Theme.fontSize
            elide: Text.ElideRight
        }
    }

    Component {
        id: deviceDelegate

        Item {
            id: deviceRow

            required property var modelData

            readonly property bool mounted: modelData.mounted === true
            readonly property bool isCurrent: mounted
                && (App.currentUrl.toString() === modelData.mountUrl
                    || App.currentUrl.toString().indexOf(modelData.mountUrl + "/") === 0)

            width: column.width
            height: Theme.sidebarRowHeight
            Accessible.role: Accessible.ListItem
            Accessible.name: modelData.name

            Rectangle {
                anchors.fill: parent
                anchors.leftMargin: Theme.pad
                anchors.rightMargin: Theme.pad
                radius: height / 2
                visible: !deviceRow.isCurrent || deviceDrop.containsDrag
                color: deviceDrop.containsDrag
                    ? Theme.selectionBg
                    : (deviceHover.hovered ? Theme.controlFill : "transparent")
            }

            AccentFill {
                anchors.fill: parent
                anchors.leftMargin: Theme.pad
                anchors.rightMargin: Theme.pad
                radius: height / 2
                visible: deviceRow.isCurrent && !deviceDrop.containsDrag
            }

            FileIcon {
                id: deviceIcon
                anchors.left: parent.left
                anchors.leftMargin: Theme.pad + 12
                anchors.verticalCenter: parent.verticalCenter
                icon: deviceRow.modelData.icon
                tint: Theme.accent
                tintStrength: deviceRow.isCurrent ? 75 : 50
                size: Theme.sidebarIconSize
                opacity: deviceRow.mounted ? 1 : Theme.inactiveOpacity
            }

            Rectangle {
                id: deviceBadge

                anchors.right: deviceIcon.right
                anchors.bottom: deviceIcon.bottom
                anchors.rightMargin: -4
                anchors.bottomMargin: -3
                width: deviceRow.mounted ? 8 : 11
                height: width
                radius: width / 2
                color: deviceRow.mounted ? Theme.accent : Theme.surfaceAlt
                border.width: deviceRow.mounted ? 0 : 1
                border.color: Theme.fgMuted

                Rectangle {
                    visible: !deviceRow.mounted
                    anchors.centerIn: parent
                    width: 5
                    height: 1.5
                    radius: 1
                    color: Theme.fgMuted
                }
            }

            Text {
                anchors.left: deviceIcon.right
                anchors.leftMargin: 12
                anchors.right: ejectButton.visible ? ejectButton.left : parent.right
                anchors.rightMargin: Theme.pad
                anchors.verticalCenter: parent.verticalCenter
                text: deviceRow.modelData.name
                font.italic: !deviceRow.mounted
                color: deviceRow.mounted ? Theme.fg : Theme.fgMuted
                font.weight: deviceRow.isCurrent ? Font.DemiBold : Font.Normal
                font.family: Theme.fontFamily
                font.pixelSize: Theme.fontSize
                elide: Text.ElideRight
            }

            HoverHandler {
                id: deviceHover
            }

            MouseArea {
                anchors.fill: parent
                acceptedButtons: Qt.LeftButton | Qt.RightButton
                cursorShape: Qt.PointingHandCursor
                onClicked: function (mouse) {
                    if (mouse.button === Qt.RightButton) {
                        var scene = mapToItem(null, mouse.x, mouse.y)
                        sidebar.contextRequested("device", deviceRow.modelData, scene.x, scene.y)
                        return
                    }

                    App.openDevice(deviceRow.modelData.objectPath)
                }
            }

            Item {
                id: ejectButton

                visible: deviceRow.mounted
                anchors.right: parent.right
                anchors.rightMargin: Theme.pad + 8
                anchors.verticalCenter: parent.verticalCenter
                width: 24
                height: 24

                Rectangle {
                    anchors.fill: parent
                    radius: height / 2
                    color: ejectHover.hovered ? Theme.controlFillHover : "transparent"
                }

                FileIcon {
                    anchors.centerIn: parent
                    icon: "media-eject"
                    size: 14
                }

                HoverHandler {
                    id: ejectHover
                }

                MouseArea {
                    anchors.fill: parent
                    cursorShape: Qt.PointingHandCursor
                    onClicked: {
                        if (deviceRow.modelData.removable)
                            App.ejectDevice(deviceRow.modelData.objectPath)
                        else
                            App.unmountDevice(deviceRow.modelData.objectPath)
                    }
                }
            }

            DropArea {
                id: deviceDrop
                anchors.fill: parent
                enabled: deviceRow.mounted

                onEntered: function (drag) {
                    drag.accepted = drag.hasUrls
                }

                onDropped: function (drop) {
                    if (!drop.hasUrls) {
                        drop.accepted = false
                        return
                    }

                    sidebar.resolveDrop(deviceRow.modelData.mountUrl, drop, deviceDrop)
                }
            }
        }
    }

    Component {
        id: connectRow

        Item {
            id: connectItem

            Rectangle {
                anchors.fill: parent
                anchors.leftMargin: Theme.pad
                anchors.rightMargin: Theme.pad
                radius: height / 2
                color: connectHover.hovered ? Theme.controlFill : "transparent"
            }

            FileIcon {
                id: connectIcon
                anchors.left: parent.left
                anchors.leftMargin: Theme.pad + 12
                anchors.verticalCenter: parent.verticalCenter
                icon: "list-add"
                tint: Theme.accent
                tintStrength: 50
                size: Theme.sidebarIconSize
            }

            Text {
                anchors.left: connectIcon.right
                anchors.leftMargin: 12
                anchors.right: parent.right
                anchors.rightMargin: Theme.pad
                anchors.verticalCenter: parent.verticalCenter
                text: qsTr("Conectar a servidor…")
                color: Theme.fgMuted
                font.family: Theme.fontFamily
                font.pixelSize: Theme.fontSize
                elide: Text.ElideRight
            }

            HoverHandler {
                id: connectHover
            }

            MouseArea {
                anchors.fill: parent
                cursorShape: Qt.PointingHandCursor
                onClicked: sidebar.connectRequested()
            }
        }
    }

    Component {
        id: networkDelegate

        Item {
            id: networkRow

            required property var modelData

            readonly property bool mounted: modelData.mounted === true
            readonly property bool isCurrent: mounted
                && (App.currentUrl.toString() === modelData.mountUrl
                    || App.currentUrl.toString().indexOf(modelData.mountUrl + "/") === 0)

            width: column.width
            height: Theme.sidebarRowHeight
            Accessible.role: Accessible.ListItem
            Accessible.name: modelData.name

            Rectangle {
                anchors.fill: parent
                anchors.leftMargin: Theme.pad
                anchors.rightMargin: Theme.pad
                radius: height / 2
                visible: !networkRow.isCurrent || networkDrop.containsDrag
                color: networkDrop.containsDrag
                    ? Theme.selectionBg
                    : (networkHover.hovered ? Theme.controlFill : "transparent")
            }

            AccentFill {
                anchors.fill: parent
                anchors.leftMargin: Theme.pad
                anchors.rightMargin: Theme.pad
                radius: height / 2
                visible: networkRow.isCurrent && !networkDrop.containsDrag
            }

            FileIcon {
                id: networkIcon
                anchors.left: parent.left
                anchors.leftMargin: Theme.pad + 12
                anchors.verticalCenter: parent.verticalCenter
                icon: networkRow.modelData.icon
                tint: Theme.accent
                tintStrength: networkRow.isCurrent ? 75 : 50
                size: Theme.sidebarIconSize
                opacity: networkRow.mounted ? 1 : Theme.inactiveOpacity
            }

            Rectangle {
                visible: networkRow.mounted
                anchors.right: networkIcon.right
                anchors.bottom: networkIcon.bottom
                anchors.rightMargin: -4
                anchors.bottomMargin: -3
                width: 8
                height: 8
                radius: 4
                color: Theme.accent
            }

            Text {
                anchors.left: networkIcon.right
                anchors.leftMargin: 12
                anchors.right: disconnectButton.visible ? disconnectButton.left : parent.right
                anchors.rightMargin: Theme.pad
                anchors.verticalCenter: parent.verticalCenter
                text: networkRow.modelData.name
                font.italic: !networkRow.mounted
                color: networkRow.mounted ? Theme.fg : Theme.fgMuted
                font.weight: networkRow.isCurrent ? Font.DemiBold : Font.Normal
                font.family: Theme.fontFamily
                font.pixelSize: Theme.fontSize
                elide: Text.ElideRight
            }

            HoverHandler {
                id: networkHover
            }

            MouseArea {
                anchors.fill: parent
                acceptedButtons: Qt.LeftButton | Qt.RightButton
                cursorShape: Qt.PointingHandCursor
                onClicked: function (mouse) {
                    if (mouse.button === Qt.RightButton) {
                        var scene = mapToItem(null, mouse.x, mouse.y)
                        sidebar.contextRequested("network", networkRow.modelData, scene.x, scene.y)
                        return
                    }

                    App.openNetwork(networkRow.modelData.url)
                }
            }

            Item {
                id: disconnectButton

                visible: networkRow.mounted
                anchors.right: parent.right
                anchors.rightMargin: Theme.pad + 8
                anchors.verticalCenter: parent.verticalCenter
                width: 24
                height: 24

                Rectangle {
                    anchors.fill: parent
                    radius: height / 2
                    color: disconnectHover.hovered ? Theme.controlFillHover : "transparent"
                }

                FileIcon {
                    anchors.centerIn: parent
                    icon: "media-eject"
                    size: 14
                }

                HoverHandler {
                    id: disconnectHover
                }

                MouseArea {
                    anchors.fill: parent
                    cursorShape: Qt.PointingHandCursor
                    onClicked: App.disconnectNetwork(networkRow.modelData.url)
                }
            }

            DropArea {
                id: networkDrop
                anchors.fill: parent
                enabled: networkRow.mounted

                onEntered: function (drag) {
                    drag.accepted = drag.hasUrls
                }

                onDropped: function (drop) {
                    if (!drop.hasUrls) {
                        drop.accepted = false
                        return
                    }

                    sidebar.resolveDrop(networkRow.modelData.mountUrl, drop, networkDrop)
                }
            }
        }
    }

    Component {
        id: placeDelegate

        Item {
            id: placeRow

            required property var modelData

            width: column.width
            height: Theme.sidebarRowHeight
            Accessible.role: Accessible.ListItem
            Accessible.name: modelData.name

            readonly property bool isCurrent: App.currentUrl.toString() === modelData.url
            readonly property bool reorderable: modelData.section === "places"
            readonly property bool beingDragged: sidebar.dragPlaceId !== "" && sidebar.dragPlaceId === modelData.id
            property bool suppressClick: false

            opacity: beingDragged ? 0.4 : 1

            Rectangle {
                anchors.fill: parent
                anchors.leftMargin: Theme.pad
                anchors.rightMargin: Theme.pad
                radius: height / 2
                visible: !placeRow.isCurrent || placeDrop.containsDrag
                color: placeDrop.containsDrag
                    ? Theme.selectionBg
                    : (placeHover.hovered ? Theme.controlFill : "transparent")
            }

            AccentFill {
                anchors.fill: parent
                anchors.leftMargin: Theme.pad
                anchors.rightMargin: Theme.pad
                radius: height / 2
                visible: placeRow.isCurrent && !placeDrop.containsDrag
            }

            FileIcon {
                id: placeIcon
                anchors.left: parent.left
                anchors.leftMargin: Theme.pad + 12
                anchors.verticalCenter: parent.verticalCenter
                icon: placeRow.modelData.icon
                tint: Theme.accent
                tintStrength: placeRow.isCurrent ? 75 : 50
                size: Theme.sidebarIconSize
            }

            Text {
                anchors.left: placeIcon.right
                anchors.leftMargin: 12
                anchors.right: parent.right
                anchors.rightMargin: Theme.pad
                anchors.verticalCenter: parent.verticalCenter
                text: placeRow.modelData.name
                color: Theme.fg
                font.family: Theme.fontFamily
                font.pixelSize: Theme.fontSize
                font.weight: placeRow.isCurrent ? Font.DemiBold : Font.Normal
                elide: Text.ElideRight
            }

            HoverHandler {
                id: placeHover
            }

            MouseArea {
                anchors.fill: parent
                acceptedButtons: Qt.LeftButton | Qt.RightButton
                cursorShape: Qt.PointingHandCursor
                onPressed: placeRow.suppressClick = false
                onClicked: function (mouse) {
                    if (placeRow.suppressClick)
                        return

                    if (mouse.button === Qt.RightButton) {
                        if (placeRow.reorderable) {
                            var scene = mapToItem(null, mouse.x, mouse.y)
                            sidebar.contextRequested("place", placeRow.modelData, scene.x, scene.y)
                        }
                        return
                    }

                    App.goTo(placeRow.modelData.url)
                }

                DragHandler {
                    id: reorderHandler

                    target: null
                    enabled: placeRow.reorderable
                    acceptedButtons: Qt.LeftButton

                    onActiveChanged: {
                        if (active) {
                            placeRow.suppressClick = true
                            sidebar.beginPlaceDrag(placeRow.modelData)
                            sidebar.updatePlaceDrag(centroid.scenePosition.x, centroid.scenePosition.y)
                        } else {
                            Qt.callLater(sidebar.endPlaceDrag)
                        }
                    }

                    onCentroidChanged: {
                        if (active)
                            sidebar.updatePlaceDrag(centroid.scenePosition.x, centroid.scenePosition.y)
                    }
                }
            }

            DropArea {
                id: placeDrop
                anchors.fill: parent

                onEntered: function (drag) {
                    drag.accepted = drag.hasUrls
                }

                onDropped: function (drop) {
                    if (!drop.hasUrls) {
                        drop.accepted = false
                        return
                    }

                    sidebar.resolveDrop(placeRow.modelData.url, drop, placeDrop)
                }
            }
        }
    }
}
