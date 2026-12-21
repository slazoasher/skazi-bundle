import { chromium, firefox, webkit } from 'playwright';
import { createServer } from 'node:http';
import { readFile, mkdir, writeFile, stat } from 'node:fs/promises';
import { existsSync } from 'node:fs';
import { extname, join, resolve } from 'node:path';
import { fileURLToPath } from 'node:url';
import assert from 'node:assert/strict';

const here = fileURLToPath(new URL('.', import.meta.url));
const root = resolve(here, '../../..');
const docs = join(root, 'docs');
const review = join(docs, 'review');
const plugins = JSON.parse(await readFile(join(docs, 'demo', 'plugins.json'), 'utf8'));
const changelog = JSON.parse(await readFile(join(docs, 'demo', 'changelog.json'), 'utf8'));
const axeSource = await readFile(join(docs, 'demo', 'qa', 'axe.min.js'), 'utf8');
const types = { '.html': 'text/html; charset=utf-8', '.css': 'text/css', '.js': 'text/javascript', '.json': 'application/json', '.webp': 'image/webp', '.png': 'image/png', '.jpg': 'image/jpeg', '.jpeg': 'image/jpeg', '.svg': 'image/svg+xml', '.woff2': 'font/woff2', '.mp4': 'video/mp4', '.wav': 'audio/wav', '.ico': 'image/x-icon', '.xml': 'application/xml', '.txt': 'text/plain' };

const server = createServer(async (request, response) => {
  const path = decodeURIComponent(new URL(request.url, 'http://localhost').pathname);
  let file = join(docs, path);
  if (path.endsWith('/')) file = join(file, 'index.html');
  if (!existsSync(file)) {
    response.writeHead(404, { 'content-type': 'text/html' });
    response.end(await readFile(join(docs, '404.html')));
    return;
  }
  response.writeHead(200, { 'content-type': types[extname(file)] || 'application/octet-stream', 'cache-control': 'no-store' });
  response.end(await readFile(file));
});
await new Promise(resolveServer => server.listen(0, '127.0.0.1', resolveServer));
const origin = `http://127.0.0.1:${server.address().port}`;
await mkdir(review, { recursive: true });

const failures = [];
const passes = [];
function ok(condition, message) {
  if (condition) passes.push(message);
  else { failures.push(message); console.log('FAIL ' + message); }
}
function eq(actual, expected, message) { ok(Object.is(actual, expected), message + ` (got ${JSON.stringify(actual)}, expected ${JSON.stringify(expected)})`); }

const engineName = process.env.BROWSER || 'chromium';
const engine = { chromium, firefox, webkit }[engineName] || chromium;
const browser = await engine.launch(engineName === 'chromium' ? { args: ['--autoplay-policy=no-user-gesture-required'] } : engineName === 'firefox' ? { firefoxUserPrefs: { 'media.autoplay.default': 0, 'media.autoplay.blocking_policy': 0 } } : {});
const contexts = [];
async function newPage(width, height, options = {}) {
  const context = await browser.newContext({ viewport: { width, height }, acceptDownloads: true, colorScheme: 'dark', ...options });
  contexts.push(context);
  const page = await context.newPage();
  page.on('pageerror', error => failures.push(`pageerror: ${error.message}`));
  page.on('console', message => { if (message.type() === 'error' && !message.text().includes('Failed to load resource')) failures.push(`console: ${message.text()}`); });
  page.on('requestfailed', request => { const reason = request.failure()?.errorText || ''; if (reason.includes('ERR_ABORTED') || /cancel/i.test(reason)) return; failures.push(`requestfailed: ${request.url()} ${reason}`); });
  return page;
}
async function waitStudioStyles(page) {
  await page.waitForFunction(() => {
    const toggle = document.querySelector('#studio-advanced-toggle');
    if (!toggle) return true;
    const background = getComputedStyle(toggle).backgroundColor;
    return background !== 'rgb(192, 192, 192)' && background !== 'rgba(0, 0, 0, 0)';
  }, null, { timeout: 5000 }).catch(() => {});
}
async function axe(page, label) {
  await waitStudioStyles(page);
  if (!(await page.evaluate(() => Boolean(window.axe)))) await page.addScriptTag({ content: axeSource });
  const result = await page.evaluate(async () => window.axe.run(document, { runOnly: { type: 'tag', values: ['wcag2a', 'wcag2aa', 'wcag21a', 'wcag21aa', 'wcag22aa'] } }));
  for (const violation of result.violations.filter(item => ['serious', 'critical', 'moderate'].includes(item.impact))) {
    failures.push(`axe ${label}: ${violation.impact} ${violation.id} (${violation.nodes.length}) ${violation.help}`);
  }
  await writeFile(join(review, `full-axe-${label}.json`), JSON.stringify(result.violations, null, 2));
  return result;
}
async function visibleCount(page) { return page.locator('#catalog .tool:not([hidden])').count(); }
async function setRange(page, selector, value) {
  await page.locator(selector).evaluate((el, value) => {
    el.value = String(value);
    el.dispatchEvent(new Event('input', { bubbles: true }));
    el.dispatchEvent(new Event('change', { bubbles: true }));
  }, value);
}
async function waitImages(page, selector = 'img') {
  await page.waitForFunction(sel => [...document.querySelectorAll(sel)].every(image => !image.complete || image.naturalWidth > 0), selector, { timeout: 15000 }).catch(() => {});
  const broken = await page.evaluate(sel => [...document.querySelectorAll(sel)].filter(image => image.complete && image.naturalWidth === 0 && !image.currentSrc.startsWith('data:')).map(image => image.currentSrc || image.src), selector);
  return broken;
}
async function screenshot(target, options) {
  for (let attempt = 0; attempt < 4; attempt++) {
    try { await target.screenshot(options); return; }
    catch (error) {
      if (attempt === 3) throw error;
      await new Promise(resolveWait => setTimeout(resolveWait, 250 * (attempt + 1)));
    }
  }
}

