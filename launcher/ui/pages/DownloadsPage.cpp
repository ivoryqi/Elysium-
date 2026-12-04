// SPDX-License-Identifier: GPL-3.0-only
/*
 *  Elysium Launcher - Minecraft Launcher
 *  Copyright (C) 2026 Elysium Launcher contributors
 *
 *  This program is free software: you can redistribute it and/or modify
 *  it under the terms of the GNU General Public License as published by
 *  the Free Software Foundation, version 3.
 *
 *  Derived from Prism Launcher (GPL-3.0), see UPSTREAM.md.
 */
#include "DownloadsPage.h"
#include <algorithm>
#include <QPainter>
#include <QTimer>
#include "ui/ActivityTracker.h"

#include <QDateTime>
#include <QDesktopServices>
#include <QDir>
#include <QFileInfo>
#include <QHBoxLayout>
#include <QLabel>
#include <QPushButton>
#include <QUrl>
#include <QVBoxLayout>

#include "Application.h"

QString DownloadsPage::folder()
{
    const QString path = APPLICATION->dataRoot() + "/downloads";
    QDir().mkpath(path);
    return path;
}

DownloadsPage::DownloadsPage(QWidget* parent) : QWidget(parent)
{
    auto* root = new QVBoxLayout(this);
    root->setContentsMargins(0, 0, 0, 0);
    root->setSpacing(8);

    auto* head = new QHBoxLayout();
    head->setSpacing(8);
    m_count = new QLabel(this);
    m_count->setObjectName("monoLabel");
    head->addWidget(m_count);
    head->addStretch(1);
    auto* open = new QPushButton(tr("Open folder"), this);
    open->setAutoDefault(false);
    open->setCursor(Qt::PointingHandCursor);
    connect(open, &QPushButton::clicked, this, [] { QDesktopServices::openUrl(QUrl::fromLocalFile(folder())); });
    auto* refreshBtn = new QPushButton(tr("Refresh"), this);
    refreshBtn->setAutoDefault(false);
    refreshBtn->setCursor(Qt::PointingHandCursor);
    connect(refreshBtn, &QPushButton::clicked, this, [this] { this->refresh(); });
    head->addWidget(refreshBtn);
    head->addWidget(open);
    root->addLayout(head);

    // Elysium: the files sit in one frosted list card, the way the instance pages hold their tables,
    // instead of floating rows over the wallpaper.
    auto* card = new QWidget(this);
    card->setObjectName("downloadList");
    card->setAttribute(Qt::WA_StyledBackground, true);
    auto* cardLayout = new QVBoxLayout(card);
    cardLayout->setContentsMargins(10, 10, 10, 10);
    cardLayout->setSpacing(4);

    m_rows = new QVBoxLayout();
    m_rows->setSpacing(4);
    cardLayout->addLayout(m_rows);

    m_empty = new QLabel(tr("Nothing downloaded yet. Files the launcher fetches land here."), card);
    m_empty->setObjectName("pageSub");
    m_empty->setWordWrap(true);
    m_empty->setAlignment(Qt::AlignCenter);
    m_empty->setMinimumHeight(120);
    cardLayout->addWidget(m_empty);

    // A short list leaves the card mostly empty; a quiet line under the rows fills that space
    // without pretending there is more to show.
    m_hint = new QLabel(tr("Files stay in this folder until you remove them."), card);
    m_hint->setObjectName("downloadHint");
    m_hint->setWordWrap(true);
    m_hint->setAlignment(Qt::AlignLeft | Qt::AlignVCenter);
    m_hint->setContentsMargins(12, 6, 12, 0);
    cardLayout->addWidget(m_hint);
    cardLayout->addStretch(1);

    // Live work sits above the file list: one card per task, steps with the active one filled.
    m_activity = new QVBoxLayout();
    m_activity->setSpacing(10);
    root->addLayout(m_activity);
    root->addWidget(card, 1);

    m_coalesce = new QTimer(this);
    m_coalesce->setSingleShot(true);
    m_coalesce->setInterval(120);
    connect(m_coalesce, &QTimer::timeout, this, &DownloadsPage::rebuildActivity);
    connect(&ActivityTracker::instance(), &ActivityTracker::changed, this, [this] {
        if (!m_coalesce->isActive())
            m_coalesce->start();
    });

    if (qEnvironmentVariableIsSet("ELYSIUM_DEMO_ACTIVITY") && ActivityTracker::instance().entries().isEmpty())
        ActivityTracker::instance().injectDemo();
    refresh();
    rebuildActivity();
}

void DownloadsPage::refresh()
{
    while (auto* it = m_rows->takeAt(0)) {
        if (it->widget())
            it->widget()->deleteLater();
        delete it;
    }

    const QFileInfoList files = QDir(folder()).entryInfoList(QDir::Files | QDir::NoDotAndDotDot, QDir::Time);
    m_count->setText(files.isEmpty() ? tr("NO FILES") : tr("%1 FILES").arg(files.size()));
    m_empty->setVisible(files.isEmpty());
    m_hint->setVisible(!files.isEmpty() && files.size() < 6);

    for (const auto& fi : files) {
        auto* row = new QWidget(this);
        row->setObjectName("downloadRow");
        row->setAttribute(Qt::WA_StyledBackground, true);
        row->setFixedHeight(46);
        auto* rl = new QHBoxLayout(row);
        rl->setContentsMargins(12, 0, 10, 0);
        rl->setSpacing(10);

        auto* name = new QLabel(fi.fileName(), row);
        name->setObjectName("downloadName");
        auto* size = new QLabel(QString::number(fi.size() / 1024.0 / 1024.0, 'f', 1) + " MB", row);
        size->setObjectName("monoLabel");
        auto* when = new QLabel(fi.lastModified().toString("d MMM yyyy"), row);
        when->setObjectName("monoLabel");
        auto* open = new QPushButton(tr("Open"), row);
        open->setAutoDefault(false);
        open->setCursor(Qt::PointingHandCursor);
        const QString path = fi.absoluteFilePath();
        connect(open, &QPushButton::clicked, row, [path] { QDesktopServices::openUrl(QUrl::fromLocalFile(path)); });

        rl->addWidget(name, 1);
        rl->addWidget(size);
        rl->addSpacing(8);
        rl->addWidget(when);
        rl->addWidget(open);
        m_rows->addWidget(row);
    }
}

