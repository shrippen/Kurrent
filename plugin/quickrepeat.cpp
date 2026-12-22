#include "quickrepeat.h"

#include "quickmatch.h"

#include <QHash>
#include <QLocale>
#include <QRegularExpression>
#include <QSet>

namespace QuickRepeat
{
namespace {

constexpr int kDaysPerWeek = 7;
constexpr int kLastDayOfMonth = 31;
constexpr int kMonths = 12;
// "for a whole week", "am 15.": how many words belong together.
constexpr int kReach = 2;

struct Unit {
    QString preset;
    int weekday = 0;
};

using Units = QHash<QString, Unit>;
using Words = QSet<QString>;

// Which words of the active languages mean what, folded.
struct Vocabulary {
    Words every; // "every", "tous les": one or two words
    Words counted; // "alle 2 Wochen": repeats only with a number
    Units units;
    Words ordinals; // "every second week"
    Words dayParts; // "every morning": no rule, and "Morgen" is no "tomorrow" there
    Words until; // "every Monday until …"
    Words lasting; // "every day for 2 weeks", "this week"
    Words edges; // "every month at the end"
    Words months; // "every year in March"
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
    v.lasting += split("for|a|an|one|this|next|all|whole");
    v.edges += split("end|beginning|start|middle|mid");
    v.joins += split("and|or|&|+|to|through|-|–");
    v.dayLinks += split("on|the");
    v.before += split("for|of|not|almost|nearly|like|from|in");
}

void addGerman(Vocabulary &v)
{
    v.every += split("jeden|jede|jedes");
    v.counted += split("alle");
    addUnit(v.units, "tag|tage", "daily");
    addUnit(v.units, "woche|wochen", "weekly");
    addUnit(v.units, "monat|monate", "monthly");
    addUnit(v.units, "jahr|jahre", "yearly");
    addWeekdays(v.units, {"montag", "dienstag", "mittwoch", "donnerstag", "freitag", "samstag|sonnabend", "sonntag"});
    v.ordinals += split("ersten|erste|erstes|zweiten|zweite|zweites|dritten|dritte|drittes|vierten|vierte|viertes|letzten|letzte|letztes");
    v.dayParts += split("morgen|vormittag|mittag|nachmittag|abend|nacht|werktag|arbeitstag|wochentag|wochenende|stunde|quartal");
    v.until += split("bis|außer");
    v.lasting += split("für|ein|eine|einen|einer|diese|diesen|dieser|dieses|nächste|nächsten|nächstes|ganze|ganzen|ganzes|lang");
    v.edges += split("ende|anfang|mitte|ultimo");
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
    v.lasting += split("durante|por|un|una|este|esta|próximo|próxima|todo|toda");
    v.edges += split("fin|final|principio|inicio|mediados");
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
    v.lasting += split("pendant|un|une|ce|cet|cette|prochain|prochaine|tout|toute");
    v.edges += split("fin|début|milieu");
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

void addMonths(Words &months, const QString &lang)
{
    const QLocale locale(lang);
    for (int month = 1; month <= kMonths; ++month) {
        months.insert(QuickMatch::fold(locale.standaloneMonthName(month)));
        months.insert(QuickMatch::fold(locale.monthName(month)));
    }
}

Vocabulary vocabularyFor(const QStringList &langs)
{
    Vocabulary v;
    addEnglish(v);
    for (const QString &lang : langs) {
        addMonths(v.months, lang);
    }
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

// "15", "15.", "15th", "1er", "15日": may be a day of the month. Not "24.12.", "18:00", "6pm".
bool isDayNumber(const QString &word)
{
    static const QRegularExpression kDay(QStringLiteral("^\\d{1,2}(?:\\.|st|nd|rd|th|er|º)?$|^\\d{1,2}[日号號]"));
    const int day = leadingNumber(word);
    return day > 0 && day <= kLastDayOfMonth && kDay.match(word).hasMatch();
}

// Japanese and Chinese write a limit, a span or more than one weekday without spaces:
// "25日まで" (folded: まて), "2週間", "月曜日と木曜日", "月水金".
bool limitsInOneWord(const QString &word)
{
    static const QRegularExpression kLimit(QStringLiteral(
        "まて|直到|^[到至]|から|隔|除"
        "|\\d+(?:週間|日間|か月|ヶ月|カ月|年間|天|周|週|个月|個月|年)"
        "|[月火水木金土日]曜|(?:周|週|星期|礼拜|禮拜)[一二三四五六日天]"
        "|^[月火水木金土日・、]{2,}$|月[末初底]"));
    return kLimit.match(word).hasMatch();
}

// The words an entry has beside its rule.
struct Rest {
    const Vocabulary &v;
    const QStringList &words;
    const Repeat &rule;

    bool isRule(int i) const
    {
        return i >= rule.index && i < rule.index + rule.count;
    }

    QString at(int i) const
    {
        return isRule(i) ? QString() : bare(wordAt(words, i));
    }

    bool hasNear(int i, const Words &wanted) const
    {
        for (int k = i - kReach; k <= i + kReach; ++k) {
            if (k != i && wanted.contains(at(k))) {
                return true;
            }
        }
        return false;
    }

    bool followsNumber(int i) const
    {
        return leadingNumber(at(i - 1)) > 0;
    }
};

// The day of the month, or the month, the rule falls on: "every month on the 15th".
bool namesItsDay(const Rest &rest, int i)
{
    const QString word = rest.at(i);
    const bool isClock = word == word.left(2) && (rest.at(i + 1) == QLatin1String("uhr") || rest.at(i + 1) == QLatin1String("h"));
    const bool isDay = isDayNumber(wordAt(rest.words, i)) && !isClock;
    const bool isLong = rest.rule.preset == QLatin1String("monthly") || rest.rule.preset == QLatin1String("yearly");
    if (!isLong) {
        return isDay && rest.v.dayLinks.contains(rest.at(i - 1));
    }
    return isDay || rest.v.months.contains(word) || rest.v.edges.contains(word) || rest.v.ordinals.contains(word);
}

/*
 * Does this word leave open which series is meant? The rule is taken only when no word of the
 * entry does; the title may then lose nothing but the rule.
 *
 *   an end or a length      … until 25 January   for a week   2 Wochen lang
 *   another weekday         Montag und Donnerstag jede Woche
 *   its day or month        am 15. jeden Monat   every year in March
 *   a part of the day       every Monday morning
 */
bool narrows(const Rest &rest, int i, int weekdays)
{
    const QString word = rest.at(i);
    if (word.isEmpty()) {
        return false;
    }
    if (rest.v.until.contains(word) || limitsInOneWord(word) || namesItsDay(rest, i)) {
        return true;
    }
    const int next = rest.rule.index + rest.rule.count;
    if (i == next && (rest.v.dayParts.contains(word) || (rest.v.joins.contains(word) && rest.v.units.contains(rest.at(i + 1))))) {
        return true;
    }
    const auto unit = rest.v.units.constFind(word);
    if (unit == rest.v.units.constEnd()) {
        return false;
    }
    if (unit->weekday > 0) {
        // Only "every week, Monday" has room for a weekday.
        return rest.rule.weekday > 0 || rest.rule.preset != QLatin1String("weekly") || weekdays > 1;
    }
    return rest.followsNumber(i) || rest.hasNear(i, rest.v.lasting) || rest.hasNear(i, rest.v.ordinals);
}

bool isClear(const Vocabulary &v, const QStringList &words, const Repeat &rule)
{
    const Rest rest{v, words, rule};
    int weekdays = 0;
    for (int i = 0; i < words.size(); ++i) {
        weekdays += v.units.value(rest.at(i)).weekday > 0 ? 1 : 0;
    }
    for (int i = 0; i < words.size(); ++i) {
        if (narrows(rest, i, weekdays)) {
            return false;
        }
    }
    return true;
}

// "every 2 weeks", "alle fünf Tage", "every other monday": a rule with an interval.
bool hasInterval(const Vocabulary &v, const QString &word, const QString &after)
{
    const auto unit = v.units.constFind(after);
    if (unit == v.units.constEnd()) {
        return false;
    }
    return unit->weekday == 0 || v.ordinals.contains(word) || leadingNumber(word) > 0;
}

Repeat readAt(const Vocabulary &v, const QStringList &words, int index)
{
    const QString first = wordAt(words, index);
    int unitAt = 0;
    if (v.every.contains(first) || v.counted.contains(first)) {
        unitAt = index + 1;
    } else if (v.every.contains(first + QLatin1Char(' ') + wordAt(words, index + 1))) {
        unitAt = index + 2;
    } else {
        return {};
    }

    const QString word = bare(wordAt(words, unitAt));
    const Repeat unclear{Read::Unclear, index, 0, {}, 0};
    const auto unit = v.units.constFind(word);
    if (v.dayParts.contains(word) || (unit == v.units.constEnd() && hasInterval(v, word, bare(wordAt(words, unitAt + 1))))) {
        return unclear;
    }
    if (unit == v.units.constEnd() || v.counted.contains(first)) {
        return {};
    }
    if (v.before.contains(wordAt(words, index - 1))) {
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
    if (found.read == Read::Rule && !isClear(vocabulary, words, found)) {
        return {Read::Unclear, found.index, 0, {}, 0};
    }
    return found;
}

QDate firstDay(int weekday, const QDate &from)
{
    return from.addDays((weekday - from.dayOfWeek() + kDaysPerWeek) % kDaysPerWeek);
}

}
