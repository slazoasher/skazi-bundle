# SKAZI Bundle — manual QA checklist (external checks)

These checks need real hardware, real operating systems or a live screen reader and cannot run on the Windows/headless CI host. Run them before an official release or merge.

Preview: https://sergey-bar.github.io/skazi-bundle/?v=qa — also test https://slazoasher.github.io/skazi-bundle/ after deploy.

## 1. Real browsers and devices

| Device / browser | How | What to confirm |
| --- | --- | --- |
| macOS Safari 17+ | Desktop, 1440px and 390px | Hero grayscale-to-color reveal follows the pointer; plugin dialog opens/closes with Esc and keeps focus inside; download popup detects Mac, shows live download count, SHA-256 checksums and the install-guide link; MIDI and WAV exports download; `/plugins/subich/` renders and its Play button plays the concept preview; mobile menu opens below 900px. |
| iOS Safari (physical iPhone) | Portrait + landscape | No horizontal overflow; hero fits above the fold with the download button; download popup highlights the Mac card; back-to-top appears after scrolling and focuses the hero heading; Studio touch targets (44px) and one-octave keys work; audio starts after a tap. |
| Android Chrome (physical phone) | Portrait + landscape | Same as iOS; verify the download popup highlights the Windows card; test with browser data saver if available. |
| Firefox desktop (real) | Desktop | Same smoke pass as Safari; downloads work from `blob:` URLs. |

## 2. Live screen reader pass

- **NVDA + Chrome/Firefox (Windows):** skip link, landmarks (`header`, `main`, `footer`), one `h1`, plugin dialog `aria-label`, focus trap and focus return to the card, download popup `aria-labelledby`, back-to-top focus to `#hero-title`, status announcements in Studio (`#drop-status`, `#audition-status`) and the project save/open messages.
- **VoiceOver (macOS Safari, iOS Safari):** same pass; confirm the hero wordmark and artist image announce correctly and the mobile menu button exposes `aria-expanded`.
- **Keyboard only:** Tab through the home page, open a plugin card and move with ArrowLeft/ArrowRight, open the download popup and close with Esc, run the Studio pattern editor, and export MIDI/WAV without a pointer.

## 3. Installers and DAW loading

- **Windows v1.37:** previously verified on 19 Dec 2026 — SHA-256 matches `f61ad071b8c18a5e5b12a7427ac86cb2293f9e74aed3b022ba3acd1c6bd51ed5`, silent install/uninstall clean. Re-run only if the release changes.
- **macOS v1.37:** verify the `.pkg` installs, 27 VST3 + 27 AU + 27 Apps appear, and `Uninstall SKAZI Bundle` removes them. SHA-256 `baed76d7dfa10079e95c027ade3761fc1da60aaf29aad744a28a81fe5d9d67f0`.
- **DAW load:** open one instrument (KICKASS, SUBICH, SKACID) and one effect (TAHINI, SALAT) in each DAW claimed on the site: Studio One, Bitwig Studio, Reaper, Cubase, Logic Pro, Ableton Live, FL Studio.

## 4. Security and trust UI on a real network

- Confirm the live release block shows download counts from the GitHub API and the same SHA-256 values as the GitHub release page.
- Confirm the install-guide link in the download popup closes the dialog and scrolls to `#install-guide`.
- Confirm no mixed-content or CSP violations in the browser console on `/`, `/whats-new/`, `/plugins/` and `/plugins/subich/`.

## 5. Performance follow-up (optional)

Current simulated Lighthouse 12.8.2: **88 mobile / 99 desktop**; Accessibility, Best Practices and SEO **100**; warm observed LCP about 0.1 s. If a simulated mobile score of 95+ is required, split `demo/site.css` into inline critical hero CSS plus a deferred remainder and re-measure with real network throttling.

## Evidence

- Automated QA summary: `docs/review/QA-HANDOFF.md` (Revision 54), `docs/review/QA-FOLLOWUP.md`, `docs/review/lighthouse-mobile.json`, `docs/review/lighthouse-desktop.json`.
- Installer log: `docs/review/INSTALLER-QA.md`.
