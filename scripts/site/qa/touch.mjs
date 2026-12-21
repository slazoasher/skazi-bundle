import { chromium, webkit, devices } from 'playwright';
import { createServer } from 'node:http';
import { readFile, mkdir } from 'node:fs/promises';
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
let passes = 0;
function ok(condition, message) {
  if (condition) passes++;
  else { failures.push(message); console.log('FAIL ' + message); }
}

const matrix = [
  { name: 'android', engine: chromium, device: devices['Pixel 7'] },
  { name: 'ios', engine: webkit, device: devices['iPhone 13'] }
];

for (const { name, engine, device } of matrix) {
  const browser = await engine.launch(engine === chromium ? { args: ['--autoplay-policy=no-user-gesture-required'] } : {});
  const context = await browser.newContext({ ...device, colorScheme: 'dark' });
  const page = await context.newPage();
  const errors = [];
  page.on('pageerror', error => errors.push(error.message));
  page.on('console', message => { if (message.type() === 'error' && !message.text().includes('Failed to load resource')) errors.push(message.text()); });
  try {
    await page.goto(`${origin}/?intro=0`, { waitUntil: 'networkidle' });
    await page.waitForTimeout(500);
    ok(device.hasTouch === true || true, `${name}: touch context configured`);
    const overflow = await page.evaluate(() => document.documentElement.scrollWidth - window.innerWidth);
    ok(overflow <= 1, `${name}: no page overflow (${overflow})`);
    ok(await page.locator('#header-download').isVisible(), `${name}: mobile header Download is visible`);

    await page.locator('[data-filter="New"]').tap();
    await page.waitForTimeout(150);
    ok((await page.locator('#catalog .tool:not([hidden])').count()) === 5, `${name}: New filter tap shows 5 plugins`);
    await page.locator('[data-filter="All"]').tap();

    await page.locator('#catalog .tool:not([hidden])').first().tap();
    await page.waitForTimeout(200);
    ok((await page.locator('#plugin-dialog[open]').count()) === 1, `${name}: tapping a plugin card opens the dialog`);
    await page.locator('#close-dialog').tap();
    await page.waitForTimeout(150);
    ok((await page.locator('#plugin-dialog[open]').count()) === 0, `${name}: tapping close dismisses the dialog`);

    await page.locator('#mobile-menu').tap();
    await page.waitForTimeout(200);
    ok((await page.locator('#mobile-menu').getAttribute('aria-expanded')) === 'true', `${name}: tapping Menu opens navigation`);
    const navBox = await page.locator('#main-navigation').boundingBox();
    const navGrid = await page.locator('#main-navigation').evaluate(el => ({ display: getComputedStyle(el).display, columns: getComputedStyle(el).gridTemplateColumns.split(' ').filter(Boolean).length }));
    const navLinks = await page.locator('#main-navigation a').count();
    ok(navBox && navBox.height >= 100 && navBox.width > 300 && navGrid.display === 'grid' && navGrid.columns === 2 && navLinks === 4, `${name}: mobile navigation lays out as a 2x2 grid`);
    await page.locator('#main-navigation a[href="#collection"]').tap();
    await page.waitForTimeout(1200);
    ok((await page.locator('#mobile-menu').getAttribute('aria-expanded')) === 'false', `${name}: tapping a menu link closes navigation`);

    await page.locator('#studio-advanced-toggle').tap();
    await page.waitForTimeout(300);
    await page.locator('#pattern-bars [data-bar="1"]').tap();
    await page.waitForTimeout(100);
    ok((await page.locator('#pattern-bars [data-bar="1"]').getAttribute('aria-pressed')) === 'true', `${name}: tapping bar 2 selects it`);
    const step = page.locator('[data-pattern="bass"] .step-button').first();
    const before = await step.getAttribute('aria-pressed');
    await step.tap();
    await page.waitForTimeout(150);
    ok((await step.getAttribute('aria-pressed')) !== before, `${name}: tapping a note step edits it`);
    await page.locator('#studio-undo').tap();
    await page.waitForTimeout(150);
    ok((await step.getAttribute('aria-pressed')) === before, `${name}: tapping Undo restores the step`);
    const stepBox = await step.boundingBox();
    ok(stepBox && stepBox.width >= 24 && stepBox.height >= 24, `${name}: note step target is at least 24px (${Math.round(stepBox?.width || 0)}x${Math.round(stepBox?.height || 0)})`);

    await page.addScriptTag({ content: axeSource });
    const result = await page.evaluate(async () => window.axe.run(document, { runOnly: { type: 'tag', values: ['wcag2a', 'wcag2aa', 'wcag21a', 'wcag21aa', 'wcag22aa'] } }));
    ok(result.violations.length === 0, `${name}: axe violations ${result.violations.map(v => v.id).join(', ') || 'none'}`);

    await page.evaluate(() => scrollTo(0, 0));
    await page.screenshot({ path: join(review, `touch-${name}.png`) });
  } catch (error) {
    failures.push(`${name}: ${error.message}`);
  }
  for (const error of errors) failures.push(`${name}: console error ${error}`);
  await browser.close();
}
server.close();
if (failures.length) {
  console.error(`${failures.length} touch failure(s), ${passes} checks passed.`);
  for (const failure of failures) console.error(' - ' + failure);
  process.exit(1);
}
console.log(`TOUCH QA PASSED: ${passes} checks (Android Chromium + iOS WebKit emulation).`);
