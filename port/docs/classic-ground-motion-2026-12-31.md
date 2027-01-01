# Classic Physics: grounded movement calculation

The first isolated calculation is in `hal/classic_ground_motion.h`. It uses
N64 speed and angle units and covers walking acceleration, slow floors,
quicksand target scaling, speed limiting and facing direction. The reference
is the CC0 n64decomp/sm64 revision
`9921382a68bb0c865e5e45eb594d9c64db59b1af`, specifically
`src/game/mario_actions_moving.c` and its `update_walking_speed` function.

The local differential check compiles the pinned reference with a no-op slope
callback and compares 100,000 deterministic inputs with the new calculation.
All speeds and facing angles matched. The normal CTest smoke test covers
wraparound, slow floors, quicksand and acceleration limits.

This calculation is not yet connected to gameplay. The DS and N64 coordinate
systems, timing, input magnitudes and action states need a verified adapter.
Slope acceleration, moving sand, wind, braking, airborne and swimming actions,
and collision behavior remain to be implemented and tested. No setting is
shown until the actual movement path is ready.

The eventual adapter must apply only to Mario. Yoshi, Luigi and Wario retain
their original DS behavior. Switch modes only at a safe idle boundary.
