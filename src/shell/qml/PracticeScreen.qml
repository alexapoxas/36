// Раздел «Практика»: «Решение задач» (режим 4) и вторая кнопка-заглушка (Q-02).
import QtQuick
import QtQuick.Controls.Basic
import P36

ScreenPage {
    title: App.t("ui.menu.practice")
    Item { width: 1; height: Theme.gap / 2 }
    MenuCard {
        primary: true; iconName: "compass"
        title: App.t("ui.practice.solve_tasks")
        onClicked: ApplicationWindow.window.open("PracticeTask")
    }
    MenuCard {
        muted: true
        title: App.t("ui.practice.second_button")
        subtitle: title === App.t("ui.common.in_development") ? "" : App.t("ui.common.in_development")
        onClicked: ApplicationWindow.window.showToast(App.t("ui.common.in_development"))
    }
}
