// Kleaner landing page: localization, theme, release version and page gallery.
const REPO = 'VolRencs/Kleaner';
const LANG_KEY = 'kleaner-lang';
const THEME_KEY = 'kleaner-theme';

const root = document.documentElement;
const themeMeta = document.querySelector('meta[name="theme-color"]');
const reduceMotion = window.matchMedia('(prefers-reduced-motion: reduce)');
const lightScheme = window.matchMedia('(prefers-color-scheme: light)');

function readStorage(key) {
  try { return localStorage.getItem(key); } catch (e) { return null; }
}

function writeStorage(key, value) {
  try { localStorage.setItem(key, value); } catch (e) { /* private mode */ }
}

document.querySelectorAll('[data-year]').forEach(el => {
  el.textContent = String(new Date().getFullYear());
});

const I18N = {
  ru: {
    'doc.title': 'Kleaner — оптимизатор и монитор системы Linux',
    'nav.label': 'Основная навигация',
    'nav.top': 'Наверх',
    'theme.toLight': 'Включить светлую тему',
    'theme.toDark': 'Включить тёмную тему',
    'hero.eyebrow': 'Открытый код · Qt 6 + KDE',
    'hero.title': 'Мониторинг, службы и очистка <span class="grad">в одном приложении.</span>',
    'hero.desc': 'Kleaner показывает загрузку CPU, памяти, дисков и сети, управляет службами systemd и автозапуском, очищает кэши и журналы. Приложение собрано на Qt 6 и KDE Frameworks 6 для Arch Linux.',
    'hero.install': 'Установка',
    'hero.forArch': 'для Arch Linux',
    'hero.github': 'Исходный код',
    'hero.release': 'Последний релиз:',
    'alt.dashboard': 'Kleaner — обзор системы',
    'alt.resources': 'Kleaner — мониторинг ресурсов',
    'alt.processes': 'Kleaner — список процессов',
    'alt.services': 'Kleaner — службы systemd',
    'alt.startup': 'Kleaner — автозапуск',
    'alt.cleaner': 'Kleaner — очистка системы',
    'alt.hosts': 'Kleaner — редактор hosts',
    'alt.settings': 'Kleaner — настройки',
    'alt.about': 'Kleaner — о программе',
    'feat.eyebrow': 'Возможности',
    'feat.title': 'Всё под контролем',
    'feat.sub': 'Девять страниц: мониторинг, процессы, службы, автозапуск, очистка, hosts и настройки.',
    'f1t': 'Мониторинг системы',
    'f1d': 'CPU (общая и по ядрам), память, диск и сеть с обновлением раз в секунду.',
    'f2t': 'История метрик',
    'f2d': 'Графики за 60 секунд по нагрузке, памяти, диску и сети.',
    'f3t': 'Процессы',
    'f3d': 'Сортировка по столбцам, поиск по имени, пользователю и PID, завершение через SIGTERM и SIGKILL.',
    'f4t': 'Службы systemd',
    'f4d': 'Запуск, остановка, перезапуск и автозапуск юнитов через D-Bus и polkit.',
    'f5t': 'Автозапуск',
    'f5d': 'Записи из ~/.config/autostart и /etc/xdg/autostart: включение, отключение и правка.',
    'f6t': 'Очистка системы',
    'f6d': 'Корзина, кэши, /tmp, /var/log, systemd journal, кэш pacman и пакеты-сироты.',
    'f7t': '/etc/hosts',
    'f7d': 'Таблица записей с проверкой IPv4/IPv6 и атомарной записью через KAuth.',
    'f8t': 'Языки и оформление',
    'f8d': 'Русский и украинский интерфейс, смена языка без перезапуска, тёмная тема.',
    'gal.eyebrow': 'Страницы',
    'gal.title': 'Страницы приложения',
    'gal.sub': 'Скриншоты из обычной сессии: интерфейс и элементы управления.',
    'gal.hint': 'Прокрутите, чтобы смотреть',
    'dash.t': 'Обзор',
    'dash.d': 'Три кольцевых индикатора (CPU, память, корневой раздел) и таблица характеристик: хост, дистрибутив, ядро, модель CPU, пользователь и время работы. Ниже — накопители с занятым местом.',
    'dash.a': 'Кольцевые индикаторы: CPU, память, корневой раздел',
    'dash.b': 'Характеристики: хост, дистрибутив, ядро, CPU, пользователь, uptime',
    'dash.c': 'Накопители: точка монтирования, файловая система, занято/всего',
    'res.t': 'Ресурсы',
    'res.d': 'Пять общих графиков с историей за 60 секунд и раскладка нагрузки по ядрам. Данные накапливаются, пока приложение запущено, и не сбрасываются при переходе между страницами.',
    'res.a': 'CPU: загрузка и средняя нагрузка за 1/5/15 минут',
    'res.b': 'Память и swap',
    'res.c': 'Диск: чтение и запись; сеть: приём и передача',
    'proc.t': 'Процессы',
    'proc.d': 'Таблица процессов: сортировка щелчком по столбцу, поиск по имени, пользователю и PID. Список обновляется раз в 2 секунды, позиция прокрутки и выделенная строка сохраняются.',
    'proc.a': 'Столбцы: имя, PID, пользователь, CPU, память, RSS, состояние, команда',
    'proc.b': 'Завершение (SIGTERM) и принудительное завершение (SIGKILL)',
    'proc.c': 'Обновление по кнопке или автоматически раз в 2 секунды',
    'svc.t': 'Службы',
    'svc.d': 'Юниты systemd с описанием, состоянием и переключателем автозапуска. Запуск, остановка и перезапуск идут через D-Bus; пароль запрашивает polkit.',
    'svc.a': 'Запуск, остановка и перезапуск юнитов',
    'svc.b': 'Включение и отключение автозапуска (enable/disable)',
    'svc.c': 'Сортировка по имени, состоянию и автозапуску',
    'start.t': 'Автозапуск',
    'start.d': 'Записи из ~/.config/autostart и /etc/xdg/autostart. Системные записи при отключении копируются в пользовательский каталог.',
    'start.a': 'Включение и отключение записей',
    'start.b': 'Добавление, редактирование и удаление .desktop',
    'start.c': 'Поля: имя, команда, комментарий, значок',
    'clean.t': 'Очистка системы',
    'clean.d': 'Семь категорий с подсчётом размера. Отмечаете нужные пункты — приложение показывает итоговый объём и удаляет выбранное; выбор сохраняется между запусками.',
    'clean.a': 'Корзина, кэши приложений, отчёты о сбоях',
    'clean.b': 'Системные журналы: ротация и полная очистка архива journal',
    'clean.c': 'Кэш pacman и удаление пакетов-сирот',
    'hosts.t': 'Хосты',
    'hosts.d': 'Записи /etc/hosts в виде таблицы: адрес и имена хостов. Перед сохранением проверяются IPv4/IPv6 и имена, запись выполняется через KAuth.',
    'hosts.a': 'Просмотр, добавление, правка и удаление записей',
    'hosts.b': 'Проверка IPv4/IPv6 и имён хостов',
    'hosts.c': 'Сохранение через KAuth с подтверждением',
    'set.t': 'Настройки',
    'set.d': 'Стартовая страница, автозапуск при входе, поведение при закрытии (спросить, свернуть в трей, выйти), значок в трее и язык интерфейса. Настройки хранятся в ~/.config/kleanerrc.',
    'set.a': 'Стартовая страница приложения',
    'set.d2': 'Автозапуск при входе в систему',
    'set.b': 'Поведение при закрытии и значок в трее',
    'set.c': 'Язык интерфейса: системный, русский, украинский и другие',
    'about.t': 'О программе',
    'about.d': 'Версия, лицензия, автор и ссылки: сайт, репозиторий и трекер.',
    'about.a': 'Версия и лицензия GPL-3.0',
    'about.b': 'Ссылки на сайт, GitHub и трекер',
    'about.c': 'Stacer указан как исходный проект',
    'show.eyebrow': 'Технические детали',
    'show.title': 'Qt 6, KDE Frameworks 6 <span class="grad">и Wayland.</span>',
    'show.desc': 'Интерфейс — Qt Quick Controls с собственным тёмным стилем. Службы и процессы работают через системный D-Bus, очистка и /etc/hosts — через KAuth-helper с подтверждением polkit.',
    'c1': 'Одно окно и один процесс, без встроенного терминала',
    'c2': 'Systemd — через D-Bus, файловые операции — через KAuth',
    'c3': 'Arch Linux: сборка через PKGBUILD или CMake',
    'show.tech': 'Технологии:',
    'foot.tagline': 'Бесплатный оптимизатор и монитор системы Linux с открытым исходным кодом.',
    'foot.rel': 'Релизы',
    'foot.src': 'Исходный код',
    'foot.iss': 'Сообщить об ошибке',
    'foot.right': 'Открытый код &nbsp;•&nbsp; Лицензия GPL-3.0'
  },
  en: {
    'doc.title': 'Kleaner — Linux System Optimizer',
    'nav.label': 'Main navigation',
    'nav.top': 'To top',
    'theme.toLight': 'Switch to light theme',
    'theme.toDark': 'Switch to dark theme',
    'hero.eyebrow': 'Open source · Qt 6 + KDE',
    'hero.title': 'Monitoring, services and cleanup <span class="grad">in a single app.</span>',
    'hero.desc': 'Kleaner shows CPU, memory, disk and network usage, manages systemd services and startup entries, and cleans caches and logs. Built with Qt 6 and KDE Frameworks 6 for Arch Linux.',
    'hero.install': 'Install',
    'hero.forArch': 'for Arch Linux',
    'hero.github': 'Source code',
    'hero.release': 'Latest release:',
    'alt.dashboard': 'Kleaner — system overview',
    'alt.resources': 'Kleaner — resource monitoring',
    'alt.processes': 'Kleaner — process list',
    'alt.services': 'Kleaner — systemd services',
    'alt.startup': 'Kleaner — startup apps',
    'alt.cleaner': 'Kleaner — system cleaner',
    'alt.hosts': 'Kleaner — hosts editor',
    'alt.settings': 'Kleaner — settings',
    'alt.about': 'Kleaner — about',
    'feat.eyebrow': 'Features',
    'feat.title': 'Everything under control',
    'feat.sub': 'Nine pages: monitoring, processes, services, startup, cleanup, hosts and settings.',
    'f1t': 'System monitoring',
    'f1d': 'CPU (total and per core), memory, disk and network, refreshed every second.',
    'f2t': 'Metric history',
    'f2d': '60-second charts for load, memory, disk and network.',
    'f3t': 'Processes',
    'f3d': 'Sort by columns, search by name, user or PID, terminate with SIGTERM or SIGKILL.',
    'f4t': 'systemd services',
    'f4d': 'Start, stop, restart and enable units over D-Bus and polkit.',
    'f5t': 'Startup apps',
    'f5d': 'Entries from ~/.config/autostart and /etc/xdg/autostart: toggle and edit.',
    'f6t': 'System cleaner',
    'f6d': 'Trash, caches, /tmp, /var/log, systemd journal, pacman cache and orphan packages.',
    'f7t': '/etc/hosts',
    'f7d': 'Entry table with IPv4/IPv6 validation and an atomic write through KAuth.',
    'f8t': 'Languages and appearance',
    'f8d': 'Russian and Ukrainian interfaces, runtime language switching, dark theme.',
    'gal.eyebrow': 'Pages',
    'gal.title': 'Application pages',
    'gal.sub': 'Screenshots from a regular session: the interface and its controls.',
    'gal.hint': 'Scroll to explore',
    'dash.t': 'Overview',
    'dash.d': 'Three ring gauges (CPU, memory, root volume) and a spec table: host, distribution, kernel, CPU model, user and uptime. Below — mounted volumes with used space.',
    'dash.a': 'Ring gauges: CPU, memory, root volume',
    'dash.b': 'Spec table: host, distribution, kernel, CPU, user, uptime',
    'dash.c': 'Volumes: mount point, filesystem, used/total',
    'res.t': 'Resources',
    'res.d': 'Five overview charts with 60 seconds of history plus a per-core breakdown. Data accumulates while the app is running and is not reset when you switch pages.',
    'res.a': 'CPU: usage and 1/5/15-minute load average',
    'res.b': 'Memory and swap',
    'res.c': 'Disk: read and write; network: receive and transmit',
    'proc.t': 'Processes',
    'proc.d': 'Process table with click-to-sort columns and search by name, user or PID. The list refreshes every 2 seconds while the scroll position and selected row stay put.',
    'proc.a': 'Columns: name, PID, user, CPU, memory, RSS, state, command',
    'proc.b': 'Terminate (SIGTERM) and force-kill (SIGKILL)',
    'proc.c': 'Refresh by button or automatically every 2 seconds',
    'svc.t': 'Services',
    'svc.d': 'systemd units with description, state and an autostart switch. Start, stop and restart go over D-Bus; polkit asks for a password when needed.',
    'svc.a': 'Start, stop and restart units',
    'svc.b': 'Enable and disable autostart',
    'svc.c': 'Sort by name, state or autostart',
    'start.t': 'Startup apps',
    'start.d': 'Entries from ~/.config/autostart and /etc/xdg/autostart. Disabling a system entry copies it into your user directory.',
    'start.a': 'Enable and disable entries',
    'start.b': 'Add, edit and remove .desktop files',
    'start.c': 'Fields: name, command, comment, icon',
    'clean.t': 'System cleaner',
    'clean.d': 'Seven categories with size calculation. Tick the items you need, see the total size and remove them; selections persist across restarts.',
    'clean.a': 'Trash, application caches, crash reports',
    'clean.b': 'System logs: rotation and full journal archive cleanup',
    'clean.c': 'pacman cache and orphan package removal',
    'hosts.t': 'Hosts',
    'hosts.d': 'A table of /etc/hosts entries: address and hostnames. IPv4/IPv6 and names are validated before saving; the write goes through KAuth.',
    'hosts.a': 'View, add, edit and delete entries',
    'hosts.b': 'IPv4/IPv6 and hostname validation',
    'hosts.c': 'Save through KAuth with confirmation',
    'set.t': 'Settings',
    'set.d': 'Startup page, launch at login, close behavior (ask, minimize to tray, quit), tray icon and interface language. Settings are stored in ~/.config/kleanerrc.',
    'set.a': 'Application startup page',
    'set.d2': 'Launch at login',
    'set.b': 'Close behavior and tray icon',
    'set.c': 'Interface language: system, Russian, Ukrainian and more',
    'about.t': 'About',
    'about.d': 'Version, license, author and links: website, repository and issue tracker.',
    'about.a': 'Version and GPL-3.0 license',
    'about.b': 'Website, GitHub and issue tracker links',
    'about.c': 'Stacer credited as the original project',
    'show.eyebrow': 'Implementation',
    'show.title': 'Qt 6, KDE Frameworks 6 <span class="grad">and Wayland.</span>',
    'show.desc': 'The interface is Qt Quick Controls with its own dark theme. Services and processes use the system D-Bus, while cleanup and /etc/hosts go through the KAuth helper with polkit confirmation.',
    'c1': 'One window and one process, no embedded terminal',
    'c2': 'systemd over D-Bus, file operations through KAuth',
    'c3': 'Arch Linux: build with PKGBUILD or CMake',
    'show.tech': 'Technologies:',
    'foot.tagline': 'Free and open-source Linux system optimizer and monitor.',
    'foot.rel': 'Releases',
    'foot.src': 'Source code',
    'foot.iss': 'Report an issue',
    'foot.right': 'Open source &nbsp;•&nbsp; GPL-3.0 License'
  }
};

