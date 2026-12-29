// SPDX-FileCopyrightText: 2026 VolRen
// SPDX-License-Identifier: GPL-3.0-only

#include <QDir>
#include <QFile>
#include <QLocale>
#include <QSignalSpy>
#include <QTemporaryDir>
#include <QtTest>

#include <limits>

#include "Cleaner/cleaner.h"
#include "Info/cpu_info.h"
#include "Info/memory_info.h"
#include "Info/system_info.h"
#include "Startup/startup_apps.h"
#include "Utils/format.h"
#include "Utils/helpers.h"
#include "Utils/hosts.h"
#include "Utils/kauth.h"
#include "Utils/procfs.h"

#include <KAuth/ActionReply>
#include <KJob>

namespace
{
class FakeJob : public KJob
{
  public:
    void start() override
    {
    }

    void fail(int code, const QString &text = {})
    {
        setError(code);
        if (!text.isEmpty()) {
            setErrorText(text);
        }
    }
};
}

class CoreTest : public QObject
{
    Q_OBJECT

  private Q_SLOTS:
    void procfsReadsUInt64();
    void procfsReadsLines();
    void procfsRejectsOutOfRangeDoubles();

    void helpersReportPageSize();

    void formatBytesScalesUnits();
    void formatPercentRounds();
    void formatDurationClampsHugeValues();

    void memoryInfoReportsMemory();
    void cpuInfoReportsCores();
    void systemInfoReportsKernel();
    void hostsLoadsSystemFile();
    void hostsSerializesDeletedEntries();
    void hostsValidatesAddresses();
    void startupSaveDropsLocalizedValues();

    void kauthErrorTextFallbacks();

    void cleanerComputesDirectorySize();
    void cleanerIgnoresSymlinksInDirectorySize();
    void cleanerEmitsCleanedForMultipleUserPaths();
    void cleanerRemovesReadOnlyFilesAsUser();
    void cleanerEmitsCleanedForMissingPaths();
};

void CoreTest::procfsReadsUInt64()
{
    bool ok = false;
    const quint64 uptime = Procfs::readUInt64(QStringLiteral("/proc/uptime"), &ok);
    QVERIFY(ok);
    QVERIFY(uptime > 0);
}

void CoreTest::procfsReadsLines()
{
    const QList<QByteArray> lines = Procfs::lines(QStringLiteral("/proc/meminfo"));
    QVERIFY(!lines.isEmpty());
}

void CoreTest::procfsRejectsOutOfRangeDoubles()
{
    QTemporaryDir dir;
    QVERIFY(dir.isValid());

    QFile file(dir.filePath(QStringLiteral("huge")));
    QVERIFY(file.open(QIODevice::WriteOnly));
    file.write("1e30\n");
    file.close();

    bool ok = true;
    const quint64 value = Procfs::readUInt64(file.fileName(), &ok);
    QVERIFY(!ok);
    QCOMPARE(value, 0ULL);
}

void CoreTest::helpersReportPageSize()
{
    QVERIFY(Helpers::pageSizeKiB() > 0);
    QVERIFY(!Helpers::userName(0).isEmpty());
}

void CoreTest::formatBytesScalesUnits()
{
    Format format;
    QVERIFY(!format.bytes(0).isEmpty());
    QVERIFY(!format.bytes(1024).isEmpty());
    QVERIFY(!format.bytes(1024ULL * 1024 * 1024).isEmpty());
}

void CoreTest::formatPercentRounds()
{
    Format format;
    // The formatter follows the current locale, so the expected text has to as
    // well instead of hardcoding the C locale decimal separator.
    QCOMPARE(format.percent(12.34, 1), QLocale().toString(12.34, 'f', 1) + QStringLiteral("%"));
    QCOMPARE(format.percent(100.0, 0), QLocale().toString(100.0, 'f', 0) + QStringLiteral("%"));
    QCOMPARE(format.number(12.34, 2), QLocale().toString(12.34, 'f', 2));
}

void CoreTest::formatDurationClampsHugeValues()
{
    Format format;
    QVERIFY(!format.duration(0).isEmpty());
    QVERIFY(!format.duration(3661).isEmpty());
    // Must not overflow into garbage for absurd inputs.
    QVERIFY(!format.duration(std::numeric_limits<qulonglong>::max()).isEmpty());
}

void CoreTest::memoryInfoReportsMemory()
{
    MemoryInfo memory;
    QSignalSpy spy(&memory, &MemoryInfo::changed);
    memory.update();
    QCOMPARE(spy.count(), 1);
    QVERIFY(memory.total() > 0);
    QVERIFY(memory.used() <= memory.total());
    QVERIFY(memory.usagePercent() >= 0.0);
    QVERIFY(memory.usagePercent() <= 100.0);
}

void CoreTest::cpuInfoReportsCores()
{
    CpuInfo cpu;
    cpu.update();
    cpu.update();
    QVERIFY(cpu.coreCount() >= 1);
    QCOMPARE(cpu.coreUsages().size(), cpu.coreCount());
}

