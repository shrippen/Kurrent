#include "screens.h"

#include <QStringList>

namespace Screens
{

namespace
{

// SGR colours close to Kante's roles on a dark terminal.
const QString kReset = QStringLiteral("\x1b[0m");
const QString kBold = QStringLiteral("\x1b[1m");
const QString kDim = QStringLiteral("\x1b[2m");
const QString kPrimary = QStringLiteral("\x1b[33m");
const QString kFocus = QStringLiteral("\x1b[36m");
const QString kDanger = QStringLiteral("\x1b[31m");
const QString kInverse = QStringLiteral("\x1b[7m");

constexpr int kDueWidth = 14; // "seit 23 Tagen"
constexpr int kProjectWidth = 16;
constexpr int kChrome = 4; // header, rule, input or message, keys

// Code points a terminal draws two columns wide (Unicode "East Asian Wide", in blocks).
struct Range {
    char32_t first;
    char32_t last;
};
constexpr Range kWide[] = {
    {0x1100, 0x115F}, // Hangul letters
    // Signs drawn as emoji: ⌚ ⏰ ☔ ⚡ ⛔ ✅ ❌ ⭐ …
    {0x231A, 0x231B},
    {0x23E9, 0x23EC},
    {0x23F0, 0x23F0},
    {0x23F3, 0x23F3},
    {0x25FD, 0x25FE},
    {0x2614, 0x2615},
    {0x2648, 0x2653},
    {0x267F, 0x267F},
    {0x2693, 0x2693},
    {0x26A1, 0x26A1},
    {0x26AA, 0x26AB},
    {0x26BD, 0x26BE},
    {0x26C4, 0x26C5},
    {0x26CE, 0x26CE},
    {0x26D4, 0x26D4},
    {0x26EA, 0x26EA},
    {0x26F2, 0x26F3},
    {0x26F5, 0x26F5},
    {0x26FA, 0x26FA},
    {0x26FD, 0x26FD},
    {0x2705, 0x2705},
    {0x270A, 0x270B},
    {0x2728, 0x2728},
    {0x274C, 0x274C},
    {0x274E, 0x274E},
    {0x2753, 0x2755},
    {0x2757, 0x2757},
    {0x2795, 0x2797},
    {0x27B0, 0x27B0},
    {0x27BF, 0x27BF},
    {0x2B1B, 0x2B1C},
    {0x2B50, 0x2B50},
    {0x2B55, 0x2B55},
    {0x2E80, 0xA4CF}, // CJK signs, kana, ideographs
    {0xAC00, 0xD7A3}, // Hangul syllables
    {0xF900, 0xFAFF}, // CJK compatibility
    {0xFE30, 0xFE6F},
    {0xFF00, 0xFF60}, // fullwidth forms
    {0xFFE0, 0xFFE6},
    {0x1F300, 0x1FAFF}, // emoji
    {0x20000, 0x3FFFD}, // rare ideographs
};

int cellsOf(char32_t code)
{
    for (const Range &range : kWide) {
        if (code >= range.first && code <= range.last) {
            return 2;
        }
    }
    return 1;
}

// The longest start of `text` that fits `width` columns.
QString startOf(const QString &text, int width)
{
    QString start;
    int used = 0;
    const QList<uint> codes = text.toUcs4();
    for (const uint code : codes) {
        const char32_t c = code;
        used += cellsOf(c);
        if (used > width) {
            break;
        }
        start += QString::fromUcs4(&c, 1);
    }
    return start;
}

QString paint(const QString &style, const QString &text)
{
    return style + text + kReset;
}

QString header(const QString &title, const QString &status, int width)
{
    // The state stays whole, a long date is cut.
    const int left = qMax(0, width - cells(status) - 1);
    return paint(kBold + kPrimary, fit(QStringLiteral("KURRENT · ") + title, left)) + QLatin1Char(' ') + paint(kDim, status);
}

QString rule(int width)
{
    return paint(kDim, QString(qMax(0, width), QChar(0x2500)));
}

QString dueStyle(Row::Due due)
{
    switch (due) {
    case Row::Due::Overdue:
        return kDanger;
    case Row::Due::Today:
        return kPrimary;
    default:
        return kDim;
    }
}

// "[ ] Rohschnitt Folge 4          Harbour Lights   ", then the due label ("seit 23 Tagen").
QString rowStart(const Row &row, int width)
{
    const QString indent(row.indent * 2, QLatin1Char(' '));
    // "[ ] " + title + "  " + project + " " + due
    const int titleWidth = qMax(8, width - kDueWidth - kProjectWidth - 7 - int(indent.size()));
    return QStringLiteral("[ ] ") + indent + fit(row.title, titleWidth) + QStringLiteral("  ")
        + fit(row.project, kProjectWidth) + QStringLiteral(" ");
}

// Words of `text` in lines of at most `width` columns; a longer word (Japanese has no spaces) is split.
QStringList wrap(const QString &text, int width)
{
    QStringList lines;
    QString line;
    const QStringList words = text.split(QLatin1Char(' '), Qt::SkipEmptyParts);
    for (QString word : words) {
        if (!line.isEmpty() && cells(line) + 1 + cells(word) > width) {
            lines.append(line);
            line.clear();
        }
        while (cells(word) > width) {
            const QString start = startOf(word, width);
            lines.append(start);
            word.remove(0, start.size());
        }
        line += (line.isEmpty() ? QString() : QStringLiteral(" ")) + word;
    }
    if (!line.isEmpty()) {
        lines.append(line);
    }
    return lines;
}

QString centered(const QString &text, int width)
{
    const int left = qMax(0, (width - cells(text)) / 2);
    return QString(left, QLatin1Char(' ')) + text;
}

} // namespace

int cells(const QString &text)
{
    int sum = 0;
    const QList<uint> codes = text.toUcs4();
    for (const uint code : codes) {
        sum += cellsOf(code);
    }
    return sum;
}

QString fit(const QString &text, int width)
{
    if (width <= 0) {
        return QString();
    }
    // A wide character that no longer fits leaves one column to pad: "予算… ".
    const QString shown = cells(text) > width && width > 1 ? startOf(text, width - 1) + QChar(0x2026)
                                                           : startOf(text, width);
    return shown + QString(width - cells(shown), QLatin1Char(' '));
}

QString focusScreen(const FocusModel &model, const Size &size, const Words &words)
{
    const int w = size.columns;

    // All body lines first, each remembering whether it is the selected row.
    struct Line {
        QString text;
        bool selected = false;
    };
    QList<Line> body;
    int index = 0;
    const auto section = [&](const QString &name, const QList<Row> &rows) {
        body.append({QString(), false});
        body.append({paint(kBold + kPrimary, name.toUpper()) + QStringLiteral(" ")
                         + paint(kDim, QString::number(rows.size())), false});
        for (const Row &row : rows) {
            const bool selected = index == model.selected;
            const QString start = rowStart(row, w);
            const QString due = fit(row.dueLabel, kDueWidth);
            body.append({selected ? paint(kInverse, start + due) : start + paint(dueStyle(row.due), due), selected});
            ++index;
        }
    };
    section(words.now, model.now);
    section(words.soon, model.soon);
    section(words.someday, model.someday);
    if (index == 0) {
        body.append({paint(kDim, words.empty), false});
    }

    // Scroll so the selected row stays on screen.
    const int room = qMax(1, size.rows - kChrome);
    int first = 0;
    for (int i = 0; i < body.size(); ++i) {
        if (body.at(i).selected && i >= room) {
            first = i - room + 1;
        }
    }

    QStringList lines{header(model.title, model.status, w), rule(w)};
    for (int i = first; i < body.size() && lines.size() < room + 2; ++i) {
        lines.append(body.at(i).text);
    }
    while (lines.size() < size.rows - 2) {
        lines.append(QString());
    }

    if (!model.prompt.isEmpty()) {
        lines.append(paint(kFocus, model.prompt + QStringLiteral(" ")) + model.input + paint(kFocus, QStringLiteral("▌")));
    } else {
        lines.append(model.message.isEmpty() ? QString() : paint(kDanger, fit(model.message, w)));
    }
    lines.append(paint(kDim, fit(words.focusKeys, w)));
    return lines.join(QLatin1Char('\n'));
}

QString stackScreen(const StackModel &model, const Size &size, const Words &words)
{
    const int w = size.columns;
    QStringList lines{header(words.stackTitle, model.status, w), rule(w), QString()};

    if (model.count == 0) {
        lines.append(paint(kPrimary, centered(words.stackDone, w)));
    } else {
        // Progress, then the task large in the middle.
        QString bar;
        for (int i = 0; i < model.count; ++i) {
            bar += i <= model.position ? paint(kPrimary, QStringLiteral("■")) : paint(kDim, QStringLiteral("□"));
        }
        lines.append(bar + QStringLiteral("  ") + paint(kDim, QStringLiteral("%1 / %2").arg(model.position + 1).arg(model.count)));
        lines.append(QString());
        lines.append(QString());
        for (const QString &line : wrap(model.task.title, qMax(10, w - 8))) {
            lines.append(paint(kBold, centered(line, w)));
        }
        lines.append(paint(kDim, centered(model.task.project, w)));
        lines.append(paint(kDanger, centered(model.overdue, w)));
        lines.append(QString());
        lines.append(QString());
        const QStringList keys = words.stackKeys.split(QLatin1Char('|'));
        for (const QString &key : keys) {
            lines.append(paint(kFocus, centered(key, w)));
        }
    }

    while (lines.size() < size.rows - 1) {
        lines.append(QString());
    }
    lines.append(paint(kDim, fit(QStringLiteral("Esc"), w)));
    return lines.join(QLatin1Char('\n'));
}

} // namespace Screens
