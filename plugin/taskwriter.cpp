#include "taskwriter.h"

#include "akonadiloader.h"
#include "akonadiutil.h"
#include "akonaditaskstore.h"
#include "taskcalendar.h"

#include <functional>
#include <utility>

namespace
{
const QString kChoiceUser = QStringLiteral("user");
const QString kKeyField = QStringLiteral("key");
const QString kParentField = QStringLiteral("parent");

QString storeKindName(AbstractTaskStore::Kind kind)
{
    switch (kind) {
    case AbstractTaskStore::Kind::Create:
        return QStringLiteral("Create");
    case AbstractTaskStore::Kind::Modify:
        return QStringLiteral("Modify");
    case AbstractTaskStore::Kind::Move:
        return QStringLiteral("Move");
    case AbstractTaskStore::Kind::Delete:
        return QStringLiteral("Delete");
    }
    return QStringLiteral("Unknown");
}

// A store error that means "someone else changed the item since your revision".
bool isConflictError(const QString &errorString)
{
    return errorString.contains(QLatin1String("conflict"), Qt::CaseInsensitive)
           || errorString.contains(QLatin1String("Concurrent"), Qt::CaseInsensitive);
}

// The other list the task was to move to, or -1; the later choice counts.
qint64 pendingMove(const SharedTasks::Entry &cached)
{
    return cached.persistQueued && cached.persistQueuedMoveId > 0 ? cached.persistQueuedMoveId : cached.submittedMoveId;
}

// `now` with the user's value for `keys`. The answer refers to the task as it was shown; what
// changed since is kept.
KCalendarCore::Todo::Ptr withAnswer(const QStringList &keys, const KCalendarCore::Todo::Ptr &shown,
                                    const KCalendarCore::Todo::Ptr &user, const KCalendarCore::Todo::Ptr &now)
{
    const KCalendarCore::Todo::Ptr answer = cloneTodo(shown);
    TaskMerge::take(keys, answer, user);
    const TaskMerge::Result merge = TaskMerge::merge(shown, answer, now);
    QStringList changedSince;
    for (const QVariant &clash : merge.clashes) {
        changedSince.append(clash.toMap().value(kKeyField).toString());
    }
    TaskMerge::take(changedSince, merge.merged, merge.mine);
    return merge.merged;
}
}

TaskWriter::TaskWriter(SharedTasks &shared, Online online, QObject *parent)
    : QObject(parent)
    , m_shared(shared)
    , m_online(std::move(online))
{
    // Akonadi jobs go through the store; MemoryTaskStore swaps in for unit tests.
    m_store = new AkonadiTaskStore(this);
    connect(m_store, &AbstractTaskStore::finished, this, &TaskWriter::onStoreFinished);
}

void TaskWriter::setStore(AbstractTaskStore *store)
{
    if (!store || store == m_store) {
        return;
    }

    disconnect(m_store, &AbstractTaskStore::finished, this, &TaskWriter::onStoreFinished);
    if (m_store && m_store->parent() == this) {
        m_store->deleteLater();
    }
    m_store = store;
    if (m_store->parent() == nullptr) {
        m_store->setParent(this);
    }
    connect(m_store, &AbstractTaskStore::finished, this, &TaskWriter::onStoreFinished);
}

void TaskWriter::submit(const AbstractTaskStore::Request &request)
{
    m_store->submit(request);
}

void TaskWriter::onStoreFinished(const AbstractTaskStore::Result &result)
{
    logAkonadi(QStringLiteral("storeFinished kind=%1 clientId=%2 ok=%3 collection=%4 rev=%5 error=%6")
                   .arg(storeKindName(result.kind))
                   .arg(result.clientId)
                   .arg(result.ok)
                   .arg(result.collectionId)
                   .arg(result.item.isValid() ? result.item.revision() : -1)
                   .arg(result.errorString));

    if (result.kind == AbstractTaskStore::Kind::Modify || result.kind == AbstractTaskStore::Kind::Move) {
        finishSync(result.clientId, result.ok ? SyncResult::Ok : SyncResult::Error, result.errorString, result.item);
        return;
    }
    Q_EMIT finished(result);
}

