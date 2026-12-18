// Режим 2 — распознавание. Сетка только изученных стратагем.
// Первое нажатие — основная стратагема, следующие — дополнительные; повторное нажатие снимает выбор.
// Разбор показывается сразу целиком. LLM не используется.
import QtQuick
import QtQuick.Controls.Basic
import P36

Item {
    id: view
    property var situation: App.nextRecognition("")
    property var stratagems: App.studiedStratagems()
    property int primary: 0
    property var additional: []
    property var result: null
    property string stats: App.mode2StatsText()

    function toggle(id) {
        if (result) return
        if (primary === id) {
            primary = additional.length > 0 ? additional[0] : 0
            additional = additional.slice(1)
        } else if (additional.indexOf(id) >= 0) {
            additional = additional.filter(function(x) { return x !== id })
        } else if (primary === 0) {
            primary = id
        } else {
            additional = additional.concat([id])
        }
    }
    function next() {
        situation = App.nextRecognition(situation.id || "")
        primary = 0; additional = []; result = null
        flick.contentY = 0
    }

    Flickable {
        id: flick
        anchors.fill: parent
        contentHeight: col.implicitHeight + 2 * Theme.pad
        clip: true
        Column {
            id: col
            x: Theme.pad; y: Theme.pad; width: parent.width - 2 * Theme.pad; spacing: Theme.gap

            Text { width: parent.width; text: view.stats; font.pixelSize: Theme.fontSmall; color: Theme.inkSoft
                wrapMode: Text.Wrap }

            Text { width: parent.width; visible: !view.situation.id; wrapMode: Text.Wrap
                text: App.t("ui.recognition.no_situations"); font.pixelSize: Theme.fontBody; color: Theme.inkSoft }

            Column {
                width: parent.width; spacing: Theme.gap; visible: !!view.situation.id
                Text { width: parent.width; text: view.situation.title || ""; wrapMode: Text.Wrap
                    font.pixelSize: Theme.fontTitle; font.family: Theme.serif; color: Theme.ink }
                TextBlock { body: view.situation.text || ""; tint: Theme.card }
                Text { width: parent.width; wrapMode: Text.Wrap; text: App.t("ui.recognition.choose_hint")
                    font.pixelSize: Theme.fontSmall; color: Theme.inkSoft }

                Flow {
                    width: parent.width; spacing: 8
                    Repeater {
                        model: view.stratagems
                        Rectangle {
                            readonly property bool isPrimary: view.primary === modelData.id
                            readonly property bool isAdditional: view.additional.indexOf(modelData.id) >= 0
                            width: (col.width - 16) / 3; height: width * 1.25
                            radius: Theme.radius
                            color: isPrimary ? Theme.accentSoft : Theme.card
                            border.color: isPrimary || isAdditional ? Theme.accent : Theme.line
                            border.width: isPrimary ? 3 : (isAdditional ? 2 : 1)
                            Column {
                                anchors.fill: parent; anchors.margins: 6; spacing: 2
                                PictureBox { width: parent.width; height: width * 0.6; source: modelData.image }
                                Text { width: parent.width; horizontalAlignment: Text.AlignHCenter
                                    text: App.tf("ui.constructor.number", { "n": modelData.id })
                                    font.pixelSize: Theme.fontSmall; font.bold: true; color: Theme.seal }
                                Text { width: parent.width; horizontalAlignment: Text.AlignHCenter; wrapMode: Text.Wrap
                                    maximumLineCount: 2; elide: Text.ElideRight
                                    text: modelData.name; font.pixelSize: Theme.fontSmall; color: Theme.ink }
                            }
                            Text { anchors.top: parent.top; anchors.right: parent.right; anchors.margins: 4
                                visible: isPrimary || isAdditional
                                text: isPrimary ? App.t("ui.recognition.primary_mark") : App.t("ui.recognition.additional_mark")
                                font.pixelSize: 11; color: Theme.accent; font.bold: true }
                            MouseArea { anchors.fill: parent; onClicked: view.toggle(modelData.id) }
                        }
                    }
                }

                PaperButton { width: parent.width; primary: true; visible: !view.result
                    enabled: view.primary !== 0
                    text: App.t("ui.recognition.answer")
                    onClicked: { view.result = App.checkRecognition(view.situation.id, view.primary, view.additional)
                        view.stats = App.mode2StatsText() } }

                // Разбор целиком
                Column {
                    width: parent.width; spacing: Theme.gap; visible: !!view.result
                    Rectangle {
                        width: parent.width; height: verdict.implicitHeight + 2 * Theme.gap; radius: Theme.radius
                        color: !view.result ? "transparent" : view.result.verdict === "correct" ? Theme.goodSoft
                             : view.result.verdict === "partial" ? Theme.partialSoft : Theme.sealSoft
                        Text { id: verdict; anchors.centerIn: parent; text: view.result ? view.result.verdictText : ""
                            font.pixelSize: Theme.fontTitle; font.family: Theme.serif
                            color: !view.result ? Theme.ink : view.result.verdict === "correct" ? Theme.good
                                 : view.result.verdict === "partial" ? Theme.partial : Theme.seal }
                    }
                    TextBlock {
                        heading: App.t("ui.recognition.correct_answer")
                        body: view.result ? view.result.correct.map(function(c) {
                            return App.tf("ui.constructor.number", { "n": c.id }) + " " + c.name }).join("\n") : ""
                    }
                    TextBlock { body: view.result ? view.result.unstudiedNote : ""; tint: Theme.partialSoft }
                    TextBlock { heading: App.t("ui.recognition.explanation"); body: view.result ? view.result.explanation : "" }
                    Repeater {
                        model: view.result ? view.result.confusables : []
                        TextBlock { heading: App.tf("ui.recognition.confusable", { "name": modelData.name }); body: modelData.text }
                    }
                    Row {
                        width: parent.width; spacing: Theme.gap
                        PaperButton { width: (parent.width - Theme.gap) / 2; text: App.t("ui.common.to_menu")
                            onClicked: ApplicationWindow.window.toMenu() }
                        PaperButton { width: (parent.width - Theme.gap) / 2; primary: true
                            text: App.t("ui.recognition.next"); onClicked: view.next() }
                    }
                }
            }
        }
    }
}
