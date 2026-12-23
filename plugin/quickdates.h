#pragma once

#include <QDate>
#include <QStringList>
#include <QTime>

/**
 * Written dates and times in a quick entry: "24.12.", "12/24", "2026-12-24", "in 3 days", "3日後".
 * Pure functions; the day names and words ("tomorrow", "next monday") stay in quickadd.cpp.
 *
 *   "12/11"  en_US ─► 11 December      en_GB ─► 12 November     de ─► no date
 *   "3.4."   de    ─► 3 April          en    ─► no date
 *
 * What is only maybe a date stays in the title: "Version 2.1", "24/7", "since 3.4.", a date
 * with a year that has passed.
 */
namespace QuickDates
{

struct Hit {
    /** Words the date takes, 0 = no date here. */
    int count = 0;
    QDate date;
};

/** How the entry is read. */
struct Reading {
    /** "de_DE": the words. */
    QString locale;
    /** The system's short date, "dd.MM.yy": order and separator. Empty = the locale's. */
    QString shortDate;
};

/**
 * The date that starts at words[index]. `words` are folded (lower case, no accents), an empty
 * word is one another part of the entry already took.
 */
Hit dateAt(const QStringList &words, int index, const Reading &reading, const QDate &today);

/** "18:00", "6pm", "18uhr", "18h30"; invalid for anything else, also for a bare number. */
QTime timeOf(const QString &word);

}
