# Katamari Re-Amore

A fan port of Katamari Amore (iOS, 2011) that runs in any modern browser, on phones, tablets, and computers. The repo keeps its working name, KatamariAmorePort, until the public release.

A browser port of the iOS game Katamari Amore (v1.3.2), in WebGL and plain JavaScript with no build step. Game data comes from the app's own files and the physics numbers are read from its binary. Work in progress, with six stages playable.

- Play: https://heyjonanderson.github.io/KatamariAmorePort/
- Repo: https://github.com/heyjonanderson/KatamariAmorePort
- Every guess, placeholder, and open question: [ASSUMPTIONS.md](ASSUMPTIONS.md)

## Run it locally

Run `python3 serve.py` (or `serve.bat` on Windows) and open the address it prints. A static server is needed because the game loads JSON and binary files.

| Input | Keyboard | Touch |
|---|---|---|
| Move | WASD or arrows | One drag stick on the left |
| Dash | Shift or Space | Dash button |
| U-turn | Q or E | Orange button |
| Pause | Esc or P | Pause button |
| Restart, mute | R, M | Pause menu |

## What is in here

- `menu.html`: title, mode and stage select, King briefing
- `game.html?stage=S001&mode=story`: the game. Modes are `story`, `timeattack`, `eternal`, and `exact`. `catch=f0` or `catch=goal` switch to the older catch size guesses
- `viewer.html`: model and stage viewer
- `sim.js`: rules and physics. `game.js`: rendering and HUD. `text.js` and `menu.js`: interface. `audio.js`: sound
- `tools/`: Python export scripts. `python3 tools/build_all.py APP_FOLDER` rebuilds `data/` from a decrypted app folder. `tools/kparam.json` is the physics table read from the binary
- `intro.js`, `data/intro.json`: the opening stories, played from the original's script tables (A107). `tools/export_intro.ghidra.py` dumps them from the binary.
- `tests/`: Node tests. `node tests/bot2.js S001` plays a stage with a path-planning bot, `node tests/climb.js` checks the wall climb, and `node tests/game_smoke.js` checks the game loads `tests/rest.js` checks the ball does not drift at rest on any start floor and `tests/ramp.js` rolls it up tilted ramps (A171).
- `SPEC.md`: notes on the data formats

## Where it stands

**From the original code:** movement (drag, acceleration, brake, stick curve), the speed table, catch size and growth, crumble and converge, time limits, camera rows, camera follow and its 32 frame moves, the physics parameter table, wall angles, the wall bounce and the landing bounce (A103, A108), the zoom echo, per-stage music and catch sounds (A50, A104), the three opening stories from the original script tables (A107), text in six languages, the ball model, stage data, and sounds.

**Still mine:** parts of the camera wall avoidance (A112), the angle rule for steering (A113), which sound plays while objects act, menu layout and transitions, the intro's text font, and touch controls.

## Settings and presets

The pause menu has a switch for every port change, plus three presets. A first visit starts on Amore. Reset to recommended sets Amore and the original lighting. OG sets Classic and the original lighting. Presets only flip switches, so you can change any one afterwards.

| Switch | What it does | Amore | Classic | Easy |
|---|---|---|---|---|
| Extra minute on timed runs | Adds 60 seconds to timed runs. Restart to apply. Runs with it do not count for records. | off | off | on |
| Repeating object sounds off | Stops sounds that repeat over and over. | off | off | off |
| Wide view | Keeps the 33 degree vertical angle on wide windows. | phones only | off | phones only |
| Straight wall climb | Lets you climb a wall without sliding sideways. | on | on | on |
| Long draw distance | Stops objects being clipped by distance. | on | on | on |
| See-through cutout | Fades things that block the view of the ball. | off | off | off |
| Larger see-through cutout | Makes the cutout bigger. | off | off | off |
| Flat lighting on the ball | Lights the ball flat, objects keep the chosen lighting. | on | off | on |
| Smoother keyboard steering | Ramps steering up and down and turns faster. Off by default: testers found it lags when you let go. | off | off | off |
| Size to roll up shown | Shows the size you roll up in the Collection. | on | off | on |
| Objects sink 4x faster | Makes objects sink into the ball four times faster. | off | off | off |
| Dash meter refills | Refills the dash meter when you stop dashing. | on | off | on |
| Exact Size perfect counts | Within 1 percent of the goal (1 cm at least) counts as perfect, with Far-off, Close and Perfect labels. | on | off | on |
| Pac-Man dots left | Shows the dots left instead of the size. | on | on | on |
| Dash meter never runs out | Removes the dash limit. | off | off | on |
| Crash keeps objects | Stops a crash shaking objects off the ball. | off | off | on |
| Combo x3 label | Kuma: any three tricks show the Combo x3 picture. The score is unchanged. | on | off | on |
| Plain mode text | No goal line in Time Attack and Eternal (a short line instead), no 0 picked in Story. | on | off | on |
| Pick tag at the bottom left | Moves the last rolled-up object tag from the top right to the bottom left. | on | off | on |
| Start with the ball at rest | No start fall or bounce on the big stages, and path followers restart at their first point. | on | off | on |
| Katamari Damacy clock | The digit is the minutes left minus one and the hand turns once a minute. Off is the original: whole minutes, the hand sweeps slowly to the red wedge, then the red circle turns once a minute. | on | off | on |
| Royal Warp | Falling off the map shows the King and a message instead of a plain note. | on | off | on |
| Space Colony gateways | The Area Gateway blades do not block a ball that is too small to roll them up (the original stops a ball of about 37 to 52 m at the first doorway). | on | off | on |
| Keep touch buttons | The dash and turn buttons and the parked touch stick stay on screen when a keyboard or pad is used. Off hides them as soon as a key or pad is used and brings them back on touch. | off | off | off |

