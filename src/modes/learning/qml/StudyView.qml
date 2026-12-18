// Режим 1 — сетка карточек: рисунок, печать с номером, название. Неизученные приглушены.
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
        cellHeight: cellWidth * 1.5
        model: view.items
        clip: true
        header: Text {
            width: grid.width; padding: Theme.pad / 2; bottomPadding: Theme.gap; wrapMode: Text.Wrap
            text: App.t("ui.study.hint"); font.pixelSize: Theme.fontSmall; color: Theme.inkSoft
        }
        delegate: Item {
            width: grid.cellWidth; height: grid.cellHeight
            StratagemTile {
                anchors.fill: parent; anchors.margins: 5
                stratagem: modelData
                dim: !modelData.studied
                selected: false
                border.color: modelData.studied ? Theme.accent : Theme.line
                nameLines: 3
                onClicked: ApplicationWindow.window.open("StratagemCard", { stratagemId: modelData.id })
            }
        }
    }
}
