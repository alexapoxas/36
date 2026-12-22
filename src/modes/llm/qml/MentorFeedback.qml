// Разбор ответа в режимах 4 и 5: от бота на телефоне (0.2.0) или от сетевого ИИ-наставника (0.0.381).
import QtQuick
import P36

Column {
    id: box
    property bool waiting: false
    property var feedback: null
    // Готовый разбор помнит, кто его сделал: выбор в «Настройках» мог измениться.
    readonly property bool byBot: feedback ? !!feedback.bot : App.botSelected
    width: parent ? parent.width : 300
    visible: waiting || !!feedback

    BotFeedback { waiting: box.waiting && box.byBot; feedback: box.byBot ? box.feedback : null }
    CloudFeedback { waiting: box.waiting && !box.byBot; feedback: box.byBot ? null : box.feedback }
}
