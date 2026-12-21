<div align="center">
  <picture>
    <source media="(prefers-color-scheme: dark)" srcset="docs/img/skazi-hero-logo.webp">
    <source media="(prefers-color-scheme: light)" srcset="docs/img/skazi-hero-logo-light.webp">
    <img src="docs/img/skazi-hero-logo-light.webp" alt="SKAZI" width="320">
  </picture>
</div>

<h1 align="center">SKAZI Bundle</h1>

<p align="center"><strong>27 free instruments, effects and MIDI tools by Asher Swissa.</strong><br>
One installer for Windows. One for Mac.</p>

<p align="center">
  <a href="https://github.com/slazoasher/skazi-bundle/releases/latest/download/SKAZI.Bundle.Setup.exe"><strong>Download for Windows</strong></a>
  &nbsp;·&nbsp;
  <a href="https://github.com/slazoasher/skazi-bundle/releases/latest/download/SKAZI.Bundle.pkg"><strong>Download for Mac</strong></a>
  &nbsp;·&nbsp;
  <a href="https://github.com/slazoasher/skazi-bundle/releases/latest">Release notes</a>
  &nbsp;·&nbsp;
  <a href="https://slazoasher.github.io/skazi-bundle/">Website</a>
  &nbsp;·&nbsp;
  <a href="https://slazoasher.github.io/skazi-bundle/whats-new/">What’s New</a>
</p>

<p align="center">
  <a href="https://slazoasher.github.io/skazi-bundle/">Website</a> · <a href="#install">Install</a> · <a href="#plugin-collection">Plugin collection</a> · <a href="#try-it-in-your-browser">Browser studio</a> · <a href="https://slazoasher.github.io/skazi-bundle/whats-new/">What’s New</a> · <a href="#troubleshooting">Troubleshooting</a>
</p>

## Website

The official site lives at **https://slazoasher.github.io/skazi-bundle/** and is built from the static files in [`docs/`](docs/).

- **Design system** — Liquid Glass surfaces in a black theme and a white theme, shared tokens for spacing, radii, borders and shadows, Barlow Condensed + Manrope self-hosted fonts and a single brand red (`#e50914`).
- **Automatic theme** — the header theme button cycles **Auto / Light / Dark**; Auto follows the operating system and reacts to live changes. The preference is stored in `localStorage` and applied before first paint.
- **Accessibility** — an icon-only header button opens a display and accessibility dialog with theme selection, high contrast, reduce motion, three text sizes and reset. The settings persist and the dialog returns focus to its trigger.
- **27 plugin pages** — every plugin has a dedicated page under [`docs/plugins/`](docs/plugins/) with its artwork, description, concept preview, related plugins, canonical/Open Graph metadata and structured data, plus a searchable plugin hub and `sitemap.xml`.
- **Download popup** — the hero and header download buttons open a single Windows / macOS installer dialog with OS detection, release metadata, live GitHub download counts and SHA-256 checksums. Download links on plugin pages open the same popup.
- **SKAZI Studio demo** — a browser-only demo for hearing and editing all 27 plugins' sounds through five demo tracks, four phrase bars, pattern editing, mixer, sound panel and plugin rack. It does not save drafts, open project files or export audio; the real plugins install from the bundle.
- **What's New & Watch** — a dated release timeline generated from [`docs/demo/changelog.json`](docs/demo/changelog.json) and the project videos on the home page.

## Install

