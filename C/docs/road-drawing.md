# Road Drawing Technique

## Overview

The road is drawn bottom-up, one scanline at a time, for the lower 128-pixel
playfield. The Spectrum has no time to do perspective division per scanline, so
the game does it once per frame, ahead of drawing. It turns the map data into
tables of screen positions (using integer multiplication by bit-shift
accumulation, 6 conditional adds) and the drawing code then only looks things up
and fills memory. Nothing is calculated during the scanline rendering itself.

This document describes the stages in the order they run each frame. For the
internals of `draw_road` itself see `draw-road-internals.md`.

---

## The Road Buffer

`road_buffer[256]` is a circular 256-byte array. A wrapping offset pointer
advances one slot per frame. The buffer holds a 21-slot history of map data,
laid out in six parallel bands of 32 bytes each. The offsets are relative to
the moving pointer (`roadbufptr`, see `ROADBUF_FWD2PTR`) and wrap modulo 256,
so no band sits at a fixed address. The 64 bytes from pointer+192 to
pointer+255 belong to no band.

| Offset  | Contents              |
| ------- | --------------------- |
| 0–31    | Curvature             |
| 32–63   | Height                |
| 64–95   | Lane configuration    |
| 96–127  | Right-side object IDs |
| 128–159 | Left-side object IDs  |
| 160–191 | Hazard slots          |

Each slot is one row of road. Older slots are further away, and the rows scroll
towards the player as the pointer advances.

---

## Step 1: Per-Frame Preprocessing

Three routines run before any pixel is drawn.

### `build_height_table` → `state->height_table[1..21]`

Reads 21 height bytes from the road buffer. It indexes a row of
`persp_y_scale[8][22]` (an 8×22 perspective scale table) using `fast_counter`,
and multiplies each height delta by the scale factor for its slot. The result is
a 21-entry table of screen Y positions, one per distance slot. A clamped copy
(a running minimum) goes into `state->clamped_heights`.

### `build_curve_table` → `state->xpos.right` (right edge) + `state->xpos.left` (left edge)

Reads 20 curvature bytes from the road buffer and accumulates them through
`bend_table[32+96]`, a precomputed horizontal deflection curve in two parts: an
outward sub-region (the first 32 entries) and an inward sub-region
(`inward_bend_table`, the upper 96 entries). The accumulated bend is weighted by
a `persp_x_scale_right`/`persp_x_delta_left` perspective row, again selected by
`fast_counter`.

The output is two 21-entry tables of 16-bit horizontal positions, one for each
road edge. They are written from the far end backwards using a Z80 SP-push
trick. A second pass adds a fixed offset to produce the left-edge table. For a
forked road the routine runs twice with inverted curvature, giving the position
of each fork.

### `scroll_horizon`

Advances `dr.horizon_x_scroll` (0–19 cycles) and updates the vertical incline
state, so that the backdrop scrolls at the correct speed.

---

## Step 2: `draw_road`

`draw_road` reads the lanes byte for the current slot to find the road
configuration (2-lane, 3-lane, 4-lane, tunnel, dirt track or fork). It sets a
chain of callback pointers and self-modifying state to match, then works from
the bottom of the screen up to the horizon.

### For each scanline

1. Read the right-edge and left-edge X positions from the prebuilt tables.
2. Divide the 32-byte scanline into three zones: left verge, road surface and
   right verge. Each zone's width is expressed in 2-byte units (0–15).
3. Fill the zones with fall-through `switch` statements that imitate the Z80
   SP-push trick. Each case writes one word (2 bytes) and falls into the next,
   so entering at `case N` writes exactly `15-N` words. This fills the screen
   right-to-left in one pass without a loop.
   - Verge: the fill byte starts as `_X_X_X_X` (chequerboard) or `________`
     (blank), chosen by bit 1 of the road buffer position, so the stripes
     scroll as the road advances. It is rotated left one bit each scanline,
     so the chequerboard alternates phase row by row. At every other
     height-table step it is XORed with `0x55`, which swaps chequerboard and
     blank to produce the kerb stripes.
   - Road surface: zero (blank tarmac).
4. Overlay the road edge markings and lane dashes by AND-OR masking from small
   prebuilt bitmaps in the `$E4xx` `edge_markings` page, placed using the
   `$E8xx`–`$ECxx` xpos tables. The edge thickness thins
   with distance through a self-modifying counter (`dr.edge_thickness`, $C6D8).

### At the horizon

Once the road reaches the horizon, the remaining rows are filled in two ways:

- **Backdrop.** The source is either the raw stage bitmap or the
  nibble-pre-shifted copy, chosen by whether `dr.horizon_x_scroll` is odd or
  even. A jump table cuts into a fixed 21-byte copy loop to apply the scroll
  offset.
- **Sky.** Rows above the backdrop are filled with zero (or `$FFFF` all-white
  in a tunnel).

---

## Step 3: Object Pass (`draw_scene_objects`)

After the road is painted, a second pass walks the same 21 distance slots:

- It increments `state->height_table` and `state->clamped_heights` by 32 each
  (advancing the frame).
- For each slot it reads the right-side and left-side object IDs from the road
  buffer and dispatches to a stage-specific handler (tree, bush, lamp, sign,
  tunnel light and so on). The handler receives the slot's Y position from
  `state->height_table` and X position from `state->xpos.centre`.
- It also triggers hazard arrows, smoke/dust, the tunnel overlay and the
  helicopter.
