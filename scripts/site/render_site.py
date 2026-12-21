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
        f'sizes="(max-width: 650px) 88vw, (max-width: 1000px) 44vw, 300px" '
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
            f'<a class="chip" href="../plugins/{plugin_slug(plugin)}/" data-plugin-link="{esc(folder)}">'
            f'{esc(plugin["name"])}</a>'
        )
    return "".join(links)


def plugin_slug(plugin: dict) -> str:
    return plugin["folder"].lower()


def plugin_date(value: str) -> str:
    if not value:
        return ""
    try:
        return dt.date.fromisoformat(value).strftime("%d %b %Y").replace(" 0", " ")
    except ValueError:
        return value


def plugin_meta_description(plugin: dict) -> str:
    text = f'{plugin["subtitle"]} — {plugin["description"]}'
    if len(text) <= 158:
        return text
    cut = text[:155].rsplit(" ", 1)[0]
    return cut.rstrip(" ,.;:") + "…"


def plugin_preview_button(plugin: dict) -> str:
    if not plugin.get("preview"):
        return ""
    src = f'../../audio/{plugin["preview"]}.wav'
    return (
        f'<button class="button media-action" id="plugin-preview" type="button" '
        f'data-preview-src="{esc(src)}" aria-pressed="false">'
        f'<svg class="media-icon" viewBox="0 0 24 24" aria-hidden="true"><path d="m8 5 11 7-11 7z"/></svg>'
        f'<span>Play concept preview</span></button>'
    )


