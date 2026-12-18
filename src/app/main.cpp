// Точка входа приложения «Проект 36» (альфа).
// Сообщения для logcat / Application Output — с тегом [P36].
#include <QGuiApplication>
#include <QQmlApplicationEngine>
#include <QQmlContext>
#include <QDebug>
#include <QLibraryInfo>

#include "appcontroller.h"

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

    AppController controller;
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
    engine.load(QUrl(QStringLiteral("qrc:/qt/qml/P36/src/shell/qml/Main.qml")));

    if (engine.rootObjects().isEmpty()) {
        qWarning() << "[P36] Main.qml не загрузился, показываю экран ошибки";
        engine.rootContext()->setContextProperty(QStringLiteral("p36Error"),
            QStringLiteral("Project36: ошибка загрузки интерфейса\n\n") + qmlErrors.join(QStringLiteral("\n\n")));
        engine.loadData(QByteArray(kFallbackQml));
        if (engine.rootObjects().isEmpty() || qEnvironmentVariableIsSet("P36_SMOKE_TEST")) return 1;
    }
    qInfo() << "[P36] запуск, версия" << P36_VERSION;
    // Проверка сборки (ctest p36_qml_smoke): интерфейс загрузился без ошибок — выход с кодом 0.
    if (qEnvironmentVariableIsSet("P36_SMOKE_TEST")) return qmlErrors.isEmpty() && dataLog.isEmpty() ? 0 : 1;
    return app.exec();
}
