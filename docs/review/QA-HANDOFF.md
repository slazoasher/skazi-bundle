# Website handoff — 2 November 2026

The new design is the primary page at `docs/index.html`; `/demo/` uses the same client assets and remains available. The initial report covers revision 37; revision 38 and 39 follow-ups are recorded below. The branch is merged with upstream `main`; its FilterFish changes and promo assets are retained.

## What was verified

- **Stable surfaces:** the sticky header is solid and the dark dialog overlay is unblurred. The DAW and software setup panel no longer animate their entire surfaces on entry. Hovered controls use no brightness filters or lift transforms; software cards keep stable selected/idle backgrounds during rapid pointer movement. Build and WAV save are adjacent 44px icon-only actions with accessible labels and tooltips.

- **24 axe-core 4.14 cases:** Mixer, Pattern, Device, plugin dialog, installation/Windows notice and opening at 1440, 768, 390 and 320 CSS pixels. Zero reported violations for WCAG A/AA tags through 2.2 and best practices. Raw results are in [qa/](qa/).
- **All 19 plugin dialogs:** opened from the new root page; all full-size images loaded. Escape closed them and returned focus. No captured browser warnings, errors or CSP violations.
- **All seven DAW choices:** guidance updates correctly. The software name and all step numbers stay exactly `#e50914`; the software name uses 19px bold text so this exact red meets the large-text contrast threshold.
- **Responsive layout:** no document overflow at 320/390px; the arrangement scrolls within its own container. Hero download SVG centre offset is 0px. The mobile hero separates the logo and portrait. Studio One's white image corners are clipped to the original rounded icon silhouette.
- **Selection and hover:** only the selected arrangement row, its clips and matching mixer strip use the red selection colour. Enabled power buttons remain red to indicate audible channels. Device expansion is at the side, hidden until hover/focus on desktop, available on touch. Social icons turn Netflix red on hover; text remains readable.
- **Transport:** Play → Pause → Resume retains the audio clock; Stop rewinds and hides itself. Preset/tempo changes and builds enter on bar boundaries. Solo, mute, levels and the four shaping controls work.
- **Pattern:** select/add notes, Shift-click/Delete removal, pitch for melodic tracks, per-step velocity/length, acid accent/slide, Clear, Reset and Undo. Clip previews reflect the sequence. Edits reach the live engine and WAV rendering.
- **WAV export:** an actual stereo 44.1kHz/16-bit download was saved and inspected. It contains four bars plus an effects tail and respects mute/solo, notes, levels, tempo and shaping controls. [Example](studio-preview.wav).
- **Audio rendering:** seven native `OfflineAudioContext` renders cover three presets, all controls at maximum, dense maximum-length/velocity edits, explicit note/articulation edits and full mute. All samples were finite; no sample clipping. Peak was about −6dBFS for the default presets and −1.37dBFS in the dense maximum case. Full mute produced digital silence. See [audio-render.json](qa/audio-render.json).
- Local references, IDs, alt attributes, JavaScript syntax, audio lifecycle regression tests, intro lifecycle tests and musical sequence/WAV tests pass.

## Reproducing the checks

Serve `docs/` with a static HTTP server, then open `/demo/qa/` and run **Run all 28 cases**. Open `/demo/qa/audio.html` for the native audio renders. The included axe distribution retains its MPL 2.0 license in `demo/qa/AXE-LICENSE.txt`.

```powershell
node docs/demo/tests/audio-lifecycle.cjs
node docs/demo/tests/opening-lifecycle.cjs
node docs/demo/tests/studio-sequence.cjs
```

The root retains the existing Content Security Policy and social metadata. The revision 37 studio used original browser synthesis. Revision 42, documented below, introduces recordings rendered from three native plugins while retaining browser processing for the remaining parts. The master has a low-cut, compression, a soft saturation ceiling and output headroom. Processing and rendering use the browser's [Web Audio APIs](https://developer.mozilla.org/en-US/docs/Web/API/OfflineAudioContext); gain changes use [scheduled smoothing](https://developer.mozilla.org/en-US/docs/Web/API/AudioParam/setTargetAtTime).

## Limits

Tested in the Chromium-based Codex browser on Windows. These results do not constitute WCAG certification or a claim of release-master audio quality. Native screen readers, Safari/Firefox, physical touch devices, high-contrast OS modes, true-peak/loudness compliance and native installer execution were not tested. Some gradient/image contrast remains a manual-review case; not every cursor-reveal position was measured. Audit states normalize scroll position to avoid sticky-header partial-visibility artefacts. Keyboard focus was separately checked. The Instagram clip remains an external link. No project-wide reuse license is assigned by this update.

## Revision 38 follow-up

- Device artwork now has its own bounded frame. The 44 px expand control is positioned against that frame and retains the dialog, accessible name, keyboard focus and focus return. Verified in Chromium with the TAHINI dialog. [Device screenshot](device-frame-38.png).
- At 320 and 390 px portrait widths, the arrangement remains horizontally scrollable. At 844 × 390 landscape it fits in the visible studio width (777 px), so a small dismissible tip appears only while the studio is visible in portrait. Dismissal lasts the session. It does not lock orientation or prevent playback. [Portrait screenshot](rotate-tip-38.png).
- The mobile menu's old direction.css values used brown-tinted text, background and border colors. Final computed open-state values are neutral: menu text `rgb(255,255,255)`, nav background `rgb(20,20,20)`, links `rgb(238,238,238)`, border `rgb(75,75,75)`. Hover/focus use neutral gray and `#e50914`. [Menu screenshot](mobile-menu-38.png).
- The ticker now uses two equal measured cycles, including the joining gap. It fills wide viewports, measures again after font load or resize, and preserves progress when resized. Hover no longer pauses it. Intersection pausing, visual motion toggle and reduced motion remain. Copy is ordered: 27 FREE PLUGINS → PUBLIC SOURCE → MAKE YOUR SOUND → SKAZI.
- `audio-lifecycle.cjs`, `opening-lifecycle.cjs`, `studio-sequence.cjs`, JS syntax and diff whitespace checks passed. Visual QA used the Chromium-based Codex browser at 320 × 700, 390 × 844, 844 × 390 and default desktop size. Physical device rotation, Safari/Firefox and a frame-by-frame capture of a full ticker loop were not tested.


