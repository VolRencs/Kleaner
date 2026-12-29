// SPDX-FileCopyrightText: 2026 VolRen
// SPDX-License-Identifier: GPL-3.0-only

#include "models/cleaner_model.h"
#include "models/process_model.h"
#include "models/service_model.h"
#include "models/startup_app_model.h"
#include "settings.h"
#include "tray.h"

#include "Info/cpu_info.h"
#include "Info/disk_info.h"
#include "Info/memory_info.h"
#include "Info/network_info.h"
#include "Info/system_info.h"
#include "Utils/format.h"
#include "Utils/hosts.h"

#include <QApplication>
#include <QDebug>
#include <QIcon>
#include <QLibraryInfo>
#include <QLocale>
#include <QPalette>
#include <QQmlApplicationEngine>
#include <QQuickStyle>
#include <QQuickWindow>
#include <QTimer>
#include <QTranslator>

#include <KDBusService>

namespace
{
void applyDarkPalette()
{
    const QColor window(0x0f, 0x11, 0x15);
    const QColor surface(0x16, 0x1a, 0x21);
    const QColor surfaceHover(0x1c, 0x21, 0x2b);
    const QColor elevated(0x1a, 0x1f, 0x28);
    const QColor border(0x23, 0x2a, 0x35);
    const QColor text(0xee, 0xf1, 0xf6);
    const QColor textFaint(0x5f, 0x6a, 0x7c);
    const QColor accent(0x3d, 0xae, 0xe9);
    const QColor accentDark(0x08, 0x13, 0x1a);
    const QColor highlightText(0xa7, 0x8b, 0xfa);

    QPalette palette;
    palette.setColor(QPalette::Window, window);
    palette.setColor(QPalette::WindowText, text);
    palette.setColor(QPalette::Base, surface);
    palette.setColor(QPalette::AlternateBase, surfaceHover);
    palette.setColor(QPalette::ToolTipBase, elevated);
    palette.setColor(QPalette::ToolTipText, text);
    palette.setColor(QPalette::Text, text);
    palette.setColor(QPalette::Button, surfaceHover);
    palette.setColor(QPalette::ButtonText, text);
    palette.setColor(QPalette::BrightText, Qt::white);
    palette.setColor(QPalette::Light, border);
    palette.setColor(QPalette::Midlight, surfaceHover);
    palette.setColor(QPalette::Mid, border);
    palette.setColor(QPalette::Dark, window);
    palette.setColor(QPalette::Shadow, Qt::black);
    palette.setColor(QPalette::Highlight, accent);
    palette.setColor(QPalette::HighlightedText, accentDark);
    palette.setColor(QPalette::Link, accent);
    palette.setColor(QPalette::LinkVisited, highlightText);
    palette.setColor(QPalette::PlaceholderText, textFaint);
    palette.setColor(QPalette::Accent, accent);

    palette.setColor(QPalette::Disabled, QPalette::WindowText, textFaint);
    palette.setColor(QPalette::Disabled, QPalette::Text, textFaint);
    palette.setColor(QPalette::Disabled, QPalette::ButtonText, textFaint);
    palette.setColor(QPalette::Disabled, QPalette::Highlight, border);
    palette.setColor(QPalette::Disabled, QPalette::HighlightedText, textFaint);

    QApplication::setPalette(palette);
}
}

