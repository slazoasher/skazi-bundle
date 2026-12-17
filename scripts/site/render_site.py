#!/usr/bin/env python3
"""Render the static parts of the SKAZI site from plugins.json and changelog.json.

Only the marked catalog and news blocks in docs/index.html are touched, plus
docs/whats-new/index.html. Run with --check to verify the files are in sync.
"""
from __future__ import annotations

import argparse
import datetime as dt
import html
import json
import re
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
DOCS = ROOT / "docs"
DEMO = DOCS / "demo"
SITE_URL = "https://slazoasher.github.io/skazi-bundle"
CATALOG_START = "<!-- catalog:start -->"
CATALOG_END = "<!-- catalog:end -->"
NEWS_START = "<!-- news:start -->"
NEWS_END = "<!-- news:end -->"
CATEGORIES = {"Instruments", "Effects", "MIDI"}
EXPAND_ICON = ('<svg viewBox="0 0 24 24" aria-hidden="true">'
               '<path d="M9 4H4v5M15 4h5v5M9 20H4v-5M15 20h5v-5"/></svg>')


def load_json(path: Path):
    return json.loads(path.read_text(encoding="utf-8"))


def plugins() -> list[dict]:
    return load_json(DEMO / "plugins.json")


def changelog() -> list[dict]:
    return load_json(DEMO / "changelog.json")


def release() -> dict:
    return load_json(DEMO / "releases.json")


def esc(value: str) -> str:
    return html.escape(str(value), quote=True)


def name_parts(plugin: dict) -> tuple[str, str]:
    parts = plugin.get("nameParts") or [plugin["name"], ""]
    return (parts + ["", ""])[0], (parts + ["", ""])[1]


def name_html(plugin: dict) -> str:
    base, accent = name_parts(plugin)
    return (f'<span class="plugin-name-base">{esc(base)}</span>'
            f'<em class="plugin-name-accent">{esc(accent)}</em>')


def is_updated(plugin: dict, reference: dt.date) -> bool:
    if plugin.get("whatsNew"):
        return True
    updated = plugin.get("updated") or ""
    if not updated:
        return False
    try:
        return (reference - dt.date.fromisoformat(updated)).days < 30
    except ValueError:
        return False


def card(plugin: dict, reference: dt.date) -> str:
    src = plugin["image"].removeprefix("../")
    src960 = src.replace("-480", "-960")
    width = plugin.get("imageWidth", 480)
    height = plugin.get("imageHeight", 345)
    updated = is_updated(plugin, reference)
    new = bool(plugin.get("isNew"))
    flags = []
    if new:
        flags.append('<span class="tool-flag is-new">New</span>')
    if updated:
        flags.append('<span class="tool-flag is-updated">Updated</span>')
    flag_html = f'<span class="tool-flags">{"".join(flags)}</span>' if flags else ''
    search = " ".join([
        plugin.get("name", ""),
        plugin.get("subtitle", ""),
        plugin.get("description", ""),
        plugin.get("category", ""),
        " ".join(plugin.get("tags", [])),
    ]).lower()
    return (
        f'<button class="tool" type="button" data-plugin="{esc(plugin["folder"])}" '
        f'data-category="{esc(plugin["category"])}" data-new="{str(new).lower()}" '
        f'data-updated="{str(updated).lower()}" data-search="{esc(search)}" '
        f'aria-haspopup="dialog" aria-controls="plugin-dialog">'
        f'<span class="tool-image"><img src="{esc(src)}" '
        f'srcset="{esc(src)} 480w, {esc(src960)} 960w" '
        f'sizes="(max-width: 650px) 88vw, (max-width: 1000px) 44vw, 400px" '
        f'width="{width}" height="{height}" loading="lazy" decoding="async" '
        f'alt="{esc(plugin["name"])} interface">'
        f'<span class="tool-open-icon" aria-hidden="true">{EXPAND_ICON}</span></span>'
        f'{flag_html}'
        f'<span class="micro">{esc(plugin["category"])}<span>{esc(plugin["presets"])}</span></span>'
        f'<h3>{name_html(plugin)}</h3><p>{esc(plugin["subtitle"])}</p></button>'
    )


def reference_date() -> dt.date:
    published = release().get("published_at", "2026-12-16T00:00:00Z")
    return dt.date.fromisoformat(published[:10])


