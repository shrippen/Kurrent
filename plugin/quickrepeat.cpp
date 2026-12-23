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
// quickmatch.h: from here on a word is meant, with a typo at most.
constexpr int kSameWord = 2000;

struct Unit {
    QString preset;
    int weekday = 0;
};

using Units = QHash<QString, Unit>;
using Words = QSet<QString>;

// Where an adjective stands: "every even week", "chaque semaine paire".
enum class Adjective {
    Before,
    After,
};

// Which words of the active languages mean what, folded.
struct Vocabulary {
    Words every; // "every", "tous les": one or two words
    Words counted; // "alle 2 Wochen": repeats only with a number
    Units units;
    Words shortDays; // "Mon-Fri"
    Words dayParts; // "every morning": no rule, and "Morgen" is no "tomorrow" there
    Words months; // "every year in March"
    Words numbers; // "every month on the fifteenth"
    Words edges; // "every month at the end"
    Words ands; // "every first and third Monday"
    Words links; // "every Monday until …", "… and Thursday": what follows belongs to the rule
    Words limits; // "every day, weekdays only": says another rhythm wherever it stands
    Words articles; // "plan the week" is a title
    Words before; // "an idea for every day" is a title
    Adjective adjective = Adjective::Before;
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
    v.dayParts += split("morning|mornings|noon|afternoon|evening|evenings|night|nights|weekday|weekend|hour|quarter");
    v.numbers += split("one|two|three|four|five|six|seven|eight|nine|ten|eleven|twelve|thirteen|fourteen|fifteen|"
                       "sixteen|seventeen|eighteen|nineteen|twenty|thirty|first|second|third|fourth|fifth|sixth|"
                       "seventh|eighth|ninth|tenth|eleventh|twelfth|thirteenth|fourteenth|fifteenth|sixteenth|"
                       "seventeenth|eighteenth|nineteenth|twentieth|thirtieth|last|other|few|couple");
    v.ands += split("and|or|&|+");
    v.edges += split("end|beginning|start|middle|mid");
    v.links += split("until|till|except|through|thru|to|by|from|since|ending|ends|starting|for|and|or|&|+|–|on|in|"
                     "at|of|only|but");
    v.limits += split("weekdays|weekends|daily|weekly|biweekly|fortnightly|monthly|yearly|alternate|alternating|odd|even|times|once|twice|"
                      "until|till|through|thru|during|since|except|excluding|without|ending|ends|starting|last|"
                      "workday|workdays|holiday|holidays|vacation");
    v.articles += split("the|my|our");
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
    v.dayParts += split("morgen|morgens|früh|vormittag|vormittags|mittag|mittags|nachmittag|nachmittags|abend|abends|nacht|nachts|werktag|arbeitstag|wochentag|wochenende|stunde|quartal");
    v.numbers += split("eins|zwei|drei|vier|fünf|sechs|sieben|acht|neun|zehn|elf|zwölf|ersten|erste|erster|zweiten|"
                       "zweite|dritten|dritte|vierten|vierte|fünften|fünfte|sechsten|siebten|siebenten|achten|"
                       "neunten|zehnten|elften|zwölften|dreizehnten|vierzehnten|fünfzehnten|sechzehnten|siebzehnten|"
                       "achtzehnten|neunzehnten|zwanzigsten|dreißigsten|einunddreißigsten|letzten|letzte|letzter|"
                       "letztes");
    v.ands += split("und|oder|&|+");
    v.edges += split("ende|anfang|mitte|ultimo|monatsende|monatsanfang|monatsmitte|monatsletzten|monatsersten|"
                     "quartalsende|jahresende|jahresanfang");
    v.links += split("bis|außer|ab|seit|von|vom|endet|letztmals|für|und|oder|an|am|zum|den|im|in|um|nur|aber");
    v.limits += split("werktags|wochentags|wochenends|täglich|wöchentlich|zweiwöchentlich|vierzehntägig|monatlich|jährlich|"
                      "abwechselnd|gerade|geraden|ungerade|ungeraden|ausgenommen|mal|einmal|zweimal|dreimal|"
                      "bis|seit|während|außer|ohne|endet|letztmals|letzte|letzten|letzter|letztes|arbeitstags|"
                      "feiertag|feiertage|feiertags|ferien");
    v.articles += split("die|den|der|das|meine|meinen|unsere|unseren");
    v.before += split("für|von|nicht|fast|beinahe|wie|in|auf");
}