def plugin_page(plugin: dict, all_plugins: list[dict]) -> str:
    index = all_plugins.index(plugin)
    prev_plugin = all_plugins[(index - 1) % len(all_plugins)]
    next_plugin = all_plugins[(index + 1) % len(all_plugins)]
    src = plugin["image"].removeprefix("../")
    src480 = f"../../{src}"
    src960 = f"../../{src.replace('-480', '-960')}"
    image_abs = f"{SITE_URL}/{src.replace('-480', '-960')}"
    width = plugin.get("imageWidth", 480) * 2
    height = plugin.get("imageHeight", 345) * 2
    slug = plugin_slug(plugin)
    canonical = f"{SITE_URL}/plugins/{slug}/"
    title = f'{plugin["name"]} — {plugin["subtitle"]} | SKAZI Bundle'
    meta_desc = plugin_meta_description(plugin)
    is_new = bool(plugin.get("isNew"))
    flags = []
    if is_new:
        flags.append('<span class="chip is-new">New</span>')
    if plugin.get("version"):
        flags.append(f'<span class="chip">v{esc(plugin["version"])}</span>')
    if plugin.get("updated"):
        flags.append(f'<span class="chip">Updated {esc(plugin_date(plugin["updated"]))}</span>')
    flags.append(f'<span class="chip">{esc(plugin["presets"])}</span>')
    what_new = (
        f'<div class="plugin-page-whats-new"><p class="micro">WHAT\'S NEW</p>'
        f'<p>{esc(plugin["whatsNew"])}</p></div>'
    ) if plugin.get("whatsNew") else ""
    tags = "".join(f"<span>{esc(tag)}</span>" for tag in plugin.get("tags", []))
    siblings = [item for item in all_plugins if item is not plugin and item["category"] == plugin["category"]]
    if not siblings:
        siblings = [prev_plugin, next_plugin]
    related = "".join(
        f'<li><a href="../{plugin_slug(item)}/">{esc(item["name"])}'
        f'<small>{esc(item["subtitle"])}</small></a></li>'
        for item in siblings[:6]
    )
    ld = {
        "@context": "https://schema.org",
        "@type": "SoftwareApplication",
        "name": plugin["name"],
        "description": plugin["description"],
        "applicationCategory": "AudioApplication",
        "operatingSystem": "Windows 10/11, macOS 12+",
        "softwareVersion": plugin.get("version") or "1.0",
        "image": image_abs,
        "url": canonical,
        "offers": {"@type": "Offer", "price": "0", "priceCurrency": "USD"},
        "author": {"@type": "Person", "name": "Asher Swissa"},
        "publisher": {"@type": "Organization", "name": "SKAZI"},
        "isPartOf": {"@type": "SoftwareApplication", "name": "SKAZI Bundle"},
    }
    if plugin.get("updated"):
        ld["dateModified"] = plugin["updated"]
    breadcrumb = {
        "@context": "https://schema.org",
        "@type": "BreadcrumbList",
        "itemListElement": [
            {"@type": "ListItem", "position": 1, "name": "SKAZI Bundle", "item": f"{SITE_URL}/"},
            {"@type": "ListItem", "position": 2, "name": "Plugins", "item": f"{SITE_URL}/plugins/"},
            {"@type": "ListItem", "position": 3, "name": plugin["name"], "item": canonical},
        ],
    }
    return f"""<!doctype html>
<html lang="en"><head><meta charset="utf-8"><meta name="viewport" content="width=device-width,initial-scale=1">
<meta http-equiv="Content-Security-Policy" content="default-src 'self'; script-src 'self' 'unsafe-inline'; style-src 'self' 'unsafe-inline'; font-src 'self'; img-src 'self' data:; connect-src 'self' https://api.github.com; media-src 'self'; object-src 'none'; base-uri 'self'; form-action 'none'">
<meta name="theme-color" content="#0c0c0c">
<script>(()=>{{try{{const pref=localStorage.getItem('skazi-theme')||'auto';const dark=pref==='dark'||(pref!=='light'&&matchMedia('(prefers-color-scheme: dark)').matches);document.documentElement.dataset.theme=dark?'dark':'light';document.documentElement.dataset.themePref=pref;}}catch{{}}}})();</script>
<title>{esc(title)}</title>
<meta name="description" content="{esc(meta_desc)}">
<link rel="canonical" href="{canonical}">
<meta property="og:title" content="{esc(title)}">
<meta property="og:description" content="{esc(meta_desc)}">
<meta property="og:image" content="{esc(image_abs)}">
<meta property="og:image:width" content="960"><meta property="og:image:height" content="{round(height * 960 / width)}">
<meta property="og:type" content="website"><meta property="og:url" content="{canonical}">
<meta name="twitter:card" content="summary_large_image">
<link rel="icon" href="../../img/favicon.png">
<link rel="apple-touch-icon" sizes="180x180" href="../../img/apple-touch-icon.png">
<link rel="preload" href="../../fonts/barlow-condensed-700.woff2" as="font" type="font/woff2" crossorigin>
<link rel="stylesheet" href="../../demo/site.css?v=11">
<script type="application/ld+json">{json.dumps(ld, ensure_ascii=False)}</script>
<script type="application/ld+json">{json.dumps(breadcrumb, ensure_ascii=False)}</script>
</head>
<body>
<a class="skip" href="#main">Skip to content</a>
<header>
<button class="mobile-menu" id="mobile-menu" aria-expanded="false" aria-controls="main-navigation">Menu</button><nav id="main-navigation" aria-label="Main navigation"><a href="../../#sound">The sound</a><a href="../../#collection">Plugins</a><a href="../../#watch">Watch</a><a href="../../whats-new/">What's New</a></nav>
<a class="button small" href="../../?download=1&amp;intro=0">Get the bundle <span aria-hidden="true">↗</span></a></header>
<main id="main" tabindex="-1">
<section class="shell section plugin-page" aria-labelledby="plugin-page-title">
<a class="whats-new-back" href="../">← All 27 plugins</a>
<div class="plugin-page-grid">
<div class="plugin-page-media">
<img class="plugin-page-image" src="{esc(src960)}" srcset="{esc(src480)} 480w, {esc(src960)} 960w" sizes="(max-width: 900px) 90vw, 560px" width="{width}" height="{height}" alt="{esc(plugin["name"])} interface" decoding="async">
</div>
<div class="plugin-page-copy">
<p class="eyebrow">{esc(plugin["category"])} · FREE PLUGIN</p>
<h1 id="plugin-page-title">{name_html(plugin)}</h1>
<p class="plugin-page-subtitle">{esc(plugin["subtitle"])}</p>
<div class="plugin-page-meta">{''.join(flags)}</div>
<p class="plugin-page-description">{esc(plugin["description"])}</p>
{what_new}
<div class="tags plugin-page-tags">{tags}</div>
<div class="plugin-page-actions">
{plugin_preview_button(plugin)}
<a class="button outline" href="../../?download=1&amp;intro=0">Download free <span aria-hidden="true">↓</span></a>
<a class="text-link" href="../../?plugin={esc(plugin["folder"])}#collection">Open in the plugin browser ↗</a>
</div>
<p class="note">Concept audio demonstrates the website experience; it is not recorded plugin output. Included free in SKAZI Bundle for Windows and macOS (VST3, AU, Standalone).</p>
</div>
</div>
<nav class="plugin-page-related" aria-labelledby="related-title">
<h2 id="related-title">More {esc(plugin["category"])}</h2>
<ul class="plugin-page-related-list">{related}</ul>
</nav>
<nav class="plugin-page-pager" aria-label="Previous and next plugin">
<a href="../{plugin_slug(prev_plugin)}/" rel="prev">← {esc(prev_plugin["name"])}</a>
<a href="../{plugin_slug(next_plugin)}/" rel="next">{esc(next_plugin["name"])} →</a>
</nav>
</section>
</main>
<footer class="shell"><div class="footer-meta"><p class="footer-credit">© 2026 SKAZI · Official plugin collection · Free plugins by Asher Swissa</p></div>
<nav class="footer-socials" aria-label="Follow SKAZI"><a href="https://www.youtube.com/user/DJSkaziOfficial" target="_blank" rel="noopener noreferrer">YouTube</a><a href="https://open.spotify.com/artist/4ZLrfqX4cxTrthF8AILMAM" target="_blank" rel="noopener noreferrer">Spotify</a><a href="https://www.instagram.com/skazi_asher/" target="_blank" rel="noopener noreferrer">Instagram</a></nav></footer>
<script src="../../demo/ui-chrome.js?v=5" defer></script>
<script src="../../demo/plugin-page.js?v=1" defer></script>
</body></html>
"""


