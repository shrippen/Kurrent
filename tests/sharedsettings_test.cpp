#include "sharedsettings.h"

#include <KConfig>
#include <KConfigGroup>

#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QQmlPropertyMap>
#include <QStandardPaths>
#include <QTemporaryDir>
#include <QXmlStreamReader>
#include <QtTest>

// Plasmoid.configuration in short (KConfigPropertyMap): what C++ inserts lives in memory until
// writeConfig(); a reload brings back what is on disk.
class WidgetConfig : public QQmlPropertyMap
{
    Q_OBJECT

public:
    explicit WidgetConfig(const QVariantHash &onDisk)
        : QQmlPropertyMap(this, nullptr)
        , m_onDisk(onDisk)
    {
        reload();
    }

    Q_INVOKABLE void writeConfig()
    {
        for (const QString &key : keys()) {
            m_onDisk.insert(key, value(key));
        }
    }

    void reload()
    {
        insert(m_onDisk);
    }

private:
    QVariantHash m_onDisk;
};

class SharedSettingsTest : public QObject
{
    Q_OBJECT

private Q_SLOTS:
    void initTestCase();
    void copiesBetweenMapsAndPersists();
    void seedOnlyWhenEmpty();
    void copyFromIgnoredWhileApplying();
    void migratesLegacyConfigFile();
    void migratesOldIdConfigDir();
    void persistsNewPlannerKeys();
    void persistsKcmCatalogAndReset();
    void persistsReminderSearchAndColors();
    void persistsSortModeKeys();
    void persistsViewModeAndSmartViews();
    void sharesUpdateCheckKeys();
    void survivesConfigReload();
    void seedsMissingKeysOnly();
    void storesTypedKnownKeys();
    void defaultsMatchMainXml();
    void digestDayFromDisk();

private:
    QTemporaryDir m_dir;
};

void SharedSettingsTest::initTestCase()
{
    QVERIFY(m_dir.isValid());
    QStandardPaths::setTestModeEnabled(true);
}

void SharedSettingsTest::copiesBetweenMapsAndPersists()
{
    const QString fileName = m_dir.filePath(QStringLiteral("kurrent-shared-a"));
    SharedSettings store(fileName);
    QVERIFY(store.isEmpty());

    QQmlPropertyMap source;
    source.insert(QStringLiteral("defaultView"), QStringLiteral("today"));
    source.insert(QStringLiteral("showCompleted"), true);
    source.insert(QStringLiteral("blurBackground"), false);
    source.insert(QStringLiteral("enabledCollections"), QStringLiteral("1,2"));
    source.insert(QStringLiteral("hiddenProjects"), QStringLiteral("3"));
    source.insert(QStringLiteral("hiddenLabels"), QStringLiteral("work"));
    source.insert(QStringLiteral("sidebarRowSize"), QStringLiteral("compact"));
    source.insert(QStringLiteral("newTaskProjectMode"), QStringLiteral("first"));
    source.insert(QStringLiteral("newTaskDefaultCollectionId"), QStringLiteral("9"));

    store.copyFrom(&source);

    SharedSettings other(fileName);
    QQmlPropertyMap target;
    other.applyTo(&target);

    QCOMPARE(target.value(QStringLiteral("defaultView")).toString(), QStringLiteral("today"));
    QCOMPARE(target.value(QStringLiteral("showCompleted")).toBool(), true);
    QCOMPARE(target.value(QStringLiteral("blurBackground")).toBool(), false);
    QCOMPARE(target.value(QStringLiteral("enabledCollections")).toString(), QStringLiteral("1,2"));
    QCOMPARE(target.value(QStringLiteral("sidebarRowSize")).toString(), QStringLiteral("compact"));
    QCOMPARE(target.value(QStringLiteral("newTaskProjectMode")).toString(), QStringLiteral("first"));
}

