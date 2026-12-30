# CLAUDE.md

This file provides guidance to Claude Code (claude.ai/code) when working with
code in this repository.

## Project Overview

This is a disassembly and C port of the ZX Spectrum 128K game "Chase H.Q." by
Ocean Software. The project has two parallel strands: reverse engineering via
SkoolKit, and a faithful C reimplementation of the game logic.

Known rough edges are tracked in `C/TODO.md` — check it before assuming an
issue is new.

## Building

### Stage data converter

`C/scripts/convert_stage.py` turns a bank skool file into a C stage data
skeleton. See `C/docs/convert-stage.md` for full usage, options and what
requires manual completion afterwards. The `convert_stages` CMake target in
`C/CMakeLists.txt` drives it for stages 2-5, writing to
`<build>/convert_stages/`.

**Never redirect its output over a committed `Stage{2-5}Data.c`.** The output
is a skeleton that does not compile, and the committed files contain
hand-completion the script cannot reproduce. It is for scaffolding a new stage
only; edit existing stage data by hand.

### Road map text format

`C/scripts/stage_compile.py` compiles a `.map` text table (one row per slice of
road, the six map streams as columns) to C map arrays, and decompiles committed
`Stage*Data.c` arrays back to that table. See `C/docs/stage-text-format.md`;
`C/maps/stage1.map` is the worked example. It writes a fragment to stdout for
hand-pasting and has no CMake target.

### Disassembly (Speccy/ directory)

```bash
make pristine    # Create pristine snapshot
make skool       # Generate skool file from control file + snapshot
make asm         # Build assembly listing
make tap         # Build TAP file for emulator
make z80         # Build Z80 snapshot
make ctl         # Rebuild control file from skool
make commit      # Commit changes back to control file
```

### RISC OS

The RISC OS app is `C/apps/riscos/!ChaseHQ`: the ChaseHQ app bundle around
ZXGame's RISC OS host (`hosts/riscos`). Cross-compile it with GCCSDK, from `C/`:

```bash
docker run -it --rm -v "$PWD:/work" -w /work riscosdotinfo/riscos-gccsdk-4.7:latest ./riscos-ci-build.sh
```

This installs the app to `build-riscos/install/Apps/Games/!ChaseHQ`. The `riscos`
CI job then zips it with `rozipfile`.

### C implementation (C/ directory)

CMake is the canonical build system. SDL3 is required for the `ChaseHQ` app
target; configuring without it still builds `ChaseHQ_Tests`. The SDL3 front-end
and its CRT effect come from ZXGame (`hosts/sdl3`), which takes the effect from
DPTLib. On Linux, `glslangValidator` (package `glslang-tools` on Debian/Ubuntu)
is needed to compile that effect's shaders to SPIR-V at build time; without it
the `ChaseHQ` target still builds, just with the plain renderer only.

```bash
# From C/
cmake -S . -B cmake-build-debug -DCMAKE_BUILD_TYPE=Debug
cmake --build cmake-build-debug
./cmake-build-debug/ChaseHQ
```

Formatting uses clang-format via CMake:

```bash
# From C/
cmake --build cmake-build-debug --target format
```

A unit test binary exists alongside the main build:

```bash
# From C/
cmake --build cmake-build-debug --target ChaseHQ_Tests
./cmake-build-debug/ChaseHQ_Tests
```

Tests live in `C/Tests/` (`UnitTest.c`). They are built with `-DCHQ_TESTS`,
which compiles in thin wrappers at the bottom of `ChaseHQ/Engine/Main.c` (inside
`#ifdef CHQ_TESTS`) that expose static functions for direct testing.
Declarations for those wrappers live in `C/libraries/ChaseHQ/Engine/Tests.h`.
When adding a new test hook, add the wrapper to `Main.c` and declare it in
`Tests.h`.

## C Implementation Architecture

### Source layout

- `C/include/ChaseHQ/`: public headers — `ChaseHQ.h` (the `chq_*` API) and
  `GameOps.h` (`chq_game_ops`, the game as ZXGame front-ends see it)
