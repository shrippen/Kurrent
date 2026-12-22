#include "taskpalette.h"

#include "quickmatch.h"

#include <QRegularExpression>

#include <algorithm>
#include <optional>
#include <tuple>

namespace TaskPalette
{
namespace
{
constexpr int kMaxMatches = 8;

/// Best first.
enum class Rank { Same, Prefix, Word, Inside };

struct Match {
    Rank rank = Rank::Inside;
    TaskEntry task;
};

QString folded(const QString &text)
{
    return QuickMatch::fold(text.simplified());
}

/// fold() drops every mark, also those that make another kana ("ぎ" ─► "き").
QString kanaOf(const QString &text)
{
    static const QRegularExpression kOther(QStringLiteral("[^\\x{3040}-\\x{30FF}]"));
    return text.normalized(QString::NormalizationForm_D).remove(kOther);
}

bool startsWord(const QString &title, const QString &query)
{
    for (int at = title.indexOf(query, 1); at > 0; at = title.indexOf(query, at + 1)) {
        if (!title.at(at - 1).isLetterOrNumber()) {
            return true;
        }
    }
    return false;
}

std::optional<Rank> rankOf(const TaskEntry &task, const QString &query, const QString &kana)
{
    const QString title = folded(task.summary);
    if (title == query) {
        // Done is done: typing the title again is a new task.
        return task.completed || kanaOf(task.summary) != kana ? Rank::Prefix : Rank::Same;
    }
    if (title.startsWith(query)) {
        return Rank::Prefix;
    }
    if (startsWord(title, query)) {
        return Rank::Word;
    }
    if (title.contains(query)) {
        return Rank::Inside;
    }
    return std::nullopt;
}

/// By rank, then what is due first (undated last), then title; the id keeps ties stable.
bool before(const Match &a, const Match &b)
{
    const bool undatedA = !a.task.dueDate.isValid();
    const bool undatedB = !b.task.dueDate.isValid();
    if (std::tie(a.rank, undatedA, a.task.dueDate) != std::tie(b.rank, undatedB, b.task.dueDate)) {
        return std::tie(a.rank, undatedA, a.task.dueDate) < std::tie(b.rank, undatedB, b.task.dueDate);
    }
    const int byTitle = a.task.summary.localeAwareCompare(b.task.summary);
    return byTitle != 0 ? byTitle < 0 : a.task.itemId < b.task.itemId;
}
}

Result search(const QList<TaskEntry> &tasks, const QString &title)
{
    Result result;
    const QString query = folded(title);
    if (query.isEmpty()) {
        return result;
    }

    const QString kana = kanaOf(title);
    QList<Match> matches;
    for (const TaskEntry &task : tasks) {
        const std::optional<Rank> rank = rankOf(task, query, kana);
        if (rank) {
            matches.append({*rank, task});
        }
    }
    std::sort(matches.begin(), matches.end(), before);

    result.exists = !matches.isEmpty() && matches.first().rank == Rank::Same;
    for (const Match &match : matches.mid(0, kMaxMatches)) {
        result.tasks.append(match.task);
    }
    return result;
}
}
