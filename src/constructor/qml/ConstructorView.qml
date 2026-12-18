// Конструктор стратегии (общий для режимов 3.1, 3.2, 4, 5).
// Шаги идут сверху вниз (последовательно). Нажатие на связь «затем» делает соседние шаги параллельными;
// «разделить» в параллельном блоке возвращает последовательность. Блок перемещается целиком:
// кнопками «раньше/позже» или перетаскиванием за ручку ≡. «+» добавляет шаг в любое место.
import QtQuick
import QtQuick.Controls.Basic
import P36

Column {
    id: view
    property var model: null
    readonly property bool editable: model !== null && !model.readOnly
    width: parent ? parent.width : 300
    spacing: 4

    function askRemove(step, element, name) {
        ApplicationWindow.window.confirm(App.tf("ui.constructor.remove_confirm", { "name": name }),
                                         function() { view.model.removeElement(step, element) })
    }

    Text {
        width: parent.width; wrapMode: Text.Wrap
        visible: view.model && view.model.empty
        text: view.editable ? App.t("ui.constructor.empty_hint") : App.t("ui.constructor.empty")
        font.pixelSize: Theme.fontSmall; color: Theme.inkSoft
    }

    Repeater {
        id: steps
        model: view.model
        delegate: Column {
            id: stepItem
            width: view.width
            spacing: 4
            z: drag.active ? 10 : 0
            transform: Translate { y: drag.active ? drag.translation.y : 0 }

            // Связь с предыдущим шагом
            Row {
                visible: index > 0
                anchors.horizontalCenter: parent.horizontalCenter
                spacing: Theme.gap
                Rectangle {
                    width: linkText.implicitWidth + 20; height: 30; radius: 15
                    color: Theme.paperDeep; border.color: Theme.line
                    Text { id: linkText; anchors.centerIn: parent; text: "↓ " + App.t("ui.constructor.link_sequence")
                        font.pixelSize: Theme.fontSmall; font.italic: true; color: Theme.inkSoft }
                    MouseArea { anchors.fill: parent; enabled: view.editable
                        onClicked: view.model.joinWithNext(index - 1) }
                }
                Rectangle {
                    visible: view.editable
                    width: 30; height: 30; radius: 15; color: Theme.card; border.color: Theme.accent
                    LineIcon { anchors.centerIn: parent; name: "plus"; size: 16; stroke: 2; color: Theme.accent }
                    MouseArea { anchors.fill: parent; onClicked: picker.openFor("insert", index) }
                }
            }

            Rectangle {
                width: parent.width
                height: Math.max(inner.implicitHeight, controls.implicitHeight) + 2 * 8
                radius: Theme.radius + 2
                color: model.parallel ? Theme.accentSoft : Qt.rgba(Theme.paperDeep.r, Theme.paperDeep.g, Theme.paperDeep.b, 0.55)
                border.color: model.parallel ? Theme.accent : Theme.line
                border.width: model.parallel ? 1.5 : 1

                Column {
                    id: inner
                    x: 8; y: 8
                    width: parent.width - 16 - (controls.visible ? controls.width + 8 : 0)
                    spacing: 4
                    Text { visible: model.parallel; text: App.t("ui.constructor.parallel_block")
                        font.pixelSize: Theme.fontTiny; font.bold: true; color: Theme.accent }
                    Flow {
                        width: parent.width; spacing: 6
                        Repeater {
                            model: elements
                            Row {
                                spacing: 6
                                ElementChip {
                                    element: modelData
                                    removable: view.editable
                                    onRemoveRequested: view.askRemove(stepItem.stepIndex, index, modelData.name)
                                }
                                // «Разделить» между элементами параллельного блока
                                Rectangle {
                                    visible: view.editable && index < elements.length - 1
                                    width: 26; height: 52; radius: Theme.radiusSmall; color: "transparent"; border.color: Theme.line
                                    LineIcon { anchors.centerIn: parent; name: "parallel"; size: 16; stroke: 1.8; color: Theme.accent }
                                    MouseArea { anchors.fill: parent; onClicked: view.model.splitAfter(stepItem.stepIndex, index) }
                                }
                            }
                        }
                        Rectangle { // добавить параллельно
                            visible: view.editable
                            width: 52; height: 52; radius: Theme.radius; color: Theme.card
                            border.color: Theme.accent; border.width: 1
                            Row { anchors.centerIn: parent; spacing: -2
                                LineIcon { name: "plus"; size: 16; stroke: 2; color: Theme.accent }
                                LineIcon { name: "parallel"; size: 16; stroke: 1.8; color: Theme.accent } }
                            MouseArea { anchors.fill: parent; onClicked: picker.openFor("block", stepItem.stepIndex) }
                        }
                    }
                }

                Column {
                    id: controls
                    visible: view.editable
                    anchors.right: parent.right; anchors.rightMargin: 6
                    anchors.verticalCenter: parent.verticalCenter
                    spacing: 2
                    ToolButton { width: 36; height: 30; enabled: index > 0
                        contentItem: Item { LineIcon { anchors.centerIn: parent; name: "up"; size: 18; stroke: 2
                            color: parent.parent.enabled ? Theme.inkSoft : Theme.line } }
                        background: Item {}
                        ToolTip.text: App.t("ui.constructor.earlier")
                        onClicked: view.model.moveStep(index, index - 1) }
                    Rectangle {
                        width: 36; height: 30; color: drag.active ? Theme.accentSoft : "transparent"; radius: 6
                        LineIcon { anchors.centerIn: parent; name: "grip"; size: 18; stroke: 2; color: Theme.inkSoft }
                        DragHandler {
                            id: drag
                            target: null
                            yAxis.enabled: true; xAxis.enabled: false
                            grabPermissions: PointerHandler.CanTakeOverFromAnything
                            onActiveChanged: if (!active) {
                                const shift = Math.round(translation.y / Math.max(1, stepItem.height))
                                const to = Math.max(0, Math.min(steps.count - 1, stepItem.stepIndex + shift))
                                if (to !== stepItem.stepIndex) view.model.moveStep(stepItem.stepIndex, to)
                            }
                        }
                    }
                    ToolButton { width: 36; height: 30; enabled: index < steps.count - 1
                        contentItem: Item { LineIcon { anchors.centerIn: parent; name: "down"; size: 18; stroke: 2
                            color: parent.parent.enabled ? Theme.inkSoft : Theme.line } }
                        background: Item {}
                        ToolTip.text: App.t("ui.constructor.later")
                        onClicked: view.model.moveStep(index, index + 1) }
                }
            }
            readonly property int stepIndex: index
        }
    }

    PaperButton {
        visible: view.editable
        width: parent.width
        iconName: "plus"
        text: App.t("ui.constructor.add_step")
        onClicked: picker.openFor("insert", steps.count)
    }

    ElementPicker { id: picker; model: view.model }
}