- `C/libraries/ChaseHQ/`: sources and internal-only headers
  - `Engine/`: game code (`Main.c`, `Bank3.c`, `Bank3.h`, `Bank3State.h`,
    `Bank7.c`, `Bank7.h`, `Bank7State.h`, `Create.c`, `GameOps.c`, `State.h`,
    `Internal.h`, `Tests.h`, `Types.h`)
  - `Data/`: read-only stage/sound tables (`Stages.*`, `Stage{1-6}Data.*`,
    `CommonData.*`, `SoundSamples.*`, `LoadingScreen.*`)
- `C/apps/{sdl3,macos,riscos}/` and `C/Tests/`: app entry points and the test
  driver, not modules themselves
- ZXGame (fetched by CMake from `github.com/dpt/ZXGame`, sources under
  `<build>/_deps/zxgame-src/`): the virtual Spectrum (`src/ZXSpectrum/`), its
  headers (`include/C99/Types.h`, `include/ZXSpectrum/*.h` including
  `Pixels.h`, `include/ZXGame/Game.h`) and the front-ends (`hosts/sdl3`,
  `hosts/macos`, `hosts/riscos`, `hosts/headless`, `hosts/windows`)

### Entry point and lifecycle

`C/apps/sdl3/Main.c` is one line: it hands `chq_game_ops` to
`zxgame_sdl3_main()`. ZXGame's SDL3 host (`hosts/sdl3/SDLHost.c`) owns the
window and a dedicated game thread. The runtime lifecycle is:

```
chq_create → chq_start (blocks via longjmp until quit signal) → chq_stop → chq_destroy
```

`chq_start()` calls `bootstrap()` which runs the internal game loop via
`longjmp` until a quit signal arrives.

### Layers

- **Host** (ZXGame `hosts/*`): window, event loop, audio and border; drives the
  game through `chq_game_ops` (`C/libraries/ChaseHQ/Engine/GameOps.c`)
- **ZX emulation facade** (ZXGame `src/ZXSpectrum/`, `ZXSpectrum/Spectrum.h`):
  exposes `in`/`out`/`draw`/`stamp`/`sleep`/`logtime` callbacks; game code
  never calls SDL directly
- **Game** (`C/libraries/ChaseHQ/Engine/Main.c`): translation-oriented, heavily
  commented with Z80 addresses — title-screen code lives in `Bank3.c` and the
  128K end screen in `Bank7.c`, not `Main.c`
- **State** (`C/libraries/ChaseHQ/Engine/State.h`): `struct chqstate` — the
  single source of mutable game state, fields ordered by original Z80 memory
  addresses
- **Stage data** (`C/libraries/ChaseHQ/Data/Stages.h`, `Stage{1-6}Data.*`,
  `CommonData.*`): read-only game tables consumed by game logic

### Data flow

- **Rendering**: game mutates `state->speccy->screen` and reports dirty boxes
  via `draw` → `zxh_draw_handler` in `SDLHost.c` records them → the main loop
  calls `zxspectrum_claim_screen` → SDL texture update. Only reported boxes
  are redrawn, so a write without a covering `draw` stays invisible
- **Input**: SDL keys → `zxkeyset_t`/`zxkempston_t` → `zxh_key_handler` →
  Spectrum IN ports (`port_KEYBOARD_*`, `port_KEMPSTON_JOYSTICK`)
- **Audio/border**: beeper and AY writes go through `out`, timestamped by
  `logtime`; the hooks (`play_regular_sfx_hook`, `play_engine_sfx_hook`,
  `play_speech_hook`) give sample-accurate playback. The host draws the border
  from `port_BORDER_EAR_MIC` writes

### Stage status

Six per-stage data structs exist (`stage1`–`stage6`), each with its own
`.c`/`.h` pair in `C/libraries/ChaseHQ/Data/`. `Stages.c` maps them into the
`stages[]` array, which `load_stage` indexes as `stages[wanted - 1]`: index 0 =
`stage1` … 4 = `stage5`, then `stage6` (test builds only), then a final
`stage5` entry for the end-sequence reload.
Per-stage road layouts, objects, and sprites are present for all six stages.
`stage6` is a port-added test level: it is compiled in and mapped only when the
`CHQ_ENABLE_TEST_STAGE` CMake option is ON (default OFF).