def render_catalog_block() -> str:
    reference = reference_date()
    cards = "\n".join(card(plugin, reference) for plugin in plugins())
    return f"{CATALOG_START}\n{cards}\n{CATALOG_END}"


def render_news_block() -> str:
    entries = changelog()[:3]
    items = []
    for entry in entries:
        when = dt.date.fromisoformat(entry["date"]).strftime("%d %b %Y")
        items.append(
            f'<article class="news-teaser-item"><p class="micro">{esc(when)}'
            f'{" · v" + esc(entry["version"]) if entry.get("version") else ""}</p>'
            f'<h3>{esc(entry["title"])}</h3><p>{esc(entry["summary"])}</p></article>'
        )
    return (f'{NEWS_START}\n<div class="news-teaser-grid">{"".join(items)}</div>'
            f'\n<a class="button outline" href="whats-new/">See everything that changed</a>\n{NEWS_END}')


def render_site_index(document: str) -> str:
    document = replace_block(document, CATALOG_START, CATALOG_END, render_catalog_block())
    return replace_block(document, NEWS_START, NEWS_END, render_news_block())


def replace_block(document: str, start: str, end: str, block: str) -> str:
    pattern = re.compile(re.escape(start) + r".*?" + re.escape(end), re.S)
    if not pattern.search(document):
        raise SystemExit(f"Missing markers {start} / {end} in docs/index.html")
    return pattern.sub(lambda _: block, document, count=1)


def plugin_links(folders: list[str], all_plugins: list[dict]) -> str:
    by_folder = {plugin["folder"]: plugin for plugin in all_plugins}
    links = []
    for folder in folders:
        plugin = by_folder.get(folder)
        if not plugin:
            continue
        links.append(
            f'<a class="chip" href="../?plugin={esc(folder)}#collection" data-plugin-link="{esc(folder)}">'
            f'{esc(plugin["name"])}</a>'
        )
    return "".join(links)


