pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Layouts
import Ooze.Files

Rectangle {
    id: header

    property bool pathEditing: false
    property var crumbs: {
        var all = App.breadcrumb
        if (all.length <= 4)
            return all
        var out = [all[0], { name: "…", url: "" }]
        for (var i = all.length - 3; i < all.length; ++i)
            out.push(all[i])
        return out
    }

    signal sortRequested()
    signal menuRequested()
    signal focusContentRequested()

    color: "transparent"

    function beginPathEdit() {
        pathEditing = true
        pathInput.text = App.currentPath
        pathInput.forceActiveFocus()
        pathInput.selectAll()
    }

    function endPathEdit() {
        pathEditing = false
        focusContentRequested()
    }

    function focusSearch() {
        search.focusInput()
    }

    Connections {
        target: App
        function onFilterTextChanged() {
            if (search.text !== App.filterText)
                search.text = App.filterText
        }
    }

    Rectangle {
        anchors.bottom: parent.bottom
        anchors.left: parent.left
        anchors.right: parent.right
        anchors.leftMargin: Theme.pad
        anchors.rightMargin: Theme.pad
        height: 1
        color: Theme.hairline
    }

    RowLayout {
        anchors.fill: parent
        anchors.leftMargin: Theme.pad + 6
        anchors.rightMargin: Theme.pad + 6
        anchors.bottomMargin: 1
        spacing: 8

        IconButton {
            circle: true
            filled: true
            icon: "go-previous"
            label: qsTr("Atrás")
            enabled: App.canGoBack
            onClicked: App.goBack()
        }

        IconButton {
            circle: true
            filled: true
            icon: "go-next"
            label: qsTr("Adelante")
            enabled: App.canGoForward
            onClicked: App.goForward()
        }

        IconButton {
            circle: true
            filled: true
            icon: "go-up"
            label: qsTr("Subir de carpeta")
            onClicked: App.goUp()
        }

        Item {
            id: pathCapsule

            Layout.fillWidth: true
            Layout.minimumWidth: 120
            Layout.rightMargin: 6
            Layout.preferredHeight: Theme.controlSize
            Layout.alignment: Qt.AlignVCenter
            clip: true

            Rectangle {
                anchors.fill: parent
                radius: height / 2
                opacity: (header.pathEditing || capsuleHover.hovered) ? 1 : 0
                color: header.pathEditing ? Theme.cardFillHover : Theme.controlFill
                border.width: header.pathEditing ? 1 : 0
                border.color: Theme.accent

                Behavior on opacity {
                    NumberAnimation { duration: 110 }
                }
            }

            HoverHandler {
                id: capsuleHover
            }

            Row {
                id: crumbRow
                z: 1
                visible: !header.pathEditing
                anchors.verticalCenter: parent.verticalCenter
                x: Math.min(4, pathCapsule.width - crumbRow.width - 8)
                spacing: 0

                Repeater {
                    id: crumbRepeater
                    model: header.crumbs

                    delegate: Row {
                        id: crumbDelegate
                        required property int index
                        required property var modelData

                        readonly property bool last: index === crumbRepeater.count - 1
                        readonly property bool clipped: crumbRow.x + x < 0 && !last

                        spacing: 0
                        opacity: clipped ? 0 : 1

                        Item {
                            width: crumbContent.implicitWidth + 26
                            height: Theme.controlSize - 8

                            Rectangle {
                                anchors.fill: parent
                                radius: height / 2
                                visible: !crumbDelegate.last
                                color: crumbMouse.hovered && crumbDelegate.modelData.url.length > 0
                                    ? Theme.controlFillHover
                                    : "transparent"
                            }

                            AccentFill {
                                anchors.fill: parent
                                radius: height / 2
                                visible: crumbDelegate.last
                            }

                            Row {
                                id: crumbContent
                                anchors.centerIn: parent
                                spacing: 6

                                FileIcon {
                                    visible: crumbDelegate.modelData.archive === true
                                    anchors.verticalCenter: parent.verticalCenter
                                    icon: "package-x-generic"
                                    tint: Theme.accent
                                    tintStrength: 50
                                    size: Theme.iconSize
                                }

                                Text {
                                    id: crumbLabel
                                    anchors.verticalCenter: parent.verticalCenter
                                    text: crumbDelegate.modelData.name
                                    color: crumbDelegate.last ? Theme.fg : Theme.fgMuted
                                    font.family: Theme.fontFamily
                                    font.pixelSize: Theme.fontSize
                                    font.weight: crumbDelegate.last ? Font.DemiBold : Font.Normal
                                }
                            }

                            HoverHandler {
                                id: crumbMouse
                            }

                            MouseArea {
                                anchors.fill: parent
                                cursorShape: crumbDelegate.modelData.url.length > 0
                                    ? Qt.PointingHandCursor
                                    : Qt.ArrowCursor
                                onClicked: {
                                    if (crumbDelegate.modelData.url.length > 0)
                                        App.goTo(crumbDelegate.modelData.url)
                                }
                            }
                        }

                        Text {
                            anchors.verticalCenter: parent.verticalCenter
                            width: 12
                            horizontalAlignment: Text.AlignHCenter
                            visible: !crumbDelegate.last
                            text: "›"
                            color: Theme.fgMuted
                            opacity: 0.7
                            font.family: Theme.fontFamily
                            font.pixelSize: Theme.fontSize + 2
                        }
                    }
                }
            }

            TextInput {
                id: pathInput
                visible: header.pathEditing
                anchors.fill: parent
                anchors.leftMargin: 16
                anchors.rightMargin: 16
                verticalAlignment: TextInput.AlignVCenter
                clip: true
                color: Theme.fg
                font.family: Theme.fontFamily
                font.pixelSize: Theme.fontSize
                selectionColor: Theme.accent
                selectedTextColor: Theme.textOnAccent

                onAccepted: {
                    var target = text
                    header.endPathEdit()
                    App.goTo(target)
                }

                Keys.onEscapePressed: header.endPathEdit()
            }

            MouseArea {
                anchors.fill: parent
                enabled: !header.pathEditing
                onClicked: header.beginPathEdit()
            }
        }

        SearchField {
            id: search
            Layout.preferredWidth: 230
            Layout.alignment: Qt.AlignVCenter
            controlWidth: 230
            placeholder: qsTr("Filtrar en esta carpeta")
            onTextChanged: {
                if (search.text !== App.filterText)
                    App.setFilterText(search.text)
            }
            onAccepted: header.focusContentRequested()
            onCancelled: header.focusContentRequested()
        }

        SegmentedToggle {
            Layout.alignment: Qt.AlignVCenter
            current: App.viewMode === "list" ? "list" : "grid"
            options: [
                { icon: "view-grid", value: "grid", label: qsTr("Ver como cuadrícula") },
                { icon: "view-list", value: "list", label: qsTr("Ver como lista") }
            ]
            onChosen: function (value) { App.setViewMode(value) }
        }

        IconButton {
            circle: true
            icon: App.sortDescending ? "view-sort-descending" : "view-sort-ascending"
            label: qsTr("Ordenar por")
            onClicked: header.sortRequested()
        }

        IconButton {
            circle: true
            icon: "open-menu-symbolic"
            label: qsTr("Menú")
            onClicked: header.menuRequested()
        }
    }
}
