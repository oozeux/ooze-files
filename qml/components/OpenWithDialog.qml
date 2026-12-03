pragma ComponentBehavior: Bound

import QtQuick
import Ooze.Files

Item {
    id: root

    signal closed()

    anchors.fill: parent
    visible: false
    z: 260

    property int row: -1
    property var catalog: ({})
    property string query: ""
    property string filter: "all"
    property int activeIndex: -1
    property bool remember: false

    readonly property var apps: root.catalog.apps !== undefined ? root.catalog.apps : []
    readonly property string mimeName: root.catalog.mimeName !== undefined ? root.catalog.mimeName : ""
    readonly property var groupLabels: ({
        "internet": qsTr("Internet"),
        "office": qsTr("Oficina"),
        "media": qsTr("Multimedia"),
        "graphics": qsTr("Gráficos"),
        "development": qsTr("Desarrollo"),
        "games": qsTr("Juegos"),
        "utilities": qsTr("Utilidades")
    })
    readonly property var groupOrder: ["internet", "office", "media", "graphics", "development", "games", "utilities"]
    readonly property var filters: root.buildFilters(root.apps)
    readonly property var entries: root.buildEntries(root.apps, root.query, root.filter)
    readonly property var currentApp: root.activeIndex >= 0 && root.activeIndex < root.entries.length
        && !root.entries[root.activeIndex].header ? root.entries[root.activeIndex].app : null
    readonly property bool wide: card.width >= 640

    function open(targetRow) {
        var data = App.openWithCatalog(targetRow)
        if (data.apps === undefined)
            return
        root.row = targetRow
        root.catalog = data
        root.query = ""
        root.filter = "all"
        root.remember = false
        input.text = ""
        root.activeIndex = root.firstSelectable()
        root.visible = true
        input.forceActiveFocus()
    }

    function close() {
        if (!root.visible)
            return
        root.visible = false
        root.catalog = ({})
        root.row = -1
        root.closed()
    }

    function launch(always) {
        if (!root.currentApp)
            return
        var appId = root.currentApp.id
        var target = root.row
        var save = always || root.remember
        root.close()
        App.openRowWithApp(target, appId, save)
    }

    function buildFilters(apps) {
        var present = {}
        for (var i = 0; i < apps.length; ++i) {
            for (var g = 0; g < apps[i].groups.length; ++g)
                present[apps[i].groups[g]] = true
        }

        var list = [{ id: "all", label: qsTr("Todas") }]
        for (var k = 0; k < root.groupOrder.length; ++k) {
            var id = root.groupOrder[k]
            if (present[id])
                list.push({ id: id, label: root.groupLabels[id] })
        }
        return list
    }

    function tokensOf(text) {
        var raw = text.trim().toLowerCase().split(/\s+/)
        var tokens = []
        for (var i = 0; i < raw.length; ++i) {
            if (raw[i].length > 0)
                tokens.push(raw[i])
        }
        return tokens
    }

    function matchScore(app, tokens) {
        var name = app.name.toLowerCase()
        var total = 0
        for (var i = 0; i < tokens.length; ++i) {
            if (app.search.indexOf(tokens[i]) < 0)
                return -1
            var position = name.indexOf(tokens[i])
            if (position < 0)
                total += 4
            else if (position === 0)
                total += 0
            else if (name.charAt(position - 1) === " ")
                total += 1
            else
                total += 2
        }
        return total
    }

    function buildEntries(apps, text, group) {
        var tokens = root.tokensOf(text)
        var pool = []

        for (var i = 0; i < apps.length; ++i) {
            var app = apps[i]
            if (group !== "all" && app.groups.indexOf(group) < 0)
                continue
            if (tokens.length === 0) {
                pool.push({ app: app, score: 0, order: i })
                continue
            }
            var score = root.matchScore(app, tokens)
            if (score >= 0)
                pool.push({ app: app, score: score, order: i })
        }

        var result = []

        if (tokens.length > 0) {
            pool.sort(function (a, b) {
                if (a.score !== b.score)
                    return a.score - b.score
                if (a.app.recommended !== b.app.recommended)
                    return a.app.recommended ? -1 : 1
                return a.order - b.order
            })
            for (var s = 0; s < pool.length; ++s)
                result.push({ header: false, app: pool[s].app })
            return result
        }

        var recommended = []
        var recent = []
        var others = []
        for (var j = 0; j < pool.length; ++j) {
            var candidate = pool[j].app
            if (candidate.recommended)
                recommended.push(candidate)
            else if (candidate.recentRank >= 0)
                recent.push(candidate)
            else
                others.push(candidate)
        }
        recent.sort(function (a, b) { return a.recentRank - b.recentRank })

        var sections = [
            { label: qsTr("Recomendadas para este archivo"), items: recommended },
            { label: qsTr("Usadas recientemente"), items: recent },
            { label: qsTr("Todas las aplicaciones"), items: others }
        ]

        for (var n = 0; n < sections.length; ++n) {
            if (sections[n].items.length === 0)
                continue
            result.push({ header: true, label: sections[n].label })
            for (var m = 0; m < sections[n].items.length; ++m)
                result.push({ header: false, app: sections[n].items[m] })
        }
        return result
    }

    function firstSelectable() {
        for (var i = 0; i < root.entries.length; ++i) {
            if (!root.entries[i].header)
                return i
        }
        return -1
    }

    function move(delta) {
        if (root.entries.length === 0)
            return

        var step = delta > 0 ? 1 : -1
        var remaining = Math.abs(delta)
        var index = root.activeIndex
        while (remaining > 0) {
            var next = index + step
            while (next >= 0 && next < root.entries.length && root.entries[next].header)
                next += step
            if (next < 0 || next >= root.entries.length)
                break
            index = next
            --remaining
        }

        if (index < 0)
            index = root.firstSelectable()
        root.activeIndex = index
        if (index >= 0)
            list.positionViewAtIndex(index, ListView.Contain)
    }

    function cycleFilter(delta) {
        var position = 0
        for (var i = 0; i < root.filters.length; ++i) {
            if (root.filters[i].id === root.filter)
                position = i
        }
        var next = (position + delta + root.filters.length) % root.filters.length
        root.filter = root.filters[next].id
    }

    onEntriesChanged: {
        root.activeIndex = root.firstSelectable()
        if (list)
            list.positionViewAtBeginning()
    }

    Rectangle {
        anchors.fill: parent
        color: Qt.rgba(0, 0, 0, 0.45)
    }

    MouseArea {
        anchors.fill: parent
        onClicked: root.close()
    }

    Rectangle {
        id: card

        anchors.centerIn: parent
        width: Math.min(780, root.width - 4 * Theme.pad)
        height: Math.min(540, root.height - 4 * Theme.pad)
        radius: Theme.radius
        color: Theme.popup
        border.width: Theme.borderWidth
        border.color: Theme.border

        MouseArea {
            anchors.fill: parent
        }

        Item {
            id: header

            anchors.top: parent.top
            anchors.left: parent.left
            anchors.right: parent.right
            height: Theme.headerHeight

            FileIcon {
                id: headerIcon

                anchors.left: parent.left
                anchors.leftMargin: Theme.pad + 4
                anchors.verticalCenter: parent.verticalCenter
                icon: "document-open-with"
                size: 20
            }

            Column {
                anchors.left: headerIcon.right
                anchors.leftMargin: Theme.pad
                anchors.right: closeButton.left
                anchors.rightMargin: Theme.pad
                anchors.verticalCenter: parent.verticalCenter

                Text {
                    width: parent.width
                    text: qsTr("Abrir con")
                    color: Theme.fg
                    font.family: Theme.fontFamily
                    font.pixelSize: Theme.fontSize + 2
                    font.bold: true
                    elide: Text.ElideRight
                }

                Text {
                    width: parent.width
                    visible: text.length > 0
                    text: root.catalog.name !== undefined ? root.catalog.name : ""
                    color: Theme.fgMuted
                    font.family: Theme.fontFamily
                    font.pixelSize: Theme.fontSize - 1
                    elide: Text.ElideMiddle
                }
            }

            Rectangle {
                id: closeButton

                anchors.right: parent.right
                anchors.rightMargin: Theme.pad
                anchors.verticalCenter: parent.verticalCenter
                width: Theme.rowHeight
                height: Theme.rowHeight
                radius: Theme.radiusSmall
                color: closeHover.hovered ? Theme.surfaceHover : "transparent"

                FileIcon {
                    anchors.centerIn: parent
                    icon: "window-close"
                    size: 14
                }

                HoverHandler {
                    id: closeHover
                }

                MouseArea {
                    anchors.fill: parent
                    cursorShape: Qt.PointingHandCursor
                    onClicked: root.close()
                }
            }
        }

        Rectangle {
            id: searchBox

            anchors.top: header.bottom
            anchors.left: parent.left
            anchors.right: parent.right
            anchors.leftMargin: Theme.pad + 4
            anchors.rightMargin: Theme.pad + 4
            height: Theme.rowHeight + 4
            radius: Theme.radiusSmall
            color: Theme.bg
            border.width: Theme.borderWidth
            border.color: input.activeFocus ? Theme.accent : Theme.border

            FileIcon {
                id: searchIcon

                anchors.left: parent.left
                anchors.leftMargin: 10
                anchors.verticalCenter: parent.verticalCenter
                icon: "edit-find"
                size: 16
                opacity: 0.7
            }

            TextInput {
                id: input

                anchors.left: searchIcon.right
                anchors.leftMargin: 8
                anchors.right: parent.right
                anchors.rightMargin: 10
                anchors.verticalCenter: parent.verticalCenter
                clip: true
                color: Theme.fg
                font.family: Theme.fontFamily
                font.pixelSize: Theme.fontSize + 1
                selectionColor: Theme.accent
                selectedTextColor: Theme.textOnAccent
                selectByMouse: true

                onTextChanged: root.query = text
                Keys.onDownPressed: root.move(1)
                Keys.onUpPressed: root.move(-1)
                Keys.onPressed: function (event) {
                    if (event.key === Qt.Key_PageDown) {
                        root.move(8)
                        event.accepted = true
                    } else if (event.key === Qt.Key_PageUp) {
                        root.move(-8)
                        event.accepted = true
                    } else if ((event.key === Qt.Key_Return || event.key === Qt.Key_Enter)
                               && (event.modifiers & Qt.ControlModifier)) {
                        root.launch(true)
                        event.accepted = true
                    }
                }
                Keys.onTabPressed: root.cycleFilter(1)
                Keys.onBacktabPressed: root.cycleFilter(-1)
                Keys.onEscapePressed: root.close()
                onAccepted: root.launch(false)
            }

            Text {
                anchors.left: input.left
                anchors.right: input.right
                anchors.verticalCenter: parent.verticalCenter
                visible: input.text.length === 0
                text: qsTr("Buscar una aplicación…")
                color: Theme.fgMuted
                font.family: Theme.fontFamily
                font.pixelSize: Theme.fontSize + 1
                elide: Text.ElideRight
            }
        }

        Flow {
            id: chips

            anchors.top: searchBox.bottom
            anchors.topMargin: Theme.pad
            anchors.left: parent.left
            anchors.right: parent.right
            anchors.leftMargin: Theme.pad + 4
            anchors.rightMargin: Theme.pad + 4
            spacing: 6

            Repeater {
                model: root.filters

                delegate: Rectangle {
                    id: chip

                    required property var modelData

                    readonly property bool selected: root.filter === chip.modelData.id

                    width: chipLabel.implicitWidth + 24
                    height: Math.round(Theme.rowHeight * 0.8)
                    radius: height / 2
                    color: chip.selected ? Theme.accent
                        : (chipHover.hovered ? Theme.surfaceHover : Theme.surfaceActive)

                    Text {
                        id: chipLabel

                        anchors.centerIn: parent
                        text: chip.modelData.label
                        color: chip.selected ? Theme.textOnAccent : Theme.fg
                        font.family: Theme.fontFamily
                        font.pixelSize: Theme.fontSize - 1
                    }

                    HoverHandler {
                        id: chipHover
                    }

                    MouseArea {
                        anchors.fill: parent
                        cursorShape: Qt.PointingHandCursor
                        onClicked: {
                            root.filter = chip.modelData.id
                            input.forceActiveFocus()
                        }
                    }
                }
            }
        }

        Rectangle {
            id: divider

            anchors.top: chips.bottom
            anchors.topMargin: Theme.pad
            anchors.left: parent.left
            anchors.right: parent.right
            height: 1
            color: Theme.border
        }

        Item {
            id: body

            anchors.top: divider.bottom
            anchors.left: parent.left
            anchors.right: parent.right
            anchors.bottom: footer.top

            ListView {
                id: list

                anchors.top: parent.top
                anchors.bottom: parent.bottom
                anchors.left: parent.left
                anchors.right: root.wide ? detail.left : parent.right
                anchors.margins: 6
                clip: true
                model: root.entries
                boundsBehavior: Flickable.StopAtBounds
                reuseItems: false

                delegate: Item {
                    id: entry

                    required property int index
                    required property var modelData

                    readonly property bool isHeader: entry.modelData.header === true
                    readonly property bool active: !entry.isHeader && entry.index === root.activeIndex

                    width: ListView.view.width
                    height: entry.isHeader ? 28 : Theme.rowHeight + 12

                    Text {
                        anchors.left: parent.left
                        anchors.leftMargin: 10
                        anchors.right: parent.right
                        anchors.bottom: parent.bottom
                        anchors.bottomMargin: 4
                        visible: entry.isHeader
                        text: entry.isHeader ? entry.modelData.label : ""
                        color: Theme.fgMuted
                        font.family: Theme.fontFamily
                        font.pixelSize: Theme.fontSize - 1
                        font.bold: true
                        elide: Text.ElideRight
                    }

                    Rectangle {
                        anchors.fill: parent
                        visible: !entry.isHeader
                        radius: Theme.radiusSmall
                        color: entry.active ? Theme.selectionBg
                            : (rowHover.hovered ? Theme.surfaceHover : "transparent")
                        border.width: entry.active ? Theme.borderWidth : 0
                        border.color: Theme.accentHairline

                        FileIcon {
                            id: appIcon

                            anchors.left: parent.left
                            anchors.leftMargin: 10
                            anchors.verticalCenter: parent.verticalCenter
                            visible: !entry.isHeader
                            icon: entry.isHeader ? "" : entry.modelData.app.icon
                            size: 28
                        }

                        Column {
                            anchors.left: appIcon.right
                            anchors.leftMargin: 12
                            anchors.right: badge.visible ? badge.left : parent.right
                            anchors.rightMargin: 10
                            anchors.verticalCenter: parent.verticalCenter

                            Text {
                                width: parent.width
                                text: entry.isHeader ? "" : entry.modelData.app.name
                                color: Theme.fg
                                font.family: Theme.fontFamily
                                font.pixelSize: Theme.fontSize
                                elide: Text.ElideRight
                            }

                            Text {
                                width: parent.width
                                text: entry.isHeader ? ""
                                    : (entry.modelData.app.genericName.length > 0
                                       ? entry.modelData.app.genericName
                                       : entry.modelData.app.comment)
                                color: Theme.fgMuted
                                font.family: Theme.fontFamily
                                font.pixelSize: Theme.fontSize - 2
                                elide: Text.ElideRight
                            }
                        }

                        Rectangle {
                            id: badge

                            anchors.right: parent.right
                            anchors.rightMargin: 10
                            anchors.verticalCenter: parent.verticalCenter
                            visible: !entry.isHeader && entry.modelData.app.isDefault
                            width: badgeText.implicitWidth + 14
                            height: badgeText.implicitHeight + 6
                            radius: height / 2
                            color: Theme.accentSoft

                            Text {
                                id: badgeText

                                anchors.centerIn: parent
                                text: qsTr("predeterminada")
                                color: Theme.accent
                                font.family: Theme.fontFamily
                                font.pixelSize: Theme.fontSize - 2
                            }
                        }

                        HoverHandler {
                            id: rowHover
                        }

                        MouseArea {
                            anchors.fill: parent
                            cursorShape: Qt.PointingHandCursor
                            onClicked: {
                                root.activeIndex = entry.index
                                input.forceActiveFocus()
                            }
                            onDoubleClicked: {
                                root.activeIndex = entry.index
                                root.launch(false)
                            }
                        }
                    }
                }

                ScrollIndicator {
                    flickable: list
                    anchors.right: parent.right
                    anchors.top: parent.top
                    anchors.bottom: parent.bottom
                }
            }

            Text {
                anchors.centerIn: list
                visible: root.entries.length === 0
                text: qsTr("Sin coincidencias")
                color: Theme.fgMuted
                font.family: Theme.fontFamily
                font.pixelSize: Theme.fontSize
            }

            Rectangle {
                id: detail

                anchors.top: parent.top
                anchors.bottom: parent.bottom
                anchors.right: parent.right
                anchors.margins: 6
                width: root.wide ? Math.round(card.width * 0.38) : 0
                visible: root.wide
                radius: Theme.radiusSmall
                color: Theme.bg
                border.width: Theme.borderWidth
                border.color: Theme.border

                Column {
                    anchors.fill: parent
                    anchors.margins: Theme.pad + 4
                    spacing: Theme.pad
                    visible: root.currentApp !== null

                    Rectangle {
                        anchors.horizontalCenter: parent.horizontalCenter
                        width: 84
                        height: 84
                        radius: Theme.radius
                        color: Theme.accentSoft

                        FileIcon {
                            anchors.centerIn: parent
                            icon: root.currentApp ? root.currentApp.icon : ""
                            size: 56
                        }
                    }

                    Text {
                        width: parent.width
                        horizontalAlignment: Text.AlignHCenter
                        text: root.currentApp ? root.currentApp.name : ""
                        color: Theme.fg
                        font.family: Theme.fontFamily
                        font.pixelSize: Theme.fontSize + 3
                        font.bold: true
                        wrapMode: Text.WordWrap
                        maximumLineCount: 2
                        elide: Text.ElideRight
                    }

                    Text {
                        width: parent.width
                        horizontalAlignment: Text.AlignHCenter
                        visible: text.length > 0
                        text: root.currentApp
                            ? (root.currentApp.comment.length > 0 ? root.currentApp.comment : root.currentApp.genericName)
                            : ""
                        color: Theme.fgMuted
                        font.family: Theme.fontFamily
                        font.pixelSize: Theme.fontSize - 1
                        wrapMode: Text.WordWrap
                        maximumLineCount: 3
                        elide: Text.ElideRight
                    }

                    Rectangle {
                        width: parent.width
                        height: 1
                        color: Theme.border
                    }

                    Text {
                        width: parent.width
                        text: root.currentApp ? root.currentApp.desktopId : ""
                        color: Theme.fgMuted
                        font.family: Theme.fontFamily
                        font.pixelSize: Theme.fontSize - 1
                        elide: Text.ElideMiddle
                    }

                    Text {
                        width: parent.width
                        visible: text.length > 0
                        text: {
                            if (!root.currentApp)
                                return ""
                            var names = []
                            for (var i = 0; i < root.currentApp.groups.length; ++i)
                                names.push(root.groupLabels[root.currentApp.groups[i]])
                            return names.join(" · ")
                        }
                        color: Theme.fgMuted
                        font.family: Theme.fontFamily
                        font.pixelSize: Theme.fontSize - 1
                        elide: Text.ElideRight
                    }
                }
            }
        }

        Rectangle {
            anchors.left: parent.left
            anchors.right: parent.right
            anchors.bottom: footer.top
            height: 1
            color: Theme.border
        }

        Item {
            id: footer

            anchors.left: parent.left
            anchors.right: parent.right
            anchors.bottom: parent.bottom
            height: Theme.rowHeight + 2 * Theme.pad

            Item {
                id: rememberToggle

                anchors.left: parent.left
                anchors.leftMargin: Theme.pad + 4
                anchors.right: buttons.left
                anchors.rightMargin: Theme.pad
                anchors.verticalCenter: parent.verticalCenter
                height: Theme.rowHeight
                opacity: root.currentApp ? 1 : 0.4

                Rectangle {
                    id: box

                    anchors.left: parent.left
                    anchors.verticalCenter: parent.verticalCenter
                    width: 16
                    height: 16
                    radius: 4
                    color: root.remember ? Theme.accent : "transparent"
                    border.width: Theme.borderWidth
                    border.color: root.remember ? Theme.accent : Theme.fgMuted

                    FileIcon {
                        anchors.centerIn: parent
                        visible: root.remember
                        icon: "object-select"
                        size: 12
                    }
                }

                Text {
                    anchors.left: box.right
                    anchors.leftMargin: 8
                    anchors.right: parent.right
                    anchors.verticalCenter: parent.verticalCenter
                    text: root.mimeName.length > 0
                        ? qsTr("Usar siempre para «%1»").arg(root.mimeName)
                        : qsTr("Usar siempre esta aplicación")
                    color: Theme.fg
                    font.family: Theme.fontFamily
                    font.pixelSize: Theme.fontSize
                    elide: Text.ElideRight
                }

                MouseArea {
                    anchors.fill: parent
                    enabled: root.currentApp !== null
                    cursorShape: Qt.PointingHandCursor
                    onClicked: {
                        root.remember = !root.remember
                        input.forceActiveFocus()
                    }
                }
            }

            Row {
                id: buttons

                anchors.right: parent.right
                anchors.rightMargin: Theme.pad + 4
                anchors.verticalCenter: parent.verticalCenter
                spacing: 8

                Rectangle {
                    width: 96
                    height: Theme.rowHeight
                    radius: Theme.radiusSmall
                    color: cancelHover.hovered ? Theme.surfaceHover : "transparent"
                    border.width: Theme.borderWidth
                    border.color: Theme.border

                    Text {
                        anchors.centerIn: parent
                        text: qsTr("Cancelar")
                        color: Theme.fg
                        font.family: Theme.fontFamily
                        font.pixelSize: Theme.fontSize
                    }

                    HoverHandler {
                        id: cancelHover
                    }

                    MouseArea {
                        anchors.fill: parent
                        cursorShape: Qt.PointingHandCursor
                        onClicked: root.close()
                    }
                }

                Rectangle {
                    width: 96
                    height: Theme.rowHeight
                    radius: Theme.radiusSmall
                    opacity: root.currentApp ? 1 : 0.4
                    color: openHover.hovered && root.currentApp ? Theme.accentHairline : Theme.accent

                    Text {
                        anchors.centerIn: parent
                        text: qsTr("Abrir")
                        color: Theme.textOnAccent
                        font.family: Theme.fontFamily
                        font.pixelSize: Theme.fontSize
                        font.bold: true
                    }

                    HoverHandler {
                        id: openHover
                    }

                    MouseArea {
                        anchors.fill: parent
                        enabled: root.currentApp !== null
                        cursorShape: Qt.PointingHandCursor
                        onClicked: root.launch(false)
                    }
                }
            }
        }
    }
}