void SharedSettingsTest::seedOnlyWhenEmpty()
{
    const QString fileName = m_dir.filePath(QStringLiteral("kurrent-shared-b"));
    SharedSettings store(fileName);

    QQmlPropertyMap first;
    first.insert(QStringLiteral("defaultView"), QStringLiteral("scheduled"));
    first.insert(QStringLiteral("blurBackground"), false);
    store.seedFromIfEmpty(&first);
    QCOMPARE(store.values().value(QStringLiteral("defaultView")).toString(), QStringLiteral("scheduled"));

    QQmlPropertyMap second;
    second.insert(QStringLiteral("defaultView"), QStringLiteral("inbox"));
    store.seedFromIfEmpty(&second);
    QCOMPARE(store.values().value(QStringLiteral("defaultView")).toString(), QStringLiteral("scheduled"));
}

void SharedSettingsTest::copyFromIgnoredWhileApplying()
{
    const QString fileName = m_dir.filePath(QStringLiteral("kurrent-shared-c"));
    SharedSettings store(fileName);

    QQmlPropertyMap source;
    source.insert(QStringLiteral("defaultView"), QStringLiteral("anytime"));
    store.copyFrom(&source);

    QQmlPropertyMap target;
    target.insert(QStringLiteral("defaultView"), QStringLiteral("inbox"));
    int changes = 0;
    connect(&store, &SharedSettings::changed, this, [&]() {
        ++changes;
        store.copyFrom(&target);
    });
    store.applyTo(&target);
    QCOMPARE(changes, 0);
    QCOMPARE(store.values().value(QStringLiteral("defaultView")).toString(), QStringLiteral("anytime"));
}

void SharedSettingsTest::migratesLegacyConfigFile()
{
    const QString configHome = QStandardPaths::writableLocation(QStandardPaths::GenericConfigLocation);
    QVERIFY(QDir().mkpath(configHome));
    const QString legacyPath = configHome + QStringLiteral("/plasma_com.github.shrippen.kurrentrc");
    const QString newPath = configHome + QStringLiteral("/io.github.shrippen.Kurrent/kurrentrc");
    QFile::remove(legacyPath);
    QFile::remove(newPath);
    QFile::remove(configHome + QStringLiteral("/com.github.shrippen.kurrent/kurrentrc"));

    QFile legacy(legacyPath);
    QVERIFY(legacy.open(QIODevice::WriteOnly | QIODevice::Truncate));
    legacy.write("[General]\ndefaultView=today\nnewTaskProjectMode=first\n");
    legacy.close();

    SharedSettings store;
    QCOMPARE(store.values().value(QStringLiteral("defaultView")).toString(), QStringLiteral("today"));
    QCOMPARE(store.values().value(QStringLiteral("newTaskProjectMode")).toString(), QStringLiteral("first"));
    QVERIFY(QFile::exists(newPath));
    QVERIFY(!QFile::exists(legacyPath));
}

void SharedSettingsTest::migratesOldIdConfigDir()
{
    // Before the id move the file lived under the old com.github id (0.7.0 and earlier).
    const QString configHome = QStandardPaths::writableLocation(QStandardPaths::GenericConfigLocation);
    const QString oldPath = configHome + QStringLiteral("/com.github.shrippen.kurrent/kurrentrc");
    const QString newPath = configHome + QStringLiteral("/io.github.shrippen.Kurrent/kurrentrc");
    QVERIFY(QDir().mkpath(QFileInfo(oldPath).absolutePath()));
    QFile::remove(oldPath);
    QFile::remove(newPath);

    QFile old(oldPath);
    QVERIFY(old.open(QIODevice::WriteOnly | QIODevice::Truncate));
    old.write("[General]\ndefaultView=upcoming\n");
    old.close();

    SharedSettings store;
    QCOMPARE(store.values().value(QStringLiteral("defaultView")).toString(), QStringLiteral("upcoming"));
    QVERIFY(QFile::exists(newPath));
    QVERIFY(!QFile::exists(oldPath));
}

