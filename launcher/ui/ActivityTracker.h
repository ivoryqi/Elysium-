// SPDX-License-Identifier: GPL-3.0-only
#pragma once

#include <QDateTime>
#include <QList>
#include <QObject>
#include <QPointer>
#include <QString>
#include <QStringList>

class Task;

/// Elysium: one place that knows what the launcher is busy with (installing, updating, downloading
/// libraries). The Downloads page, the instance cards and the Home card all read from here instead
/// of each owning a progress window.
class ActivityTracker : public QObject {
    Q_OBJECT
   public:
    enum class State { Running, Done, Failed, Aborted };

    struct Entry {
        quint64 id = 0;
        QString instanceId;  // empty when the work is not tied to an instance
        QString title;       // what is being done, for example "Installing Create Modpack"
        QString status;      // the current step, as the task reports it
        QStringList steps;   // every step the task has reported, in order; the last one is active
        QString detail;      // file, size, speed and ETA lines as the task reports them
        double progress = 0.0;  // 0..1, negative while the total is unknown
        State state = State::Running;
        QDateTime started;
        QDateTime finished;
    };

    static ActivityTracker& instance();

    /// Follows `task`. The task keeps running whoever owns it; the tracker only watches.
    void track(Task* task, const QString& instanceId = QString(), const QString& title = QString());

    QList<Entry> entries() const { return m_entries; }
    bool anyRunning() const;
    bool canAbort(quint64 id) const;
    /// Progress of the work running for `instanceId`: -2 when idle, -1 when running with unknown total, else 0..1.
    double progressFor(const QString& instanceId) const;
    /// Aborts the running work for an instance (or the entry with this id).
    void abort(quint64 id);
    void clearFinished();
    /// Screenshot aid (ELYSIUM_DEMO_ACTIVITY): a made-up running entry. Never called otherwise.
    void injectDemo();

   signals:
    void changed();

   private:
    ActivityTracker() = default;
    Entry* find(quint64 id);
    void finish(quint64 id, State s);

    QList<Entry> m_entries;
    QHash<quint64, QPointer<Task>> m_tasks;
    quint64 m_next = 1;
};
