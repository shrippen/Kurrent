#include <KLocalizedString>
#include <KPluginFactory>
#include <KPluginMetaData>
#include <KRunner/AbstractRunner>
#include <KRunner/RunnerSyntax>

#include <QFile>
#include <QTest>

#include <clocale>

/*
 * The KRunner plugin as built speaks the user's language. KRunner's process has its own
 * application domain, so without TRANSLATION_DOMAIN every text stays English.
 */
// Skip, or fail where the CI promises a catalog and a real locale (KURRENT_REQUIRE_TRANSLATION).
#define SKIP_OR_FAIL(why) \
    if (qEnvironmentVariableIsSet("KURRENT_REQUIRE_TRANSLATION")) { \
        QFAIL(why); \
    } \
    QSKIP(why)

class KrunnerI18nTest : public QObject
{
    Q_OBJECT

private Q_SLOTS:
    void syntaxesAreTranslated();
};

void KrunnerI18nTest::syntaxesAreTranslated()
{
    if (!QFile::exists(QStringLiteral(KURRENT_TEST_LOCALE_DIR "/de/LC_MESSAGES/" KURRENT_TEST_DOMAIN ".mo"))) {
        SKIP_OR_FAIL("German catalog not built (msgfmt missing)");
    }
    // glibc's gettext ignores LANGUAGE while LC_MESSAGES is C or POSIX; any real locale will do.
    if (!setlocale(LC_MESSAGES, "de_DE.UTF-8") && !setlocale(LC_MESSAGES, "en_US.UTF-8")) {
        SKIP_OR_FAIL("Only the C locale is installed; gettext cannot translate here");
    }
    KLocalizedString::addDomainLocaleDir(KURRENT_TEST_DOMAIN, QStringLiteral(KURRENT_TEST_LOCALE_DIR));
    KLocalizedString::setLanguages({QStringLiteral("de")});

    const auto runner = KPluginFactory::instantiatePlugin<KRunner::AbstractRunner>(KPluginMetaData(QStringLiteral(KURRENT_RUNNER_FILE)));
    QVERIFY2(runner, qPrintable(runner.errorText));

    QStringList descriptions;
    const QList<KRunner::RunnerSyntax> syntaxes = runner.plugin->syntaxes();
    for (const KRunner::RunnerSyntax &syntax : syntaxes) {
        descriptions.append(syntax.description());
    }
    QCOMPARE(descriptions.value(0), QStringLiteral("Kurrent öffnen"));
    QCOMPARE(descriptions.value(1), QStringLiteral("Aufgaben in Kurrent anlegen oder suchen"));
}

QTEST_GUILESS_MAIN(KrunnerI18nTest)
#include "krunner_i18n_test.moc"
