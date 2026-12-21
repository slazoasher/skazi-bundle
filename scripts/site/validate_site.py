#!/usr/bin/env python3
"""Validate the static SKAZI site using only the Python standard library."""
from __future__ import annotations

import datetime as dt
import html
import json
import re
import sys
from pathlib import Path
from urllib.parse import unquote, urlsplit

ROOT = Path(__file__).resolve().parents[2]
DOCS = ROOT / "docs"
DEMO = DOCS / "demo"
SITE = "https://slazoasher.github.io/skazi-bundle"
CATEGORIES = {"Instruments", "Effects", "MIDI"}
BANNED = [
    "19 instruments",
    "19 FREE",
    "19 plugins",
    "462 presets",
    "Your Splice risers",
    "Splice layer",
    "91 MB",
    "skazi-list",
    "workers.dev",
]
REQUIRED_PLUGIN_FIELDS = {"folder", "name", "nameParts", "category", "subtitle", "description", "presets", "image", "tags", "preview", "version", "updated", "isNew", "whatsNew"}

errors: list[str] = []


def fail(message: str) -> None:
    errors.append(message)


def load(path: Path):
    return json.loads(path.read_text(encoding="utf-8"))


def parse_date(value: str, where: str):
    try:
        return dt.date.fromisoformat(value)
    except ValueError:
        fail(f"{where}: invalid date {value!r}")
        return None


def check_plugins() -> list[dict]:
    path = DEMO / "plugins.json"
    try:
        plugins = load(path)
    except (OSError, json.JSONDecodeError) as exc:
        fail(f"plugins.json: {exc}")
        return []
    if not isinstance(plugins, list) or len(plugins) != 27:
        fail(f"plugins.json: expected 27 records, got {len(plugins) if isinstance(plugins, list) else 'not a list'}")
    folders = set()
    for index, plugin in enumerate(plugins):
        where = f"plugins.json[{index}]"
        if not isinstance(plugin, dict):
            fail(f"{where}: not an object")
            continue
        missing = REQUIRED_PLUGIN_FIELDS - plugin.keys()
        if missing:
            fail(f"{where}: missing {sorted(missing)}")
            continue
        folder = plugin["folder"]
        if folder in folders:
            fail(f"{where}: duplicate folder {folder}")
        folders.add(folder)
        if plugin["category"] not in CATEGORIES:
            fail(f"{where}: unknown category {plugin['category']!r}")
        if len(plugin["nameParts"]) != 2:
            fail(f"{where}: nameParts must have two entries")
        if not plugin["tags"] or not all(isinstance(tag, str) for tag in plugin["tags"]):
            fail(f"{where}: tags must be a non-empty string list")
        if not isinstance(plugin["isNew"], bool):
            fail(f"{where}: isNew must be a boolean")
        if plugin["updated"]:
            parse_date(plugin["updated"], where)
        image = (DEMO / plugin["image"]).resolve()
        if not image.exists():
            fail(f"{where}: missing image {plugin['image']}")
        image960 = image.with_name(image.name.replace("-480", "-960"))
        if not image960.exists():
            fail(f"{where}: missing 960 image for {plugin['image']}")
        preview = DOCS / "audio" / f"{plugin['preview']}.wav"
        if plugin["preview"] and not preview.exists():
            fail(f"{where}: missing preview {preview.relative_to(ROOT)}")
        if not isinstance(plugin.get("imageWidth"), int) or not isinstance(plugin.get("imageHeight"), int):
            fail(f"{where}: missing imageWidth/imageHeight")
    return plugins


def check_changelog(plugins: list[dict]) -> None:
    folders = {plugin["folder"] for plugin in plugins}
    try:
        entries = load(DEMO / "changelog.json")
    except (OSError, json.JSONDecodeError) as exc:
        fail(f"changelog.json: {exc}")
        return
    if not isinstance(entries, list) or not 10 <= len(entries) <= 12:
        fail(f"changelog.json: expected 10-12 entries, got {len(entries) if isinstance(entries, list) else 'not a list'}")
    dates = []
    titles = set()
    for index, entry in enumerate(entries):
        where = f"changelog.json[{index}]"
        for field in ("date", "title", "version", "summary", "plugins", "href"):
            if field not in entry:
                fail(f"{where}: missing {field}")
        date = parse_date(entry.get("date", ""), where)
        if date:
            dates.append(date)
        if entry.get("title") in titles:
            fail(f"{where}: duplicate title")
        titles.add(entry.get("title"))
        if not entry.get("plugins"):
            fail(f"{where}: no plugins")
        for folder in entry.get("plugins", []):
            if folder not in folders:
                fail(f"{where}: unknown plugin folder {folder}")
        if entry.get("href") and not entry["href"].startswith("https://"):
            fail(f"{where}: href must be absolute https")
    if dates != sorted(dates, reverse=True):
        fail("changelog.json: dates must be newest first")


