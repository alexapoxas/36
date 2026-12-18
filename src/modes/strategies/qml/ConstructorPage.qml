// Сложный конструктор 3.1: собрать конструкцию, сверить с базой №3, сохранить как личную (4.3).
// Изменённая официальная стратегия остаётся личной конструкцией; карточка базы не меняется.
import QtQuick
import QtQuick.Controls.Basic
import P36

ScreenPage {
    id: page
    property string strategyId: ""          // открыть официальную стратегию для изменения
    property string userConstructionId: ""  // открыть личную конструкцию
    property var initialStratagems: []      // из 3.1.1: выбранные стратагемы — параллельный блок
    property var cmodel: App.newConstructor(true)
    property bool notFound: false
    title: App.t("ui.constructor.title")

    Component.onCompleted: {
        if (strategyId.length > 0) App.loadStrategy(cmodel, strategyId)
        else if (userConstructionId.length > 0) App.loadUserConstruction(cmodel, userConstructionId)
        else if (initialStratagems.length > 0) {
            cmodel.insertStep(0, "stratagem", initialStratagems[0])
            for (let i = 1; i < initialStratagems.length; ++i) cmodel.addToBlock(0, "stratagem", initialStratagems[i])
        }
    }
    Connections { target: page.cmodel; function onChanged() { page.notFound = false } }

    Text { width: parent.width; wrapMode: Text.Wrap; text: App.t("ui.constructor.help")
        font.pixelSize: Theme.fontSmall; color: Theme.inkSoft }
    ConstructorView { model: page.cmodel }
    TextBlock { body: page.notFound ? App.t("ui.explore.not_described") : ""; tint: Theme.partialSoft }
    Row {
        width: parent.width; spacing: Theme.gap
        PaperButton {
            width: (parent.width - Theme.gap) / 2; enabled: !page.cmodel.empty
            text: App.t("ui.constructor.save_mine")
            onClicked: saveDialog.open()
        }
        PaperButton {
            width: (parent.width - Theme.gap) / 2; primary: true; enabled: !page.cmodel.empty
            text: App.t("ui.constructor.check")
            onClicked: {
                const r = App.matchConstruction(page.cmodel)
                if (r.found) ApplicationWindow.window.openFoundStrategy(r)
                else page.notFound = true
            }
        }
    }
    SaveConstructionDialog {
        id: saveDialog
        onSaveRequested: function(name, description, iconId) {
            App.saveUserConstruction(page.cmodel, name, description, iconId, page.strategyId)
            ApplicationWindow.window.showToast(App.t("ui.constructor.saved"))
        }
    }
}
