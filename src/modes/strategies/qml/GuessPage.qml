// Найдена новая стратегия: игрок может вписать своё название и предположение о смысле и применении.
// Простое сравнение по ключевым словам из базы: «не совсем» / «близко» / «вы правы! вот наше описание».
import QtQuick
import QtQuick.Controls.Basic
import P36

ScreenPage {
    id: page
    property string strategyId: ""
    property var result: null
    title: App.t("ui.strategy.guess.found")

    Text { width: parent.width; wrapMode: Text.Wrap; text: App.t("ui.strategy.guess.title")
        font.pixelSize: Theme.fontTitle; font.family: Theme.serif; color: Theme.ink }
    Text { width: parent.width; wrapMode: Text.Wrap; text: App.t("ui.strategy.guess.hint")
        font.pixelSize: Theme.fontBody; color: Theme.inkSoft }
    TextField { id: nameField; width: parent.width; placeholderText: App.t("ui.strategy.guess.name_placeholder") }
    TextArea {
        id: guessField; width: parent.width; height: 160; wrapMode: TextEdit.Wrap
        placeholderText: App.t("ui.strategy.guess.text_placeholder")
        background: Rectangle { color: Theme.card; border.color: parent.activeFocus ? Theme.accent : Theme.line; radius: Theme.radiusSmall }
    }
    TextBlock { body: page.result ? page.result.text : ""
        tint: !page.result ? "transparent" : page.result.result === "right" ? Theme.goodSoft
            : page.result.result === "close" ? Theme.partialSoft : Theme.sealSoft }
    PaperButton { width: parent.width; primary: !page.result
        enabled: (nameField.text + guessField.text).trim().length > 0
        text: App.t("ui.strategy.guess.check")
        onClicked: page.result = App.compareGuess(page.strategyId, nameField.text + " " + guessField.text) }
    PaperButton { width: parent.width; primary: !!page.result
        text: page.result ? App.t("ui.strategy.guess.open_card") : App.t("ui.strategy.guess.skip")
        onClicked: ApplicationWindow.window.replaceTop("StrategyCard", { strategyId: page.strategyId }) }
}