Amore is for players who want the changes this port adds. Classic is for players who want the original game as it was. Easy is Amore plus an extra minute, endless dash, and objects that stay on the ball after a crash.

## Design policy

The original game is the default. Where a tester asks for something the original did not do, it goes in as an optional toggle, off by default, so a run matches the original unless the player opts in. The pause menu has these toggles, saved in the browser:

- **Extra minute on timed runs.** Adds 60 s to Story and Time Attack limits. Runs with it on do not save best times, because they are not comparable with the original. Restart to apply.
- **Repeating object sounds off.** The original repeats a sound while an attached object keeps making it; this plays it once.
- **Straight wall climb.** While the ball climbs a wall it only goes straight into it, with no sideways slide. In the original the push is straight into the wall already, but speed from the approach carries sideways; this removes that (pause menu, off by default).
- **Long draw distance.** The original draws only up to the stage's camera far plane (800 cm in stage 1, 2000 cm in the Coliseum), so far parts pop in. With this switch the far plane covers the whole stage. Off by default (A154).
- **Wide view.** Keeps the original's 33 degree vertical view angle on wider windows (the original fixes the horizontal angle at 48 degrees, so wide screens see less height). `?view=wide` does the same.

Queued as toggles: a see-through cutout when something blocks the view, and a size to roll up shown for each item in the Collection.

Not toggles, because the original does them this way: Exact Size and Eternal have no timer and a stop button, Exact Size hides the size, and the menu goes pack, stage, mode (A128, A129).

## Roadmap

Each item lists its entries in ASSUMPTIONS.md. The same list is kept as a page that is updated with it; this is the copy in the repo. "Size" is S, M or L.

### Needs a human

Built and bot-tested, but only a person can say if it feels right. Ordered so you can run through them in one sitting.

