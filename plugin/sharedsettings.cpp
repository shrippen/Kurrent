#include "sharedsettings.h"

#include <KConfig>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QQmlEngine>
#include <QQmlPropertyMap>
#include <QStandardPaths>

namespace
{
constexpr const char *kGroupName = "General";
// What the programs remember, apart from the settings.
constexpr const char *kStateGroupName = "State";
constexpr const char *kDigestDayKey = "digestLastDay";
constexpr const char *kUpdateMemoryKey = "updateMemory";
constexpr const char *kDefaultFileName = "io.github.shrippen.Kurrent/kurrentrc";
// Earlier homes of the file, newest first: the com.github id (up to 0.7.0), then plasma_*rc.
constexpr const char *kLegacyFileNames[] = {
    "com.github.shrippen.kurrent/kurrentrc",
    "plasma_com.github.shrippen.kurrentrc",
};
}

// A table, not code: outside specs() so it does not count against the function limit.
const SharedSettings::KeySpec SharedSettings::kSpecs[] = {
    {"defaultView", ValueType::String, QStringLiteral("inbox")},
    {"showCompleted", ValueType::Bool, false},
    {"blurBackground", ValueType::Bool, true},
    {"enabledCollections", ValueType::String, QString()},
    {"hiddenProjects", ValueType::String, QString()},
    {"hiddenLabels", ValueType::String, QString()},
    {"sidebarRowSize", ValueType::String, QStringLiteral("auto")},
    {"newTaskProjectMode", ValueType::String, QStringLiteral("ask")},
    {"newTaskDefaultCollectionId", ValueType::String, QString()},
    {"catchUpEnabled", ValueType::Bool, true},
    {"catchUpDays", ValueType::Int, 14},
    {"morningHour", ValueType::Int, 6},
    {"afternoonHour", ValueType::Int, 12},
    {"eveningHour", ValueType::Int, 18},
    {"showJoinButton", ValueType::Bool, true},
    {"rememberLastView", ValueType::Bool, false},
    {"lastView", ValueType::String, QStringLiteral("inbox")},
    {"density", ValueType::String, QStringLiteral("auto")},
    {"sidebarWidthUnits", ValueType::Int, 10},
    {"overlayDimStep", ValueType::Int, 1},
    {"reducedMotion", ValueType::Bool, false},
    {"uiStyle", ValueType::String, QStringLiteral("plasma")},
    {"accentProjectColors", ValueType::Bool, true},
    {"accentPriorityColors", ValueType::Bool, true},
    {"showOverdueBanner", ValueType::Bool, true},
    {"showViewTiles", ValueType::Bool, true},
    {"showInspector", ValueType::Bool, true},
    {"scrollSpeed", ValueType::Int, 50},
    {"showEmptyProjects", ValueType::Bool, false},
    {"showSidebarCounts", ValueType::Bool, true},
    {"countsExcludeCollapsed", ValueType::Bool, false},
    {"showDateChip", ValueType::Bool, true},
    {"showLabelChips", ValueType::Bool, true},
    {"showPriorityChip", ValueType::Bool, true},
    {"showRecurringIcon", ValueType::Bool, true},
    {"showProgressChip", ValueType::Bool, true},
    {"showStatusChip", ValueType::Bool, true},
    {"showSecrecyChip", ValueType::Bool, true},
    {"showLocationChip", ValueType::Bool, true},
    {"defaultDueMode", ValueType::String, QStringLiteral("none")},
    {"confirmDelete", ValueType::Bool, false},
    {"layout", ValueType::String, QStringLiteral("classic")},
    {"clickAction", ValueType::String, QStringLiteral("inline")},
    {"sortMode", ValueType::String, QString()},
    {"sortScope", ValueType::String, QStringLiteral("global")},
    {"sortModeByView", ValueType::String, QStringLiteral("{}")},
    {"listGroupMode", ValueType::String, QString()},
    {"panelBadge", ValueType::String, QStringLiteral("open")},
    {"panelBadgeStyle", ValueType::String, QStringLiteral("number")},
    {"panelBadgeOverdueColor", ValueType::String, QStringLiteral("highlight")},
    {"panelTooltip", ValueType::String, QStringLiteral("open")},
    {"searchTitleOnly", ValueType::Bool, false},
    {"completeChildren", ValueType::Bool, false},
    {"notificationsEnabled", ValueType::Bool, true},
    {"defaultReminderMinutes", ValueType::Int, -1},
    {"projectColors", ValueType::String, QString()},
    {"labelColors", ValueType::String, QString()},
    {"locationColors", ValueType::String, QString()},
    {"hiddenLocations", ValueType::String, QString()},
    {"descriptionPreviewLines", ValueType::Int, 0},
    {"sidebarSectionOrder", ValueType::String, QStringLiteral("views,projects,labels,priorities,progress,status,secrecy,location")},
    {"hiddenSidebarSections", ValueType::String, QStringLiteral("progress||status||secrecy||location")},
    {"sidebarViewOrder", ValueType::String, QString()},
    {"hiddenViews", ValueType::String, QString()},
    {"searchCaseSensitive", ValueType::Bool, false},
    {"relativeDates", ValueType::Bool, true},
    {"showTimeOnRow", ValueType::Bool, true},
    {"completeNeedsModifier", ValueType::Bool, false},
    {"quietHoursEnabled", ValueType::Bool, false},
    {"quietHoursStart", ValueType::Int, 22},
    {"quietHoursEnd", ValueType::Int, 7},
    {"suppressRemindersDuringEvents", ValueType::Bool, false},
    {"busyCalendarIds", ValueType::String, QString()},
    {"digestEnabled", ValueType::Bool, true},
    {"digestTime", ValueType::Int, 480},
    {"mainPaneMode", ValueType::String, QStringLiteral("list")},
    {"smartViews", ValueType::String, QStringLiteral("[]")},
    {"kanbanColumnSource", ValueType::String, QStringLiteral("status")},
    {"kanbanWriteMode", ValueType::String, QStringLiteral("fields")},
    {"kanbanHideCanceled", ValueType::Bool, false},
    {"kanbanManualOrder", ValueType::String, QStringLiteral("{}")},
    {"kanbanSortModeByViewColumn", ValueType::String, QStringLiteral("{}")},
    {"rebuildPerfProfile", ValueType::String, QString()},
    {"swimlaneLaneAxis", ValueType::String, QStringLiteral("project")},
    {"swimlaneTimeBucket", ValueType::String, QStringLiteral("week")},
    {"swimlaneHorizon", ValueType::Int, 0},
    {"planTimeBucket", ValueType::String, QStringLiteral("week")},
    {"planHorizon", ValueType::Int, 8},
    {"planShowUndated", ValueType::Bool, true},
    {"planShowCompleted", ValueType::Bool, false},
    {"agendaMode", ValueType::String, QStringLiteral("day")},
    {"agendaWeekend", ValueType::Bool, true},
    {"agendaWorkMinutes", ValueType::Int, 480},
    {"multiSelectEnabled", ValueType::Bool, false},
    {"verboseJournalLogging", ValueType::Bool, false},
    {"infoJournalLogging", ValueType::Bool, true},
    {"updateCheck", ValueType::Bool, true},
    {nullptr, ValueType::String, {}},
};

