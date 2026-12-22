// «Настройки»: тема оформления, язык (в альфе только русский), ключ LLM для теста (0.0.38) и сброс прогресса.
import QtQuick
import QtQuick.Controls.Basic
import P36

ScreenPage {
    title: App.t("ui.start.settings")
    SectionLabel { text: App.t("ui.settings.theme") }
    ThemeSwitch {}
    Text { width: parent.width; wrapMode: Text.Wrap; text: App.t("ui.settings.theme_note")
        font.pixelSize: Theme.fontSmall; color: Theme.inkSoft }
    Item { width: 1; height: Theme.gap / 2 }
    TextBlock { heading: App.t("ui.settings.language"); body: App.t("ui.settings.language_ru"); tint: Theme.card }
    Item { width: 1; height: Theme.gap / 2 }
    // 0.1.02: ИИ-наставник — поставщик, адрес и модель (для «Другого»), свой ключ, инструкция «Как подключить».
    // Ключ хранится только на этом устройстве; ключа разработчика в приложении нет.
    Column {
        id: ai
        width: parent.width; spacing: Theme.gap; visible: App.llmEnabled
        property var providers: App.aiProviders()
        property var settings: App.aiSettings()
        property string selected: settings.provider
        property bool showHelp: false
        readonly property bool bot: selected === "bot"
        readonly property var current: providers.find(function(p) { return p.id === ai.selected }) || ({})
        function reload() { settings = App.aiSettings(); urlField.text = settings.url; modelField.text = settings.model }
        Connections { target: App; function onLlmChanged() { ai.settings = App.aiSettings() } }
        Component.onCompleted: reload()

        SectionLabel { text: App.t("ui.settings.llm") }
        Text { width: parent.width; wrapMode: Text.Wrap; text: App.t("ui.settings.llm_note")
            font.pixelSize: Theme.fontSmall; color: Theme.inkSoft }
        Flow {
            width: parent.width; spacing: 6
            Repeater {
                model: ai.providers
                PaperButton { text: modelData.name; implicitHeight: 36; primary: ai.selected === modelData.id
                    onClicked: { ai.selected = modelData.id; ai.showHelp = false
                        App.selectAiProvider(modelData.id); ai.reload() } }
            }
        }
        // 0.2.0: бот — модель внутри приложения; ключ и адрес не нужны.
        Column {
            width: parent.width; spacing: Theme.gap; visible: ai.bot
            Text { width: parent.width; wrapMode: Text.Wrap; text: App.t("ui.settings.bot_note")
                font.pixelSize: Theme.fontSmall; color: Theme.inkSoft }
            Text { width: parent.width; wrapMode: Text.Wrap; text: Bot.statusText
                font.pixelSize: Theme.fontBody; color: Bot.available ? Theme.ink : Theme.seal }
            ProgressBar { width: parent.width; visible: Bot.busy; value: Bot.progress }
            PaperButton { width: parent.width; enabled: Bot.available && !Bot.busy
                text: App.t("ui.mentor.benchmark"); onClicked: Bot.benchmark() }
            TextBlock { visible: Bot.lastStats.length > 0; body: Bot.lastStats; tint: Theme.card }
        }
        Text { width: parent.width; wrapMode: Text.Wrap; visible: !ai.bot
            text: ai.settings.ready ? App.t("ui.settings.llm_key_set") : App.t("ui.settings.llm_key_missing")
            font.pixelSize: Theme.fontBody; color: ai.settings.ready ? Theme.ink : Theme.seal }
        PaperButton { width: parent.width; visible: !ai.bot; text: App.t(ai.showHelp ? "ui.ai.help_hide" : "ui.ai.help_show")
            onClicked: ai.showHelp = !ai.showHelp }
        TextBlock { visible: ai.showHelp; body: ai.current.help || ""; tint: Theme.accentSoft }
        TextField {
            id: urlField; width: parent.width; visible: !!ai.current.needsUrl
            placeholderText: App.t("ui.ai.url_placeholder")
            background: Rectangle { color: Theme.card; border.color: urlField.activeFocus ? Theme.accent : Theme.line
                radius: Theme.radiusSmall }
        }
        TextField {
            id: modelField; width: parent.width; visible: !ai.bot
            placeholderText: ai.current.defaultModel ? App.tf("ui.ai.model_default", { "model": ai.current.defaultModel })
                                                     : App.t("ui.ai.model_placeholder")
            background: Rectangle { color: Theme.card; border.color: modelField.activeFocus ? Theme.accent : Theme.line
                radius: Theme.radiusSmall }
        }
        TextField {
            id: keyField; width: parent.width; visible: !ai.bot
            echoMode: TextInput.Password
            placeholderText: App.t("ui.settings.llm_key_placeholder")
            background: Rectangle { color: Theme.card; border.color: keyField.activeFocus ? Theme.accent : Theme.line
                radius: Theme.radiusSmall }
        }
        Row {
            width: parent.width; spacing: Theme.gap; visible: !ai.bot
            PaperButton { width: (parent.width - Theme.gap) / 2; primary: true
                text: App.t("ui.common.save")
                onClicked: { App.saveAiSettings(ai.selected, urlField.text, modelField.text, keyField.text); keyField.text = ""
                    ai.reload(); ApplicationWindow.window.showToast(App.t("ui.settings.llm_key_saved")) } }
            PaperButton { width: (parent.width - Theme.gap) / 2; enabled: !!ai.settings.keySet
                text: App.t("ui.settings.llm_key_remove")
                onClicked: App.setLlmApiKey("") }
        }
    }
    Item { width: 1; height: Theme.gap / 2; visible: App.llmEnabled }
    // Бета 0.1.0 (п. 1): токены подключены формально.
    TextBlock { heading: App.t("ui.settings.tokens"); body: App.tokenBalanceText + "\n" + App.t("ui.settings.tokens_note")
        tint: Theme.card }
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