## Coding Conventions

- **Types**: use `u8`, `u16`, `s8`, `s16` from ZXGame's `C99/Types.h` in game
  and state code
- **State**: never introduce globals; pass and mutate `chqstate_t *state`
  throughout
- **`(SM)` fields**: each field annotated `(SM)` in `chqstate` corresponds to a
  Z80 self-modifying instruction at the given address — these are
  correctness-critical; do not remove or rename carelessly
- **`Conv:` comments**: mark where the C version intentionally diverges from a
  direct Z80 translation; preserve them
- **Address semantics**: macros like `ADDRTOSCREEN`, `BACKBUFTOOFFSET`,
  `ROADBUFPTR` are correctness-critical
- **Data-table headers**: every data table declared in a `Data/*.h` header must
  be `extern`. Without it the declaration is a tentative definition and each
  including translation unit emits its own copy; the Debug build's
  AddressSanitizer then fails to link with hundreds of
  `multiple definition of __odr_asan.<table>` errors. macOS/clang tolerates the
  omission, so this only shows up on GCC in CI
- **Bitmap data**: write graphics bytes as `Pixels.h` pixel-art macros, never
  hex (see below)
- **Code references in docs**: cite a function name plus an approximate line
  delta from its first line, e.g. `draw_road_lanes_change()+260`, never a bare
  `Main.c:NNNNN` line number — absolute line numbers go stale with every edit
- **Formatting**: K&R style, 2-space indent, 80 columns, pointer aligned to name
  (`.clang-format`)
- **C standard**: Target C89/C90. Avoid C99 constructs: no compound literals
  `(T){…}`, no VLAs, no in-loop declarations (`for (int i = …)`). Single-line
  `//` comments and `<stdint.h>` types are accepted as widely-supported
  extensions.

### Pixel-art bitmap data (`Pixels.h`)

ZXGame's `ZXSpectrum/Pixels.h` defines 256 macros, one per byte value, named
after the bit pattern that byte draws: `X` for a set pixel, `_` for a clear one,
always eight characters wide.

```c
#define ________   (0)
#define X___XX__ (140)
#define XXXXXXXX (255)
```

Every graphics table in `C/libraries/ChaseHQ/Data/` is written with these macros
rather than hex, so the sprite is legible in the source. Bytes are laid out one
row per source line, which makes the shape visible directly:

```c
  ________, _XXX____, _______X, _X_XXX__,
  ________, _XXX_XX_, _______X, _X__XX__,
  X_______, __XX___X, _______X, X___XX__,
```

Rules:

- New or edited bitmap data uses the macros. Hex bytes in a graphics table are a
  defect, even when correct — they defeat the point of the convention.
- Keep one bitmap row per source line. clang-format would reflow it, so each
  data file opens its tables with a `// clang-format off` marker — keep new
  tables inside that region.
- The macros are plain integer constants, so they are equally valid in mask,
  attribute and non-graphics tables. Only use them where the byte really is a
  pixel row; elsewhere they mislead.
- `C/scripts/convert_stage.py` emits these names automatically when it converts
  a bank skool file (see `C/docs/convert-stage.md`).

### Variable naming in Z80 translations

This C code is a model of a Z80 program, written to educate. Each C variable
represents an individual register use, named after the register it came from.
Variable names deliberately include the register name to make it easy to
cross-reference the C code against the disassembly when debugging.

All local variables in translated functions must follow this pattern:

- **Name**: `RegisterName_description` — the Z80 register that held the value
  (e.g. `A_prev_height`, `C_acc`, `HLbackdrop`, `DEscr`). Use the full pair name
  (`HL`, `DE`, `BC`) when the variable represents a 16-bit quantity. Use a plain
  noun when there is no single source register (e.g. `carry`).
- **Placement**: declare all variables at the top of their scope, one per line,
  before any statements. Never combine declaration with initialisation in the
  same line.
- **Order**: ordered by first use, top to bottom.
- **Comment**: each declaration ends with a brief comment: intent first, then
  `(was X)` to record the Z80 register. Example:

