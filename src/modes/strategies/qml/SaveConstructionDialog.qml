// Сохранение личной конструкции: название, описание, иконка из списка для пользовательских конструкций.
import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Templates as T
import P36

Dialog {
    id: dlg
    signal saveRequested(string name, string description, string iconId)
    property string iconId: ""
    property var icons: App.userIcons()
    parent: T.Overlay.overlay
    anchors.centerIn: parent
    width: parent ? parent.width - 2 * Theme.pad : 300
    modal: true
    title: App.t("ui.constructor.save_mine")
    padding: Theme.pad
    T.Overlay.modal: Rectangle { color: Qt.rgba(0.08, 0.05, 0.03, 0.45) }
    background: Card { radius: Theme.radius + 4 }
    header: Text { text: dlg.title; padding: Theme.pad; bottomPadding: 0; wrapMode: Text.Wrap
        font.pixelSize: Theme.fontTitle; font.family: Theme.serif; font.bold: true; color: Theme.ink }
    onOpened: { nameField.text = ""; descField.text = ""; iconId = icons.length > 0 ? icons[0].id : "" }

    contentItem: Column {
        spacing: Theme.gap
        TextField { id: nameField; width: parent.width; placeholderText: App.t("ui.constructor.name_placeholder") }
        TextArea { id: descField; width: parent.width; height: 90; wrapMode: TextEdit.Wrap
            placeholderText: App.t("ui.constructor.description_placeholder")
            background: Rectangle { color: Theme.paper; border.color: parent.activeFocus ? Theme.accent : Theme.line; radius: Theme.radiusSmall } }
        Text { text: App.t("ui.constructor.icon"); font.pixelSize: Theme.fontSmall; color: Theme.inkSoft }
        Flow {
            width: parent.width; spacing: 6
            Repeater {
                model: dlg.icons
                Rectangle {
                    width: 44; height: 44; radius: Theme.radiusSmall
                    color: dlg.iconId === modelData.id ? Theme.accentSoft : Theme.pictureMat
                    border.color: dlg.iconId === modelData.id ? Theme.accent : Theme.line
                    PictureBox { anchors.fill: parent; anchors.margins: 3; source: modelData.source; color: "transparent"; border.width: 0 }
                    MouseArea { anchors.fill: parent; onClicked: dlg.iconId = modelData.id }
                }
            }
        }
    }
    footer: Row {
        spacing: Theme.gap; padding: Theme.pad; layoutDirection: Qt.RightToLeft
        PaperButton { text: App.t("ui.common.save"); primary: true
            onClicked: { dlg.saveRequested(nameField.text, descField.text, dlg.iconId); dlg.close() } }
        PaperButton { text: App.t("ui.common.cancel"); onClicked: dlg.close() }
    }
}
