#include "quicksuggest.h"

#include "quickmatch.h"

#include <QSet>

#include <algorithm>

namespace QuickSuggest
{
using namespace QuickMatch;
using namespace TaskLogic;

namespace {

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

} // namespace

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

}
