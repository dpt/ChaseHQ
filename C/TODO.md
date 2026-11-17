# TODO

- Docs: open questions flagged by the Tanenbaum explainer pass
  - `lane-transitions-3lto2l-3rto2m.md`: `(L_lane_flags & 0xB0) == 0x30` mask
    also catches `0x3D`; text says narrow it, code block doesn't
  - `stretchy-objects.md`: call tree says `plot_masked_sprite()`, text says
    `plot_sprite()`/`plot_sprite_flipped()`; "road drawing repeats pixel rows"
    vs per-scanline xpos fills
  - `draw-road-internals.md`: `dr_dispatch` filled/unfilled paths differ
    between prose and summary diagram; is `stripe_xor_base` related to
    `edge_graphic_offset`?
  - `road-drawing.md`: bytes 192-255 of the 256-byte road buffer undocumented;
    verge `_X_X_X_X` pattern vs XOR `0x55` in the internals doc
  - `translation-pitfalls.md`: #17 `stages[]` mapping predates stage 6 / index
    7; #8 second `advance_hazard` fix (`C_dist > 255`) doesn't match the bug;
    #25/#38 "(uncommitted)" and #2 missing hashes; check the new #3 Rule line
  - `translation-principles.md`: "use `int` locals" conflicts with `u8`/`s8`
    practice; `switch`-like decrement sequences left as open question
  - `scale_curvature_or_height` (`$CDD6`) rounding: `facts.md` says one
    `>> 2`, `translation-check-build_height_table.md` says four shifts
  - `facts.md`: verify turbo refill between stages, wrong-fork 60->95 speed and
    bonus, stage-clear bonus address, 153 `(SM)` fields count
  - `stage-format.md`: unclear tunnel lanes line (bit 6 set, bit 7 clear);
    mention `stage6` test stage?
  - `stage-text-format.md`: two "28 of 30" counts may measure different things
  - Line-number refs in docs go stale; cite function names instead?

- Finish zxgame branch work (just merging?)
- Bug: 48K mode drum timing is off (lack of interrupts?). The end screen's
  copy of the engine (`es_playdrum_go`, bank 7) has the same gap
- Timing: Properly calibrate the game against the original (needs emulator T-state recording)
- Graphics import/export still needs work
- Explore Optimisations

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