def plugins_index_page() -> str:
    all_plugins = plugins()
    cards = []
    for plugin in all_plugins:
        src = plugin["image"].removeprefix("../")
        src480 = f"../{src}"
        src960 = f"../{src.replace('-480', '-960')}"
        width = plugin.get("imageWidth", 480)
        height = plugin.get("imageHeight", 345)
        flag = '<span class="tool-flag is-new">New</span>' if plugin.get("isNew") else ""
        cards.append(
            f'<li><a class="plugin-hub-card" href="{plugin_slug(plugin)}/">'
            f'<span class="plugin-hub-image"><img src="{esc(src480)}" srcset="{esc(src480)} 480w, {esc(src960)} 960w" '
            f'sizes="(max-width: 650px) 88vw, (max-width: 1000px) 44vw, 300px" width="{width}" height="{height}" '
            f'loading="lazy" decoding="async" alt="{esc(plugin["name"])} interface">{flag}</span>'
            f'<span class="micro">{esc(plugin["category"])}<span>{esc(plugin["presets"])}</span></span>'
            f'<h2>{name_html(plugin)}</h2><p>{esc(plugin["subtitle"])}</p></a></li>'
        )
    canonical = f"{SITE_URL}/plugins/"
    title = "All 27 plugins — Free Synths, Effects & MIDI Tools | SKAZI Bundle"
    meta_desc = "Browse all 27 free SKAZI plugins by Asher Swissa: synths, effects and MIDI tools for Windows and macOS. VST3, AU and Standalone. Free download."
    ld = {
        "@context": "https://schema.org",
        "@type": "CollectionPage",
        "name": "SKAZI Bundle plugins",
        "description": meta_desc,
        "url": canonical,
        "isPartOf": {"@type": "WebSite", "name": "SKAZI Bundle", "url": f"{SITE_URL}/"},
        "mainEntity": {
            "@type": "ItemList",
            "numberOfItems": len(all_plugins),
            "itemListElement": [
                {"@type": "ListItem", "position": index + 1, "name": plugin["name"], "url": f"{SITE_URL}/plugins/{plugin_slug(plugin)}/"}
                for index, plugin in enumerate(all_plugins)
            ],
        },
    }
    return f"""<!doctype html>
<html lang="en"><head><meta charset="utf-8"><meta name="viewport" content="width=device-width,initial-scale=1">
<meta http-equiv="Content-Security-Policy" content="default-src 'self'; script-src 'self' 'unsafe-inline'; style-src 'self' 'unsafe-inline'; font-src 'self'; img-src 'self' data:; connect-src 'self' https://api.github.com; media-src 'self'; object-src 'none'; base-uri 'self'; form-action 'none'">
<meta name="theme-color" content="#0c0c0c">
<script>(()=>{{try{{const pref=localStorage.getItem('skazi-theme')||'auto';const dark=pref==='dark'||(pref!=='light'&&matchMedia('(prefers-color-scheme: dark)').matches);document.documentElement.dataset.theme=dark?'dark':'light';document.documentElement.dataset.themePref=pref;}}catch{{}}}})();</script>
<title>{esc(title)}</title>
<meta name="description" content="{esc(meta_desc)}">
<link rel="canonical" href="{canonical}">
<meta property="og:title" content="All 27 SKAZI plugins — free synths, effects &amp; MIDI tools">
<meta property="og:description" content="{esc(meta_desc)}">
<meta property="og:image" content="{SITE_URL}/img/og-image.png">
<meta property="og:image:width" content="1200"><meta property="og:image:height" content="630">
<meta property="og:type" content="website"><meta property="og:url" content="{canonical}">
<meta name="twitter:card" content="summary_large_image">
<link rel="icon" href="../img/favicon.png">
<link rel="apple-touch-icon" sizes="180x180" href="../img/apple-touch-icon.png">
<link rel="preload" href="../fonts/barlow-condensed-700.woff2" as="font" type="font/woff2" crossorigin>
<link rel="stylesheet" href="../demo/site.css?v=11">
<script type="application/ld+json">{json.dumps(ld, ensure_ascii=False)}</script>
</head>
<body>
<a class="skip" href="#main">Skip to content</a>
<header>
<button class="mobile-menu" id="mobile-menu" aria-expanded="false" aria-controls="main-navigation">Menu</button><nav id="main-navigation" aria-label="Main navigation"><a href="../#sound">The sound</a><a href="../#collection">Plugins</a><a href="../#watch">Watch</a><a href="../whats-new/">What's New</a></nav>
<a class="button small" href="../?download=1&amp;intro=0">Get the bundle <span aria-hidden="true">↗</span></a></header>
<main id="main" tabindex="-1">
<section class="shell section plugin-hub" aria-labelledby="plugins-title">
<a class="whats-new-back" href="../">← Back to the bundle</a>
<p class="eyebrow">PLUGIN LIBRARY</p>
<h1 id="plugins-title">ALL 27<br><em>PLUGINS.</em></h1>
<p class="intro">Free synths, effects and MIDI tools by Asher Swissa. Open any plugin for details, a concept preview and the full download.</p>
<div class="plugin-hub-actions"><a class="button" href="../#collection">Try them in the browser</a><a class="button outline" href="../?download=1&amp;intro=0">Download free</a></div>
</section>
<section class="shell section" aria-labelledby="plugin-list-title">
<h2 class="plugin-hub-heading" id="plugin-list-title">EVERY PLUGIN,<br><em>ONE PAGE.</em></h2>
<ul class="plugin-hub-grid">{''.join(cards)}</ul>
</section>
</main>
<footer class="shell"><div class="footer-meta"><p class="footer-credit">© 2026 SKAZI · Official plugin collection · Free plugins by Asher Swissa</p></div>
<nav class="footer-socials" aria-label="Follow SKAZI"><a href="https://www.youtube.com/user/DJSkaziOfficial" target="_blank" rel="noopener noreferrer">YouTube</a><a href="https://open.spotify.com/artist/4ZLrfqX4cxTrthF8AILMAM" target="_blank" rel="noopener noreferrer">Spotify</a><a href="https://www.instagram.com/skazi_asher/" target="_blank" rel="noopener noreferrer">Instagram</a></nav></footer>
<script src="../demo/ui-chrome.js?v=5" defer></script>
<script src="../demo/plugin-page.js?v=1" defer></script>
</body></html>
"""


