# TODO

- Bug: 48K mode drum timing is off (lack of interrupts?). The end screen's
  copy of the engine (`es_playdrum_go`, bank 7) has the same gap
- Timing: Properly calibrate the game against the original (needs emulator T-state recording)
- Graphics import/export still needs work
- Explore Optimisations. Measured 2026-11-17: a full game frame
  (`chq_test_game_frame`, sprites and screen copy included) takes about 4.5 us
  on Apple silicon, so the desktop build is idle about 94% of the time even at
  `-speed 1000`. Only slow RISC OS hardware would benefit. Self-time
  hotspots: `draw_road` 28%, `build_curve_table_fill` 9%, memset 8%, masked
  sprite plotting about 10%, memmove 6%, `animate_hero_car` 5%

- Implement RISC OS sound support.
- RO build could disable libpng/libjpeg when using DPTLib.


## FOR WRITEUP / NOTES

- New video
- Document the game from start until its first frame is built
- Also it omits unneeded ops - it should be efficient (but nowhere near the
  original)
- Document how functions are created from source Z80
- Add deep dives for each area of the game
- Discuss black screen edges and overdraw
- Claude on medium effort + advisor notes
- Example: creating a whole new stage + backporting to Speccy

https://en.wikipedia.org/wiki/Muntzing
