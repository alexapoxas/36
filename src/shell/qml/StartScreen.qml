// Стартовый экран: заголовок, эмблема, иллюстрация, «Начать», «Информация», «Настройки», версия.
// Бренд и эмблема — картинки автора (assets/brand/emblem.png, illustration.png); здесь только место под них.
import QtQuick
import QtQuick.Controls.Basic
import P36

Page {
    background: Rectangle { color: Theme.paper }
    Column {
        anchors.fill: parent
        anchors.margins: Theme.pad
        spacing: Theme.gap * 1.5
        Item { width: 1; height: Theme.gap }
        PictureBox {
            anchors.horizontalCenter: parent.horizontalCenter
            width: 96; height: 96
            radius: 48
            source: App.brandSource("emblem")
        }
        Text {
            width: parent.width
            text: App.t("ui.start.title")
            horizontalAlignment: Text.AlignHCenter
            font.pixelSize: Theme.fontHuge; font.family: Theme.serif; color: Theme.ink
        }
        PictureBox {
            width: parent.width
            height: Math.min(parent.height * 0.32, width * 0.75)
            source: App.brandSource("illustration")
        }
        PaperButton {
            width: parent.width; big: true; primary: true
            text: App.t("ui.start.begin")
            onClicked: ApplicationWindow.window.open("Menu")
        }
        Row {
            width: parent.width; spacing: Theme.gap
            PaperButton { width: (parent.width - Theme.gap) / 2; text: App.t("ui.start.info")
                onClicked: ApplicationWindow.window.open("Info") }
            PaperButton { width: (parent.width - Theme.gap) / 2; text: App.t("ui.start.settings")
                onClicked: ApplicationWindow.window.open("Settings") }
        }
    }
    Text {
        anchors.bottom: parent.bottom; anchors.bottomMargin: Theme.gap
        anchors.horizontalCenter: parent.horizontalCenter
        text: App.tf("ui.start.version", { "v": App.version })
        font.pixelSize: Theme.fontSmall; color: Theme.muted
    }
}
