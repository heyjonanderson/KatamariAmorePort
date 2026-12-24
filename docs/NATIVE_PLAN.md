# Native Katamari Amore: plan (2026-12-17)

Goal: Windows, macOS, Linux, and Android apps where the player supplies their own IPA and the app builds its data on their device. Nothing from the game ships in releases. The web port is left as is for now. Cleaning the public repo comes before sharing widely.

## Decisions (user, 2026-12-17)
- Route A first: wrap the web game. Route B (native C and SDL3) starts in parallel as a planned port, not a restart.
- Native only for now. The web port keeps serving its converted files. IPA import for the web port is planned for later.

## What we already have that B reuses
- `SPEC.md` and `tools/*.py`: every file format decoded (.dat container, images, models, stage tables). This is the importer spec.
- `sim.js` (about 1,100 dense lines): rules and physics, float32 behavior tested (tests/f32_total.js). It is the oracle. A C version is checked by replaying the same inputs and diffing state every frame.
- 39 test files and the bot: they become the regression suite for the C core.
- `ASSUMPTIONS.md`: every guess and open question, so nothing is re-derived.

## Blockers to settle before any IPA-only build
1. The data came from a decrypted IPA (Clutch dump, cryptid 0). A stock App Store IPA has an encrypted executable. Resources are fine, but `tools/kparam.json` (physics table) and the intro script tables were read from the binary. Options: (a) players supply a decrypted IPA, (b) ship the table in the app as code constants. (b) means game-derived numbers in the repo. Needs a decision.
2. The importer is Python today. A has it written in JS, B in C. The repo rule from the brief: keep C and JS identical, diff the packs.

