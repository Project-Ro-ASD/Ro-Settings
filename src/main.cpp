#include <QGuiApplication>
#include <QQmlApplicationEngine>
#include <QQmlContext>

#include "settingsbridge.h"

int main(int argc, char *argv[])
{
    QGuiApplication app(argc, argv);
    app.setOrganizationName(QStringLiteral("Ro-ASD"));
    app.setApplicationName(QStringLiteral("Ro Tez Ayarlar"));

    SettingsBridge settingsBridge;

    QQmlApplicationEngine engine;
    engine.rootContext()->setContextProperty(QStringLiteral("settingsBridge"), &settingsBridge);
    engine.loadFromModule(QStringLiteral("RoSettings"), QStringLiteral("Main"));

    if (engine.rootObjects().isEmpty()) {
        return -1;
    }

    return app.exec();
}