- **Rolling direction** (A124, A125) [S]. The ball now rolls forward. Roll and watch the ball and the stuck objects (A124).
- **Time Attack music and iPad sound** (A124, A125) [S]. Time Attack plays BGM_ST00 on every stage. Music and effects should start on the first tap on iPad Safari and Android Firefox, with no page zoom (A125).
- **Catch size and growth pace** (A78) [M]. Play stage 1 against the John’s Room video: it shows 6 cm at 30 s, 24 cm at 100 s, 49 cm at 180 s and 124 cm at the end. Say if the port grows faster or slower, and if objects stick when they should not or bounce off when they should stick. The bot is slower than a player, so it cannot judge this.
- **Rolling, steering, braking** (A71, A75) [M]. Drag, stick curve and brake rule are the engine’s numbers. Check steering at speed and stopping. Keyboard and touch push strength (A75) is my choice, so that is the part most likely to feel off.
- **Listen to all of the sound** (A109, P23, A53, A99, A101, A102, A104) [M]. Important: sound was silently broken from 2026-11-06 until today (a loader bug, A109), so nothing in the port has ever been heard, by me or by testers. It is fixed and checked by decoding in a browser. Now everything needs a first listen: pickup blips, catch loops, crumble, crush, landing, spin and dash, brake, U-turn, the 30-second warning, the end whistle, the camera step sound, stage music per stage, and the music and effects in the three opening stories. Report anything that sounds like the wrong effect. Nothing plays for rolling, and the new-area sound is still my guess.
- **Opening stories** (A107) [S]. New. All three now play from the original script tables: staging, timing, fades, balloons, music and the closing scroll are the original’s. Replay intro on the stage screen. Check the pace and the text size against a recording of the real game if you have one; tap or Enter skips.
- **Wall climb** (A79, A98) [M]. New. Roll head-on at a wall or tall object. The ball lifts up to 0.7 of its diameter, holds a third of a second at the top, then drops and cannot climb again for a third of a second. Check it does not grab walls it should slide along, or fail on edges that should work. Which contacts count as one wall is my choice.
- **Stage music** (A50) [M]. New. Every stage now plays its own track from the binary’s table (stage 1 was one track off before). Listen for the right piece per stage, a click at the loop seam, and the intro part leading into the loop.
- **Wall bounce** (A103) [M]. New. Roll at a wall at an angle and the ball should rebound at about half speed, mirrored, and the dash cancels. A hard hit plays the crush sound. Check it is not too bouncy or too sticky in corners. Bots clear stages slower with it (S001 317 s to 358 s) but S003 got faster (635 s to 416 s), so I do not know which way it should feel.
- **Camera** (A102) [S]. New. The camera now follows by the engine’s rows: it swings out in steps as the ball grows, over about a second, and heads where the prince looks with no easing. Check it against the reference videos, and say if it feels stiff or late.
- **Moving objects shove the ball** (A100) [S]. New. The bus and animals now knock the ball along their path and lock controls for 10 frames. Crumble throws are also 66% faster, after a wrong constant was fixed. Check neither feels off.
- **Crumble** (A65, A80) [S]. Dash head-on into a wall with a full ball. Objects should pop up and out, and be catchable again after a moment. The 75 degree launch direction is my reading of the code.
- **Prince U-turn** (A66, A89) [S]. Q or E, or the orange button on touch. Hop length and arc are from the binary and the sound is now game_13. Check it looks like the reference videos.
- **Play stages 2 to 6 and both new packs** (A49, A59, A104) [L]. Stages 2 to 6 only have bot runs. The 12 stages of Time Trip and Rolling Whopper have never been played by anyone and are flagged “untested”. Look for stuck spots, bad collision, goal sizes that feel wrong, models that look broken, walking animals at the wrong pace, and anything missing from the data (S015 and S017 have no draw distance section, so I used a guess).
- **Real time limits** (A90, A92) [M]. Story limits 5, 6, 4, 5, 6, 8 minutes, time attack 4, 4, 3, 4, 4, 5. Time attack limits match the two reference videos (stage 1 and 4). Story limits come from the same table and were not checked against a video. Check the 1 minute warning and the 30 second ticking.
- **Exact Size** (A57, A91) [S]. Targets, tolerances and verdict lines are from the stage files. Try to land on 1 m on stage 1. The “Stop with this size” button is mine, because the engine’s way to end an Exact Size run is not decoded.
- **Stage 1 hallway pop-in** (A51, A52) [S]. Objects now grow in when the ball reaches 19 cm and the draw distance is longer. Check it does not pop and that it matches the video.
- **Lumps in the physics** (A64) [S]. Long objects lift the ball slightly as they roll under it, capped at a quarter of the radius. Check it is not bumpy and does not snag on low things.
- **Lighting and texture settings** (A67) [S]. Pause menu has Lighting (Soft, Flat, Strong) and Textures (Smooth, Sharp, Pixel). Say which pair looks closest to the real game so I can make it the default.
- **Ball shape and core size** (A111) [S]. New. The ball no longer stretches into an oval (that was my guess, A60) and the core is drawn smaller than the object shell, 0.38 of the growth, like the original. Check 10, 30 and 100 cm: no oval, and no hollow look.
- **Records and Collection screens, achievement banners** (A114) [S]. New. Stage screen has Records and Collection buttons. Records shows your best per stage and mode on the clipboard; Collection lists what was stuck on the ball when you cleared a story stage. First catch of a pack’s achievement item (CARD, SKULL and so on) shows the original text banner, and the Pac-Man, Tekken or Galaga item the unlock text. Layout of the text is mine; say what looks off.
- **Camera against walls** (A112) [S]. New. Pressing the ball into a wall or corner now snaps the camera upward at once, up to nearly top-down, at the same distance, instead of sliding in and easing back. Check it looks like the reference videos.
- **Phone** (P11, C8) [S]. The floating stick, dash and U-turn buttons, pause menu and bug report box have never run on a real phone. Also check landscape, safe areas and that audio starts after the first tap.
- **Lighting and look against the real game** (A117, A8, B2) [S]. The default lighting is now the engine’s own constants (back faces culled, soft edges on cut-outs). The only inferred part is the sign of the sun direction. If tops of things look too dark or too bright next to the iOS game, say so and it is a one-character flip.

### Waiting on a tester

