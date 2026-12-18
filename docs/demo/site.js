'use strict';
(() => {
  const storage = area => { try { return window[area]; } catch { return null; } };
  const read = (area, key) => { try { return storage(area)?.getItem(key) ?? null; } catch { return null; } };
  const write = (area, key, value) => { try { storage(area)?.setItem(key, value); } catch {} };
  const remove = (area, key) => { try { storage(area)?.removeItem(key); } catch {} };

  const UPDATE_KEY = 'skazi-update-dismissed-v1.37';
  const updateBar = document.getElementById('update-bar');
  if (updateBar) {
    if (read('localStorage', UPDATE_KEY) === '1') updateBar.hidden = true;
    document.getElementById('update-dismiss')?.addEventListener('click', () => {
      updateBar.hidden = true;
      write('localStorage', UPDATE_KEY, '1');
    });
  }

  const mac = /mac/i.test(navigator.userAgentData?.platform || navigator.platform || navigator.userAgent);
  const exe = 'SKAZI.Bundle.Setup.exe';
  const pkg = 'SKAZI.Bundle.pkg';
  const latestBase = 'https://github.com/slazoasher/skazi-bundle/releases/latest/download/';
  const releasePage = 'https://github.com/slazoasher/skazi-bundle/releases/latest';
  const meta = document.getElementById('download-meta');
  const hero = document.getElementById('hero-download');
  const heroOther = document.getElementById('hero-other');
  const mobile = document.getElementById('mobile-download');
  const mobileLink = document.getElementById('mobile-download-link');
  const versionChip = document.getElementById('hero-version');
  const updateVersion = document.getElementById('update-version');

  if (hero && mac) {
    hero.href = latestBase + pkg;
    hero.innerHTML = 'Download for Mac <svg class="download-icon" viewBox="0 0 24 24" aria-hidden="true"><path d="M12 4v15m-5-5 5 5 5-5"/></svg>';
  }
  if (mobileLink && mac) {
    mobileLink.href = latestBase + pkg;
    mobileLink.textContent = 'Download for Mac';
  }
  if (heroOther) { heroOther.textContent = mac ? 'Download for Windows' : 'Download for Mac'; heroOther.href = latestBase + (mac ? exe : pkg); }

  const formatDate = iso => {
    if (!iso) return '';
    const date = new Date(iso);
    return Number.isNaN(date.valueOf()) ? '' : date.toLocaleDateString('en-GB', { day: 'numeric', month: 'short', year: 'numeric', timeZone: 'UTC' });
  };
  const formatSize = bytes => bytes ? Math.round(bytes / 1e6) + ' MB' : '';
  const applyRelease = release => {
    if (!release) return;
    const assets = Array.isArray(release.assets) ? release.assets : [];
    const win = assets.find(asset => /\.exe$/i.test(asset.name));
    const macAsset = assets.find(asset => /\.pkg$/i.test(asset.name));
    const date = formatDate(release.published_at || release.date);
    const tag = release.tag_name || 'v1.37';
    if (meta) meta.textContent = [tag, date, win ? 'Windows ~' + formatSize(win.size) : '', macAsset ? 'Mac ~' + formatSize(macAsset.size) : ''].filter(Boolean).join(' · ');
    if (versionChip) versionChip.textContent = [tag, date].filter(Boolean).join(' · ');
    if (updateVersion) updateVersion.textContent = tag;
  };

  const cacheKey = 'skazi-release-v1.37';
  const cached = read('sessionStorage', cacheKey);
  if (cached) {
    try { applyRelease(JSON.parse(cached)); } catch { remove('sessionStorage', cacheKey); }
  }
  const fallback = fetch(new URL('releases.json', document.currentScript.src), { cache: 'no-cache' })
    .then(response => response.ok ? response.json() : Promise.reject())
    .catch(() => null);
  const liveHost = location.hostname === 'slazoasher.github.io' || new URLSearchParams(location.search).has('live');
  const live = liveHost ? fetch('https://api.github.com/repos/slazoasher/skazi-bundle/releases/latest', { headers: { Accept: 'application/vnd.github+json' } })
    .then(response => response.ok ? response.json() : Promise.reject())
    .catch(() => null) : Promise.resolve(null);
  Promise.all([live, fallback]).then(([release, local]) => {
    const data = release || local;
    if (!data) return;
    applyRelease(data);
    if (release) write('sessionStorage', cacheKey, JSON.stringify({ tag_name: release.tag_name, published_at: release.published_at, assets: release.assets }));
  });

  const winDownload = document.getElementById('windows-download');
  const winNote = document.getElementById('windows-note');
  const macDownload = document.getElementById('mac-download');
  const macNote = document.getElementById('mac-note');
  if (winDownload && winNote) {
    winDownload.addEventListener('click', () => { winNote.hidden = false; });
    winNote.querySelector('button')?.addEventListener('click', () => { winNote.hidden = true; winDownload.focus(); });
  }
  if (macDownload && macNote) {
    macDownload.addEventListener('click', () => { macNote.hidden = false; });
    macNote.querySelector('button')?.addEventListener('click', () => { macNote.hidden = true; macDownload.focus(); });
  }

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



})();