const SharedSettings::KeySpec *SharedSettings::specs()
{
    return kSpecs;
}

int SharedSettings::specCount()
{
    const KeySpec *keys = specs();
    int n = 0;
    while (keys[n].name) {
        ++n;
    }
    return n;
}

const SharedSettings::KeySpec *SharedSettings::specFor(const QString &key)
{
    const KeySpec *keySpecs = specs();
    for (int i = 0; keySpecs[i].name; ++i) {
        if (QLatin1String(keySpecs[i].name) == key) {
            return &keySpecs[i];
        }
    }
    return nullptr;
}

SharedSettings *SharedSettings::instance()
{
    static SharedSettings *s_instance = nullptr;
    if (!s_instance) {
        s_instance = new SharedSettings();
        QQmlEngine::setObjectOwnership(s_instance, QQmlEngine::CppOwnership);
    }
    return s_instance;
}

SharedSettings::SharedSettings(QObject *parent)
    : SharedSettings(QString::fromLatin1(kDefaultFileName), parent)
{
}

SharedSettings::SharedSettings(const QString &fileName, QObject *parent)
    : QObject(parent)
{
    init(fileName);
}

SharedSettings::~SharedSettings() = default;

void SharedSettings::init(const QString &fileName)
{
    migrateLegacyConfig(fileName);
    m_config = KSharedConfig::openConfig(fileName);
    m_group = KConfigGroup(m_config, QLatin1String(kGroupName));
    reloadFromDisk();

    m_watcher = KConfigWatcher::create(m_config);
    connect(m_watcher.data(), &KConfigWatcher::configChanged, this, [this](const KConfigGroup &group, const QByteArrayList &) {
        if (m_syncing) {
            return;
        }
        if (group.name() != QLatin1String(kGroupName)) {
            return;
        }
        reloadFromDisk();
        Q_EMIT changed();
    });
}

