# Changelog

All notable changes to Kleaner are documented in this file.

## 1.4.1 — 2026-12-29

- Fixed deleting entries in the `/etc/hosts` editor: removed rows are now
  dropped from the saved file instead of being written back, and the helper
  rejects a stale write if the file changes during authentication.
- IPv4/IPv6 address validation in the hosts editor is now strict: IPv6 is
  checked with `QHostAddress`, and malformed addresses such as `:` or `1:2:3`
  are rejected.
- Fixed the system cleaner routing read-only user files to the privileged
  helper, where they were rejected and silently left behind. Stale paths that
  disappeared after scanning no longer leave the cleaner stuck in progress.
- Directory sizes no longer follow symlinks, matching what cleanup actually
  removes.
- Editing startup entries now removes stale localized `Name[...]`/`Comment[...]`
  values so the edited values are shown in every locale.
- Switching the interface language back to "System language" now also resets
  the default `QLocale`, so numbers and dates follow the system locale again.
- Raised the minimum KDE Frameworks version to 6.33 and replaced the deprecated
  `KConfigGroup::sync()` calls with `syncNow()`.
- Updated the website asset cache-busting version, AppStream screenshot links
  and the clang-format language standard.

## 1.4.0 — 2026-10-08

- Qt 6.12 is now the minimum supported version. The CMake build requires
  CMake 3.25 (`qt_standard_project_setup(REQUIRES 6.12)`); newer Qt releases
  are supported as well.
- The C++ singletons are registered in the QML module and bound to the engine
  with the new `QQmlEngine::setExternalSingletonInstance()` API, replacing
  `qmlRegisterSingletonInstance()`. QML tooling now sees every type, so
  `qmllint` runs clean.
- QML uses the new `Color` singleton instead of the `Qt.rgba()`,
  `Qt.lighter()`, `Qt.tint()` and `Qt.hsva()` helpers, and typed
  `Application.version`/`Application.layoutDirection` access.
- Settings has a "Launch at login" switch that installs or removes the XDG
  autostart entry for Kleaner.
- The autostart entry starts Kleaner hidden in the system tray when the tray is
  available and enabled; launching Kleaner manually still opens the window.
- Cancelling or denying the polkit authentication prompt now ends the cleanup
  with an error message instead of leaving the progress message on screen.
- Animations follow the platform "reduce motion" accessibility preference.
- Build cleanup: the unused QtSvg link was dropped (the SVG icon plugins stay
  a runtime dependency), and the translation lookup no longer probes a path
  that never existed.

## 1.3.3 — 2026-09-15

- The system cleaner's expand chevron is now a round Kirigami icon button;
  the previous stock button drew a square hover highlight and focus ring.
- Trash is a single atomic cleaner category: its internal files/info entries
  are no longer listed and selecting it empties the whole trash at once.
- The privileged cleanup helper accepts a narrower set of paths: the unused
  /var/tmp entry was removed and package cache deletions are limited to
  /var/cache/pacman/pkg.
- Modernized the C++ code: the project builds with C++23 and uses QDirListing
  iterators, std::ranges algorithms, QTranslator::load(QLocale) and
  QLocale::codeToLanguage.
- QML property accesses to parent components are now qualified, and CI builds
  with clang++ in addition to GCC.

## 1.3.2 — 2026-09-14

- Fixed the process list scrolling away while it refreshes: the list now uses
  a `TableView`, which keeps the viewport exactly where the user scrolled while
  the rows are re-sorted live every two seconds. This is the same approach the
  KDE System Monitor process tab uses; the previous `ListView` shifted its
  content origin on every row move.
- The services and startup applications lists were moved to the same
  `TableView` based view, so all updating lists behave consistently.
- Fixed the window title repeating the application name (for example
  “Kleaner — Resources — Kleaner”): the title now contains only the page name,
  and the platform appends the application name as usual.
- Internal cleanup: removed unused data fields, map entries and QML members.
- Build cleanup: Qt's automatic plugin package inclusion is disabled, so the
  configure step no longer warns about optional Vulkan, SerialPort, Quick3D and
  Wayland dependencies that Kleaner never uses.

## 1.3.1 — 2026-09-14

- Fixed the storage usage bars on the dashboard flickering: the disk list no
  longer rebuilds its delegate items on every monitoring tick, so the bars now
  animate smoothly from their current value instead of resetting to zero and
  growing again.
- Build cleanup: disabled the QML import scan (the QML plugins are loaded at
  runtime) and declared `wayland-protocols` as a build dependency.

## 1.3.0 — 2026-09-14

The interface was rebuilt on top of the Kirigami application framework and the
whole application now shares one consistent, style-independent look.

- The window is now a `Kirigami.ApplicationWindow` with a `PageRow`, a permanent
  non-modal sidebar and a `PagePool`, so pages keep their state (scroll
  position, filters, selections) when switching between them. The hand-made
  scroll view and its re-parented scrollbar were removed.
- The Qt Quick Controls style is pinned to `Basic`, so the application looks
  identical no matter where it is launched from or which platform style is
  installed.
- One dark theme instead of three competing palettes: the full Kirigami colour
  set is derived from the `Design` tokens, and the app palette lives only in
  `main.cpp`.
- New shared controls: styled inline messages with a rounded close button,
  confirmation dialogs with a destructive button variant, separators, and
  placeholder messages with helpful actions for every empty state.
