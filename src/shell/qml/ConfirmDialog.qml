// Общий диалог «Да / Нет»: лист бумаги поверх затемнённого экрана.
import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Templates as T
import P36

Dialog {
    id: dlg
    objectName: "confirmDialog"
    property var yesCallback: null
    function ask(text, callback) { message.text = text; yesCallback = callback; open() }
    anchors.centerIn: parent
    width: parent.width - 4 * Theme.pad
    modal: true
    padding: Theme.pad + 4
    T.Overlay.modal: Rectangle { color: Qt.rgba(0.08, 0.05, 0.03, 0.45) }
    background: Card { radius: Theme.radius + 4 }
    contentItem: Text { id: message; wrapMode: Text.Wrap; font.pixelSize: Theme.fontBody; color: Theme.ink; lineHeight: 1.2 }
    footer: Row {
        spacing: Theme.gap; padding: Theme.pad; topPadding: 0
        layoutDirection: Qt.RightToLeft
        PaperButton { text: App.t("ui.common.yes"); primary: true; onClicked: { dlg.close(); if (dlg.yesCallback) dlg.yesCallback() } }
        PaperButton { text: App.t("ui.common.no"); onClicked: dlg.close() }
    }
}
