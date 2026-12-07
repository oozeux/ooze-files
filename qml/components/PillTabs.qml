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

                width: label.implicitWidth + 2 * Theme.pad + 8
                height: root.segmentHeight

                Accessible.role: Accessible.PageTab
                Accessible.name: modelData.label
                Accessible.selected: segment.selected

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

                Text {
                    id: label

                    anchors.centerIn: parent
                    text: segment.modelData.label
                    color: segment.selected ? Theme.fg : Theme.fgMuted
                    font.family: Theme.fontFamily
                    font.pixelSize: Theme.fontSize - 1
                    font.bold: segment.selected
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