void SharedSettingsTest::persistsNewPlannerKeys()
{
    const QString fileName = m_dir.filePath(QStringLiteral("kurrent-shared-d"));
    SharedSettings store(fileName);

    QQmlPropertyMap source;
    source.insert(QStringLiteral("catchUpEnabled"), false);
    source.insert(QStringLiteral("catchUpDays"), 7);
    source.insert(QStringLiteral("morningHour"), 8);
    source.insert(QStringLiteral("afternoonHour"), 13);
    source.insert(QStringLiteral("eveningHour"), 19);
    source.insert(QStringLiteral("showJoinButton"), false);
    store.copyFrom(&source);

    SharedSettings other(fileName);
    QQmlPropertyMap target;
    other.applyTo(&target);

    QCOMPARE(target.value(QStringLiteral("catchUpEnabled")).toBool(), false);
    QCOMPARE(target.value(QStringLiteral("catchUpDays")).toInt(), 7);
    QCOMPARE(target.value(QStringLiteral("morningHour")).toInt(), 8);
    QCOMPARE(target.value(QStringLiteral("afternoonHour")).toInt(), 13);
    QCOMPARE(target.value(QStringLiteral("eveningHour")).toInt(), 19);
    QCOMPARE(target.value(QStringLiteral("showJoinButton")).toBool(), false);
    QVERIFY(store.keys().contains(QStringLiteral("catchUpDays")));
}

void SharedSettingsTest::persistsSortModeKeys()
{
    const QString fileName = m_dir.filePath(QStringLiteral("kurrent-shared-sort"));
    SharedSettings store(fileName);

    QQmlPropertyMap source;
    source.insert(QStringLiteral("sortMode"), QStringLiteral("due,priority"));
    source.insert(QStringLiteral("sortScope"), QStringLiteral("global"));
    source.insert(QStringLiteral("sortModeByView"), QStringLiteral("{\"today\":\"title\"}"));
    store.copyFrom(&source);

    SharedSettings other(fileName);
    QQmlPropertyMap target;
    other.applyTo(&target);

    QCOMPARE(target.value(QStringLiteral("sortMode")).toString(), QStringLiteral("due,priority"));
    QCOMPARE(target.value(QStringLiteral("sortScope")).toString(), QStringLiteral("global"));
    QCOMPARE(target.value(QStringLiteral("sortModeByView")).toString(), QStringLiteral("{\"today\":\"title\"}"));
    QVERIFY(store.keys().contains(QStringLiteral("sortMode")));
    QVERIFY(store.keys().contains(QStringLiteral("sortScope")));
    QVERIFY(store.keys().contains(QStringLiteral("sortModeByView")));
}