let lang = readStorage(LANG_KEY);
if (lang !== 'ru' && lang !== 'en') {
  lang = (navigator.language || 'en').toLowerCase().startsWith('ru') ? 'ru' : 'en';
}

let theme = readStorage(THEME_KEY);
if (theme !== 'light' && theme !== 'dark') {
  theme = lightScheme.matches ? 'light' : 'dark';
}

function updateThemeLabel() {
  const btn = document.getElementById('themeToggle');
  if (!btn) return;
  const key = root.dataset.theme === 'light' ? 'theme.toDark' : 'theme.toLight';
  const text = (I18N[lang] && I18N[lang][key]) || 'Toggle theme';
  btn.setAttribute('aria-label', text);
  btn.title = text;
}

function applyTheme(next, persist) {
  theme = next === 'light' ? 'light' : 'dark';
  root.dataset.theme = theme;
  if (themeMeta) themeMeta.setAttribute('content', theme === 'light' ? '#edf2f8' : '#0a0c10');
  if (persist) writeStorage(THEME_KEY, theme);
  updateThemeLabel();
}

function applyLang(next, persist) {
  lang = next === 'en' ? 'en' : 'ru';
  if (persist) writeStorage(LANG_KEY, lang);
  const dict = I18N[lang];
  root.lang = lang;
  document.title = dict['doc.title'];

  document.querySelectorAll('[data-i18n], [data-i18n-html]').forEach(el => {
    const key = el.dataset.i18n || el.dataset.i18nHtml;
    const value = dict[key];
    if (value == null) return;
    if (el.hasAttribute('data-i18n-html')) el.innerHTML = value;
    else el.textContent = value;
  });

  document.querySelectorAll('[data-i18n-aria]').forEach(el => {
    const value = dict[el.dataset.i18nAria];
    if (value != null) el.setAttribute('aria-label', value);
  });

  document.querySelectorAll('[data-i18n-alt]').forEach(el => {
    const value = dict[el.dataset.i18nAlt];
    if (value != null) el.setAttribute('alt', value);
  });

  document.querySelectorAll('[data-lang]').forEach(btn => {
    const active = btn.dataset.lang === lang;
    btn.classList.toggle('on', active);
    btn.setAttribute('aria-pressed', String(active));
  });

  updateThemeLabel();
}

