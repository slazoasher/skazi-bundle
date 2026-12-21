'use strict';
(() => {
  const storage = area => { try { return window[area]; } catch { return null; } };
  const read = (area, key) => { try { return storage(area)?.getItem(key) ?? null; } catch { return null; } };
  const write = (area, key, value) => { try { storage(area)?.setItem(key, value); } catch {} };
  const remove = (area, key) => { try { storage(area)?.removeItem(key); } catch {} };

  const UPDATE_KEY = 'skazi-update-dismissed-v1.37';
  const updateBar = document.getElementById('update-bar');
  if (updateBar) {
    remove('localStorage', UPDATE_KEY);
    const autoHide = Number(updateBar.dataset.autohide || 30000);
    const hideBar = () => {
      if (updateBar.hidden || updateBar.classList.contains('is-leaving')) return;
      updateBar.classList.add('is-leaving');
      setTimeout(() => { updateBar.hidden = true; }, 350);
    };
    document.getElementById('update-dismiss')?.addEventListener('click', () => { updateBar.hidden = true; });
    if (Number.isFinite(autoHide) && autoHide > 0) setTimeout(hideBar, Math.max(0, autoHide - 350));
  }

  const mac = /mac/i.test(navigator.userAgentData?.platform || navigator.platform || navigator.userAgent);
  const exe = 'SKAZI.Bundle.Setup.exe';
  const pkg = 'SKAZI.Bundle.pkg';
  const latestBase = 'https://github.com/slazoasher/skazi-bundle/releases/latest/download/';
  const releasePage = 'https://github.com/slazoasher/skazi-bundle/releases/latest';
  const meta = document.getElementById('download-meta');
  const hero = document.getElementById('hero-download');
  const headerDownload = document.getElementById('header-download');
  const popupMeta = document.getElementById('popup-download-meta');
  const popupWindows = document.getElementById('popup-windows-download');
  const popupMac = document.getElementById('popup-mac-download');
  const popupPreferred = document.getElementById('popup-preferred');
  const downloadDialog = document.getElementById('download-dialog');
  const mobile = document.getElementById('mobile-download');
  const mobileLink = document.getElementById('mobile-download-link');
  const versionChip = document.getElementById('hero-version');
  const updateVersion = document.getElementById('update-version');
  const countEls = [document.getElementById('download-count'), document.getElementById('popup-download-count')].filter(Boolean);
  const checksumWindows = document.getElementById('checksum-windows');
  const checksumMac = document.getElementById('checksum-mac');
  const checksums = document.getElementById('download-checksums');

  if (mobileLink && mac) {
    mobileLink.href = latestBase + pkg;
    mobileLink.textContent = 'Download for Mac';
  }
  if (popupWindows && popupMac) {
    popupWindows.classList.toggle('is-preferred', !mac);
    popupMac.classList.toggle('is-preferred', mac);
    if (popupPreferred) {
      popupPreferred.hidden = false;
      popupPreferred.textContent = mac ? 'Detected macOS. Grab the .pkg installer below.' : 'Detected Windows. Grab the .exe installer below.';
    }
  }

  const formatDate = iso => {
    if (!iso) return '';
    const date = new Date(iso);
    return Number.isNaN(date.valueOf()) ? '' : date.toLocaleDateString('en-GB', { day: 'numeric', month: 'short', year: 'numeric', timeZone: 'UTC' });
  };
  const formatSize = bytes => bytes ? Math.round(bytes / 1e6) + ' MB' : '';
  const formatCount = value => new Intl.NumberFormat('en-US').format(value);
  const digestOf = asset => String(asset?.digest || asset?.sha256 || '').replace(/^sha256:/i, '');
  const applyRelease = release => {
    if (!release) return;
    const assets = Array.isArray(release.assets) ? release.assets : [];
    const win = assets.find(asset => /\.exe$/i.test(asset.name));
    const macAsset = assets.find(asset => /\.pkg$/i.test(asset.name));
    const date = formatDate(release.published_at || release.date);
    const tag = release.tag_name || 'v1.37';
    const summary = [tag, date, win ? 'Windows ~' + formatSize(win.size) : '', macAsset ? 'Mac ~' + formatSize(macAsset.size) : ''].filter(Boolean).join(' · ');
    if (meta) meta.textContent = summary;
    if (popupMeta) popupMeta.textContent = summary;
    if (versionChip) versionChip.textContent = [tag, date].filter(Boolean).join(' · ');
    if (updateVersion) updateVersion.textContent = tag;
    const downloads = assets.reduce((sum, asset) => sum + (Number(asset.download_count) > 0 ? Number(asset.download_count) : 0), 0);
    if (downloads > 0) {
      const label = formatCount(downloads) + ' downloads on GitHub';
      for (const element of countEls) { element.textContent = label; element.hidden = false; }
    }
    const winDigest = digestOf(win);
    const macDigest = digestOf(macAsset);
    if (checksumWindows) checksumWindows.textContent = winDigest || 'Unavailable';
    if (checksumMac) checksumMac.textContent = macDigest || 'Unavailable';
    if (checksums) checksums.hidden = !(winDigest || macDigest);
  };

  const cacheKey = 'skazi-release-v1.37';
  const cached = read('sessionStorage', cacheKey);
  if (cached) {
    try { applyRelease(JSON.parse(cached)); } catch { remove('sessionStorage', cacheKey); }
  }
  const fallback = fetch(new URL('releases.json', document.currentScript.src), { cache: 'no-cache' })
    .then(response => response.ok ? response.json() : Promise.reject())
    .catch(() => null);
  const liveHost = location.hostname.endsWith('.github.io') || new URLSearchParams(location.search).has('live');
  const live = liveHost ? fetch('https://api.github.com/repos/slazoasher/skazi-bundle/releases/latest', { headers: { Accept: 'application/vnd.github+json' } })
    .then(response => response.ok ? response.json() : Promise.reject())
    .catch(() => null) : Promise.resolve(null);
  Promise.all([live, fallback]).then(([release, local]) => {
    const data = release || local;
    if (!data) return;
    applyRelease(data);
    if (release) write('sessionStorage', cacheKey, JSON.stringify({ tag_name: release.tag_name, published_at: release.published_at, assets: release.assets }));
  });

  if (mobile && hero) {
    const update = () => {
      const narrow = matchMedia('(max-width: 900px)').matches;
      const heroVisible = hero.getBoundingClientRect().bottom > 64;
      const atDownload = (document.getElementById('download')?.getBoundingClientRect().top ?? Infinity) < innerHeight;
      mobile.hidden = !narrow || heroVisible || atDownload;
    };
    addEventListener('scroll', update, { passive: true });
    addEventListener('resize', update);
    update();
  }

  const videos = [...document.querySelectorAll('video')];
  videos.forEach(video => video.addEventListener('play', () => videos.forEach(other => { if (other !== video && !other.paused) other.pause(); })));


  // Download popup
  if (downloadDialog) {
    let downloadTrigger = null;
    const openDownload = trigger => {
      downloadTrigger = trigger || document.activeElement;
      if (typeof downloadDialog.showModal === 'function') {
        if (!downloadDialog.open) downloadDialog.showModal();
      } else {
        location.href = releasePage;
      }
    };
    for (const trigger of [hero, headerDownload]) {
      trigger?.addEventListener('click', event => { event.preventDefault(); openDownload(trigger); });
    }
    document.getElementById('download-dialog-close')?.addEventListener('click', () => downloadDialog.close());
    downloadDialog.addEventListener('click', event => {
      if (event.target !== downloadDialog) return;
      const rect = downloadDialog.getBoundingClientRect();
      if (event.clientX < rect.left || event.clientX > rect.right || event.clientY < rect.top || event.clientY > rect.bottom) downloadDialog.close();
    });
    downloadDialog.addEventListener('close', () => { downloadTrigger?.focus({ preventScroll: true }); });
    for (const link of downloadDialog.querySelectorAll('a[data-close-download]')) {
      link.addEventListener('click', () => downloadDialog.close());
    }
    for (const link of [popupWindows, popupMac]) {
      link?.addEventListener('click', () => setTimeout(() => downloadDialog.close(), 160));
    }
    document.addEventListener('click', event => {
      const link = event.target.closest('#detail-download');
      if (!link) return;
      event.preventDefault();
      document.getElementById('plugin-dialog')?.close?.();
      (headerDownload || hero)?.click();
    });
    if (new URLSearchParams(location.search).has('download')) {
      requestAnimationFrame(() => openDownload(headerDownload || hero));
    }
  }

  // Back to top
  const backToTop = document.getElementById('back-to-top');
  if (backToTop) {
    let frame = 0;
    const update = () => {
      frame = 0;
      const visible = scrollY > Math.max(560, innerHeight * 0.75);
      backToTop.classList.toggle('is-visible', visible);
      backToTop.tabIndex = visible ? 0 : -1;
      backToTop.setAttribute('aria-hidden', String(!visible));
    };
    const request = () => { if (!frame) frame = requestAnimationFrame(update); };
    addEventListener('scroll', request, { passive: true });
    addEventListener('resize', request);
    update();
    backToTop.addEventListener('click', event => {
      event.preventDefault();
      const reduced = matchMedia('(prefers-reduced-motion: reduce)').matches;
      scrollTo({ top: 0, behavior: reduced ? 'instant' : 'smooth' });
      const title = document.getElementById('hero-title');
      if (title) { title.setAttribute('tabindex', '-1'); title.focus({ preventScroll: true }); }
    });
  }
})();