void SharedSettingsTest::persistsKcmCatalogAndReset()
{
    const QString fileName = m_dir.filePath(QStringLiteral("kurrent-shared-e"));
    SharedSettings store(fileName);

    QCOMPARE(store.defaults().value(QStringLiteral("sidebarWidthUnits")).toInt(), 10);
    QCOMPARE(store.defaults().value(QStringLiteral("overlayDimStep")).toInt(), 1);
    QCOMPARE(store.defaults().value(QStringLiteral("clickAction")).toString(), QStringLiteral("inline"));
    QVERIFY(store.keys().contains(QStringLiteral("rememberLastView")));
    QVERIFY(store.keys().contains(QStringLiteral("panelBadge")));
    QVERIFY(store.keys().contains(QStringLiteral("verboseJournalLogging")));
    QVERIFY(store.keys().contains(QStringLiteral("infoJournalLogging")));
    QVERIFY(!store.keys().contains(QString()));

    QQmlPropertyMap source;
    source.insert(QStringLiteral("rememberLastView"), true);
    source.insert(QStringLiteral("lastView"), QStringLiteral("today"));
    source.insert(QStringLiteral("density"), QStringLiteral("compact"));
    source.insert(QStringLiteral("sidebarWidthUnits"), 14);
    source.insert(QStringLiteral("overlayDimStep"), 2);
    source.insert(QStringLiteral("reducedMotion"), true);
    source.insert(QStringLiteral("showEmptyProjects"), true);
    source.insert(QStringLiteral("showSidebarCounts"), false);
    source.insert(QStringLiteral("showDateChip"), false);
    source.insert(QStringLiteral("showLabelChips"), false);
    source.insert(QStringLiteral("showPriorityChip"), false);
        source.insert(QStringLiteral("showRecurringIcon"), false);
        source.insert(QStringLiteral("showProgressChip"), false);
        source.insert(QStringLiteral("showStatusChip"), false);
        source.insert(QStringLiteral("showSecrecyChip"), false);
        source.insert(QStringLiteral("showLocationChip"), false);
    source.insert(QStringLiteral("defaultDueMode"), QStringLiteral("tomorrow"));
    source.insert(QStringLiteral("confirmDelete"), true);
    source.insert(QStringLiteral("clickAction"), QStringLiteral("full"));
    source.insert(QStringLiteral("panelBadge"), QStringLiteral("overdue"));
    source.insert(QStringLiteral("verboseJournalLogging"), true);
    source.insert(QStringLiteral("infoJournalLogging"), false);
    store.copyFrom(&source);

    SharedSettings other(fileName);
    QQmlPropertyMap target;
    other.applyTo(&target);
    QCOMPARE(target.value(QStringLiteral("density")).toString(), QStringLiteral("compact"));
    QCOMPARE(target.value(QStringLiteral("sidebarWidthUnits")).toInt(), 14);
    QCOMPARE(target.value(QStringLiteral("panelBadge")).toString(), QStringLiteral("overdue"));
    QCOMPARE(target.value(QStringLiteral("confirmDelete")).toBool(), true);
    QCOMPARE(target.value(QStringLiteral("verboseJournalLogging")).toBool(), true);
    QCOMPARE(target.value(QStringLiteral("infoJournalLogging")).toBool(), false);

    store.resetKeys({QStringLiteral("density"), QStringLiteral("confirmDelete")});
    QCOMPARE(store.values().value(QStringLiteral("density")).toString(), QStringLiteral("auto"));
    QCOMPARE(store.values().value(QStringLiteral("confirmDelete")).toBool(), false);
    QCOMPARE(store.values().value(QStringLiteral("sidebarWidthUnits")).toInt(), 14);

    store.resetToDefaults();
    QCOMPARE(store.values().value(QStringLiteral("sidebarWidthUnits")).toInt(), 10);
    QCOMPARE(store.values().value(QStringLiteral("lastView")).toString(), QStringLiteral("inbox"));
}

void SharedSettingsTest::persistsReminderSearchAndColors()
{
    const QString fileName = m_dir.filePath(QStringLiteral("kurrent-shared-f"));
    SharedSettings store(fileName);
    QQmlPropertyMap source;
    source.insert(QStringLiteral("searchTitleOnly"), true);
    source.insert(QStringLiteral("completeChildren"), true);
    source.insert(QStringLiteral("notificationsEnabled"), false);
    source.insert(QStringLiteral("defaultReminderMinutes"), 15);
    source.insert(QStringLiteral("projectColors"), QStringLiteral("{\"11\":\"#cc3333\"}"));
    source.insert(QStringLiteral("labelColors"), QStringLiteral("{\"home\":\"#3366cc\"}"));
    source.insert(QStringLiteral("descriptionPreviewLines"), 2);
    source.insert(QStringLiteral("hiddenViews"), QStringLiteral("anytime||unlabeled"));
    source.insert(QStringLiteral("quietHoursEnabled"), true);
    store.copyFrom(&source);

    SharedSettings other(fileName);
    QQmlPropertyMap target;
    other.applyTo(&target);
    QCOMPARE(target.value(QStringLiteral("searchTitleOnly")).toBool(), true);
    QCOMPARE(target.value(QStringLiteral("completeChildren")).toBool(), true);
    QCOMPARE(target.value(QStringLiteral("defaultReminderMinutes")).toInt(), 15);
    QCOMPARE(target.value(QStringLiteral("descriptionPreviewLines")).toInt(), 2);
    QCOMPARE(target.value(QStringLiteral("hiddenViews")).toString(), QStringLiteral("anytime||unlabeled"));
    QCOMPARE(target.value(QStringLiteral("quietHoursEnabled")).toBool(), true);
    QVERIFY(store.keys().contains(QStringLiteral("projectColors")));
    QVERIFY(store.keys().contains(QStringLiteral("notificationsEnabled")));
}

