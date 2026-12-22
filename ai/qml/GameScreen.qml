// Раздел «Игра» (0.2.0), вместо файла основного приложения: режим 6 открывает проверку своей ситуации.
import QtQuick
import QtQuick.Controls.Basic
import P36

ScreenPage {
    id: page
    title: App.t("ui.menu.game")
    Item { width: 1; height: Theme.gap / 2 }
    MenuCard {
        primary: true; iconName: "summit"
        title: App.t("ui.game.analyst")
        onClicked: ApplicationWindow.window.withAiHint(5, function() { ApplicationWindow.window.open("Analyst") })
    }
    MenuCard {
        iconName: "compass"
        title: App.t("ui.game.free_play")
        subtitle: App.t("ui.free.subtitle")
        onClicked: ApplicationWindow.window.withAiHint(6, function() { page.StackView.view.push(freeGame) })
    }
    Component { id: freeGame; FreeGamePage {} }
}
