#include <KLocalizedContext>
#include <KLocalizedString>

#include <QQmlContext>
#include <QQmlEngine>
#include <QtQuickTest>

// i18n() in the components under test, as in the widget.
class Setup : public QObject
{
    Q_OBJECT

public Q_SLOTS:
    void qmlEngineAvailable(QQmlEngine *engine)
    {
        KLocalizedString::setApplicationDomain(TRANSLATION_DOMAIN);
        // Stand-ins for the plug-in types and the applet settings (tests/qml/stubs).
        engine->addImportPath(QStringLiteral(QUICK_TEST_SOURCE_DIR "/stubs"));
        engine->rootContext()->setContextObject(new KLocalizedContext(engine));
        // CI sets it: a test that needs kirigami-addons fails instead of skipping without it.
        engine->rootContext()->setContextProperty(QStringLiteral("kurrentRequireAddons"),
                                                  qgetenv("KURRENT_REQUIRE_KIRIGAMI_ADDONS") == "1");
    }
};

QUICK_TEST_MAIN_WITH_SETUP(kurrentqml, Setup)

#include "qmltest.moc"
