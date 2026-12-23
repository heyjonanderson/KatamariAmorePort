# Katamari Re-Amore

A fan port of Katamari Amore (iOS, 2011, version 1.3.2), which can no longer be bought or run on current devices. It plays in a browser on phones, tablets, and computers. There is also a native version for Windows and Linux in C, which is still being tested.

**No game files are in here.** You need your own copy of the iOS app as a decrypted IPA. The import page builds the game from it on your device, once per browser. Nothing is uploaded.

## Play

1. Open the page and drop your decrypted IPA on it. An IPA straight from the App Store is encrypted and will not work.
2. Wait under a minute. It takes about 250 MB of space in the browser.
3. Press Play. You can add the page to your home screen and play offline.

| Input | Keyboard | Touch | Gamepad |
|---|---|---|---|
| Move | WASD or arrows | Drag on the left side | Both sticks, one for each side of the ball |
| Dash | Shift or Space | Dash button | Flick both sticks up and down |
| U-turn | Q or E | Orange button | Press both sticks in |
| Pause | Esc or P | Pause button | Start |

All 18 stages and the three extra stages are in, with Story, Time Attack, Exact Size, and Eternal. The difficulty **Amore** has small fixes and comforts, **Classic** plays like the original, and **Easy** helps out. Every change has its own switch in the pause menu.

## What is in here

- `index.html`, `menu.html`, `game.html`, `import.html` and the scripts beside them: the web version, plain JavaScript and WebGL, no build step
- `sim.js`: the rules and physics. `game.js`: drawing and HUD
- `import_worker.js`, `ipa.js`, `imp/`: the importer
- `native/`: the C version (SDL3, OpenGL ES 2). See `native/README.md`
- `tests/`: Node and browser tests. Most need an imported game in `data/`, `audio/`, and `ui/`, which stay out of the repo
- `tools/make_release.js`: gathers the files for the web page
- `ASSUMPTIONS.md`: how each part was worked out, and what is still a guess. `SPEC.md`: the app's file formats

To run it on your own computer: `python3 serve.py`, or `serve.bat` on Windows.

## License

The code is under the MIT license, see `LICENSE`. That does not cover Nonny's pictures (`art/`, `ui/`, and the pictures in `native/res/`), the fonts and libraries, which have their own licenses (`native/res/LICENSES.txt`, `native/third_party/`), or anything that belongs to Bandai Namco.

## Thanks

Nonny for the artwork, the testing, and a lot of knowledge about the series. Tomgoof for the testing.

Not made or approved by Bandai Namco. Katamari and its characters belong to Bandai Namco Entertainment.
