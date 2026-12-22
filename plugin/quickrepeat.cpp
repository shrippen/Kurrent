#include "quickrepeat.h"

#include "quickmatch.h"

#include <QHash>
#include <QSet>

namespace QuickRepeat
{
namespace {

constexpr int kDaysPerWeek = 7;
constexpr int kLastDayOfMonth = 31;
// "every month on the 15th": how far behind the rule its day may stand.
constexpr int kDayReach = 3;

struct Unit {
    QString preset;
    int weekday = 0;
};

using Units = QHash<QString, Unit>;
using Words = QSet<QString>;

// Which words of the active languages mean what, folded.
struct Vocabulary {
    Words every; // "every", "tous les": one or two words
    Units units;
    Words ordinals; // "every second week"
    Words dayParts; // "every morning": no rule, and "Morgen" is no "tomorrow" there
    Words until; // "every Monday until …"
    Words lasting; // "every day for 2 weeks"
    Words joins; // "every Monday and Thursday"
    Words dayLinks; // "every month on the 15th"
    Words before; // "an idea for every day" is a title
};

// "a b|c" ─► {"a b", "c"}, folded.
Words split(const char *list)
{
    Words words;
    const QStringList parts = QString::fromUtf8(list).split(QLatin1Char('|'));
    for (const QString &part : parts) {
        words.insert(QuickMatch::fold(part));
    }
    return words;
}

void addUnit(Units &units, const char *list, const char *preset)
{
    const Words words = split(list);
    for (const QString &word : words) {
        units.insert(word, {QString::fromLatin1(preset), 0});
    }
}

// Monday first; "sonnabend|samstag" is one day.
void addWeekdays(Units &units, std::initializer_list<const char *> days)
{
    int weekday = 1;
    for (const char *day : days) {
        const Words words = split(day);
        for (const QString &word : words) {
            units.insert(word, {QStringLiteral("weekly"), weekday});
        }
        ++weekday;
    }
}

void addEnglish(Vocabulary &v)
{
    v.every += split("every|each");
    addUnit(v.units, "day|days", "daily");
    addUnit(v.units, "week|weeks", "weekly");
    addUnit(v.units, "month|months", "monthly");
    addUnit(v.units, "year|years", "yearly");
    addWeekdays(v.units, {"monday", "tuesday", "wednesday", "thursday", "friday", "saturday", "sunday"});
    v.ordinals += split("other|first|second|third|fourth|last|two|three|four|few|couple");
    v.dayParts += split("morning|noon|afternoon|evening|night|weekday|weekend|hour|quarter");
    v.until += split("until|till|except");
    v.lasting += split("for");
    v.joins += split("and|or|&|+|to|through|-|–");
    v.dayLinks += split("on|the");
    v.before += split("for|of|not|almost|nearly|like|from|in");
}

void addGerman(Vocabulary &v)
{
    v.every += split("jeden|jede|jedes");
    addUnit(v.units, "tag|tage", "daily");
    addUnit(v.units, "woche|wochen", "weekly");
    addUnit(v.units, "monat|monate", "monthly");
    addUnit(v.units, "jahr|jahre", "yearly");
    addWeekdays(v.units, {"montag", "dienstag", "mittwoch", "donnerstag", "freitag", "samstag|sonnabend", "sonntag"});
    v.ordinals += split("ersten|erste|erstes|zweiten|zweite|zweites|dritten|dritte|drittes|vierten|vierte|viertes|letzten|letzte|letztes");
    v.dayParts += split("morgen|vormittag|mittag|nachmittag|abend|nacht|werktag|arbeitstag|wochentag|wochenende|stunde|quartal");
    v.until += split("bis|außer");
    v.lasting += split("für");
    v.joins += split("und|oder");
    v.dayLinks += split("am|zum|den");
    v.before += split("für|von|nicht|fast|beinahe|wie|in|auf");
}

void addSpanish(Vocabulary &v)
{
    v.every += split("cada|todos los|todas las");
    addUnit(v.units, "día|días", "daily");
    addUnit(v.units, "semana|semanas", "weekly");
    addUnit(v.units, "mes|meses", "monthly");
    addUnit(v.units, "año|años", "yearly");
    addWeekdays(v.units, {"lunes", "martes", "miércoles", "jueves", "viernes", "sábado|sábados", "domingo|domingos"});
    v.ordinals += split("primer|primera|segundo|segunda|tercer|tercera|último|última|dos|tres|cuatro");
    v.dayParts += split("mañana|mediodía|tarde|noche|mañanas|tardes|noches|hora|trimestre");
    v.until += split("hasta|excepto|salvo");
    v.lasting += split("durante|por");
    v.joins += split("y|e|o|a");
    v.dayLinks += split("el|día");
    v.before += split("para|de|no|casi|como|en");
}

void addFrench(Vocabulary &v)
{
    v.every += split("chaque|tous les|toutes les");
    addUnit(v.units, "jour|jours", "daily");
    addUnit(v.units, "semaine|semaines", "weekly");
    addUnit(v.units, "mois", "monthly");
    addUnit(v.units, "an|ans|année|années", "yearly");
    addWeekdays(v.units, {"lundi|lundis", "mardi|mardis", "mercredi|mercredis", "jeudi|jeudis", "vendredi|vendredis",
                          "samedi|samedis", "dimanche|dimanches"});
    v.ordinals += split("premier|première|deuxième|second|seconde|troisième|dernier|dernière|deux|trois|quatre");
    v.dayParts += split("matin|matins|midi|après-midi|soir|soirs|nuit|nuits|heure|heures|trimestre");
    v.until += split("jusqu'au|jusqu'à|jusque|sauf");
    v.lasting += split("pendant");
    v.joins += split("et|ou|au");
    v.dayLinks += split("le|au");
    v.before += split("pour|de|pas|presque|comme|dans|à");
}

// Written as one word: "毎週月曜日".
void addCjkWeek(Units &units, const char *prefixes, const char *days, const char *suffixes)
{
    const Words starts = split(prefixes);
    const Words ends = split(suffixes);
    const QStringList names = QString::fromUtf8(days).split(QLatin1Char('|'));
    for (const QString &start : starts) {
        for (const QString &end : ends) {
            for (int i = 0; i < names.size(); ++i) {
                units.insert(start + names.at(i) + end, {QStringLiteral("weekly"), i + 1});
            }
        }
    }
}

void addJapanese(Units &whole)
{
    addUnit(whole, "毎日", "daily");
    addUnit(whole, "毎週", "weekly");
    addUnit(whole, "毎月", "monthly");
    addUnit(whole, "毎年", "yearly");
    addCjkWeek(whole, "毎週", "月|火|水|木|金|土|日", "曜日|曜");
}

void addChinese(Units &whole)
{
    addUnit(whole, "每天|每日", "daily");
    addUnit(whole, "每周|每週|每星期", "weekly");
    addUnit(whole, "每月|每个月|每個月", "monthly");
    addUnit(whole, "每年", "yearly");
    addCjkWeek(whole, "每周|每週|每星期", "一|二|三|四|五|六|日", "");
    addCjkWeek(whole, "每周|每週|每星期", "一|二|三|四|五|六|天", "");
}

Vocabulary vocabularyFor(const QStringList &langs)
{
    Vocabulary v;
    addEnglish(v);
    if (langs.contains(QLatin1String("de"))) {
        addGerman(v);
    }
    if (langs.contains(QLatin1String("es"))) {
        addSpanish(v);
    }
    if (langs.contains(QLatin1String("fr"))) {
        addFrench(v);
    }
    return v;
}

Units wholeWordsFor(const QStringList &langs)
{
    Units whole;
    if (langs.contains(QLatin1String("ja"))) {
        addJapanese(whole);
    }
    if (langs.contains(QLatin1String("zh"))) {
        addChinese(whole);
    }
    return whole;
}

QString wordAt(const QStringList &words, int index)
{
    return index >= 0 && index < words.size() ? words.at(index) : QString();
}

// "montag," ─► "montag"
QString bare(QString word)
{
    while (!word.isEmpty() && QStringLiteral(",;:.!?").contains(word.back())) {
        word.chop(1);
    }
    return word;
}

// The number at the start of "15.", "15th", "2"; 0 = none.
int leadingNumber(const QString &word)
{
    int digits = 0;
    while (digits < word.size() && word.at(digits).isDigit()) {
        ++digits;
    }
    return digits > 0 && digits <= 2 ? word.left(digits).toInt() : 0;
}

// Words after the rule that change it: another day, an end, a day of the month.
bool isNarrowed(const Vocabulary &v, const QStringList &words, int next, const Unit &unit, bool comma)
{
    const QString word = bare(wordAt(words, next));
    const QString after = bare(wordAt(words, next + 1));
    if (v.until.contains(word)) {
        return true;
    }
    if (v.lasting.contains(word) && (leadingNumber(after) > 0 || v.ordinals.contains(after))) {
        return true;
    }
    if (comma && v.units.value(word).weekday > 0) {
        return true;
    }
    if (v.joins.contains(word) && v.units.contains(after)) {
        return true;
    }
    if (unit.weekday > 0 || !v.dayLinks.contains(word)) {
        return false;
    }
    for (int i = next + 1; i < next + kDayReach; ++i) {
        const int day = leadingNumber(wordAt(words, i));
        if (day > 0 && day <= kLastDayOfMonth) {
            return true;
        }
    }
    return false;
}

Repeat readAt(const Vocabulary &v, const QStringList &words, int index)
{
    const QString first = wordAt(words, index);
    int unitAt = 0;
    if (v.every.contains(first)) {
        unitAt = index + 1;
    } else if (v.every.contains(first + QLatin1Char(' ') + wordAt(words, index + 1))) {
        unitAt = index + 2;
    } else {
        return {};
    }

    const QString raw = wordAt(words, unitAt);
    const QString word = bare(raw);
    const Repeat unclear{Read::Unclear, index, 0, {}, 0};
    if (v.dayParts.contains(word)) {
        return unclear;
    }
    if (v.ordinals.contains(word) || leadingNumber(word) > 0) {
        return v.units.contains(bare(wordAt(words, unitAt + 1))) ? unclear : Repeat{};
    }
    const auto unit = v.units.constFind(word);
    if (unit == v.units.constEnd()) {
        return {};
    }
    if (v.before.contains(wordAt(words, index - 1)) || isNarrowed(v, words, unitAt + 1, *unit, word != raw)) {
        return unclear;
    }
    return {Read::Rule, index, unitAt + 1 - index, unit->preset, unit->weekday};
}

} // namespace

Repeat find(const QStringList &words, const QStringList &langs)
{
    const Vocabulary vocabulary = vocabularyFor(langs);
    const Units whole = wholeWordsFor(langs);
    Repeat found;
    for (int i = 0; i < words.size(); ++i) {
        const auto unit = whole.constFind(words.at(i));
        const Repeat repeat = unit != whole.constEnd() ? Repeat{Read::Rule, i, 1, unit->preset, unit->weekday}
                                                       : readAt(vocabulary, words, i);
        if (repeat.read == Read::Nothing) {
            continue;
        }
        // Two repetitions in one entry: neither is certain.
        if (repeat.read == Read::Unclear || found.read != Read::Nothing) {
            return {Read::Unclear, i, 0, {}, 0};
        }
        found = repeat;
    }
    return found;
}

QDate firstDay(int weekday, const QDate &from)
{
    return from.addDays((weekday - from.dayOfWeek() + kDaysPerWeek) % kDaysPerWeek);
}

}
