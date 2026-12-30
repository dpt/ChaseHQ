# Z80 → C Translation Principles

Guiding rules for translating ZX Spectrum Chase H.Q. Z80 assembly into C.

---

## Purpose

This is a teaching project. The goal is a C version of Chase H.Q. that a
sixteen-year-old could read and learn from — someone curious about how games
worked, not a professional programmer. Every decision should serve that goal.

The C code exists to explain the original Z80 game. It is a translation, not a
rewrite or an improvement. Where the Z80 does something surprising, the C should
say so in plain British English rather than hide it.

---

## Variable types

Use the short type names `s8`, `u16` and so on.

Ideally use `int` for local variables. Use a sized type (`u8`, `s8`, `u16` and
so on) only when the value needs specific bounds or sign: it **relies on 8-bit
wraparound**, or the Z80 treats it as signed. Wraparound is a correctness
requirement when:

- The Z80 branches on carry or overflow (`JP C`, `JP NC`, `JP M`, `JP P`) and
  the branch depends on the value wrapping.
- The value is written to a Z80 byte-sized location (a state field, a table
  entry) that is later read as a byte.

When wraparound is needed, either declare the local `u8` or apply `& 0xFF`
explicitly at the wrap point. The explicit mask makes the wrapping visible to
the reader. Much existing code uses `u8`/`s8` locals throughout; that is fine
and need not be converted.

Use `s8` (not `u8`) when the Z80 treats the byte as signed. See
`translation-pitfalls.md` §1.

---

## Code order

**Keep the C in the same order as the Z80**, instruction by instruction. Do not
reorder for readability or efficiency unless keeping the original order would
need contortions that actively obscure the meaning (for example a deeply nested
forward reference). When the order must change, add a
`/* Conv: reordered because ... */` comment.

The reader will be cross-referencing the C against the skool disassembly, and
unexpected reordering breaks that cross-reference.

---

## Control flow

**Prefer `if`/`else if`/`else` chains** that mirror the Z80 branching structure.
Nested `if`/`else` is preferable to guard clauses, early returns or inverted
conditions, because the nesting makes the branch structure visible.

**`DJNZ` loops become `do { ... } while (--B);`** — not `for` loops. `DJNZ`
always runs the loop body at least once; `do`/`while` preserves that and names
the register explicitly. A `for` loop is idiomatic C but disguises the Z80
structure.

The Z80 sometimes uses a sequence of decrements and tests (`DEC C; JP Z,...`
repeated) to do the job of a `switch` statement. **Convert such a ladder to a
`switch`** when every rung only decrements and tests the same register, with no
other work between rungs. Mark it `/* Conv: DEC/JP Z ladder converted to
switch */`. Label each case with the register's value at the `switch` and a
comment naming what it means; if decrements before the ladder shift the value,
say so in the `Conv:` comment (see the dispatch in
`draw_stretchy_object_common` and `draw_char`).

Keep the ladder as an `if` chain when rungs do other work between tests, or
when code after the ladder uses the decremented register value.

---

## Factoring and macros

Factor a repeated code sequence into a macro only **when it appears three or
more times and the copies are mechanically identical**. Name the macro after what
the Z80 is doing, not after the C operation.

Do not factor for style or brevity alone. A five-line sequence that appears
twice is better left as two copies with matching comments than collapsed into an
abstraction that the reader must look up.

---

## Bugs and quirks

**Bugs in the original game must be preserved.** The C port documents the game
as it was, not as it should have been. Where a bug is known, add a comment:

```c
/* Conv: Z80 bug preserved — ... */
```

Some Z80 effects cannot be expressed cleanly in C: a self-modifying instruction,
a stack trick, a timing dependency. Implement a faithful approximation and mark
it:

```c
/* Conv: workaround for ... */
```

If a workaround diverges intentionally from the Z80 behaviour, explain why in
the comment. Do not silently fix things.

---

## Backporting

Remember to backport findings to the skool file disassembly.
