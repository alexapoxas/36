// Карточка стратегии: картинка, название, конструкция, описание, примеры.
// Конструкцию можно изменить в конструкторе — получится личная конструкция; эта карточка не меняется.
import QtQuick
import QtQuick.Controls.Basic
import P36

ScreenPage {
    id: page
    property string strategyId: ""
    property var card: App.strategyCard(strategyId)
    property var cmodel: App.newConstructor(false)
    title: card.name || ""
    Component.onCompleted: { App.loadStrategy(cmodel, strategyId); cmodel.readOnly = true }

    PictureBox { width: parent.width; height: width * 0.5; source: page.card.image || "" }
    Text { width: parent.width; text: page.card.name || ""; wrapMode: Text.Wrap
        font.pixelSize: Theme.fontHuge; font.family: Theme.serif; color: Theme.ink }
    Text { text: App.t("ui.strategy.composition"); font.bold: true; color: Theme.accent; font.pixelSize: Theme.fontBody }
    ConstructorView { model: page.cmodel }
    PaperButton { width: parent.width; text: App.t("ui.strategy.edit_in_constructor")
        onClicked: ApplicationWindow.window.open("Constructor", { strategyId: page.strategyId }) }
    TextBlock { heading: App.t("ui.strategy.essence"); body: page.card.essence || "" }
    TextBlock { heading: App.t("ui.strategy.opportunity"); body: page.card.opportunity || "" }
    TextBlock { heading: App.t("ui.strategy.interaction"); body: page.card.interaction || "" }
    TextBlock { heading: App.t("ui.strategy.difference_from_sum"); body: page.card.differenceFromSum || "" }
    TextBlock { heading: App.t("ui.strategy.works_when"); body: page.card.worksWhen || "" }
    TextBlock { heading: App.t("ui.strategy.fails_when"); body: page.card.failsWhen || "" }
    Text { text: App.t("ui.strategy.examples"); font.bold: true; color: Theme.accent; font.pixelSize: Theme.fontBody
        visible: page.card.examples && page.card.examples.length > 0 }
    Repeater {
        model: page.card.examples || []
        Column {
            width: parent.width; spacing: 6
            TextBlock { heading: App.tf("ui.card.example_n", { "n": index + 1 }); body: modelData.text; tint: Theme.card }
            TextBlock { heading: App.t("ui.strategy.example_breakdown"); body: modelData.breakdown }
        }
    }
    Text { width: parent.width; wrapMode: Text.Wrap; text: App.t("ui.strategy.examples_disclaimer")
        font.pixelSize: Theme.fontSmall; font.italic: true; color: Theme.muted }
    TextBlock { heading: App.t("ui.strategy.summary"); body: page.card.summary || ""; tint: Theme.accentSoft }
    PaperButton { width: parent.width; text: App.t("ui.strategy.guess.title")
        onClicked: ApplicationWindow.window.open("Guess", { strategyId: page.strategyId }) }
}