## Revision 39 — compact studio and Advanced workspace

- The initial workspace keeps transport, five tracks with synchronized level controls and a compact live master spectrum visible. Detailed Pattern, Mixer and Sound panels are in a closed-by-default **Advanced** disclosure. Only one panel is shown at a time. At the checked desktop size, the initial studio is 685px high versus 1203px with Pattern open (43% shorter). This compares the two new states, not the previous release.
- Clicking a clip opens Pattern for its track. Beat markers and a side inspector make pitch, velocity and length easier to read; the inspector stacks below the internally scrolling pattern on phones. Acid accent/slide, Clear and Reset remain available. Genuine per-track Redo accompanies Undo, with scoped Ctrl/Cmd+Z, Shift+Ctrl/Cmd+Z and Ctrl+Y shortcuts; typing and slider keys are not intercepted.
- The Advanced open/closed state and selected panel are remembered for the visit, including reload while closed. Focus returns to the disclosure when a focused advanced control is collapsed. Hidden controls are absent from the rendered interface/tab order. The Edited indicator reflects musical changes, and compact/mixer levels address the same gain and solo routing.
- Closing Advanced does not reset notes, controls, levels or playback. **29 browser workflow assertions passed**, including actual playback, pause-position preservation, undo/redo branching, mixer synchronization and UI-state restoration. Two actual WAV exports captured the same musical snapshot; output lengths matched with a maximum difference of one 16-bit PCM unit between independent Web Audio renders. The harness allows two units to account for render quantization. [Raw workflow results](qa/compact-workflow-39.json).
- **28 axe-core 4.14 cases, zero reported violations:** compact, Mixer, Pattern, Sound, plugin dialog, installation/Windows notice and opening at 1440/768/390/320px. This rerun includes the new disclosure and larger inline-slider hit targets. [Raw accessibility results](qa/axe-39.json).
- No document overflow at 320, 390, 768 or 1440px. The mobile transport has separate 44px playback, save and build controls with no BPM/export overlap. Timeline controls remain visible while scrolling; the landscape arrangement fits at 844×390 (777px container/content). Small-screen spectrum labels use the two readable endpoints. [Responsive measurements](qa/compact-responsive-39.json).
- Both root and `/demo/` routes load the updated assets and plugin images. No captured warnings/errors in the final root preview. Three existing regression suites, JavaScript syntax and HTML ID/div checks passed. [Compact studio](compact-studio-39.png), [Advanced Pattern](advanced-pattern-39.png), [Mobile](compact-mobile-39.png).

The change preserves the existing browser synthesis and native-audio request in PR 8. Original plugin samples, full draft recovery across reload, and additional mixer routing are later work rather than claims made by this update. The Chromium/physical-device/screen-reader/browser-zoom limits above still apply; these automated results are not WCAG certification.


## Revision 40 — spacing and collision sweep

The Mixer selection stripe previously touched the tab strip because both panels shared the same edge. Advanced tabs now have separated 44px buttons; the dock has an inset gutter, and mixer channels are individual bordered cards with 10px gaps. The first mixer card starts 29px below the tabs on desktop and 25px on phones. [Desktop proof](mixer-spacing-40.png) · [320px proof](mixer-mobile-spacing-40.png).

Track rows now leave at least 6px between their power/solo controls and level sliders. Discrete transport, power/solo, articulation and Pattern editing actions have 8px gaps. The narrowest phones place session utility actions on a separate row to preserve readable presets and 44px controls. Advanced remains closed by default.

- **72 layout cases passed:** compact, paused with Stop visible, help, edited acid Pattern, Mixer and Sound at 320×700, 360×780, 390×844, 650×800, 651×800, 768×1024, 900×900, 901×900, 1024×768, 1280×720, 1440×900 and 844×390.
- The geometry audit checks control/control, text/control and text/text intersections, accounting for intentional internal scrolling and sticky track headers. No intersections above the 1px rounding tolerance and no document overflow were reported. This is a geometric check plus manual visual inspection, not a claim to verify every possible browser/font/hover state. [Raw spacing results](qa/spacing-40.json).
- **28 accessibility cases passed with zero reported violations**, using the existing axe-core 4.14 suite against the new CSS. [Raw accessibility results](qa/axe-40.json). Arrow-key panel navigation was also checked at 320px; focus and selected panel move together.

Reproduce the spacing checks at `/demo/qa/spacing.html` with **Check studio spacing**. Public audio/editing logic is unchanged; the layout harness starts and pauses playback to exercise the conditional Stop button. Testing remains Chromium on Windows rather than a physical-device or cross-browser certification.


## Revision 41 — shared transport and plugin-inspired identity

