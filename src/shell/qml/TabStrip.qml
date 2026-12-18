// Вкладки. Закрытая вкладка приглушена; нажатие на неё показывает подсказку.
import QtQuick
import QtQuick.Controls.Basic
import P36

Rectangle {
    id: strip
    // [{ title, enabled, hint }]
    property var tabs: []
    property int currentIndex: 0
    property bool large: false
    height: large ? 64 : Theme.touch
    color: Theme.paperDeep
    Row {
        anchors.fill: parent
        Repeater {
            model: strip.tabs
            delegate: Rectangle {
                width: strip.width / strip.tabs.length
                height: strip.height
                color: index === strip.currentIndex ? Theme.card : "transparent"
                Rectangle { anchors.bottom: parent.bottom; width: parent.width; height: 3
                    color: index === strip.currentIndex ? Theme.accent : "transparent" }
                Text {
                    anchors.fill: parent; anchors.margins: 4
                    text: modelData.title; wrapMode: Text.Wrap
                    horizontalAlignment: Text.AlignHCenter; verticalAlignment: Text.AlignVCenter
                    font.pixelSize: strip.large ? Theme.fontBody : Theme.fontSmall
                    font.bold: index === strip.currentIndex
                    color: modelData.enabled === false ? Theme.muted : Theme.ink
                }
                MouseArea {
                    anchors.fill: parent
                    onClicked: {
                        if (modelData.enabled === false) ApplicationWindow.window.showToast(modelData.hint || "")
                        else strip.currentIndex = index
                    }
                }
            }
        }
    }
}