void addSpanish(Vocabulary &v)
{
    v.adjective = Adjective::After;
    v.every += split("cada|todos los|todas las");
    addUnit(v.units, "día|días", "daily");
    addUnit(v.units, "semana|semanas", "weekly");
    addUnit(v.units, "mes|meses", "monthly");
    addUnit(v.units, "año|años", "yearly");
    addWeekdays(v.units, {"lunes", "martes", "miércoles", "jueves", "viernes", "sábado|sábados", "domingo|domingos"});
    v.dayParts += split("mañana|mediodía|tarde|noche|mañanas|tardes|noches|hora|trimestre");
    v.numbers += split("uno|dos|tres|cuatro|cinco|seis|siete|ocho|nueve|diez|once|doce|trece|catorce|quince|veinte|"
                       "treinta|primer|primero|primera|segundo|segunda|tercer|tercero|tercera|cuarto|quinto|sexto|"
                       "último|última");
    v.ands += split("y|e|o");
    v.edges += split("fin|final|principio|inicio|mediados");
    v.links += split("hasta|excepto|salvo|desde|durante|por|para|y|e|o|a|al|el|en|solo|menos");
    v.limits += split("laborables|hábiles|alternos|alternas|par|pares|impar|impares|diario|diariamente|semanal|quincenal|mensual|"
                      "anual|veces|vez|hasta|desde|durante|excepto|salvo|sin|menos|último|última|festivo|festivos|"
                      "vacaciones");
    v.articles += split("el|la|los|las|mi");
    v.before += split("para|de|no|casi|como|en");
}

