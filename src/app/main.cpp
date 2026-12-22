// Точка входа приложения «Проект 36» (альфа).
// Сообщения для logcat / Application Output — с тегом [P36].
#include <QGuiApplication>
#include <QQmlApplicationEngine>
#include <QQmlComponent>
#include <QQmlContext>
#include <QDebug>
#include <QLibraryInfo>
#include <memory>

#include "appcontroller.h"
#include "localai.h"

namespace {

// Если основной интерфейс не загрузился, показываем экран с текстом ошибки вместо закрытия приложения.
const char* kFallbackQml = R"(
import QtQuick
import QtQuick.Window
Window {
    visible: true; width: 400; height: 800; color: "#F5EFE3"
    Flickable {
        anchors.fill: parent; anchors.margins: 16; contentHeight: t.implicitHeight
        Text { id: t; width: parent.width; wrapMode: Text.Wrap; color: "#A8412F"; text: p36Error }
    }
}
)";

} // namespace

int main(int argc, char* argv[]) {
    QGuiApplication app(argc, argv);
    QCoreApplication::setOrganizationName(QStringLiteral("Project36"));
    QCoreApplication::setApplicationName(QStringLiteral("Project36"));
    QCoreApplication::setApplicationVersion(QStringLiteral(P36_VERSION));

    LocalAi bot;
    if (!bot.startupError().isEmpty()) qWarning().noquote() << "[P36] bot:" << bot.startupError();
    AppController controller(&bot);
    if (!controller.startupError().isEmpty()) qWarning().noquote() << "[P36] config:" << controller.startupError();
    const QString dataLog = controller.dataLog();
    if (!dataLog.isEmpty()) qWarning().noquote() << "[P36] data:\n" << dataLog;

    QQmlApplicationEngine engine;
    QStringList qmlErrors;
    QObject::connect(&engine, &QQmlApplicationEngine::warnings, [&qmlErrors](const QList<QQmlError>& list) {
        for (const auto& e : list) {
            qWarning().noquote() << "[P36] qml:" << e.toString();
            qmlErrors << e.toString();
        }
    });
    engine.addImportPath(QStringLiteral("qrc:/qt/qml")); // модуль P36 лежит в ресурсах (нужно для Qt 6.4)
    if (qEnvironmentVariableIsSet("P36_SMOKE_TEST")) // как на Android: без папки сборки рядом с программой
        engine.setImportPathList({QStringLiteral("qrc:/qt/qml"), QLibraryInfo::path(QLibraryInfo::QmlImportsPath)});
    engine.rootContext()->setContextProperty(QStringLiteral("App"), &controller);
    engine.rootContext()->setContextProperty(QStringLiteral("Bot"), &bot);
    engine.load(QUrl(QStringLiteral("qrc:/qt/qml/P36/src/shell/qml/Main.qml")));

    if (engine.rootObjects().isEmpty()) {
        qWarning() << "[P36] Main.qml не загрузился, показываю экран ошибки";
        // Заголовок экрана — из lang (D-02). Lang загружается в AppController до QML; если файла или ключа
        // нет, Localizer возвращает сам ключ — тогда показываем имя приложения и ключ, без текста в коде.
        const QString titleKey = QStringLiteral("ui.error.ui_load_failed");
        QString title = controller.t(titleKey);
        if (title.isEmpty() || title == titleKey)
            title = QCoreApplication::applicationName() + QStringLiteral(": ") + titleKey;
        engine.rootContext()->setContextProperty(QStringLiteral("p36Error"),
            title + QStringLiteral("\n\n") + qmlErrors.join(QStringLiteral("\n\n")));
        engine.loadData(QByteArray(kFallbackQml));
        if (engine.rootObjects().isEmpty() || qEnvironmentVariableIsSet("P36_SMOKE_TEST")) return 1;
    }
    qInfo() << "[P36] запуск, версия" << P36_VERSION;
    // Проверка сборки (ctest p36_qml_smoke): интерфейс загрузился без ошибок — выход с кодом 0.
    if (qEnvironmentVariableIsSet("P36_SMOKE_TEST"))
        for (const char* page : {"SettingsScreen", "GameScreen", "FreeGamePage", "MentorFeedback", "PracticeTaskPage", "AnalystPage"}) {
            QQmlComponent c(&engine);
            c.setData("import P36\n" + QByteArray(page) + " {}", QUrl(QStringLiteral("qrc:/smoke.qml")));
            const std::unique_ptr<QObject> item(c.create());
            if (!item) qmlErrors << c.errorString();
        }
    if (qEnvironmentVariableIsSet("P36_SMOKE_TEST")) return qmlErrors.isEmpty() && dataLog.isEmpty() && bot.startupError().isEmpty() ? 0 : 1;
    return app.exec();
}
