import { chromium, firefox, webkit } from 'playwright';
import { createServer } from 'node:http';
import { readFile, mkdir, writeFile } from 'node:fs/promises';
import { existsSync } from 'node:fs';
import { extname, join, resolve } from 'node:path';
import { fileURLToPath } from 'node:url';

const here = fileURLToPath(new URL('.', import.meta.url));
const docs = resolve(here, '../../..', 'docs');
const review = join(docs, 'review');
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
const engineName = process.env.BROWSER || 'chromium';
const engine = { chromium, firefox, webkit }[engineName] || chromium;
const browser = await engine.launch(engineName === 'chromium' ? { args: ['--autoplay-policy=no-user-gesture-required'] } : engineName === 'firefox' ? { firefoxUserPrefs: { 'media.autoplay.default': 0, 'media.autoplay.blocking_policy': 0 } } : {});
async function screenshot(target, options) {
  for (let attempt = 0; attempt < 4; attempt++) {
    try { await target.screenshot(options); return; }
    catch (error) {
      if (attempt === 3) throw error;
      await new Promise(r => setTimeout(r, 250 * (attempt + 1)));
    }
  }
}
const widths = [320, 390, 768, 1024, 1440];
try {
  for (const width of widths) {
    const context = await browser.newContext({ viewport: { width, height: 900 }, reducedMotion: 'no-preference', colorScheme: 'dark' });
    const page = await context.newPage();
    const errors = [];
    page.on('console', message => { if (message.type() === 'error') errors.push(message.text()); });
    page.on('pageerror', error => errors.push(error.message));
    const failed = [];
    page.on('response', response => { if (response.status() >= 400) failed.push(response.status() + ' ' + response.url()); });
    await page.goto(`${origin}/?intro=0`, { waitUntil: 'load', timeout: 60000 });
 await page.waitForTimeout(800);
    await page.waitForTimeout(600);

    const overflow = await page.evaluate(() => document.documentElement.scrollWidth - window.innerWidth);
    if (overflow > 1) failures.push(`${width}px: horizontal overflow of ${overflow}px`);
    const broken = await page.evaluate(() => [...document.images].filter(image => image.complete && image.naturalWidth === 0 && !image.currentSrc.startsWith('data:')).map(image => image.currentSrc || image.src));
    if (broken.length) failures.push(`${width}px: broken images ${broken.join(', ')}`);
    const cards = await page.locator('#catalog .tool:not([hidden])').count();
    if (cards < 6) failures.push(`${width}px: only ${cards} visible catalog cards`);
    const faq = page.locator('#specs');
    if (await faq.count() !== 1) failures.push(`${width}px: missing Specs/FAQ`);
    if (!(await page.locator('#update-bar').isVisible())) failures.push(`${width}px: update bar is hidden on first load`);
    const downloadMeta = (await page.locator('#download-meta').textContent()) || '';
    if (!downloadMeta.includes('v1.37') || !downloadMeta.includes('Windows')) failures.push(`${width}px: download metadata missing`);
    const playing = await page.evaluate(() => [...document.querySelectorAll('video')].filter(video => !video.paused).length);
    if (playing) failures.push(`${width}px: a video autoplayed`);
    await page.locator('#specs > summary').click();
    if ((await page.locator('#specs').getAttribute('open')) === null) failures.push(`${width}px: Specs details did not open`);
    if (width === 390) {
      await page.locator('#update-dismiss').click();
      const dismissed = await page.evaluate(() => localStorage.getItem('skazi-update-dismissed-v1.37'));
      if (dismissed !== '1') failures.push('update bar dismissal was not stored');
      await page.evaluate(() => scrollTo(0, 1100));
      await page.waitForTimeout(250);
      if (!(await page.locator('#mobile-download').isVisible())) failures.push('mobile download bar did not appear after the hero');
      await page.evaluate(() => scrollTo(0, 0));
    }
    if (width === 320) {
      await page.locator('#studio-advanced-toggle').click();
      const studioOverflow = await page.evaluate(() => document.documentElement.scrollWidth - window.innerWidth);
      if (studioOverflow > 1) failures.push(`320px: studio advanced overflow of ${studioOverflow}px`);
    }

    await page.addScriptTag({ content: axeSource });
    const result = await page.evaluate(async () => window.axe.run(document, { runOnly: { type: 'tag', values: ['wcag2a', 'wcag2aa', 'wcag21a', 'wcag21aa', 'wcag22aa'] } }));
    const serious = result.violations.filter(violation => ['serious', 'critical'].includes(violation.impact));
    for (const violation of serious) failures.push(`${width}px: axe ${violation.impact} ${violation.id} (${violation.nodes.length} nodes) - ${violation.help}`);
    for (const error of errors) failures.push(`${width}px: console error ${error}`);
    for (const bad of failed) failures.push(`${width}px: ${bad}`);
    await screenshot(page, { path: join(review, `pr8-site-${width}.png`), fullPage: false });
    await writeFile(join(review, `pr8-axe-${width}.json`), JSON.stringify(result.violations, null, 2));
    await context.close();
  }

  for (const width of [390, 1440]) {
    const context = await browser.newContext({ viewport: { width, height: 900 }, colorScheme: 'dark' });
    const page = await context.newPage();
    const errors = [];
    page.on('console', message => { if (message.type() === 'error') errors.push(message.text()); });
    page.on('pageerror', error => errors.push(error.message));
    await page.goto(`${origin}/whats-new/`, { waitUntil: 'load', timeout: 60000 });
 await page.waitForTimeout(800);
    await page.waitForTimeout(400);
    const overflow = await page.evaluate(() => document.documentElement.scrollWidth - window.innerWidth);
    if (overflow > 1) failures.push(`whats-new ${width}px: horizontal overflow of ${overflow}px`);
    if ((await page.locator('.timeline-item').count()) !== 12) failures.push(`whats-new ${width}px: expected 12 timeline entries`);
    await page.addScriptTag({ content: axeSource });
    const result = await page.evaluate(async () => window.axe.run(document, { runOnly: { type: 'tag', values: ['wcag2a', 'wcag2aa', 'wcag21a', 'wcag21aa', 'wcag22aa'] } }));
    for (const violation of result.violations.filter(v => ['serious', 'critical'].includes(v.impact))) failures.push(`whats-new ${width}px: axe ${violation.impact} ${violation.id} - ${violation.help}`);
    for (const error of errors) failures.push(`whats-new ${width}px: console error ${error}`);
    await screenshot(page, { path: join(review, `pr8-whats-new-${width}.png`) });
    await context.close();
  }

  const context = await browser.newContext({ viewport: { width: 1280, height: 900 }, acceptDownloads: true, colorScheme: 'dark' });
  const page = await context.newPage();
  const errors = [];
  page.on('console', message => { if (message.type() === 'error') errors.push(message.text()); });
  page.on('pageerror', error => errors.push(error.message));
  await page.goto(`${origin}/?intro=0`, { waitUntil: 'load', timeout: 60000 });
 await page.waitForTimeout(800);
  await page.waitForTimeout(400);

  // New filter
  await page.locator('[data-filter="New"]').click();
  const newCount = await page.locator('#catalog .tool:not([hidden])').count();
  if (newCount < 1) failures.push('New filter shows no plugins');
  await page.locator('[data-filter="All"]').click();

  // Plugin dialog + keyboard navigation
  await page.locator('#catalog .tool').first().click();
  if (!(await page.locator('#plugin-dialog[open]').count())) failures.push('Plugin dialog did not open');
  await page.keyboard.press('ArrowRight');
  await page.keyboard.press('Escape');
  await page.waitForTimeout(150);

  // Studio: per-bar edit, undo/redo
  await page.locator('#studio-advanced-toggle').click();
  await page.locator('#pattern-bars [data-bar="1"]').click();
  const step = page.locator('[data-pattern="bass"] .step-button').first();
  await step.click();
  await page.locator('#studio-undo').click();
  await page.locator('#studio-redo').click();
  await page.locator('#studio-undo').click();
  const undoDisabled = await page.locator('#studio-redo').isDisabled();
  if (undoDisabled) failures.push('Redo is disabled after an undo');

  // Duplicate bar and reset track
  page.on('dialog', dialog => dialog.accept());
  await page.locator('#duplicate-bar').click();
  if ((await page.locator('#pattern-bars [data-bar="2"]').getAttribute('aria-pressed')) !== 'true') failures.push('Duplicate bar did not select the copied bar');
  await page.locator('#reset-track').click();

  // Project download
  const downloadPromise = page.waitForEvent('download', { timeout: 5000 }).catch(() => null);
  await page.locator('#save-project').click();
  const download = await downloadPromise;
  if (!download) failures.push('Save project did not download a file');
  const projectPath = download ? await download.path() : null;

  // Project open round-trip
  if (projectPath) {
    await page.locator('#open-project').setInputFiles(projectPath);
    await page.waitForTimeout(300);
    const status = (await page.locator('#project-status').textContent()) || '';
    if (!status.includes('Project opened')) failures.push('Open project did not report success');
  }

  // Explicit draft restore; never autoplays
  const draft = await page.evaluate(() => window.SkazStudioUI.snapshotState());
  draft.tempo = 155;
  draft.savedAt = new Date().toISOString();
  await page.addInitScript(state => { try { localStorage.setItem('skazi-studio-draft-v1', JSON.stringify(state)); } catch {} }, draft);
  await page.reload({ waitUntil: 'networkidle' });
  await page.waitForTimeout(500);
  if (!(await page.locator('#restore-banner').isVisible())) failures.push('Saved draft banner did not appear');
  if ((await page.locator('#transport').getAttribute('aria-label')) !== 'Play') failures.push('Studio started playback before an explicit Restore');
  await page.locator('#restore-apply').click();
  const tempo = await page.locator('#studio-tempo').inputValue();
  if (tempo !== '155') failures.push('Restore did not apply the saved tempo');
  if (await page.locator('#restore-banner').isVisible()) failures.push('Restore banner did not close');

  for (const error of errors) failures.push('studio: console error ' + error);
  await screenshot(page, { path: join(review, 'pr8-studio.png') });
  await context.close();
} finally {
  await browser.close();
  server.close();
}

if (failures.length) {
  console.error(`${failures.length} QA problem(s):`);
  for (const failure of failures) console.error(' - ' + failure);
  process.exit(1);
}
console.log(`QA passed (${process.env.BROWSER || 'chromium'}): axe serious/critical = 0, no console errors, no overflow, studio scenarios OK.`);