- A single fixed playback region now holds full-width Play, equal Pause/Stop halves while playing, and equal Resume/Stop halves when paused. Stop returns to full-width Play. The CSS grid interpolates over 260ms; colors and the playback symbol change softly. The surrounding clock, tempo and preset positions remain stable. Desktop region: 176×46px, with two 87×44px targets when split. Mobile region: 96×46px, with two 47×44px targets.
- Hidden Stop remains inert, disabled, `aria-hidden` and outside the tab order during its visual fade-out. Stopping from its keyboard focus returns focus to Play. Existing audio clock and asynchronous-start safeguards remain intact.
- The original SKAZI artwork replaces the small asterisk in the studio title, in a dark badge inspired by the plugin headers. The existing palette, channel layout and Advanced workspace remain. A restrained light sweep appears on the badge only during visible playback, stops offscreen/paused/stopped, and follows the site's visual-motion control. Reduced-motion rules remove these animations/transitions; native reduced-motion preference switching was not emulated in this run.
- **90 transport assertions passed** across 320×700, 390×844, 768×1024, 1280×720 and 1440×900. Actual animation frames verify interpolated opening/closing, equal final halves, stable neighboring controls, no segment overlap, focus, inactive Stop semantics and logo visibility/motion behavior. The QA fixture explicitly scrolls both its outer frame and inner studio into view for IntersectionObserver checks. [Transport results](qa/transport-41.json), reproducible at `/demo/qa/transport.html`.
- **72 layout cases passed** with no reported collisions or document overflow. **28 axe-core cases reported zero violations.** **29 editing/audio/export workflow assertions passed**, including matching export snapshots and equivalent independent WAV renders. [Spacing](qa/spacing-41.json) · [Accessibility](qa/axe-41.json) · [Workflow](qa/compact-workflow-41.json).
- All three Node regression suites passed, including extended transport accessibility-state assertions. Root and `/demo/` load the correct assets and logo. Desktop and mobile screenshots were visually inspected; no captured warnings/errors in the final demo preview.

[Full-width Play](studio-ready-41.png) · [Split playback](studio-playing-41.png) · [Mobile](studio-mobile-41.png).

[Hebrew product evolution plan](DAW-EVOLUTION.md) describes the next stages: durable session recovery, project files and session-wide history; independent bar editing/Piano Roll; original plugin audio and real mixer routing; accessibility and cross-browser usability work. Those future capabilities are explicitly separated from what revision 41 implements. The earlier Chromium/physical-device/native-screen-reader limits still apply.


## Revision 42 — original native plugin voices

Kick, Bass and Acid now use 128 recordings rendered from the actual KICKASS, SUBICH and SKACID Windows VST3 binaries in the official v1.15 release (source commit `58dced012df87ad3d977a49cc14685d5a01c1db0`). The installer was extracted as a ZIP payload without executing it or installing plugins system-wide. Its computed SHA256 matches the digest supplied by GitHub's release API. Binary/asset hashes, all native parameter values and per-sample offsets are recorded in [the manifest](../audio/native/manifest.json).

- **128 native renders:** three Kick velocities; Bass MIDI 24–96 every three semitones at three velocities; Acid at the same pitches with native normal/accent recordings. All renders are finite and non-silent. Three stereo 48kHz/24-bit FLAC sprites total **1,974,441 bytes**. Round-trip decoding differs by at most one 24-bit quantization step. [Render report](../audio/native/render-report.json).
- **Shared playback/export:** the same native-bank selector, velocity crossfades and note index are used live and in OfflineAudioContext. First Play/export loads the bank; concurrent loads share a promise, failed loads can be retried, and Kick/Bass/Acid never silently fall back to the old synthesized voices. The old synthetic implementations for these three channels were removed.
- **Processing boundaries:** native VST3s run during the offline asset-rendering step, not inside the browser. Website-created patches are documented and are not claimed as factory presets or artist-approved settings. Browser processing handles nearby-note repitching, gate, slides, tone/drive/delay/mix; Space and percussion remain browser synthesis. TAHINI and SALAT are not yet native processors in this website. This is stated in the studio help and review guide. External concept-preview buttons remain concept previews.
- **Master correction:** an 8Hz high-pass after nonlinear processing removes DC that appeared in the dense maximum-control render. Final output headroom is conservative. Eight actual offline renders cover the three profiles, maximum controls, dense maximum edits, explicit pitch/velocity/length/articulation edits full mute and alternating full-range pitches. All finite, no sample clipping; full mute is digital silence. Tested default peaks are about −3.59/−3.25/−6.22dBFS, with the dense maximum case about −1.32dBFS. [Raw measurements](qa/audio-render-42.json). These are sample peaks, not a true-peak/LUFS certification.
- A real **stereo 44.1kHz/16-bit WAV export** was downloaded and inspected: 8.261 seconds, four bars plus the effects tail. [Listen to the native-voice sketch](studio-native-preview.wav).
- The workflow export-equivalence check now bounds both peak error (four 16-bit PCM units) and RMS error (one unit) between independent Web Audio effect graphs. Equal musical snapshots and equal output lengths are still required; the precise comparison is reported rather than claiming bit-identical browser DSP.

[Reproduction, pinned dependencies and musical limits](../tools/native-audio/README.md). The renderer uses the original native binaries; it does not recreate their DSP in Python. No installer, plugin binary or Python runtime is committed. Physical devices, Safari/Firefox and native screen readers remain outside this run's verification scope.

Revision 42 regression results: **90 transport assertions, 72 layout cases, 29 workflow assertions, 28 axe-core cases with zero violations, and four Node suites passed**. The full-pitch stress case checks finite output, clipping and DC; its high-frequency adjacent-sample slope is reported rather than judged against the bass-pattern slope limit. [Studio screenshot](studio-native-42.png).


## Revision 43 - PR #8 content sync, Watch and Studio

**Date:** 17 December 2026. Branch `codex/website-gallery-refresh`. Not merged to `main`.

### Content
- 27 plugin records with real `version`, `updated`, `isNew` and `whatsNew` values, 12 changelog entries from 7 Nov to 16 Dec 2026, and a static v1.37 release fallback (Windows 166,584,055 bytes / Mac 326,540,916 bytes).
- Update bar, What's New page, three-up home teaser, Watch section (promo + six how-tos, no autoplay), TWISTER card without a form or worker, Specs/FAQ and live download metadata with a static fallback.
- `python scripts/site/validate_site.py` passes: unique plugins, 480/960 images, previews, changelog links, banned legacy strings, canonical/OG/JSON-LD, sitemap/robots/404, internal links, noindex pages and rendered blocks.
- `python scripts/site/render_site.py --check` passes after rendering the catalog and What's New page.

