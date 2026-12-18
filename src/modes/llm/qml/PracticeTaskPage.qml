// Режим 4 — «Решение задач»: ситуация, цель, подготовленный анализ; ответ — конструкция.
// Одна попытка: после отправки конструкцию изменить нельзя. Альфа: проверка по эталону без LLM.
import QtQuick
import QtQuick.Controls.Basic
import P36

ScreenPage {
    id: page
    property var task: App.nextPractice("")
    property var cmodel: App.newConstructor(true)
    property var refModel: App.newConstructor(false)
    property var result: null
    property var mine: App.userConstructions()
    title: App.t("ui.practice.solve_tasks")

    Text { width: parent.width; visible: !page.task.id; wrapMode: Text.Wrap
        text: App.t("ui.practice.none"); color: Theme.inkSoft; font.pixelSize: Theme.fontBody }
    Column {
        width: parent.width; spacing: Theme.gap; visible: !!page.task.id
        Text { width: parent.width; text: page.task.title || ""; wrapMode: Text.Wrap
            font.pixelSize: Theme.fontTitle; font.family: Theme.serif; color: Theme.ink }
        TextBlock { body: page.task.text || ""; tint: Theme.card }
        TextBlock { heading: App.t("ui.practice.goal"); body: page.task.goal || ""; tint: Theme.accentSoft }
        TextBlock { heading: App.t("ui.practice.prepared_analysis"); body: page.task.analysis || "" }
        Text { text: App.t("ui.practice.your_solution"); font.bold: true; color: Theme.accent; font.pixelSize: Theme.fontBody }
        // Собственные комбинации можно взять как основу решения.
        Flow {
            width: parent.width; spacing: 6; visible: !page.result && page.mine.length > 0
            Text { text: App.t("ui.practice.use_mine"); font.pixelSize: Theme.fontSmall; color: Theme.inkSoft }
            Repeater {
                model: page.mine
                PaperButton { text: modelData.name; implicitHeight: 36
                    onClicked: App.loadUserConstruction(page.cmodel, modelData.id) }
            }
        }
        ConstructorView { model: page.cmodel }
        PaperButton {
            width: parent.width; primary: true; visible: !page.result; enabled: !page.cmodel.empty
            text: App.t("ui.practice.submit")
            onClicked: ApplicationWindow.window.confirm(App.t("ui.practice.submit_confirm"), function() {
                page.result = App.submitPractice(page.task.id, page.cmodel)
                page.cmodel.readOnly = true
                App.loadPracticeReference(page.refModel, page.task.id); page.refModel.readOnly = true
            })
        }
        Column {
            width: parent.width; spacing: Theme.gap; visible: !!page.result
            Rectangle {
                width: parent.width; height: vt.implicitHeight + 2 * Theme.gap; radius: Theme.radius
                color: page.result && page.result.matches ? Theme.goodSoft : Theme.partialSoft
                Text { id: vt; anchors.centerIn: parent; width: parent.width - 2 * Theme.gap; wrapMode: Text.Wrap
                    horizontalAlignment: Text.AlignHCenter
                    text: page.result ? page.result.verdictText : ""
                    font.pixelSize: Theme.fontTitle; font.family: Theme.serif; color: Theme.ink }
            }
            Text { visible: !!(page.result && page.result.checked); text: App.t("ui.practice.reference")
                font.bold: true; color: Theme.accent; font.pixelSize: Theme.fontBody }
            ConstructorView { visible: !!(page.result && page.result.checked); model: page.refModel }
            TextBlock { body: page.result && page.result.explanation ? page.result.explanation : "" }
            TextBlock { body: App.t("ui.practice.llm_later"); tint: Theme.card }
            PaperButton { width: parent.width
                visible: !!(page.result && page.result.strategy && page.result.strategy.found)
                text: App.tf("ui.tasks.open_strategy", { "name": page.result && page.result.strategy ? page.result.strategy.name : "" })
                onClicked: ApplicationWindow.window.openFoundStrategy(page.result.strategy) }
            PaperButton { width: parent.width; primary: true; text: App.t("ui.common.to_menu")
                onClicked: ApplicationWindow.window.toMenu() }
        }
    }
}