def check_release() -> None:
    try:
        release = load(DEMO / "releases.json")
    except (OSError, json.JSONDecodeError) as exc:
        fail(f"releases.json: {exc}")
        return
    if release.get("tag_name") != "v1.37":
        fail("releases.json: expected tag v1.37")
    names = {asset.get("name") for asset in release.get("assets", [])}
    if not {"SKAZI.Bundle.Setup.exe", "SKAZI.Bundle.pkg"} <= names:
        fail("releases.json: missing installer assets")
    for asset in release.get("assets", []):
        if not re.fullmatch(r"[0-9a-f]{64}", str(asset.get("sha256", ""))):
            fail(f"releases.json: {asset.get('name')} missing a valid sha256")


def iter_text_files():
    for suffix in ("*.html", "*.js", "*.json", "*.css", "*.md", "*.txt", "*.xml"):
        yield from DOCS.rglob(suffix)


def check_banned_strings() -> None:
    for path in iter_text_files():
        if any(part in {"fonts"} for part in path.parts):
            continue
        text = path.read_text(encoding="utf-8", errors="replace")
        for phrase in BANNED:
            if phrase in text and path.name != "validate_site.py":
                fail(f"{path.relative_to(ROOT)}: contains banned text {phrase!r}")
    readme = ROOT / "README.md"
    if readme.exists():
        text = readme.read_text(encoding="utf-8", errors="replace")
        for phrase in BANNED:
            if phrase in text:
                fail(f"README.md: contains banned text {phrase!r}")


def parse_attrs(tag: str) -> dict[str, str]:
    return dict(re.findall(r'([a-zA-Z_:][-a-zA-Z0-9_:.]*)\s*=\s*"([^"]*)"', tag))


def check_links() -> None:
    pages = [DOCS / "index.html", DOCS / "whats-new" / "index.html", DOCS / "404.html", DOCS / "plugins" / "index.html"]
    pages += sorted((DOCS / "plugins").glob("*/index.html"))
    for page in pages:
        if not page.exists():
            fail(f"missing page {page.relative_to(ROOT)}")
            continue
        raw = page.read_text(encoding="utf-8")
        ids = set(re.findall(r'\bid="([^"]+)"', raw))
        for match in re.finditer(r'<(a|link|script|img|source|video)\b[^>]*>', raw):
            tag = match.group(0)
            attrs = parse_attrs(tag)
            for name in ("href", "src"):
                value = attrs.get(name)
                if not value:
                    continue
                if value == "#":
                    fail(f"{page.relative_to(ROOT)}: empty href found")
                    continue
                if re.match(r"^(https?:|mailto:|data:|javascript:)", value):
                    continue
                if value.startswith("#"):
                    if unquote(value[1:]) not in ids and value != "#":
                        fail(f"{page.relative_to(ROOT)}: missing anchor {value}")
                    continue
                parts = urlsplit(value)
                target = (page.parent / unquote(parts.path)).resolve()
                if not target.exists():
                    fail(f"{page.relative_to(ROOT)}: broken link {value}")
                if parts.fragment and target.suffix == ".html" and target.exists():
                    other_ids = set(re.findall(r'\bid="([^"]+)"', target.read_text(encoding="utf-8")))
                    if unquote(parts.fragment) not in other_ids:
                        fail(f"{page.relative_to(ROOT)}: missing anchor {value}")


