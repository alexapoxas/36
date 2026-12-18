// Стартовый экран по эскизу автора: заголовок «36 стратагем», эмблема с лентой и карта-иллюстрация,
// «Начать», «Информация», «Настройки», версия. Вся надпись — живой текст из lang (кроме ленты эмблемы
// «От проекта в Холмике», которая нарисована). Номера на карте и в медальоне — тоже текст поверх рисунка.
// Иллюстрация: assets/brand/illustration.png (надписи вычищены, фон прозрачный — лежит на бумаге темы).
import QtQuick
import QtQuick.Controls.Basic
import P36

Page {
    id: page
    background: PaperBackground {}

    // Положение номеров на иллюстрации: доли ширины и высоты рисунка (исходник 756×916).
    readonly property var artLabels: [
        { n: "36", x: 196 / 756, y: 460 / 916, medal: false },
        { n: "35", x: 466 / 756, y: 380 / 916, medal: false },
        { n: "34", x: 280 / 756, y: 658 / 916, medal: false },
        { n: "01", x: 506 / 756, y: 666 / 916, medal: false },
        { n: "36", x: 379 / 756, y: 825.5 / 916, medal: true }
    ]

    Text {
        id: headline
        anchors.top: parent.top; anchors.topMargin: Theme.pad * 1.5
        anchors.horizontalCenter: parent.horizontalCenter
        width: parent.width - 2 * Theme.pad
        text: App.t("ui.start.headline")
        horizontalAlignment: Text.AlignHCenter
        font.pixelSize: Theme.fontHeadline; font.family: Theme.serif; font.bold: true
        font.capitalization: Font.AllUppercase; font.letterSpacing: 1
        fontSizeMode: Text.HorizontalFit; minimumPixelSize: 24
        color: Theme.ink
        opacity: 0
        NumberAnimation on opacity { to: 1; duration: 500; easing.type: Easing.OutCubic }
    }

    Item {
        id: artArea
        anchors.top: headline.bottom; anchors.topMargin: Theme.gap / 2
        anchors.bottom: buttons.top; anchors.bottomMargin: Theme.gap
        anchors.left: parent.left; anchors.right: parent.right
        anchors.leftMargin: Theme.pad / 2; anchors.rightMargin: Theme.pad / 2

        // Прямоугольник, который реально занимает рисунок (вписан с сохранением пропорций).
        Item {
            id: artRect
            readonly property real ratio: art.implicitHeight > 0 ? art.implicitWidth / art.implicitHeight : 0.825
            width: Math.min(artArea.width, artArea.height * ratio)
            height: width / ratio
            anchors.centerIn: parent
            opacity: 0; scale: 0.985
            NumberAnimation on opacity { to: 1; duration: 700; easing.type: Easing.OutCubic }
            NumberAnimation on scale { to: 1; duration: 900; easing.type: Easing.OutCubic }

            // В тёмной теме рисунок лежит на светлом «акварельном» пятне: он нарисован для светлой бумаги.
            Image {
                anchors.fill: parent; anchors.margins: -parent.width * 0.12   // поле пятна, см. tools/design
                visible: Theme.dark
                source: Theme.illustrationBacking
                smooth: true
            }
            Image {
                id: art
                anchors.fill: parent
                source: App.brandSource("illustration")
                fillMode: Image.PreserveAspectFit
                smooth: true; mipmap: true
            }
            Repeater {
                model: art.status === Image.Ready ? page.artLabels : []
                Text {
                    x: modelData.x * artRect.width - width / 2
                    y: modelData.y * artRect.height - height / 2
                    text: modelData.n
                    font.pixelSize: Math.max(8, artRect.width * (modelData.medal ? 0.026 : 0.024))
                    font.bold: true
                    font.family: modelData.medal ? Theme.serif : font.family
                    color: modelData.medal ? Theme.artMedalInk : Theme.artInk
                }
            }
            // Если файла иллюстрации нет — аккуратная заглушка вместо пустоты.
            PictureBox { anchors.fill: parent; visible: art.status !== Image.Ready; label: "36" }
        }
    }

    Column {
        id: buttons
        anchors.bottom: version.top; anchors.bottomMargin: Theme.gap
        anchors.horizontalCenter: parent.horizontalCenter
        width: Math.min(parent.width - 2 * Theme.pad * 1.5, 420)
        spacing: Theme.gap
        PaperButton {
            width: parent.width; big: true; primary: true
            text: App.t("ui.start.begin")
            onClicked: ApplicationWindow.window.open("Menu")
        }
        Row {
            width: parent.width; spacing: Theme.gap
            PaperButton { width: (parent.width - Theme.gap) / 2; big: true; implicitHeight: Theme.buttonHeight
                font.pixelSize: Theme.fontSmall + 1
                text: App.t("ui.start.info"); onClicked: ApplicationWindow.window.open("Info") }
            PaperButton { width: (parent.width - Theme.gap) / 2; big: true; implicitHeight: Theme.buttonHeight
                font.pixelSize: Theme.fontSmall + 1
                text: App.t("ui.start.settings"); onClicked: ApplicationWindow.window.open("Settings") }
        }
    }
    Text {
        id: version
        anchors.bottom: parent.bottom; anchors.bottomMargin: Theme.gap
        anchors.horizontalCenter: parent.horizontalCenter
        text: App.tf("ui.start.version", { "v": App.version })
        font.pixelSize: Theme.fontSmall; color: Theme.inkSoft
    }
}
