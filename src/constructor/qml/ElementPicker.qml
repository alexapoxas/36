// Выбор элемента для конструктора: изученные стратагемы и открытые стратегии.
// Недоступный элемент (например, повтор стратагемы) приглушён; нажатие объясняет причину.
import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Templates as T
import P36

Popup {
    id: picker
    property var model: null          // ConstructorModel
    property string action: "insert"  // "insert" — новый шаг; "block" — параллельно к шагу
    property int target: 0
    property var stratagems: []
    property var strategies: []

    function openFor(act, idx) {
        action = act; target = idx
        stratagems = App.studiedStratagems()
        strategies = App.openedStrategies()
        open()
    }
    function choose(type, id) {
        const err = action === "insert" ? model.insertStep(target, type, id) : model.addToBlock(target, type, id)
        if (err.length > 0) ApplicationWindow.window.showToast(err)
        else close()
    }

    parent: T.Overlay.overlay
    x: 0; y: parent ? parent.height * 0.25 : 0
    width: parent ? parent.width : 300
    height: parent ? parent.height * 0.75 : 400
    modal: true
    padding: 0
    T.Overlay.modal: Rectangle { color: Qt.rgba(0.08, 0.05, 0.03, 0.45) }
    background: Rectangle { // лист бумаги, выезжающий снизу
        radius: Theme.radius + 6; color: Theme.paper; border.color: Theme.line
        Rectangle { anchors.horizontalCenter: parent.horizontalCenter; y: 6; width: 40; height: 4; radius: 2
            color: Theme.line }
    }
    enter: Transition { NumberAnimation { property: "y"; from: picker.parent ? picker.parent.height : 0
        to: picker.parent ? picker.parent.height * 0.25 : 0; duration: Theme.animNormal; easing.type: Easing.OutCubic } }

    Column {
        anchors.fill: parent
        Item { width: 1; height: 8 }
        TabStrip {
            id: tabs; width: parent.width
            tabs: [ { title: App.t("ui.mode3.stratagems"), enabled: true },
                    { title: App.t("ui.mode3.strategies"), enabled: true } ]
        }
        Text { width: parent.width; padding: Theme.gap; wrapMode: Text.Wrap
            text: picker.action === "insert" ? App.t("ui.constructor.pick_step") : App.t("ui.constructor.pick_parallel")
            font.pixelSize: Theme.fontSmall; color: Theme.inkSoft }
        ListView {
            width: parent.width
            height: picker.height - tabs.height - 68
            clip: true
            model: tabs.currentIndex === 0 ? picker.stratagems : picker.strategies
            spacing: 6
            delegate: Card {
                readonly property string type: tabs.currentIndex === 0 ? "stratagem" : "strategy"
                readonly property string problem: picker.model && picker.visible ? picker.model.canInsert(type, modelData.id) : ""
                x: Theme.gap; width: ListView.view.width - 2 * Theme.gap; height: 56
                opacity: problem.length > 0 ? 0.45 : 1
                Row {
                    x: 8; anchors.verticalCenter: parent.verticalCenter; spacing: Theme.gap
                    PictureBox { width: 40; height: 40; source: modelData.image || "" }
                    Column {
                        anchors.verticalCenter: parent.verticalCenter
                        Text { text: type === "stratagem" ? App.tf("ui.constructor.number", { "n": modelData.id })
                                                          : (modelData.composition || "")
                            font.pixelSize: Theme.fontTiny; font.bold: true; color: Theme.seal }
                        Text { text: modelData.name; font.pixelSize: Theme.fontBody; color: Theme.ink }
                    }
                }
                MouseArea { anchors.fill: parent; onClicked: picker.choose(type, modelData.id) }
            }
            Text { anchors.centerIn: parent; visible: parent.count === 0; width: parent.width - 2 * Theme.pad
                wrapMode: Text.Wrap; horizontalAlignment: Text.AlignHCenter
                text: tabs.currentIndex === 0 ? App.t("ui.constructor.no_stratagems") : App.t("ui.constructor.no_strategies")
                color: Theme.inkSoft; font.pixelSize: Theme.fontBody }
        }
    }
}