def check_seo(index: str) -> None:
    expected_title = "SKAZI Bundle — 27 Free Synths, Effects & MIDI Tools by Asher Swissa"
    title = re.search(r"<title>(.*?)</title>", index, re.S)
    if not title or html.unescape(title.group(1)).strip() != expected_title:
        fail("index.html: title is not the approved 27-plugin title")
    required = [
        'rel="canonical"',
        'property="og:title"',
        'property="og:description"',
        'property="og:image"',
        'name="twitter:card"',
        'name="theme-color"',
        'application/ld+json',
        "SoftwareApplication",
        "Asher Swissa",
        "v1.37",
    ]
    for needle in required:
        if needle not in index:
            fail(f"index.html: missing {needle}")
    if "aggregateRating" in index:
        fail("index.html: invented aggregateRating found")
    if "fonts.googleapis" in index:
        fail("index.html: external Google Fonts reference found")
    for css in ("demo/site.css", "demo/studio.css"):
        if css not in index:
            fail(f"index.html: missing {css}")
    if "demo/demo.css" in index or "site-experience" in index or "film-gallery" in index:
        fail("index.html: old CSS layer reference found")
    for phrase in (">19<", "19 instruments", "19 FREE"):
        if phrase in index:
            fail(f"index.html: old count {phrase!r} found")
    if ">27<" not in index and "27 instruments" not in index and "27 Free" not in index:
        fail("index.html: 27 count not visible")
    cards = index.count('data-plugin="')
    if cards < 27:
        fail(f"index.html: expected at least 27 prerendered plugin cards, got {cards}")


def check_images_and_videos() -> None:
    names = ["index.html", "whats-new/index.html", "plugins/index.html"]
    names += [str(path.relative_to(DOCS)).replace("\\", "/") for path in sorted((DOCS / "plugins").glob("*/index.html"))]
    for name in names:
        page = DOCS / name
        if not page.exists():
            continue
        raw = page.read_text(encoding="utf-8")
        for tag in re.findall(r"<img\b[^>]*>", raw):
            attrs = parse_attrs(tag)
            if "alt" not in attrs:
                fail(f"{name}: image without alt {attrs.get('src')}")
            if not attrs.get("width") or not attrs.get("height"):
                fail(f"{name}: image without width/height {attrs.get('src')}")
        for tag in re.findall(r"<video\b[^>]*>", raw):
            if "poster" not in tag:
                fail(f"{name}: video without poster")
            if "autoplay" in tag:
                fail(f"{name}: autoplay video found")
    index = (DOCS / "index.html").read_text(encoding="utf-8")
    if "<video" not in index or "poster=" not in index:
        fail("index.html: watch videos missing")


def check_support_files() -> None:
    robots = DOCS / "robots.txt"
    if not robots.exists():
        fail("missing robots.txt")
    elif "Sitemap:" not in robots.read_text(encoding="utf-8") or "/demo/qa/" not in robots.read_text(encoding="utf-8"):
        fail("robots.txt: expected sitemap and QA disallow")
    sitemap = DOCS / "sitemap.xml"
    if not sitemap.exists() or SITE + "/whats-new/" not in sitemap.read_text(encoding="utf-8"):
        fail("sitemap.xml: missing or missing whats-new url")
    elif SITE + "/plugins/" not in sitemap.read_text(encoding="utf-8"):
        fail("sitemap.xml: missing plugins hub url")
    if sitemap.exists():
        sitemap_text = sitemap.read_text(encoding="utf-8")
        for plugin in check_plugins():
            if f"{SITE}/plugins/{plugin['folder'].lower()}/" not in sitemap_text:
                fail(f"sitemap.xml: missing plugin url for {plugin['name']}")
    if not (DOCS / "404.html").exists():
        fail("missing 404.html")
    redirect = DOCS / "demo" / "index.html"
    if not redirect.exists():
        fail("missing docs/demo/index.html redirect")
    else:
        text = redirect.read_text(encoding="utf-8")
        if "http-equiv=\"refresh\"" not in text and "http-equiv='refresh'" not in text:
            fail("docs/demo/index.html is not a redirect")
        if "noindex" not in text:
            fail("docs/demo/index.html: missing noindex")
    for pattern in ("review/*.html", "demo/qa/*.html"):
        for page in DOCS.glob(pattern):
            if "noindex" not in page.read_text(encoding="utf-8"):
                fail(f"{page.relative_to(ROOT)}: missing noindex")


def check_whats_new() -> None:
    page = DOCS / "whats-new" / "index.html"
    if not page.exists():
        fail("missing whats-new/index.html")
        return
    raw = page.read_text(encoding="utf-8")
    if raw.count('class="timeline-item"') != 12:
        fail(f"whats-new: expected 12 timeline items, got {raw.count('class=\"timeline-item\"')}")
    if "data-plugin-link" not in raw:
        fail("whats-new: no plugin links")
    if "noindex" in raw:
        fail("whats-new: should be indexable")


