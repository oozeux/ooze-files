import QtQuick
import Ooze.Files

Item {
    id: root

    property string icon: ""
    property string label: ""
    property bool active: false
    property bool circle: false
    property bool filled: false
    property int buttonSize: circle ? Theme.controlSize : Theme.rowHeight

    signal clicked()

    implicitWidth: buttonSize
    implicitHeight: buttonSize
    width: buttonSize
    height: buttonSize
    opacity: enabled ? 1 : 0.35

    Accessible.role: Accessible.Button
    Accessible.name: label
    Accessible.onPressAction: root.clicked()

    Rectangle {
        anchors.fill: parent
        radius: root.circle ? height / 2 : Theme.radiusSmall
        border.width: root.active ? 1 : 0
        border.color: Theme.accentRing
        color: {
            if (root.active)
                return Theme.accentSoft
            if (hover.hovered && root.enabled)
                return root.filled ? Theme.controlFillHover : Theme.surfaceHover
            return root.filled ? Theme.controlFill : "transparent"
        }

        Behavior on color {
            ColorAnimation { duration: 90 }
        }
    }

    FileIcon {
        anchors.centerIn: parent
        icon: root.icon
        size: Theme.iconSize
        tint: root.active ? Theme.accent : "transparent"
        tintStrength: root.active ? 75 : 0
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