Reports I could not reproduce from the data. I will try to reproduce each one first, but a screenshot or a few words from the tester will settle them.

- **Name the six menu tracks** (Tester 2026-11-25) [S]. KD_BGM_01, 04 and 05 are now in the port, and soundtest.html plays every track. Tester: match the files to Overture I, Walking On A Star, Fugue #7777 and Lovely Angel by ear and say where each belongs. Binary says: title KD_BGM_00, result screen KD_BGM_04, collection KD_BGM_05, opening story KD_BGM_06.
- **Stage 1 trophy rotated 90 degrees** (A87) [S]. The placements are upright with yaw plus or minus 90, and I cannot see anything wrong in the data. Which trophy, and which way should it face? A screenshot would do.
- **Movement like We Love Katamari** (A83, A110) [M]. Tester suggests We Love Katamari’s movement and rolling code. None of it is in the files here; the port uses this app’s own drag, acceleration, brake and stick tables (A27, A71). Need to know which part feels different, with a stage and a situation.
- **Prince’s face upside down** (A81) [S]. The binary draws him with one plain matrix and the texture mapping checks out. Where does it happen: the hop, the start of the stage, the menu?
- **Controls like the reference gameplay** (A83) [M]. Which part: touch stick, two-stick feel, camera turning, or dash? Without that I can only compare to the videos.
- **Ball growth curve** (A74) [S]. A tester says diameter is “really the square root of the real value”. The code takes the cube root of volume like the engine. A concrete example (object, size before, size after) would show if something else is off.
- **Tall objects fill the screen** (A84, A112) [M]. Could not reproduce the view being blocked by attached objects: the camera sits far enough back that they never reach it. Best guess is the camera clipping into geometry while climbing, which the new wall avoidance (A112) changes. Need to know whether it still happens, and on which stage and object.

### I can do these now

The data or code is in the app and nothing is in the way. This is the work queue.

