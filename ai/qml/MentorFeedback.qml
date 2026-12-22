// Разбор локального ИИ-наставника (0.2.0), вместо файла основного приложения: вывод словами, а не баллами.
// Числа модели такого размера ненадёжны, поэтому игрок видит «Верно», «Частично верно», «Неверно» и почему.
import QtQuick
import QtQuick.Controls.Basic
import P36

Column {
    id: box
    property bool waiting: false
    property var feedback: null
    readonly property bool ready: !!(feedback && feedback.ok)
    function tintFor(score) { return [Theme.partialSoft, Theme.accentSoft, Theme.goodSoft][LocalAi.levelIndex(score)] }
    width: parent ? parent.width : 300
    spacing: Theme.gap
    visible: waiting || !!feedback

    SectionLabel { text: App.t("ui.llm.mentor") }
    Column {
        width: parent.width; spacing: 6; visible: box.waiting
        Text { width: parent.width; wrapMode: Text.Wrap; text: LocalAi.statusText
            font.pixelSize: Theme.fontBody; color: Theme.inkSoft }
        ProgressBar { width: parent.width; value: LocalAi.progress }
        Text { width: parent.width; wrapMode: Text.Wrap; text: App.t("ui.mentor.wait_note")
            font.pixelSize: Theme.fontSmall; color: Theme.muted }
    }
    TextBlock { visible: !!(box.feedback && !box.feedback.ok); tint: Theme.partialSoft
        body: box.feedback && !box.feedback.ok ? box.feedback.error : "" }
    Repeater {
        model: box.ready ? box.feedback.criteria : []
        TextBlock { heading: modelData.label; body: modelData.text; tint: box.tintFor(modelData.score) }
    }
    TextBlock { visible: !!(box.ready && box.feedback.planMatches && box.feedback.mode === 4)
        heading: box.ready && box.feedback.planMatches ? box.feedback.planMatches.label : ""
        body: box.ready && box.feedback.planMatches ? box.feedback.planMatches.text : ""
        tint: box.ready && box.feedback.planMatches ? box.tintFor(box.feedback.planMatches.score) : Theme.card }
    TextBlock { heading: App.t("ui.mentor.comment"); body: box.ready ? box.feedback.feedback : ""; tint: Theme.card }
    Text { width: parent.width; wrapMode: Text.Wrap; visible: box.ready
        text: App.t("ui.mentor.disclaimer") + (box.ready && box.feedback.truncated ? "\n" + box.feedback.truncated : "")
        font.pixelSize: Theme.fontSmall; color: Theme.muted }
}
