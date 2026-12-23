#pragma once

#include <KCalendarCore/Todo>

#include <QStringList>
#include <QVariantList>

/**
 * Merges a task that was changed in two places at once, field by field.
 *
 *   base (before) ──┬── user   (Kurrent's edit)          only one side changed it → that side
 *                   └── server (another program's edit)  both, differently        → clash
 *
 * The result starts as the server's version, so whatever Kurrent does not know stays as it is.
 */
namespace TaskMerge
{
struct Result {
    KCalendarCore::Todo::Ptr merged;
    /// Fields to ask the user about: key, label, baseValue, userValue, serverValue. `merged` holds
    /// the server's value of them.
    QVariantList clashes;
    /// The user's version, to take the answers from. Its alarms include the server's other ones.
    KCalendarCore::Todo::Ptr mine;
    /// `merged` holds something of the user the server does not have.
    bool keepsMine = false;
};

Result merge(const KCalendarCore::Todo::Ptr &base, const KCalendarCore::Todo::Ptr &user,
             const KCalendarCore::Todo::Ptr &server);

/// Writes the value `from` has in the field `key` of a clash into `to`.
void copy(const QString &key, const KCalendarCore::Todo::Ptr &to, const KCalendarCore::Todo::Ptr &from);
/// The same for all fields answered with `from`; both dates, if one alone ended the task before its start.
void take(const QStringList &keys, const KCalendarCore::Todo::Ptr &to, const KCalendarCore::Todo::Ptr &from);
bool same(const QString &key, const KCalendarCore::Todo::Ptr &a, const KCalendarCore::Todo::Ptr &b);
}
