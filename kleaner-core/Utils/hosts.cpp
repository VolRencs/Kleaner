// SPDX-FileCopyrightText: 2026 VolRen
// SPDX-License-Identifier: GPL-3.0-only

#include "hosts.h"

#include "Utils/kauth.h"

#include <QAbstractSocket>
#include <QFile>
#include <QFileInfo>
#include <QHostAddress>
#include <QMap>
#include <QRegularExpression>

#include <KAuth/Action>
#include <KAuth/ExecuteJob>
#include <KJob>

namespace
{
const QRegularExpression &whitespacePattern()
{
    static const QRegularExpression pattern(QStringLiteral("\\s+"));
    return pattern;
}

const QRegularExpression &ipv4Pattern()
{
    static const QRegularExpression pattern(QStringLiteral("^(\\d{1,3})\\.(\\d{1,3})\\.(\\d{1,3})\\.(\\d{1,3})$"));
    return pattern;
}
}

QString HostsFile::serialize(const QStringList &lines, const QSet<int> &hostLines, const QVariantList &entries)
{
    QMap<int, QString> replacements;
    QSet<int> retainedLines;
    QStringList appended;

    for (const QVariant &variant : entries) {
        const QVariantMap entry = variant.toMap();
        const QString ip = entry.value(QStringLiteral("ip")).toString().trimmed();
        const QString names = entry.value(QStringLiteral("names")).toString().trimmed();

        bool lineOk = false;
        const int originalLine = entry.value(QStringLiteral("line")).toInt(&lineOk);
        const bool hasOriginalLine = lineOk && originalLine >= 0 && originalLine < lines.size();
        if (hasOriginalLine) {
            // An entry that still exists keeps its line even when the fields are
            // incomplete, so editing never silently drops existing content.
            retainedLines.insert(originalLine);
        }

        if (ip.isEmpty() || names.isEmpty() || ip.contains(QLatin1Char('\n')) || names.contains(QLatin1Char('\n'))) {
            continue;
        }

        const QString line = ip + QLatin1Char('\t') + names;
        if (hasOriginalLine) {
            replacements.insert(originalLine, line);
        } else {
            appended.append(line);
        }
    }

    QStringList output;
    output.reserve(lines.size() + appended.size());
    for (int i = 0; i < lines.size(); ++i) {
        if (hostLines.contains(i)) {
            // A host line missing from the edited list was deleted in the UI.
            if (!retainedLines.contains(i)) {
                continue;
            }
            output.append(replacements.contains(i) ? replacements.value(i) : lines.at(i));
            continue;
        }
        output.append(lines.at(i));
    }

    // The split leaves an empty item for the file's final newline. Drop
    // trailing empties first so appended entries do not get a blank line
    // inserted in front of them.
    while (!output.isEmpty() && output.last().isEmpty()) {
        output.removeLast();
    }
    output.append(appended);

    return output.join(QLatin1Char('\n')) + QLatin1Char('\n');
}

Hosts::Hosts(QObject *parent) :
    QObject(parent)
{
    reload();
}

QVariantList Hosts::entriesProperty() const
{
    return m_entries;
}

bool Hosts::isValidAddress(const QString &address) const
{
    const QString value = address.trimmed();
    if (value.isEmpty() || value.contains(whitespacePattern()) || value.contains(QLatin1Char('%'))) {
        return false;
    }

    if (!value.contains(QLatin1Char(':'))) {
        const QRegularExpressionMatch match = ipv4Pattern().match(value);
        if (!match.hasMatch()) {
            return false;
        }
        for (int i = 1; i <= 4; ++i) {
            if (match.captured(i).toInt() > 255) {
                return false;
            }
        }
        return true;
    }

    QHostAddress parsed;
    return parsed.setAddress(value) && parsed.protocol() == QAbstractSocket::IPv6Protocol;
}

void Hosts::reload()
{
    QFile file(QStringLiteral("/etc/hosts"));
    if (!file.open(QIODevice::ReadOnly | QIODevice::Text)) {
        // Keep the last known good content: clearing the entries here would let a
        // later save() overwrite /etc/hosts with a partial list.
        return;
    }

    const qint64 lastModified = QFileInfo(file).lastModified().toMSecsSinceEpoch();
    const QStringList lines = QString::fromUtf8(file.readAll()).split(QLatin1Char('\n'));
    if (file.error() != QFileDevice::NoError) {
        return;
    }

    m_lines = lines;
    m_hostLines.clear();

    for (int i = 0; i < m_lines.size(); ++i) {
        const QString trimmed = m_lines.at(i).trimmed();
        if (trimmed.isEmpty() || trimmed.startsWith(QLatin1Char('#'))) {
            continue;
        }
        const QStringList fields = trimmed.split(whitespacePattern(), Qt::SkipEmptyParts);
        if (fields.size() >= 2) {
            m_hostLines.insert(i);
        }
    }

    m_entries = parseEntries();
    m_loaded = true;
    m_lastModified = lastModified;
    Q_EMIT entriesChanged();
}

QVariantList Hosts::parseEntries() const
{
    QVariantList result;

    for (int i = 0; i < m_lines.size(); ++i) {
        const QString trimmed = m_lines.at(i).trimmed();
        if (trimmed.isEmpty() || trimmed.startsWith(QLatin1Char('#'))) {
            continue;
        }

        const QStringList fields = trimmed.split(whitespacePattern(), Qt::SkipEmptyParts);
        if (fields.size() < 2) {
            continue;
        }

        result.append(QVariantMap {
            { QStringLiteral("line"), i },
            { QStringLiteral("ip"), fields.first() },
            { QStringLiteral("names"), QStringList(fields.mid(1)).join(QLatin1Char(' ')) },
        });
    }

    return result;
}

void Hosts::setEntries(const QVariantList &entries)
{
    m_entries = entries;
    Q_EMIT entriesChanged();
}

void Hosts::save()
{
    if (!m_loaded) {
        Q_EMIT saved(false, QStringLiteral("/etc/hosts could not be read"));
        return;
    }

    const QFileInfo info(QStringLiteral("/etc/hosts"));
    if (info.exists() && m_lastModified > 0 && info.lastModified().toMSecsSinceEpoch() != m_lastModified) {
        Q_EMIT saved(false, QStringLiteral("/etc/hosts changed on disk, reload before saving"));
        return;
    }

    const QString content = HostsFile::serialize(m_lines, m_hostLines, m_entries);

    KAuth::Action action(QStringLiteral(KLEANER_APP_ID ".writehosts"));
    action.setHelperId(QStringLiteral(KLEANER_HELPER_ID));
    action.addArgument(QStringLiteral("content"), content.toUtf8());
    action.addArgument(QStringLiteral("lastModified"), m_lastModified);

    KAuth::ExecuteJob *job = action.execute();
    connect(job, &KJob::result, this, [this](KJob *kjob) {
        if (kjob->error() != KJob::NoError) {
            Q_EMIT saved(false, Kauth::errorText(kjob));
        } else {
            reload();
            Q_EMIT saved(true, {});
        }
    });
    job->start();
}
