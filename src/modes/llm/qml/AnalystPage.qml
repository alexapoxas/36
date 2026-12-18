// Режим 5 — стратегический аналитик: вводные данные, аналитика, стратегические элементы, план.
// Три части отправляются вместе. Альфа: проверки нет — ответ сохраняется (4.1), сообщение о следующей версии.
import QtQuick
import QtQuick.Controls.Basic
import P36

ScreenPage {
    id: page
    property var task: App.nextAnalyst("")
    property var cmodel: App.newConstructor(true)
    property var result: null
    property bool showPrepared: false
    title: App.t("ui.game.analyst")

    Text { width: parent.width; visible: !page.task.id; wrapMode: Text.Wrap
        text: App.t("ui.analyst.none"); color: Theme.inkSoft; font.pixelSize: Theme.fontBody }
    Column {
        width: parent.width; spacing: Theme.gap; visible: !!page.task.id
        Text { width: parent.width; text: page.task.title || ""; wrapMode: Text.Wrap
            font.pixelSize: Theme.fontTitle; font.family: Theme.serif; color: Theme.ink }
        Text { text: "1. " + App.t("ui.analyst.briefing"); font.bold: true; color: Theme.accent; font.pixelSize: Theme.fontBody }
        TextBlock { body: page.task.text || ""; tint: Theme.card }
        Repeater {
            model: page.task.briefing || []
            TextBlock { heading: modelData.label; body: modelData.text }
        }
        Text { text: "2. " + App.t("ui.analyst.analysis"); font.bold: true; color: Theme.accent; font.pixelSize: Theme.fontBody }
        LimitedTextArea { id: analysis; mode: 5; readOnly: !!page.result; placeholderText: App.t("ui.analyst.analysis_placeholder") }
        // Подготовленная аналитика — по запросу (стоимость в токенах в альфе 0, Q-04).
        PaperButton { width: parent.width; visible: !page.showPrepared && !!page.task.analysis
            text: App.t("ui.analyst.show_prepared"); onClicked: page.showPrepared = true }
        TextBlock { visible: page.showPrepared; heading: App.t("ui.practice.prepared_analysis"); body: page.task.analysis || ""
            tint: Theme.accentSoft }
        Text { text: "3. " + App.t("ui.analyst.elements"); font.bold: true; color: Theme.accent; font.pixelSize: Theme.fontBody }
        ConstructorView { model: page.cmodel }
        Text { text: "4. " + App.t("ui.analyst.plan"); font.bold: true; color: Theme.accent; font.pixelSize: Theme.fontBody }
        LimitedTextArea { id: plan; mode: 5; readOnly: !!page.result; placeholderText: App.t("ui.analyst.plan_placeholder") }
        PaperButton {
            width: parent.width; primary: true; visible: !page.result
            enabled: analysis.text.trim().length > 0 && !page.cmodel.empty && plan.text.trim().length > 0
            text: App.t("ui.analyst.submit")
            onClicked: {
                page.result = App.submitAnalyst(page.task.id, analysis.text, page.cmodel, plan.text)
                page.cmodel.readOnly = true
            }
        }
        TextBlock { body: page.result ? page.result.message : ""; tint: Theme.partialSoft }
        PaperButton { width: parent.width
            visible: !!(page.result && page.result.strategy && page.result.strategy.found)
            text: App.tf("ui.tasks.open_strategy", { "name": page.result && page.result.strategy ? page.result.strategy.name : "" })
            onClicked: ApplicationWindow.window.openFoundStrategy(page.result.strategy) }
        PaperButton { width: parent.width; visible: !!page.result; text: App.t("ui.common.to_menu")
            onClicked: ApplicationWindow.window.toMenu() }
    }
}