### UI, accessibility and performance
- Browser QA: home at 320/390/768/1024/1440 px and What's New at 390/1440 px, axe WCAG A/AA through 2.2 = **0 serious or critical violations**, no console errors, no document overflow, no broken images. Screenshots are `pr8-site-<width>.png`, `pr8-whats-new-<width>.png` and `pr8-studio.png`.
- Lighthouse (gzip static server): mobile **87** performance, desktop **73**; Accessibility **100**, Best Practices **100** and SEO **100** on both. DevTools-throttled runs varied (LCP 2.7-3.3 s), so only the Lantern scores are cited. The >=95 performance target is **not met in this local harness**. This is recorded as a limit, not a pass: the local server is not the GitHub Pages CDN, and the page still ships one combined 156 KB CSS file. No score was fabricated.
- The combined stylesheet and self-hosted fonts remove Google Fonts; unused `site-experience.*`, `film-gallery.*` and two MP3 files were deleted. The hero uses a pre-grayscaled 640/1280 WebP, the colour reveal loads only on pointer intent, and studio CSS is deferred.
- Local browser checks use Playwright Chromium and `scripts/site/qa/run.mjs`; CI is defined in `.github/workflows/site-quality.yml`.

### Studio
- `studio-state.js` defines `skazi-studio/v1`, four phrase bars, legacy 16-step migration, limits, project serialization and per-session 50-entry history.
- Save project, Open project with validation and replace confirmation, local draft with explicit Restore/Dismiss/Discard, central Undo/Redo with labels and shortcuts, and per-bar editing with bar tabs, duplicate/clear/reset.
- `node docs/demo/tests/studio-state.cjs` passes schema, migration, limits, project round-trip, corrupt input, history and bar isolation. `studio-sequence.cjs`, `audio-lifecycle.cjs`, `native-voices.cjs` and `opening-lifecycle.cjs` still pass.
- No audio engine or transport logic was changed. The default four-bar render is asserted equal to the legacy flat default in the state test.

### Limits
- Headless Chromium only. No physical phone, Safari/Firefox, live screen reader, zoom/text-resize or installer execution was tested.
- Lighthouse performance is below the aspirational target as stated above. The accessibility and SEO scores are measured, not certified.
- The `/review/` and `/demo/qa/` pages carry `noindex`; this is not an access-control boundary.


## Revision 44 - full manual and automated QA (17 December 2026)

This pass re-ran the site after the PR #8 content refresh and fixed the UI defects it found. No merge to `main`; no DSP or transport change.