## Route A (wrap the web game)
1. Pack format (same as Pac'N-Jump: index plus data, looked up by name) and a JS importer that builds it from the IPA in the browser. CgBI PNG, PVR, and audio conversion go here.
2. Data layer: one function replaces the 14 `fetch('data/...')` call sites and the audio and image loads, so the game reads from the pack. Web port keeps the old path.
3. Android: data-free template APK with a WebView, pack stored as an asset by the in-browser builder (builder.js pattern), or picked on device.
4. Desktop: small native shell using the system webview, not Electron. A drop target for the IPA, pack kept in the per-user folder.
5. CI: refuse release files containing pack, audio, images, or anything over 8 MB.

## Route B (native port, in this order)
1. Pack reader and importer in C (shared with A, proven by diffing packs).
2. Sim core in C, checked frame by frame against `sim.js`. Largest risk reducer, no graphics needed.
3. 3D renderer: about 70 distinct GL calls in `game.js`, one shader program. SDL3 plus GL ES.
4. 2D layer: HUD, menus, text, King dialogs. Today this is canvas and DOM. It needs a small 2D renderer (sprites, text, rects). This is the biggest piece of new work.
5. Audio: music loops, jingles, effects through SDL.
6. Galaga and Pac-Man stages, intro, language, saves.
7. Packaging and CI for four platforms.

## Estimate for B
Honest range, with a person driving Claude on most days: 8 to 12 weeks to parity with the web port. A solo developer without Claude: 4 to 6 months. The sim and importer are fast because they are already specified and testable. The 2D layer and parity polish (the long tail of tester-found differences) are what stretch it. Neither number includes new features or stages the web port gets in the meantime, which have to be ported twice.

A is days for the importer and data layer, then about a week each for Android and desktop shells including CI.

## Status (2026-12-18)
Route A step 1 is in, as three small pieces. None of them changes how the web port loads today (it still reads its converted files).
- `pack.js`: the pack format (KPK1, index plus data, looked up by name, same bytes for the same input) and `KData`, the one data layer. `KData.json`, `KData.buf` and `KData.img` read from the mounted pack when it has the name and from the web otherwise. The 14 fetch sites in `game.js`, `load.js`, `audio.js`, `text.js`, `intro.js` and `menu.js` now go through it. `?kpk=<url>` on a page mounts a pack (the menu already uses `?pack=` for the stage pack). CSS `url(...)` in the HTML and style sheets is pointed at blob URLs from the pack (`KData.cssFix`), which still sends the first 404s. A service worker (web) or the shell's request hook (WebView, desktop webview) removes them. `viewer.js` and `soundtest.html` are not moved over.
- `tools/mkpack.js`: builds a pack from `data/`, `audio/` and `ui/` (2,188 files, 70 MB).
- `ipa.js`: the JS importer, first part. Zip reader (IPA), `.dat` container, the game's palette images to PNG. Checked on the real app folder: all 1,881 images decode, the 182 UI images and 1,529 stage textures have the same pixels as the checked-in PNGs from `tools/img.py`.
- Tests: `tests/pack.js` (round trip, and the game and menu running with the server refusing every `data/`, `audio/` and `ui/` request: 125 files read, none from the web), `tests/ipa.js` (`APP=<app folder or IPA>` for the real files).

Still to do for A step 1 (the importer, `tools/*.py` twin): models to `.bin` and `.json` (`export.py`), stage tables (`export_stage.py`, `export_play.py`, `export_names.py`, `export_core.py`, `export_ouji.py`), strings in six languages, audio (check what the IPA holds and whether the browser can decode it), UI file list and the pack writer in the browser. The two tables that came from the binary (`kparam.json`, `intro.json`) are still the blocker noted above.

## Status (2026-12-19): importer modules
The importer is now JavaScript modules in `imp/`, one per Python exporter, run by `tools/imp_all.js <app folder or ipa> [out.kpk]` (it builds a KPK1 pack from whatever the modules return). Each module was checked file by file against the checked-in `data/` and `ui/` (llm/native/vimp.js, outside the repo) and passes:
- `imp_strings` (6 files), `imp_names` (126), `imp_info` (126), `imp_stage` (21), `imp_models` (map and obj bin and json, stage textures), `imp_core` (25), `imp_ui` (197 files). On the real app: 375 files, 6.8 MB, in a few seconds.
- `audio_caf.js`: Apple CAF decoder (PCM 8 and 16 bit, IMA4). All 170 `.caf` files match ffmpeg sample for sample. It copies ffmpeg's predictor carry rule for IMA4.
- Not done: `play.json` (`export_play.py`, split into five pieces for the local model), the two tables read from the binary (`kparam.json`, `intro.json`), music and sound encoding to a browser format.
- Known difference: `tools/export.py` drops the models that MAP_LOC does not list (S004 three, S009 one); `data/` keeps them and so does `imp_models`. The game never places them, so play is identical.
- Most of these modules were written by the local model on the 5090 and then fixed here where its output failed the check (the stage module, the IMA4 step table, the models filter).

## Status (2026-12-22): the importer is complete and runs in the browser
- `imp_play` (21 `play.json`), `imp_extra` (Pac-Man maze and Galaga tables from the executable, plus `intro.json`) finish the set. The IPA gives 2,132 files. Every one of the 1,725 images has the same pixels as the repo, and the only files the repo has beyond that are Nonny's two sprites and two unused sheets.
- `import.html` and `import_worker.js`: the player picks a decrypted IPA, a worker builds the pack and stores it with the 170 original CAF files in IndexedDB. 243 MB, about 12 s here. The IPA is read in slices, never whole. An encrypted IPA, a wrong file, and too little space each give a plain message.
- `pack.js` mounts that data on every page (`localStorage` `kimport` = 1; `?noimport=1` skips it). `audio.js` decodes the CAF files itself, so imported sound is lossless and does not need the browser's AAC decoder.
- `tools/make_release.js <folder>`: the public release, 35 files, 0.5 MB, no game files. The menu goes to the import page when nothing is imported.
- `tests/import_page.js <decrypted.ipa>` runs all of it with every game file on the server blocked (`BASE=` tests a release folder).
- Left: try it on real phones (iOS Safari and Android), a dump made by other tools than Clutch, and the switch of the public page to the release folder.
- The release folder is also an installable web app: `release/manifest.webmanifest`, icons of our own, and `release/sw.js`, which keeps the program for offline play (the server wins when online). After the import the whole game runs without a connection. This covers phones and desktops until a native shell exists. On iOS an app on the home screen has its own storage, so the import has to be done inside it.
- `native/`: the C pieces of the importer that pass the comparison with the JavaScript: `.dat` container, images, models, CAF sound, the pack reader, and the JSON reader.

## Status (2026-12-22, evening): the native game has a window
- `native/sim/ksim.c`: the whole simulation in C, bit for bit the same as `sim.js` over 336,000 frames on all 21 stages (step 2 of route B is done).
- `native/kdraw.c`, `kplay.c`: the renderer and the run around it, compared with the web picture on 19 stages (step 3 is done, apart from the extra stages' own drawing).
- `native/khud.c`, `main.c`: HUD pictures, window, keyboard, gamepad. Builds for Linux and, cross-compiled, for Windows. The Windows program runs on the owner's PC, with sound (2026-12-22).
- `native/ksound.c`, `kcaf.c`: music and sounds from the original files (`tools/imp_all.js --audio` puts them in the pack).
- `native/kui.c`, `ktext.c`: fonts and menus from the title to the results, in all six languages, with records and unlocks saved.
- `native/kextra.c` with `kpac.c` and `rules/galaga.inc`: Pac-Man, Kuma, and Galaga. `kintro.c`: the opening stories. `kalbum.c` and `kui.c`: Records, Collection, options, first finds, and the King inside the stage (2026-12-23). The Pac-Man, Galaga, and story rules were translated by the local model and checked against the JavaScript.
- `native/kimport.c`: the importer inside the program (2026-12-23). It runs the web version's importer in QuickJS.
- `native/android`: the Android app (2026-12-23), built and started on an emulator by GitHub Actions. `ktouch.c`: touch controls. Dust, the pickup ring, the Royal Warp, and the remarks on Easy are in (`kfx.c`, `klang2.h`).