- **Ramps and slopes up and down (High School, City Square, Big City, Kid's Room pedestal, Western Europe)** (A151) [M]. Ported the engine's ground rule (A151): on the ground the push is projected onto the face, so a ramp is climbed along its slope in 3D and a ramp top launches the ball. Slope forces are off in the shipped game. Still needs a named ramp (which stage, which size) from the tester.
- **Stage 2 fish statue ramp and crate start** (Tester 2026-11-25) [S]. Placement rotation signs were wrong (A136), which can turn the tilted fish vases the wrong way; check the ramp again. Still to do: the 40 cm climb question at the first incline and the crate start in Time Attack.
- **Katamari slides while climbing** (A151) [M]. While climbing, the push is now straight into the wall with no drag (A151), which cut the sideways slide of an angled approach by a third. The optional pause-menu toggle Straight wall climb removes the rest. Needs a tester check.
- **Katamari slides all over the place** (A151) [M]. The engine slides the ball down a face through gravity and the ground rays (about 0.13 cm per frame at rest on 39 degrees) and has no drag in the air; the port now matches both (A151). If it still slides on flat ground, a stage and size would help.
- **Speed in big stages and the fall speed when huge** (A153) [S]. Ported from the binary: table size limit, the speed floor the loader builds, and ball gravity from the table. The bot now wins S003 and S009. Check that big balls in S004 to S006 feel right.
- **Draw distance** (Tester 2026-11-25, A154) [S]. The original really clips at the first GRAPHICS far (800 cm in stage 1); nothing else in the binary extends it. The default matches. New pause-menu switch `Long draw distance` (off by default) shows the whole stage. Check it in the John's Room hallway and the Roman Coliseum.
- **Optional improvements: see-through cutouts, size to roll up, faster sink-in** (Owner 2026-11-25, A167) [done]. Pause-menu toggles, all off by default: See-through cutout when something blocks the view, Size to roll up shown in the Collection, and Objects sink into the ball 4 times faster. Needs a try on a few stages.
- **More optional toggles and the climb fix** (A169) [done]. Pause-menu toggles, off by default: dash meter refills when you stop dashing, Exact Size within 1 cm counts as perfect (Far-off, Close, Perfect), Pac-Man shows the dots left instead of the size. Wall climbing no longer drops the ball at a ledge corner before its bottom clears the top (the cause of the 'pause then climb' and of failed climbs after a dash press). Exact Size records show Not Good, Almost or Great (guessed split). Still open: the 2 mm Time Attack gap (A133, now two data points), panting sprites and the puff of air (the tester offers to make them).
- **Camera: top down in Secret Lab and Space Colony, too close in City Square and Shopping Mall** (A152) [M]. Source checked again and no defect found (A152): one-sided test ported, wall swing rule ported. How often the ray is blocked is similar on every stage. Needs the exact spot in Secret Lab and Space Colony, and a try of the wide view option for City Square and Shopping Mall. Camera wall avoidance was read again from the disassembly (A112): constants confirmed, one open question about the swing axis, and it does not run in Extra stages.
- **Rolled up objects stick out too far** (A152, A167) [S]. Checked the converge against the source line by line: it matches, and it is slow in the original too (1.5% a frame at full speed, nothing when standing). New optional toggle makes objects sink in 4 times faster. Long objects like umbrellas still stick out by their own length.
- **Time Attack scores 2 mm low** (Tester 2026-11-25) [S]. Western Europe and Big City give 705 m 36 cm 0 mm here and 2 mm more in the original. Float32 accumulation was ruled out and the size and pickup formulas match the engine (A133); what is left is a constant 0.2 cm in diameter, about one 11 m object or a different start size. Needs a tester video of a full Time Attack clear or the original's object count per stage. Rechecked 2026-11-27: the engine's float exponent for the cube root is not it either.
- **Ibitsu leftovers** (A150) [M]. Left: a bot sweep on the stages not run yet, S005 in ray mode with the planner's drop links on (A147), a late-game S005 hit count on a very lumpy ball, the box assumptions for solid objects against the real model hit data (A150), and clearing Fly after a fast hit (A149).
- **Bot planner: overhangs and low objects** (A150) [M]. The bot stalls at a sloped overhang in S001 and now needs the wall climb for low objects, since solid objects are boxes the rays hit. The game is right here (A150); the planner is not.
- **The King's head in the in-game dialogs** (Tester 2026-11-25) [M]. The achievement and 1 minute left dialogs. The head on the briefing and result screens is done (A141). Game::facereq is set in MonoHit.cppi, but the code that reads it is not in the shipped sources and still has to be decoded (A93, A114, A141).
- **Safari and Firefox on Android checks** (Tester 2026-11-25) [S]. Audio unlock and zoom guard are in (A125). Firefox on Android flashes when dash is pressed over and over; cause not known.
- **Stage 2 (South American Ruins) wall climb check** (A79, A98, A110, A115) [S]. Tester says it cannot be finished. The bot stall was its own planner (A115); with wall climb in the planner it clears the stage in 649 s. Still unplayed by a person: roll at the 20 cm step near x = -530 and say if the climb feels doable.
- **Check the camera wall avoidance assumptions** (A112) [S]. The swing rule is from the binary: one ray, 10 + 75 degrees by how close the hit is, capped at 85 degrees, no easing. Still unconfirmed: where the ray starts, the swing axis, and what the blocked flag at +0x230 drives. Compare with a reference video of a camera against a wall.
- **Extra-stage result lines** (A104, A114, A158) [done]. The King judges the mini-game score with the binary's own thresholds (FUN_00041520). The achievement and unlock banners are built (A114).

### Bot runs

The path-planning bot clears a stage in code, with no person. Slow, and it plays worse than a human, so a loss here is a hint and not a verdict. Run with node tests/bot2.js S008.

- **Clear the 12 new stages with the bot** (A104, A115) [M]. Cleared so far: S009 (305 s), S015 (337 s, after the ledge link). S008 got to 195 cm (goal 186) but never caught its target TIMEHOP, which moves along a path and was at 98% of it with the ball 5 m up. S010, S012 and S013 had no result and still need a re-run with the new planner.
- **Bot clears for stages 4 to 6, and S002 inside the time limit** (A49, A59, A115) [M]. S002 is now cleared by the bot (649 s, over its 6 minute limit, A115): the stall at 46 cm was the planner not knowing wall climb. S004 to S006 still need a re-run with the new planner. The bot is slower than a person, so a late finish is a hint and not a verdict.
- **Bot baselines after the bounces** (A103, A108) [S]. With the wall and landing bounce: S001 309 s, S003 482 s, S009 305 s, S011 508 s, all won (before the landing bounce: S001 358 s, S003 416 s). S008, S010, S012 and S013 produced no result in the re-run and still need a look. The old bot test also had to be fixed to allow the ball to shrink when a hit sheds objects. Re-run all of them after any physics change.

### Blocked or still being decoded

Not in the shipped source files. Some can be pulled out of the compiled binary, which is how the physics table, the hop, the time limits, wall climb and the sound ids were found.

- **Decode the original album and score layout** (A55, A114) [M]. The Records and Collection screens use the real art but my own text layout. What the album shows per item (pictures, which items count), the score screen rows and the Shop (an in-app purchase page, left out on purpose) are not decoded. Entry points are FUN_00047ff0, FUN_000438f4, FUN_00043b98, FUN_0004d328 and FUN_0004f798; not decoded yet (A172).
- **Path start point** (A37) [S]. Path followers start at the beginning of their curve; a retry in the original may resume from the old value, which the code cannot prove. Needs a recording of a retry.
- **Menu layout and transitions** (A38 to A41) [M]. Button positions, timings and thumbnail order are mine. The art and text are the original’s. The layout code is in the binary. (The intro is now the original’s.) Not decoded yet (A172).
- **Pac-Man, Tekken and Galaga mini-games** (A93, A158, A160 to A163) [mostly done]. The three extra stages (S007, S014, S021) play as an Extra Stage button on each pack's stage screen, unlocked by the mini-game item (`?unlock=extra` on the stage screen opens them for testing). Done from the binary: Pac-Man (ghost maze walk, frightened state and eyes, the stun and drop, tunnel, scoring, clear rule, music and sounds), Tekken (item counts, trick scores, combos, the trick sequence and its sounds), Galaga (three stages, enemy entry, formation, dives, shots that knock items off, group bonuses, the score tiers, side-only control, the tractor beam with capture and rescue, the fixed camera, rolled so the player is at the bottom; `galliteral` in kam_opt gives the code's literal up vector). The Galaga stage banner is drawn and thrown dots bounce 8 times (timing and bounce values guessed, A166). The Tekken trick popup (one pop per 15 frame pulse, layout guessed) and the King's talk at the Galaga stage 2 and 3 hand-over are in (A168). Fixed: ghost, Pac-Man and Galaga models faced the wrong way (radians were passed where degrees were expected). Galaga has no music, as in the binary. Tekken now shows the six item counts that turn red at the goal (A169).

