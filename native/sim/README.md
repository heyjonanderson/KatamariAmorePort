The ball physics (`sim.js`) in C, piece by piece. Each file is a small program that takes calls on stdin, so it can be compared with the JavaScript on random input. All of these pass (300 to 1,800 calls each; the mesh pieces on John's Room and Port Town).

- `math.c` matrices, view angles, sphere volume, table lookup (its `diamFromVol` still uses `pow`, from before A233: use `size.c`)
- `spline.c` paths of moving objects
- `ground.c` height of the ground
- `walls.c` pushing the ball out of walls, ramps, and ceilings
- `rayhit.c` rays for the camera
- `sticks.c` the two sticks to push, turn, and direction
- `size.c` ball size from volume, with the engine's own power function
- `box.c` solid objects as boxes, and the pickup test

Next: the segment test, then the state (`create`, `step`) that joins them into one library. Written by the local model, checked and fixed here.