```c
int        D;                  /* screen address high byte (was D) */
int        A_col;              /* backdrop source column; reset per row (was A') */
const u8  *HLbackdrop;         /* pointer to first byte of the current backdrop row (was HL) */
```

### Modelling EXX / EX AF,AF' (register banking)

The `EXX` instruction swaps main BC/DE/HL with their shadow (BC'/DE'/HL') and
`EX AF,AF'` swaps A and F with A' and F'. In C we **ignore the swap itself**:
the main-register variables are left unchanged. Instead, at the `// EXX` (or
`// EX AF,AF'`) comment, we assign the shadow-side variables from the main-side
variables to record what the Z80 banked into shadow:

```c
// EXX - bank ($xxxx)
HLdash = HL;   /* HL → HL' */
DEdash = DE;   /* DE → DE' */
```

When a second `EXX` restores the main registers from shadow (an "unbank"), the
same pattern applies in reverse — main-register variables are assigned from the
shadow variables that hold the banked values. The key points:

- Shadow variables (`HLdash`, `DEdash`, `BCdash`, `Adash`, `Aflip`, …) are a
  separate set; they are declared at the top of scope like any other variable.
- The `// EXX` comment marks exactly where the banking occurs; the assignment
  lines immediately follow it.
- Because we ignore the swap direction for main registers, a main variable like
  `HL` may appear to retain its old value past an EXX — that is intentional.
  Only the shadow side needs updating at each EXX point.

## High Quality Functions

A high quality translated function satisfies all of the following criteria. See
`C/docs/function_comment_template_example.c` for a worked example.

1. **Correct translation** — behaviour matches the original Z80 precisely,
   verified against the skool.
2. **Well-named function** — the name describes what it does, not where it lives
   (e.g. `draw_road_stripe`, not `sub_C5A0`).
3. **Well-named variables, labels, and constants** — locals follow the
   `RegisterName_description` pattern; labels use plain English (`dt_exit`, not
   `label_1`); magic numbers are replaced by named constants.
4. **Documented variables** — every local variable declaration carries a
   `/* intent (was X) */` comment. All declarations appear at the top of the
   outermost scope block (never inside an inner `if`/`for`/etc.), one per line,
   and are ordered by first use within the function.
5. **Has a prologue** — the function is preceded by a `/** ... */` Doxygen
   block.
6. **Prologue has a description** — the first line gives the Z80 address and
   function name; a following paragraph describes what the function does and any
   important context.
7. **Prologue documents parameters** — each parameter has a `\param[in]` (or
   `[out]`/`[in,out]`) line; include the originating Z80 register in parentheses
   where applicable.
8. **Conv: comments** — every deliberate departure from a literal Z80
   translation is marked `// Conv: ...` explaining what changed and why.

## Verifying translations

When a C translation looks wrong or a variable appears uninitialised, consult
the skool file (`Speccy/ChaseHQ-128K.skool` or the
`Speccy/ChaseHQ-128K-bank-{1,3,4,6,7}.skool` bank files). The skool is the
authoritative disassembly. Pay particular attention to:

- Which register holds what value at each Z80 address — registers are reused and
  a "was B" comment tells you the register name, not which logical value it held
  at that moment.
- `EX AF,AF'` / `EXX` banking: a value banked before a branch may arrive at a
  label with a different register than you expect. Be especially careful when a
  shadow register is used as a shuttle (e.g. `EX AF,AF'` passes a value through
  A' so that the main A can hold something else on the other side of a block).
  The two sides of the exchange hold logically different values even though both
  are named `A`.
- Self-modifying instructions (`SM $xxxx` annotations in `chqstate`): these are
  the C equivalent of Z80 code patching itself at runtime.
- **Pointer arithmetic writes are invisible to literal-address grep.** A
  `LD (HL),A` after `INC L` (or `INC HL`, `ADD HL,DE`, etc.) will not appear in
  search results for that address. When "nothing writes `$XXXX`" from a grep,
  check whether any loop or sequence advances a pointer past the end of a named
  table and lands on the target. The `build_height_table` write to `$E34C` is a
  worked example.

## Common translation bugs

See `C/docs/translation-pitfalls.md` for the full catalogue with commit
references. The most frequently recurring mistakes:

**Signed/unsigned type mismatch** — use `s8` (not `u8`) whenever the Z80 treats
a byte as signed: subtraction can underflow, or a `JP M`/`JP P` branches on the
result. A `u8` variable can never be `< 0`, so `if (X < 0)` on `u8` is always
false and the negative-direction branch is dead code. When in doubt, check
whether the Z80 sets the Sign flag on this value.

**Stale register / wrong variable** — Z80 reuses A (and others) for different
logical values within one function. Give each logical value its own C name
(`Aheight_diff`, not just `A`) and reference it at all sites where the original
register is still in scope. Using the generic name after it has been overwritten
is a silent bug.

**Missing SM field initialisation** — every `(SM)` field added to `chqstate_t`
must also be initialised in `chq_initialise` in `Create.c`. Zero from `calloc`
is not always the correct default.

**Pointer arithmetic direction** — Z80 SP decrements on PUSH; `SUB $20`
subtracts (not adds) 32; `JR NC` skips on _no_ carry (i.e. the no-borrow
branch). Confirm the direction before translating any backbuffer or
screen-pointer arithmetic.

**Pointer type → element stride** — Z80 `LD A,(HL)` is always a byte load. The C
pointer must be `u8*`. A `u16*` pointer doubles the offset and reads out of
bounds.

**Accumulate vs. assign** — `ADD A,IXl; LD IXl,A` accumulates A into IXl across
iterations. The C translation must keep a running sum; a bare `IXl = A`
(overwrite) discards the accumulated value.

**Borrow detection via bit 7** — `(result & 0x80)` only reliably detects borrow
when the difference fits in −128..+127. For differences above 128 the u8 wraps
and bit 7 is wrong. Use a direct comparison instead: `if (a <= b)` rather than
`if ((a - b) & 0x80)`.

**Macro used as expression** — a macro defined as a pure expression
(`((base)[...])`) is a no-op when used as a statement. Mutating macros must
assign back to their argument: `((ptr) = ...)`.

**`JR NZ` / `JR Z` branch direction** — `JR NZ, label` skips _to_ label when
non-zero, so the fallthrough code runs when zero. Translate as
`if (reg == 0) { ... }`, not `if (reg != 0) { ... }`. Getting this backwards
produces dead code on one branch and spurious execution on the other
(`update_road_level` jump launch: `if (Ay_offset)` → `if (!Ay_offset)`).

**SBC carry chain** — Z80 `SBC HL,DE` takes carry as borrow input. A sequence of
two `SBC` instructions means the carry from the first feeds the second. In C,
update `carry` after every subtraction that feeds a subsequent `if (carry)`
test; the C variable never propagates automatically between statements.

**`INC A; INC A; JP NZ` loop** — terminates when A wraps (u8) to zero, not when
it decrements to zero. Use `do { … A += 2; } while (A != 0)` with `u8 A`. Never
add `--A` to the condition; that turns a +2 step into a net +1 step and doubles
the iteration count.

**`LD A,E` swap before computation** — when the Z80 does `LD A,E` just before a
processing block, it is using the _old_ E value as the working quantity, not
whatever A currently holds. Identify which logical value the block operates on
and use that C variable throughout.

**`LD SP,HL; PUSH × N` backward fill** — `PUSH` decrements SP before writing, so
N pushes fill 2N bytes _before_ the pointer, not after it. In C:
`memset(ptr − 2*N, value, 2*N)`, not `memset(ptr, …)`. When the Z80 uses
`JP (IX)` to enter a PUSH chain at position `start` (variable-N), compute
`n = max − start` then `memset(ptr − 2*n, value, 2*n)` — no switch needed (see
pitfall #21).

**`LD SP,HL; POP × N` sprite copy** — the Z80 uses SP = bitmap source and POP to
load sprite bytes two at a time. When bytes are written verbatim (no mask, no
flip table), the C equivalent is `memcpy(dst, src, n)` where n is derived from
the jump-table entry index. Masked or flipped sprites are not candidates (see
pitfall #21).

**`JP M` / `JP P` as conditional skip, not loop** — `JP M, addr` jumps _forward_
to `addr` when the Sign flag is set (result negative). A sequence of two CALLs
linked by `JP M` is two sequential operations with a conditional skip over the
first, not a loop. Translating it as `for(;;)` produces an infinite loop when
the skipped call's row-count is 0 (`draw_object_clipped` `$9404–$941D`).

**`Conv: NOT a loop` — verify back-edges before annotating** — before writing a
`Conv: NOT a loop` comment, grep the skool for every `JP`, `JR`, and `DJNZ` that
targets an address inside the block. A single unconditional back-jump makes the
block a genuine loop regardless of how sequential the surrounding code looks.
`draw_object_clipped` `$9417 JP $9404` was missed this way; the block is
structurally identical to the adjacent masked-rows loop (see pitfall #20).

**`JR Z` + `JR NC` two-exit sequence — combined condition is `<= 0`** — when
`SUB C` is followed by `JR Z,exit` (clamp to 1 on zero) then `JR NC,keep` (keep
value when positive), the block that falls through runs only when the result is
negative. Together the two exits mean clamp when result ≤ 0. Translating as
`if ((s8)Avertical < 0)` drops the zero case (`draw_stretchy_object_common`
`$9220–$9222`). Fix: `if (Avertical <= 0)` (see pitfall #8).

**`DEC HL` adjusts the pointer, not the value** — Z80
`LD A,(HL); DEC HL; DEC HL` reads the value at HL then moves the pointer back 2
bytes. The C equivalent is `A = *HL; HL -= 2;`. Writing `A = *HL - 2` or
`*HL -= 2` instead modifies the _value_ and leaves the pointer unchanged
(`draw_stretchy_object_common` `$9237`: `doc_rows_2nd = width_bytes - 2` instead
of `doc_rows_2nd = *ptr; ptr -= 2`).

**Signed Z80 register used in arithmetic — cast to `(s8)` at the use site** —
when a Z80 register holds a signed offset (e.g. a self-modified `D` representing
a column adjustment), `ADD A,D` in Z80 is a signed addition. In C, if
`D_col_pos` is declared `u8`, `+= D_col_pos` treats it as unsigned (0–255).
Declare such fields `s8`, or cast at the use site: `Arange += (s8)D_col_pos`. Do
not substitute a bit-7 conditional — that only works for values in [−128, +127];
`(s8)` cast is always correct (`draw_object_clipped` `$941F` `D_col_pos`
sign-extension bug).

**`ADD A,B; RET C` is an overflow guard, not a comparison** — `RET C` returns
when the 8-bit addition overflows (`A + B > 255`). Translating this as
`if (A < B) return` fires on a completely different (and nearly opposite)
condition. Fix: add first, then check `if (result > 255) return`
(`draw_object_right_stretchy_entrypt` `$9306–$9307`).

**`RET Z` / `RET NZ` early-exit polarity** — `RET Z` returns when the register
is zero. `if (value) return` inverts this: the function exits when there is work
to do and only falls through when there is nothing to do. Fix:
`if (!value) return` (`scroll_horizon` `$B8A6`).

**`EX AF,AF'` banked accumulator — assign to the correct variable** — after a
loop that banks one accumulator in A' via `EX AF,AF'`, the paired `EX` at exit
hands A' back to the main register. The C variable that was accumulating in A'
must be assigned from the retrieved A, not from the variable that was live in A
just before the swap. Getting this wrong silently swaps two state-field updates
(`scroll_horizon` `$B8CB`: `horizon_y_accum` and `horizon_y_step` were
exchanged).

**`EX AF,AF'` restores flags — `JP P`/`JP M` tests the banked value's sign** —
`EX AF,AF'` swaps the full flag register F as well as A. A `JP P` or `JP M`
immediately after the EX tests the _restored_ flags, not flags from any
instruction that ran since the last bank. When a new value is loaded into A
between the EX and the branch (`LD A,C; JP P`), the branch is independent of
that value. Trace back to the flag-setting instruction before the original
`EX AF,AF'` to find what is actually tested (`scroll_horizon` `$B874`: `JP P`
tests the sign of `current_curvature`, not the table byte in C).

## Known data layout: $E34B–$E34D horizon attribute scroll

`state->horizon_attr[3]` (Z80 `$E34B–$E34D`) drives the per-frame sky/ground
colour boundary update in `update_screen` (`ds_attributes`, `$BD5A`):

| Field             | Z80     | Role                                                               |
| ----------------- | ------- | ------------------------------------------------------------------ |
| `horizon_attr[0]` | `$E34B` | Previous rounded Cmin (written by `build_height_table` each frame) |
| `horizon_attr[1]` | `$E34C` | Current frame's delta: `new_round − old_round`, multiples of 8     |
| `horizon_attr[2]` | `$E34D` | Previous frame's delta (one-frame lag used by `ds_attributes`)     |

**Who writes `$E34C`:** `build_height_table` (`$CDD1–$CDD4`) — the "final bytes"
that follow the 21-entry `bht_loop2`. After writing the 21 clamped heights to
`$E336–$E34A`, HL points to `$E34B`; the code then writes `C` (rounded Cmin) to
`$E34B` and `A = C − old_$E34B` to `$E34C`. In the C port this happens via
`pdst = &clamped_heights[21]` which aliases `horizon_attr[0]` by struct layout
(both `u8`, consecutive, no padding).

**This write is invisible to a literal-address grep for `$E34C`** — it is
reached through pointer arithmetic ending at that address, not a hardcoded
`LD ($E34C),A`. Any similar "who writes X?" search must check for pointer
arithmetic that ends at the target address, not just literal-constant stores.

**`ds_attributes` logic:** reads the _previous_ frame's delta
(`$E34D`/`horizon_attr[2]`) to decide whether to act; uses the _current_ frame's
delta (`$E34C`/`horizon_attr[1]`) as the movement amount for the _next_ frame
(one-frame lag). The pointer `$A186` (`session.horizon_attribute`) is a Z80
address pointing to the **last byte** (byte 31) of the current sky/ground
boundary row. The Z80 fills 30 bytes backward via `LD SP,HL; PUSH BC × 15`; in C
this is `memset(ptr − 30, colour, 30)`.

**Initialisation:** `load_scene` (around `$880A`) sets `horizon_attr[0] = 8`,
`[1] = 0`, `[2] = 0`. `build_height_table` overwrites `[0]` and `[1]` on the
first call; the `8` only matters as the reference point for that first delta.

## Known data layout: $E4xx road graphics page

`edge_markings` in `C/libraries/ChaseHQ/Data/CommonData.c` is a single 256-byte
array that represents the entire `$E4xx` Z80 memory page:

| Offset       | Z80 address    | Content                                                                   |
| ------------ | -------------- | ------------------------------------------------------------------------- |
| `0x00..0x0F` | `$E400..$E40F` | Zeros — Z80 "draw nothing" sink (stripe offset = 0 points here)           |
| `0x10..0xCF` | `$E410..$E4CF` | Edge markings: six 32-byte masked variants (widest→thinnest, white/black) |
| `0xD0..0xFF` | `$E4D0..$E4FF` | Lane markings: three 16-byte unmasked variants (widest→thinnest)          |

All road-marking access sites use
`&edge_markings[((0xE4 << 8) | Ldash) - 0xE400]` = `&edge_markings[Ldash]`.
There is no separate `lane_markings` array. `dr_edge_graphic_offset` ∈ {`0x10`,
`0x30`, `0x50`, `0x70`, `0x90`, `0xB0`} and `dr_stripe_table_offset` ∈ {`0x00`,
`0xD0`, `0xE0`, `0xF0`} are low bytes of Z80 HL and index directly into this
array.

## Tests

All tests pass.

## Safe Editing

- Prefer narrow edits in data files or isolated helpers; avoid broad rewrites
  inside `ChaseHQ/Engine/Main.c`
- When modifying `chqstate_t`, update initialisation in
  `ChaseHQ/Engine/Create.c` (`chq_initialise`)
- ZXGame's `src/ZXSpectrum/Spectrum.c` locking and dirty-rect code is
  cross-thread glue in another repository: change it there, then bump the
  `GIT_TAG` in `C/CMakeLists.txt`
