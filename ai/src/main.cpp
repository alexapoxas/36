// Точка входа: основное приложение «Проект 36» плюс локальный ИИ (LocalAi). Интерфейс и логика режимов — из ../src.
#include <QDebug>
#include <QGuiApplication>
#include <QLibraryInfo>
#include <QQmlApplicationEngine>
#include <QQmlComponent>
#include <QQmlContext>
#include <QSettings>

#include <memory>

#include "appcontroller.h"
#include "localai.h"

int main(int argc, char* argv[]) {
    QGuiApplication app(argc, argv);
    QCoreApplication::setOrganizationName(QStringLiteral("Project36"));
    QCoreApplication::setApplicationName(QStringLiteral("Project36AI")); // свои настройки и прогресс
    QCoreApplication::setApplicationVersion(QStringLiteral(P36_VERSION));

    LocalAi local;
    {
        // Основное приложение считает наставника подключённым, когда заполнен «ключ»; здесь это признак
        // «модель на месте». Поставщик «custom» с адресом local:// задан в конфиге, в сеть ничего не уходит.
        QSettings st;
        st.setValue(QStringLiteral("ai/provider"), QStringLiteral("custom"));
        if (local.available()) st.setValue(QStringLiteral("ai/custom/key"), QStringLiteral("local"));
        else st.remove(QStringLiteral("ai/custom/key"));
    }
    AppController controller;
    QStringList problems;
    if (!local.startupError().isEmpty()) problems << local.startupError();
    if (!controller.startupError().isEmpty()) problems << controller.startupError();
    if (!controller.dataLog().isEmpty()) problems << controller.dataLog();

    QQmlApplicationEngine engine;
    QObject::connect(&engine, &QQmlApplicationEngine::warnings, [&problems](const QList<QQmlError>& list) {
        for (const auto& e : list) {
            qWarning().noquote() << "[P36] qml:" << e.toString();
            problems << e.toString();
        }
    });
    engine.addImportPath(QStringLiteral("qrc:/qt/qml"));
    const bool smoke = qEnvironmentVariableIsSet("P36_SMOKE_TEST");
    if (smoke) engine.setImportPathList({QStringLiteral("qrc:/qt/qml"), QLibraryInfo::path(QLibraryInfo::QmlImportsPath)});
    engine.rootContext()->setContextProperty(QStringLiteral("App"), &controller);
    engine.rootContext()->setContextProperty(QStringLiteral("LocalAi"), &local);
    engine.load(QUrl(QStringLiteral("qrc:/qt/qml/P36/src/shell/qml/Main.qml")));
    for (const auto& p : problems) qWarning().noquote() << "[P36]" << p;
    if (engine.rootObjects().isEmpty()) return 1;
    if (smoke) { // проверка сборки: экраны, которых нет в основном приложении, тоже открываются
        for (const char* page : {"SettingsScreen", "GameScreen", "FreeGamePage", "MentorFeedback", "PracticeTaskPage", "AnalystPage"}) {
            QQmlComponent c(&engine);
            c.setData("import P36\n" + QByteArray(page) + " {}", QUrl(QStringLiteral("qrc:/smoke.qml")));
            std::unique_ptr<QObject> item(c.create());
            if (!item) problems << c.errorString();
        }
        for (const auto& p : problems) qWarning().noquote() << "[P36]" << p;
        return problems.isEmpty() ? 0 : 1;
    }
    qInfo() << "[P36] запуск, версия" << P36_VERSION << "модель:" << local.available();
    return app.exec();
}
