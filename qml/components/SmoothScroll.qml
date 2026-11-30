import QtQuick
import Ooze.Files

Item {
    id: root

    property Flickable flickable: null
    property real step: Theme.scrollStep
    property int duration: Theme.scrollDuration

    function limitTop() {
        return root.flickable.originY - root.flickable.topMargin
    }

    function limitBottom() {
        var bottom = root.flickable.originY + root.flickable.contentHeight
                     - root.flickable.height + root.flickable.bottomMargin
        return Math.max(root.limitTop(), bottom)
    }

    function clamp(value) {
        return Math.max(root.limitTop(), Math.min(root.limitBottom(), value))
    }

    NumberAnimation {
        id: glide

        target: root.flickable
        property: "contentY"
        duration: root.duration
        easing.type: Easing.OutCubic
    }

    Connections {
        target: root.flickable

        function onMovementStarted() { glide.stop() }
    }

    WheelHandler {
        acceptedDevices: PointerDevice.Mouse | PointerDevice.TouchPad
        acceptedModifiers: Qt.NoModifier

        onWheel: function (event) {
            var view = root.flickable
            if (!view || view.contentHeight <= view.height)
                return

            var precise = event.pixelDelta.y !== 0
            var delta = precise ? event.pixelDelta.y
                                : event.angleDelta.y / 120 * root.step

            view.cancelFlick()

            if (precise) {
                glide.stop()
                view.contentY = root.clamp(view.contentY - delta)
                return
            }

            var base = glide.running ? glide.to : view.contentY
            glide.to = root.clamp(base - delta)
            glide.restart()
        }
    }
}
