#pragma once

#include "tasklistmodel.h"

#include <QList>
#include <QString>

/**
 * What the command palette finds for a typed title: the matching tasks, best first, and
 * whether one of them already has that title.
 *
 *   "mull" ─► Müll (same) · Mülltonne (starts with) · Gelben Müll (word) · Vermüllt (inside)
 */
namespace TaskPalette
{
struct Result {
    QList<TaskEntry> tasks;
    bool exists = false; // tasks.first() is open and has the searched title
};

/** `title` is the typed text without its Quick Add tokens; empty finds nothing. Titles are
 *  compared without case and accents. A completed task never counts as the same title. */
Result search(const QList<TaskEntry> &tasks, const QString &title);
}
