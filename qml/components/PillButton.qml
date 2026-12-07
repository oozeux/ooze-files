import QtQuick
import Ooze.Files

Item {
    id: root

    property string text: ""
    property string icon: ""
    property bool primary: false
    property bool danger: false

    signal clicked()

    implicitWidth: content.implicitWidth + 2 * Theme.pad + 8
    implicitHeight: Theme.rowHeight
    width: implicitWidth
    height: implicitHeight
    opacity: enabled ? 1 : 0.4

    Accessible.role: Accessible.Button
    Accessible.name: root.text
    Accessible.onPressAction: root.clicked()

    Rectangle {
        anchors.fill: parent
        visible: !root.primary
        radius: height / 2
        color: hover.hovered && root.enabled ? Theme.controlFillHover : Theme.controlFill
    }

    AccentFill {
        anchors.fill: parent
        visible: root.primary
        radius: height / 2
    }

    Row {
        id: content

        anchors.centerIn: parent
        spacing: 6

        FileIcon {
            visible: root.icon.length > 0
            anchors.verticalCenter: parent.verticalCenter
            icon: root.icon
            size: Theme.iconSize
            tint: root.primary ? Theme.accent : "transparent"
            tintStrength: root.primary ? 75 : 0
        }

        Text {
            visible: root.text.length > 0
            anchors.verticalCenter: parent.verticalCenter
            text: root.text
            color: root.danger ? Theme.danger : Theme.fg
            font.family: Theme.fontFamily
            font.pixelSize: Theme.fontSize - 1
            font.bold: root.primary
        }
    }

    HoverHandler {
        id: hover

        enabled: root.enabled
    }

    MouseArea {
        anchors.fill: parent
        enabled: root.enabled
        cursorShape: Qt.PointingHandCursor
        onClicked: root.clicked()
    }
}
