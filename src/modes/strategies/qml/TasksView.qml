// Режим 3.2 — подготовленные задачи. Решение собирается в конструкторе из изученных стратагем и открытых стратегий.
// Результат в 1.0.0: Correct (краткое объяснение) или Incorrect (подробный разбор эталона). Результат не сохраняется.
import QtQuick
import QtQuick.Controls.Basic
import P36

Item {
    id: view
    property var task: App.nextTask32("")
    property var cmodel: App.newConstructor(true)
    property var refModel: App.newConstructor(false)
    property var result: null

    function next() {
        task = App.nextTask32(task.id || "")
        cmodel = App.newConstructor(true)
        result = null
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
            Text { width: parent.width; visible: !view.task.id; wrapMode: Text.Wrap
                text: App.t("ui.tasks.none"); color: Theme.inkSoft; font.pixelSize: Theme.fontBody }
            Column {
                width: parent.width; spacing: Theme.gap; visible: !!view.task.id
                Text { width: parent.width; text: view.task.title || ""; wrapMode: Text.Wrap
                    font.pixelSize: Theme.fontTitle; font.family: Theme.serif; color: Theme.ink }
                TextBlock { body: view.task.text || ""; tint: Theme.card }
                TextBlock { heading: App.t("ui.tasks.task"); body: view.task.task || "" }
                Text { text: App.t("ui.tasks.your_solution"); font.bold: true; color: Theme.accent; font.pixelSize: Theme.fontBody }
                ConstructorView { model: view.cmodel }
                PaperButton { width: parent.width; primary: true; visible: !view.result
                    enabled: !view.cmodel.empty
                    text: App.t("ui.tasks.check")
                    onClicked: {
                        view.result = App.checkTask32(view.task.id, view.cmodel)
                        view.cmodel.readOnly = true
                        App.loadTask32Reference(view.refModel, view.task.id); view.refModel.readOnly = true
                        if (view.result.strategy && view.result.strategy.isNew)
                            ApplicationWindow.window.showToast(App.tf("ui.tasks.strategy_opened", { "name": view.result.strategy.name }))
                    }
                }
                Column {
                    width: parent.width; spacing: Theme.gap; visible: !!view.result
                    Rectangle {
                        width: parent.width; height: vt.implicitHeight + 2 * Theme.gap; radius: Theme.radius
                        color: view.result && view.result.verdict === "correct" ? Theme.goodSoft : Theme.sealSoft
                        Text { id: vt; anchors.centerIn: parent; text: view.result ? view.result.verdictText : ""
                            font.pixelSize: Theme.fontTitle; font.family: Theme.serif
                            color: view.result && view.result.verdict === "correct" ? Theme.good : Theme.seal }
                    }
                    TextBlock { body: view.result ? view.result.explanation : "" }
                    Text { visible: view.result && view.result.verdict !== "correct"
                        text: App.t("ui.tasks.reference"); font.bold: true; color: Theme.accent; font.pixelSize: Theme.fontBody }
                    ConstructorView { visible: view.result && view.result.verdict !== "correct"; model: view.refModel }
                    PaperButton { width: parent.width
                        visible: !!(view.result && view.result.strategy && view.result.strategy.found)
                        text: App.tf("ui.tasks.open_strategy", { "name": view.result && view.result.strategy ? view.result.strategy.name : "" })
                        onClicked: ApplicationWindow.window.openFoundStrategy(view.result.strategy) }
                    Row {
                        width: parent.width; spacing: Theme.gap
                        PaperButton { width: (parent.width - Theme.gap) / 2; text: App.t("ui.common.to_menu")
                            onClicked: ApplicationWindow.window.toMenu() }
                        PaperButton { width: (parent.width - Theme.gap) / 2; primary: true
                            text: App.t("ui.tasks.next"); onClicked: view.next() }
                    }
                }
            }
        }
    }
}
