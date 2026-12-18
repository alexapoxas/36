// Режим 1 — сетка карточек: рисунок, название, номер. Неизученные приглушены.
import QtQuick
import QtQuick.Controls.Basic
import P36

Item {
    id: view
    property var items: App.stratagemList()
    Connections { target: App; function onProgressChanged() { view.items = App.stratagemList() } }

    GridView {
        id: grid
        anchors.fill: parent
        anchors.margins: Theme.pad / 2
        cellWidth: width / 3
        cellHeight: cellWidth * 1.45
        model: view.items
        clip: true
        header: Text {
            width: grid.width; padding: Theme.pad / 2; wrapMode: Text.Wrap
            text: App.t("ui.study.hint"); font.pixelSize: Theme.fontSmall; color: Theme.inkSoft
        }
        delegate: Item {
            width: grid.cellWidth; height: grid.cellHeight
            Rectangle {
                anchors.fill: parent; anchors.margins: 5
                radius: Theme.radius
                color: Theme.card
                border.color: modelData.studied ? Theme.accent : Theme.line
                opacity: modelData.studied ? 1 : 0.55
                Column {
                    anchors.fill: parent; anchors.margins: 6; spacing: 4
                    PictureBox { width: parent.width; height: width; source: modelData.image; dim: !modelData.studied }
                    Text { width: parent.width; text: App.tf("ui.constructor.number", { "n": modelData.id })
                        font.pixelSize: Theme.fontSmall; font.bold: true; color: Theme.seal
                        horizontalAlignment: Text.AlignHCenter }
                    Text { width: parent.width; text: modelData.name; wrapMode: Text.Wrap; maximumLineCount: 3
                        elide: Text.ElideRight; font.pixelSize: Theme.fontSmall; color: Theme.ink
                        horizontalAlignment: Text.AlignHCenter }
                }
                MouseArea { anchors.fill: parent
                    onClicked: ApplicationWindow.window.open("StratagemCard", { stratagemId: modelData.id }) }
            }
        }
    }
}
