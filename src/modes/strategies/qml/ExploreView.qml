// Режим 3.1. Внизу крупная панель: 3.1.1 «Стратагемы» и 3.1.2 «Стратегии».
// 3.1.1: выбор двух и более изученных стратагем = параллельная связь (alpha-decisions, 5) и сверка с базой.
// 3.1.2: открытые стратегии (список вначале пуст, без «?»), личные конструкции, новый конструктор.
import QtQuick
import QtQuick.Controls.Basic
import P36

Item {
    id: view
    property int panel: 0
    property var selected: []
    property var notFound: false
    property var stratagems: App.studiedStratagems()
    property var strategies: App.openedStrategies()
    property var mine: App.userConstructions()

    Connections {
        target: App
        function onProgressChanged() { view.strategies = App.openedStrategies(); view.stratagems = App.studiedStratagems() }
        function onUserConstructionsChanged() { view.mine = App.userConstructions() }
    }

    function toggle(id) {
        notFound = false
        if (selected.indexOf(id) >= 0) selected = selected.filter(function(x) { return x !== id })
        else selected = selected.concat([id])
    }

    Flickable {
        anchors.fill: parent; anchors.bottomMargin: bottomPanel.height
        contentHeight: (view.panel === 0 ? p1 : p2).implicitHeight + 2 * Theme.pad
        clip: true

        // 3.1.1 Стратагемы
        Column {
            id: p1
            visible: view.panel === 0
            x: Theme.pad; y: Theme.pad; width: parent.width - 2 * Theme.pad; spacing: Theme.gap
            Text { width: parent.width; wrapMode: Text.Wrap; text: App.t("ui.explore.select_hint")
                font.pixelSize: Theme.fontSmall; color: Theme.inkSoft }
            Flow {
                width: parent.width; spacing: 8
                Repeater {
                    model: view.stratagems
                    Rectangle {
                        readonly property bool on: view.selected.indexOf(modelData.id) >= 0
                        width: (p1.width - 16) / 3; height: width * 1.2; radius: Theme.radius
                        color: on ? Theme.accentSoft : Theme.card
                        border.color: on ? Theme.accent : Theme.line; border.width: on ? 2 : 1
                        Column {
                            anchors.fill: parent; anchors.margins: 6; spacing: 2
                            PictureBox { width: parent.width; height: width * 0.6; source: modelData.image }
                            Text { width: parent.width; horizontalAlignment: Text.AlignHCenter
                                text: App.tf("ui.constructor.number", { "n": modelData.id })
                                font.pixelSize: Theme.fontSmall; font.bold: true; color: Theme.seal }
                            Text { width: parent.width; horizontalAlignment: Text.AlignHCenter; wrapMode: Text.Wrap
                                maximumLineCount: 2; elide: Text.ElideRight; text: modelData.name
                                font.pixelSize: Theme.fontSmall; color: Theme.ink }
                        }
                        MouseArea { anchors.fill: parent; onClicked: view.toggle(modelData.id) }
                    }
                }
            }
            PaperButton {
                width: parent.width; primary: true; enabled: view.selected.length >= 2
                text: App.t("ui.explore.check_selection")
                onClicked: {
                    const r = App.matchSelection(view.selected)
                    if (r.found) { view.selected = []; ApplicationWindow.window.openFoundStrategy(r) }
                    else view.notFound = true
                }
            }
            TextBlock { body: view.notFound ? App.t("ui.explore.not_described") : ""; tint: Theme.partialSoft }
            PaperButton {
                width: parent.width; visible: view.selected.length >= 1
                text: App.t("ui.explore.to_constructor")
                onClicked: ApplicationWindow.window.open("Constructor", { initialStratagems: view.selected })
            }
        }

        // 3.1.2 Стратегии
        Column {
            id: p2
            visible: view.panel === 1
            x: Theme.pad; y: Theme.pad; width: parent.width - 2 * Theme.pad; spacing: Theme.gap
            Text { width: parent.width; wrapMode: Text.Wrap; visible: view.strategies.length === 0
                text: App.t("ui.explore.no_strategies_yet"); font.pixelSize: Theme.fontBody; color: Theme.inkSoft }
            Repeater {
                model: view.strategies
                Rectangle {
                    width: p2.width; height: 72; radius: Theme.radius; color: Theme.card; border.color: Theme.line
                    Row {
                        x: 8; anchors.verticalCenter: parent.verticalCenter; spacing: Theme.gap
                        PictureBox { width: 56; height: 56; source: modelData.image }
                        Column {
                            anchors.verticalCenter: parent.verticalCenter
                            Text { text: modelData.name; font.pixelSize: Theme.fontBody; color: Theme.ink
                                width: p2.width - 90; elide: Text.ElideRight }
                            Text { text: modelData.composition; font.pixelSize: Theme.fontSmall; color: Theme.seal }
                        }
                    }
                    MouseArea { anchors.fill: parent
                        onClicked: ApplicationWindow.window.open("StrategyCard", { strategyId: modelData.id }) }
                }
            }
            Text { visible: view.mine.length > 0; text: App.t("ui.explore.my_constructions")
                font.bold: true; color: Theme.accent; font.pixelSize: Theme.fontBody }
            Repeater {
                model: view.mine
                Rectangle {
                    width: p2.width; height: 72; radius: Theme.radius; color: Theme.paperDeep; border.color: Theme.line
                    Row {
                        x: 8; anchors.verticalCenter: parent.verticalCenter; spacing: Theme.gap
                        PictureBox { width: 56; height: 56; source: modelData.image }
                        Column {
                            anchors.verticalCenter: parent.verticalCenter
                            Text { text: modelData.name; font.pixelSize: Theme.fontBody; color: Theme.ink
                                width: p2.width - 140; elide: Text.ElideRight }
                            Text { text: modelData.composition; font.pixelSize: Theme.fontSmall; color: Theme.inkSoft }
                        }
                    }
                    Text {
                        anchors.right: parent.right; anchors.rightMargin: Theme.gap; anchors.verticalCenter: parent.verticalCenter
                        text: "×"; font.pixelSize: 24; color: Theme.muted; z: 2
                        MouseArea { anchors.fill: parent; anchors.margins: -10
                            onClicked: ApplicationWindow.window.confirm(App.tf("ui.constructor.remove_confirm", { "name": modelData.name }),
                                                                        function() { App.deleteUserConstruction(modelData.id) }) }
                    }
                    MouseArea { anchors.fill: parent; anchors.rightMargin: 48
                        onClicked: ApplicationWindow.window.open("Constructor", { userConstructionId: modelData.id }) }
                }
            }
            PaperButton { width: parent.width; primary: true; text: App.t("ui.explore.new_construction")
                onClicked: ApplicationWindow.window.open("Constructor", {}) }
        }
    }

    TabStrip {
        id: bottomPanel
        objectName: "explorePanel"
        anchors.bottom: parent.bottom; width: parent.width
        large: true
        tabs: [ { title: App.t("ui.explore.panel_stratagems"), enabled: true },
                { title: App.t("ui.explore.panel_strategies"), enabled: true } ]
        onCurrentIndexChanged: view.panel = currentIndex
    }
}