void SharedSettingsTest::persistsViewModeAndSmartViews()
{
    const QString fileName = m_dir.filePath(QStringLiteral("kurrent-shared-g"));
    SharedSettings store(fileName);
    QQmlPropertyMap source;
    source.insert(QStringLiteral("mainPaneMode"), QStringLiteral("kanban"));
    source.insert(QStringLiteral("smartViews"), QStringLiteral("[{\"id\":\"x\",\"name\":\"X\"}]"));
    source.insert(QStringLiteral("kanbanColumnSource"), QStringLiteral("due"));
    source.insert(QStringLiteral("multiSelectEnabled"), true);
    store.copyFrom(&source);

    SharedSettings other(fileName);
    QQmlPropertyMap target;
    other.applyTo(&target);
    QCOMPARE(target.value(QStringLiteral("mainPaneMode")).toString(), QStringLiteral("kanban"));
    QCOMPARE(target.value(QStringLiteral("kanbanColumnSource")).toString(), QStringLiteral("due"));
    QCOMPARE(target.value(QStringLiteral("multiSelectEnabled")).toBool(), true);
    QVERIFY(target.value(QStringLiteral("smartViews")).toString().contains(QStringLiteral("x")));
}

// The switch is a setting, the last answer is not: a reset or "Apply" leaves it alone.
void SharedSettingsTest::sharesUpdateCheckKeys()
{
    const QString fileName = m_dir.filePath(QStringLiteral("kurrent-shared-update"));
    SharedSettings store(fileName);
    QCOMPARE(store.defaults().value(QStringLiteral("updateCheck")).toBool(), true);

    QQmlPropertyMap desktop;
    desktop.insert(QStringLiteral("updateCheck"), false);
    store.copyFrom(&desktop);
    store.setUpdateMemory(QStringLiteral("{\"at\":1}"));

    QQmlPropertyMap panel;
    SharedSettings(fileName).applyTo(&panel);
    QCOMPARE(panel.value(QStringLiteral("updateCheck")).toBool(), false);
    QVERIFY(!store.keys().contains(QStringLiteral("updateMemory")));
    store.resetToDefaults();
    QCOMPARE(SharedSettings(fileName).updateMemory(), QStringLiteral("{\"at\":1}"));
}

// Switched off in one widget, a second widget must not switch it on again when Plasma reloads
// its configuration.
void SharedSettingsTest::survivesConfigReload()
{
    SharedSettings store(m_dir.filePath(QStringLiteral("kurrent-shared-reload")));
    store.store(QStringLiteral("updateCheck"), false);
    store.store(QStringLiteral("catchUpDays"), 3);

    WidgetConfig widget({{QStringLiteral("updateCheck"), true}, {QStringLiteral("catchUpDays"), 14}});
    store.applyTo(&widget);
    widget.reload();
    store.copyFrom(&widget);

    QCOMPARE(store.values().value(QStringLiteral("updateCheck")).toBool(), false);
    QCOMPARE(store.values().value(QStringLiteral("catchUpDays")).toInt(), 3);
}

void SharedSettingsTest::seedsMissingKeysOnly()
{
    const QString fileName = m_dir.filePath(QStringLiteral("kurrent-shared-missing"));
    SharedSettings store(fileName);
    store.store(QStringLiteral("sortMode"), QStringLiteral("title"));

    // Plan keys lived only in the widget config before: they are adopted, stored keys win.
    QQmlPropertyMap config;
    config.insert(QStringLiteral("sortMode"), QStringLiteral("due"));
    config.insert(QStringLiteral("planHorizon"), 12);
    config.insert(QStringLiteral("planShowUndated"), false);
    store.seedMissingFrom(&config);

    SharedSettings other(fileName);
    QCOMPARE(other.values().value(QStringLiteral("sortMode")).toString(), QStringLiteral("title"));
    QCOMPARE(other.values().value(QStringLiteral("planHorizon")).toInt(), 12);
    QCOMPARE(other.values().value(QStringLiteral("planShowUndated")).toBool(), false);
    QCOMPARE(other.values().value(QStringLiteral("planTimeBucket")).toString(), QStringLiteral("week"));
}

