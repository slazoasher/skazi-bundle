import { chromium } from 'playwright';
import { createServer } from 'node:http';
import { readFile, writeFile, mkdir } from 'node:fs/promises';
import { existsSync } from 'node:fs';
import { extname, join, resolve } from 'node:path';
import { fileURLToPath } from 'node:url';

const here = fileURLToPath(new URL('.', import.meta.url));
const docs = resolve(here, '../../..', 'docs');
const review = join(docs, 'review');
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

const browser = await chromium.launch({ args: ['--force-renderer-accessibility'] });
const context = await browser.newContext({ viewport: { width: 1280, height: 900 }, colorScheme: 'dark' });
const page = await context.newPage();
const errors = [];
page.on('pageerror', error => errors.push(error.message));
try {
  await page.goto(`${origin}/?intro=0`, { waitUntil: 'networkidle' });
  await page.waitForTimeout(500);

  const homeTree = await page.locator('body').ariaSnapshot();
  await writeFile(join(review, 'a11y-tree-home.txt'), homeTree);

  ok(await page.getByRole('link', { name: 'Skip to content' }).isVisible(), 'skip link exposes an accessible name');
  ok(await page.getByRole('navigation', { name: 'Main navigation' }).isVisible(), 'main navigation landmark is named');
  ok(await page.getByRole('heading', { level: 1, name: /FROM THE STAGE/ }).isVisible(), 'hero heading is exposed');
  ok(await page.getByRole('button', { name: /SKRAZY/ }).first().isVisible(), 'plugin card exposes a button name');
  ok(await page.getByRole('link', { name: /Get the bundle/ }).isVisible(), 'header CTA exposes a name');
  ok(homeTree.includes('- banner:'), 'header maps to the banner landmark');
  ok(homeTree.includes('- main:') || homeTree.includes('- main "'), 'main landmark is exposed');
  ok(homeTree.includes('- contentinfo:'), 'footer maps to the contentinfo landmark');

  await page.locator('#catalog .tool').first().click();
  await page.waitForTimeout(200);
  const dialogTree = await page.locator('#plugin-dialog').ariaSnapshot();
  await writeFile(join(review, 'a11y-tree-dialog.txt'), dialogTree);
  ok(dialogTree.startsWith('- dialog "SKRAZY details"'), 'plugin dialog has an accessible name');
  ok(dialogTree.includes('- button "Play concept preview"'), 'preview button has a name');
  ok(dialogTree.includes('- button "Close plugin details ×"'), 'close button has a name');
  await page.keyboard.press('Escape');

  await page.locator('#studio-advanced-toggle').click();
  await page.waitForTimeout(500);
  const studioTree = await page.locator('#lab').ariaSnapshot();
  await writeFile(join(review, 'a11y-tree-studio.txt'), studioTree);
  ok(studioTree.includes('- button "Undo"'), 'studio Undo is exposed');
  ok(studioTree.includes('- button "Redo"'), 'studio Redo is exposed');
  ok(studioTree.includes('- button "Play"') || studioTree.includes('- button "Resume"'), 'transport exposes a play control');
  ok(studioTree.includes('Bar 1') || studioTree.includes('step 1'), 'pattern grid exposes bar/step names');
  ok(studioTree.includes('- tablist'), 'studio panel tabs expose a tablist');
  await page.locator('#studio-plugins-toggle').click();
  await page.waitForTimeout(500);
  const rackTree = await page.locator('#panel-plugins').ariaSnapshot();
  await writeFile(join(review, 'a11y-tree-rack.txt'), rackTree);
  ok(rackTree.includes('ALL 27 PLUGINS'), 'plugin rack exposes its heading');
  ok(rackTree.includes('STB33') && rackTree.includes('SUBICH'), 'plugin rack exposes plugin cards');
} catch (error) {
  failures.push('script error: ' + error.message);
}
for (const error of errors) failures.push('console error: ' + error);
await browser.close();
server.close();
if (failures.length) {
  console.error(`${failures.length} accessibility-tree failure(s), ${passes} checks passed.`);
  for (const failure of failures) console.error(' - ' + failure);
  process.exit(1);
}
console.log(`ACCESSIBILITY TREE PASSED: ${passes} checks; snapshots written to docs/review/a11y-tree-*.txt.`);
