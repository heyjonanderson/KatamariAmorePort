The native version (Windows, Linux, macOS, Android later), in C with SDL3 and OpenGL ES 2. No game files in here: it reads the pack that the importer makes from the player's own IPA (`node tools/imp_all.js <ipa> katamari.kpk --audio`), or the web project's folder (silent: that one holds converted sound).

- `main.c`: window, keyboard, gamepad, the frame loop.
- `khud.c`: the HUD pictures. `kdraw.c`: the scene. `kplay.c`: one run of a stage around the simulation (start, camera, clock). `sim/`: the simulation.
- `ksound.c`: music and sounds, which one when, and the mixer. `kcaf.c`: the game's sound files.
- `kfiles.c`: pack or folder, and PNG. `kjson.c`: JSON.
- `kpac.c`: the rules of the Pac-Man stage, not joined yet.
- Importer pieces, checked against the JavaScript with `check.js`, not joined yet: `kdat.c`, `kimg.c`, `kmdl.c`, `kpack.c`.

Build: `cmake -S native -B build -DCMAKE_PREFIX_PATH=<SDL3>`, then `cmake --build build`. Start: `katamari <pack or folder> S001 1` (mode 0 Story, 1 Time Attack, 2 Exact Size, 3 Eternal).

Checks: `sim/check_sim.js` (the simulation, bit for bit), `../tests/native_shot.js` (the picture against the web version at the same frame, from the folder or with `PACK=`).

Left, in this order: text and fonts, the menus, the King, results and records, Pac-Man, Kuma, and Galaga, the importer inside the program, saves and options, Android.