void addFrench(Vocabulary &v)
{
    v.adjective = Adjective::After;
    v.every += split("chaque|tous les|toutes les");
    addUnit(v.units, "jour|jours", "daily");
    addUnit(v.units, "semaine|semaines", "weekly");
    addUnit(v.units, "mois", "monthly");
    addUnit(v.units, "an|ans|année|années", "yearly");
    addWeekdays(v.units, {"lundi|lundis", "mardi|mardis", "mercredi|mercredis", "jeudi|jeudis", "vendredi|vendredis",
                          "samedi|samedis", "dimanche|dimanches"});
    v.dayParts += split("matin|matins|midi|après-midi|soir|soirs|nuit|nuits|heure|heures|trimestre");
    v.numbers += split("deux|trois|quatre|cinq|six|sept|huit|neuf|dix|onze|douze|treize|quatorze|quinze|seize|vingt|"
                       "trente|premier|première|second|seconde|deuxième|troisième|quatrième|cinquième|sixième|"
                       "dernier|dernière");
    v.ands += split("et|ou");
    v.edges += split("fin|début|milieu");
    v.links += split("jusqu'au|jusqu'à|jusque|sauf|depuis|dès|pendant|sur|pour|et|ou|à|au|en|le|dans|seulement|mais");
    v.limits += split("ouvrés|ouvrables|alternés|pair|paire|paires|impair|impaire|impaires|quotidien|hebdomadaire|bimensuel|"
                      "mensuel|annuel|fois|jusqu'au|jusqu'à|jusque|depuis|dès|pendant|sauf|hors|sans|excepté|"
                      "dernier|dernière|férié|fériés|vacances");
    v.articles += split("le|la|les|ma|mon");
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

// "janv." ─► "janv"
QString bareName(const QString &name)
{
    return QuickMatch::fold(name).remove(QLatin1Char('.'));
}

void addMonths(Words &months, const QString &lang)
{
    const QLocale locale(lang);
    for (int month = 1; month <= kMonths; ++month) {
        months.insert(QuickMatch::fold(locale.standaloneMonthName(month)));
        months.insert(QuickMatch::fold(locale.monthName(month)));
        months.insert(bareName(locale.monthName(month, QLocale::ShortFormat)));
    }
}

// "Mo", "Thu", "lun".
void addShortDays(Words &days, const QString &lang)
{
    const QLocale locale(lang);
    for (int day = 1; day <= kDaysPerWeek; ++day) {
        days.insert(bareName(locale.dayName(day, QLocale::ShortFormat)));
    }
}

Vocabulary vocabularyFor(const QStringList &langs)
{
    Vocabulary v;
    addEnglish(v);
    for (const QString &lang : langs) {
        addMonths(v.months, lang);
        addShortDays(v.shortDays, lang);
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

// Japanese and Chinese write a limit, a span or a day without spaces: "25日まで" (folded: まて),
// "2週間", "十五日", "月水金", "最后一天".
bool limitsInOneWord(const QString &word)
{
    static const QRegularExpression kLimit(QStringLiteral(
        "まて|迄|直到|^[到至]|以外|除く|休|[底旬]|[〜～~]|截[至止]|から|隔|除|終了|结束|結束|平日|工作日|[单双隔]周|祝日|末|初|最[后後]"
        "|[\\d一二两兩三四五六七八九十]+(?:日|号|號|週|周|月|か月|ヶ月|カ月|年|天|个|個)"
        "|[月火水木金土日]曜|(?:周|週|星期|礼拜|禮拜)[一二三四五六日天]"
        "|^[月火水木金土日・、]{2,}$|^[一二三四五六日天、]+$"));
    return kLimit.match(word).hasMatch();
}

// "(15th)", "mon-fri" ─► its words.
QStringList partsOf(const QString &word)
{
    static const QRegularExpression kBetween(QStringLiteral("[-–—/()\\[\\],;:!?]+"));
    return word.split(kBetween, Qt::SkipEmptyParts);
}

// "fünfundzwanzigsten", "veinticinco": a number written as one word.
bool isNumberWord(const Vocabulary &v, const QString &part)
{
    static const QRegularExpression kLong(QStringLiteral("und(?:zwanzig|dreissig)|zigst|^veinti"));
    return v.numbers.contains(part) || kLong.match(part).hasMatch();
}

// What no reader took as a date is a span or an unknown form: "4.1.-25.1.", "1.3.28", "4.1.",
// "1/4-1/25". "M-F" is one of days, "3x" a count.
bool isUnreadSpan(const QString &word)
{
    static const QRegularExpression kSpan(QStringLiteral("\\d[./]\\d|\\d\\s*[-–—]\\s*\\d|^\\p{L}{1,3}[-–—]\\p{L}{1,3}$|^\\d+x$"));
    return kSpan.match(word).hasMatch();
}

bool isLong(const Repeat &rule)
{
    return rule.preset == QLatin1String("monthly") || rule.preset == QLatin1String("yearly");
}

// "plan the week": a unit in a title has its article and stands last.
bool isPlainUnit(const Vocabulary &v, const QStringList &words, int i)
{
    return v.articles.contains(wordAt(words, i - 1)) && wordAt(words, i + 1).isEmpty();
}

/*
 * Can this word of the title say when the series runs? Then the title may be more than that.
 *
 *   another day          Mo/Do jede Woche       every Monday and Thursday
 *   an end or a length   25.1. jeden Montag     six weeks pills every day
 *   its day or month     am 15. jeden Monat     odd weeks bins every Monday
 */
bool mayLimit(const Vocabulary &v, const Repeat &rule, const QStringList &words, int i)
{
    if (limitsInOneWord(words.at(i)) || isUnreadSpan(words.at(i))) {
        return true;
    }
    const QStringList parts = partsOf(words.at(i));
    for (const QString &part : parts) {
        if (v.shortDays.contains(part) || v.months.contains(part) || v.limits.contains(part)) {
            return true;
        }
        const auto unit = v.units.constFind(part);
        if (unit != v.units.constEnd() && (unit->weekday > 0 || !isPlainUnit(v, words, i))) {
            return true;
        }
        const bool isNumber = isDayNumber(part) || isNumberWord(v, part) || v.edges.contains(part);
        if (isNumber && (isLong(rule) || v.links.contains(wordAt(words, i - 1)))) {
            return true;
        }
    }
    return false;
}

// German ends with its verb: "Müll jeden Montag rausbringen".
bool isGermanVerb(const QString &raw)
{
    static const QRegularExpression kVerb(QStringLiteral("^\\p{Ll}{2,}(?:en|ern|eln)$"));
    return kVerb.match(raw).hasMatch();
}

// May these words stand after the rule at all?
bool mayFollow(const Vocabulary &v, const Repeat &rule, const QStringList &after, bool ruleFirst, const QStringList &langs)
{
    if (ruleFirst) {
        // "tous les jours ouvrés …": an adjective would go on with the rule; "chaque lundi: …" does not.
        return v.adjective == Adjective::Before || rule.closed;
    }
    return langs.contains(QLatin1String("de")) && after.size() == 1 && isGermanVerb(after.first())
        && !isNumberWord(v, QuickMatch::fold(after.first()));
}

// More than one weekday, or one beside a rule that has no room for it ("every day Monday").
bool namesOtherDays(const Vocabulary &v, const QStringList &words, const Repeat &rule)
{
    int days = rule.weekday > 0 ? 1 : 0;
    for (int i = 0; i < words.size(); ++i) {
        const bool isRule = i >= rule.index && i < rule.index + rule.count;
        days += !isRule && v.units.value(bare(words.at(i))).weekday > 0 ? 1 : 0;
    }
    return days > (rule.preset == QLatin1String("weekly") ? 1 : 0);
}

// "every 2 weeks", "alle fünf Tage", "every single monday", "jeden 1. und 3. Montag": more than
// the plain rule. `at` is the word after "every".
bool hasInterval(const Vocabulary &v, const QStringList &words, int at)
{
    int next = at + 1;
    while (v.ands.contains(wordAt(words, next))) {
        next += 2;
    }
    return v.units.contains(bare(wordAt(words, next)));
}

// "every mondy", "every mon".
bool isNearlyADay(const Vocabulary &v, const QString &word)
{
    if (v.shortDays.contains(word)) {
        return true;
    }
    for (auto unit = v.units.constBegin(); unit != v.units.constEnd(); ++unit) {
        if (unit->weekday > 0 && QuickMatch::matchScore(word, unit.key(), false) >= kSameWord) {
            return true;
        }
    }
    return false;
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
    const Repeat unclear{Read::Unclear, index, 0, {}, 0, false};
    const auto unit = v.units.constFind(word);
    const bool isUnit = unit != v.units.constEnd();
    if (v.dayParts.contains(word) || (!isUnit && (isNearlyADay(v, word) || hasInterval(v, words, unitAt)))) {
        return unclear;
    }
    if (!isUnit || v.counted.contains(first)) {
        return {};
    }
    if (v.before.contains(wordAt(words, index - 1))) {
        return unclear;
    }
    return {Read::Rule, index, unitAt + 1 - index, unit->preset, unit->weekday, word != wordAt(words, unitAt)};
}

} // namespace

Repeat find(const QStringList &words, const QStringList &langs)
{
    const Vocabulary vocabulary = vocabularyFor(langs);
    const Units whole = wholeWordsFor(langs);
    Repeat found;
    for (int i = 0; i < words.size(); ++i) {
        const auto unit = whole.constFind(words.at(i));
        const Repeat repeat = unit != whole.constEnd() ? Repeat{Read::Rule, i, 1, unit->preset, unit->weekday, false}
                                                       : readAt(vocabulary, words, i);
        if (repeat.read == Read::Nothing) {
            continue;
        }
        // Two repetitions in one entry: neither is certain.
        if (repeat.read == Read::Unclear || found.read != Read::Nothing) {
            return {Read::Unclear, i, 0, {}, 0, false};
        }
        found = repeat;
    }
    // "every monday morning", also where "morgens" would read as tomorrow.
    const bool hasDayPart = vocabulary.dayParts.contains(bare(wordAt(words, found.index + found.count)));
    if (found.read == Read::Rule && (hasDayPart || namesOtherDays(vocabulary, words, found))) {
        return {Read::Unclear, found.index, 0, {}, 0, false};
    }
    return found;
}

bool isClear(const QStringList &rest, const Repeat &rule, const QStringList &langs)
{
    const Vocabulary v = vocabularyFor(langs);
    const int next = rule.index + rule.count;
    QStringList words;
    QStringList after;
    bool ruleFirst = true;
    for (int i = 0; i < rest.size(); ++i) {
        words.append(bare(QuickMatch::fold(rest.at(i))));
        if (rest.at(i).isEmpty()) {
            continue;
        }
        if (i >= next) {
            after.append(rest.at(i));
        } else {
            ruleFirst = false;
        }
    }
    if (!after.isEmpty() && !mayFollow(v, rule, after, ruleFirst, langs)) {
        return false;
    }

    for (int i = 0; i < words.size(); ++i) {
        const bool goesOn = ruleFirst && v.links.contains(words.at(i));
        if (!words.at(i).isEmpty() && (goesOn || mayLimit(v, rule, words, i))) {
            return false;
        }
    }
    return true;
}

QDate firstDay(int weekday, const QDate &from)
{
    return from.addDays((weekday - from.dayOfWeek() + kDaysPerWeek) % kDaysPerWeek);
}

}
