// Раздел «Игра»: режимы 5 и 6 — отдельно от режимов 1–4 (alpha-decisions, 2). Режим 6 — заглушка.
import QtQuick
import QtQuick.Controls.Basic
import P36

ScreenPage {
    title: App.t("ui.menu.game")
    Item { width: 1; height: Theme.gap / 2 }
    MenuCard {
        primary: true; iconName: "summit"
        title: App.t("ui.game.analyst")
        onClicked: ApplicationWindow.window.open("Analyst")
    }
    MenuCard {
        muted: true
        title: App.t("ui.game.free_play")
        subtitle: title === App.t("ui.common.in_development") ? "" : App.t("ui.common.in_development")
        onClicked: ApplicationWindow.window.open("InDevelopment", { title: App.t("ui.game.free_play") })
    }
}
