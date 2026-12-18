// Элемент конструкции: стратагема или стратегия. Крестик удаляет (с подтверждением).
import QtQuick
import QtQuick.Controls.Basic
import P36

Rectangle {
    id: chip
    property var element: ({})
    property bool removable: true
    signal removeRequested()
    width: Math.min(220, row.implicitWidth + 12)
    height: 52
    radius: Theme.radius
    color: element.type === "strategy" ? Theme.accentSoft : Theme.card
    border.color: Theme.line
    Row {
        id: row
        x: 6; anchors.verticalCenter: parent.verticalCenter; spacing: 6
        PictureBox { width: 38; height: 38; source: chip.element.image || ""
            label: chip.element.type === "stratagem" ? String(chip.element.id) : "" }
        Column {
            anchors.verticalCenter: parent.verticalCenter
            width: Math.min(implicitWidth, 130)
            Text { text: chip.element.type === "stratagem" ? App.tf("ui.constructor.number", { "n": chip.element.id })
                                                           : App.t("ui.constructor.strategy_label")
                font.pixelSize: 11; font.bold: true; color: Theme.seal }
            Text { width: Math.min(implicitWidth, 130); text: chip.element.name || ""; elide: Text.ElideRight
                font.pixelSize: Theme.fontSmall; color: Theme.ink }
        }
        Text {
            visible: chip.removable
            anchors.verticalCenter: parent.verticalCenter
            text: "×"; font.pixelSize: 22; color: Theme.muted
            width: 28; horizontalAlignment: Text.AlignHCenter
            MouseArea { anchors.fill: parent; anchors.margins: -8; onClicked: chip.removeRequested() }
        }
    }
}