void SharedSettings::migrateLegacyConfig(const QString &fileName)
{
    if (fileName != QLatin1String(kDefaultFileName)) {
        return;
    }

    const QString configHome = QStandardPaths::writableLocation(QStandardPaths::GenericConfigLocation);
    const QString newPath = configHome + QLatin1Char('/') + QLatin1String(kDefaultFileName);
    if (QFile::exists(newPath)) {
        return;
    }

    for (const char *legacyName : kLegacyFileNames) {
        const QString oldPath = configHome + QLatin1Char('/') + QLatin1String(legacyName);
        if (!QFile::exists(oldPath)) {
            continue;
        }

        QDir().mkpath(QFileInfo(newPath).absolutePath());
        if (QFile::copy(oldPath, newPath)) {
            QFile::remove(oldPath);
        }
        return;
    }
}

void SharedSettings::reloadFromDisk()
{
    m_cache.clear();
    const KeySpec *keys = specs();
    for (int i = 0; i < specCount(); ++i) {
        m_cache.insert(QLatin1String(keys[i].name), readStored(keys[i]));
    }
}

QVariant SharedSettings::readStored(const KeySpec &spec) const
{
    const QString name = QLatin1String(spec.name);
    if (!m_group.hasKey(name)) {
        return spec.defaultValue;
    }
    if (spec.type == ValueType::Bool) {
        return m_group.readEntry(name, spec.defaultValue.toBool());
    }
    if (spec.type == ValueType::Int) {
        return m_group.readEntry(name, spec.defaultValue.toInt());
    }
    return m_group.readEntry(name, spec.defaultValue.toString());
}

void SharedSettings::writeStored(const KeySpec &spec, const QVariant &value)
{
    const QString name = QLatin1String(spec.name);
    if (spec.type == ValueType::Bool) {
        m_group.writeEntry(name, value.toBool(), KConfig::Notify);
    } else if (spec.type == ValueType::Int) {
        m_group.writeEntry(name, value.toInt(), KConfig::Notify);
    } else {
        m_group.writeEntry(name, value.toString(), KConfig::Notify);
    }
}

QVariant SharedSettings::readConfigProperty(QObject *configuration, const QString &key)
{
    if (!configuration) {
        return {};
    }
    if (auto *map = qobject_cast<QQmlPropertyMap *>(configuration)) {
        return map->value(key);
    }
    return configuration->property(key.toUtf8().constData());
}

void SharedSettings::writeConfigProperty(QObject *configuration, const QString &key, const QVariant &value)
{
    if (!configuration) {
        return;
    }
    if (auto *map = qobject_cast<QQmlPropertyMap *>(configuration)) {
        map->insert(key, value);
        return;
    }
    configuration->setProperty(key.toUtf8().constData(), value);
}

bool SharedSettings::sameValue(const QVariant &left, const QVariant &right, ValueType type)
{
    if (type == ValueType::Bool) {
        return left.toBool() == right.toBool();
    }
    if (type == ValueType::Int) {
        return left.toInt() == right.toInt();
    }
    return left.toString() == right.toString();
}

QVariant SharedSettings::typedValue(const QVariant &value, ValueType type)
{
    if (type == ValueType::Bool) {
        return value.toBool();
    }
    if (type == ValueType::Int) {
        return value.toInt();
    }
    return value.toString();
}

bool SharedSettings::isEmpty() const
{
    const KeySpec *keys = specs();
    for (int i = 0; i < specCount(); ++i) {
        if (m_group.hasKey(QLatin1String(keys[i].name))) {
            return false;
        }
    }
    return true;
}

QStringList SharedSettings::keys() const
{
    QStringList list;
    const KeySpec *keySpecs = specs();
    for (int i = 0; i < specCount(); ++i) {
        list.append(QLatin1String(keySpecs[i].name));
    }
    return list;
}

QVariantMap SharedSettings::values() const
{
    return m_cache;
}

QVariantMap SharedSettings::defaults() const
{
    QVariantMap out;
    const KeySpec *keySpecs = specs();
    for (int i = 0; i < specCount(); ++i) {
        out.insert(QLatin1String(keySpecs[i].name), keySpecs[i].defaultValue);
    }
    return out;
}

void SharedSettings::resetToDefaults()
{
    resetKeys(keys());
}

void SharedSettings::resetKeys(const QStringList &names)
{
    if (names.isEmpty()) {
        return;
    }

    bool dirty = false;
    const KeySpec *keySpecs = specs();
    const int count = specCount();
    for (const QString &name : names) {
        const KeySpec *spec = nullptr;
        for (int i = 0; i < count; ++i) {
            if (QLatin1String(keySpecs[i].name) == name) {
                spec = &keySpecs[i];
                break;
            }
        }
        if (!spec) {
            continue;
        }
        if (sameValue(m_cache.value(name), spec->defaultValue, spec->type)) {
            continue;
        }
        m_cache.insert(name, spec->defaultValue);
        writeStored(*spec, spec->defaultValue);
        dirty = true;
    }
    if (!dirty) {
        return;
    }
    m_config->sync();
    Q_EMIT changed();
}

