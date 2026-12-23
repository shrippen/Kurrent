#pragma once

#include <QString>
#include <QStringList>

/**
 * How the quick entry compares words: without case and accents, with room for typos.
 *
 *   fold("Nächste") ─► "nachste"      matchScore("tomorow", "tomorrow", …) ─► still a hit
 */
namespace QuickMatch
{

/** The languages an entry is read in: English and that of the interface ("de_DE" ─► en, de). */
QStringList activeLangs(const QString &uiLanguage);

QString fold(const QString &input);

/** -1 = no match, 4000 = equal. Short words allow no typo; `prefixed` (after #, @, !) allows more. */
int matchScore(const QString &query, const QString &candidate, bool allowPrefix, bool prefixed = false);

}