- Buttons received a tonal primary variant, and the refresh buttons show a
  Kirigami busy indicator instead of a rotated, badly scaled icon.
- Dialogs use `Kirigami.FormLayout`, open with the first field focused and
  wrap long text; the settings combo boxes no longer lose their bindings.
- Charts now fill every series with the same translucent area as KDE System
  Monitor, use the system font and locale-aware numbers, and only sample the
  resource history while the charts are visible.
- The system cleaner reports progress and results through the shared inline
  message, destructive actions ask for confirmation, and the hosts editor
  tracks unsaved changes.
- Window size is remembered between sessions, the window title reflects the
  current page, search fields support Ctrl+F, and the language selector shows
  "English" instead of "American English".
- Russian and Ukrainian translations were updated for all new strings.

## 1.2.2 — 2026-09-14

- Fixed the system cleaner getting stuck on "Cleaning…" when more than one
  user-owned path was selected (for example application caches): the completion
  counter was incremented per path but decremented once for the whole batch, so
  the finished signal never arrived.

## 1.2.1 — 2026-09-14

- Fixed the interface language selector not offering English explicitly:
  English is the source language and was previously only reachable through the
  system locale fallback.

## 1.2.0 — 2026-09-14

- Fixed disk I/O rates being stuck at zero: `/sys/block` entries are symlinks
  and were skipped by the device enumeration.
- Fixed network interface detection ignoring route flags and preferring tunnel
  interfaces over the physical default route.
- The hosts editor keeps the last known good file if `/etc/hosts` cannot be
  read and refuses to save over external modifications instead of replacing the
  file with a partial list.
- The privileged helper validates canonical paths, only removes packages that
  are still actual orphans and reports partial results when a step fails.
- User-owned cleanup paths are deleted off the GUI thread, so large caches no
  longer freeze the window.
- Process CPU usage for newly seen and reused PIDs is baselined instead of
  attributing a whole lifetime of CPU time to one sample.
- The system cleaner selection is synced to disk immediately, so it survives a
  crash.
- Startup entries are written into the existing `[Desktop Entry]` group;
  creation uses an exclusive file name claim.
- Interface polish: KDE-style inset rounded highlights for list rows, the
  sidebar and sort headers, with the overlay scrollbar kept clear of both the
  card corners and the highlight.
- The refresh buttons on Processes, Services and Startup Apps spin their icon
  and are disabled while loading; startup entries are now scanned off the GUI
  thread.
- The Resources legend is more compact and uses KDE-style colour bars; CPU
  cores are coloured with the same hue-wheel algorithm as KDE System Monitor,
  so no two cores share a colour.
- Dead code and unused dependencies removed (`kquickcharts`, `qt6-wayland`,
  `Qt6::Network`, unused properties and signals); QML delegates use
  `pragma ComponentBehavior: Bound` with required properties.
- Build system, CI, packaging and translations polished: modern CMake targets,
  pinned GitHub Actions, PKGBUILD checks, only complete Russian and Ukrainian
  catalogs are shipped.

## 1.1.0 — 2026-09-14

- Resources: per-core CPU history on a single chart with translucent gradient
  areas, live min/avg/max statistics and a legend with current values.
  Hovering a legend entry highlights the corresponding series.
- System Cleaner: the whole privileged cleanup (files, orphan packages and the
  systemd journal) now runs as one KAuth action, so a single password prompt is
  shown. The journal is rotated and vacuumed completely.
- System Cleaner: new temporary files (`/tmp`) category that skips session
  sockets, per-service private directories and files touched within the last
  hour.
- System Cleaner: the exact freed size and the number of removed items are
  reported in a summary at the bottom of the page.
- Processes: the automatic two-second refresh re-sorts the list, so the busiest
  processes move to the top; the scroll offset and the selected process are
  still preserved.
- Fixed privileged cleanup and hosts saving that never ran because the KAuth
  jobs were not started.
- Fixed the interface language and close-behaviour selectors falling back to
  the first entry after a restart.
- Fixed launching from the application menu by registering the correct D-Bus
  name, and the duplicate "Quit" entry in the tray menu.
- Scrollbars are thin themed overlays on the window edge that no longer reserve
  layout space, and buttons centre their contents.

## 1.0.0 — 2026-09-14

First release of Kleaner as an independent project.

- Complete UI rewrite on Qt Quick Controls / QML with a modern dark design
  system (`Design`, `App*` controls, sidebar navigation).
- Dashboard with live CPU, memory and disk gauges, storage breakdown and
  system information.
- Resources page with persistent 60-second history for CPU, load, memory,
  swap, disk and network.
- Processes page: sortable columns, filtering, manual refresh and a
  non-intrusive two-second auto-refresh that keeps the scroll position.
- Services page: systemd units over D-Bus, sorting by name/state/startup,
  start/stop/restart and enable/disable through polkit.
- System cleaner: trash, application caches, system logs, systemd journal,
  pacman package cache, orphan packages and crash reports. Selections persist
  between sessions and privileged cleanup runs through KAuth.
- Hosts editor with atomic writes through the KAuth helper.
- Startup applications editor with atomic `.desktop` writes.
- System tray support with a compact vector icon.
- Runtime language switching; complete Russian and Ukrainian translations.
- Packaging: Arch Linux PKGBUILD, AppStream metadata and desktop entry.
