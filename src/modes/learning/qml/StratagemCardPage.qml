// Режим 1 — карточка: разворот → «Далее» → пример 1 с разбором → … (до 3 примеров) → «Изучено».
// Для изученной: «Посмотреть примеры» и возможность снять отметку. Свайпать можно свободно.
import QtQuick
import QtQuick.Controls.Basic
import P36

Page {
    id: page
    property int stratagemId: 0
    property var card: App.stratagemCard(stratagemId)
    property bool studied: card.studied === true
    readonly property int pageCount: 1 + (card.examples ? card.examples.length : 0)
    readonly property bool lastPage: swipe.currentIndex === pageCount - 1
    background: Rectangle { color: Theme.paper }

    header: Rectangle {
        height: Theme.touch + 8; color: Theme.paperDeep
        ToolButton {
            id: backBtn
            anchors.verticalCenter: parent.verticalCenter; width: Theme.touch; height: Theme.touch
            contentItem: Text { text: "‹"; font.pixelSize: 32; color: Theme.ink
                horizontalAlignment: Text.AlignHCenter; verticalAlignment: Text.AlignVCenter }
            background: Item {}
            onClicked: ApplicationWindow.window.back()
        }
        Text { anchors.left: backBtn.right; anchors.right: parent.right; anchors.rightMargin: Theme.pad
            anchors.verticalCenter: parent.verticalCenter; elide: Text.ElideRight
            text: App.tf("ui.constructor.number", { "n": page.stratagemId }) + "  " + (page.card.name || "")
            font.pixelSize: Theme.fontTitle; font.family: Theme.serif; color: Theme.ink }
    }

    SwipeView {
        id: swipe
        anchors.fill: parent
        anchors.bottomMargin: footer.height
        clip: true

        // Разворот карточки
        Flickable {
            contentHeight: main.implicitHeight + 2 * Theme.pad; clip: true
            Column {
                id: main
                x: Theme.pad; y: Theme.pad; width: parent.width - 2 * Theme.pad; spacing: Theme.gap
                PictureBox { width: parent.width; height: width * 0.7; source: page.card.image || ""
                    label: App.tf("ui.constructor.number", { "n": page.stratagemId }) }
                Text { width: parent.width; text: page.card.name || ""; wrapMode: Text.Wrap
                    font.pixelSize: Theme.fontHuge; font.family: Theme.serif; color: Theme.ink }
                Text { width: parent.width; visible: text.length > 0; text: page.card.nameAlt || ""; wrapMode: Text.Wrap
                    font.pixelSize: Theme.fontBody; font.italic: true; color: Theme.inkSoft }
                TextBlock { heading: App.t("ui.card.essence"); body: page.card.essence || "" }
                TextBlock { heading: App.t("ui.card.mechanism"); body: page.card.mechanism || "" }
                Column {
                    width: parent.width; spacing: 6
                    visible: page.card.differences && page.card.differences.length > 0
                    Text { text: App.t("ui.card.differences"); font.bold: true; color: Theme.accent; font.pixelSize: Theme.fontBody }
                    Repeater {
                        model: page.card.differences || []
                        TextBlock { heading: App.tf("ui.constructor.number", { "n": modelData.id }) + " " + modelData.name
                            body: modelData.text }
                    }
                }
                // Подробная часть: китайское название (alpha-decisions, 1)
                TextBlock { heading: App.t("ui.card.chinese_name")
                    body: (page.card.hanzi || "") + (page.card.pinyin ? "  " + page.card.pinyin : "") }
            }
        }

        Repeater {
            model: page.card.examples || []
            Flickable {
                contentHeight: ex.implicitHeight + 2 * Theme.pad; clip: true
                Column {
                    id: ex
                    x: Theme.pad; y: Theme.pad; width: parent.width - 2 * Theme.pad; spacing: Theme.gap
                    Text { text: App.tf("ui.card.example_n", { "n": index + 1 }); font.bold: true; color: Theme.seal
                        font.pixelSize: Theme.fontBody }
                    PictureBox { width: parent.width; height: width * 0.45; source: modelData.icon || "" }
                    Text { width: parent.width; text: modelData.title; wrapMode: Text.Wrap
                        font.pixelSize: Theme.fontTitle; font.family: Theme.serif; color: Theme.ink }
                    TextBlock { body: modelData.text }
                    TextBlock { heading: App.t("ui.strategy.example_breakdown"); body: modelData.breakdown || ""; tint: Theme.accentSoft }
                    Text { width: parent.width; wrapMode: Text.Wrap; text: App.t("ui.situation.examples_disclaimer")
                        font.pixelSize: Theme.fontSmall; font.italic: true; color: Theme.muted }
                }
            }
        }
    }

    Rectangle {
        id: footer
        anchors.bottom: parent.bottom; width: parent.width; height: col.implicitHeight + 2 * Theme.gap
        color: Theme.paperDeep
        Column {
            id: col
            x: Theme.pad; y: Theme.gap; width: parent.width - 2 * Theme.pad; spacing: Theme.gap / 2
            PageIndicator { anchors.horizontalCenter: parent.horizontalCenter; count: page.pageCount
                currentIndex: swipe.currentIndex; visible: page.pageCount > 1 }
            // Не изучена: «Далее» до последнего примера, затем «Изучено».
            PaperButton { width: parent.width; primary: true
                visible: !page.studied && !page.lastPage
                text: App.t("ui.card.next"); onClicked: swipe.incrementCurrentIndex() }
            PaperButton { width: parent.width; primary: true
                visible: !page.studied && page.lastPage
                text: App.t("ui.card.mark_studied")
                onClicked: { App.setStudied(page.stratagemId, true); page.card = App.stratagemCard(page.stratagemId)
                    ApplicationWindow.window.showToast(App.t("ui.card.studied_done")) } }
            // Изучена: «Посмотреть примеры» вместо «Далее»; отметку можно снять.
            PaperButton { width: parent.width; primary: true
                visible: page.studied && swipe.currentIndex === 0 && page.pageCount > 1
                text: App.t("ui.card.view_examples"); onClicked: swipe.incrementCurrentIndex() }
            PaperButton { width: parent.width
                visible: page.studied && swipe.currentIndex > 0 && !page.lastPage
                text: App.t("ui.card.next"); onClicked: swipe.incrementCurrentIndex() }
            PaperButton { width: parent.width; danger: true
                visible: page.studied && page.lastPage
                text: App.t("ui.card.unmark_studied")
                onClicked: ApplicationWindow.window.confirm(App.t("ui.card.unmark_confirm"), function() {
                    App.setStudied(page.stratagemId, false); page.card = App.stratagemCard(page.stratagemId) }) }
        }
    }
}
