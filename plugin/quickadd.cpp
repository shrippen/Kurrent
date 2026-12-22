#include "quickdates.h"
#include "quickmatch.h"
#include "quickrepeat.h"
#include "tasklogic.h"

#include <QSet>
#include <QVector>
#include <algorithm>
#include <cmath>

namespace TaskLogic
{
using namespace QuickMatch;

namespace {

// Quick-add tokenizer + fuzzy suggest.
//
//   "tomorrow 18:00 !high #work Buy milk"
//      |due|   |time| |pri| |label| |summary--------|
//
// Matching: fold accents → token at cursor → score project/label/phrase (quickmatch.h).

enum class DateKind {
    Today,
    Tomorrow,
    Yesterday,
    NextWeek,
    Tonight,
    Weekday,
};

struct DatePhrase {
    QString folded;
    QString insert;
    DateKind kind = DateKind::Today;
    int weekday = 0;
    bool nextOccurrence = false;
    int hour = -1;
};

struct PrioAlias {
    QString folded;
    QString insert;
    int priority = 0;
};

void addPhrase(QList<DatePhrase> &out, const QString &phrase, DateKind kind, int weekday = 0, bool nextOccurrence = false, int hour = -1)
{
    DatePhrase p;
    p.folded = fold(phrase);
    p.insert = phrase;
    p.kind = kind;
    p.weekday = weekday;
    p.nextOccurrence = nextOccurrence;
    p.hour = hour;
    if (!p.folded.isEmpty()) {
        out.append(p);
    }
}

QList<DatePhrase> datePhrasesFor(const QStringList &langs)
{
    QList<DatePhrase> out;
    auto has = [&](const char *code) {
        return langs.contains(QLatin1String(code));
    };

    addPhrase(out, QStringLiteral("today"), DateKind::Today);
    addPhrase(out, QStringLiteral("tomorrow"), DateKind::Tomorrow);
    addPhrase(out, QStringLiteral("yesterday"), DateKind::Yesterday);
    addPhrase(out, QStringLiteral("tonight"), DateKind::Tonight, 0, false, 20);
    addPhrase(out, QStringLiteral("next week"), DateKind::NextWeek);
    const QStringList enDays = {
        QStringLiteral("monday"), QStringLiteral("tuesday"), QStringLiteral("wednesday"),
        QStringLiteral("thursday"), QStringLiteral("friday"), QStringLiteral("saturday"),
        QStringLiteral("sunday"),
    };
    for (int i = 0; i < enDays.size(); ++i) {
        addPhrase(out, enDays.at(i), DateKind::Weekday, i + 1);
        addPhrase(out, QStringLiteral("next ") + enDays.at(i), DateKind::Weekday, i + 1, true);
    }

    if (has("de")) {
        addPhrase(out, QStringLiteral("heute"), DateKind::Today);
        addPhrase(out, QStringLiteral("morgen"), DateKind::Tomorrow);
        addPhrase(out, QStringLiteral("gestern"), DateKind::Yesterday);
        addPhrase(out, QStringLiteral("heute abend"), DateKind::Tonight, 0, false, 20);
        addPhrase(out, QStringLiteral("nächste woche"), DateKind::NextWeek);
        addPhrase(out, QStringLiteral("naechste woche"), DateKind::NextWeek);
        const QStringList deDays = {
            QStringLiteral("montag"), QStringLiteral("dienstag"), QStringLiteral("mittwoch"),
            QStringLiteral("donnerstag"), QStringLiteral("freitag"), QStringLiteral("samstag"),
            QStringLiteral("sonntag"),
        };
        for (int i = 0; i < deDays.size(); ++i) {
            addPhrase(out, deDays.at(i), DateKind::Weekday, i + 1);
            addPhrase(out, QStringLiteral("nächsten ") + deDays.at(i), DateKind::Weekday, i + 1, true);
            addPhrase(out, QStringLiteral("nächster ") + deDays.at(i), DateKind::Weekday, i + 1, true);
            addPhrase(out, QStringLiteral("nächste ") + deDays.at(i), DateKind::Weekday, i + 1, true);
        }
    }
    if (has("es")) {
        addPhrase(out, QStringLiteral("hoy"), DateKind::Today);
        addPhrase(out, QStringLiteral("mañana"), DateKind::Tomorrow);
        addPhrase(out, QStringLiteral("manana"), DateKind::Tomorrow);
        addPhrase(out, QStringLiteral("ayer"), DateKind::Yesterday);
        addPhrase(out, QStringLiteral("esta noche"), DateKind::Tonight, 0, false, 20);
        addPhrase(out, QStringLiteral("próxima semana"), DateKind::NextWeek);
        addPhrase(out, QStringLiteral("proxima semana"), DateKind::NextWeek);
        const QStringList esDays = {
            QStringLiteral("lunes"), QStringLiteral("martes"), QStringLiteral("miércoles"),
            QStringLiteral("jueves"), QStringLiteral("viernes"), QStringLiteral("sábado"),
            QStringLiteral("domingo"),
        };
        for (int i = 0; i < esDays.size(); ++i) {
            addPhrase(out, esDays.at(i), DateKind::Weekday, i + 1);
        }
    }
    if (has("fr")) {
        addPhrase(out, QStringLiteral("aujourd'hui"), DateKind::Today);
        addPhrase(out, QStringLiteral("demain"), DateKind::Tomorrow);
        addPhrase(out, QStringLiteral("hier"), DateKind::Yesterday);
        addPhrase(out, QStringLiteral("ce soir"), DateKind::Tonight, 0, false, 20);
        addPhrase(out, QStringLiteral("semaine prochaine"), DateKind::NextWeek);
        const QStringList frDays = {
            QStringLiteral("lundi"), QStringLiteral("mardi"), QStringLiteral("mercredi"),
            QStringLiteral("jeudi"), QStringLiteral("vendredi"), QStringLiteral("samedi"),
            QStringLiteral("dimanche"),
        };
        for (int i = 0; i < frDays.size(); ++i) {
            addPhrase(out, frDays.at(i), DateKind::Weekday, i + 1);
            addPhrase(out, frDays.at(i) + QStringLiteral(" prochain"), DateKind::Weekday, i + 1, true);
        }
    }
    if (has("ja")) {
        addPhrase(out, QStringLiteral("今日"), DateKind::Today);
        addPhrase(out, QStringLiteral("明日"), DateKind::Tomorrow);
        addPhrase(out, QStringLiteral("昨日"), DateKind::Yesterday);
        addPhrase(out, QStringLiteral("来週"), DateKind::NextWeek);
    }
    if (has("zh")) {
        addPhrase(out, QStringLiteral("今天"), DateKind::Today);
        addPhrase(out, QStringLiteral("明天"), DateKind::Tomorrow);
        addPhrase(out, QStringLiteral("昨天"), DateKind::Yesterday);
        addPhrase(out, QStringLiteral("下周"), DateKind::NextWeek);
        addPhrase(out, QStringLiteral("下週"), DateKind::NextWeek);
    }
    return out;
}

QList<PrioAlias> priorityAliasesFor(const QStringList &langs)
{
    QList<PrioAlias> out;
    auto add = [&](const QString &word, int priority) {
        PrioAlias a;
        a.folded = fold(word);
        a.insert = QLatin1Char('!') + word;
        a.priority = priority;
        out.append(a);
    };
    add(QStringLiteral("high"), 1);
    add(QStringLiteral("medium"), 5);
    add(QStringLiteral("med"), 5);
    add(QStringLiteral("low"), 9);
    add(QStringLiteral("none"), 0);
    if (langs.contains(QLatin1String("de"))) {
        add(QStringLiteral("hoch"), 1);
        add(QStringLiteral("mittel"), 5);
        add(QStringLiteral("niedrig"), 9);
        add(QStringLiteral("keine"), 0);
    }
    if (langs.contains(QLatin1String("es"))) {
        add(QStringLiteral("alta"), 1);
        add(QStringLiteral("media"), 5);
        add(QStringLiteral("baja"), 9);
    }
    if (langs.contains(QLatin1String("fr"))) {
        add(QStringLiteral("haute"), 1);
        add(QStringLiteral("moyenne"), 5);
        add(QStringLiteral("basse"), 9);
    }
    if (langs.contains(QLatin1String("ja"))) {
        add(QStringLiteral("高"), 1);
        add(QStringLiteral("中"), 5);
        add(QStringLiteral("低"), 9);
    }
    if (langs.contains(QLatin1String("zh"))) {
        add(QStringLiteral("高"), 1);
        add(QStringLiteral("中"), 5);
        add(QStringLiteral("低"), 9);
    }
    return out;
}

struct Tok {
    int start = 0;
    int length = 0;
    QString raw;
    QString folded;
    QChar prefix;
    bool used = false;
};

QList<Tok> tokenize(const QString &raw)
{
    QList<Tok> toks;
    int i = 0;
    const int n = raw.size();
    while (i < n) {
        while (i < n && raw.at(i).isSpace()) {
            ++i;
        }
        if (i >= n) {
            break;
        }
        const int start = i;
        while (i < n && !raw.at(i).isSpace()) {
            ++i;
        }
        Tok t;
        t.start = start;
        t.length = i - start;
        t.raw = raw.mid(start, t.length);
        t.prefix = QChar();
        QString body = t.raw;
        if (!body.isEmpty()) {
            const QChar first = body.at(0);
            if (first == QLatin1Char('!') || first == QLatin1Char('#') || first == QLatin1Char('@')) {
                t.prefix = first;
                body = body.mid(1);
            }
        }
        t.folded = fold(body);
        toks.append(t);
    }
    return toks;
}

QString joinFolded(const QList<Tok> &toks, int index, int count)
{
    QString s = toks.at(index).folded;
    for (int k = 1; k < count; ++k) {
        s += QLatin1Char(' ');
        s += toks.at(index + k).folded;
    }
    return s;
}

int spanLength(const QList<Tok> &toks, int index, int count)
{
    const Tok &last = toks.at(index + count - 1);
    return last.start + last.length - toks.at(index).start;
}

QDate applyDate(DateKind kind, int weekday, bool nextOccurrence, const QDate &today)
{
    switch (kind) {
    case DateKind::Today:
    case DateKind::Tonight:
        return today;
    case DateKind::Tomorrow:
        return today.addDays(1);
    case DateKind::Yesterday:
        return today.addDays(-1);
    case DateKind::NextWeek:
        return today.addDays(7);
    case DateKind::Weekday: {
        int diff = weekday - today.dayOfWeek();
        if (nextOccurrence) {
            if (diff <= 0) {
                diff += 7;
            }
        } else if (diff < 0) {
            diff += 7;
        }
        return today.addDays(diff);
    }
    }
    return today;
}

QString dateValue(DateKind kind, int weekday)
{
    switch (kind) {
    case DateKind::Today:
        return QStringLiteral("today");
    case DateKind::Tomorrow:
        return QStringLiteral("tomorrow");
    case DateKind::Yesterday:
        return QStringLiteral("yesterday");
    case DateKind::NextWeek:
        return QStringLiteral("nextweek");
    case DateKind::Tonight:
        return QStringLiteral("tonight");
    case DateKind::Weekday: {
        static const QStringList names = {
            QStringLiteral("monday"), QStringLiteral("tuesday"), QStringLiteral("wednesday"),
            QStringLiteral("thursday"), QStringLiteral("friday"), QStringLiteral("saturday"),
            QStringLiteral("sunday"),
        };
        if (weekday >= 1 && weekday <= 7) {
            return names.at(weekday - 1);
        }
        return QStringLiteral("weekday");
    }
    }
    return QStringLiteral("date");
}

QString canonicalPrioInsert(int priority, const QStringList &langs)
{
    if (priority <= 0) {
        if (langs.contains(QLatin1String("de"))) {
            return QStringLiteral("!keine");
        }
        return QStringLiteral("!none");
    }
    if (priority <= 3) {
        if (langs.contains(QLatin1String("de"))) {
            return QStringLiteral("!hoch");
        }
        return QStringLiteral("!high");
    }
    if (priority <= 6) {
        if (langs.contains(QLatin1String("de"))) {
            return QStringLiteral("!mittel");
        }
        return QStringLiteral("!medium");
    }
    if (langs.contains(QLatin1String("de"))) {
        return QStringLiteral("!niedrig");
    }
    return QStringLiteral("!low");
}

struct DateHit {
    const DatePhrase *phrase = nullptr;
    int score = -1;
};

DateHit bestDatePhrase(const QString &folded, const QList<DatePhrase> &phrases, bool allowPrefix)
{
    DateHit best;
    for (const DatePhrase &p : phrases) {
        const int score = matchScore(folded, p.folded, allowPrefix, false);
        if (score > best.score) {
            best.score = score;
            best.phrase = &p;
        }
    }
    return best;
}

struct PrioHit {
    const PrioAlias *alias = nullptr;
    int score = -1;
    int numeric = -1;
};

PrioHit bestPriority(const QString &folded, const QList<PrioAlias> &aliases, bool allowPrefix)
{
    PrioHit best;
    if (folded.size() == 1 && folded.at(0).isDigit()) {
        const int n = folded.toInt();
        if (n >= 1 && n <= 9) {
            best.numeric = n;
            best.score = 4000;
            return best;
        }
    }
    for (const PrioAlias &a : aliases) {
        const int score = matchScore(folded, a.folded, allowPrefix, true);
        if (score > best.score) {
            best.score = score;
            best.alias = &a;
        }
    }
    return best;
}

// What the entry says about the day; no spans = nothing.
struct DateRead {
    QDate date;
    int hour = -1; // "tonight" brings a time
    QList<QuickAddSpan> spans;
};

QuickAddSpan takeTokens(QList<Tok> &toks, int index, int count, const QString &kind, const QString &value)
{
    QuickAddSpan span;
    span.start = toks.at(index).start;
    span.length = spanLength(toks, index, count);
    span.kind = kind;
    span.value = value;
    for (int k = 0; k < count; ++k) {
        toks[index + k].used = true;
    }
    return span;
}

// The words nothing has taken yet; a taken one is empty.
QStringList freeWords(const QList<Tok> &toks)
{
    QStringList words;
    for (const Tok &tok : toks) {
        words.append(tok.used || tok.prefix.unicode() != 0 ? QString() : tok.folded);
    }
    return words;
}

// The first written date, "24.12." or "in 3 days".
DateRead readWrittenDate(QList<Tok> &toks, const QuickAddContext &ctx, const QDate &today)
{
    const QStringList words = freeWords(toks);
    for (int i = 0; i < words.size(); ++i) {
        const QuickDates::Hit hit = QuickDates::dateAt(words, i, {ctx.uiLanguage, ctx.shortDate}, today);
        if (hit.count > 0) {
            return {hit.date, -1, {takeTokens(toks, i, hit.count, QStringLiteral("date"), hit.date.toString(Qt::ISODate))}};
        }
    }
    return {};
}

// May the word become a date word? Not in a date or repetition that is read already: "dans une
// semaine" gets no "semaine prochaine".
bool isDateCandidate(QList<Tok> toks, int index, const QuickAddContext &ctx)
{
    if (toks.at(index).folded.size() < 2 || QuickDates::timeOf(toks.at(index).raw).isValid()) {
        return false;
    }
    const QuickRepeat::Repeat repeat = QuickRepeat::find(freeWords(toks), activeLangs(ctx.uiLanguage));
    if (index >= repeat.index && index < repeat.index + repeat.count) {
        return false;
    }
    readWrittenDate(toks, ctx, QDate::currentDate());
    return !toks.at(index).used;
}

bool isFree(const QList<Tok> &toks, int index, int count)
{
    for (int k = 0; k < count; ++k) {
        if (toks.at(index + k).used || toks.at(index + k).prefix.unicode() != 0) {
            return false;
        }
    }
    return true;
}

// Date words, the longest first: "next monday" before "monday". The last one read counts.
DateRead readDatePhrases(QList<Tok> &toks, const QList<DatePhrase> &phrases, const QDate &today)
{
    DateRead read;
    for (int count = 3; count >= 1; --count) {
        for (int i = 0; i + count <= toks.size(); ++i) {
            if (!isFree(toks, i, count)) {
                continue;
            }
            const DateHit hit = bestDatePhrase(joinFolded(toks, i, count), phrases, false);
            if (!hit.phrase || hit.score < 2000) {
                continue;
            }
            if (count == 1 && hit.phrase->folded.contains(QLatin1Char(' '))) {
                continue;
            }
            read.date = applyDate(hit.phrase->kind, hit.phrase->weekday, hit.phrase->nextOccurrence, today);
            if (hit.phrase->hour >= 0) {
                read.hour = hit.phrase->hour;
            }
            read.spans.append(takeTokens(toks, i, count, QStringLiteral("date"), dateValue(hit.phrase->kind, hit.phrase->weekday)));
        }
    }
    return read;
}

struct TimeRead {
    QTime time;
    QList<QuickAddSpan> spans;
};

// "18:00", "6pm", "18 uhr". The last one read counts.
TimeRead readTimes(QList<Tok> &toks, const QStringList &langs)
{
    TimeRead read;
    for (int i = 0; i < toks.size(); ++i) {
        const Tok &tok = toks.at(i);
        if (tok.used || tok.prefix.unicode() != 0) {
            continue;
        }
        const QTime parsed = QuickDates::timeOf(tok.raw);
        if (parsed.isValid()) {
            read.time = parsed;
            read.spans.append(takeTokens(toks, i, 1, QStringLiteral("time"), parsed.toString(QStringLiteral("HH:mm"))));
            continue;
        }
        if (i + 1 < toks.size() && !toks[i + 1].used && toks[i + 1].prefix.unicode() == 0) {
            const QString nextFold = toks[i + 1].folded;
            if ((nextFold == QLatin1String("uhr") || nextFold == QLatin1String("h")) && langs.contains(QLatin1String("de"))) {
                bool ok = false;
                const int hour = tok.folded.toInt(&ok);
                if (ok && hour >= 0 && hour <= 23) {
                    read.time = QTime(hour, 0);
                    read.spans.append(takeTokens(toks, i, 2, QStringLiteral("time"), read.time.toString(QStringLiteral("HH:mm"))));
                    ++i;
                }
            }
        }
    }
    return read;
}

// When a task is due and how it repeats. Invalid parts = not named.
struct When {
    QDate date;
    QTime time;
    QString recurrence;
    QList<QuickAddSpan> spans;
};

When readWhen(QList<Tok> &toks, const QuickAddContext &ctx, const QStringList &langs, const QList<DatePhrase> &phrases,
              const QDate &today, const QTime &now)
{
    When when;
    const QuickRepeat::Repeat repeat = QuickRepeat::find(freeWords(toks), langs);
    if (repeat.read == QuickRepeat::Read::Unclear) {
        return when;
    }
    const QList<Tok> untouched = toks;
    if (repeat.read == QuickRepeat::Read::Rule) {
        when.recurrence = repeat.preset;
        when.spans.append(takeTokens(toks, repeat.index, repeat.count, QStringLiteral("recurrence"), repeat.preset));
    }

    const TimeRead time = readTimes(toks, langs);
    // One date per entry: a written one ("24.12.") wins, other date words then stay in the title.
    DateRead date = readWrittenDate(toks, ctx, today);
    if (date.spans.isEmpty()) {
        date = readDatePhrases(toks, phrases, today);
    }
    when.spans += time.spans + date.spans;
    when.date = date.date;
    when.time = time.time;
    if (!when.time.isValid() && date.hour >= 0) {
        when.time = QTime(date.hour, 0);
    }
    if (repeat.weekday == 0) {
        return when;
    }

    // "every monday 24.12." on a Thursday: which one is meant is not certain.
    if (when.date.isValid() && when.date.dayOfWeek() != repeat.weekday) {
        toks = untouched;
        return {};
    }
    if (!when.date.isValid()) {
        const bool passed = when.time.isValid() && when.time < now;
        when.date = QuickRepeat::firstDay(repeat.weekday, passed ? today.addDays(1) : today);
    }
    return when;
}

int tokenAtCursor(const QList<Tok> &toks, const QString &raw, int cursor)
{
    cursor = qBound(0, cursor, raw.size());
    for (int i = 0; i < toks.size(); ++i) {
        const int end = toks.at(i).start + toks.at(i).length;
        if (cursor >= toks.at(i).start && cursor <= end) {
            return i;
        }
    }
    if (!toks.isEmpty() && cursor >= toks.last().start + toks.last().length) {
        if (cursor < raw.size() && raw.at(cursor - (cursor > 0 ? 1 : 0)).isSpace()) {
            return -1;
        }
    }
    return -1;
}

// How well a project or label fits what is typed; -1 = not at all.
int nameScore(const QString &query, const QString &name)
{
    const int score = matchScore(query, name, true, true);
    if (score >= 0) {
        return score;
    }
    if (query.isEmpty()) {
        return 1000;
    }
    return query.size() >= 2 && name.contains(query) ? 1500 - int(name.indexOf(query)) : -1;
}

constexpr int kMaxSuggestions = 8;

// The best few, by name where the score is equal.
QList<QuickAddSuggestion> best(QList<QuickAddSuggestion> items)
{
    std::sort(items.begin(), items.end(), [](const QuickAddSuggestion &a, const QuickAddSuggestion &b) {
        if (a.score != b.score) {
            return a.score > b.score;
        }
        return a.insertText.localeAwareCompare(b.insertText) < 0;
    });
    if (items.size() > kMaxSuggestions) {
        items = items.mid(0, kMaxSuggestions);
    }
    return items;
}

QList<QuickAddSuggestion> projectSuggestions(const QString &query, const QList<QuickAddProject> &projects, int tokenStart, int tokenEnd)
{
    QList<QuickAddSuggestion> items;
    const QString q = fold(query);
    for (const QuickAddProject &p : projects) {
        const QString nameFold = fold(p.name);
        const int score = nameScore(q, nameFold);
        if (score < 0) {
            continue;
        }
        QuickAddSuggestion s;
        s.kind = QStringLiteral("project");
        s.insertText = QLatin1Char('@') + p.name;
        s.value = QString::number(p.id);
        s.collectionId = p.id;
        s.tokenStart = tokenStart;
        s.tokenEnd = tokenEnd;
        s.score = score;
        items.append(s);
    }
    return best(items);
}

QList<QuickAddSuggestion> labelSuggestions(const QString &query, const QStringList &labels, int tokenStart, int tokenEnd)
{
    QList<QuickAddSuggestion> items;
    const QString q = fold(query);
    QSet<QString> seen;
    for (const QString &label : labels) {
        const QString nameFold = fold(label);
        const int score = nameScore(q, nameFold);
        if (score < 0) {
            continue;
        }
        seen.insert(nameFold);
        QuickAddSuggestion s;
        s.kind = QStringLiteral("label");
        s.insertText = QLatin1Char('#') + label;
        s.value = label;
        s.tokenStart = tokenStart;
        s.tokenEnd = tokenEnd;
        s.score = score;
        items.append(s);
    }
    if (!q.isEmpty() && !seen.contains(q)) {
        QuickAddSuggestion s;
        s.kind = QStringLiteral("label");
        s.insertText = QLatin1Char('#') + query;
        s.value = query;
        s.tokenStart = tokenStart;
        s.tokenEnd = tokenEnd;
        s.score = 500;
        items.append(s);
    }
    return best(items);
}

} // namespace

QuickAdd parseQuickAdd(const QString &raw, const QDate &today, const QTime &now)
{
    return parseQuickAdd(raw, today, now, QuickAddContext{});
}

QuickAdd parseQuickAdd(const QString &rawIn, const QDate &today, const QTime &now, const QuickAddContext &ctx)
{
    QuickAdd out;
    const QString raw = rawIn;
    const QString trimmed = raw.trimmed();
    if (trimmed.isEmpty()) {
        return out;
    }

    const QStringList langs = activeLangs(ctx.uiLanguage);
    const QList<DatePhrase> phrases = datePhrasesFor(langs);
    const QList<PrioAlias> prios = priorityAliasesFor(langs);
    QList<Tok> toks = tokenize(raw);

    auto markSpan = [&](int start, int length, const QString &kind, const QString &value) {
        QuickAddSpan span;
        span.start = start;
        span.length = length;
        span.kind = kind;
        span.value = value;
        out.spans.append(span);
    };

    for (Tok &tok : toks) {
        if (tok.prefix != QLatin1Char('!')) {
            continue;
        }
        const PrioHit hit = bestPriority(tok.folded, prios, false);
        if (hit.score >= 2000) {
            out.priority = hit.numeric >= 0 ? hit.numeric : hit.alias->priority;
            markSpan(tok.start, tok.length, QStringLiteral("priority"), QString::number(out.priority));
            tok.used = true;
        }
    }

    for (Tok &tok : toks) {
        if (tok.prefix != QLatin1Char('#')) {
            continue;
        }
        QString label = tok.raw.mid(1);
        int bestScore = -1;
        QString bestLabel;
        int ties = 0;
        for (const QString &known : ctx.labels) {
            const int score = matchScore(tok.folded, fold(known), false, true);
            if (score > bestScore) {
                bestScore = score;
                bestLabel = known;
                ties = 1;
            } else if (score == bestScore && score >= 0) {
                ++ties;
            }
        }
        if (bestScore >= 2000 && ties == 1) {
            label = bestLabel;
        }
        if (!label.isEmpty()) {
            out.labels.append(label);
            markSpan(tok.start, tok.length, QStringLiteral("label"), label);
            tok.used = true;
        }
    }

    for (Tok &tok : toks) {
        if (tok.prefix != QLatin1Char('@')) {
            continue;
        }
        int bestScore = -1;
        const QuickAddProject *best = nullptr;
        int ties = 0;
        for (const QuickAddProject &p : ctx.projects) {
            const int score = matchScore(tok.folded, fold(p.name), false, true);
            if (score > bestScore) {
                bestScore = score;
                best = &p;
                ties = 1;
            } else if (score == bestScore && score >= 0) {
                ++ties;
            }
        }
        if (best && bestScore >= 2000 && ties == 1) {
            out.collectionId = best->id;
            markSpan(tok.start, tok.length, QStringLiteral("project"), QString::number(best->id));
            tok.used = true;
        }
    }

    const When when = readWhen(toks, ctx, langs, phrases, today, now);
    out.spans.append(when.spans);
    out.recurrence = when.recurrence;

    QString summary;
    for (const Tok &tok : toks) {
        if (tok.used) {
            continue;
        }
        if (!summary.isEmpty()) {
            summary += QLatin1Char(' ');
        }
        summary += tok.raw;
    }
    out.summary = summary.simplified();

    if (when.date.isValid() || when.time.isValid()) {
        out.hasDue = true;
        out.hasDate = when.date.isValid();
        QDate dueDate = when.date;
        if (!out.hasDate) {
            dueDate = when.time < now ? today.addDays(1) : today;
        }
        out.allDay = !when.time.isValid();
        out.due = QDateTime(dueDate, out.allDay ? QTime(0, 0) : when.time);
    }
    return out;
}

void giveSeriesADay(QuickAdd &parsed, const QString &defaultDueMode, const QDate &today)
{
    if (parsed.recurrence.isEmpty() || parsed.hasDue) {
        return;
    }
    const QDateTime usual = defaultDueForMode(defaultDueMode, today);
    parsed.due = usual.isValid() ? usual : QDateTime(today, QTime(0, 0));
    parsed.hasDue = true;
    parsed.allDay = true;
}

QuickAddSuggestResult suggestQuickAdd(const QString &raw, int cursor, const QuickAddContext &ctx)
{
    QuickAddSuggestResult result;
    const QStringList langs = activeLangs(ctx.uiLanguage);
    const QList<DatePhrase> phrases = datePhrasesFor(langs);
    const QList<PrioAlias> prios = priorityAliasesFor(langs);
    const QList<Tok> toks = tokenize(raw);
    const int index = tokenAtCursor(toks, raw, cursor);
    if (index < 0) {
        return result;
    }

    const Tok &tok = toks.at(index);
    result.tokenStart = tok.start;
    result.tokenEnd = tok.start + tok.length;

    auto pushUnique = [&](QuickAddSuggestion s) {
        s.tokenStart = result.tokenStart;
        s.tokenEnd = result.tokenEnd;
        for (const QuickAddSuggestion &existing : result.items) {
            if (existing.kind == s.kind && existing.value == s.value) {
                return;
            }
        }
        result.items.append(s);
    };

    if (tok.prefix == QLatin1Char('@')) {
        result.items = projectSuggestions(tok.raw.mid(1), ctx.projects, result.tokenStart, result.tokenEnd);
        return result;
    }
    if (tok.prefix == QLatin1Char('#')) {
        result.items = labelSuggestions(tok.raw.mid(1), ctx.labels, result.tokenStart, result.tokenEnd);
        return result;
    }
    if (tok.prefix == QLatin1Char('!')) {
        QSet<int> seen;
        const PrioHit hit = bestPriority(tok.folded, prios, true);
        auto addPrio = [&](int priority, const QString &insert, int score) {
            if (seen.contains(priority)) {
                return;
            }
            seen.insert(priority);
            QuickAddSuggestion s;
            s.kind = QStringLiteral("priority");
            s.insertText = insert;
            s.value = QString::number(priority);
            s.priority = priority;
            s.score = score;
            pushUnique(s);
        };
        if (tok.folded.isEmpty()) {
            addPrio(1, canonicalPrioInsert(1, langs), 3000);
            addPrio(5, canonicalPrioInsert(5, langs), 2900);
            addPrio(9, canonicalPrioInsert(9, langs), 2800);
            addPrio(0, canonicalPrioInsert(0, langs), 2700);
        } else {
            if (hit.numeric >= 0) {
                addPrio(hit.numeric, QLatin1Char('!') + tok.folded, hit.score);
            }
            for (const PrioAlias &a : prios) {
                const int score = matchScore(tok.folded, a.folded, true, true);
                if (score >= 0) {
                    addPrio(a.priority, a.insert, score);
                }
            }
        }
        std::sort(result.items.begin(), result.items.end(), [](const QuickAddSuggestion &a, const QuickAddSuggestion &b) {
            return a.score > b.score;
        });
        return result;
    }

    if (!isDateCandidate(toks, index, ctx)) {
        return result;
    }

    for (const DatePhrase &p : phrases) {
        const int score = matchScore(tok.folded, p.folded, true, false);
        if (score < 0) {
            continue;
        }
        QuickAddSuggestion s;
        s.kind = QStringLiteral("date");
        s.insertText = p.insert;
        s.value = dateValue(p.kind, p.weekday);
        s.score = score;
        pushUnique(s);
    }

    std::sort(result.items.begin(), result.items.end(), [](const QuickAddSuggestion &a, const QuickAddSuggestion &b) {
        if (a.score != b.score) {
            return a.score > b.score;
        }
        return a.insertText.size() < b.insertText.size();
    });
    if (result.items.size() > kMaxSuggestions) {
        result.items = result.items.mid(0, kMaxSuggestions);
    }
    return result;
}

} // namespace TaskLogic
