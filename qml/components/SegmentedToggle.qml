pragma ComponentBehavior: Bound

import QtQuick
import Ooze.Files

Item {
    id: root

    property var options: []
    property string current: ""

    signal chosen(string value)

    readonly property int inset: 3
    readonly property int segmentHeight: Theme.controlSize - inset * 2

    implicitWidth: row.implicitWidth + inset * 2
    implicitHeight: Theme.controlSize
    width: implicitWidth
    height: implicitHeight

    Rectangle {
        anchors.fill: parent
        radius: height / 2
        color: Theme.controlFill
    }

    Row {
        id: row

        x: root.inset
        y: root.inset
        spacing: 2

        Repeater {
            model: root.options

            delegate: Item {
                id: segment

                required property var modelData

                readonly property bool selected: modelData.value === root.current

                width: root.segmentHeight + 10
                height: root.segmentHeight

                Accessible.role: Accessible.Button
                Accessible.name: modelData.label
                Accessible.checked: segment.selected

                Rectangle {
                    anchors.fill: parent
                    radius: height / 2
                    visible: !segment.selected && segmentHover.hovered
                    color: Theme.controlFillHover
                }

                AccentFill {
                    anchors.fill: parent
                    radius: height / 2
                    visible: segment.selected
                }

                FileIcon {
                    anchors.centerIn: parent
                    icon: segment.modelData.icon
                    size: Theme.iconSize
                    tint: segment.selected ? Theme.accent : "transparent"
                    tintStrength: segment.selected ? 75 : 0
                }

                HoverHandler {
                    id: segmentHover
                }

                MouseArea {
                    anchors.fill: parent
                    cursorShape: Qt.PointingHandCursor
                    onClicked: root.chosen(segment.modelData.value)
                }
            }
        }
    }
}