document.querySelectorAll('[data-lang]').forEach(btn => {
  btn.addEventListener('click', () => applyLang(btn.dataset.lang, true));
});

const themeToggle = document.getElementById('themeToggle');
if (themeToggle) {
  themeToggle.addEventListener('click', () => {
    applyTheme(root.dataset.theme === 'light' ? 'dark' : 'light', true);
  });
}

if (lightScheme.addEventListener) {
  lightScheme.addEventListener('change', event => {
    const saved = readStorage(THEME_KEY);
    if (saved !== 'light' && saved !== 'dark') {
      applyTheme(event.matches ? 'light' : 'dark', false);
    }
  });
}

applyTheme(theme, false);
applyLang(lang, false);

// Live version from GitHub (fallback stays if the API is unreachable).
async function loadVersion() {
  const versionEls = document.querySelectorAll('[data-kleaner-version]');
  try {
    const res = await fetch('https://api.github.com/repos/' + REPO + '/releases/latest', {
      headers: { Accept: 'application/vnd.github+json' }
    });
    if (!res.ok) throw new Error('HTTP ' + res.status);
    const data = await res.json();
    const tag = String(data.tag_name || '').trim();
    if (tag) {
      versionEls.forEach(el => { el.textContent = tag.startsWith('v') ? tag : 'v' + tag; });
    }
  } catch (err) { /* keep fallback version */ }
}

