#include "quickmatch.h"

#include <QVector>
#include <algorithm>

namespace QuickMatch
{
namespace {

QString langCode(const QString &uiLanguage)
{
    QString code = uiLanguage.trimmed().toLower();
    int cut = code.indexOf(QLatin1Char('_'));
    const int dash = code.indexOf(QLatin1Char('-'));
    if (cut < 0 || (dash >= 0 && dash < cut)) {
        cut = dash;
    }
    if (cut >= 0) {
        code = code.left(cut);
    }
    return code;
}

bool looksCjk(const QString &s)
{
    for (const QChar c : s) {
        if (c.unicode() >= 0x3040) {
            return true;
        }
    }
    return false;
}

int editDistance(const QString &a, const QString &b, int maxDist)
{
    const int n = a.size();
    const int m = b.size();
    if (qAbs(n - m) > maxDist) {
        return maxDist + 1;
    }
    if (n == 0) {
        return m;
    }
    if (m == 0) {
        return n;
    }

    QVector<int> prev2(m + 1, 0);
    QVector<int> prev(m + 1);
    QVector<int> cur(m + 1);
    for (int j = 0; j <= m; ++j) {
        prev[j] = j;
    }
    for (int i = 1; i <= n; ++i) {
        cur[0] = i;
        int rowMin = cur[0];
        for (int j = 1; j <= m; ++j) {
            const int cost = a.at(i - 1) == b.at(j - 1) ? 0 : 1;
            cur[j] = std::min({prev[j] + 1, cur[j - 1] + 1, prev[j - 1] + cost});
            if (i > 1 && j > 1 && a.at(i - 1) == b.at(j - 2) && a.at(i - 2) == b.at(j - 1)) {
                cur[j] = std::min(cur[j], prev2[j - 2] + 1);
            }
            rowMin = std::min(rowMin, cur[j]);
        }
        if (rowMin > maxDist) {
            return maxDist + 1;
        }
        prev2.swap(prev);
        prev.swap(cur);
    }
    return prev[m];
}

int maxTypoDistance(const QString &query, bool prefixed)
{
    if (looksCjk(query)) {
        return 0;
    }
    if (query.size() >= 8) {
        return 2;
    }
    if (query.size() >= 5) {
        return 1;
    }
    if (prefixed && query.size() >= 3) {
        return 1;
    }
    return 0;
}

} // namespace

QStringList activeLangs(const QString &uiLanguage)
{
    QStringList langs;
    langs.append(QStringLiteral("en"));
    const QString code = langCode(uiLanguage);
    if (!code.isEmpty() && code != QLatin1String("en") && !langs.contains(code)) {
        langs.append(code);
    }
    return langs;
}

QString fold(const QString &input)
{
    QString decomposed = input.trimmed().toLower().normalized(QString::NormalizationForm_D);
    QString out;
    out.reserve(decomposed.size());
    for (const QChar c : decomposed) {
        const QChar::Category cat = c.category();
        if (cat == QChar::Mark_NonSpacing || cat == QChar::Mark_SpacingCombining || cat == QChar::Mark_Enclosing) {
            continue;
        }
        if (c == QLatin1Char('\'') || c == QChar(0x2019) || c == QChar(0x00B4)) {
            continue;
        }
        if (c == QChar(0x00DF)) {
            out += QLatin1String("ss");
            continue;
        }
        out += c;
    }
    return out;
}

int matchScore(const QString &query, const QString &candidate, bool allowPrefix, bool prefixed)
{
    if (query.isEmpty() || candidate.isEmpty()) {
        return -1;
    }
    if (query == candidate) {
        return 4000;
    }
    if (allowPrefix && candidate.startsWith(query)) {
        return 3000 - (candidate.size() - query.size());
    }
    const int maxDist = maxTypoDistance(query, prefixed);
    if (maxDist <= 0) {
        return -1;
    }
    const int dist = editDistance(query, candidate, maxDist);
    if (dist > maxDist) {
        return -1;
    }
    return 2500 - dist * 80 - qAbs(candidate.size() - query.size());
}

}
