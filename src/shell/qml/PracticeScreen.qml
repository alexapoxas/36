// Раздел «Практика»: «Решение задач» (режим 4) и вторая кнопка-заглушка (Q-02).
import QtQuick
import QtQuick.Controls.Basic
import P36

ScreenPage {
    title: App.t("ui.menu.practice")
    PaperButton {
        width: parent.width; big: true; primary: true
        text: App.t("ui.practice.solve_tasks")
        onClicked: ApplicationWindow.window.open("PracticeTask")
    }
    PaperButton {
        width: parent.width; big: true; muted: true
        text: App.t("ui.practice.second_button")
        onClicked: ApplicationWindow.window.showToast(App.t("ui.common.in_development"))
    }
}
