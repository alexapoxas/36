// Точка входа приложения «Проект 36» (альфа 0.0.1).
#include <QGuiApplication>
#include <QQmlApplicationEngine>
#include <QQmlContext>
#include <QQuickStyle>

#include "appcontroller.h"

int main(int argc, char* argv[]) {
    QGuiApplication app(argc, argv);
    QCoreApplication::setOrganizationName(QStringLiteral("Project36"));
    QCoreApplication::setApplicationName(QStringLiteral("Project36"));
    QCoreApplication::setApplicationVersion(QStringLiteral(P36_VERSION));
    QQuickStyle::setStyle(QStringLiteral("Basic")); // свой акварельный стиль поверх Basic, одинаково на всех платформах

    AppController controller;
    QQmlApplicationEngine engine;
    engine.rootContext()->setContextProperty(QStringLiteral("App"), &controller);
    QObject::connect(&engine, &QQmlApplicationEngine::objectCreated, &app,
                     [](QObject* obj, const QUrl&) { if (!obj) QCoreApplication::exit(-1); },
                     Qt::QueuedConnection);
    engine.load(QUrl(QStringLiteral("qrc:/P36/src/shell/qml/Main.qml")));
    return app.exec();
}