| Platform | Installer | Formats |
| :--- | :--- | :--- |
| Windows 64-bit | [SKAZI.Bundle.Setup.exe](https://github.com/slazoasher/skazi-bundle/releases/latest/download/SKAZI.Bundle.Setup.exe) | VST3 and standalone apps |
| macOS, Intel and Apple silicon | [SKAZI.Bundle.pkg](https://github.com/slazoasher/skazi-bundle/releases/latest/download/SKAZI.Bundle.pkg) | VST3, Audio Units and standalone apps |

1. Download and run the installer for your system. On Windows, select the plugins you want to install.
2. Open your DAW and look for **SKAZI** in the plugin browser. Rescan if the plugins do not appear. Use **AU** in Logic Pro or GarageBand, and **VST3** in a VST3 host.
3. Load an instrument on an instrument or MIDI track, or put an effect on an audio track. Pick a preset and play. For standalone use, look for the included apps in the Windows Start menu or in `/Applications/SKAZI/` on Mac.

> [!NOTE]
> The current installers are distributed without Windows code signing or Apple Developer ID signing, so your system may display a security prompt. Get the installer from the [official GitHub release](https://github.com/slazoasher/skazi-bundle/releases/latest), where you can check the asset name and release notes.

## Plugin collection

Browse all 27 plugins by category. Select a screenshot to enlarge it or a plugin name to view its source.

### Instruments

<table>
<tbody>
  <tr>
    <td width="33%" valign="top">
      <a href="docs/img/bamba-960.webp"><img src="docs/img/bamba-480.webp" alt="BAMBA plugin interface" width="260"></a><br>
      <strong><a href="Bamba/">BAMBA</a></strong><br>
      Riser &amp; uplift maker<br>
      <sub>260 presets</sub>
    </td>
    <td width="33%" valign="top">
      <a href="docs/img/bully-960.webp"><img src="docs/img/bully-480.webp" alt="BULLY plugin interface" width="260"></a><br>
      <strong><a href="Bully/">BULLY</a></strong><br>
      Analog-character wavetable monster<br>
      <sub>577 presets</sub>
    </td>
    <td width="33%" valign="top">
      <a href="docs/img/kickass-960.webp"><img src="docs/img/kickass-480.webp" alt="KICKASS plugin interface" width="260"></a><br>
      <strong><a href="Kickass/">KICKASS</a></strong><br>
      Kick drum synth<br>
      <sub>50 presets</sub>
    </td>
  </tr>
  <tr>
    <td width="33%" valign="top">
      <a href="docs/img/kube-960.webp"><img src="docs/img/kube-480.webp" alt="KUBE plugin interface" width="260"></a><br>
      <strong><a href="Kube/">KUBE</a></strong><br>
      Psytrance wavetable synth<br>
      <sub>306 presets</sub>
    </td>
    <td width="33%" valign="top">
      <a href="docs/img/skacid-960.webp"><img src="docs/img/skacid-480.webp" alt="SKACID plugin interface" width="260"></a><br>
      <strong><a href="Skacid/">SKACID</a></strong><br>
      Acid bassline synth · Special Shigaon Edition<br>
      <sub>129 presets</sub>
    </td>
    <td width="33%" valign="top">
      <a href="docs/img/skazi-960.webp"><img src="docs/img/skazi-480.webp" alt="SKAZI plugin interface" width="260"></a><br>
      <strong><a href="SKAZI-Synth/">SKAZI</a></strong><br>
      Psy / acid / VA synth<br>
      <sub>3,650 presets</sub>
    </td>
  </tr>
  <tr>
    <td width="33%" valign="top">
      <a href="docs/img/subich-960.webp"><img src="docs/img/subich-480.webp" alt="SUBICH plugin interface" width="260"></a><br>
      <strong><a href="Subich/">SUBICH</a></strong><br>
      Bass + sub bass synth<br>
      <sub>1,200 presets</sub>
    </td>
    <td width="33%" valign="top">
      <a href="docs/img/tbon303-960.webp"><img src="docs/img/tbon303-480.webp" alt="TBON 303 plugin interface" width="260"></a><br>
      <strong><a href="TBON303/">TBON 303</a></strong><br>
      Acid bass line synth<br>
      <sub>544 presets</sub>
    </td>
  </tr>
  <tr>
    <td width="33%" valign="top">
      <a href="docs/img/skazon-960.webp"><img src="docs/img/skazon-480.webp" alt="SKAZON plugin interface" width="260"></a><br>
      <strong><a href="Skazon/">SKAZON</a></strong><br>
      Hybrid wavetable + granular synth<br>
      <sub>972 presets</sub>
    </td>
    <td width="33%" valign="top">
      <a href="docs/img/skyz-960.webp"><img src="docs/img/skyz-480.webp" alt="SKY Z plugin interface" width="260"></a><br>
      <strong><a href="Skyz/">SKY Z</a></strong><br>
      Additive star synth<br>
      <sub>555 presets</sub>
    </td>
    <td width="33%" valign="top">
      <a href="docs/img/stb33-960.webp"><img src="docs/img/stb33-480.webp" alt="STB33 plugin interface" width="260"></a><br>
      <strong><a href="STB33/">STB33</a></strong><br>
      Acid machine<br>
      <sub>30 sounds</sub>
    </td>
  </tr>
</tbody>
</table>

### Effects

<table>
<tbody>
  <tr>
    <td width="33%" valign="top">
      <a href="docs/img/pitapump-960.webp"><img src="docs/img/pitapump-480.webp" alt="PITAPUMP plugin interface" width="260"></a><br>
      <strong><a href="PitaPump/">PITAPUMP</a></strong><br>
      Sidechain LFO tool<br>
      <sub>105 presets</sub>
    </td>
    <td width="33%" valign="top">
      <a href="docs/img/quazi-960.webp"><img src="docs/img/quazi-480.webp" alt="QUAZI plugin interface" width="260"></a><br>
      <strong><a href="Quazi/">QUAZI</a></strong><br>
      4-band fuzz<br>
      <sub>104 presets</sub>
    </td>
    <td width="33%" valign="top">
      <a href="docs/img/salat-960.webp"><img src="docs/img/salat-480.webp" alt="SALAT plugin interface" width="260"></a><br>
      <strong><a href="Salat/">SALAT</a></strong><br>
      Glitch multi-FX + RISE<br>
      <sub>104 presets</sub>
    </td>
  </tr>
  <tr>
    <td width="33%" valign="top">
      <a href="docs/img/shaksuka-960.webp"><img src="docs/img/shaksuka-480.webp" alt="SHAKSUKA plugin interface" width="260"></a><br>
      <strong><a href="Shaksuka/">SHAKSUKA</a></strong><br>
      Random chop &amp; glitch FX<br>
      <sub>509 presets</sub>
    </td>
    <td width="33%" valign="top">
      <a href="docs/img/skverb-960.webp"><img src="docs/img/skverb-480.webp" alt="SKAZI REVERB plugin interface" width="260"></a><br>
      <strong><a href="Skverb/">SKAZI REVERB</a></strong><br>
      Mega reverb machine<br>
      <sub>75 presets</sub>
    </td>
    <td width="33%" valign="top">
      <a href="docs/img/skilter-960.webp"><img src="docs/img/skilter-480.webp" alt="SKILTER plugin interface" width="260"></a><br>
      <strong><a href="Skilter/">SKILTER</a></strong><br>
      Morphing multimode filter<br>
      <sub>150 presets</sub>
    </td>
  </tr>
  <tr>
    <td width="33%" valign="top">
      <a href="docs/img/skwide-960.webp"><img src="docs/img/skwide-480.webp" alt="SKWIDE plugin interface" width="260"></a><br>
      <strong><a href="Skwide/">SKWIDE</a></strong><br>
      Phase-safe stereo imager<br>
      <sub>70 presets</sub>
    </td>
    <td width="33%" valign="top">
      <a href="docs/img/tahini-960.webp"><img src="docs/img/tahini-480.webp" alt="TAHINI plugin interface" width="260"></a><br>
      <strong><a href="Tahini/">TAHINI</a></strong><br>
      Space delay + reverb<br>
      <sub>276 presets</sub>
    </td>
    <td width="33%" valign="top">
      <a href="docs/img/filterfish-960.webp"><img src="docs/img/filterfish-480.webp" alt="THE FILTERFISH plugin interface" width="260"></a><br>
      <strong><a href="FilterFish/">THE FILTERFISH</a></strong><br>
      Filter FX<br>
      <sub>800 presets</sub>
    </td>
  </tr>
  <tr>
    <td width="33%" valign="top">
      <a href="docs/img/zhug-960.webp"><img src="docs/img/zhug-480.webp" alt="ZHUG plugin interface" width="260"></a><br>
      <strong><a href="Zhug/">ZHUG</a></strong><br>
      Saturator + widener<br>
      <sub>118 presets</sub>
    </td>
    <td width="33%" valign="top">
      <a href="docs/img/skatom-960.webp"><img src="docs/img/skatom-480.webp" alt="SKATOM plugin interface" width="260"></a><br>
      <strong><a href="Skatom/">SKATOM</a></strong><br>
      Kinetic reactor filter &amp; multi-FX<br>
      <sub>37 presets</sub>
    </td>
    <td width="33%" valign="top">
      <a href="docs/img/skabotic-960.webp"><img src="docs/img/skabotic-480.webp" alt="SKABOTIC plugin interface" width="260"></a><br>
      <strong><a href="Skabotic/">SKABOTIC</a></strong><br>
      Robot voice mutator<br>
      <sub>100 presets</sub>
    </td>
  </tr>
  <tr>
    <td width="33%" valign="top">
      <a href="docs/img/skrazy-960.webp"><img src="docs/img/skrazy-480.webp" alt="SKRAZY plugin interface" width="260"></a><br>
      <strong><a href="Skrazy/">SKRAZY</a></strong><br>
      One-knob pitch + stutter<br>
      <sub>VST3 + standalone</sub>
    </td>
    <td width="33%" valign="top">
      <a href="docs/img/skazilayzer-960.webp"><img src="docs/img/skazilayzer-480.webp" alt="SKAZILAYZER plugin interface" width="260"></a><br>
      <strong><a href="Skazilayzer/">SKAZILAYZER</a></strong><br>
      Spectrum, level and loudness analyser<br>
      <sub>5 skins</sub>
    </td>
    <td width="33%" valign="top">
      <a href="docs/img/squalizer-960.webp"><img src="docs/img/squalizer-480.webp" alt="S-QUALIZER plugin interface" width="260"></a><br>
      <strong><a href="Squalizer/">S-QUALIZER</a></strong><br>
      6-band dynamic EQ + tube EQ<br>
      <sub>14 presets</sub>
    </td>
  </tr>
</tbody>
</table>

### MIDI

<table>
<tbody>
  <tr>
    <td width="33%" valign="top">
      <a href="docs/img/midigod-960.webp"><img src="docs/img/midigod-480.webp" alt="MIDI GOD plugin interface" width="260"></a><br>
      <strong><a href="MidiGod/">MIDI GOD</a></strong><br>
      MIDI pattern generator + audio to MIDI<br>
      <sub>126 presets</sub>
    </td>
  </tr>
</tbody>
</table>

## Try it in your browser

<picture>
  <source media="(prefers-color-scheme: dark)" srcset="docs/review/readme-studio-dark.png">
  <source media="(prefers-color-scheme: light)" srcset="docs/review/readme-studio.png">
  <img src="docs/review/readme-studio.png" alt="SKAZI Studio demo showing five tracks, pattern tabs and the master output">
</picture>

[Open SKAZI Studio](https://slazoasher.github.io/skazi-bundle/?v=50#lab) · [Browse all 27 plugins](https://slazoasher.github.io/skazi-bundle/plugins/)

The browser studio is a demo for exploring all 27 plugins and their sounds. Press **Play** to hear *Forest signal*, a 16-bar demo loop built with samples rendered from KICKASS, SUBICH and SKACID. Switch sessions, play the on-screen keys, edit the four phrase bars, adjust the mixer and audition every plugin from the rack. Edits stay in memory for the current page; the studio does not save drafts, open project files or export audio. Install the real plugins from the bundle for full DSP and DAW integration.

## Website development

The site is plain static HTML, CSS and JavaScript served from `docs/` — no build step is required for the browser code.

```bash
python scripts/site/render_site.py          # regenerate What's New, plugin pages and sitemap.xml
python scripts/site/validate_site.py        # validate content, links, assets, SEO and generated pages
python scripts/site/render_site.py --check  # CI check that generated files are current
```

Studio unit tests:

```bash
node docs/demo/tests/studio-state.cjs
node docs/demo/tests/plugin-voices.cjs
node docs/demo/tests/studio-midi.cjs
node docs/demo/tests/studio-sequence.cjs
node docs/demo/tests/audio-lifecycle.cjs
node docs/demo/tests/native-voices.cjs
node docs/demo/tests/opening-lifecycle.cjs
```

Playwright QA (run once to install dependencies and browsers):

```bash
cd scripts/site/qa
npm install
npx playwright install chromium firefox webkit
node run.mjs          # responsive checks and axe at 320-1440 px
node full.mjs         # full functional, accessibility, theme, dialog and studio checks
node touch.mjs        # Android and iOS touch emulation
node a11y-tree.mjs    # accessibility tree snapshots
$env:BROWSER='firefox'; node full.mjs
$env:BROWSER='webkit'; node full.mjs
```

CI in [`.github/workflows/site-quality.yml`](.github/workflows/site-quality.yml) runs the validators, studio tests and browser suites on every change to the site.

## Troubleshooting

<details>
<summary>Show troubleshooting tips</summary>

- **A plugin is missing.** Check that your DAW scans the right format and rescan. The installer places VST3 plugins in the `SKAZI` subfolder of your system VST3 directory.
- **Where are the files?** On Windows, check `C:\Program Files\Common Files\VST3\SKAZI\` for plugins and `C:\Program Files\SKAZI\` for apps. On Mac, check `/Library/Audio/Plug-Ins/VST3/SKAZI/`, `/Library/Audio/Plug-Ins/Components/` or `/Applications/SKAZI/`.
- **Updating an existing installation.** Download the latest installer from Releases. Plugin IDs are kept stable so existing DAW projects can find the updated plugins. Check the release notes for changes that affect your setup.
- **Uninstalling.** On Windows, remove **SKAZI Bundle** under Installed apps. On Mac, run **Uninstall SKAZI Bundle.command** from `/Applications/SKAZI/`.
- **Reporting a problem.** Include your OS, DAW and version, plugin name and format, bundle version, and the steps to reproduce it. [Open an issue](https://github.com/slazoasher/skazi-bundle/issues/new).

</details>

## Source and builds

<details>
<summary>Show source and build instructions</summary>

The plugins are free to download and the source is available in this repository. The folder links in the collection take you to each plugin's code.

### Windows

Install Visual Studio 2022 with the C++ workload, CMake and Git. From PowerShell in the repository root:

```powershell
.\build_bundle.ps1
```

The installer is written to `dist\SKAZI Bundle Setup.exe`. Use `-PluginsOnly` to build the plugins or `-InstallerOnly` to package a previous build. The installer supports `/silent` and `/uninstall`.

### macOS

From the repository root on a Mac:

```bash
bash mac/build_mac.sh
```

The script builds for Intel and Apple silicon and writes `dist/SKAZI Bundle.pkg`. Both platform builds are also defined in the [bundle workflow](.github/workflows/build-bundle.yml).

### Adding a plugin

1. Add the plugin folder with bundle-style CMake (JUCE 8.0.4, vendor **SKAZI**, AU on Mac). Keep existing plugin IDs stable so DAW projects keep loading.
   Give it an app icon: `python Resources/icons/make_icon.py Resources/icons/skazi_A.png Resources/icons/<Folder>.png "<NAME>"` and add `ICON_BIG "${CMAKE_CURRENT_SOURCE_DIR}/../Resources/icons/<Folder>.png"` to `juce_add_plugin` (no icon means a blank white app on Mac).
2. Register it in `build_bundle.ps1`, `mac/build_mac.sh`, `mac/welcome.html`, `mac/Uninstall SKAZI Bundle.command` and `BundleInstaller/SetupMain.cpp`.
3. Add it to the [website catalog](docs/demo/plugins.json) and the collection above. Each record needs `folder`, `name`, `nameParts`, `category`, `subtitle`, `description`, `presets`, `image`, `tags`, `preview`, `version`, `updated`, `isNew` and `whatsNew`. Add a 480 px and a 960 px WebP screenshot (`docs/img/<folder>-480.webp` and `-960.webp`) plus a concept preview in `docs/audio/`.
4. Add the release to [docs/demo/changelog.json](docs/demo/changelog.json) with a real date, version, summary and plugin folders. Then run `python scripts/site/render_site.py` and `python scripts/site/validate_site.py`.
5. Update the plugin and preset counts on the site and in this README.
6. Push to `main`. CI builds both installers and publishes them as the next release (v1.3, v1.4, ...); the download links point at `releases/latest`, so they serve the new installer as soon as the release is up.

Shared UI components live in [Common](Common/).

</details>