void CoreTest::systemInfoReportsKernel()
{
    SystemInfo info;
    QVERIFY(!info.kernel().isEmpty());
    QVERIFY(!info.hostname().isEmpty());
    QVERIFY(!info.distribution().isEmpty());
    info.update();
}

void CoreTest::hostsLoadsSystemFile()
{
    Hosts hosts;
    QVERIFY(!hosts.entriesProperty().isEmpty());
}

void CoreTest::hostsSerializesDeletedEntries()
{
    const QStringList lines = {
        QStringLiteral("# comment"),
        QStringLiteral("127.0.0.1 localhost"),
        QStringLiteral("::1 ip6-localhost"),
        QStringLiteral("10.0.0.1 kept"),
        QString(),
    };
    const QSet<int> hostLines = { 1, 2, 3 };
    const QVariantList entries = {
        QVariantMap { { QStringLiteral("line"), 1 }, { QStringLiteral("ip"), QStringLiteral("127.0.0.1") }, { QStringLiteral("names"), QStringLiteral("localhost updated") } },
        // An entry kept with incomplete fields preserves its original line.
        QVariantMap { { QStringLiteral("line"), 3 }, { QStringLiteral("ip"), QString() }, { QStringLiteral("names"), QString() } },
        QVariantMap { { QStringLiteral("line"), -1 }, { QStringLiteral("ip"), QStringLiteral("192.168.1.5") }, { QStringLiteral("names"), QStringLiteral("newhost") } },
    };

    const QString content = HostsFile::serialize(lines, hostLines, entries);
    // Line 2 (::1) was removed in the editor and must not be written back.
    QCOMPARE(content, QStringLiteral("# comment\n127.0.0.1\tlocalhost updated\n10.0.0.1 kept\n192.168.1.5\tnewhost\n"));
}

void CoreTest::hostsValidatesAddresses()
{
    Hosts hosts;
    for (const QString &address : { QStringLiteral("127.0.0.1"), QStringLiteral("192.168.1.10"), QStringLiteral("::1"), QStringLiteral("2001:db8::1"),
                                    QStringLiteral("fe80::1"), QStringLiteral("::ffff:192.0.2.1") }) {
        QVERIFY2(hosts.isValidAddress(address), qPrintable(address));
    }
    for (const QString &address : { QString(), QStringLiteral("localhost"), QStringLiteral(":"), QStringLiteral(":::"), QStringLiteral("1:2:3"),
                                    QStringLiteral("999.1.1.1"), QStringLiteral("1.2.3"), QStringLiteral("1.2.3.4.5"), QStringLiteral("2001:db8:::1"),
                                    QStringLiteral("127.0.0.1 extra"), QStringLiteral("fe80::1%eth0") }) {
        QVERIFY2(!hosts.isValidAddress(address), qPrintable(address));
    }
}

void CoreTest::startupSaveDropsLocalizedValues()
{
    QTemporaryDir dir;
    QVERIFY(dir.isValid());
    const QString path = dir.filePath(QStringLiteral("sample.desktop"));

    QFile file(path);
    QVERIFY(file.open(QIODevice::WriteOnly | QIODevice::Text));
    file.write("[Desktop Entry]\n"
               "Type=Application\n"
               "Name=Old name\n"
               "Name[ru]=Старое имя\n"
               "Name[uk]=Стара назва\n"
               "Comment=Old comment\n"
               "Comment[ru]=Старый комментарий\n"
               "Exec=old-command\n"
               "\n"
               "[Desktop Action Extra]\n"
               "Name[ru]=Действие\n");
    file.close();

    StartupApps apps;
    QVERIFY(apps.save(path, QStringLiteral("New name"), QStringLiteral("New comment"), QStringLiteral("new-command"), QString()));

    QVERIFY(file.open(QIODevice::ReadOnly | QIODevice::Text));
    const QString content = QString::fromUtf8(file.readAll());
    QVERIFY(content.contains(QStringLiteral("Name=New name\n")));
    QVERIFY(content.contains(QStringLiteral("Comment=New comment\n")));
    QVERIFY(content.contains(QStringLiteral("Exec=new-command\n")));
    QVERIFY(!content.contains(QStringLiteral("Name[ru]=Старое")));
    QVERIFY(!content.contains(QStringLiteral("Name[uk]=")));
    QVERIFY(!content.contains(QStringLiteral("Comment[ru]=")));
    // Localized keys in unrelated groups must be left untouched.
    QVERIFY(content.contains(QStringLiteral("[Desktop Action Extra]\nName[ru]=Действие\n")));
}

void CoreTest::kauthErrorTextFallbacks()
{
    QVERIFY(Kauth::errorText(nullptr).isEmpty());

    FakeJob job;
    QVERIFY(Kauth::errorText(&job).isEmpty());

    // KAuth reports denied authorization without any error text, so the helper
    // has to fall back to a translated message.
    job.fail(KAuth::ActionReply::AuthorizationDeniedError);
    QCOMPARE(Kauth::errorText(&job), QStringLiteral("Authentication was denied"));

    job.fail(KAuth::ActionReply::UserCancelledError);
    QCOMPARE(Kauth::errorText(&job), QStringLiteral("Authentication was cancelled"));

    job.fail(KAuth::ActionReply::BackendError);
    QCOMPARE(Kauth::errorText(&job), QStringLiteral("The privileged operation failed"));

    job.fail(KAuth::ActionReply::BackendError, QStringLiteral("boom"));
    QCOMPARE(Kauth::errorText(&job), QStringLiteral("boom"));
}