void TaskWriter::finishSync(qint64 itemId, SyncResult ok, const QString &errorString, const Akonadi::Item &ackedItem)
{
    auto it = m_shared.tasks().find(itemId);
    if (it == m_shared.tasks().end()) {
        if (ok == SyncResult::Error && !errorString.isEmpty()) {
            logAkonadi(QStringLiteral("finishSync: missing cache itemId=%1 error=%2").arg(itemId).arg(errorString));
            Q_EMIT error(errorString);
        }
        return;
    }

    it->inflight = qMax(0, it->inflight - 1);
    if (it->inflight > 0) {
        logAkonadi(QStringLiteral("finishSync: still inflight itemId=%1 remaining=%2 ok=%3 error=%4")
                       .arg(itemId)
                       .arg(it->inflight)
                       .arg(ok == SyncResult::Ok)
                       .arg(errorString));
        if (ok == SyncResult::Error && !errorString.isEmpty()) {
            Q_EMIT error(errorString);
        }
        Q_EMIT inflightChanged();
        return;
    }

    if (ok == SyncResult::Error) {
        logAkonadi(QStringLiteral("finishSync: ROLLBACK itemId=%1 rev=%2 collection=%3 queued=%4 error=%5")
                       .arg(itemId)
                       .arg(it->item.revision())
                       .arg(it->item.parentCollection().id())
                       .arg(it->persistQueued)
                       .arg(errorString));

        // A conflict is merged, not rolled back: before the rollback clears submittedTodo.
        const bool isConflict = isConflictError(errorString);
        if (isConflict && it->submittedTodo) {
            logAkonadi(QStringLiteral("finishSync: conflict detected on itemId=%1, auto-resolving").arg(itemId));
            autoResolveConflict(itemId);
            return;
        }
        rollBack(*it, itemId, errorString, isConflict ? Failure::Conflict : Failure::Error);
        return;
    }

    if (ackedItem.revision() > 0) {
        it->item.setRevision(ackedItem.revision());
    }
    if (ackedItem.parentCollection().id() > 0) {
        it->item.setParentCollection(ackedItem.parentCollection());
    }
    if (it->submittedTodo) {
        it->revertTodo = it->submittedTodo;
        it->revertCollectionId = it->item.parentCollection().id();
    }
    it->submittedTodo.clear();

    if (it->persistQueued) {
        const qint64 moveId = it->persistQueuedMoveId;
        logAkonadi(QStringLiteral("finishSync: flush queued persist itemId=%1 moveTo=%2").arg(itemId).arg(moveId));
        it->persistQueued = false;
        it->persistQueuedMoveId = -1;
        persist(it->item, it->todo, moveId);
        return;
    }

    it->revertTodo.clear();
    it->revertCollectionId = -1;
    it->syncing = false;
    it->inflight = 0;
    m_shared.notifyTasksChanged();
}

// Roll back the optimistic edit to the last acknowledged snapshot.
void TaskWriter::rollBack(SharedTasks::Entry &cached, qint64 itemId, const QString &errorString, Failure failure)
{
    if (cached.revertTodo) {
        cached.todo = cached.revertTodo;
        cached.item.setPayload<KCalendarCore::Todo::Ptr>(cached.todo);
        if (cached.revertCollectionId > 0) {
            cached.item.setParentCollection(Akonadi::Collection(cached.revertCollectionId));
        }
    }
    cached.pendingDelete = false;
    cached.persistQueued = false;
    cached.persistQueuedMoveId = -1;
    cached.submittedTodo.clear();
    if (!errorString.isEmpty()) {
        Q_EMIT error(errorString);
    }
    if (failure == Failure::Conflict) {
        setConflict(itemId);
    }
    cached.revertTodo.clear();
    cached.revertCollectionId = -1;
    cached.syncing = false;
    cached.inflight = 0;
    m_shared.notifyTasksChanged();
}

