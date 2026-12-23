The game's simulation (`sim.js`) in C.

- `ksim.c`, `ksim.h`: the whole core as one library: stage loading from `play.json`, `ksim_step` for one frame, the camera table, and the ray tests. No drawing and no globals. Build with `-ffp-contract=off`, never with `-ffast-math`.
- `jmath.h`: sine, cosine, arc cosine, and hypot exactly as the JavaScript engine computes them. The system's versions differ in the last bit, which would make runs drift apart, also between Windows, Linux, and Android.
- `check_sim.js`: `node native/sim/check_sim.js [frames] [stages or all] [sets]`. `sim.js` drives, C replays the same inputs, and every number is compared bit for bit on every frame, with all objects included.

Result 2026-12-22: 21 stages, Story and Time Attack, two start sizes each, 4,000 frames a run: 84 runs, 336,000 frames, no difference. Exact Size and Eternal checked on three stages. One frame takes about 0.05 ms.

Not in here: the old non-ray mode of `sim.js`, and the rules that `game.js` keeps outside the simulation (timer, results, extra stages, camera smoothing).