void SharedSettings::seedFromIfEmpty(QObject *configuration)
{
    if (!isEmpty() || !configuration) {
        return;
    }
    copyFrom(configuration);
}

void SharedSettings::seedMissingFrom(QObject *configuration)
{
    if (m_syncing || !configuration) {
        return;
    }

    // Example: planHorizon lived only in the widget's own config before; keep the user's value.
    bool dirty = false;
    const KeySpec *keySpecs = specs();
    for (int i = 0; i < specCount(); ++i) {
        const QString name = QLatin1String(keySpecs[i].name);
        if (m_group.hasKey(name)) {
            continue;
        }
        const QVariant raw = readConfigProperty(configuration, name);
        if (!raw.isValid()) {
            continue;
        }
        const QVariant incoming = typedValue(raw, keySpecs[i].type);
        if (sameValue(m_cache.value(name), incoming, keySpecs[i].type)) {
            continue;
        }
        m_cache.insert(name, incoming);
        writeStored(keySpecs[i], incoming);
        dirty = true;
    }
    if (!dirty) {
        return;
    }
    m_config->sync();
    Q_EMIT changed();
}

void SharedSettings::copyFrom(QObject *configuration)
{
    if (m_syncing || !configuration) {
        return;
    }

    bool dirty = false;
    const KeySpec *keySpecs = specs();
    for (int i = 0; i < specCount(); ++i) {
        const QString name = QLatin1String(keySpecs[i].name);
        const QVariant incoming = typedValue(readConfigProperty(configuration, name), keySpecs[i].type);
        if (sameValue(m_cache.value(name), incoming, keySpecs[i].type)) {
            continue;
        }
        m_cache.insert(name, incoming);
        writeStored(keySpecs[i], incoming);
        dirty = true;
    }
    if (!dirty) {
        return;
    }
    m_config->sync();
    Q_EMIT changed();
}

void SharedSettings::applyTo(QObject *configuration)
{
    if (!configuration) {
        return;
    }
    m_syncing = true;
    bool dirty = false;
    const KeySpec *keySpecs = specs();
    for (int i = 0; i < specCount(); ++i) {
        const QString name = QLatin1String(keySpecs[i].name);
        const QVariant stored = m_cache.value(name, keySpecs[i].defaultValue);
        if (sameValue(readConfigProperty(configuration, name), stored, keySpecs[i].type)) {
            continue;
        }
        writeConfigProperty(configuration, name, stored);
        dirty = true;
    }
    // Plasma keeps inserted values in memory only: its next reload brought the old ones back,
    // and copyFrom() then took them for an edit.
    if (dirty && configuration->metaObject()->indexOfMethod("writeConfig()") >= 0) {
        QMetaObject::invokeMethod(configuration, "writeConfig", Qt::DirectConnection);
    }
    m_syncing = false;
}

void SharedSettings::storeString(const QString &key, const QString &value)
{
    store(key, value);
}

void SharedSettings::store(const QString &key, const QVariant &value)
{
    const KeySpec *spec = specFor(key);
    if (!spec) {
        return;
    }
    const QVariant typed = typedValue(value, spec->type);
    if (m_cache.contains(key) && sameValue(m_cache.value(key), typed, spec->type)) {
        return;
    }
    m_cache.insert(key, typed);
    writeStored(*spec, typed);
    m_config->sync();
    Q_EMIT changed();
}

QDate SharedSettings::digestDay()
{
    m_config->reparseConfiguration();
    const KConfigGroup state(m_config, QLatin1String(kStateGroupName));
    return QDate::fromString(state.readEntry(kDigestDayKey, QString()), Qt::ISODate);
}

void SharedSettings::setDigestDay(const QDate &day)
{
    KConfigGroup state(m_config, QLatin1String(kStateGroupName));
    state.writeEntry(kDigestDayKey, day.toString(Qt::ISODate));
    m_config->sync();
}

QString SharedSettings::updateMemory()
{
    m_config->reparseConfiguration();
    return KConfigGroup(m_config, QLatin1String(kStateGroupName)).readEntry(kUpdateMemoryKey, QString());
}

void SharedSettings::setUpdateMemory(const QString &memory)
{
    KConfigGroup state(m_config, QLatin1String(kStateGroupName));
    state.writeEntry(kUpdateMemoryKey, memory);
    m_config->sync();
}
