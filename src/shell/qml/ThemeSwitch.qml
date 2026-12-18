// Переключатель «Светлая / Тёмная» тема. Значение хранится в App.darkTheme.
import QtQuick
import P36

Rectangle {
    id: sw
    width: parent ? parent.width : 300
    height: 56
    radius: height / 2
    color: Theme.paperDeep
    border.color: Theme.line
    readonly property real half: (width - 8) / 2
    Card {
        x: 4 + (App.darkTheme ? sw.half : 0); y: 4
        width: sw.half; height: sw.height - 8; radius: height / 2
        Behavior on x { NumberAnimation { duration: Theme.animNormal; easing.type: Easing.OutCubic } }
    }
    Row {
        x: 4; y: 4
        Repeater {
            model: [ { dark: false, icon: "sun", key: "ui.settings.theme_light" },
                     { dark: true, icon: "moon", key: "ui.settings.theme_dark" } ]
            Item {
                width: sw.half; height: sw.height - 8
                readonly property bool on: App.darkTheme === modelData.dark
                Row {
                    anchors.centerIn: parent; spacing: 8
                    LineIcon { name: modelData.icon; size: 20; stroke: 1.8; anchors.verticalCenter: parent.verticalCenter
                        color: parent.parent.on ? Theme.accent : Theme.inkSoft }
                    Text { text: App.t(modelData.key); anchors.verticalCenter: parent.verticalCenter
                        font.pixelSize: Theme.fontBody; font.bold: parent.parent.on
                        color: parent.parent.on ? Theme.ink : Theme.inkSoft }
                }
                MouseArea { anchors.fill: parent; onClicked: App.darkTheme = modelData.dark }
            }
        }
    }
}
