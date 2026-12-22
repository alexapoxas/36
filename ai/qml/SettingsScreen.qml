// «Настройки» (0.2.0), вместо файла основного приложения: вместо ключей и поставщиков — состояние локальной модели
// и замер скорости на этом телефоне.
import QtQuick
import QtQuick.Controls.Basic
import P36

ScreenPage {
    title: App.t("ui.start.settings")
    SectionLabel { text: App.t("ui.settings.theme") }
    ThemeSwitch {}
    Text { width: parent.width; wrapMode: Text.Wrap; text: App.t("ui.settings.theme_note")
        font.pixelSize: Theme.fontSmall; color: Theme.inkSoft }
    TextBlock { heading: App.t("ui.settings.language"); body: App.t("ui.settings.language_ru"); tint: Theme.card }
    SectionLabel { text: App.t("ui.settings.llm") }
    Text { width: parent.width; wrapMode: Text.Wrap; text: App.t("ui.settings.llm_note")
        font.pixelSize: Theme.fontSmall; color: Theme.inkSoft }
    Text { width: parent.width; wrapMode: Text.Wrap; text: LocalAi.statusText
        font.pixelSize: Theme.fontBody; color: LocalAi.available ? Theme.ink : Theme.seal }
    ProgressBar { width: parent.width; visible: LocalAi.busy; value: LocalAi.progress }
    PaperButton { width: parent.width; enabled: LocalAi.available && !LocalAi.busy
        text: App.t("ui.mentor.benchmark"); onClicked: LocalAi.benchmark() }
    TextBlock { visible: LocalAi.lastStats.length > 0; body: LocalAi.lastStats; tint: Theme.card }
    TextBlock { heading: App.t("ui.settings.tokens"); body: App.tokenBalanceText + "\n" + App.t("ui.settings.tokens_note"); tint: Theme.card }
    TextBlock { heading: App.t("ui.settings.progress"); body: App.t("ui.settings.progress_local") }
    PaperButton {
        width: parent.width; danger: true
        text: App.t("ui.settings.reset")
        onClicked: ApplicationWindow.window.confirm(App.t("ui.settings.reset_confirm"), function() {
            App.resetProgress()
            ApplicationWindow.window.showToast(App.t("ui.settings.reset_done"))
        })
    }
}