def check_plugin_pages() -> None:
    all_plugins = check_plugins()
    hub = DOCS / "plugins" / "index.html"
    if not hub.exists():
        fail("missing plugins/index.html")
    else:
        raw = hub.read_text(encoding="utf-8")
        if f'<link rel="canonical" href="{SITE}/plugins/">' not in raw:
            fail("plugins/index.html: missing canonical")
        if raw.count('class="plugin-hub-card"') != len(all_plugins):
            fail("plugins/index.html: plugin card count mismatch")
        if raw.count("<h1") != 1:
            fail("plugins/index.html: expected one h1")
        if "noindex" in raw:
            fail("plugins/index.html: should be indexable")
    for plugin in all_plugins:
        slug = plugin["folder"].lower()
        page = DOCS / "plugins" / slug / "index.html"
        if not page.exists():
            fail(f"missing plugins/{slug}/index.html")
            continue
        raw = page.read_text(encoding="utf-8")
        where = f"plugins/{slug}/index.html"
        canonical = f"{SITE}/plugins/{slug}/"
        if f'<link rel="canonical" href="{canonical}">' not in raw:
            fail(f"{where}: missing canonical")
        if f'<meta property="og:url" content="{canonical}">' not in raw:
            fail(f"{where}: missing og:url")
        required = [
            'name="description"',
            'property="og:title"',
            'property="og:description"',
            'property="og:image"',
            'name="twitter:card"',
            "application/ld+json",
            '"@type": "SoftwareApplication"',
            '"@type": "BreadcrumbList"',
            plugin["name"],
            f'data-preview-src="../../audio/{plugin["preview"]}.wav"',
        ]
        for needle in required:
            if needle not in raw:
                fail(f"{where}: missing {needle}")
        if raw.count("<h1") != 1:
            fail(f"{where}: expected one h1")
        if "noindex" in raw:
            fail(f"{where}: should be indexable")
        if "aggregateRating" in raw:
            fail(f"{where}: invented aggregateRating found")


def check_rendered() -> None:
    sys.path.insert(0, str(ROOT / "scripts" / "site"))
    try:
        import render_site
    except Exception as exc:  # pragma: no cover - surfaces as validator failure
        fail(f"render_site.py import failed: {exc}")
        return
    index = (DOCS / "index.html").read_text(encoding="utf-8")
    if render_site.render_site_index(index) != index:
        fail("index.html catalog/news block is stale; run python scripts/site/render_site.py")
    page = DOCS / "whats-new" / "index.html"
    if page.exists() and render_site.whats_new_page() != page.read_text(encoding="utf-8"):
        fail("whats-new/index.html is stale; run python scripts/site/render_site.py")
    hub = DOCS / "plugins" / "index.html"
    if not hub.exists() or render_site.plugins_index_page() != hub.read_text(encoding="utf-8"):
        fail("plugins/index.html is stale; run python scripts/site/render_site.py")
    all_plugins = render_site.plugins()
    for plugin in all_plugins:
        slug = render_site.plugin_slug(plugin)
        path = DOCS / "plugins" / slug / "index.html"
        if not path.exists() or render_site.plugin_page(plugin, all_plugins) != path.read_text(encoding="utf-8"):
            fail(f"plugins/{slug}/index.html is stale; run python scripts/site/render_site.py")
    sitemap = DOCS / "sitemap.xml"
    if not sitemap.exists() or render_site.sitemap_xml() != sitemap.read_text(encoding="utf-8"):
        fail("sitemap.xml is stale; run python scripts/site/render_site.py")


def check_media_files() -> None:
    for path in (DOCS / "video").glob("*.mp4"):
        if path.stat().st_size < 100_000:
            fail(f"{path.relative_to(ROOT)}: suspiciously small video")
    for name in ("promo-poster.webp", "twister.webp"):
        if not (DOCS / "img" / name).exists():
            fail(f"missing img/{name}")


def main() -> int:
    index = (DOCS / "index.html").read_text(encoding="utf-8")
    plugins = check_plugins()
    check_changelog(plugins)
    check_release()
    check_banned_strings()
    check_links()
    check_seo(index)
    check_images_and_videos()
    check_support_files()
    check_whats_new()
    check_plugin_pages()
    check_media_files()
    check_rendered()
    if errors:
        print(f"{len(errors)} problem(s):")
        for error in errors:
            print(" - " + error)
        return 1
    print(f"OK: {len(plugins)} plugins, 12 changelog entries, SEO and links valid.")
    return 0


if __name__ == "__main__":
    sys.exit(main())