### Future ideas

Not part of this port. Parked here so they do not get lost.

- **I Love Katamari port** [L]. A second project, after this one. Same approach: pull the assets and tables, read the code, bot-test.

### Done

- Solid objects, forced reflection and the hit list, in the engine's terms (A150): small objects are hit by the same rays as the map using their bounding boxes, a forced reflection halves the speed on a wall hit and uses the speed ratio, any edge hit refuses a climb, and the hit list never exceeds 3 in bot runs up to a 245 cm ball, so its cap does not bite. Bot results with box objects are a little lower (S001 78 vs 130, S003 79 vs 85, S016 55 vs 59 picked), traced to the planner.
- Fast moves, wall climbs and the renderer, in the engine's own terms (A148, A149): a move of at least the radius per frame uses the five swept rays and forces the reflection, distort point 0 aims into the wall while climbing, and the unused ball stretch code is gone. The S005 ray stall was the bot's planner treating a cliff edge as a wall, not the game (A147).
- The engine's own hit handling is the default (A147, A148): ground and walls from the ray segments, sAdjustPosi, the hold-in-wall move nudge, distort points and the lump rock over a planted lump tip, the lump sound. ?hit=sphere brings back the old push. All tests pass, bots win stages 1, 3 and 18 in it.
- Ibitsu and ray hit port, stages 0 to 2 (A144 to A146): the 18 point distort table is read from the binary and confirmed by the game's pointer array, the one sided segment test (K.segHit) and the engine's ground and wall lists with the position correction (K.rayContacts) exist and are tested, but are not used by the movement yet.
- Ceilings and the undersides of slopes are walls (A143), from the engine's one test in gYm_KatamariMakeLandformNormal: the ball can no longer be squeezed through the thin leaning book of stage 1. ?ceil=off turns it off. This fixed the stage 1 bot stall (A137).
- Squeezed between walls (A142): 3 walls, two nearly opposed walls, or flicker between opposing walls sheds a little and a lump object, and half a handful after 15 frames, from sCheckHoldInWall.
- King screen blink (A141): the second King head picture (KinSKNG2) flickers over the King on the briefing and result screens, 16 frames off and 16 on, from FUN_00052b6c. Which half starts hidden is mine.
- Size gear in the corner (A140): both gears scale from the corner with progress (30% at the start, 100% at the goal) and pulse 5% in opposite phase every 24 frames, from FUN_00031568. The full size and which gear takes the plus sign are mine.
- Buried stuck objects (A123): objects whose far edge is inside a threshold between 0.38 R and 0.88 R (growing after 90 stuck) leave the ball: not drawn, not lumped, not shed. From FUN_000130cc. The field meanings are my reading; ?cull=off turns it off.
- Water (A139): the HIT_WAT layer of eight stages is exported and used the way the engine does. It has no collision or drag; it makes a ripple every 8 frames (the original GiFx02 ring, 30 frame life), the splash sound on the first contact while flying, and the HUD prince gets a snorkel head. The original has no 3D swim animation. Still to check by eye: ripple look and draw order (mine), the two leaning snorkel heads (mine).
- Owner decisions 2026-11-25: original behaviour stays the default with improvements as optional pause-menu toggles (extra minute on timed runs, quiet repeating sounds and wide view are built; cutouts and size to roll up are queued); Exact Size and Eternal HUD built; menu order follows the original (pack, stage, mode); water goes right after slopes and speed.
- Tester items built (2026-11-25): placement rotation signs fixed from resting tests, which turns pizzas, the lying trophy and tilted props (A136); camera ray one-sided like the engine (A134); Exact Size and Eternal HUD (A129); collection in all modes (A127); menu order pack, stage, mode (A128); mirrored viewer (A130); KD_BGM_01, 04 and 05 added with collection and result music and a sound test page (A132); area walls cannot be climbed (A126); 2 mm gap investigated (A133); `?view=wide` option (A135).
- Tester notes 2026-11-25 read (Discord log and the issues doc). Done from them: the ball rolled backwards (fixed, A124), Time Attack now plays the stage 0 track on every stage as the binary does, the unused new-area sound and toast are gone, iPad and Android audio unlock and page zoom guards (A125). 19 more items are queued under I can do now.
- Camera wall ray start confirmed to be the ball position (A112). Menu layout looked at: it is code (tweened objects with start and end positions per screen), not data, so an exact port is a per-screen decode of the menu range; the size of that job is now written in A38.
- Sound id triggers closed out: every call of the original sound player was listed. Ids 14, 26, 27 and 29 are never played (unused leftovers), id 20 is the camera pull back (already ported). The port's invented new-area sound and toast are removed because the original has neither.
- Unused stage fields (A91) traced to their readers in the binary: +0x44 has none, +0x48 / +0x4c (5 and 1000) scale the result screen picture, +0x54 is the fall height already used. The search turned up one real mechanic that is not ported (A123: stuck objects are hidden once deep in a growing ball when a kind has more than 90 stuck).
- END_COM ("Royal Rainbow!") now follows the goodbye on a win, as the original appends it to the same dialog (FUN_00033620 then FUN_0004014c); the banner object mechanics (1/30 per frame fades, dialog text engine, queued) are written down in A93.
- Real dash gesture ported from OujiDash.cppi: taps are strokes (14 frames apart at most), the 3rd starts a wheel spin, the 3 + wheelStrokes(size)th launches the dash at the spin speed, strokes stopping end it, a 240 frame stroking budget then 240 frames forbidden. All constants read (gf32DefaultOujiParam, OUJI_DASH_DURATION_TIME = 1 from the binary); steering ported whole from OujiCtrl4.cppi as readCtrl (pivots, spin by stick angle, angle-based turn, side and back zones with their speed ratios, push direction by stick angle); A120 resolved, A113 and A76 updated (A120b to d, A121, A122)
- Open guesses narrowed: the collision polygon kinds surveyed over all 18 stages (kind 2 is the full-height boundary wall, taken to be the no-climb attribute, which the sim now honours; kind 1 is a flat catch-all floor; P17b), the mirrored picture derived from the engine’s y-down space instead of only from mirrored text (P20), stairs and climbing checked against the shipped source (HitEdge is a fast-ball ceiling or side hit, not a stair rule; P19, A45). The test bot now intercepts flying objects such as TIMEHOP instead of chasing them, and its reach rule matches the engine pickup test
- Pickup test copied from the engine’s sCheckHitMono: a short ray from the ball centre toward the object’s origin against its box, with the half-size shortcut (A29); clip range from the first GRAPHICS pair and no fog anywhere (A52); placement sets and growth sizes per game mode from MP_INF (A119); the real dash gesture read from the source (A120)
- Sweep 3 of the guesses: the engine’s GL state read from the binary (culls back faces, alpha test not-equal-zero with blending, light ambient 0.5 and diffuse 1.0 from (42, -349, -29)) and used as the default lighting (A117); a nibble-order bug that garbled the ball, prince, shadow and some UI textures found and fixed by re-exporting 38 images (A118); A3, A4, A17 verified; only the map’s own models are loaded, S004 re-run: won in 506 s (A22)
- Ball core drawn at the engine’s display size and never stretched (A111); camera wall avoidance rule read from the binary (A112); back push and the turn constants checked against the source (A113)
- Zoom-out sizes checked against a tester’s list for all six areas: every size is a row in the stage’s camera table, so nothing to change (A110)
- Opening stories of all three packs played from the original script tables: sprites, timing, fades, speech balloons, music and the closing scroll, with a tap to skip (A107)
- Landing bounce from the engine (5 frame minimum flight, 0.55 up, 0.95 sideways, crumble from long falls) and the camera zoom echo with its real constants; the shrink flag turned out to be dead code (A108)
- Found and fixed a loader bug that kept all sound silent since 2026-11-06 (A109)
- All 18 playable stages load: Time Trip and Rolling Whopper data exported, pack picker, pack-aware King text and result lines, per-stage music and catch sounds from the binary (A50, A104, A105)
- Wall angle (66.6 degrees, not 0.7) and the wall bounce ported from the engine (A103)
- Camera follow decoded and ported: rows, 32-frame moves, instant heading, step sound (A102)
- MONO_PARAM traced end to end: three live fields, all used; the other ten are never read by the game (A100)
- Wall climb ported from the engine’s state machine and parameter struct (A79, A98)
- Moving objects knock the ball; the crumble throw speed corrected from 0.98 to the MONO_PARAM 1.63 (A100)
- Sounds from the engine ids: pickup, catch loops, crumble, crush, landing, spin, dash, brake, U-turn, end whistle, 30-second tick (A53, A99, A101, A94)
- Path followers use the engine’s B-spline and look-at facing; tilted props use the loader’s rotation order (A35, A36, A96, A97)
- Time limits, Exact Size targets, result rules, end dialogs, pause confirmations and Eternal finish from the files and binary (A90 to A94)
- Object names, pause menu and labels in six languages, with a picker on the title screen (A77, A95)
- Catch size from each model’s stored box, speed table decoded (brake and acceleration were swapped), real drag, stick curve, brake rule and 30 Hz step (A27, A71, A78)
- Crumble and converge from the source: 75 degree launch, table speed, 0.2 rad spin, thrown objects can be caught again (A65, A80)
- Prince U-turn hop from the binary (12 to 20 frames by size), resting distance from the speed table, camera field of view and facing (A66, A89)
- Each mode loads its own object layout; stages 2 to 6 loaded and cleared by the bot (A44, A82)
- Fall recovery to the start point, lumpy ball from the original shape points, lumps lift the ball, move-turn momentum (A56, A64, A76)
- Menus and UI: pause menu with bug report copy, lighting and texture settings, best times on tiles, opening story, flip-book walk cycles, Exact Size with the King’s lines
- Spinner under 2 seconds on stage load and restart, dash speed lines, leaning prince, ball dust, original timer and item tag, size text like 4m02cm8mm
- Hallway pop-in fix: objects grow in and the draw distance is longer (A51, A52)
- Audio cut from 33 MB to 9 MB (AAC), title music 8 MB to 0.6 MB
- Records and Collection screens from the original art, achievement and Extra item banners from the pickup rules in MonoHit.cppi (A114); build_all.py re-run on a clean folder with identical output (C4)
- Ghidra set up on the app binary, with the physics table in tools/kparam.json; export tools take arguments and chain through build_all.py

