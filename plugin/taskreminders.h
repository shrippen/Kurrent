#pragma once

#include "sharedtasks.h"

#include <QDateTime>
#include <QHash>
#include <QObject>
#include <QTimer>

#include <functional>

/**
 * The reminder topic of one controller: the notification settings, the timer that scans
 * the tasks for due reminders, the notification with its snooze actions, and the morning
 * summary ("3 due today, 2 overdue"), once a day across all controllers and processes.
 *
 *   QML ── controller ──> TaskReminders ── reads ──> SharedTasks, TaskCalendar, TaskLogic,
 *                              │                     Digest, SharedSettings and
 *                              │                     AkonadiLoader (summary: are the tasks loaded)
 *                              ├── Host.available ──> controller (is Akonadi reachable)
 *                              ├── Host.snooze ─────> controller (a write, with undo)
 *                              └── Host.widget, show ─> controller (who sends, open it)
 *
 * Without KNotifications at build time it sends nothing.
 */
class TaskReminders : public QObject
{
    Q_OBJECT

public:
    /// What the reminders ask of the controller.
    struct Host {
        std::function<bool()> available;
        std::function<void(qint64, const QString &)> snooze;
        /// True for a widget on the desktop or panel; settings pages and terminal send no summary.
        std::function<bool()> widget;
        std::function<void()> show;
        // Left empty by the controller, filled with the real ones; tests replace them.
        std::function<QDateTime()> now = {};
        std::function<bool()> loaded = {};
        std::function<void(int today, int overdue)> announce = {};
    };

    TaskReminders(SharedTasks &shared, Host host, QObject *parent);

    bool enabled() const { return m_enabled; }
    void setEnabled(bool enabled);
    int defaultMinutes() const { return m_defaultMinutes; }
    void setDefaultMinutes(int minutes);
    bool quietEnabled() const { return m_quietEnabled; }
    void setQuietEnabled(bool enabled);
    int quietStart() const { return m_quietStart; }
    void setQuietStart(int hour);
    int quietEnd() const { return m_quietEnd; }
    void setQuietEnd(int hour);
    bool suppressDuringEvents() const { return m_suppressDuringEvents; }
    void setSuppressDuringEvents(bool enabled);

    /// Settings "Send test notification"; false without KNotifications support.
    bool sendTest(const QString &title, const QString &text);

Q_SIGNALS:
    void enabledChanged();
    void defaultMinutesChanged();
    void quietHoursChanged();
    void suppressDuringEventsChanged();

private:
    void check();
    void checkDigest(const QDateTime &now);
    void announceDigest(int today, int overdue);
    void notify(qint64 itemId, const QString &summary, const QDateTime &when);
    bool inBusyEvent(const QDateTime &when) const;

    SharedTasks &m_shared;
    Host m_host;
    QTimer m_timer;
    QDateTime m_lastScan;
    QHash<qint64, QDateTime> m_lastNotified;
    bool m_enabled = true;
    int m_defaultMinutes = -1;
    bool m_quietEnabled = false;
    int m_quietStart = 22;
    int m_quietEnd = 7;
    bool m_suppressDuringEvents = false;

    friend class TaskDigestTest; // tests/taskcontroller_digest_test.cpp sets the clock and scans
};