void TaskWriter::persist(const Akonadi::Item &item, const KCalendarCore::Todo::Ptr &todo, qint64 moveToCollectionId)
{
    const qint64 itemId = item.id();
    if (itemId < 0 || !todo) {
        logAkonadi(QStringLiteral("persistTodo: skip invalid itemId=%1 hasTodo=%2").arg(itemId).arg(bool(todo)));
        return;
    }

    auto it = m_shared.tasks().find(itemId);
    if (it == m_shared.tasks().end()) {
        logAkonadi(QStringLiteral("persistTodo: skip, not in cache itemId=%1 summary=%2").arg(itemId).arg(todo->summary()));
        return;
    }

    it->todo = todo;
    it->item.setPayload<KCalendarCore::Todo::Ptr>(todo);
    it->syncing = true;
    m_shared.notifyTasksChanged();

    const bool online = m_online();
    if (it->inflight > 0) {
        it->persistQueued = true;
        it->persistQueuedMoveId = moveToCollectionId;
        logAkonadi(QStringLiteral("persistTodo: QUEUE while inflight itemId=%1 inflight=%2 rev=%3 collection=%4 akonadi=%5 moveTo=%6 summary=%7")
                       .arg(itemId)
                       .arg(it->inflight)
                       .arg(it->item.revision())
                       .arg(it->item.parentCollection().id())
                       .arg(online)
                       .arg(moveToCollectionId)
                       .arg(todo->summary()));
        return;
    }

    if (!online) {
        logAkonadi(QStringLiteral("persistTodo: SUBMIT while Akonadi offline itemId=%1 rev=%2 collection=%3 summary=%4")
                       .arg(itemId).arg(it->item.revision())
                       .arg(it->item.parentCollection().id()).arg(todo->summary()));
    }

    // Revision 0 makes the DAV resource send a modify without If-Match ETag, which the
    // server rejects (412). Fetch the item first for its real revision.
    if (online && it->item.revision() == 0) {
        logAkonadi(QStringLiteral("persistTodo: revision=0 for itemId=%1, refetching before submit").arg(itemId));
        // Counts as a write on its way: another edit waits, and what the fetch brings is merged.
        it->submittedTodo = cloneTodo(todo);
        it->submittedMoveId = moveToCollectionId;
        it->inflight = 1;
        m_store->fetch(it->item, this, [this, itemId](const Akonadi::Item &freshItem, const QString &error) {
            auto fresh = m_shared.tasks().find(itemId);
            if (fresh == m_shared.tasks().end()) {
                return;
            }
            if (error.isEmpty()) {
                applyFresh(itemId, freshItem);
                return;
            }
            // A failed fetch submits anyway; a conflict is settled by autoResolveConflict.
            submitModify(*fresh, pendingMove(*fresh));
        });
        return;
    }

    submitModify(*it, moveToCollectionId);
}

void TaskWriter::submitModify(SharedTasks::Entry &cached, qint64 moveToCollectionId)
{
    KCalendarCore::Todo::Ptr snapshot = cloneTodo(cached.todo);
    cached.submittedTodo = snapshot;
    cached.submittedMoveId = moveToCollectionId;
    cached.syncing = true;
    cached.inflight = 1;
    cached.persistQueued = false;

    Akonadi::Item modifiedItem = cached.item;
    modifiedItem.setPayload<KCalendarCore::Todo::Ptr>(snapshot);

    logAkonadi(QStringLiteral("submitModify itemId=%1 rev=%2 collection=%3 moveTo=%4 akonadi=%5 summary=%6")
                   .arg(cached.item.id())
                   .arg(modifiedItem.revision())
                   .arg(modifiedItem.parentCollection().id())
                   .arg(moveToCollectionId)
                   .arg(m_online())
                   .arg(snapshot ? snapshot->summary() : QString()));

    AbstractTaskStore::Request req;
    req.kind = AbstractTaskStore::Kind::Modify;
    req.clientId = cached.item.id();
    req.item = modifiedItem;
    req.moveAfterModifyId = moveToCollectionId;
    m_store->submit(req);
}

void TaskWriter::autoResolveConflict(qint64 itemId)
{
    auto it = m_shared.tasks().find(itemId);
    if (it == m_shared.tasks().end()) {
        return;
    }

    if (!it->submittedTodo) {
        logAkonadi(QStringLiteral("autoResolveConflict: no submittedTodo for itemId=%1, surfacing error").arg(itemId));
        it->syncing = false;
        it->inflight = 0;
        setConflict(itemId);
        m_shared.notifyTasksChanged();
        return;
    }

    // An edit made meanwhile waits like behind a write; it is merged too.
    it->inflight = 1;
    logAkonadi(QStringLiteral("autoResolveConflict: refetching itemId=%1 to reapply changes").arg(itemId));

    m_store->fetch(Akonadi::Item(itemId), this,
                   [this, itemId](const Akonadi::Item &freshItem, const QString &error) {
        if (error.isEmpty()) {
            applyFresh(itemId, freshItem);
            return;
        }

        logAkonadi(QStringLiteral("autoResolveConflict: refetch failed for itemId=%1, surfacing error").arg(itemId));
        refetchFailed(itemId);
    });
}

