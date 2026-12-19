# Installer, cross-browser and assistive-technology QA — 19 December 2026

Scope: PR #8 branch at `f87bc41` plus the cross-browser test additions. No change to plugin DSP, installer scripts or release assets was made.

## Cross-browser (Playwright engines, Windows)

| Engine | Full QA | Baseline QA | Notes |
| --- | --- | --- | --- |
| Chromium | 462 checks | passed | Reference run |
| Firefox | 462 checks | passed | Video playback started; no desktop/mobile overflow |
| WebKit | 454 checks | passed | Playwright WebKit on Windows has no `OfflineAudioContext`; WAV download is skipped and the visible fallback message is asserted. Playwright WebKit (like Safari) does not include links in the sequential Tab order; the skip-link focus style was verified by direct focus. |

All three engines produced zero axe violations of any impact in the full QA states. The live preview is the Chromium target; Firefox and WebKit were tested locally, not on physical hardware.

## Touch emulation

`node scripts/site/qa/touch.mjs` — **28 passed** (Android Pixel 7 / Chromium and iPhone 13 / WebKit emulation):

- tap opens and closes a plugin dialog; tap filters to New (5 plugins);
- tap opens the mobile menu, navigation is a two-column grid, tapping Plugins closes it;
- tap selects phrase bar 2, edits a note step and Undo restores it; note step targets are at least 24×24 px;
- axe reports zero violations after the edits;
- no console errors or page overflow.

No physical phone or tablet was available.

## Screen-reader / accessibility tree

`node scripts/site/qa/a11y-tree.mjs` — **16 passed**. Snapshots written to `a11y-tree-home.txt`, `a11y-tree-dialog.txt` and `a11y-tree-studio.txt`:

- named banner, main and contentinfo landmarks; named main navigation and brand link;
- named plugin-card buttons and header CTA;
- dialog accessible name is `SKRAZY details`, with named close and preview controls;
- studio exposes Undo/Redo, transport Play, bar/step names and the panel tablist.

A live Narrator/NVDA/VoiceOver session was **not** run: this is a headless session without an audio/desktop assistive-technology stack. The accessibility tree is the same tree a screen reader consumes; it is not a substitute for a live speech test.

## Windows installer v1.37 — installed, verified, uninstalled

Release asset: `SKAZI.Bundle.Setup.exe` (166,584,055 bytes), SHA256 `f61ad071b8c18a5e5b12a7427ac86cb2293f9e74aed3b022ba3acd1c6bd51ed5`, matching the GitHub release digest.

- Appended payload magic `SKZBNDL1`, zip length 160,983,271 bytes, executable stub 5,600,768 bytes. Zip CRC test passed; 135 entries, 27 `VST3/<name>.vst3` bundles and 27 `Apps/<name>.exe`; no absolute or `..` paths. The 27 product names include `SKAZI 303` (TBON 303), `SKAZI REVERB` (Skverb), `S-QUALIZER`, `The FilterFish`, `PITA PUMP` and `SKY Z`.
- No prior SKAZI files, VST3 folder or legacy uninstall keys existed on this machine before the test.
- Ran `/silent`: installed **27 VST3 bundles** to `Common Files\VST3\SKAZI`, **27 standalone apps + Uninstall SKAZI Bundle.exe** to `Program Files\SKAZI`, 27 names in `installed.txt`, 27 Start Menu shortcuts, and the HKLM uninstall entry (`DisplayName: SKAZI Bundle`, `DisplayVersion: 1.0.0`, `Publisher: SKAZI`). No desktop shortcuts were created by the silent default.
- Ran `Uninstall SKAZI Bundle.exe /uninstall /silent`: confirmed `Program Files\SKAZI`, `Common Files\VST3\SKAZI`, the Start Menu folder and the HKLM uninstall key were removed.
- The test shell was not elevated; the installer completed in this environment. A UAC-elevated user experience was not exercised.
- The 27 VST3/apps were not loaded inside a DAW; only files, count, shortcuts and uninstall cleanup were verified.

## macOS installer v1.37 — asset verified, not executed

Release asset: `SKAZI.Bundle.pkg` (326,540,916 bytes), SHA256 `baed76d7dfa10079e95c027ade3761fc1da60aaf29aad744a28a81fe5d9d67f0`, matching the GitHub release digest.

- xar package contains `vst3.pkg`, `au.pkg`, `apps.pkg`, `Resources` and `Distribution`.
- Each component `PackageInfo` declares **27 bundles**: 27 VST3 bundles (`/Library/Audio/Plug-Ins/VST3/SKAZI`), 27 Audio Units (`/Library/Audio/Plug-Ins/Components`) and 27 standalone apps (`/Applications/SKAZI`).
- The package was **not executed or installed**: this host is Windows and has no macOS environment. Gatekeeper, signed/notarized status, macOS installation and DAW scanning were not verified.
