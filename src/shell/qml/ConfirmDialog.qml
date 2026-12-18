// Общий диалог «Да / Нет».
import QtQuick
import QtQuick.Controls.Basic
import P36

Dialog {
    id: dlg
    property var yesCallback: null
    function ask(text, callback) { message.text = text; yesCallback = callback; open() }
    anchors.centerIn: parent
    width: parent.width - 4 * Theme.pad
    modal: true
    background: Rectangle { color: Theme.card; radius: Theme.radius; border.color: Theme.line }
    contentItem: Text { id: message; wrapMode: Text.Wrap; font.pixelSize: Theme.fontBody; color: Theme.ink }
    footer: Row {
        spacing: Theme.gap; padding: Theme.pad
        layoutDirection: Qt.RightToLeft
        PaperButton { text: App.t("ui.common.yes"); primary: true; onClicked: { dlg.close(); if (dlg.yesCallback) dlg.yesCallback() } }
        PaperButton { text: App.t("ui.common.no"); onClicked: dlg.close() }
    }
}