def sitemap_xml() -> str:
    lastmod = max(dt.date.fromisoformat(entry["date"]) for entry in changelog()).isoformat()
    urls = [
        (f"{SITE_URL}/", "1.0", "weekly"),
        (f"{SITE_URL}/whats-new/", "0.8", "weekly"),
        (f"{SITE_URL}/plugins/", "0.9", "weekly"),
    ]
    urls += [(f"{SITE_URL}/plugins/{plugin_slug(plugin)}/", "0.7", "monthly") for plugin in plugins()]
    lines = ['<?xml version="1.0" encoding="UTF-8"?>', '<urlset xmlns="http://www.sitemaps.org/schemas/sitemap/0.9">']
    for loc, priority, freq in urls:
        lines.append(f'  <url><loc>{loc}</loc><lastmod>{lastmod}</lastmod><changefreq>{freq}</changefreq><priority>{priority}</priority></url>')
    lines.append("</urlset>")
    return "\n".join(lines) + "\n"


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
<script>(()=>{{try{{const pref=localStorage.getItem('skazi-theme')||'auto';const dark=pref==='dark'||(pref!=='light'&&matchMedia('(prefers-color-scheme: dark)').matches);document.documentElement.dataset.theme=dark?'dark':'light';document.documentElement.dataset.themePref=pref;}}catch{{}}}})();</script>
<title>What's New — SKAZI Bundle {esc(latest['tag_name'])}</title>
<meta name="description" content="Every SKAZI update since 7 Nov 2026: TAHINI 1.3, SUBICH 2.0, BULLY 2.0, MIDI GOD 1.2, new plugins and new hardware skins.">
<link rel="canonical" href="{SITE_URL}/whats-new/">
<meta property="og:title" content="What's New — SKAZI Bundle">
<meta property="og:description" content="The full SKAZI changelog: TAHINI 1.3, new plugins and 27 free synths, effects and MIDI tools.">
<meta property="og:image" content="{SITE_URL}/img/og-image.png">
<meta property="og:image:width" content="1200"><meta property="og:image:height" content="630">
<meta property="og:type" content="website"><meta property="og:url" content="{SITE_URL}/whats-new/">
<meta name="twitter:card" content="summary_large_image">
<link rel="icon" href="../img/favicon.png">
<link rel="apple-touch-icon" sizes="180x180" href="../img/apple-touch-icon.png">
<link rel="preload" href="../fonts/barlow-condensed-700.woff2" as="font" type="font/woff2" crossorigin>
<link rel="stylesheet" href="../demo/site.css?v=11">
</head>
<body>
<a class="skip" href="#main">Skip to content</a>
<header>
<button class="mobile-menu" id="mobile-menu" aria-expanded="false" aria-controls="main-navigation">Menu</button><nav id="main-navigation" aria-label="Main navigation"><a href="../#sound">The sound</a><a href="../#collection">Plugins</a><a href="../#watch">Watch</a><a href="./" aria-current="page">What's New</a></nav>
<a class="button small" href="../?download=1&amp;intro=0">Get the bundle <span>↗</span></a></header>
<main id="main" tabindex="-1">
<section class="shell section whats-new-hero">
<a class="whats-new-back" href="../">← Back to the bundle</a>
<p class="eyebrow">WHAT'S NEW</p>
<h1>THE BUNDLE<br><em>KEEPS MOVING.</em></h1>
<p class="intro">SKAZI Bundle <strong>{esc(latest['tag_name'])}</strong> · {esc(date_label)}. Every update since 7 Nov 2026, newest first.</p>
<div class="whats-new-release">
<p class="download-meta" id="download-meta">SKAZI Bundle {esc(latest['tag_name'])} · {esc(date_label)} · Windows ~{win_mb} MB / Mac ~{mac_mb} MB</p>
<span class="release-chip">VST3 · AU · Standalone</span>
<a class="button" href="../?download=1&amp;intro=0">Download free</a>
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
<script src="../demo/ui-chrome.js?v=5" defer></script>
<script src="../demo/site.js?v=5" defer></script>
</body></html>
"""


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--check", action="store_true", help="fail if generated files are stale")
    args = parser.parse_args()

    index_path = DOCS / "index.html"
    current = index_path.read_text(encoding="utf-8")
    updated = render_site_index(current)
    all_plugins = plugins()
    generated = {
        DOCS / "whats-new" / "index.html": whats_new_page(),
        DOCS / "plugins" / "index.html": plugins_index_page(),
        DOCS / "sitemap.xml": sitemap_xml(),
    }
    for plugin in all_plugins:
        generated[DOCS / "plugins" / plugin_slug(plugin) / "index.html"] = plugin_page(plugin, all_plugins)

    stale = []
    if updated != current:
        stale.append(str(index_path.relative_to(ROOT)))
    for path, content in generated.items():
        if not path.exists() or path.read_text(encoding="utf-8") != content:
            stale.append(str(path.relative_to(ROOT)))

    if args.check:
        if stale:
            print("Out of date: " + ", ".join(stale))
            return 1
        print("Site is up to date.")
        return 0

    if updated != current:
        index_path.write_text(updated, encoding="utf-8")
        print(f"Updated {index_path.relative_to(ROOT)}")
    for path, content in generated.items():
        if not path.exists() or path.read_text(encoding="utf-8") != content:
            path.parent.mkdir(parents=True, exist_ok=True)
            path.write_text(content, encoding="utf-8")
            print(f"Updated {path.relative_to(ROOT)}")
    return 0


if __name__ == "__main__":
    sys.exit(main())
