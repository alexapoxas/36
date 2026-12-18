// Заглушка «Находится в разработке» (режим 6 и другие будущие функции): печать-медальон и подпись.
import QtQuick
import P36

ScreenPage {
    Item { width: 1; height: Theme.pad * 2 }
    Item {
        width: parent.width; height: 168
        Rectangle { // медальон из тонких колец
            anchors.centerIn: parent; width: 150; height: 150; radius: 75
            color: Theme.card; border.color: Theme.line; border.width: 1
            Rectangle { anchors.fill: parent; anchors.margins: 8; radius: width / 2
                color: "transparent"; border.color: Theme.silver; border.width: 1; opacity: 0.6 }
            Rectangle { anchors.fill: parent; anchors.margins: 14; radius: width / 2
                color: "transparent"; border.color: Theme.silver; border.width: 1; opacity: 0.35 }
            LineIcon { anchors.centerIn: parent; name: "compass"; size: 64; stroke: 1.3; color: Theme.silver }
            SequentialAnimation on rotation { loops: Animation.Infinite
                NumberAnimation { to: 6; duration: 1600; easing.type: Easing.InOutSine }
                NumberAnimation { to: -6; duration: 1600; easing.type: Easing.InOutSine } }
        }
    }
    Text {
        width: parent.width; wrapMode: Text.Wrap; horizontalAlignment: Text.AlignHCenter
        text: App.t("ui.common.in_development")
        font.pixelSize: Theme.fontTitle + 2; font.family: Theme.serif; color: Theme.inkSoft
    }
}
