#include "quickdates.h"

#include <QLocale>
#include <QRegularExpression>

namespace
{
constexpr int kNoon = 12;
constexpr int kCentury = 2000;
constexpr int kDaysPerWeek = 7;
// 29 February comes back after at most 8 years (1896, 1904; 2096, 2104).
constexpr int kLeapSearchYears = 8;
constexpr int kLeapYear = 2028; // has every day of a year
// "1/2", "3/4": up to this denominator a small number over a larger one is a share, not a day.
constexpr int kLastFraction = 4;
// in + number + unit
constexpr int kRelativeWords = 3;

enum class Order { DayFirst, MonthFirst };
enum class Unit { Day, Week, Month };

struct Fields {
    int year = 0; // 0 = not written
    int month = 0;
    int day = 0;
};

// How a language says "in 3 days", as one pattern over its words: number, then unit.
struct RelativePattern {
    const char *language;
    int words;
    QRegularExpression pattern;
};

const QList<RelativePattern> &relativePatterns()
{
    static const QList<RelativePattern> patterns = {
        {"en", kRelativeWords, QRegularExpression(QStringLiteral("^in (\\d{1,3}|an?|one) (?:(days?)|(weeks?)|(months?))$"))},
        {"de", kRelativeWords, QRegularExpression(QStringLiteral("^in (\\d{1,3}|einem|einer) (?:(tag|tagen?)|(wochen?)|(monat|monaten?))$"))},
        {"es", kRelativeWords, QRegularExpression(QStringLiteral("^en (\\d{1,3}|una?) (?:(dias?)|(semanas?)|(mes|meses))$"))},
        {"fr", kRelativeWords, QRegularExpression(QStringLiteral("^dans (\\d{1,3}|une?) (?:(jours?)|(semaines?)|(mois))$"))},
        {"ja", 1, QRegularExpression(QStringLiteral("^(\\d{1,3})(?:(日)|(週間)|([かヵヶカ]月))後$"))},
        {"zh", 1, QRegularExpression(QStringLiteral("^(\\d{1,3})(?:(天)|(周|週|星期)|([个個]月))[后後]$"))},
    };
    return patterns;
}

QString languageOf(const QString &locale)
{
    return locale.left(2).toLower();
}

// "24.12.," → "24.12."
QString withoutComma(QString word)
{
    while (word.endsWith(QLatin1Char(',')) || word.endsWith(QLatin1Char(';'))) {
        word.chop(1);
    }
    return word;
}

QDate movedBy(const QDate &today, Unit unit, int count)
{
    switch (unit) {
    case Unit::Day:
        return today.addDays(count);
    case Unit::Week:
        return today.addDays(count * kDaysPerWeek);
    case Unit::Month:
        return today.addMonths(count);
    }
    return today;
}

// "in 3 days" at words[index].
QuickDates::Hit relativeAt(const QStringList &words, int index, const QString &locale, const QDate &today)
{
    const QString language = languageOf(locale);
    for (const RelativePattern &entry : relativePatterns()) {
        // English is always understood, as in the rest of Quick Add.
        const QLatin1String spoken(entry.language);
        if ((spoken != language && spoken != QLatin1String("en")) || index + entry.words > words.size()) {
            continue;
        }
        const QString text = withoutComma(words.mid(index, entry.words).join(QLatin1Char(' ')));
        const QRegularExpressionMatch match = entry.pattern.match(text);
        if (!match.hasMatch()) {
            continue;
        }

        bool isNumber = false;
        const int number = match.captured(1).toInt(&isNumber);
        const int count = isNumber ? number : 1;
        const Unit unit = !match.captured(2).isEmpty() ? Unit::Day
            : !match.captured(3).isEmpty()             ? Unit::Week
                                                       : Unit::Month;
        return {entry.words, movedBy(today, unit, count)};
    }
    return {};
}

// A number after one of these is no due date: "version 3.4.", "since 24.12.".
bool namesNumber(QString word)
{
    static const QStringList kBefore = {
        // counted things
        QStringLiteral("version"), QStringLiteral("v"), QStringLiteral("ver"), QStringLiteral("release"),
        QStringLiteral("kapitel"), QStringLiteral("abschnitt"), QStringLiteral("punkt"), QStringLiteral("teil"),
        QStringLiteral("seite"), QStringLiteral("nr"), QStringLiteral("nummer"), QStringLiteral("paragraph"),
        QStringLiteral("chapter"), QStringLiteral("section"), QStringLiteral("part"), QStringLiteral("page"),
        QStringLiteral("no"), QStringLiteral("number"), QStringLiteral("capitulo"), QStringLiteral("seccion"),
        QStringLiteral("parte"), QStringLiteral("pagina"), QStringLiteral("chapitre"), QStringLiteral("partie"),
        // a day the task is about, not when it is due
        QStringLiteral("vom"), QStringLiteral("von"), QStringLiteral("seit"), QStringLiteral("from"),
        QStringLiteral("since"), QStringLiteral("of"), QStringLiteral("del"), QStringLiteral("desde"),
        QStringLiteral("du"), QStringLiteral("depuis"),
    };
    while (word.endsWith(QLatin1Char('.')) || word.endsWith(QLatin1Char(':'))) {
        word.chop(1);
    }
    return kBefore.contains(word);
}

Fields inOrder(Order order, int first, int second, int year)
{
    return order == Order::MonthFirst ? Fields{year, first, second} : Fields{year, second, first};
}

// "24/7" and "1/2" are no days, although 1 February can be written so ("01/02" is).
bool isShare(const QRegularExpressionMatch &match)
{
    const QString text = match.captured(0);
    return text == QLatin1String("24/7")
        || (text.size() == 3 && match.captured(1).toInt() < match.captured(2).toInt()
            && match.captured(2).toInt() <= kLastFraction);
}

// The system's short date, which Plasma sets apart from the language: "5/4" is 5 April with
// "dd/MM/yyyy". An ISO date (year first) says nothing about "5/4", there the language decides.
QString shortDateOf(const QuickDates::Reading &reading)
{
    const bool tells = !reading.shortDate.isEmpty() && !reading.shortDate.startsWith(QLatin1Char('y'));
    return tells ? reading.shortDate : QLocale(reading.locale).dateFormat(QLocale::ShortFormat);
}

/*
 * Day, month and year as the locale writes them; month 0 = not a date.
 *
 *   everywhere    2026-12-24  2026/12/24  24.12.2026
 *   dotted (de)   24.12.  24.12.26
 *   slashed (en, es, fr …)  12/24  12/24/26  12/24/2026, day first where the locale does so
 *   ja, zh        12月24日  2026年12月24日
 */
Fields fieldsOf(const QString &word, const QuickDates::Reading &reading)
{
    static const QRegularExpression kIso(QStringLiteral("^(\\d{4})([-/])(\\d{1,2})\\2(\\d{1,2})$"));
    static const QRegularExpression kDottedFull(QStringLiteral("^(\\d{1,2})\\.(\\d{1,2})\\.(\\d{4})\\.?$"));
    static const QRegularExpression kDotted(QStringLiteral("^(\\d{1,2})\\.(\\d{1,2})\\.(\\d{2})?$"));
    static const QRegularExpression kSlashed(QStringLiteral("^(\\d{1,2})/(\\d{1,2})(?:/(\\d{2}|\\d{4}))?$"));
    static const QRegularExpression kIdeographs(QStringLiteral("^(?:(\\d{4})年)?(\\d{1,2})月(\\d{1,2})[日号號]$"));

    QRegularExpressionMatch match = kIso.match(word);
    if (match.hasMatch()) {
        return {match.captured(1).toInt(), match.captured(3).toInt(), match.captured(4).toInt()};
    }
    match = kDottedFull.match(word);
    if (match.hasMatch()) {
        return inOrder(Order::DayFirst, match.captured(1).toInt(), match.captured(2).toInt(), match.captured(3).toInt());
    }

    const QString format = shortDateOf(reading);
    const Order order = format.indexOf(QLatin1Char('M')) < format.indexOf(QLatin1Char('d')) ? Order::MonthFirst
                                                                                            : Order::DayFirst;
    match = kDotted.match(word);
    if (match.hasMatch() && order == Order::DayFirst && format.contains(QLatin1Char('.'))) {
        return inOrder(order, match.captured(1).toInt(), match.captured(2).toInt(), match.captured(3).toInt());
    }
    match = kSlashed.match(word);
    if (match.hasMatch() && format.contains(QLatin1Char('/')) && !isShare(match)) {
        return inOrder(order, match.captured(1).toInt(), match.captured(2).toInt(), match.captured(3).toInt());
    }
    match = kIdeographs.match(word);
    const QString language = languageOf(reading.locale);
    if (match.hasMatch() && (language == QLatin1String("ja") || language == QLatin1String("zh"))) {
        return {match.captured(1).toInt(), match.captured(2).toInt(), match.captured(3).toInt()};
    }
    return {};
}

// The next such day from today on, or the written year's if it is still ahead.
QDate resolve(Fields fields, const QDate &today)
{
    if (fields.year == 0) {
        for (int year = today.year(); year <= today.year() + kLeapSearchYears; ++year) {
            const QDate date(year, fields.month, fields.day);
            if (date.isValid() && date >= today) {
                return date;
            }
        }
        return {};
    }

    if (fields.year < 100) {
        fields.year += kCentury;
        // Two digits only for this year and the next: "6.6.30" is a version, not 2030.
        if (fields.year > today.year() + 1) {
            return {};
        }
    }
    const QDate date(fields.year, fields.month, fields.day);
    return date.isValid() && date >= today ? date : QDate();
}

QDate writtenDate(const QString &word, const QuickDates::Reading &reading, const QDate &today)
{
    const Fields fields = fieldsOf(withoutComma(word), reading);
    return fields.month == 0 ? QDate() : resolve(fields, today);
}

// Is `word` the name of that day of the week, "thu" or "donnerstag"?
bool isDayName(QString word, int dayOfWeek, const QString &locale)
{
    word = withoutComma(word);
    if (word.endsWith(QLatin1Char('.'))) {
        word.chop(1);
    }
    // Accents and dots, which the folded words lack: "mié." → "mie".
    static const QRegularExpression kNoLetters(QStringLiteral("[\\p{Mn}.]"));
    for (const QLocale &spoken : {QLocale(locale), QLocale(QLocale::English)}) {
        for (const QLocale::FormatType length : {QLocale::LongFormat, QLocale::ShortFormat}) {
            QString name = spoken.dayName(dayOfWeek, length).toLower().normalized(QString::NormalizationForm_D);
            name.remove(kNoLetters);
            if (!name.isEmpty() && word == name) {
                return true;
            }
        }
    }
    return false;
}

// "vom 24.12. bis 27.12.", "vom 24. bis zum 27.12.": the end of a span is no due date. Its
// start may be past or a bare day after "vom"; without such a word it must be a day ahead, or
// the version in "Kernel 6.6.30 bis 27.12." would be one.
bool endsSpan(const QStringList &words, int index, const QuickDates::Reading &reading, const QDate &today)
{
    static const QStringList kTo = {
        QStringLiteral("bis"), QStringLiteral("to"), QStringLiteral("until"), QStringLiteral("till"),
        QStringLiteral("al"), QStringLiteral("a"), QStringLiteral("hasta"), QStringLiteral("au"),
        QStringLiteral("through"), QStringLiteral("thru"), QStringLiteral("-"), QStringLiteral("–"),
    };
    static const QStringList kFrom = {
        QStringLiteral("vom"), QStringLiteral("von"), QStringLiteral("from"), QStringLiteral("del"),
        QStringLiteral("desde"), QStringLiteral("du"),
    };
    static const QRegularExpression kBareDay(QStringLiteral("^\\d{1,2}\\.$"));

    const bool upToThe = index >= 1 && words.at(index - 1) == QLatin1String("zum");
    const int to = index - (upToThe ? 2 : 1);
    if (to < 1 || !kTo.contains(words.at(to))) {
        return false;
    }

    const QString start = withoutComma(words.at(to - 1));
    if (to < 2 || !kFrom.contains(words.at(to - 2))) {
        return writtenDate(start, reading, today).isValid();
    }
    if (kBareDay.match(start).hasMatch()) {
        return true;
    }
    const Fields fields = fieldsOf(start, reading);
    return fields.month > 0 && QDate::isValid(fields.year > 0 ? fields.year : kLeapYear, fields.month, fields.day);
}
}

