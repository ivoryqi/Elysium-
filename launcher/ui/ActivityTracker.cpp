// SPDX-License-Identifier: GPL-3.0-only
#include "ActivityTracker.h"

#include "tasks/Task.h"

ActivityTracker& ActivityTracker::instance()
{
    static ActivityTracker t;
    return t;
}

ActivityTracker::Entry* ActivityTracker::find(quint64 id)
{
    for (auto& e : m_entries)
        if (e.id == id)
            return &e;
    return nullptr;
}

void ActivityTracker::track(Task* task, const QString& instanceId, const QString& title)
{
    if (!task)
        return;
    // Already followed: nothing to add.
    for (auto it = m_tasks.begin(); it != m_tasks.end(); ++it)
        if (it.value() == task)
            return;

    Entry e;
    e.id = m_next++;
    e.instanceId = instanceId.isEmpty() ? task->property("elysiumInstance").toString() : instanceId;
    e.title = title.isEmpty() ? task->property("elysiumTitle").toString() : title;
    e.started = QDateTime::currentDateTime();
    e.progress = -1.0;
    const quint64 id = e.id;
    m_entries.prepend(e);
    m_tasks.insert(id, task);

    connect(task, &Task::status, this, [this, id](QString s) {
        if (auto* x = find(id)) {
            x->status = s;
            if (!s.isEmpty() && (x->steps.isEmpty() || x->steps.last() != s))
                x->steps << s;
            emit changed();
        }
    });
    connect(task, &Task::details, this, [this, id](QString s) {
        if (auto* x = find(id)) {
            x->detail = s;
            emit changed();
        }
    });
    connect(task, &Task::progress, this, [this, id](qint64 cur, qint64 total) {
        if (auto* x = find(id)) {
            x->progress = total > 0 ? qBound(0.0, double(cur) / double(total), 1.0) : -1.0;
            emit changed();
        }
    });
    connect(task, &Task::succeeded, this, [this, id] { finish(id, State::Done); });
    connect(task, &Task::failed, this, [this, id](QString) { finish(id, State::Failed); });
    connect(task, &Task::aborted, this, [this, id] { finish(id, State::Aborted); });
    connect(task, &QObject::destroyed, this, [this, id] {
        if (auto* x = find(id); x && x->state == State::Running)
            finish(id, State::Aborted);
    });
    emit changed();
}

void ActivityTracker::finish(quint64 id, State s)
{
    if (auto* x = find(id)) {
        if (x->state != State::Running)
            return;
        x->state = s;
        x->finished = QDateTime::currentDateTime();
        if (s == State::Done)
            x->progress = 1.0;
    }
    emit changed();
}

bool ActivityTracker::anyRunning() const
{
    for (const auto& e : m_entries)
        if (e.state == State::Running)
            return true;
    return false;
}

double ActivityTracker::progressFor(const QString& instanceId) const
{
    for (const auto& e : m_entries)
        if (e.state == State::Running && e.instanceId == instanceId)
            return e.progress;
    return -2.0;
}

void ActivityTracker::abort(quint64 id)
{
    if (auto t = m_tasks.value(id))
        if (t->canAbort())
            t->abort();
}

void ActivityTracker::clearFinished()
{
    m_entries.erase(std::remove_if(m_entries.begin(), m_entries.end(), [](const Entry& e) { return e.state != State::Running; }), m_entries.end());
    emit changed();
}

bool ActivityTracker::canAbort(quint64 id) const
{
    auto t = m_tasks.value(id);
    return t && t->canAbort();
}

void ActivityTracker::injectDemo()
{
    Entry e;
    e.id = m_next++;
    e.title = QStringLiteral("Create Modpack: launch");
    e.instanceId = qEnvironmentVariable("ELYSIUM_DEMO_ACTIVITY");
    e.steps = { "Resolve versions", "Fetch metadata", "Download libraries", "Download assets", "Launch" };
    e.status = e.steps[2];
    e.detail = QStringLiteral("fastutil-8.5.18.jar - 5.91 / 22.86 MiB - 125 KiB/s");
    e.progress = 0.62;
    e.started = QDateTime::currentDateTime();
    m_entries.prepend(e);
    emit changed();
}
