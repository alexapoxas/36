// Раздел «Игра»: режимы 5 и 6 — отдельно от режимов 1–4 (alpha-decisions, 2). Режим 6 — заглушка.
import QtQuick
import QtQuick.Controls.Basic
import P36

ScreenPage {
    title: App.t("ui.menu.game")
    PaperButton {
        width: parent.width; big: true; primary: true
        text: App.t("ui.game.analyst")
        onClicked: ApplicationWindow.window.open("Analyst")
    }
    PaperButton {
        width: parent.width; big: true; muted: true
        text: App.t("ui.game.free_play")
        onClicked: ApplicationWindow.window.open("InDevelopment", { title: App.t("ui.game.free_play") })
    }
}