## For testers

- Esc, P, or the Pause button opens the pause menu. "Bug report" copies the stage, mode, time, size, position, and browser. Paste it into a message and say what went wrong.
- "Catch size" in the pause menu switches between the engine formula (default) and the old guess (A48, A73, A78).
- Stage select now starts with a pack picker. Stages 2 to 6 of the first pack are flagged "rough", the other packs "untested". Time limits, Exact Size targets and the King's result rules now come from the original's data (A90 to A92).
- Best times and sizes are saved in your browser only.
- Pause menu has the optional improvements (see Design policy). Everything else follows the original.
- Exact Size and Eternal show no timer. Exact Size also hides the size. Both have a stop button under the gauge, and the pause menu has the original's stop options.
- Menu order is pack, stage, then mode, as in the original (A128).
- Music: open `soundtest.html` and play the tracks. Please tell me which file is Overture I, Walking On A Star, Fugue #7777 and Lovely Angel, and which screen each belongs to. Currently the title and menus play KD_BGM_00, the collection KD_BGM_05, the result screen KD_BGM_04, the opening story KD_BGM_06.
- Please check against the original: pizzas and the trophy row (rotation fix, A136), Secret Lab and Space Colony camera (A134), and whether `?view=wide` fixes the too-close view in City Square and Shopping Mall.
- Water is in (A139) on six playable stages: North African Streets (S004), the S005 and S006 stages, S010, Discovery Age Port Town (S012), S013 and Big City (S020). Roll or drop onto water: ripples appear under the ball, there is a splash sound if you were in the air, and the prince in the corner gets a snorkel. There is no slowdown or sinking, as in the original. Please check how the ripple looks against your memory of the original (size, softness, timing).
- Round 1 tester feedback (2026-12-09) is triaged in A173: parity fixes first, enhancements apart.
