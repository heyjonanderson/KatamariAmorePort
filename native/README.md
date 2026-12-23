The native version (Windows, Linux, macOS, Android later), in C with SDL3 and OpenGL ES 2. No game files in here: it reads the pack that the importer makes from the player's own IPA (`node tools/imp_all.js <ipa> katamari.kpk --audio`), or the web project's folder (silent: that one holds converted sound).

- `main.c`: window, keyboard, gamepad, fingers, the frame loop. `ktouch.c`: the touch stick and buttons.
- `kui.c`: the menus, the King's texts, pause, and results, after `menu.js` and the end of `game.js`. `ktext.c`: text. `kstr.c`: the game's texts and the port's own (`klang.h`, made by `tools/native_lang.js`). `ksave.c`: records and settings.
- `res/`: the fonts, M PLUS Rounded 1c for Latin letters, Noto Sans for Japanese and Korean, both under the SIL Open Font License (`OFL.txt`), cut down to what the game can show, and Nonny's lettering. This folder goes beside the program. `third_party/`: stb_truetype, public domain.
- `khud.c`: the HUD pictures. `kdraw.c`: the scene. `kplay.c`: one run of a stage around the simulation (start, camera, clock). `sim/`: the simulation.
- `ksound.c`: music and sounds, which one when, and the mixer. `kcaf.c`: the game's sound files.
- `kfiles.c`: pack or folder, and PNG. `kjson.c`: JSON.
- `kpac.c`: the rules of the Pac-Man stage, not joined yet. `rules/galaga_prog.c`: the same for Galaga, still with its test program around it.
- Importer pieces, checked against the JavaScript with `check.js`, not joined yet: `kdat.c`, `kimg.c`, `kmdl.c`, `kpack.c`.

Import: started without data, the program asks for the player's decrypted IPA and builds the pack itself in about 20 seconds (`kimport.c`). It runs the web version's own importer (`imp/`, put into `kimport_js.h` by `tools/native_js.js`) in QuickJS-ng (MIT), so pass `-DQUICKJS_DIR=<its source folder>` to cmake. `tests/native_import.js` compares the result with the web importer's.

Build: `cmake -S native -B build -DCMAKE_PREFIX_PATH=<SDL3>`, then `cmake --build build`. Start: `katamari`, with `katamari.kpk` and `res` beside it. `katamari <pack or folder> S001 1` starts a run at once (mode 0 Story, 1 Time Attack, 2 Exact Size, 3 Eternal). `KSCRIPT` in `main.c` drives the menus for tests.

Checks: `sim/check_sim.js` (the simulation, bit for bit), `../tests/native_shot.js` (the picture against the web version at the same frame, from the folder or with `PACK=`).

Left, in this order: the Collection, the Records screen, and the opening stories, the King inside the stage with the Royal Rainbow, the options, Pac-Man, Kuma, and Galaga, the importer inside the program, Android.