const idle = window.requestIdleCallback || (fn => setTimeout(fn, 1200));
idle(loadVersion);

// Scroll to top for brand buttons.
document.querySelectorAll('[data-scroll-top]').forEach(btn => {
  btn.addEventListener('click', () => {
    window.scrollTo({ top: 0, behavior: reduceMotion.matches ? 'auto' : 'smooth' });
  });
});

// Single lightweight reveal effect; content stays visible without JS or with reduced motion.
(function reveal() {
  const items = document.querySelectorAll('[data-reveal]');
  if (!items.length || reduceMotion.matches || !('IntersectionObserver' in window)) return;

  let cardIndex = 0;
  items.forEach(el => {
    el.classList.add('reveal');
    if (el.classList.contains('feature-card')) {
      el.style.setProperty('--reveal-delay', `${(cardIndex % 4) * 55}ms`);
      cardIndex++;
    }
  });

  const io = new IntersectionObserver(entries => {
    entries.forEach(entry => {
      if (!entry.isIntersecting) return;
      entry.target.classList.add('vis');
      io.unobserve(entry.target);
    });
  }, { threshold: 0.12, rootMargin: '0px 0px -40px 0px' });

  items.forEach(el => io.observe(el));
})();

// Pinned scrollytelling gallery on desktop; vertical list on mobile/reduced motion.
(function scrollyGallery() {
  const section = document.querySelector('.gallery');
  if (!section) return;

  const track = section.querySelector('.gallery-track');
  const stage = section.querySelector('.gallery-stage');
  const slides = Array.from(section.querySelectorAll('.slide'));
  const dots = Array.from(section.querySelectorAll('.stage-rail button'));
  const counter = section.querySelector('[data-stage-current]');
  const hint = section.querySelector('.stage-hint');
  const rail = section.querySelector('.stage-rail');
  if (!track || !stage || !slides.length) return;

  const scrollyQuery = window.matchMedia('(min-width: 901px) and (prefers-reduced-motion: no-preference)');
  let current = -1;
  let raf = 0;

  const setActive = i => {
    if (i === current) return;
    current = i;
    slides.forEach((slide, k) => slide.classList.toggle('is-active', k === i));
    dots.forEach((dot, k) => {
      dot.classList.toggle('is-active', k === i);
      dot.classList.toggle('is-passed', k < i);
      dot.setAttribute('aria-current', k === i ? 'true' : 'false');
    });
    if (counter) {
      counter.textContent = String(i + 1).padStart(2, '0');
      if (counter.animate && !reduceMotion.matches) {
        counter.animate(
          [{ opacity: 0, transform: 'translateY(8px)' }, { opacity: 1, transform: 'none' }],
          { duration: 420, easing: 'cubic-bezier(.22,.61,.36,1)' }
        );
      }
    }
    if (hint) hint.classList.toggle('is-hidden', i > 0);
  };

  const resetListMode = () => {
    if (current === -1) return;
    current = -1;
    slides.forEach(slide => slide.classList.remove('is-active'));
    dots.forEach(dot => {
      dot.classList.remove('is-active', 'is-passed');
      dot.setAttribute('aria-current', 'false');
    });
    if (counter) counter.textContent = '01';
    if (rail) rail.style.removeProperty('--rail-fill');
    if (hint) hint.classList.remove('is-hidden');
  };

  const progress = () => {
    const rect = track.getBoundingClientRect();
    const span = rect.height - stage.offsetHeight;
    if (span <= 0) return 0;
    return Math.min(1, Math.max(0, -rect.top / span));
  };

  const update = () => {
    raf = 0;
    if (!root.classList.contains('scrolly')) {
      resetListMode();
      return;
    }
    const p = progress();
    setActive(Math.min(slides.length - 1, Math.floor(p * slides.length)));
    if (rail) rail.style.setProperty('--rail-fill', (p * 100).toFixed(2) + '%');
  };

  const schedule = () => {
    if (!raf) raf = requestAnimationFrame(update);
  };

  const syncMode = () => {
    root.classList.toggle('scrolly', scrollyQuery.matches);
    schedule();
  };

  window.addEventListener('scroll', schedule, { passive: true });
  window.addEventListener('resize', schedule);
  if (scrollyQuery.addEventListener) scrollyQuery.addEventListener('change', syncMode);
  else if (scrollyQuery.addListener) scrollyQuery.addListener(syncMode);

  dots.forEach((dot, i) => {
    dot.addEventListener('click', () => {
      if (!root.classList.contains('scrolly')) return;
      const top = track.getBoundingClientRect().top + window.scrollY;
      const span = track.offsetHeight - stage.offsetHeight;
      window.scrollTo({
        top: top + span * ((i + 0.5) / slides.length),
        behavior: reduceMotion.matches ? 'auto' : 'smooth'
      });
    });
  });

  if (!scrollyQuery.matches) root.classList.remove('scrolly');
  else root.classList.add('scrolly');
  update();
})();
