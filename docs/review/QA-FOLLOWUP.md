# Website QA follow-up — 27 October 2026

## Resolved in this PR

- Hero sound is off on every page load. An explicit, labelled toggle enables/mutes it; clicking an artist identity is also an explicit play/pause action. Keyboard focus alone never starts playback. The plugin gallery remains silent.
- The installation guide receives focus on opening. Close and Escape restore focus to its trigger.
- The image lightbox makes the background inert and restores focus on Close/Escape. The original PNG is loaded for enlargement, not the compressed thumbnail.
- The opening Hero fills the viewport, with a minimal circular arrow linking to the gallery and moving keyboard focus there. The former Explore the plugins text link was removed. The Hero includes extra bottom breathing room (80px desktop, 56px mobile) beyond the viewport; the scroll cue stays within the opening screen. Short screens can grow to preserve content.
- Hero and all 15 plugin thumbnails use responsive WebP variants with intrinsic dimensions. Reel mode requests a larger candidate. Existing full-size PNG assets remain available. See image-optimization.json for source and variant sizes: source images total 4,967,572 bytes; small variants total 416,680 bytes (about 92% smaller). This is an asset-size comparison, not a measured page-load-speed claim.
- Instrument and effect badges use Netflix red (#E50914) with white text. Small artist captions are 11px. Guide and Reel corners now match the rounded design.

## Verified

Manual interaction checks in the in-app Chromium browser and Chrome:

- Sound starts disabled; enable plays, mute pauses.
- Guide opening focuses Close; Escape returns to the guide trigger.
- Image enlargement works with pointer and Enter; Escape closes it, removes inert and restores the image trigger.
- The intro runs on every document load and crossfades into the Hero logo; reloads use a shorter transition with a subdued red halo. The loading logo matches the Hero logo width and moves from screen center to its destination while crossfading when that destination is visible. Skip and reduced-motion support remain.
- Grid/Reel and keyboard End navigation reach QUAZI as item 15; browsing remains silent (in-app browser).
- 390px mobile: no horizontal overflow; gallery shortcut focuses the gallery. Viewport override reset after checking.
- No JavaScript errors captured during the tested interactions.
- Both standalone scripts and all inline scripts parse; git diff --check passes.

Calculated contrast ratios for selected opaque colour pairs:

| Text | Ratio |
| --- | --- |
| White instrument badge text on Netflix red | 4.79:1 |
| White effect badge text on Netflix red | 4.79:1 |
| Netflix red large heading on card (#171717) | 3.74:1 |
| Card description | 8.74:1 |
| White preset text on Netflix red | 4.79:1 |
| Inactive view selector | 7.05:1 |

These checks cover the revised pairs, not every possible rendered state.

## Still requires external validation

- Firefox and Safari / iOS Safari are not available through this environment's browser controls.
- No live NVDA, VoiceOver or other screen-reader session was run. Keyboard and accessibility-tree inspection are not substitutes for that test.
- A complete accessibility audit, every hover/focus contrast combination, zoom/text resizing, real-device touch and throttled-network performance testing remain release checks.
- Installer execution is outside this website QA pass. No claim of full WCAG certification or all-browser compatibility is made.

Intro playback no longer uses a stored first-visit preference.

## Phone layout and intro polish

- Artist image and audio controls are hidden at widths up to 600px; verified hidden at 390px and visible at 768px. Switching into phone layout disables and stops playback.
- Phone Hero retains downloads, DAW compatibility and guide, with no horizontal overflow in the checked 390px viewport.
- Intro adds layered red orbit rings and a soft logo reveal with a 2.1-second opening dwell and 650ms reload dwell. Reloads stay subdued; Skip and reduced-motion styles remain.

## Responsive hierarchy pass

- Checked 360, 390, 600, 768, 1024 and 1440px viewport widths in Chromium; no horizontal overflow in these checks. Phone artist remains hidden through 600px, visible at 768px.
- Grid uses one column through 650px, two through 1000px, then three. Tablet Hero uses balanced columns, constrained headings and wrapping download controls.
- Card titles and roles lead the reading order; descriptions, subdued feature tags and separated changelog rows use consistent spacing. Full descriptions remain visible. Changelog opening verified on narrow mobile.

## Conversion pass — 30 October 2026

- Sticky site bar (logo, Plugins, Install guide, GitHub) with a download button that appears once the hero buttons scroll away; phones get a fixed bottom download bar instead. The hero's own guide button was removed because the bar's Install guide link replaces it.
- The opening sequence runs once per browser session (sessionStorage key `skazi-intro-seen`), with Skip and reduced-motion support unchanged.
- Hero is capped at one viewport: logo height scales with the screen, the stats strip was folded into a proof line under the lead, and the empty band below the content is gone.
- Download buttons follow the visitor's OS (matching button first and red), show installer size inside the button, and show version and release date underneath. Values are static fallbacks refreshed from the GitHub releases API when reachable. The SmartScreen note (Windows) or right-click-to-open note (Mac) sits directly under the buttons.
- Each of the 13 cards with a sketch has a PREVIEW button playing `audio/<name>.mp3` (encoded from the generated WAVs, about 200 KB each). Starting a card preview stops the artist track and vice versa. The previews are original sketches made for the page, not plugin renders, and the gallery says so.
- Checked in the in-app Chromium at 1440×900 and 375×812: intro once per session, sticky bar and bottom bar, OS swap (simulated Mac), preview play/stop with live-region status, lightbox inert handling, no console errors, no horizontal overflow.

## Hero control, plugin details and post-download notice — 30 October 2026

- Hero artist audio, its toggle and the mono half of the portrait were removed. The portrait is colour only, with SKAZI and ASHER SWISSA as static captions.
- Windows and Mac downloads are one segmented hero control: the visitor's OS is highlighted, hovering the other side previews it, a click makes it the choice and starts that download. The header carries separate Windows and Mac buttons once the hero control scrolls away; phones keep the bottom bar.
- Card sound previews and their MP3 clips were removed. Clicking a card (image, text or the What's new button, Enter on the focused image) opens a dialog with the full screenshot, a What's new section (the card's changelog, or "No changes in this release.") and Highlights. Escape and Close restore focus to the trigger; the page behind is inert. The old image-only lightbox is gone.
- The SmartScreen text now appears as a dismissible notice after a Windows download starts; Mac downloads show the right-click-to-open note. The inline hero notes were removed.

### QA pass (in-app Chromium)

Checked at 1440×900, 1366×768, 1024×768, 768×1024, 375×812 and 360×740: hero fits one viewport on every desktop size, no horizontal overflow at any width, no console errors, every local asset referenced by the page resolves, no duplicate ids, every aria-controls / aria-labelledby / hash link target exists, all images have alt text, both inline scripts and both external scripts parse. Intro plays once per session. Grid and Reel both open the details dialog; Reel arrows still advance. Guide opens from the header and Escape returns focus to the header button. Download clicks were intercepted during testing so no installer was fetched.

### Findings outside this pass

- **The live release is ahead of this page.** GitHub release v1.13 lists 27 plugins; the page and this branch have 15. Missing on the page: SKACID, SKILTER, SKWIDE and SKAZI REVERB. The "15 plugins" and "8,168 presets" claims and the page title are therefore stale against the current installer. This branch has no screenshots or copy for the four, so they were not added.
- Hover-state rendering could not be captured by the browser tooling; the hover swap on the hero control is verified by its CSS and by screenshots taken while the pointer rested on a segment, not by an automated assertion.
- The DAW icons remain seven focusable list items with no action (pre-existing). Firefox and Safari were not available.
- The two artist tracks in docs/audio (skazi-junam.mp3, asher-imani.mp3) are no longer referenced and can be deleted; the generated WAV sketches are untracked and unused.


## PR #8 follow-up - 17 December 2026

Resolved in the current branch: 27-plugin counts, real update badges, What's New page, Watch section, TWISTER link without email, Specs/FAQ, live download fallback, self-hosted fonts, static catalog markup, accessible dialog navigation, draft restore, project files, central undo/redo and four-bar editing. The full evidence is in `QA-HANDOFF.md` under Revision 43.

Still open for external validation: Safari/Firefox/iOS, physical touch devices, live screen readers, high-contrast OS modes, native installer execution, and the Lighthouse >=95 mobile performance target. The measured local accessibility, best-practices and SEO scores are 100; performance is documented as below target rather than claimed.


## Full QA pass - 17 December 2026

462 Playwright checks now pass. The pass covered all 27 dialogs and focus returns, every filter/search state, all links/media/downloads, studio transport, four-bar isolation, undo/redo, drafts, project files, WAV export, mobile menu/download bar and 320-1440 px layouts. axe reported zero violations of any impact.

Five UI defects were fixed: header identity/CTA visibility, mobile menu wrapping, short-height hero overlap, the pattern grid collapsing into the inspector column, and modal/default labels. Lighthouse observed LCP is 0.3 s on mobile and desktop; the simulated performance score remains 87/72 because Lantern estimates a 4.0 s LCP. See Revision 44 in `QA-HANDOFF.md`.


## Cross-browser / touch / installer pass - 19 December 2026

Chromium 462, Firefox 462, WebKit 454 full checks and 28 touch-emulation checks pass; accessibility tree has 16 passing checks. Windows installer was installed silently, verified as 27 VST3 + 27 apps, and uninstalled cleanly. macOS pkg was hash-verified and inspected (27 VST3/AU/app bundles) but cannot be executed on Windows. A live screen reader, physical devices and DAW loading remain external. Evidence: `INSTALLER-QA.md` and Revision 45 in `QA-HANDOFF.md`.


## Header and DAW redesign - 19 December 2026

Top bar modernized and logo duplication removed; animated red ribbon removed; update bar made solid site red and thinner; DAW restyled with a 27-plugin rack (filters, thumbnails, dialog access). Full Chromium 468 / Firefox 468 / WebKit 460 checks, touch 28, accessibility tree 18 and axe 0 violations pass. See Revision 46.


## AI-slop/design pass - 19 December 2026

Concrete headlines and labels replace numbered/generic copy; catalog now 4-column at desktop with 8 default cards; featured band is dark and cohesive; plugin names unified; footer nav and compact phone hero added. Chromium/Firefox 473, WebKit 465, touch 28, accessibility tree 18, axe 0. See Revision 47.


## DAW audition / Undo-Redo / red pass - 19 December 2026

Removed the sound-sketch accordion, the HEAR THE DIFFERENCE compare widget and the hero sound-lab link. Added per-plugin Play buttons, a 27-plugin audition selector and one-octave keyboard using browser sketch voices; redesigned Undo/Redo with icons and fixed title wrapping; unified all studio/site red to #e50914; forced filter labels to one line. Chromium/Firefox 484, WebKit 476, touch 28, accessibility tree 18, plugin-voice unit test and axe 0 pass. See Revision 48.


## Track instrument + Updated removal - 19 December 2026

Tracks can now be assigned any of the 27 plugins (Sound panel selector, per-device selector and rack "Use on track"), persisted in state/project/draft and routed through plugin voices in live playback and WAV export. Updated badges/flags removed. Chromium/Firefox 520, WebKit 512, touch 28, accessibility tree 18, axe 0. See Revision 49.


## Hero motion, download popup and back-to-top - 19 December 2026

Added the hero ambient motion layer, a shared Windows/Mac download popup for the hero and header CTAs, a back-to-top control and a per-track quick plugin switch in the arranger; removed the duplicate Download top-nav link. Fixed restore-banner button contrast timing in WebKit and made QA robust to deferred studio styles and Windows screenshot write errors. Chromium 541, Firefox 541, WebKit 533, touch 28, accessibility tree 18, axe 0. See Revision 50.


## Static red hero glow - 19 December 2026

Removed the keyframe animations from the red hero glow layers and orbit ring; they now stay static. The neutral grid drift and pointer spotlight/tilt remain. Chromium full QA 541, axe 0. See Revision 51.


## Neutral hover states - 19 December 2026

Removed red hover accents across the site and studio (links, cards, buttons, rack, studio controls); hover is now neutral white/gray while keyboard focus rings and selected/pressed red states stay red. Chromium full QA 541, axe 0. See Revision 52.


## Static hero except colour reveal - 19 December 2026

All hero motion removed except the grayscale-to-color pointer reveal: no grid drift, spotlight, tilt, scroll drift or entrance animations. Chromium 544, Firefox 544, WebKit 536, axe 0. See Revision 53.


## Plugin pages, download transparency, MIDI export and performance - 20 December 2026

Added 27 static plugin pages and a hub with SEO/OG/JSON-LD and sitemap coverage, live GitHub download counts, SHA-256 checksums, install-guide link and requirements in the download popup, Standard MIDI export in SKAZI Studio with a unit test, WebP conversion of 10 large assets and a fresh Lighthouse run (mobile 88, desktop 99, A11y/Best/SEO 100). Stabilized Firefox/WebKit QA waits. Chromium 629, Firefox 629, WebKit 621, touch 28, accessibility tree 18, axe 0. See Revision 54.


## Manual QA checklist for external checks - 20 December 2026

Added `docs/review/MANUAL-QA.md` with the remaining real-device, real-Safari/iOS, screen-reader, macOS installer and DAW checks so they can be run manually before release. See Revision 55.


## Liquid glass news cards, red date fix and clean hero background - 20 December 2026

Removed the red hero glows and orbit ring, switched the homepage news dates from pink to bright UI red and gave the What's New teaser cards an iOS-style liquid glass treatment. Chromium 633, Firefox 633, WebKit 625, touch 28, accessibility tree 18, axe 0. See Revision 56.


## Liquid Glass across the site UI - 20 December 2026

Extended liquid glass from the news cards to the whole site and Studio: header/nav, buttons, catalog and featured cards, watch frames, TWISTER, setup/download/specs panels, dialogs, mobile bars, footer pills, plugin pages, timeline cards and studio surfaces. Lighthouse mobile 87 / desktop 99, A11y/Best/SEO 100. Chromium 633, Firefox 633, WebKit 625, touch 28, accessibility tree 18, axe 0. See Revision 57.


## Light theme, theme selector, accessibility controls and hero polish - 21 December 2026

Added an Auto/Light/Dark theme selector (persisted, follows the OS by default) and a white liquid-glass light theme, an icon-only accessibility dialog (high contrast, reduce motion, text sizes, reset), a bare high-resolution red hero logo, transparent color cutouts of the SKAZI hero and story portraits, icon-only header controls and a light-theme hover/focus audit. Chromium 677, Firefox 677, WebKit 669, touch 28, accessibility tree 18, axe 0 in both themes. See Revision 58.


## Studio Liquid Glass 2.0, restore banner, full catalogue and cleaner hero cutout - 21 December 2026

Re-cut the hero portrait with cleaner hair edges and a bottom fade, redesigned SKAZI Studio with theme-aware Liquid Glass tokens and a new title lockup, rebuilt the restore-session banner as a glass card with session details, and removed the "START WITH THESE THREE" shortlist so all 27 plugins follow Studio directly. Chromium 685, Firefox 685, WebKit 677, touch 28, accessibility tree 18, axe 0 (including the expanded Studio in both themes). See Revision 59.


## Demo-only studio, removed bottom download section, clean hero cutout and minimal header - 21 December 2026

Decontaminated the hero cutout edges, removed the redundant bottom download section (download lives at the top and in the popup), stripped the Studio back to a browser demo (no restore, project files, draft persistence or export), rebuilt the Studio top bar to be minimal and put the same logo size and clean technical copy across both themes. Chromium 658, Firefox 658, WebKit 652, touch 28, accessibility tree 18, axe 0 in both themes. See Revision 60.


## Red plugin accents, footer icons and transport buttons - 21 December 2026

Restored red plugin-name suffixes, rebuilt YouTube and Spotify footer icons with adaptive outline colors, and fixed light-theme Play/Pause/Stop styling with no dark backing or black shadows. Chromium 662, Firefox 662, WebKit 656, touch 28, accessibility tree 18, axe 0 in both themes. See Revision 61.


## Animated What's New ribbon with 30s auto-hide - 21 December 2026

Added the scrolling What's New news ticker above the header with pause-on-hover, manual dismiss and automatic 30-second hide (no countdown number or persisted dismissal). Chromium 669, Firefox 669, WebKit 663, touch 28, accessibility tree 18, axe 0 in both themes. See Revision 62.