namespace {
/// A slim straight bar in the text colour: works on light and dark.
class SlimBar : public QWidget {
   public:
    SlimBar(double v, QWidget* parent) : QWidget(parent), m_v(v) { setFixedHeight(6); setMinimumWidth(120); }
    void paintEvent(QPaintEvent*) override
    {
        QPainter p(this);
        p.setRenderHint(QPainter::Antialiasing);
        QColor c = palette().color(QPalette::WindowText);
        p.setPen(Qt::NoPen);
        c.setAlpha(40);
        p.setBrush(c);
        p.drawRoundedRect(rect(), 3, 3);
        c.setAlpha(230);
        p.setBrush(c);
        const double v = m_v < 0 ? 0.25 : m_v;
        p.drawRoundedRect(QRectF(0, 0, qMax(6.0, width() * v), height()), 3, 3);
    }
   private:
    double m_v;
};
}  // namespace

void DownloadsPage::rebuildActivity()
{
    while (auto* it = m_activity->takeAt(0)) {
        if (it->widget())
            it->widget()->deleteLater();
        delete it;
    }
    const auto entries = ActivityTracker::instance().entries();
    int shown = 0;
    for (const auto& e : entries) {
        if (shown >= 4)
            break;
        ++shown;
        auto* card = new QWidget(this);
        card->setObjectName("downloadList");
        card->setAttribute(Qt::WA_StyledBackground, true);
        auto* cl = new QVBoxLayout(card);
        cl->setContentsMargins(16, 14, 16, 14);
        cl->setSpacing(8);

        auto* top = new QHBoxLayout();
        auto* title = new QLabel(e.title.isEmpty() ? tr("Working") : e.title, card);
        title->setObjectName("downloadName");
        QString stateText = e.state == ActivityTracker::State::Running ? tr("Running")
                            : e.state == ActivityTracker::State::Done  ? tr("Done")
                            : e.state == ActivityTracker::State::Failed ? tr("Failed")
                                                                         : tr("Stopped");
        auto* st = new QLabel(stateText, card);
        st->setObjectName("monoLabel");
        top->addWidget(title);
        top->addStretch(1);
        top->addWidget(st);
        if (e.state == ActivityTracker::State::Running && ActivityTracker::instance().canAbort(e.id)) {
            auto* ab = new QPushButton(tr("Abort"), card);
            ab->setAutoDefault(false);
            ab->setCursor(Qt::PointingHandCursor);
            const quint64 id = e.id;
            connect(ab, &QPushButton::clicked, this, [id] { ActivityTracker::instance().abort(id); });
            top->addWidget(ab);
        }
        cl->addLayout(top);

        const QStringList steps = e.steps.isEmpty() && !e.status.isEmpty() ? QStringList{ e.status } : e.steps;
        for (int i = 0; i < steps.size(); ++i) {
            const bool active = e.state == ActivityTracker::State::Running && i == steps.size() - 1;
            const bool done = !active && (i < steps.size() - 1 || e.state == ActivityTracker::State::Done);
            auto* row = new QWidget(card);
            row->setObjectName("downloadRow");
            row->setAttribute(Qt::WA_StyledBackground, true);
            row->setFixedHeight(40);
            auto* rl = new QHBoxLayout(row);
            rl->setContentsMargins(12, 0, 12, 0);
            rl->setSpacing(10);
            auto* mark = new QLabel(done ? QStringLiteral("\u2713") : active ? QStringLiteral("\u25CF") : QStringLiteral("\u25CB"), row);
            mark->setFixedWidth(16);
            auto* lbl = new QLabel(steps[i], row);
            lbl->setObjectName(active ? "downloadName" : "monoLabel");
            rl->addWidget(mark);
            rl->addWidget(lbl, 1);
            if (active) {
                rl->addWidget(new SlimBar(e.progress, row), 2);
                if (e.progress >= 0) {
                    auto* pc = new QLabel(QString::number(int(e.progress * 100)) + "%", row);
                    pc->setObjectName("monoLabel");
                    rl->addWidget(pc);
                }
            }
            cl->addWidget(row);
        }
        if (!e.detail.isEmpty() && e.state == ActivityTracker::State::Running) {
            auto* d = new QLabel(e.detail.section('\n', 0, 0), card);
            d->setObjectName("monoLabel");
            cl->addWidget(d);
        }
        m_activity->addWidget(card);
    }
    if (!entries.isEmpty()) {
        const bool anyDone = std::any_of(entries.begin(), entries.end(), [](const auto& e) { return e.state != ActivityTracker::State::Running; });
        if (anyDone) {
            auto* clear = new QPushButton(tr("Clear finished"), this);
            clear->setAutoDefault(false);
            clear->setCursor(Qt::PointingHandCursor);
            connect(clear, &QPushButton::clicked, this, [] { ActivityTracker::instance().clearFinished(); });
            m_activity->addWidget(clear, 0, Qt::AlignLeft);
        }
    }
}
