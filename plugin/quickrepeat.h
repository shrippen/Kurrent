#pragma once

#include <QDate>
#include <QString>
#include <QStringList>

/**
 * "every Monday", "jeden Monat", "tous les jours" in a quick entry. Pure functions.
 *
 *   "every monday"        ─► weekly, due the next Monday
 *   "jeden Kunden anrufen" ─► nothing, a title
 *   "every 2 weeks"        ─► unclear, the whole entry keeps its dates in the title
 *
 * Only what the editor's "Repeat" can show and every calendar program reads: a plain daily,
 * weekly, monthly or yearly rule.
 */
namespace QuickRepeat
{

enum class Read {
    Nothing,
    Rule,
    /** It repeats in a way that has no rule here: guessing one would save a wrong series. */
    Unclear,
};

struct Repeat {
    Read read = Read::Nothing;
    int index = 0;
    int count = 0;
    /** "daily", "weekly", "monthly", "yearly" as TaskCalendar::applyRecurrencePreset takes it. */
    QString preset;
    /** 1 = Monday … 7 = Sunday, 0 = none named. */
    int weekday = 0;
    /** A comma or colon ends it: "chaque lundi: …". */
    bool closed = false;
};

/** `words` are folded (quickmatch.h); an empty word is one another part of the entry took. */
Repeat find(const QStringList &words, const QStringList &langs);

/**
 * Does the rest of the entry leave no doubt about the series? `rest` holds the words as typed,
 * empty where a part of the entry (rule, day, time, label …) is read.
 *
 *   TITLE rule    "Müll jeden Montag 4.1. 18:00"    after the rule nothing else may stand
 *   rule TITLE    "every Monday take out the bins"  no word that could go on with the rule
 *
 * Everything else ("… every Monday odd weeks") stays a title, whatever the word means.
 */
bool isClear(const QStringList &rest, const Repeat &rule, const QStringList &langs);

/** The first `weekday` from `from` on. */
QDate firstDay(int weekday, const QDate &from);

}