QuickDates::Hit QuickDates::dateAt(const QStringList &words, int index, const Reading &reading, const QDate &today)
{
    if (words.at(index).isEmpty()) {
        return {};
    }
    const Hit relative = relativeAt(words, index, reading.locale, today);
    if (relative.count > 0) {
        return relative;
    }
    if (index > 0 && (namesNumber(words.at(index - 1)) || endsSpan(words, index, reading, today))) {
        return {};
    }

    const QDate date = writtenDate(words.at(index), reading, today);
    if (date.isValid()) {
        // Still there although it fits: refused above, "since Thursday 12/24".
        const bool refused = index > 0 && isDayName(words.at(index - 1), date.dayOfWeek(), reading.locale);
        return refused ? Hit{} : Hit{1, date};
    }

    // "Thursday 12/24": the day's own name belongs to the date; another day's stays in the title.
    if (index + 1 >= words.size()) {
        return {};
    }
    const QDate next = writtenDate(words.at(index + 1), reading, today);
    if (next.isValid() && isDayName(words.at(index), next.dayOfWeek(), reading.locale)) {
        return {2, next};
    }
    return {};
}

QTime QuickDates::timeOf(const QString &word)
{
    static const QRegularExpression withH(QStringLiteral(R"(^(\d{1,2})h(\d{2})$)"),
                                          QRegularExpression::CaseInsensitiveOption);
    const QRegularExpressionMatch h = withH.match(word);
    if (h.hasMatch()) {
        return QTime(h.captured(1).toInt(), h.captured(2).toInt());
    }

    static const QRegularExpression clock(QStringLiteral(R"(^(\d{1,2})(?::(\d{2}))?(am|pm|uhr|h)?$)"),
                                          QRegularExpression::CaseInsensitiveOption);
    const QRegularExpressionMatch m = clock.match(word);
    const QString suffix = m.captured(3).toLower();
    if (!m.hasMatch() || (m.captured(2).isEmpty() && suffix.isEmpty())) {
        return QTime();
    }
    // QTime is invalid for 25:00 and 12:60.
    const int hour = m.captured(1).toInt();
    const int minute = m.captured(2).toInt();
    if (suffix != QLatin1String("am") && suffix != QLatin1String("pm")) {
        return QTime(hour, minute);
    }
    if (hour < 1 || hour > kNoon) {
        return QTime();
    }
    // 12am is midnight, 12pm noon.
    return QTime(hour % kNoon + (suffix == QLatin1String("pm") ? kNoon : 0), minute);
}