// The other version is unknown. An edit made meanwhile is tried anew: it holds the failed one, and
// another conflict merges both. revertTodo stays, as the base of that merge.
void TaskWriter::refetchFailed(qint64 itemId)
{
    auto it = m_shared.tasks().find(itemId);
    if (it != m_shared.tasks().end() && it->persistQueued) {
        const qint64 moveId = pendingMove(*it);
        it->persistQueuedMoveId = -1;
        submitModify(*it, moveId);
        return;
    }

    if (it != m_shared.tasks().end()) {
        it->submittedTodo.clear();
        it->syncing = false;
        it->inflight = 0;
    }
    setConflict(itemId);
    m_shared.notifyTasksChanged();
}

// Three-way merge of a conflict: base (last acknowledged), user (desired), server (fresh). What does
// not clash is saved at once; the user is asked about the rest.
void TaskWriter::applyFresh(qint64 itemId, const Akonadi::Item &freshItem)
{
    auto it = m_shared.tasks().find(itemId);
    if (it == m_shared.tasks().end()) {
        return;
    }

    const KCalendarCore::Todo::Ptr userTodo = cloneTodo(it->persistQueued ? it->todo : it->submittedTodo);
    const qint64 moveId = pendingMove(*it);
    const KCalendarCore::Todo::Ptr freshTodo = todoFromPayload(freshItem);
    const KCalendarCore::Todo::Ptr baseTodo = it->revertTodo ? it->revertTodo : freshTodo;

    TaskMerge::Result merge;
    if (freshTodo) {
        merge = TaskMerge::merge(baseTodo, userTodo, freshTodo);
    } else {
        merge.merged = userTodo;
        merge.keepsMine = true;
    }
    logAkonadi(QStringLiteral("autoResolveConflict: itemId=%1 fresh rev=%2 clashes=%3 keepsMine=%4")
                   .arg(itemId).arg(freshItem.revision()).arg(merge.clashes.size()).arg(merge.keepsMine));

    it->item = freshItem;
    it->todo = merge.merged;
    it->item.setPayload<KCalendarCore::Todo::Ptr>(merge.merged);
    it->revertTodo = freshTodo ? cloneTodo(freshTodo) : KCalendarCore::Todo::Ptr();
    it->revertCollectionId = freshItem.parentCollection().id();
    it->persistQueuedMoveId = -1;

    if (merge.keepsMine || moveId > 0) {
        submitModify(*it, moveId);
    } else {
        settle(*it);
    }
    if (!merge.clashes.isEmpty()) {
        askAbout(itemId, merge);
    }
}

// Nothing is on its way any more.
void TaskWriter::settle(SharedTasks::Entry &cached)
{
    cached.submittedTodo.clear();
    cached.revertTodo.clear();
    cached.revertCollectionId = -1;
    cached.persistQueued = false;
    cached.syncing = false;
    cached.inflight = 0;
    m_shared.notifyTasksChanged();
}

TaskMerge::Result TaskWriter::applyEdit(SharedTasks::Entry &cached, const QVariantMap &fields,
                                        const KCalendarCore::Todo::Ptr &opened)
{
    if (!opened || *opened == *cached.todo) {
        TaskCalendar::applyEditorFields(cached.todo, fields);
        return {};
    }

    const KCalendarCore::Todo::Ptr mine = cloneTodo(opened);
    TaskCalendar::applyEditorFields(mine, fields);
    const TaskMerge::Result merge = TaskMerge::merge(opened, mine, cached.todo);
    cached.todo = merge.merged;
    return merge;
}

// Questions still open for the same task stay, unless their field has changed since.
void TaskWriter::askAbout(qint64 itemId, const TaskMerge::Result &merge)
{
    Question latest{{}, merge.mine, cloneTodo(merge.merged)};
    QVariantList fields;
    for (const QVariant &clash : merge.clashes) {
        latest.keys.append(clash.toMap().value(kKeyField).toString());
        fields.append(readable(clash.toMap()));
    }

    QStringList open;
    QList<Question> questions;
    for (Question question : m_pendingMergeItemId == itemId ? std::exchange(m_questions, {}) : QList<Question>()) {
        question.keys.removeIf([&](const QString &key) {
            return latest.keys.contains(key) || !TaskMerge::same(key, merge.merged, question.shown);
        });
        if (!question.keys.isEmpty()) {
            open += question.keys;
            questions.append(question);
        }
    }
    for (const QVariant &field : std::as_const(m_pendingMergeFields)) {
        if (open.contains(field.toMap().value(kKeyField).toString())) {
            fields.append(field);
        }
    }

    m_pendingMergeItemId = itemId;
    m_questions = questions << latest;
    m_pendingMergeFields = fields;
    setConflict(itemId);
    Q_EMIT mergeConflictAvailable(m_pendingMergeFields, itemId);
}