void CoreTest::cleanerComputesDirectorySize()
{
    QTemporaryDir dir;
    QVERIFY(dir.isValid());

    QFile small(dir.filePath(QStringLiteral("small.txt")));
    QVERIFY(small.open(QIODevice::WriteOnly));
    small.write(QByteArray(100, 'x'));
    small.close();

    QDir(dir.path()).mkdir(QStringLiteral("nested"));
    QFile nested(dir.filePath(QStringLiteral("nested/big.txt")));
    QVERIFY(nested.open(QIODevice::WriteOnly));
    nested.write(QByteArray(1000, 'y'));
    nested.close();

    QCOMPARE(Cleaner::directorySize(dir.path()), 1100ULL);
}

void CoreTest::cleanerIgnoresSymlinksInDirectorySize()
{
    QTemporaryDir dir;
    QVERIFY(dir.isValid());

    const QString target = dir.filePath(QStringLiteral("target"));
    QVERIFY(QDir().mkpath(target));
    QFile inside(dir.filePath(QStringLiteral("target/inside.txt")));
    QVERIFY(inside.open(QIODevice::WriteOnly));
    inside.write(QByteArray(100, 'x'));
    inside.close();

    QFile outside(dir.filePath(QStringLiteral("outside.txt")));
    QVERIFY(outside.open(QIODevice::WriteOnly));
    outside.write(QByteArray(1000, 'y'));
    outside.close();

    QVERIFY(QFile::link(outside.fileName(), dir.filePath(QStringLiteral("target/link.txt"))));
    QCOMPARE(Cleaner::directorySize(target), 100ULL);
}

void CoreTest::cleanerEmitsCleanedForMultipleUserPaths()
{
    QTemporaryDir dir;
    QVERIFY(dir.isValid());

    QStringList paths;
    QVariantMap sizes;
    for (int i = 0; i < 3; ++i) {
        const QString path = dir.filePath(QStringLiteral("file%1.log").arg(i));
        QFile file(path);
        QVERIFY(file.open(QIODevice::WriteOnly));
        file.write(QByteArray(100, 'x'));
        file.close();
        paths.append(path);
        sizes.insert(path, QVariant::fromValue<qulonglong>(100));
    }

    Cleaner cleaner;
    QSignalSpy spy(&cleaner, &Cleaner::cleaned);
    cleaner.clean(paths, sizes, {}, false);

    // The completion signal must arrive once for the whole batch, no matter
    // how many user-owned paths were selected.
    QVERIFY(spy.wait(5000));
    QCOMPARE(spy.count(), 1);
    QCOMPARE(spy.first().at(0).toInt(), 3);
    QCOMPARE(spy.first().at(1).toULongLong(), 300ULL);
    QVERIFY(spy.first().at(2).toString().isEmpty());
    for (const QString &path : paths) {
        QVERIFY(!QFile::exists(path));
    }
}

void CoreTest::cleanerRemovesReadOnlyFilesAsUser()
{
    QTemporaryDir dir;
    QVERIFY(dir.isValid());

    const QString path = dir.filePath(QStringLiteral("readonly.cache"));
    QFile file(path);
    QVERIFY(file.open(QIODevice::WriteOnly));
    file.write(QByteArray(64, 'x'));
    file.close();
    QVERIFY(file.setPermissions(QFileDevice::ReadOwner));

    Cleaner cleaner;
    QSignalSpy spy(&cleaner, &Cleaner::cleaned);
    cleaner.clean({ path }, { { path, QVariant::fromValue<qulonglong>(64) } }, {}, false);

    QTRY_COMPARE(spy.count(), 1);
    QCOMPARE(spy.first().at(0).toInt(), 1);
    QCOMPARE(spy.first().at(1).toULongLong(), 64ULL);
    QVERIFY(spy.first().at(2).toString().isEmpty());
    QVERIFY(!QFile::exists(path));
}

void CoreTest::cleanerEmitsCleanedForMissingPaths()
{
    QTemporaryDir dir;
    QVERIFY(dir.isValid());
    const QString path = dir.filePath(QStringLiteral("already-gone.cache"));

    Cleaner cleaner;
    QSignalSpy spy(&cleaner, &Cleaner::cleaned);
    cleaner.clean({ path }, { { path, QVariant::fromValue<qulonglong>(123) } }, {}, false);

    QTRY_COMPARE(spy.count(), 1);
    QCOMPARE(spy.first().at(0).toInt(), 0);
    QCOMPARE(spy.first().at(1).toULongLong(), 0ULL);
    QVERIFY(spy.first().at(2).toString().isEmpty());
}

QTEST_GUILESS_MAIN(CoreTest)

#include "core_test.moc"