try {
  // ---------- Home catalog and dialogs ----------
  const page = await newPage(1440, 1000);
  const errors = [];
  page.on('pageerror', error => errors.push(error.message));
  await page.goto(`${origin}/?intro=0`, { waitUntil: 'networkidle' });
  await page.waitForTimeout(500);
  eq(await page.title(), 'SKAZI Bundle — 27 Free Synths, Effects & MIDI Tools by Asher Swissa', 'home title');
  eq(await page.locator('h1').count(), 1, 'home has one h1');
  eq(await page.locator('.sound-extras, #compare-mount, .compare, .listen-grid').count(), 0, 'removed sketch and compare sections are absent');
  eq(await page.getByText('Enter the sound lab').count(), 0, 'hero sound-lab link is removed');
  eq(await page.locator('#main-navigation a').count(), 4, 'top bar has four navigation links (no duplicate Download)');
  eq(await page.locator('#main-navigation a[href="#download"]').count(), 0, 'top navigation does not duplicate the download CTA');
  eq(await page.locator('.hero .actions a').count(), 1, 'hero has one download action');
  ok((await page.locator('#hero-download').textContent()).includes('Free Download for Windows and Mac'), 'hero CTA wording');
  eq(await page.locator('.hero-ambient').count(), 1, 'hero ambient layer exists');
  eq(await page.locator('.hero-glow, .hero-spot, .hero-orbit').count(), 0, 'hero red glows, orbit and pointer spotlight are removed');
  eq(await page.locator('.hero-grid').count(), 1, 'hero keeps the neutral grid');
  const heroAnimations = await page.locator('.hero').evaluate(el => ['.hero-grid'].map(sel => getComputedStyle(el.querySelector(sel)).animationName));
  ok(heroAnimations.every(name => name === 'none'), 'hero ambient layers are static');
  eq(await page.locator('.hero-color-reveal').count(), 1, 'hero grayscale-to-color reveal layer exists');
  const artBox = await page.locator('.hero-art > img').first().boundingBox();
  if (artBox) await page.mouse.move(artBox.x + artBox.width * .6, artBox.y + artBox.height * .6);
  await page.waitForTimeout(150);
  ok(await page.locator('.hero-art').evaluate(el => el.classList.contains('is-color-revealing') && el.style.getPropertyValue('--reveal-x').length > 0), 'hero art color reveal follows the pointer');
  await page.locator('#hero-download').click();
  await page.waitForTimeout(200);
  ok(await page.locator('#download-dialog[open]').count() === 1, 'hero CTA opens the download popup');
  ok(await page.locator('#popup-windows-download').isVisible() && await page.locator('#popup-mac-download').isVisible(), 'download popup shows Windows and Mac choices');
  eq(await page.locator('.download-card.is-preferred').count(), 1, 'download popup highlights one preferred OS');
  ok((await page.locator('#popup-download-meta').textContent()).includes('v1.37'), 'download popup shows release metadata');
  ok(/^[0-9a-f]{64}$/.test((await page.locator('#checksum-windows').textContent()).trim()), 'download popup shows Windows SHA-256');
  ok(/^[0-9a-f]{64}$/.test((await page.locator('#checksum-mac').textContent()).trim()), 'download popup shows Mac SHA-256');
  eq(await page.locator('#popup-download-count').isVisible(), false, 'download count waits for live data');
  eq(await page.locator('.download-dialog-links a').first().getAttribute('href'), '#install-guide', 'download popup links to the installation guide');
  await page.locator('#download-dialog-close').click();
  await page.waitForTimeout(120);
  eq(await page.locator('#download-dialog[open]').count(), 0, 'download popup closes');
  eq(await page.evaluate(() => document.activeElement?.id), 'hero-download', 'download popup returns focus to the hero CTA');
  await page.locator('#header-download').click();
  await page.waitForTimeout(150);
  ok(await page.locator('#download-dialog[open]').count() === 1, 'header CTA opens the same download popup');
  await page.keyboard.press('Escape');
  await page.waitForFunction(() => !document.querySelector('#download-dialog').open, { timeout: 3000 });
  await page.evaluate(() => scrollTo(0, 1200));
  await page.waitForFunction(() => document.querySelector('#back-to-top').classList.contains('is-visible'), { timeout: 3000 });
  ok(true, 'back-to-top appears after scrolling');
  await page.locator('#back-to-top').click();
  await page.waitForTimeout(1300);
  ok(await page.evaluate(() => scrollY < 50), 'back-to-top returns to the top');
  eq(await page.evaluate(() => document.activeElement?.id), 'hero-title', 'back-to-top moves focus to the hero heading');
  eq(await page.locator('#catalog .tool').count(), plugins.length, 'catalog renders all 27 cards');
  eq(await page.locator('.tool-flag.is-updated').count(), 0, 'catalog has no Updated badges');
  eq(await page.locator('.featured-section, #featured').count(), 0, 'featured shortlist is removed');
  ok(await page.evaluate(() => document.querySelector('#lab')?.closest('section')?.nextElementSibling?.id === 'collection'), 'all 27 plugin catalogue follows Studio');
  eq(await visibleCount(page), 27, 'desktop shows all 27 cards by default');
  ok((await page.locator('#result-count').textContent()).includes('27 OF 27'), 'default result count is 27 of 27');
  eq(await page.locator('#catalog-more').count(), 0, 'show-more control is removed');

  const categoryCounts = { Instruments: 0, Effects: 0, MIDI: 0, New: 0 };
  for (const plugin of plugins) categoryCounts[plugin.category]++;
  categoryCounts.New = plugins.filter(plugin => plugin.isNew).length;
  for (const [filter, expected] of Object.entries(categoryCounts)) {
    await page.locator(`[data-filter="${filter}"]`).click();
    await page.waitForTimeout(80);
    eq(await visibleCount(page), expected, `${filter} filter count`);
  }
  const bassFolders = ['Subich', 'SKAZI-Synth', 'Bully', 'TBON303', 'Skacid'];
  const acidFolders = ['Skacid', 'TBON303', 'SKAZI-Synth', 'STB33'];
  for (const [filter, folders] of [['Bass', bassFolders], ['Acid', acidFolders]]) {
    await page.locator(`[data-filter="${filter}"]`).click();
    await page.waitForTimeout(80);
    eq(await visibleCount(page), folders.length, `${filter} group filter count`);
  }

  await page.locator('[data-filter="All"]').click();
  await page.locator('#search').fill('tahini');
  await page.waitForTimeout(120);
  eq(await visibleCount(page), 1, 'search tahini finds one card');
  ok((await page.locator('#result-count').textContent()).includes('1 OF 1'), 'search result count');
  await page.locator('#search').fill('zzzz');
  await page.waitForTimeout(120);
  eq(await visibleCount(page), 0, 'no-result search hides cards');
  ok(await page.locator('#catalog-empty').isVisible(), 'empty state is visible');
  await page.locator('#clear-filters').click();
  await page.waitForTimeout(120);
  eq(await visibleCount(page), 27, 'clear filters restores all 27 cards');
  ok(!(await page.locator('#catalog-empty').isVisible()), 'empty state hides after clear');
  ok((await waitImages(page, '#catalog img')).length === 0, 'all 27 card images load');

  // Every plugin dialog, its metadata and focus return.
  let dialogCheck = 0;
  for (const plugin of plugins) {
    const card = page.locator(`#catalog [data-plugin="${plugin.folder}"]`);
    await card.scrollIntoViewIfNeeded();
    await card.click();
    await page.waitForTimeout(60);
    ok(await page.locator('#plugin-dialog[open]').count() === 1, `${plugin.name} dialog opens`);
    const title = (await page.locator('#plugin-title').innerText()).replace(/\s+/g, ' ').trim();
    eq(title, plugin.name, `${plugin.name} dialog title`);
    const image = page.locator('#plugin-details .detail-image');
    eq(await image.getAttribute('alt'), `${plugin.name} interface`, `${plugin.name} image alt`);
    await page.waitForFunction(() => { const image = document.querySelector('#plugin-details .detail-image'); return image && image.complete && image.naturalWidth > 0; }, { timeout: 4000 }).catch(() => {});
    ok(await image.evaluate(img => img.complete && img.naturalWidth > 0), `${plugin.name} dialog image loads`);
    if (plugin.version) ok((await page.locator('#plugin-details').innerText()).includes(plugin.version), `${plugin.name} version shown`);
    eq(await page.locator('.dialog-flag.is-updated').count(), 0, `${plugin.name} has no Updated dialog flag`);
    if (plugin.whatsNew) ok((await page.locator('#plugin-details').innerText()).includes(plugin.whatsNew.slice(0, 20)), `${plugin.name} what's new shown`);
    ok(await page.locator('#plugin-details .tags span').count() >= 3, `${plugin.name} tags shown`);
    eq(await page.locator('#plugin-details .tags span').count(), plugin.tags.length, `${plugin.name} tag count`);
    await page.keyboard.press('Escape');
    await page.waitForTimeout(40);
    eq(await page.locator('#plugin-dialog[open]').count(), 0, `${plugin.name} dialog closes with Escape`);
    const focused = await page.evaluate(() => document.activeElement?.dataset?.plugin || '');
    eq(focused, plugin.folder, `${plugin.name} focus returns to card`);
    dialogCheck++;
  }
  eq(dialogCheck, 27, 'all 27 dialogs checked');

  // Arrow navigation and backdrop close.
  await page.locator('#catalog .tool').first().click();
  await page.keyboard.press('ArrowRight');
  await page.waitForTimeout(60);
  eq((await page.locator('#plugin-title').innerText()).replace(/\s+/g, ' ').trim(), plugins[1].name, 'dialog ArrowRight moves to next plugin');
  await page.mouse.click(2, 2);
  await page.waitForTimeout(80);
  eq(await page.locator('#plugin-dialog[open]').count(), 0, 'backdrop click closes dialog');

  // Deep link.
  await page.goto(`${origin}/?intro=0&plugin=Tahini`, { waitUntil: 'networkidle' });
  await page.waitForFunction(() => document.querySelector('#plugin-dialog')?.open, { timeout: 3000 }).catch(() => {});
  ok(await page.locator('#plugin-dialog[open]').count() === 1, 'deep link opens plugin dialog');
  eq((await page.locator('#plugin-title').innerText()).replace(/\s+/g, ' ').trim(), 'TAHINI', 'deep link opens TAHINI');
  await page.keyboard.press('Escape');

  await page.goto(`${origin}/?intro=0&plugin=Subich`, { waitUntil: 'networkidle' });
  await page.waitForFunction(() => document.querySelector('#plugin-dialog')?.open, { timeout: 3000 }).catch(() => {});
  eq(await page.locator('#detail-page').getAttribute('href'), 'plugins/subich/', 'plugin dialog links to the static plugin page');
  await page.keyboard.press('Escape');
  await page.goto(`${origin}/plugins/`, { waitUntil: 'networkidle' });
  eq(await page.locator('.plugin-hub-card').count(), 27, 'plugin hub lists all 27 plugins');
  await page.goto(`${origin}/plugins/subich/`, { waitUntil: 'networkidle' });
  eq((await page.locator('#plugin-page-title').innerText()).replace(/\s+/g, ' ').trim(), 'SUBICH', 'plugin page shows the plugin name');
  ok((await page.locator('link[rel="canonical"]').getAttribute('href')).endsWith('/plugins/subich/'), 'plugin page has its own canonical URL');
  eq(await page.locator('script[type="application/ld+json"]').count(), 2, 'plugin page has SoftwareApplication and breadcrumb JSON-LD');
  ok((await page.locator('[data-preview-src]').getAttribute('data-preview-src')).endsWith('audio/sub.wav'), 'plugin page has a working concept preview source');
  ok((await page.request.get(`${origin}/audio/sub.wav`)).status() < 400, 'plugin page preview audio exists');

  // Links, assets and external link hygiene.
  for (const path of ['/?intro=0', '/whats-new/', '/plugins/', '/plugins/subich/']) {
    await page.goto(origin + path, { waitUntil: 'networkidle' });
    const links = await page.evaluate(() => [...document.querySelectorAll('a[href]')].map(link => ({ href: link.href, target: link.target, rel: link.rel })));
    for (const link of links) {
      if (!link.href.startsWith(origin)) continue;
      const response = await page.request.get(link.href);
      ok(response.status() < 400, `${path} link ${link.href.replace(origin, '')} returns ${response.status()}`);
    }
    const blank = links.filter(link => link.target === '_blank' && !/noopener/.test(link.rel));
    eq(blank.length, 0, `${path} external links use noopener`);
  }

  // ---------- Watch, update bar, download ----------
  await page.goto(`${origin}/?intro=0`, { waitUntil: 'networkidle' });
  await page.waitForTimeout(300);
  eq(await page.locator('video').count(), 7, 'seven watch videos render');
  const videoState = await page.evaluate(() => [...document.querySelectorAll('video')].map(video => ({ paused: video.paused, preload: video.preload, poster: video.poster, src: video.querySelector('source')?.src })));
  eq(videoState.filter(video => video.paused).length, 7, 'no video autoplays');
  eq(videoState.filter(video => video.preload === 'none').length, 7, 'all videos use preload none');
  eq(videoState.filter(video => video.poster && video.src).length, 7, 'all videos have posters and sources');
  for (const video of videoState) {
    const poster = await page.request.get(video.poster);
    ok(poster.status() < 400, 'video poster loads');
    const source = await page.request.get(video.src);
    ok(source.status() < 400, 'video source loads');
  }
  const h264 = await page.evaluate(() => document.createElement('video').canPlayType('video/mp4; codecs="avc1.42E01E"'));
  if (!h264) {
    passes.push('H.264 playback skipped because this Chromium build has no MP4 codec');
  } else {
    await page.locator('#promo-video').scrollIntoViewIfNeeded();
    const played = await page.locator('#promo-video').evaluate(async video => { try { await video.play(); return !video.paused; } catch { return false; } });
    if (played) {
      passes.push('promo video starts');
      await page.waitForTimeout(500);
      const howto = page.locator('.howto-clip video').first();
      await howto.scrollIntoViewIfNeeded();
      await howto.evaluate(async video => { try { await video.play(); } catch {} });
      await page.waitForTimeout(500);
      ok(await page.locator('#promo-video').evaluate(video => video.paused), 'playing a how-to pauses the promo');
      await howto.evaluate(video => video.pause());
    } else {
      passes.push(engineName + ': video playback not available in this engine, no-autoplay assertions still ran');
    }
  }

  ok(await page.locator('#update-bar').isVisible(), 'update bar is visible');
  ok((await page.locator('#download-meta').textContent()).includes('v1.37'), 'download metadata has release tag');
  ok((await page.locator('#download-meta').textContent()).includes('167'), 'download metadata has Windows size');
  eq(await page.locator('.news-teaser-item').count(), 3, 'home news teaser cards render');
  eq(await page.locator('.news-teaser-item .micro').first().evaluate(el => getComputedStyle(el).color), 'rgb(255, 70, 80)', 'news dates use the bright UI red');
  ok((await page.locator('.news-teaser-item').first().evaluate(el => getComputedStyle(el).backdropFilter)).includes('blur'), 'news teaser cards use liquid glass blur');
  const winHref = await page.locator('#windows-download').getAttribute('href');
  const macHref = await page.locator('#mac-download').getAttribute('href');
  ok(winHref.includes('SKAZI.Bundle.Setup.exe'), 'Windows download points at exe');
  ok(macHref.includes('SKAZI.Bundle.pkg'), 'Mac download points at pkg');
  await page.locator('#specs > summary').click();
  ok((await page.locator('#specs').getAttribute('open')) !== null, 'specs opens');
  ok((await page.locator('#specs').innerText()).replace(/\s+/g, ' ').includes('macOS 12+'), 'specs show macOS 12+');
  eq(await page.locator('#specs .faq details').count(), 5, 'five FAQ entries');
  for (const faq of await page.locator('#specs .faq details').all()) await faq.locator('summary').click();
  eq(await page.locator('#specs .faq details[open]').count(), 5, 'all FAQ entries open');

  await page.goto(`${origin}/whats-new/`, { waitUntil: 'networkidle' });
  await page.waitForTimeout(300);
  eq(await page.locator('.timeline-item').count(), changelog.length, 'whats-new timeline count');
  eq(await page.locator('.timeline-item .chip').count() > 12, true, 'whats-new plugin chips render');
  ok((await page.locator('h1').innerText()).includes('BUNDLE'), 'whats-new h1');
  ok((await page.locator('#download-meta').textContent()).includes('v1.37'), 'whats-new release metadata');

  await screenshot(page, { path: join(review, 'full-home-1440.png') });
  await page.goto(`${origin}/?intro=0`, { waitUntil: 'networkidle' });
  await screenshot(page, { path: join(review, 'full-home-1440.png'), fullPage: true });

  // Live GitHub release data (mocked through the ?live switch).
  const livePage = await newPage(1280, 900);
  await livePage.route('https://api.github.com/repos/slazoasher/skazi-bundle/releases/latest', route => route.fulfill({
    status: 200,
    contentType: 'application/json',
    body: JSON.stringify({ tag_name: 'v1.37', published_at: '2026-12-16T09:39:53Z', assets: [
      { name: 'SKAZI.Bundle.Setup.exe', size: 166584055, browser_download_url: 'https://example.invalid/win.exe', digest: 'sha256:' + 'a'.repeat(64), download_count: 1200 },
      { name: 'SKAZI.Bundle.pkg', size: 326540916, browser_download_url: 'https://example.invalid/mac.pkg', digest: 'sha256:' + 'b'.repeat(64), download_count: 345 }
    ] })
  }));
  await livePage.goto(`${origin}/?intro=0&live=1`, { waitUntil: 'networkidle' });
  await livePage.waitForFunction(() => !document.getElementById('download-count').hidden, { timeout: 5000 }).catch(() => {});
  ok((await livePage.locator('#download-count').textContent()).includes('1,545 downloads on GitHub'), 'download count comes from live GitHub data');
  await livePage.locator('#hero-download').click();
  await livePage.waitForTimeout(200);
  ok((await livePage.locator('#popup-download-count').textContent()).includes('1,545 downloads on GitHub'), 'download popup shows the live count');
  eq(await livePage.locator('#checksum-windows').textContent(), 'a'.repeat(64), 'live digest updates the Windows checksum');
  eq(await livePage.locator('#checksum-mac').textContent(), 'b'.repeat(64), 'live digest updates the Mac checksum');
  await livePage.keyboard.press('Escape');
  await livePage.close();

  // ---------- Studio desktop ----------
  await page.goto(`${origin}/?intro=0`, { waitUntil: 'networkidle' });
  await page.waitForTimeout(300);
  await page.locator('#studio-advanced-toggle').click();
  await page.locator('#transport').click();
  await page.waitForTimeout(1800);
  const transportLabel = await page.locator('#transport').getAttribute('aria-label');
  ok(['Pause', 'Retry audio'].includes(transportLabel), 'transport starts audio or offers retry');
  if (transportLabel === 'Pause') {
    ok((await page.locator('#session-state').textContent()).includes('PLAYING'), 'session state is PLAYING');
    await page.waitForTimeout(500);
    const stepBefore = await page.locator('#daw-step').textContent();
    await page.locator('#transport').click();
    await page.waitForTimeout(500);
    eq(await page.locator('#transport').getAttribute('aria-label'), 'Resume', 'pause changes transport to Resume');
    const pausedStep = await page.locator('#daw-step').textContent();
    ok(pausedStep === stepBefore || pausedStep !== '01', 'pause keeps the play position');
    await page.locator('#transport').click();
    await page.waitForTimeout(500);
    eq(await page.locator('#transport').getAttribute('aria-label'), 'Pause', 'resume changes transport to Pause');
    await page.locator('#reset-session').click();
    await page.waitForTimeout(300);
    eq(await page.locator('#transport').getAttribute('aria-label'), 'Play', 'stop returns transport to Play');
    eq(await page.locator('#daw-step').textContent(), '01', 'stop rewinds to step 01');
  }

  await page.locator('[data-session="acid"]').click();
  await page.waitForTimeout(700);
  eq(await page.locator('[data-session="acid"]').getAttribute('aria-pressed'), 'true', 'Acid session selects');
  ok((await page.locator('#session-key').textContent()).length > 0, 'session key updates');
  await page.locator('[data-session="roll"]').click();
  await page.waitForTimeout(300);

  // Choose any of the 27 plugins as the instrument for a track.
  await page.locator('#tab-sound').click();
  await page.waitForTimeout(200);
  eq(await page.locator('#selected-track-plugin option').count(), 27, 'track instrument selector lists all 27 plugins');
  eq(await page.locator('#selected-track-plugin').inputValue(), 'Subich', 'Bass starts on SUBICH');
  eq(await page.locator('.track-quick-plugin').count(), 5, 'arranger exposes a quick plugin switch on every track');
  eq(await page.locator('.track-quick-plugin[data-track-plugin="bass"] option').count(), 27, 'quick switch lists all 27 plugins');
  await page.locator('.track-quick-plugin[data-track-plugin="bass"]').selectOption('Skrazy');
  await page.waitForTimeout(200);
  ok((await page.locator('.arranger-track[data-track="bass"] .select-track small').textContent()) === 'SKRAZY', 'arranger quick switch updates the track plugin');
  await page.locator('#studio-undo').click();
  await page.waitForTimeout(150);
  eq(await page.locator('.track-quick-plugin[data-track-plugin="bass"]').inputValue(), 'Subich', 'undo restores the quick-switched plugin');
  await page.locator('#selected-track-plugin').selectOption('Skrazy');
  await page.waitForTimeout(250);
  ok((await page.locator('.arranger-track[data-track="bass"] .select-track small').textContent()) === 'SKRAZY', 'assigning a plugin updates the arranger label');
  ok((await page.locator('[data-device="bass"] h3').textContent()) === 'SKRAZY', 'assigning a plugin updates the device panel');
  ok((await page.locator('.studio-channel').filter({ has: page.locator('[data-level="bass"]') }).locator('small').textContent()) === 'SKRAZY', 'assigning a plugin updates the mixer channel');
  await page.locator('#studio-undo').click();
  await page.waitForTimeout(180);
  eq(await page.locator('#selected-track-plugin').inputValue(), 'Subich', 'undo restores the track instrument');
  await page.locator('#tab-pattern').click();
  await page.waitForTimeout(180);

  // Pattern editing across phrase bars.
  await page.locator('#pattern-bars [data-bar="1"]').click();
  const bassStep = page.locator('[data-pattern="bass"] .step-button').first();
  const bar2Before = await bassStep.getAttribute('aria-pressed');
  await page.locator('#pattern-bars [data-bar="0"]').click();
  const bar1Before = await bassStep.getAttribute('aria-pressed');
  await page.locator('#pattern-bars [data-bar="1"]').click();
  await bassStep.click();
  await page.waitForTimeout(100);
  const bar2After = await bassStep.getAttribute('aria-pressed');
  ok(bar2After !== bar2Before, 'editing bar 2 toggles its step');
  await page.locator('#pattern-bars [data-bar="0"]').click();
  eq(await bassStep.getAttribute('aria-pressed'), bar1Before, 'bar 1 is unchanged by a bar 2 edit');
  await page.locator('#studio-undo').click();
  await page.waitForTimeout(150);
  await page.locator('#pattern-bars [data-bar="1"]').click();
  eq(await bassStep.getAttribute('aria-pressed'), bar2Before, 'undo restores the bar 2 step');
  await page.locator('#studio-redo').click();
  await page.waitForTimeout(150);
  eq(await bassStep.getAttribute('aria-pressed'), bar2After, 'redo reapplies the bar 2 step');

  // Note inspector.
  await bassStep.click();
  await page.locator('[data-pattern="bass"] .step-button').nth(4).click();
  const pitch = page.locator('#note-pitch');
  ok(await pitch.isVisible(), 'pitch control is visible for bass');
  await setRange(page, '#note-pitch', 40);
  await page.waitForTimeout(100);
  ok((await page.locator('#note-pitch-name').textContent()).length > 0, 'pitch name updates');
  await page.locator('#studio-undo').click();
  await page.waitForTimeout(120);

  // Duplicate, clear and reset the selected bar.
  page.on('dialog', dialog => dialog.accept());
  await page.locator('#duplicate-bar').click();
  await page.waitForTimeout(150);
  eq(await page.locator('#pattern-bars [data-bar="2"]').getAttribute('aria-pressed'), 'true', 'duplicate selects the copied bar');
  await page.locator('#clear-bar').click();
  await page.waitForTimeout(120);
  ok((await page.locator('[data-pattern="bass"] .step-button[aria-pressed="true"]').count()) === 0, 'clear bar removes its steps');
  await page.locator('#reset-bar').click();
  await page.waitForTimeout(120);
  ok((await page.locator('[data-pattern="bass"] .step-button[aria-pressed="true"]').count()) > 0, 'reset bar restores its session pattern');
  await page.locator('#reset-track').click();
  await page.waitForTimeout(120);

  // Mute, solo, levels and tempo.
  const solo = page.locator('[data-solo="bass"]');
  await solo.click();
  await page.waitForTimeout(100);
  eq(await solo.getAttribute('aria-pressed'), 'true', 'solo button turns on');
  ok((await page.locator('[data-track="kick"]').getAttribute('class')).includes('solo-muted'), 'solo mutes other tracks');
  await solo.click();
  const layer = page.locator('[data-layer="bass"]');
  await layer.click();
  await page.waitForTimeout(100);
  eq(await layer.getAttribute('aria-pressed'), 'false', 'layer mute turns off Bass');
  await page.locator('#studio-undo').click();
  await page.waitForTimeout(100);
  eq(await layer.getAttribute('aria-pressed'), 'true', 'undo restores Bass layer');

  await setRange(page, '[data-level="bass"]', 60);
  await page.waitForTimeout(100);
  ok((await page.locator('[data-level-output="bass"]').textContent()).includes('dB'), 'level output updates');
  await page.locator('#studio-undo').click();
  await page.waitForTimeout(100);
  await page.locator('#studio-tempo').fill('150');
  await page.locator('#studio-tempo').press('Enter');
  await page.waitForTimeout(200);
  eq(await page.locator('#studio-tempo').inputValue(), '150', 'tempo accepts 150');
  await page.locator('#studio-undo').click();
  await page.waitForTimeout(100);
  eq(await page.locator('#studio-tempo').inputValue(), '146', 'undo restores tempo');

  // Save and open a project.
  const projectDownload = page.waitForEvent('download', { timeout: 8000 }).catch(() => null);
  await page.locator('#save-project').click();
  const project = await projectDownload;
  ok(Boolean(project), 'save project downloads a file');
  if (project) {
    const projectPath = await project.path();
    const projectText = await readFile(projectPath, 'utf8');
    const document = JSON.parse(projectText);
    eq(document.app, 'skazi-studio', 'project app marker');
    eq(document.schema, 'skazi-studio/v1', 'project schema');
    ok(document.state.patterns.bass.length === 4, 'project stores four phrase bars');
    await page.locator('#open-project').setInputFiles(projectPath);
    await page.waitForTimeout(300);
    ok((await page.locator('#project-status').textContent()).includes('Project opened'), 'open project reports success');
  }

  // Invalid project shows a visible error.
  const invalidPath = join(review, 'invalid-project.json');
  await writeFile(invalidPath, '{not valid json');
  await page.locator('#open-project').setInputFiles(invalidPath);
  await page.waitForTimeout(300);
  ok((await page.locator('#project-status').textContent()).length > 0, 'invalid project shows an error');
  await screenshot(page, { path: join(review, 'full-studio-1440.png'), fullPage: true });

  // Keyboard undo/redo.
  const bassSteps = page.locator('[data-pattern="bass"] .step-button');
  let offIndex = -1;
  for (let index = 0; index < 16; index++) {
    if ((await bassSteps.nth(index).getAttribute('aria-pressed')) === 'false') { offIndex = index; break; }
  }
  ok(offIndex >= 0, 'keyboard test finds an empty bass step');
  if (offIndex >= 0) {
    const offStep = bassSteps.nth(offIndex);
    await offStep.click();
    await page.waitForTimeout(120);
    eq(await offStep.getAttribute('aria-pressed'), 'true', 'keyboard test step was added');
    await page.keyboard.press('Control+z');
    await page.waitForTimeout(150);
    eq(await offStep.getAttribute('aria-pressed'), 'false', 'Ctrl+Z undoes a pattern edit');
    await page.keyboard.press('Control+y');
    await page.waitForTimeout(150);
    eq(await offStep.getAttribute('aria-pressed'), 'true', 'Ctrl+Y redoes a pattern edit');
  }

  // WAV export (or the visible fallback in engines without OfflineAudioContext).
  const offlineAvailable = await page.evaluate(() => Boolean(window.OfflineAudioContext || window.webkitOfflineAudioContext));
  if (!offlineAvailable) {
    await page.locator('#export-loop').click();
    await page.waitForTimeout(500);
    ok((await page.locator('#drop-status').textContent()).includes('could not be saved'), 'WAV export shows a clear fallback when OfflineAudioContext is unavailable');
    passes.push(engineName + ': OfflineAudioContext unavailable, WAV download skipped');
  } else {
    const wavDownload = page.waitForEvent('download', { timeout: 45000 }).catch(() => null);
    await page.locator('#export-loop').click();
    const wav = await wavDownload;
    ok(Boolean(wav), 'WAV export downloads a file');
    if (wav) {
      const wavPath = await wav.path();
      const bytes = await readFile(wavPath);
      eq(bytes.subarray(0, 4).toString(), 'RIFF', 'WAV has RIFF header');
      eq(bytes.subarray(8, 12).toString(), 'WAVE', 'WAV has WAVE header');
      ok(bytes.length > 500000, 'WAV is a full loop');
    }
  }

  // MIDI export.
  ok((await page.locator('#export-midi').getAttribute('title')).includes('16 bars'), 'MIDI export title follows the session length');
  const midiDownload = page.waitForEvent('download', { timeout: 8000 }).catch(() => null);
  await page.locator('#export-midi').click();
  const midiFile = await midiDownload;
  ok(Boolean(midiFile), 'MIDI export downloads a file');
  if (midiFile) {
    const midiPath = await midiFile.path();
    const midiBytes = await readFile(midiPath);
    eq(midiBytes.subarray(0, 4).toString(), 'MThd', 'MIDI file has MThd header');
    ok(midiFile.suggestedFilename().endsWith('.mid'), 'MIDI filename ends with .mid');
    ok(midiBytes.length > 100, 'MIDI file contains note data');
  }
  ok((await page.locator('#drop-status').textContent()).includes('MIDI saved'), 'MIDI export reports success');

  // Plugin rack: all 27 plugins inside the DAW, each with a browser audition voice.
  await page.locator('#studio-plugins-toggle').click();
  await page.waitForTimeout(500);
  ok(await page.locator('#panel-plugins').isVisible(), 'plugin rack panel opens from the studio header');
  eq(await page.locator('#studio-plugin-rack .rack-item').count(), 27, 'plugin rack lists all 27 plugins');
  eq(await page.locator('#studio-plugin-rack .rack-play').count(), 27, 'every plugin has an audition play button');
  eq(await page.locator('#audition-plugin option').count(), 27, 'audition selector lists all 27 plugins');
  eq(await page.locator('#audition-keys .audition-key').count(), 13, 'audition keyboard renders one octave');
  ok((await waitImages(page, '#studio-plugin-rack img')).length === 0, 'plugin rack thumbnails have no broken images');
  for (const [name, expected] of [['Instruments', 11], ['Effects', 15], ['MIDI', 1], ['All', 27]]) {
    await page.locator(`[data-rack-filter="${name}"]`).click();
    await page.waitForTimeout(100);
    eq(await page.locator('#studio-plugin-rack .rack-item:not([hidden])').count(), expected, `plugin rack ${name} filter count`);
  }
  await page.locator('#studio-plugin-rack .rack-item:not([hidden]) .rack-plugin').first().click();
  await page.waitForTimeout(200);
  ok((await page.locator('#plugin-dialog[open]').count()) === 1, 'rack card opens the plugin dialog');
  await page.keyboard.press('Escape');
  const voiceAvailable = await page.evaluate(() => Boolean(window.SkaziPluginVoices?.available()));
  await page.locator('#audition-plugin').selectOption('Subich');
  await page.waitForTimeout(120);
  ok((await page.locator('#audition-status').textContent()).includes('Subich'), 'audition selector updates the selected plugin');
  await page.locator('.rack-item[data-rack-folder="Skrazy"] .rack-play').click();
  await page.waitForTimeout(200);
  const playStatus = (await page.locator('#audition-status').textContent()) || '';
  ok(voiceAvailable ? playStatus.includes('Playing Skrazy') : playStatus.includes('unavailable'), 'rack play button auditions the plugin or reports unavailable');
  await page.locator('#audition-keys [data-midi="60"]').dispatchEvent('pointerdown', { pointerType: 'mouse' });
  await page.waitForTimeout(150);
  ok((await page.locator('#audition-status').textContent()).includes('C4'), 'audition keyboard plays C4');
  await page.locator('#audition-plugin').selectOption('Tahini');
  await page.locator('#audition-assign').click();
  await page.waitForTimeout(200);
  ok((await page.locator('#audition-status').textContent()).includes('assigned'), 'Use on track assigns the audition plugin');
  ok((await page.locator('.arranger-track[data-track="bass"] .select-track small').textContent()) === 'TAHINI', 'Use on track updates the selected track');
  await page.locator('#studio-undo').click();
  await page.waitForTimeout(150);
  await screenshot(page, { path: join(review, 'full-studio-rack-1440.png'), fullPage: true });

  // ---------- Draft restore and mobile/responsive ----------
  const mobile = await newPage(390, 844);
  await mobile.goto(`${origin}/?intro=0`, { waitUntil: 'networkidle' });
  await mobile.waitForTimeout(300);
  ok(await mobile.locator('#update-bar').isVisible(), 'mobile update bar visible');
  const filterLines = await mobile.evaluate(() => [...document.querySelectorAll('#collection [data-filter]')].map(button => ({text: button.textContent.trim(), single: button.scrollHeight <= button.clientHeight + 1, nowrap: getComputedStyle(button).whiteSpace === 'nowrap'})));
  for (const activation of ['All', 'Instruments', 'Movement', 'New']) {
    await mobile.locator(`[data-filter="${activation}"]`).click();
    await mobile.waitForTimeout(80);
    const state = await mobile.evaluate(() => [...document.querySelectorAll('#collection [data-filter]')].every(button => button.scrollHeight <= button.clientHeight + 1 && getComputedStyle(button).whiteSpace === 'nowrap'));
    ok(state, `mobile filter labels stay on one line after ${activation}`);
  }
  await mobile.locator('#update-dismiss').click();
  const dismissed = await mobile.evaluate(() => localStorage.getItem('skazi-update-dismissed-v1.37'));
  eq(dismissed, '1', 'update dismissal persists');
  await mobile.reload({ waitUntil: 'networkidle' });
  await mobile.waitForTimeout(300);
  ok(!(await mobile.locator('#update-bar').isVisible()), 'dismissed update bar stays hidden after reload');
  await mobile.locator('#mobile-menu').click();
  eq(await mobile.locator('#mobile-menu').getAttribute('aria-expanded'), 'true', 'mobile menu opens');
  ok(await mobile.locator('#main-navigation').isVisible(), 'mobile navigation visible');
  await mobile.keyboard.press('Escape');
  await mobile.waitForTimeout(120);
  eq(await mobile.locator('#mobile-menu').getAttribute('aria-expanded'), 'false', 'Escape closes mobile menu');
  eq(await mobile.evaluate(() => document.activeElement?.id), 'mobile-menu', 'focus returns to menu button');
  await mobile.evaluate(() => scrollTo(0, 1000));
  await mobile.waitForTimeout(250);
  ok(await mobile.locator('#mobile-download').isVisible(), 'mobile download bar appears after the hero');
  await mobile.locator('#catalog .tool').first().click();
  await mobile.waitForTimeout(200);
  ok(!(await mobile.locator('#mobile-download').isVisible()), 'modal hides the mobile download bar');
  eq(await mobile.evaluate(() => getComputedStyle(document.body).overflow), 'hidden', 'modal locks background scrolling');
  await mobile.keyboard.press('Escape');
  await screenshot(mobile, { path: join(review, 'full-mobile-390.png') });

  // Mobile studio at 320 and landscape 844x390.
  for (const [width, height, name] of [[320, 700, '320'], [844, 390, 'landscape']]) {
    const studio = await newPage(width, height);
    await studio.goto(`${origin}/?intro=0`, { waitUntil: 'networkidle' });
    await studio.waitForTimeout(300);
    const overflow = await studio.evaluate(() => document.documentElement.scrollWidth - window.innerWidth);
    ok(overflow <= 1, `studio ${name} has no page overflow (${overflow})`);
    await studio.locator('#studio-advanced-toggle').click();
    await studio.waitForTimeout(200);
    eq(await studio.locator('#pattern-bars [data-bar]').count(), 4, `studio ${name} shows four bar tabs`);
    const studioOverflow = await studio.evaluate(() => document.documentElement.scrollWidth - window.innerWidth);
    ok(studioOverflow <= 1, `studio ${name} advanced has no page overflow (${studioOverflow})`);
    ok(await studio.locator('#save-project').isVisible(), `studio ${name} shows Save project`);
    await screenshot(studio, { path: join(review, `full-studio-${name}.png`), fullPage: true });
  }

  // Draft restore, no autoplay, then explicit restore.
  const draftPage = await newPage(1280, 900);
  await draftPage.goto(`${origin}/?intro=0`, { waitUntil: 'networkidle' });
  await draftPage.waitForTimeout(300);
  const draft = await draftPage.evaluate(() => window.SkazStudioUI.snapshotState());
  draft.tempo = 155;
  draft.savedAt = new Date().toISOString();
  await draftPage.addInitScript(state => { try { localStorage.setItem('skazi-studio-draft-v1', JSON.stringify(state)); } catch {} }, draft);
  await draftPage.reload({ waitUntil: 'networkidle' });
  await draftPage.waitForTimeout(400);
  ok(await draftPage.locator('#restore-banner').isVisible(), 'draft banner appears');
  eq((await draftPage.locator('.restore-title').innerText()).trim(), 'Restore your last session?', 'restore banner has the redesigned title');
  ok((await draftPage.locator('#restore-time').textContent()).trim().length > 0, 'restore banner shows the saved time');
  ok((await draftPage.locator('#restore-detail').textContent()).includes('155 BPM'), 'restore banner shows saved session details');
  eq(await draftPage.locator('#transport').getAttribute('aria-label'), 'Play', 'draft restore does not autoplay');
  await draftPage.locator('#restore-apply').click();
  await draftPage.waitForTimeout(200);
  eq(await draftPage.locator('#studio-tempo').inputValue(), '155', 'restore applies saved tempo');
  ok(!(await draftPage.locator('#restore-banner').isVisible()), 'restore banner hides after restore');

  // No-JS progressive enhancement.
  const nojsContext = await browser.newContext({ javaScriptEnabled: false, viewport: { width: 1280, height: 900 }, colorScheme: 'dark' });
  contexts.push(nojsContext);
  const nojs = await nojsContext.newPage();
  await nojs.goto(`${origin}/`, { waitUntil: 'load' });
  ok(await nojs.locator('.studio-noscript').isVisible(), 'no-JS studio fallback is visible');
  eq(await nojs.locator('#catalog .tool:not([hidden])').count(), 27, 'no-JS catalog shows all 27 cards');
  await screenshot(nojs, { path: join(review, 'full-nojs.png') });

  // Reduced motion and 200% reflow.
  const reduced = await newPage(390, 844, { reducedMotion: 'reduce' });
  await reduced.goto(`${origin}/?intro=1`, { waitUntil: 'networkidle' });
  await reduced.waitForTimeout(300);
  ok(await reduced.evaluate(() => document.querySelector('#site-intro').hidden), 'reduced motion exits the intro');
  eq(await reduced.evaluate(() => getComputedStyle(document.querySelector('.hero-grid')).animationName), 'none', 'reduced motion stops hero grid animation');
  const reducedOverflow = await reduced.evaluate(() => document.documentElement.scrollWidth - window.innerWidth);
  ok(reducedOverflow <= 1, 'reduced motion has no overflow');

  for (const width of [640, 720]) {
    const reflow = await newPage(width, 900);
    await reflow.goto(`${origin}/?intro=0`, { waitUntil: 'networkidle' });
    await reflow.waitForTimeout(300);
    const reflowOverflow = await reflow.evaluate(() => document.documentElement.scrollWidth - window.innerWidth);
    ok(reflowOverflow <= 1, `200% reflow width ${width}px has no horizontal overflow (${reflowOverflow})`);
  }

  // ---------- Structure and accessibility invariants ----------
  for (const path of ['/?intro=0', '/whats-new/', '/404.html', '/plugins/', '/plugins/subich/']) {
    await page.goto(origin + path, { waitUntil: 'networkidle' });
    const structure = await page.evaluate(() => {
      const ids = [...document.querySelectorAll('[id]')].map(el => el.id);
      const duplicates = [...new Set(ids.filter((id, index) => ids.indexOf(id) !== index))];
      const headingLevels = [...document.querySelectorAll('h1,h2,h3,h4,h5,h6')].map(h => Number(h.tagName[1]));
      const skips = headingLevels.slice(1).filter((level, index) => level - headingLevels[index] > 1);
      const badRefs = [...document.querySelectorAll('[aria-controls],[aria-labelledby],[aria-describedby]')].flatMap(el => ['aria-controls', 'aria-labelledby', 'aria-describedby'].flatMap(attr => (el.getAttribute(attr) || '').split(/\s+/).filter(Boolean).filter(id => !document.getElementById(id))));
      const positiveTabs = [...document.querySelectorAll('[tabindex]')].filter(el => Number(el.getAttribute('tabindex')) > 0).length;
      return { duplicates, skips, badRefs, positiveTabs };
    });
    eq(structure.duplicates.length, 0, `${path} has unique ids`);
    eq(structure.skips.length, 0, `${path} has no skipped heading levels`);
    eq(structure.badRefs.length, 0, `${path} aria references resolve`);
    eq(structure.positiveTabs, 0, `${path} has no positive tabindex`);
    await axe(page, path.replace(/[/?=&]/g, '_') || 'root');
    await screenshot(page, { path: join(review, `full-page-${path.replace(/[/?=&]/g, '_') || 'root'}.png`), fullPage: true });
  }

  // Dialog focus trap.
  await page.goto(`${origin}/?intro=0`, { waitUntil: 'networkidle' });
  await page.locator('#catalog .tool').first().click();
  await page.waitForTimeout(100);
  let outsideControl = '';
  for (let i = 0; i < 40; i++) {
    await page.keyboard.press('Tab');
    const escaped = await page.evaluate(() => {
      const el = document.activeElement;
      if (!el || el === document.body) return '';
      if (document.querySelector('#plugin-dialog').contains(el)) return '';
      return el.id || el.tagName;
    });
    if (escaped) outsideControl = escaped;
  }
  eq(outsideControl, '', 'dialog keeps focus trapped');
  await page.keyboard.press('Escape');

  // Focus visibility on a keyboard path. WebKit (like Safari) does not put links in
  // the sequential Tab order by default, so focus is applied directly there.
  await page.goto(`${origin}/?intro=0`, { waitUntil: 'networkidle' });
  if (engineName === 'webkit') await page.locator('.skip').focus();
  else await page.keyboard.press('Tab');
  const skipOutline = await page.evaluate(() => { const el = document.querySelector('.skip'); const cs = getComputedStyle(el); return el === document.activeElement ? `${cs.outlineStyle}|${cs.outlineWidth}|${cs.boxShadow}` : 'not-focused'; });
  ok(skipOutline !== 'not-focused' && skipOutline !== 'none|0px|none', 'skip link shows visible focus');

  // ---------- Theme selector (Auto / Light / Dark) and accessibility controls ----------
  const themePage = await newPage(1280, 900);
  await themePage.goto(`${origin}/?intro=0`, { waitUntil: 'networkidle' });
  await themePage.waitForTimeout(300);
  eq(await themePage.evaluate(() => document.documentElement.dataset.theme), 'dark', 'auto theme follows the dark system preference');
  eq(await themePage.evaluate(() => document.documentElement.dataset.themePref), 'auto', 'default theme preference is auto');
  eq(await themePage.locator('#theme-toggle').count(), 1, 'header theme control is present');
  eq(await themePage.locator('#a11y-toggle').count(), 1, 'header accessibility control is present');
  eq((await themePage.locator('#theme-toggle').innerText()).trim(), '', 'theme control is icon-only');
  eq((await themePage.locator('#a11y-toggle').innerText()).trim(), '', 'accessibility control is icon-only');
  eq(await themePage.locator('.hero-wordmark').evaluate(el => getComputedStyle(el).backgroundColor), 'rgba(0, 0, 0, 0)', 'hero logo has no background');
  eq(await themePage.locator('.hero-wordmark').evaluate(el => getComputedStyle(el).borderTopWidth), '0px', 'hero logo has no frame');
  await themePage.locator('#theme-toggle').click();
  await themePage.waitForTimeout(150);
  eq(await themePage.evaluate(() => document.documentElement.dataset.theme), 'light', 'theme button switches to light');
  eq(await themePage.evaluate(() => getComputedStyle(document.body).backgroundColor), 'rgb(243, 245, 249)', 'light theme applies the light canvas');
  ok(await themePage.locator('.hero-wordmark .logo-for-light').isVisible(), 'light theme shows the gold hero logo');
  eq(await themePage.locator('.hero-wordmark .logo-for-dark').isVisible(), false, 'light theme hides the dark hero logo');
  eq(await themePage.locator('.hero-art > .hero-color-reveal').evaluate(el => getComputedStyle(el).opacity), '1', 'light theme shows the colorful hero portrait');
  eq(await themePage.locator('.studio-brand-mark').evaluate(el => getComputedStyle(el).display), 'grid', 'studio brand mark renders in light theme');
  eq(await themePage.locator('.studio-product-name').evaluate(el => getComputedStyle(el).color), 'rgb(16, 18, 24)', 'studio title uses dark ink in light theme');
  ok(await themePage.evaluate(() => { const head = document.querySelector('.arranger-track-head'); const row = head.closest('.arranger-track'); return head.getBoundingClientRect().height <= row.getBoundingClientRect().height + 1; }), 'studio track head fits its row');
  eq(await themePage.locator('#restore-banner').count(), 1, 'restore banner region exists');
  ok((await themePage.locator('.hero-wordmark .logo-for-light').getAttribute('src')).includes('skazi-hero-logo-light.webp'), 'light theme uses the high-resolution red logo asset');
  await themePage.locator('#theme-toggle').click();
  await themePage.waitForTimeout(150);
  eq(await themePage.evaluate(() => document.documentElement.dataset.theme), 'dark', 'theme button cycles to dark');
  await themePage.locator('#theme-toggle').click();
  await themePage.waitForTimeout(150);
  eq(await themePage.evaluate(() => document.documentElement.dataset.themePref), 'auto', 'theme button cycles back to auto');
  await themePage.emulateMedia({ colorScheme: 'light' });
  await themePage.waitForFunction(() => document.documentElement.dataset.theme === 'light', { timeout: 2500 }).catch(() => {});
  eq(await themePage.evaluate(() => document.documentElement.dataset.theme), 'light', 'auto theme follows the light system preference');
  eq(await themePage.evaluate(() => localStorage.getItem('skazi-theme')), 'auto', 'theme preference is stored');

  await themePage.locator('#a11y-toggle').click();
  await themePage.waitForTimeout(150);
  ok(await themePage.locator('#a11y-dialog').evaluate(dialog => dialog.open), 'accessibility dialog opens');
  eq(await themePage.locator('#a11y-dialog [data-theme-pref]').count(), 3, 'accessibility dialog exposes three theme options');
  await themePage.locator('#a11y-dialog [data-theme-pref="dark"]').click();
  eq(await themePage.evaluate(() => document.documentElement.dataset.theme), 'dark', 'accessibility theme selector sets dark');
  eq(await themePage.locator('#a11y-dialog [data-theme-pref="dark"]').getAttribute('aria-pressed'), 'true', 'selected theme option is pressed');
  await themePage.locator('#a11y-contrast').click();
  eq(await themePage.evaluate(() => document.documentElement.dataset.a11yContrast), 'high', 'high contrast setting applies');
  eq(await themePage.locator('#a11y-contrast').getAttribute('aria-checked'), 'true', 'high contrast switch is checked');
  eq(await themePage.evaluate(() => getComputedStyle(document.querySelector('#theme-toggle')).backdropFilter), 'none', 'high contrast disables glass blur');
  await themePage.locator('#a11y-motion').click();
  eq(await themePage.evaluate(() => document.documentElement.dataset.a11yMotion), 'reduce', 'reduce motion setting applies');
  await themePage.locator('#a11y-dialog [data-text-size="large"]').click();
  eq(await themePage.evaluate(() => document.documentElement.dataset.a11yText), 'large', 'large text setting applies');
  eq(await themePage.locator('#a11y-status').textContent(), 'Text size: Large', 'accessibility status announces the change');
  await themePage.keyboard.press('Escape');
  await themePage.waitForFunction(() => !document.querySelector('#a11y-dialog').open, { timeout: 2000 }).catch(() => {});
  await themePage.waitForFunction(() => document.activeElement?.id === 'a11y-toggle', { timeout: 2000 }).catch(() => {});
  eq(await themePage.evaluate(() => document.activeElement?.id), 'a11y-toggle', 'closing accessibility dialog returns focus to its trigger');
  await themePage.reload({ waitUntil: 'networkidle' });
  await themePage.waitForTimeout(300);
  eq(await themePage.evaluate(() => document.documentElement.dataset.a11yContrast), 'high', 'high contrast persists after reload');
  eq(await themePage.evaluate(() => document.documentElement.dataset.a11yMotion), 'reduce', 'reduce motion persists after reload');
  eq(await themePage.evaluate(() => document.documentElement.dataset.a11yText), 'large', 'text size persists after reload');
  eq(await themePage.evaluate(() => document.documentElement.dataset.theme), 'dark', 'selected dark theme persists after reload');
  await themePage.locator('#a11y-toggle').click();
  await themePage.locator('#a11y-reset').click();
  eq(await themePage.evaluate(() => document.documentElement.dataset.a11yContrast || ''), '', 'reset clears high contrast');
  eq(await themePage.evaluate(() => document.documentElement.dataset.themePref), 'auto', 'reset returns theme to auto');
  await themePage.locator('#a11y-close').click();

  // Light OS preference on first paint + light theme axe.
  const lightPage = await newPage(1280, 900, { colorScheme: 'light' });
  await lightPage.goto(`${origin}/?intro=0`, { waitUntil: 'networkidle' });
  await lightPage.waitForTimeout(300);
  eq(await lightPage.evaluate(() => document.documentElement.dataset.theme), 'light', 'auto theme resolves light under a light OS');
  ok(await lightPage.locator('.hero-wordmark .logo-for-light').isVisible(), 'light OS shows the light-theme logo on first paint');
  ok(await lightPage.evaluate(async () => { const img = new Image(); img.src = 'img/skazi-artist-1280.webp'; await img.decode(); const canvas = document.createElement('canvas'); canvas.width = img.naturalWidth; canvas.height = img.naturalHeight; const ctx = canvas.getContext('2d'); ctx.drawImage(img, 0, 0); const corner = ctx.getImageData(0, 0, 1, 1).data[3]; const bottom = ctx.getImageData(Math.floor(canvas.width / 2), canvas.height - 1, 1, 1).data[3]; return corner === 0 && bottom === 0; }), 'hero portrait cutout is transparent with a faded bottom edge');
  await lightPage.keyboard.press('Tab');
  eq(await lightPage.evaluate(() => getComputedStyle(document.activeElement).outlineColor), 'rgb(16, 18, 24)', 'light theme focus ring is visible');
  await lightPage.locator('#catalog .tool').first().hover();
  await lightPage.waitForTimeout(300);
  ok(await lightPage.locator('#catalog .tool .tool-open-icon').first().evaluate(el => { const cs = getComputedStyle(el); return cs.opacity === '1' && cs.backgroundColor === 'rgb(255, 255, 255)' && cs.color === 'rgb(16, 18, 24)'; }), 'light theme card hover open icon is visible');
  await axe(lightPage, 'light-home');
  await screenshot(lightPage, { path: join(review, 'light-home-1280.png') });
  const lightPlugin = await newPage(1280, 900, { colorScheme: 'light' });
  await lightPlugin.goto(`${origin}/plugins/subich/`, { waitUntil: 'networkidle' });
  await lightPlugin.waitForTimeout(250);
  eq(await lightPlugin.locator('#a11y-dialog').count(), 1, 'plugin pages load the shared accessibility dialog');
  await axe(lightPlugin, 'light-plugin');
  await screenshot(lightPlugin, { path: join(review, 'light-plugin-1280.png') });

  // Screenshot sections for visual review.
  for (const [width, height] of [[320, 900], [390, 900], [768, 900], [1024, 900], [1440, 1000]]) {
    const shot = await newPage(width, height);
    await shot.goto(`${origin}/?intro=0`, { waitUntil: 'networkidle' });
    await shot.waitForTimeout(400);
    await screenshot(shot, { path: join(review, `visual-${width}-hero.png`) });
    for (const [name, selector] of [['collection', '#collection'], ['watch', '#watch'], ['download', '#download']]) {
      await shot.locator(selector).scrollIntoViewIfNeeded();
      await shot.waitForTimeout(200);
      await screenshot(shot.locator(selector), { path: join(review, `visual-${width}-${name}.png`) }).catch(() => {});
    }
    await shot.goto(`${origin}/whats-new/`, { waitUntil: 'networkidle' });
    await screenshot(shot, { path: join(review, `visual-${width}-whats-new.png`) });
    await shot.close();
  }
} catch (error) {
  failures.push('script error: ' + (error.stack || error.message));
} finally {
  await browser.close();
  server.close();
}

if (failures.length) {
  console.error(`\n${failures.length} failure(s), ${passes.length} checks passed.`);
  for (const failure of failures) console.error(' - ' + failure);
  process.exit(1);
}
console.log(`\nFULL QA PASSED (${process.env.BROWSER || 'chromium'}): ${passes.length} checks.`);
