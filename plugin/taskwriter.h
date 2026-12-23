#pragma once

#include "sharedtasks.h"
#include "taskmerge.h"
#include "taskstore.h"

#include <KCalendarCore/Todo>

#include <QObject>
#include <QVariantList>
#include <QVariantMap>

#include <functional>

/**
 * The write path of one controller: hands each write of a task to the store,
 * keeps the optimistic state of the shared entry (syncing, inflight, queue,
 * rollback) and settles conflicts.
 *
 *   controller ── persist / submit ──> TaskWriter ── submit / fetch ──> store
 *        ▲                                │  ▲                            │
 *        └── finished (create, delete) ───┘  └──────── finished ──────────┘
 *
 * A conflict refetches the task and merges the user's edit into the server's
 * version (TaskMerge; three-way: last acknowledged, user, server). The result is
 * submitted again on the fresh revision; fields both sides changed differently
 * keep the server's value and go to the user (mergeConflictAvailable).
 */
class TaskWriter : public QObject
{
    Q_OBJECT

public:
    enum class SyncResult { Error, Ok };
    using Online = std::function<bool()>;

    TaskWriter(SharedTasks &shared, Online online, QObject *parent);

    AbstractTaskStore *store() const { return m_store; }
    /// Swaps the store (tests, demo); takes ownership of one without parent.
    void setStore(AbstractTaskStore *store);

    /// Writes `todo` as the new state of `item`; queued while a write is in flight.
    void persist(const Akonadi::Item &item, const KCalendarCore::Todo::Ptr &todo, qint64 moveToCollectionId = -1);
    /// A create, move or delete; its entry is prepared by the caller.
    void submit(const AbstractTaskStore::Request &request);
    /// Settles the entry after a store result (or a failed delete).
    void finishSync(qint64 itemId, SyncResult ok, const QString &errorString = {}, const Akonadi::Item &ackedItem = {});

    /// Fetches the task again, applies it and clears its conflict.
    void reload(qint64 itemId);
    void dismissConflict();
    /// Writes an editor's fields into the task. `opened`: the task as the editor showed it, or null.
    /// What changed elsewhere since then stays; the clashes are for askAbout() after the write.
    static TaskMerge::Result applyEdit(SharedTasks::Entry &cached, const QVariantMap &fields,
                                       const KCalendarCore::Todo::Ptr &opened);
    void askAbout(qint64 itemId, const TaskMerge::Result &merge);
    void resolveMergeConflict(const QVariantMap &resolution);
    /// Debug: shows the merge dialog for the first task with made-up changes.
    void simulateMergeConflict();

    qint64 conflictItemId() const { return m_conflictItemId; }
    QVariantList mergeFields() const { return m_pendingMergeFields; }

Q_SIGNALS:
    void error(const QString &message);
    void conflictItemIdChanged();
    void mergeConflictAvailable(QVariantList fields, qint64 itemId);
    /// A write finished while others of the same task are still in flight.
    void inflightChanged();
    /// Results of creates and deletes; the controller settles those (undo).
    void finished(const AbstractTaskStore::Result &result);

private:
    void onStoreFinished(const AbstractTaskStore::Result &result);
    void submitModify(SharedTasks::Entry &cached, qint64 moveToCollectionId);
    void autoResolveConflict(qint64 itemId);
    void refetchFailed(qint64 itemId);
    void applyFresh(qint64 itemId, const Akonadi::Item &freshItem);
    void settle(SharedTasks::Entry &cached);
    QVariantMap readable(QVariantMap clash) const;
    QString titleOf(const QString &uid) const;
    enum class Failure { Error, Conflict };
    void rollBack(SharedTasks::Entry &cached, qint64 itemId, const QString &errorString, Failure failure);
    void setConflict(qint64 itemId);
    void clearPendingMerge();

    SharedTasks &m_shared;
    Online m_online;
    AbstractTaskStore *m_store = nullptr;
    qint64 m_conflictItemId = -1;
    qint64 m_pendingMergeItemId = -1;
    QVariantList m_pendingMergeFields;
    // What one conflict asked: each answer refers to the task as that conflict showed it.
    struct Question {
        QStringList keys;
        KCalendarCore::Todo::Ptr mine;
        KCalendarCore::Todo::Ptr shown;
    };
    QList<Question> m_questions; // of m_pendingMergeItemId, oldest first
};
