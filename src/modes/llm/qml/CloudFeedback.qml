// Разбор наставника (LLM) для режимов 4 и 5 (0.0.381): общий балл, критерии, разборы частей (режим 5),
// отдельный показатель «Соответствие плана стратегии» — в общий балл не входит (спецификация, 12).
import QtQuick
import QtQuick.Controls.Basic
import P36

Column {
    id: box
    property bool waiting: false
    property var feedback: null
    width: parent ? parent.width : 300
    spacing: Theme.gap
    visible: waiting || !!feedback

    SectionLabel { text: App.t("ui.llm.mentor") }
    Row {
        visible: box.waiting; spacing: Theme.gap
        BusyIndicator { running: box.waiting; width: 32; height: 32 }
        Text { anchors.verticalCenter: parent.verticalCenter; text: App.t("ui.llm.waiting")
            font.pixelSize: Theme.fontBody; color: Theme.inkSoft }
    }
    TextBlock { visible: !!(box.feedback && !box.feedback.ok); tint: Theme.partialSoft
        body: box.feedback && !box.feedback.ok ? box.feedback.error : "" }
    Column {
        width: parent.width; spacing: Theme.gap; visible: !!(box.feedback && box.feedback.ok)
        Text { width: parent.width; wrapMode: Text.Wrap; horizontalAlignment: Text.AlignHCenter
            text: box.feedback && box.feedback.ok ? box.feedback.totalText : ""
            font.pixelSize: Theme.fontTitle; font.family: Theme.serif; font.bold: true; color: Theme.seal }
        Repeater {
            model: box.feedback && box.feedback.ok ? box.feedback.criteria : []
            TextBlock { heading: modelData.label + " — " + modelData.score; body: modelData.text }
        }
        Repeater {
            model: box.feedback && box.feedback.ok && box.feedback.parts ? box.feedback.parts : []
            TextBlock { heading: modelData.label; body: modelData.text; tint: Theme.card }
        }
        TextBlock { heading: App.t("ui.llm.feedback"); body: box.feedback && box.feedback.ok ? box.feedback.feedback : ""
            tint: Theme.accentSoft }
        TextBlock { visible: !!(box.feedback && box.feedback.planMatches); tint: Theme.card
            heading: box.feedback && box.feedback.planMatches
                     ? box.feedback.planMatches.label + " — " + box.feedback.planMatches.score : ""
            body: box.feedback && box.feedback.planMatches
                  ? box.feedback.planMatches.text + "\n" + App.t("ui.llm.plan_not_in_total") : "" }
        Text { width: parent.width; wrapMode: Text.Wrap; visible: text.length > 0
            text: box.feedback && box.feedback.truncated ? box.feedback.truncated : ""
            font.pixelSize: Theme.fontSmall; color: Theme.muted }
    }
}
