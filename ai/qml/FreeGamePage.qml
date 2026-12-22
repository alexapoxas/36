// Режим 6 — своя ситуация (0.2.0): игрок описывает ситуацию и цель, собирает решение из изученных стратагем
// и пишет план; локальный ИИ проверяет. Эталона нет, поэтому вывод делает только модель. Диалога нет.
import QtQuick
import QtQuick.Controls.Basic
import P36

ScreenPage {
    id: page
    property var cmodel: App.newConstructor(true)
    property bool cmodelEdited: false
    property bool sent: false
    property var result: null
    leaveConfirm: !sent && (situation.text.length > 0 || goal.text.length > 0 || plan.text.length > 0 || cmodelEdited)
    title: App.t("ui.game.free_play")

    Connections { target: page.cmodel; function onChanged() { page.cmodelEdited = !page.cmodel.empty } }
    Connections { target: LocalAi; function onFreeFeedback(r) {
        if (!page.sent || page.result) return
        page.result = r
        if (!r.ok) { page.sent = false; page.cmodel.readOnly = false } // можно отправить ещё раз
    } }
    function tintFor(score) { return [Theme.partialSoft, Theme.accentSoft, Theme.goodSoft][LocalAi.levelIndex(score)] }

    Text { width: parent.width; wrapMode: Text.Wrap; text: App.t("ui.free.intro")
        font.pixelSize: Theme.fontBody; color: Theme.inkSoft }
    SectionLabel { text: "1. " + App.t("ui.free.situation") }
    LimitedTextArea { id: situation; mode: 5; llmField: true; readOnly: page.sent; placeholderText: App.t("ui.free.situation_placeholder") }
    SectionLabel { text: "2. " + App.t("ui.practice.goal") }
    LimitedTextArea { id: goal; mode: 5; llmField: true; readOnly: page.sent; placeholderText: App.t("ui.free.goal_placeholder") }
    SectionLabel { text: "3. " + App.t("ui.analyst.elements") }
    ConstructorView { model: page.cmodel; mode: 6 }
    SectionLabel { text: "4. " + App.t("ui.free.plan") }
    LimitedTextArea { id: plan; mode: 5; llmField: true; readOnly: page.sent; placeholderText: App.t("ui.analyst.plan_placeholder") }
    PaperButton {
        width: parent.width; primary: true; visible: !page.sent
        enabled: LocalAi.available && !LocalAi.busy && !page.cmodel.empty
                 && situation.text.trim().length > 0 && goal.text.trim().length > 0 && plan.text.trim().length > 0
        text: App.t("ui.analyst.submit")
        onClicked: {
            page.result = null
            const cut = function(s) { return s.substring(0, App.llmMaxUserChars()) }
            if (!LocalAi.checkFree(cut(situation.text), cut(goal.text), page.cmodel, cut(plan.text))) return
            page.sent = true; page.cmodel.readOnly = true
        }
    }
    TextBlock { visible: !LocalAi.available; body: App.t("ui.mentor.error.missing"); tint: Theme.partialSoft }
    Column {
        width: parent.width; spacing: 6; visible: page.sent && !page.result
        Text { width: parent.width; wrapMode: Text.Wrap; text: LocalAi.statusText; font.pixelSize: Theme.fontBody; color: Theme.inkSoft }
        ProgressBar { width: parent.width; value: LocalAi.progress }
        Text { width: parent.width; wrapMode: Text.Wrap; text: App.t("ui.mentor.wait_note"); font.pixelSize: Theme.fontSmall; color: Theme.muted }
    }
    TextBlock { visible: !!(page.result && !page.result.ok); body: page.result && page.result.error ? page.result.error : ""; tint: Theme.partialSoft }
    Column {
        width: parent.width; spacing: Theme.gap; visible: !!(page.result && page.result.ok)
        SectionLabel { text: App.t("ui.llm.mentor") }
        TextBlock { visible: !!(page.result && page.result.choiceText)
            heading: page.result && page.result.choiceText ? App.t("ui.llm.criterion.construction_logic") : ""
            body: page.result && page.result.choiceText ? LocalAi.levelName(page.result.choiceScore) + ". " + page.result.choiceText : ""
            tint: page.result && page.result.choiceText ? page.tintFor(page.result.choiceScore) : Theme.card }
        TextBlock { visible: !!(page.result && page.result.planText)
            heading: App.t("ui.llm.criterion.plan_matches_strategy")
            body: page.result && page.result.planText ? LocalAi.levelName(page.result.planScore) + ". " + page.result.planText : ""
            tint: page.result && page.result.planText ? page.tintFor(page.result.planScore) : Theme.card }
        TextBlock { heading: App.t("ui.mentor.comment"); body: page.result && page.result.comment ? page.result.comment : ""; tint: Theme.card }
        Text { width: parent.width; wrapMode: Text.Wrap; text: App.t("ui.mentor.disclaimer") + " " + App.t("ui.free.no_reference")
            font.pixelSize: Theme.fontSmall; color: Theme.muted }
        PaperButton { width: parent.width; text: App.t("ui.common.to_menu"); onClicked: ApplicationWindow.window.toMenu() }
    }
}
