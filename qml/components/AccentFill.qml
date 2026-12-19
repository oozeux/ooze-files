import QtQuick
import Ooze.Files

Item {
    id: root

    property real radius: 0
    property bool capsule: false

    Gradient {
        id: shade

        GradientStop { position: 0.0; color: Theme.accentFillTop }
        GradientStop { position: 1.0; color: Theme.accentFillBottom }
    }

    Rectangle {
        anchors.fill: parent
        radius: (App.activeStyle === "gradient" || root.capsule) ? root.radius : Math.min(root.radius, 10)
        antialiasing: true
        color: Theme.accentFillTop
        gradient: App.activeStyle === "gradient" ? shade : null
        border.width: App.activeStyle === "gradient" ? 1 : 0
        border.color: Theme.accentRing
    }

    Rectangle {
        visible: App.activeStyle === "elegant" && root.width > 150
        x: 4
        anchors.verticalCenter: parent.verticalCenter
        width: 5
        height: 5
        radius: 2.5
        color: Theme.accent
    }
}