### Automated evidence
- **462 Playwright checks passed** (`node scripts/site/qa/full.mjs`): all 27 dialogs and focus returns; all filters, New, search, clear, show-all and empty states; all internal links, posters, videos and WAV/project downloads; five viewports; 640/720 px reflow; reduced motion; mobile menu and sticky download behaviour; project save/open/error; draft restore without autoplay; studio transport, sessions, four-bar isolation, note edits, duplicate/reset/clear, solo/mute, levels, tempo, undo/redo and WAV header checks.
- **axe-core: 0 violations of any impact** in the audited pages and states (home at five widths plus What's New at two widths). No console errors, page errors, broken images or document overflow. Structure checks found no duplicate IDs, skipped heading levels, stray ARIA references or positive tabindex values.
- `validate_site.py`, `render_site.py --check` and all five Node suites still pass. `studio-state.cjs` asserts that the four-bar default renders identically to the legacy flat default.
- Lighthouse (gzip static server) gives **Accessibility 100, Best Practices 100, SEO 100** on mobile and desktop. The performance category is **87 mobile / 72 desktop** because Lantern simulates a 3.99 s LCP. The same trace reports **observed LCP 325 ms mobile / 336 ms desktop** and observed TBT 0 ms mobile / 139 ms desktop. The simulation is documented; a 95 score is not claimed.

### UI defects fixed in this pass
- Header identity and bundle CTA are always visible; the mobile header keeps a short Download action. The mobile menu is a two-column 44 px grid instead of wrapping words.
- Hero no longer overlaps the eyebrow at 768-950 px heights; anchor scrolling clears the sticky header; the mobile update bar is one line.
- Pattern editing had been squeezed into the 280 px inspector column; it now uses the full-width grid with a 280 px inspector. Step targets are 57 px desktop / 28 px mobile.
- Dialog `aria-labelledby` now resolves while closed; project status is visible; the mobile download bar is hidden behind modal dialogs; What's New has a mobile back link and current-page underline; FAQ rows show +/- affordances.

### Still not covered
- Physical phones/tablets, Safari/Firefox, live screen-reader sessions, OS text-scaling/zoom and installer execution.
- Screenshots are captured from headless Chromium at 320, 390, 768, 1024 and 1440 px; visual inspection was done on those captures, not on hardware.


## Revision 45 - cross-browser, touch, accessibility tree and installer pass (19 December 2026)

- **Cross-browser Playwright:** Chromium 462 checks, Firefox 462 checks, WebKit 454 checks (Windows WebKit lacks OfflineAudioContext; the fallback message is asserted instead of a WAV download). Baseline QA passes on all three engines. axe remains at zero violations of any impact.
- **Touch emulation:** 28 checks passed on Pixel 7/Chromium and iPhone 13/WebKit emulation: tap dialog open/close, New filter, mobile menu grid, phrase-bar selection, note edit/Undo, minimum step target, axe and console checks.
- **Accessibility tree:** 16 checks passed and three snapshots are stored (`a11y-tree-home.txt`, `a11y-tree-dialog.txt`, `a11y-tree-studio.txt`). Dialog name is now set through `aria-label` (no duplicate visible label text). A live Narrator/NVDA/VoiceOver session was not possible in this headless, audio-less session.
- **Windows installer:** hash matched the GitHub release digest; appended payload CRC passed with 27 VST3 + 27 Apps; `/silent` installed 27 VST3s, 27 apps, shortcuts and uninstall registry entry; `/uninstall /silent` removed all of them. Details in [INSTALLER-QA.md](INSTALLER-QA.md).
- **macOS installer:** hash matched; xar inspection shows 27 VST3, 27 AU and 27 app bundles. It was not executed: this host is Windows.
- **Performance experiment:** critical-CSS extraction was trialled but not adopted. It lowered observed LCP to 201 ms while the simulated Lantern score stayed in the same range (85) because the simulation still models a 3.9 s LCP. The observed 325 ms LCP is retained as the performance evidence.
- Remaining external checks: physical iOS/Android devices, real Safari/macOS, a live speech screen reader, a UAC-elevated installer run, and loading the installed VST3/AU bundles inside a DAW.


## Revision 46 - header redesign, ribbon removal and 27-plugin DAW rack (19 December 2026)

- Top bar redesigned as a modern translucent sticky bar with pill navigation and a red pill CTA. The header logo was removed, so the SKAZI logo appears only in the hero; the What's New and 404 headers follow the same pattern.
- The animated red ticker ribbon was removed from the home page and its JavaScript removed. The What's New bar above the header is now solid site red (`--red`), 36-38 px high, with a smaller dismiss target.
- SKAZI Studio restyled to the site's black/red palette. Added a **Plugins** tab and a `27 plugins` button in the studio header, opening a filterable rack of all 27 plugins (thumbnails, category, preset count, New badges); any rack card opens the plugin dialog. The rack states which five tracks are browser-rendered so the sketch is not misrepresented as 27 audio engines.
- Verification: Chromium **468 checks**, Firefox **468**, WebKit **460** (Windows WebKit lacks OfflineAudioContext; fallback asserted), touch **28**, accessibility tree **18** with a new rack snapshot, axe **0** violations of any impact. `validate_site.py` and `render_site.py --check` pass. CI remains green (Chromium full, Firefox baseline, WebKit touch).
- Evidence: `full-studio-rack-1440.png`, `visual-*/`, `a11y-tree-rack.txt`.


## Revision 47 - AI-slop audit and design coherence pass (19 December 2026)

- Removed inconsistent numbered section eyebrows (duplicate 05/out-of-order 06-07) and replaced them with concrete labels: Browser Studio, Featured Plugins, The Collection, Watch, The Story, What's New, Download.
- Rewrote generic section headlines to concrete product language (Try it in your browser, Start with these three, All 27 plugins, Watch them in action, The artist behind it, Latest updates, Get the bundle). Standardized section headline scale to 46-72 px (Download 56-96 px, Story 46-72 px).
- Unified plugin-name typography (no split red gradient/accents), gave catalog cards consistent borders/radius, switched the catalog to a responsive 4-column grid at desktop with a default of 8 visible cards (mobile 6), and replaced the light cream featured band with a dark surface matching the rest of the site.
- Added a footer navigation row, and rebuilt the phone hero order so the logo, headline and download actions come before the portrait (at 390 px the actions start at 541 px instead of 913 px). Hero portrait is now a contained 300 px banner on phones.
- Verification: Chromium **473**, Firefox **473**, WebKit **465**, touch **28**, accessibility tree **18**, axe **0** violations; validators and render check pass. Layout metrics were checked at 320/390/768/1024/1440; screenshots are stored for human review.


## Revision 48 - DAW audition, Undo/Redo, red unification and removals (19 December 2026)

- Removed the entire `Explore more sound sketches` accordion and the dynamic `HEAR THE DIFFERENCE` compare widget (including its JS; `stopCompare` is now a no-op). Removed the hero `Enter the sound lab` link.
- **Every plugin is playable in the studio:** each of the 27 rack cards has a Play button; the plugin rack has an Audition bar with a 27-plugin selector, Play note button and one-octave on-screen keyboard (C4-C5, 13 keys, keyboard mapping A/W/S/E/D/F/T/G/Y/H/U/J/K). Each plugin has a Web Audio sketch voice profile (`plugin-voices.js`) with kick, bass, acid, lead, pluck, pad, space, robot, bell and fx families. The UI explicitly calls these browser sketch voices; native VST3/AU audio still comes from the installed bundle. `plugin-voices.cjs` verifies all 27 profiles and no-audio fallback.
- **Undo/Redo fixed:** redesigned as icon + label buttons with 36 px targets, disabled/hover/focus states and a flex title row that no longer overlaps on phones; removed the stale cross-session history capture; verified Undo/Redo after note edits at 320/390/1440.
- **Red color unified:** removed every pink/light-red literal (`#ff8d94`, `#ff3b45`, `#ff2bd6`, `#d61a9e`, `#c7262c`); studio and site accents now use the site red `#e50914` (white text on red badges/buttons). Axe passes with the rack panel open.
- **Filter labels:** collection filter buttons, clear button and result count are forced to one line; regression checks click All/Instruments/Movement/New on mobile.
- Verification: Chromium **484**, Firefox **484**, WebKit **476**, touch **28**, accessibility tree **18**, `plugin-voices.cjs` passes, axe **0** violations, validators and render check pass. CI mirrors Chromium/Firefox/touch/accessibility checks.


## Revision 49 - track instrument selection, Updated badge removal and red cleanup (19 December 2026)

- **Choose plugins for the DAW:** the Sound panel now has a visible `Track instrument` selector for the selected track plus per-device selectors; each lists all 27 plugins. The plugin rack has a `Use on track` button that assigns the selected audition plugin to the currently selected track. Assignments update the arranger label, timeline clips, mixer channel, device image/name and transport voice. They persist in drafts, project files and undo/redo.
- **Playback/export integration:** when a track is assigned a non-default plugin, live scheduling and offline WAV export route that track through the plugin's browser voice (`SkaziPluginVoices.playOn`); the default KICKASS/SUBICH/SKACID/TAHINI/SALAT slots keep the existing native/browser engines. Browser voices are website sketches, not native DSP.
- **Removed `Updated` labels:** catalog cards no longer render an Updated badge and plugin dialogs no longer render an Updated flag; version and New remain.
- **Red cleanup:** all pink/light-red literals remain removed; studio/site accents resolve to `#e50914`. Filter labels remain single-line.
- Verification: Chromium/Firefox **520** checks, WebKit **512**, touch **28**, accessibility tree **18**, `plugin-voices.cjs`, `studio-state.cjs` (including trackPlugins defaults/clamping/round-trip), axe 0 on home, Sound and Plugins tabs, validators and render check pass.


## Revision 50 - hero motion, download popup, back-to-top and quick plugin switch (19 December 2026)

- **Vivid hero:** added a `hero-ambient` layer (red and deep glow orbs, moving grid, orbit ring, pointer spotlight), pointer-driven tilt on the artist art for fine pointers, and a staggered hero entrance. Animations pause with the site motion toggle and stop under `prefers-reduced-motion`; phone layouts keep a lighter glow and no tilt.
- **Download popup:** the hero CTA and header CTA open one shared `#download-dialog` with Windows and Mac installer cards, the visitor's OS highlighted as "For this device", live release metadata (same API/fallback as `#download-meta`), close button, Escape and backdrop dismissal, focus return to the trigger, hidden mobile download bar and back-to-top while open, and a body scroll lock. The duplicate Download link was removed from the top navigation on the home and What's New pages (four links remain; the CTA opens the popup).
- **Back-to-top:** a 44 px `#back-to-top` pill appears after 560 px (or 75% of the viewport), smooth-scrolls to the top (instant under reduced motion) and moves focus to the hero heading; it is hidden while the download dialog is open.
- **Quick plugin switch:** every arranger track row has a `track-quick-plugin` selector listing all 27 plugins; switching updates the arranger label, mixer, device card, clips and playback voice, and is covered by session undo/redo. The `Use on ... track` button label follows the selected track.
- **Accessibility and harness fixes:** removed the 0.12 s color/background transition on restore-banner buttons so the Restore button contrast is stable from the first frame (WebKit axe had sampled it mid-transition); the full QA run now waits for the deferred `studio.css` to apply before axe, retries transient screenshot write failures on Windows, and checks the four-link mobile navigation as a 2x2 grid.
- Verification (local): Chromium **541** checks, Firefox **541**, WebKit **533**, touch **28** (Pixel 7 Chromium + iPhone 13 WebKit emulation), accessibility tree **18**; axe reports **0 serious/critical/moderate violations**; `validate_site.py`, `render_site.py --check`, `studio-state.cjs`, `plugin-voices.cjs`, `studio-sequence.cjs`, `audio-lifecycle.cjs`, `native-voices.cjs` and `opening-lifecycle.cjs` pass. Screenshots at 320/390/768/1024/1440 px and the What's New page were refreshed in `docs/review/`. The external-validation limits above still apply (headless engines only; no physical devices or live screen reader).


## Revision 51 - static red hero glow (19 December 2026)

- Removed the keyframe animations on the red hero layers (`heroFloatA` on `.hero-glow-red`, `heroFloatB` on `.hero-glow-deep`, `heroOrbitSpin` on `.hero-orbit`): the red glows and orbit ring now stay static. The neutral grid drift and pointer spotlight/tilt remain, and pause under the motion toggle and `prefers-reduced-motion`.
- Verification (local): validators and render check pass; Chromium full QA **541** checks with axe 0; hero screenshots refreshed in `docs/review/`.


## Revision 52 - neutral hover states (19 December 2026)

- Removed the red hover accents across the site and studio: links, social icons, catalog cards, plugin name glow, tool open buttons, chips, filters, dialog nav, download cards, back-to-top, plugin rack, audition/assign buttons, history buttons and quick plugin selectors now hover to neutral white/gray. Keyboard `:focus-visible` rings and persistent selected/pressed red states are unchanged.
- Verification (local): validators and render check pass; Chromium full QA **541** checks with axe 0.


## Revision 53 - static hero except colour reveal (19 December 2026)

- Removed every hero animation except the grayscale-to-color pointer reveal: static grid/glow/orbit backgrounds (no `heroGridMove`), no pointer spotlight (`.hero-spot` removed), no artist tilt or scroll drift, and no staggered hero entrance animations. The `.hero-color-reveal` grayscale-to-color light still follows the pointer on fine-pointer devices.
- QA updated: the old spotlight check now asserts the spotlight is absent, hero ambient layers are static, the colour reveal layer exists and follows the pointer.
- Verification (local): Chromium **544** checks, Firefox **544**, WebKit **536**, axe 0, validators and render check pass.


## Revision 54 - plugin pages, download transparency, MIDI export and performance (20 December 2026)

- **Static plugin pages:** generated `docs/plugins/<slug>/` for all 27 plugins plus a `/plugins/` hub, each with canonical URL, meta description, Open Graph/Twitter tags, `SoftwareApplication` + `BreadcrumbList` JSON-LD, a concept-preview button, related/prev-next links and a mobile menu. The plugin dialog links to the full page, What's New chips deep-link to the pages, and the home catalogue links to the hub. `sitemap.xml` lists home, What's New, the hub and all 27 plugin pages.
- **Download transparency:** live GitHub release data now also runs on `.github.io` hosts (and `?live`), shows combined installer download counts in the download section and popup, and renders SHA-256 checksums from the release digest with a fallback snapshot in `releases.json`. The popup lists short OS requirements and links to the installation guide.
- **MIDI export:** new `docs/demo/studio-midi.js` (`SkaziMidi.encode`) writes Standard MIDI File format 1 at 480 PPQ: tempo/time signature, one track per active layer with channel mapping, note edits/lengths/velocities, bar expansion and solo/mute handling. Added the `#export-midi` button with a session-length title and `docs/demo/tests/studio-midi.cjs` (now in CI).
- **Performance:** converted 10 large raster assets (hero logo, studio logo, promo poster, TWISTER, story portraits, six how-to posters) to WebP, saving about 600 KB. Fresh Lighthouse 12.8.2: mobile **88** (LCP 3.7 s simulated, TBT 130 ms, CLS 0) and desktop **99** (LCP 0.8 s, TBT 0 ms); Accessibility/Best Practices/SEO **100** on both; `modern-image-formats` and `uses-optimized-images` now pass; mobile total weight 1,002 KiB (was 1,205 KiB). Warm local observed LCP is about 0.1 s. The simulated 95+ target was not pursued further.
- **QA robustness:** back-to-top and plugin deep-link checks use `waitForFunction` instead of fixed waits (fixes a Firefox/WebKit flake), and the focus-trap check scans 40 tabs for escapes to background controls.
- Verification (local): Chromium **629** checks, Firefox **629**, WebKit **621**, touch **28**, accessibility tree **18**, `run.mjs` pass, axe 0 violations; `validate_site.py`, `render_site.py --check` and all seven Node suites pass.


## Revision 55 - manual QA checklist for external checks (20 December 2026)

- Added `docs/review/MANUAL-QA.md`: an actionable checklist for the checks that cannot run on the headless Windows host — real macOS Safari and iOS Safari, physical Android/iOS devices, NVDA/VoiceOver passes, macOS `.pkg` install/uninstall and DAW loading, trust UI on a live network, and the optional 95+ simulated Performance follow-up. References the existing automated evidence and installer log.


## Revision 56 - liquid glass news cards, red date fix and clean hero background (20 December 2026)

- Removed the remaining red hero effects: `.hero-glow-red`, `.hero-glow-deep`, `.hero-orbit` and their CSS are gone; the hero ambient layer keeps only the neutral grid.
- Homepage What's New teaser dates (`16 Dec 2026 · v1.3`) no longer use the pink `#c07f86`; they now use the bright UI red `#ff4650` (already used in the UI; chosen over `#e50914` to keep WCAG AA contrast on the glass surface).
- Added an iOS-style liquid glass treatment to `.news-teaser-item` cards: translucent gradient, `backdrop-filter: blur(24px) saturate(165%)`, rounded 22px corners, specular top highlight and inner rim, with soft ambient light blobs behind the grid (kept inside the grid to avoid overflow).
- QA updated: the hero check now asserts no glow/orbit/spotlight and neutral grid only, the reduced-motion check targets the grid, plus new checks for `.news-teaser-item` glass blur and date color.
- Verification (local): Chromium **633** checks, Firefox **633**, WebKit **625**, touch **28**, accessibility tree **18**, axe 0; validators and render check pass.


## Revision 57 - Liquid Glass across the site UI (20 December 2026)

- Extended the iOS-style liquid glass treatment from the news cards to the whole UI using shared tokens (`--glass-bg`, `--glass-border`, `--glass-blur`, `--glass-shadow`) in `site.css` and `studio.css`.
- Site: glass header and nav pill (plus mobile menu panel), glass outline buttons and red CTA sheen, catalog cards, featured cards, watch/how-to frames, TWISTER strip, setup panel, DAW choice buttons, installer notes, Specs/FAQ, download cards, plugin dialog and download popup with blurred backdrop, update bar, mobile download bar, back-to-top, footer pills, chips/tags, plugin hub cards, plugin page image/what's-new/related/pager and What's New timeline cards.
- Studio: glass workstation shell, title/transport strips, keys panel, mixer channels, plugin rack cards, restore banner and history/help/plugins toggles.
- Kept `backdrop-filter` on large surfaces and overlays (header, nav, dialogs, panels, news cards) and used gradient/border/sheen on the 27 catalog cards and repeated small controls to limit compositing cost.
- QA: Chromium **633** checks, Firefox **633**, WebKit **625**, touch **28**, accessibility tree **18**, axe 0; Lighthouse mobile **87** (LCP 3.8 s simulated, TBT 170 ms, CLS 0.001) and desktop **99** (LCP 1.0 s, TBT 0 ms), Accessibility/Best Practices/SEO **100** on both. Added screenshot retry to `run.mjs` for the transient Windows file-open error.


## Revision 58 - light theme, theme selector, accessibility controls and hero polish (21 December 2026)

- **Theme system:** added `docs/demo/ui-chrome.js` with an Auto/Light/Dark preference stored in `localStorage` (`skazi-theme`). The Auto default follows `prefers-color-scheme` and reacts to OS changes; an early inline head script applies the resolved theme before first paint and `meta[name="theme-color"]` is updated. The header control is an icon-only cycle button, and the accessibility dialog exposes an explicit three-option selector. Dark stays the default brand look when the OS prefers dark; the new light theme uses white/off-white glass tokens with dark ink text and red accents.
- **Accessibility button:** an icon-only header button opens a shared glass dialog with theme selection, high contrast (solid surfaces, stronger borders, thicker focus rings, no glass blur), reduce motion (disables animations/transitions), text size A / A+ / A++ (`zoom` with mobile overflow clip), reset to defaults and a skip link. Settings persist in `localStorage` (`skazi-a11y-v1`), changes are announced through a live region, and closing returns focus to the button.
- **Hero logo and portrait:** trimmed the logo artwork to its visible bounds and produced a high-resolution 2x light-theme variant with the red accent (no gold), slightly larger in light mode. Removed the glass plaque so the logo sits directly on the page without background or frame. Removed the background from the SKAZI hero portrait and story portrait (`rembg` cutouts in color and grayscale); the light theme shows the colorful hero and story portraits, while dark keeps the grayscale portrait with pointer color reveal.
- **Light-theme interaction polish:** dark visible focus rings, readable hover states for navigation, filters, search, catalog cards and open icon, chips, dialogs, plugin pages, footer links, back-to-top and social links; story card overlay, light social buttons, dialog headings/pills, checksum box and download format row were corrected after visual and axe checks.
- **QA:** added theme-cycle, persistence, OS auto-switch, light-theme first paint, icon-only header controls, bare logo, light hover/focus and accessibility-panel persistence tests; QA contexts pin dark emulation for the brand baseline and run dedicated light-theme axe passes. Chromium **677** checks, Firefox **677**, WebKit **669**, touch **28**, accessibility tree **18**, axe 0 in both themes; validators, render check and all seven Node suites pass. The light theme preloads the color artist artwork with a media-aware preload hint and runs the shared chrome script first in defer order.


## Revision 59 - Studio Liquid Glass 2.0, restore banner, full catalogue and cleaner hero cutout (21 December 2026)

- **Hero portrait:** re-cut the SKAZI portrait with `u2net_human_seg` for cleaner hair edges, cropped below the hips with a baked alpha fade, and updated the color/gray 640/1280 assets and HTML dimensions. Both themes now share identical image geometry; the portrait fades out above the hero-foot line in dark and light and the stray background artefact at the bottom is gone.
- **Studio redesign:** added theme-aware studio tokens (`--st-*`) so Studio follows dark and light themes with Liquid Glass surfaces. New branded title lockup (red S monogram tile + SKAZI/STUDIO wordmark), glass transport and preset pill, compact two-row track heads with the quick plugin selector inside the row, tinted track clips, glass Pattern/Mixer/Sound/Plugins panels, plugin rack cards, audition keys, ruler labels, help panel, advanced bottom bar and restore banner. Studio axe passes in both themes with the advanced workspace open.
- **Restore banner:** replaced the gold notice with a glass card: history icon, "Restore your last session?" title, meta line with saved time, tempo, session name and bar count (`#restore-detail`), and pill actions Restore session / Dismiss / Discard.
- **Home catalogue:** removed the "START WITH THESE THREE" featured section and the show-more toggle. The collection now follows Studio directly and renders all 27 plugins by default (and without JavaScript).
- **QA:** added checks for the redesigned restore banner and details, light-theme studio title/track-head fit, transparent cutout corners and faded bottom edge, and catalogue ordering/all-27 default. Chromium **685** checks, Firefox **685**, WebKit **677**, touch **28**, accessibility tree **18**, axe 0 in both themes; validators, render check and all seven Node suites pass.


## Revision 60 - demo-only studio, removed bottom download section, clean hero cutout and minimal header (21 December 2026)

- **Hero cutout:** tightened the SKAZI cutout silhouette (3px erosion) and replaced edge pixels with extended interior colors (edge decontamination) so the dark background halo on the left of the hair is gone; regenerated 640/1280 color and gray WebP files and cache-busted them (`?v=2`). Right/left edges now render cleanly on the light backdrop.
- **Download only at the top:** removed the entire bottom `#download` section (GET THE BUNDLE, formats, getting-started, installer notes, specs/FAQ). The hero/header CTAs continue to open the download popup; the popup keeps release metadata, OS detection, counts, SHA-256 checksums and the All releases link. Plugin pages, the hub, What's New and generated CTAs now navigate to `?download=1&intro=0`, and the home page opens the popup automatically for that parameter. Plugin dialog "Included in the free bundle" opens the popup too.
- **Demo-only SKAZI Studio:** removed the Restore Session UI, Save/Open project, Discard draft, WAV/MIDI export, hidden Build the drop control and the legacy draft storage. The legacy draft key is cleared on load and edits stay in memory; the studio is now a browser demo for auditioning and editing all 27 plugins, with helpful copy updated accordingly.
- **Minimal Studio top:** single-line wordmark (red dot + SKAZI Studio), ghost icon-only Undo/Redo (labels hidden on mobile), ghost Plugins/Help controls, compact transport with a clean Play pill, BAR/STEP readout, tempo, key and a restrained segmented preset control, plus a minimal arrangement caption and M/S track toggles. Mobile header fits one row; readout units no longer collapse.
- **Copy and design cleanup:** replaced "Your sound, in motion.", "BUILT TO BE PLAYED…", "01 / THE INVITATION", "Build the drop" status lines and other promotional phrasing with concise technical copy; renamed the accessibility dialog heading; set the same hero logo width in dark and light; styled the back-to-top control as a compact circular button; added `scroll-margin-top` to anchored sections.
- **QA:** Chromium **658** checks, Firefox **658**, WebKit **652**, touch **28**, accessibility tree **18**, axe 0 in both themes; validators, render check and all seven Node suites pass.


## Revision 61 - red plugin accents, footer icons and transport buttons (21 December 2026)

- Restored the brand-red suffix in plugin names (`plugin-name-accent`) across catalog cards, dialogs, plugin pages and the hub, including hover/focus states.
- Rebuilt the YouTube and Spotify footer icons as adaptive outline SVGs using `currentColor`, so they render clearly on both dark and light glass pills instead of solid blobs.
- Fixed light-theme Play/Pause/Stop: removed the dark backing box on `.transport-actions`, gave Play a compact red pill with a red-tinted shadow, turned Pause into a soft red-glass state, and made Stop a compact glass icon button that appears only while playing. No black shadows or grey state overrides remain.
- Added QA assertions for the red accent color, adaptive footer icon fills/strokes and the transparent transport group in light theme. Chromium **662** checks, Firefox **662**, WebKit **656**, touch **28**, accessibility tree **18**, axe 0 in both themes; validators and render check pass.


## Revision 62 - animated What's New ribbon with 30s auto-hide (21 December 2026)

- Rebuilt the top update ribbon as an animated news ticker above the header: a pulsing "WHAT'S NEW" pill, continuously scrolling latest updates from the changelog with a seamless duplicated track, a "What's New →" link and a dismiss button. The ticker pauses on hover/focus-within and stops under `prefers-reduced-motion` and the accessibility reduce-motion setting.
- Removed the persistent localStorage dismissal (and clears the legacy key on load) so the ribbon always returns on new visits. It dismisses manually, and auto-hides within 30 seconds without showing any countdown number (exit transition starts at 29.65s and completes by 30s).
- QA updated: ticker animation name/duration, visible "WHAT'S NEW" pill, no countdown text, manual dismiss without persistence, return after reload and virtual-clock auto-hide within 30 seconds. Chromium **669** checks, Firefox **669**, WebKit **663**, touch **28**, accessibility tree **18**, axe 0 in both themes; validators and render check pass.