void SharedSettingsTest::storesTypedKnownKeys()
{
    const QString fileName = m_dir.filePath(QStringLiteral("kurrent-shared-store"));
    SharedSettings store(fileName);
    QSignalSpy changed(&store, &SharedSettings::changed);

    store.store(QStringLiteral("planHorizon"), QStringLiteral("4"));
    store.store(QStringLiteral("planHorizon"), 4);
    store.store(QStringLiteral("noSuchKey"), 1);

    QCOMPARE(changed.count(), 1);
    QCOMPARE(store.values().value(QStringLiteral("planHorizon")).userType(), QMetaType::Int);
    QCOMPARE(SharedSettings(fileName).values().value(QStringLiteral("planHorizon")).toInt(), 4);
}

// main.xml is the source of every default; SharedSettings only mirrors it for the terminal program.
void SharedSettingsTest::defaultsMatchMainXml()
{
    QFile file(QStringLiteral(KURRENT_MAIN_XML));
    QVERIFY(file.open(QIODevice::ReadOnly));

    QMap<QString, QString> xmlDefaults;
    QXmlStreamReader xml(&file);
    QString name;
    while (!xml.atEnd()) {
        xml.readNext();
        if (xml.isStartElement() && xml.name() == QLatin1String("entry")) {
            name = xml.attributes().value(QLatin1String("name")).toString();
        } else if (xml.isStartElement() && xml.name() == QLatin1String("default")) {
            xmlDefaults.insert(name, xml.readElementText());
        }
    }
    QVERIFY(!xml.hasError());
    QVERIFY(!xmlDefaults.isEmpty());

    const QVariantMap known = SharedSettings(m_dir.filePath(QStringLiteral("kurrent-shared-xml"))).defaults();
    QVERIFY(!known.isEmpty());
    for (auto it = known.cbegin(); it != known.cend(); ++it) {
        // Calibration cache the controller writes; not a setting, so main.xml has no entry.
        if (it.key() == QLatin1String("rebuildPerfProfile")) {
            continue;
        }
        QVERIFY2(xmlDefaults.contains(it.key()), qPrintable(it.key() + QStringLiteral(" is not in main.xml")));
        const QString expected = xmlDefaults.value(it.key());
        const QVariant value = it.value();
        // A Bool is written "true"/"false" in main.xml, every other type as its text.
        const QString actual = value.typeId() == QMetaType::Bool ? (value.toBool() ? QStringLiteral("true") : QStringLiteral("false"))
                                                                 : value.toString();
        QVERIFY2(actual == expected,
                 qPrintable(QStringLiteral("%1: SharedSettings '%2', main.xml '%3'").arg(it.key(), actual, expected)));
    }
}

// Another process writes the day: read it from disk, and no settings reset touches it.
void SharedSettingsTest::digestDayFromDisk()
{
    const QString fileName = m_dir.filePath(QStringLiteral("kurrent-shared-digest"));
    SharedSettings store(fileName);
    QVERIFY(!store.digestDay().isValid());

    KConfig other(fileName, KConfig::SimpleConfig);
    other.group(QStringLiteral("State")).writeEntry("digestLastDay", QStringLiteral("2026-12-22"));
    other.sync();
    QCOMPARE(store.digestDay(), QDate(2026, 12, 22));

    store.resetToDefaults();
    QCOMPARE(store.digestDay(), QDate(2026, 12, 22));

    store.setDigestDay(QDate(2026, 12, 23));
    other.reparseConfiguration();
    QCOMPARE(other.group(QStringLiteral("State")).readEntry("digestLastDay", QString()), QStringLiteral("2026-12-23"));
}

QTEST_MAIN(SharedSettingsTest)
#include "sharedsettings_test.moc"
