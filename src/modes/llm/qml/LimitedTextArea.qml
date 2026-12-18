// Текстовое поле с лимитами из конфига: предупреждение после warning символов, жёсткий предел — hardLimit.
import QtQuick
import QtQuick.Controls.Basic
import P36

Column {
    id: box
    property int mode: 5
    property alias text: area.text
    property alias placeholderText: area.placeholderText
    property bool readOnly: false
    readonly property int warning: App.textWarningChars(mode)
    readonly property int hardLimit: App.textHardLimitChars(mode)
    width: parent ? parent.width : 300
    spacing: 4
    TextArea {
        id: area
        width: parent.width
        height: Math.max(140, implicitHeight)
        wrapMode: TextEdit.Wrap
        readOnly: box.readOnly
        background: Rectangle { color: Theme.card; border.color: parent.activeFocus ? Theme.accent : Theme.line; radius: Theme.radiusSmall }
        onTextChanged: if (text.length > box.hardLimit) { text = text.substring(0, box.hardLimit); cursorPosition = text.length }
    }
    Text {
        width: parent.width; wrapMode: Text.Wrap
        text: area.text.length > box.warning ? App.t("ui.text.warning_tokens")
                                             : App.tf("ui.text.counter", { "n": area.text.length, "max": box.hardLimit })
        font.pixelSize: Theme.fontSmall
        color: area.text.length > box.warning ? Theme.seal : Theme.muted
    }
}