// The parent by its title instead of its uid.
QVariantMap TaskWriter::readable(QVariantMap clash) const
{
    if (clash.value(kKeyField).toString() == kParentField) {
        for (const QString &side : {QStringLiteral("baseValue"), QStringLiteral("userValue"), QStringLiteral("serverValue")}) {
            clash[side] = titleOf(clash.value(side).toString());
        }
    }
    return clash;
}

// The title of the task `uid`; the uid itself when it is not loaded.
QString TaskWriter::titleOf(const QString &uid) const
{
    for (const SharedTasks::Entry &entry : std::as_const(m_shared.tasks())) {
        if (entry.todo && entry.todo->uid() == uid) {
            return entry.todo->summary();
        }
    }
    return uid;
}

// The task holds the server's value of every field asked about: "server" is there already, "edit"
// waits for the editor, "user" is written now, for the editor may be cancelled.
void TaskWriter::resolveMergeConflict(const QVariantMap &resolution)
{
    const qint64 itemId = m_pendingMergeItemId;
    const QList<Question> questions = m_questions;
    const auto answeredMine = [&resolution](const QString &key) {
        return resolution.value(key).toString() == kChoiceUser;
    };
    clearPendingMerge();
    if (itemId < 0) {
        return;
    }

    dismissConflict();
    auto it = m_shared.tasks().find(itemId);
    if (it == m_shared.tasks().end() || !it->todo) {
        return;
    }

    KCalendarCore::Todo::Ptr answered = it->todo;
    for (const Question &question : questions) {
        QStringList mine = question.keys;
        mine.removeIf(std::not_fn(answeredMine));
        if (!mine.isEmpty()) {
            answered = withAnswer(mine, question.shown, question.mine, answered);
        }
    }
    if (answered == it->todo) { // nothing to write
        return;
    }

    logAkonadi(QStringLiteral("resolveMergeConflict: itemId=%1 writes the user's values").arg(itemId));
    if (!it->revertTodo) {
        it->revertTodo = cloneTodo(it->todo);
        it->revertCollectionId = it->item.parentCollection().id();
    }
    persist(it->item, answered, -1);
}

void TaskWriter::simulateMergeConflict()
{
    if (m_shared.tasks().isEmpty()) {
        logAkonadi(QStringLiteral("testMergeConflict: no tasks in cache"));
        return;
    }
    auto it = m_shared.tasks().begin();
    const qint64 itemId = it.key();
    if (!it->todo) {
        return;
    }

    auto baseTodo = cloneTodo(it->todo);
    auto userTodo = cloneTodo(it->todo);
    auto serverTodo = cloneTodo(it->todo);
    userTodo->setSummary(baseTodo->summary() + QStringLiteral(" (edited)"));
    serverTodo->setSummary(baseTodo->summary() + QStringLiteral(" (changed)"));
    userTodo->setPriority(1);
    serverTodo->setPriority(9);

    it->todo = serverTodo;
    it->item.setPayload<KCalendarCore::Todo::Ptr>(serverTodo);
    const TaskMerge::Result merge = TaskMerge::merge(baseTodo, userTodo, serverTodo);
    logAkonadi(QStringLiteral("testMergeConflict: showing %1 conflicting fields for itemId=%2")
                   .arg(merge.clashes.size()).arg(itemId));
    askAbout(itemId, merge);
}

void TaskWriter::reload(qint64 itemId)
{
    const auto it = m_shared.tasks().constFind(itemId);
    if (it == m_shared.tasks().cend()) {
        return;
    }
    m_store->fetch(it->item, this, [this, itemId](const Akonadi::Item &fresh, const QString &error) {
        if (!error.isEmpty()) {
            return;
        }
        AkonadiLoader::instance().applyItem(fresh);
        m_shared.notifyTasksChanged();
        if (m_conflictItemId == itemId) {
            m_conflictItemId = -1;
            Q_EMIT conflictItemIdChanged();
        }
    });
}

void TaskWriter::dismissConflict()
{
    if (m_conflictItemId < 0) {
        return;
    }
    m_conflictItemId = -1;
    Q_EMIT conflictItemIdChanged();
}

void TaskWriter::setConflict(qint64 itemId)
{
    m_conflictItemId = itemId;
    Q_EMIT conflictItemIdChanged();
}

void TaskWriter::clearPendingMerge()
{
    m_pendingMergeItemId = -1;
    m_pendingMergeFields.clear();
    m_questions.clear();
}