int main(int argc, char *argv[])
{
    QApplication app(argc, argv);
    app.setQuitOnLastWindowClosed(false);

    // KDBusService derives its bus name as reversed organizationDomain + applicationName,
    // which must result in org.volren.kleaner to match the desktop id and the D-Bus
    // session service file used for activation from the application menu.
    app.setOrganizationDomain(QStringLiteral("volren.org"));
    app.setApplicationName(QStringLiteral("kleaner"));
    app.setApplicationDisplayName(QStringLiteral("Kleaner"));
    app.setApplicationVersion(QStringLiteral(KLEANER_VERSION));
    app.setDesktopFileName(QStringLiteral(KLEANER_DESKTOP_NAME));
    app.setWindowIcon(QIcon::fromTheme(QStringLiteral(KLEANER_DESKTOP_NAME), QIcon(QStringLiteral(":/kleaner-circle.svg"))));

    // Created before the models so that a duplicate launch quits immediately
    // instead of building the whole application state first.
    KDBusService dbusService(KDBusService::Unique);

    // Kleaner styles itself completely, so the Qt Quick Controls style is
    // pinned instead of depending on the Qt installation layout or the
    // platform style. This keeps the build-tree and installed binaries
    // visually identical.
    QQuickStyle::setStyle(QStringLiteral("Basic"));

    applyDarkPalette();

    Settings settings;

    QTranslator appTranslator;
    QTranslator qtTranslator;
    auto applyLanguage = [&settings, &appTranslator, &qtTranslator] {
        QCoreApplication::removeTranslator(&appTranslator);
        QCoreApplication::removeTranslator(&qtTranslator);

        const QString configured = settings.language();
        const QLocale locale = configured.isEmpty() ? QLocale::system() : QLocale(configured);
        // Keep numeric/date formatting in sync when switching back to the
        // system language as well, not only when an explicit language is set.
        QLocale::setDefault(locale);

        // QTranslator::load() walks the locale's UI languages itself, so the
        // ru-RU -> ru fallback chain does not have to be built by hand.
        for (const QString &directory : Settings::translationDirectories()) {
            if (appTranslator.load(locale, QStringLiteral("kleaner"), QStringLiteral("_"), directory)) {
                QCoreApplication::installTranslator(&appTranslator);
                break;
            }
        }

        // Qt's own strings (dialogs, controls) and KDE framework messages.
        const QString qtDirectory = QLibraryInfo::path(QLibraryInfo::TranslationsPath);
        if (qtTranslator.load(locale, QStringLiteral("qtbase"), QStringLiteral("_"), qtDirectory)) {
            QCoreApplication::installTranslator(&qtTranslator);
        }
    };
    applyLanguage();

    CpuInfo cpuInfo;
    MemoryInfo memoryInfo;
    NetworkInfo networkInfo;
    DiskInfo diskInfo;
    SystemInfo systemInfo;
    Format format;
    Tray tray;
    Hosts hosts;
    CleanerModel cleanerModel;
    ProcessModel processModel;
    ServiceModel serviceModel;
    StartupAppModel startupAppModel;

    QQmlApplicationEngine engine;

    // The C++ singletons are declared in the QML module and bound to the
    // engine here, before the first QML file is loaded.
    const auto registerSingletonInstance = [&engine](const QString &typeName, QObject *instance) {
        if (!engine.setExternalSingletonInstance(QStringLiteral("Kleaner"), typeName, instance)) {
            qWarning() << "Kleaner: failed to register the QML singleton" << typeName;
        }
    };

    registerSingletonInstance(QStringLiteral("Cpu"), &cpuInfo);
    registerSingletonInstance(QStringLiteral("Memory"), &memoryInfo);
    registerSingletonInstance(QStringLiteral("Network"), &networkInfo);
    registerSingletonInstance(QStringLiteral("Disks"), &diskInfo);
    registerSingletonInstance(QStringLiteral("SystemInformation"), &systemInfo);
    registerSingletonInstance(QStringLiteral("Format"), &format);
    registerSingletonInstance(QStringLiteral("Settings"), &settings);
    registerSingletonInstance(QStringLiteral("Tray"), &tray);
    registerSingletonInstance(QStringLiteral("Hosts"), &hosts);
    registerSingletonInstance(QStringLiteral("Cleaner"), &cleanerModel);
    registerSingletonInstance(QStringLiteral("Processes"), &processModel);
    registerSingletonInstance(QStringLiteral("Services"), &serviceModel);
    registerSingletonInstance(QStringLiteral("StartupApps"), &startupAppModel);

    QObject::connect(&dbusService, &KDBusService::activateRequested, &engine, [&engine](const QStringList &, const QString &) {
        const QList<QObject *> rootObjects = engine.rootObjects();
        if (rootObjects.isEmpty()) {
            return;
        }
        if (auto *window = qobject_cast<QQuickWindow *>(rootObjects.constFirst())) {
            window->show();
            window->raise();
            window->requestActivate();
        }
    });

    engine.loadFromModule("Kleaner", "Main");
    if (engine.rootObjects().isEmpty()) {
        return 1;
    }

    QObject::connect(&settings, &Settings::languageChanged, &engine, [&applyLanguage, &engine] {
        applyLanguage();
        engine.retranslate();
    });

    QTimer updateTimer;
    updateTimer.setInterval(1000);
    QObject::connect(&updateTimer, &QTimer::timeout, &app, [&] {
        cpuInfo.update();
        memoryInfo.update();
        networkInfo.update();
        diskInfo.update();
        systemInfo.update();
    });
    updateTimer.start();

    QObject::connect(&tray, &Tray::quitRequested, &app, &QCoreApplication::quit);
    QObject::connect(&app, &QCoreApplication::aboutToQuit, &settings, &Settings::sync);

    return app.exec();
}
