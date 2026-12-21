'use strict';
(() => {
  const root = document.documentElement;
  const THEME_KEY = 'skazi-theme';
  const A11Y_KEY = 'skazi-a11y-v1';
  const THEME_ORDER = ['auto', 'light', 'dark'];
  const darkQuery = matchMedia('(prefers-color-scheme: dark)');

  const readStore = (key, fallback) => {
    try { return JSON.parse(localStorage.getItem(key)) ?? fallback; } catch { return fallback; }
  };
  const writeStore = (key, value) => {
    try { localStorage.setItem(key, typeof value === 'string' ? value : JSON.stringify(value)); } catch {}
  };

  let themePref = (() => {
    try {
      const value = localStorage.getItem(THEME_KEY);
      return THEME_ORDER.includes(value) ? value : 'auto';
    } catch { return 'auto'; }
  })();

  const resolvedTheme = pref => pref === 'dark' || (pref !== 'light' && darkQuery.matches) ? 'dark' : 'light';
  const themeIcons = {
    auto: '<svg viewBox="0 0 24 24" aria-hidden="true"><circle cx="12" cy="12" r="8.5"/><path d="M12 3.5v17a8.5 8.5 0 0 0 0-17Z" fill="currentColor" stroke="none"/></svg>',
    light: '<svg viewBox="0 0 24 24" aria-hidden="true"><circle cx="12" cy="12" r="4.2"/><path d="M12 2.5v2.4M12 19.1v2.4M4.9 4.9l1.7 1.7M17.4 17.4l1.7 1.7M2.5 12h2.4M19.1 12h2.4M4.9 19.1l1.7-1.7M17.4 6.6l1.7-1.7"/></svg>',
    dark: '<svg viewBox="0 0 24 24" aria-hidden="true"><path d="M19.5 14.2A7.8 7.8 0 0 1 9.8 4.5a7.8 7.8 0 1 0 9.7 9.7Z"/></svg>'
  };
  const themeLabel = { auto: 'Auto', light: 'Light', dark: 'Dark' };

  let themeButtons = [];
  let liveRegion = null;
  const announce = message => {
    if (!liveRegion) {
      liveRegion = document.createElement('span');
      liveRegion.className = 'sr';
      liveRegion.setAttribute('role', 'status');
      liveRegion.setAttribute('aria-live', 'polite');
      document.body.appendChild(liveRegion);
    }
    liveRegion.textContent = '';
    setTimeout(() => { liveRegion.textContent = message; }, 30);
  };

  const ensureColorReveals = theme => {
    if (theme !== 'light') return;
    for (const image of document.querySelectorAll('.hero-color-reveal,.story-color-reveal')) {
      if (image.dataset.src && !image.dataset.loaded) {
        image.src = image.dataset.src;
        image.dataset.loaded = '1';
      }
    }
  };

  const reflectTheme = () => {
    const theme = resolvedTheme(themePref);
    root.dataset.theme = theme;
    root.dataset.themePref = themePref;
    const meta = document.querySelector('meta[name="theme-color"]');
    if (meta) meta.setAttribute('content', theme === 'light' ? '#f4f6fa' : '#0c0c0c');
    const toggle = document.getElementById('theme-toggle');
    if (toggle) {
      toggle.innerHTML = themeIcons[themePref];
      toggle.setAttribute('aria-label', 'Theme: ' + themeLabel[themePref] + '. Switch theme');
      toggle.setAttribute('title', 'Theme: ' + themeLabel[themePref] + ' — click to switch');
    }
    for (const button of themeButtons) button.setAttribute('aria-pressed', String(button.dataset.themePref === themePref));
    ensureColorReveals(theme);
    document.dispatchEvent(new CustomEvent('skazi-theme-change', { detail: { pref: themePref, theme } }));
  };

  const setThemePref = pref => {
    themePref = THEME_ORDER.includes(pref) ? pref : 'auto';
    writeStore(THEME_KEY, themePref);
    reflectTheme();
    announce('Theme set to ' + themeLabel[themePref] + (themePref === 'auto' ? ' (' + resolvedTheme('auto') + ')' : ''));
  };

  darkQuery.addEventListener('change', () => {
    if (themePref === 'auto') reflectTheme();
  });

  // Header controls: theme switcher and accessibility button.
  const header = document.querySelector('body > header') || document.querySelector('header');
  if (header && !document.getElementById('theme-toggle')) {
    const tools = document.createElement('div');
    tools.className = 'header-tools';
    tools.innerHTML =
      '<button class="chrome-btn" id="theme-toggle" type="button"></button>' +
      '<button class="chrome-btn" id="a11y-toggle" type="button" aria-haspopup="dialog" aria-controls="a11y-dialog" aria-label="Accessibility options" title="Accessibility options">' +
      '<svg viewBox="0 0 24 24" aria-hidden="true"><circle cx="12" cy="4.2" r="1.9"/><path d="M4.5 8.6c2.4.8 4.9 1.2 7.5 1.2s5.1-.4 7.5-1.2M12 9.8v4.6m0 0-3.4 5.6M12 14.4l3.4 5.6"/></svg>' +
      '</button>';
    const cta = header.querySelector('#header-download, a.button, .button.small');
    header.insertBefore(tools, cta || null);
    document.getElementById('theme-toggle').addEventListener('click', () => {
      const next = THEME_ORDER[(THEME_ORDER.indexOf(themePref) + 1) % THEME_ORDER.length];
      setThemePref(next);
    });
  }

  // Accessibility settings.
  const defaults = { contrast: false, motion: false, text: 'normal' };
  let a11y = Object.assign({}, defaults, readStore(A11Y_KEY, {}));
  if (!['normal', 'large', 'xlarge'].includes(a11y.text)) a11y.text = 'normal';

  const applyA11y = () => {
    if (a11y.contrast) root.dataset.a11yContrast = 'high'; else delete root.dataset.a11yContrast;
    if (a11y.motion) root.dataset.a11yMotion = 'reduce'; else delete root.dataset.a11yMotion;
    if (a11y.text !== 'normal') root.dataset.a11yText = a11y.text; else delete root.dataset.a11yText;
    const contrastSwitch = document.getElementById('a11y-contrast');
    const motionSwitch = document.getElementById('a11y-motion');
    if (contrastSwitch) contrastSwitch.setAttribute('aria-checked', String(a11y.contrast));
    if (motionSwitch) motionSwitch.setAttribute('aria-checked', String(a11y.motion));
    for (const button of document.querySelectorAll('[data-text-size]')) {
      button.setAttribute('aria-pressed', String(button.dataset.textSize === a11y.text));
    }
    writeStore(A11Y_KEY, a11y);
  };
  const updateA11y = (patch, message) => {
    a11y = Object.assign({}, a11y, patch);
    applyA11y();
    const status = document.getElementById('a11y-status');
    if (status && message) status.textContent = message;
    if (message) announce(message);
  };

  let a11yDialog = document.getElementById('a11y-dialog');
  if (!a11yDialog) {
    a11yDialog = document.createElement('dialog');
    a11yDialog.id = 'a11y-dialog';
    a11yDialog.className = 'a11y-dialog';
    a11yDialog.setAttribute('aria-labelledby', 'a11y-title');
    a11yDialog.innerHTML =
      '<div class="a11y-head"><div><p class="micro">DISPLAY &amp; ACCESSIBILITY</p><h2 id="a11y-title">Make it yours.</h2></div>' +
      '<button type="button" class="a11y-close" id="a11y-close" aria-label="Close accessibility options">×</button></div>' +
      '<div class="a11y-section"><p class="a11y-label" id="a11y-theme-label">Theme</p><div class="a11y-seg" role="group" aria-labelledby="a11y-theme-label">' +
      '<button type="button" class="a11y-opt" data-theme-pref="auto" aria-pressed="false">Auto</button>' +
      '<button type="button" class="a11y-opt" data-theme-pref="light" aria-pressed="false">Light</button>' +
      '<button type="button" class="a11y-opt" data-theme-pref="dark" aria-pressed="false">Dark</button></div></div>' +
      '<div class="a11y-row"><div><span class="a11y-row-title">High contrast</span><small>Solid surfaces and stronger borders.</small></div>' +
      '<button type="button" class="switch" id="a11y-contrast" role="switch" aria-checked="false" aria-label="High contrast"><span></span></button></div>' +
      '<div class="a11y-row"><div><span class="a11y-row-title">Reduce motion</span><small>Turns off animations and transitions.</small></div>' +
      '<button type="button" class="switch" id="a11y-motion" role="switch" aria-checked="false" aria-label="Reduce motion"><span></span></button></div>' +
      '<div class="a11y-row"><div><span class="a11y-row-title">Text size</span><small>Scale the whole interface.</small></div>' +
      '<div class="a11y-seg" role="group" aria-label="Text size"><button type="button" class="a11y-opt" data-text-size="normal" aria-pressed="false">A</button>' +
      '<button type="button" class="a11y-opt" data-text-size="large" aria-pressed="false">A+</button>' +
      '<button type="button" class="a11y-opt" data-text-size="xlarge" aria-pressed="false">A++</button></div></div>' +
      '<p class="a11y-status" id="a11y-status" role="status" aria-live="polite"></p>' +
      '<div class="a11y-foot"><button type="button" class="text-link" id="a11y-reset">Reset to defaults</button>' +
      '<a class="text-link" id="a11y-skip" href="#main">Skip to content ↓</a></div>';
    document.body.appendChild(a11yDialog);
  }
  themeButtons = [...a11yDialog.querySelectorAll('[data-theme-pref]')];

  const a11yToggle = document.getElementById('a11y-toggle');
  if (a11yToggle) {
    a11yToggle.addEventListener('click', () => {
      if (typeof a11yDialog.showModal === 'function') a11yDialog.showModal(); else a11yDialog.setAttribute('open', '');
      a11yDialog.querySelector('#a11y-close')?.focus();
    });
  }
  a11yDialog.addEventListener('close', () => {
    const restore = () => a11yToggle?.focus();
    restore();
    requestAnimationFrame(restore);
    setTimeout(restore, 0);
  });
  a11yDialog.querySelector('#a11y-close')?.addEventListener('click', () => a11yDialog.close?.());
  a11yDialog.addEventListener('click', event => {
    if (event.target === a11yDialog) a11yDialog.close?.();
  });
  for (const button of themeButtons) {
    button.addEventListener('click', () => {
      setThemePref(button.dataset.themePref);
      const status = document.getElementById('a11y-status');
      if (status) status.textContent = 'Theme: ' + themeLabel[themePref];
    });
  }
  document.getElementById('a11y-contrast')?.addEventListener('click', () => {
    updateA11y({ contrast: !a11y.contrast }, !a11y.contrast ? 'High contrast on' : 'High contrast off');
  });
  document.getElementById('a11y-motion')?.addEventListener('click', () => {
    updateA11y({ motion: !a11y.motion }, !a11y.motion ? 'Reduced motion on' : 'Reduced motion off');
  });
  for (const button of a11yDialog.querySelectorAll('[data-text-size]')) {
    button.addEventListener('click', () => {
      const labels = { normal: 'Normal', large: 'Large', xlarge: 'Extra large' };
      updateA11y({ text: button.dataset.textSize }, 'Text size: ' + labels[button.dataset.textSize]);
    });
  }
  document.getElementById('a11y-reset')?.addEventListener('click', () => {
    updateA11y(Object.assign({}, defaults), 'Accessibility settings reset');
    setThemePref('auto');
  });
  document.getElementById('a11y-skip')?.addEventListener('click', event => {
    event.preventDefault();
    a11yDialog.close?.();
    const main = document.getElementById('main');
    if (main) { main.focus({ preventScroll: false }); main.scrollIntoView(); }
  });

  // Mark the active navigation item for the current page.
  for (const link of document.querySelectorAll('#main-navigation a')) {
    const href = link.getAttribute('href') || '';
    if (link.hasAttribute('aria-current')) continue;
    if (location.pathname.endsWith('/whats-new/') && /whats-new/.test(href)) link.setAttribute('aria-current', 'page');
  }

  reflectTheme();
  applyA11y();
})();
