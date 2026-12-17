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