def whats_new_page() -> str:
    all_plugins = plugins()
    entries = changelog()
    latest = release()
    published = dt.date.fromisoformat(latest["published_at"][:10])
    date_label = published.strftime("%d %b %Y").replace(" 0", " ")
    sizes = {asset["name"]: asset["size"] for asset in latest.get("assets", [])}
    win_mb = round(sizes.get("SKAZI.Bundle.Setup.exe", 0) / 1_000_000)
    mac_mb = round(sizes.get("SKAZI.Bundle.pkg", 0) / 1_000_000)
    items = []
    for entry in entries:
        when = dt.date.fromisoformat(entry["date"]).strftime("%d %b %Y").replace(" 0", " ")
        version = f'<span class="timeline-version">v{esc(entry["version"])}</span>' if entry.get("version") else ""
        href = entry.get("href")
        title = esc(entry["title"])
        if href:
            title = f'<a href="{esc(href)}" target="_blank" rel="noopener noreferrer">{title} ↗</a>'
        items.append(
            f'<li class="timeline-item"><div class="timeline-date">{esc(when)}</div>'
            f'<article><h3>{title} {version}</h3>'
            f'<p>{esc(entry["summary"])}</p>'
            f'<div class="timeline-plugins">{plugin_links(entry["plugins"], all_plugins)}</div>'
            f'</article></li>'
        )
    return f"""<!doctype html>
<html lang="en"><head><meta charset="utf-8"><meta name="viewport" content="width=device-width,initial-scale=1">
<meta http-equiv="Content-Security-Policy" content="default-src 'self'; script-src 'self' 'unsafe-inline'; style-src 'self' 'unsafe-inline'; font-src 'self'; img-src 'self' data:; connect-src 'self' https://api.github.com; media-src 'self'; object-src 'none'; base-uri 'self'; form-action 'none'">
<meta name="theme-color" content="#0c0c0c">
<title>What's New — SKAZI Bundle v{esc(latest['tag_name'])}</title>
<meta name="description" content="Every SKAZI update since 7 Nov 2026: TAHINI 1.3, SUBICH 2.0, BULLY 2.0, MIDI GOD 1.2, new plugins and new hardware skins.">
<link rel="canonical" href="{SITE_URL}/whats-new/">
<meta property="og:title" content="What's New — SKAZI Bundle">
<meta property="og:description" content="The full SKAZI changelog: TAHINI 1.3, new plugins and 27 free synths and effects.">
<meta property="og:image" content="{SITE_URL}/img/og-image.png">
<meta property="og:image:width" content="1200"><meta property="og:image:height" content="630">
<meta property="og:type" content="website"><meta property="og:url" content="{SITE_URL}/whats-new/">
<meta name="twitter:card" content="summary_large_image">
<link rel="icon" href="../img/favicon.png">
<link rel="apple-touch-icon" sizes="180x180" href="../img/apple-touch-icon.png">
<link rel="preload" href="../fonts/barlow-condensed-700.woff2" as="font" type="font/woff2" crossorigin>
<link rel="stylesheet" href="../demo/site.css?v=1">
</head>
<body>
<a class="skip" href="#main">Skip to content</a>
<header><a href="../" class="brand" aria-label="SKAZI home"><img src="../img/skazi-logo.png" alt="SKAZI" width="470" height="253"></a>
<nav aria-label="Main navigation"><a href="../#sound">The sound</a><a href="../#collection">Plugins</a><a href="../#watch">Watch</a><a href="./" aria-current="page">What's New</a><a href="../#download">Download</a></nav>
<a class="button small" href="../#download">Get the bundle <span>↗</span></a></header>
<main id="main" tabindex="-1">
<section class="shell section whats-new-hero">
<p class="eyebrow">WHAT'S NEW</p>
<h1>THE BUNDLE<br><em>KEEPS MOVING.</em></h1>
<p class="intro">SKAZI Bundle <strong>{esc(latest['tag_name'])}</strong> · {esc(date_label)}. Every update since 7 Nov 2026, newest first.</p>
<div class="whats-new-release">
<p class="download-meta" id="download-meta">SKAZI Bundle {esc(latest['tag_name'])} · {esc(date_label)} · Windows ~{win_mb} MB / Mac ~{mac_mb} MB</p>
<span class="release-chip">Windows ~{win_mb} MB</span><span class="release-chip">Mac ~{mac_mb} MB</span><span class="release-chip">VST3 · AU · Standalone</span>
<a class="button" href="../#download">Download free</a>
</div>
</section>
<section class="shell section" id="timeline" aria-labelledby="timeline-title">
<div class="section-heading"><div><p class="eyebrow">THE CHANGELOG</p><h2 id="timeline-title">ALL THE<br><em>LATEST.</em></h2></div><p>Twelve releases. Real versions and dates, no guesswork.</p></div>
<ol class="timeline">{''.join(items)}</ol>
<a class="text-link" href="https://github.com/slazoasher/skazi-bundle/releases" target="_blank" rel="noopener noreferrer">All releases on GitHub ↗</a>
</section>
</main>
<footer class="shell"><div class="footer-meta"><p class="footer-credit">© 2026 SKAZI · Official plugin collection · Free plugins by Asher Swissa</p></div>
<nav class="footer-socials" aria-label="Follow SKAZI"><a href="https://www.youtube.com/user/DJSkaziOfficial" target="_blank" rel="noopener noreferrer">YouTube</a><a href="https://open.spotify.com/artist/4ZLrfqX4cxTrthF8AILMAM" target="_blank" rel="noopener noreferrer">Spotify</a><a href="https://www.instagram.com/skazi_asher/" target="_blank" rel="noopener noreferrer">Instagram</a></nav></footer>
<script src="../demo/site.js?v=1" defer></script>
</body></html>
"""


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--check", action="store_true", help="fail if generated files are stale")
    args = parser.parse_args()

    index_path = DOCS / "index.html"
    current = index_path.read_text(encoding="utf-8")
    updated = render_site_index(current)
    page_path = DOCS / "whats-new" / "index.html"
    page = whats_new_page()

    stale = []
    if updated != current:
        stale.append(str(index_path.relative_to(ROOT)))
    if not page_path.exists() or page_path.read_text(encoding="utf-8") != page:
        stale.append(str(page_path.relative_to(ROOT)))

    if args.check:
        if stale:
            print("Out of date: " + ", ".join(stale))
            return 1
        print("Site is up to date.")
        return 0

    if updated != current:
        index_path.write_text(updated, encoding="utf-8")
        print(f"Updated {index_path.relative_to(ROOT)}")
    page_path.parent.mkdir(parents=True, exist_ok=True)
    if not page_path.exists() or page_path.read_text(encoding="utf-8") != page:
        page_path.write_text(page, encoding="utf-8")
        print(f"Updated {page_path.relative_to(ROOT)}")
    return 0


if __name__ == "__main__":
    sys.exit(main())
