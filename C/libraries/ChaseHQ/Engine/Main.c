/**
 * Main.c
 *
 * This file is part of "Chase H.Q. in C".
 *
 * This project recreates the ZX Spectrum version of the chase-and-smash game
 * "Chase H.Q." in portable C code. It is free software provided without
 * warranty in the interests of education and software preservation.
 *
 * The arcade original was created by Taito Corporation in 1988. It was then
 * ported to the ZX Spectrum by Ocean Software Limited and released in 1989.
 *
 * The original game and design is copyright (c) 1988 Taito Corporation.
 * The ZX Spectrum version is copyright (c) 1989 Ocean Software Limited.
 * The recreated version is copyright (c) 2023-2026 David Thomas.
 */

/* Notes
 *
 * This is a conversion to C of the ZX Spectrum version of Chase H.Q. It was
 * created by analysing the original game binary to the point where its Z80
 * functions could be disassembled and reimplemented and its data could be
 * marshalled into portable structures.
 *
 * Like with my conversion of "The Great Escape" to C we model the game as if
 * it's still running on a ZX Spectrum, including a Spectrum screen memory
 * layout, keyboard and sound. This avoids a full rewrite of the original code
 * and means that we leave numerous Z80-specific patterns in place. This allows
 * the code to remain a useful basis for comparison and lowers, but certainly
 * doesn't eliminate, the risk of translation errors. Although it's very
 * tempting to rewrite all the code to be fully idiomatic C the greater the
 * difference from the original disassembly the harder it gets to refer back to
 * it and realise our mistakes. The goal after all is to use this C conversion
 * to expose problem points and feed those back into the disassembly's
 * description.
 *
 * Ideally the ordering of the code will be preserved such that the original
 * game code and this reimplementation have broadly the same layout and
 * structure. Some code will unavoidably need to be changed however, such as
 * the stack trick where PUSH is used to accelerate bulk stores.
 *
 * My original intention was to retain the level data (called "stage" data in
 * this conversion to match the original game) whole in the converted game,
 * including any embedded addresses. I wanted to 'page in' levels by copying
 * the original game data into the game's state structure. This would also mean
 * that any new or adjusted levels produced by means of this conversion would
 * be compatible with the original game. However, it turned out that allowing
 * binary compatibility would have meant duplicating some core functions where
 * the data structures exist in both the engine part and the stage data. So I
 * gave up on that. Having the stage data in C does make it more tweakable,
 * which is good. Long term it would be nice if the stages - at least the map
 * portion - were expressible with a concise text format.
 *
 * Pointers present a problem. The original game data uses 16-bit pointers
 * sometimes embedded in byte data but the converted code could be using 32- or
 * 64-bit ones. Instead of embedding huge pointers we'll either use byte tokens
 * or leave the original values in place and indrect them through new tables or
 * switch lookups. For example see the "chatter" code: the code that prints the
 * messages on-screen as the game runs. It previously embedded addresses inline
 * in chatter structures. These are replaced with single bytes that reference a
 * new tables of pointers.
 *
 * As with my conversion of The Great Escape a state structure is added to
 * encapsulate the entire current game state. It is passed to every
 * state-accessing function in the game. Globals are banned.
 *
 * Screen handling in the original game assumes the alignment of the screen and
 * the back buffer. That can't be guaranteed in a portable conversion. We can
 * address this by converting pointers to offsets when we need to perform
 * address arithmetic.
 *
 * (SM) means self modified. There is a _lot_ of self-modified code in the
 * game.
 */

#include <assert.h>
#include <stddef.h>
#include <stdlib.h>
#include <string.h>

#include "C99/Types.h"
#include "ZXSpectrum/Macros.h"
#include "ZXSpectrum/Pixels.h"
#include "ZXSpectrum/Spectrum.h"
#include "ZXSpectrum/Z80.h"
#include "ZXSpectrum/slopay-chip.h"

#include "ChaseHQ/Data/CommonData.h"
#include "ChaseHQ/Data/LoadingScreen.h"
#include "ChaseHQ/Data/SoundSamples.h"
#include "ChaseHQ/Data/Stage1Data.h"
#include "ChaseHQ/Data/Stage2Data.h"
#include "ChaseHQ/Data/Stage3Data.h"
#include "ChaseHQ/Data/Stage4Data.h"
#include "ChaseHQ/Data/Stage5Data.h"
#ifdef CHQ_ENABLE_TEST_STAGE
#include "ChaseHQ/Data/Stage6Data.h"
#endif
#include "ChaseHQ/Data/Stages.h"

#include "Types.h"
#include "State.h"
#include "Bank3.h"
#include "Bank7.h"

#include "ChaseHQ/ChaseHQ.h"

/* ----------------------------------------------------------------------- */

/* Z80 ish macros */

/** Return `t`+`d` but only alter the low byte. */
#define LO_ADD(t,d) ((t) = (((t) & ~0xFF) | (((t) + (d)) & 0xFF)))

/** Add `d` to the high byte of a 16-bit word `v` */
#define HI_ADD(v,d) ((v) += ((d) << 8))

/** Decrement the high byte of a 16-bit word `v` */
#define HI_DEC(v) ((v) = ((v) - 0x0100) & 0xFFFF)

/** Return ptr advanced by delta modulo 256. */
#define WRAP(ptr, delta, base) &(base)[((ptr) + (delta) - (base)) & 0xFF]

/** Assign ptr advanced by delta modulo 256. */
#define WRAP_ASSIGN(ptr, delta, base) ((ptr) = WRAP(ptr, delta, base))

/** Assign ptr advanced by 1 modulo 256. */
#define WRAP_INCREMENT_ASSIGN(ptr, base) WRAP_ASSIGN(ptr, 1, base)

/* ----------------------------------------------------------------------- */

/* Screen, attributes and backbuffer macros */

/* Pointer validators */

/** Return if ptr is within the screen bitmap. */
#define VALID_SCREEN_PTR(ptr) \
  ((ptr) >= &state->speccy->screen.pixels[0] && (ptr) < &state->speccy->screen.pixels[SCREEN_BITMAP_LENGTH])

/** Return if ptr is within the screen attributes. */
#define VALID_ATTRS_PTR(ptr) \
  ((ptr) >= &state->speccy->screen.attributes[0] && (ptr) < &state->speccy->screen.attributes[SCREEN_ATTRIBUTES_LENGTH])

/** Return if ptr is within the backbuffer. */
#define VALID_BACKBUF_PTR(ptr) \
  ((ptr) >= &state->backbuffer[0] && (ptr) < &state->backbuffer[BACKBUFFER_LENGTH])

/* Address validators */

/** Return if addr is within the screen bitmap address range. */
#define VALID_SCREEN_ADDR(addr) \
  ((addr) >= SCREEN_START_ADDRESS && (addr) < SCREEN_START_ADDRESS + SCREEN_BITMAP_LENGTH)

/** Return if addr is within the screen attributes address range. */
#define VALID_ATTRS_ADDR(addr) \
  ((addr) >= SCREEN_ATTRIBUTES_START_ADDRESS && (addr) < SCREEN_ATTRIBUTES_START_ADDRESS + SCREEN_ATTRIBUTES_LENGTH)

/** Return if addr is within the backbuffer address range. */
#define VALID_BACKBUF_ADDR(addr) \
  ((addr) >= BACKBUFFER_START_ADDRESS && (addr) < BACKBUFFER_END_ADDRESS)

/* Offset validators */

/** Return if off is a valid screen bitmap byte offset. */
#define VALID_SCREEN_OFFSET(off) \
  ((off) >= 0 && (off) < SCREEN_BITMAP_LENGTH)

/** Return if off is a valid backbuffer byte offset. */
#define VALID_BACKBUF_OFFSET(off) \
  ((off) >= 0 && (off) < BACKBUFFER_LENGTH)

/* Address-to-pointer converters */

/** Return screen bitmap pointer given a Z80 address. */
#define ADDRTOSCREEN_M(addr) \
  (&state->speccy->screen.pixels[(addr) - SCREEN_START_ADDRESS])

/**
 * Return a screen bitmap pointer for a Z80 screen address.
 *
 * Conv: helper backing the ADDRTOSCREEN macro; not a Z80 routine, so there is
 *       no single originating address. Asserts the address is in range both
 *       before and after conversion.
 *
 * \param[in] addr Z80 screen bitmap address.
 * \return         Screen bitmap pointer.
 */
u8 *z80addrtoscreen(chqstate_t *state, int addr)
{
  u8 *ptr;
  assert(VALID_SCREEN_ADDR(addr));
  ptr = ADDRTOSCREEN_M(addr);
  assert(VALID_SCREEN_PTR(ptr));
  return ptr;
}

#define ADDRTOSCREEN(addr) z80addrtoscreen(state, addr)

/** Return attributes pointer given a Z80 address. */
#define ADDRTOATTRS_M(addr) \
  (&state->speccy->screen.attributes[(addr) - SCREEN_ATTRIBUTES_START_ADDRESS])

/**
 * Return a screen attributes pointer for a Z80 attributes address.
 *
 * Conv: helper backing the ADDRTOATTRS macro; not a Z80 routine, so there is no
 *       single originating address. Asserts the address is in range both before
 *       and after conversion.
 *
 * \param[in] addr Z80 screen attributes address.
 * \return         Screen attributes pointer.
 */
u8 *z80addrtoattrs(chqstate_t *state, int addr)
{
  u8 *ptr;
  assert(VALID_ATTRS_ADDR(addr));
  ptr = ADDRTOATTRS_M(addr);
  assert(VALID_ATTRS_PTR(ptr));
  return ptr;
}

#define ADDRTOATTRS(addr) z80addrtoattrs(state, addr)

/** Return backbuffer[] pointer given a Z80 address. */
#define ADDRTOBACKBUF_M(addr) \
  (&state->backbuffer[(addr) - BACKBUFFER_START_ADDRESS])

/**
 * Return a backbuffer[] pointer for a Z80 backbuffer address.
 *
 * Conv: helper backing the ADDRTOBACKBUF macro; not a Z80 routine, so there is
 *       no single originating address. Addresses below $0020 are treated as
 *       having wrapped past $10000 (mirrors the Z80's 16-bit address
 *       wraparound).
 *
 * \param[in] addr Z80 backbuffer address.
 * \return         backbuffer[] pointer.
 */
u8 *z80addrtobackbuf(chqstate_t *state, int addr)
{
  u8 *ptr;
  if (addr < 0x0020)
  {
    ptr = ADDRTOBACKBUF_M(0x10000 + addr);
  }
  else if (addr >= BACKBUFFER_START_ADDRESS - BACKBUFFER_ROWBYTES &&
           addr < BACKBUFFER_START_ADDRESS)
  {
    /* Conv: a row walk that steps one row above the top ($EFE0-$EFFF) lands
     * in unrelated Z80 RAM; give it a scratch row rather than index
     * backbuffer[] out of bounds. */
    ptr = &state->backbuffer_above[addr - (BACKBUFFER_START_ADDRESS -
                                           BACKBUFFER_ROWBYTES)];
  }
  else
  {
    //assert(addr >= BACKBUFFER_START_ADDRESS && addr < BACKBUFFER_END_ADDRESS);
    ptr = ADDRTOBACKBUF_M(addr);
  }
  return ptr;
}

#define ADDRTOBACKBUF(addr) z80addrtobackbuf(state, addr)

/* Pointer-to-offset converters */

/** Return byte offset of a screen[] pointer. */
#define SCREENTOOFFSET_M(ptr) \
  ((ptr) - &state->speccy->screen.pixels[0])

/** Return byte offset of an attributes[] pointer. */
#define ATTRSTOOFFSET_M(ptr) \
  ((ptr) - &state->speccy->screen.attributes[0])

/** Return byte offset of a backbuffer[] pointer. */
#define BACKBUFTOOFFSET_M(ptr) \
  ((ptr) - &state->backbuffer[0])

/**
 * Return the byte offset of a backbuffer[] pointer.
 *
 * Conv: helper backing the BACKBUFTOOFFSET macro; not a Z80 routine, so there
 *       is no single originating address. Asserts the pointer is in range both
 *       before and after conversion.
 *
 * \param[in] ptr Backbuffer pointer.
 * \return        Byte offset into the backbuffer.
 */
static int z80backbuftooffset(chqstate_t *state, const u8 *ptr)
{
  int off;
  assert(VALID_BACKBUF_PTR(ptr));
  off = BACKBUFTOOFFSET_M(ptr);
  assert(VALID_BACKBUF_OFFSET(off));
  return off;
}

#define BACKBUFTOOFFSET(ptr) z80backbuftooffset(state, ptr)

/* Pointer-to-address converters */

/** Return a Z80 address of a screen[] pointer. */
#define SCREENTOADDR_M(ptr) \
  (SCREEN_START_ADDRESS + SCREENTOOFFSET_M(ptr))

/**
 * Return the Z80 address of a screen[] pointer.
 *
 * Conv: helper backing the SCREENTOADDR macro; not a Z80 routine, so there is
 *       no single originating address. Asserts the pointer is in range both
 *       before and after conversion.
 *
 * \param[in] ptr Screen bitmap pointer.
 * \return        Z80 screen bitmap address.
 */
static int z80screentoaddr(chqstate_t *state, const u8 *ptr)
{
  int addr;
  assert(VALID_SCREEN_PTR(ptr));
  addr = SCREENTOADDR_M(ptr);
  assert(VALID_SCREEN_ADDR(addr));
  return addr;
}

#define SCREENTOADDR(ptr) z80screentoaddr(state, ptr)

/** Return a Z80 address of an attributes[] pointer. */
#define ATTRSTOADDR_M(ptr) \
  (SCREEN_ATTRIBUTES_START_ADDRESS + ATTRSTOOFFSET_M(ptr))

/**
 * Return the Z80 address of a screen attributes pointer.
 *
 * Conv: helper backing the ATTRSTOADDR macro; not a Z80 routine, so there is no
 *       single originating address. Asserts the pointer is in range both before
 *       and after conversion.
 *
 * \param[in] ptr Screen attributes pointer.
 * \return        Z80 screen attributes address.
 */
static int z80attrstoaddr(chqstate_t *state, const u8 *ptr)
{
  int addr;
  assert(VALID_ATTRS_PTR(ptr));
  addr = ATTRSTOADDR_M(ptr);
  assert(VALID_ATTRS_ADDR(addr));
  return addr;
}

#define ATTRSTOADDR(ptr) z80attrstoaddr(state, ptr)

/** Return a Z80 address of a backbuffer[] pointer. */
#define BACKBUFTOADDR_M(ptr) \
  (BACKBUFFER_START_ADDRESS + BACKBUFTOOFFSET_M(ptr))

/**
 * Return the Z80 address of a backbuffer[] pointer.
 *
 * Conv: helper backing the BACKBUFTOADDR macro; not a Z80 routine, so there is
 *       no single originating address. Asserts the pointer is in range both
 *       before and after conversion.
 *
 * \param[in] ptr Backbuffer pointer.
 * \return        Z80 backbuffer address.
 */
static int z80backbuftoaddr(chqstate_t *state, const u8 *ptr)
{
  int addr;
  assert(VALID_BACKBUF_PTR(ptr));
  addr = BACKBUFTOADDR_M(ptr);
  assert(VALID_BACKBUF_ADDR(addr));
  return addr;
}

#define BACKBUFTOADDR(ptr) z80backbuftoaddr(state, ptr)

/* Offset-to-pointer converters */

/** Return screen[] pointer given byte offset. */
#define OFFSETTOSCREEN_M(off) \
  (&state->speccy->screen.pixels[off])

/**
 * Return a screen[] pointer for a given byte offset.
 *
 * Conv: helper backing the OFFSETTOSCREEN macro; not a Z80 routine, so there is
 *       no single originating address. Asserts the offset is in range both
 *       before and after conversion.
 *
 * \param[in] off Byte offset into the screen bitmap.
 * \return        Screen bitmap pointer.
 */
static u8 *z80offsettoscreen(chqstate_t *state, int off)
{
  u8 *ptr;
  assert(VALID_SCREEN_OFFSET(off));
  ptr = OFFSETTOSCREEN_M(off);
  assert(VALID_SCREEN_PTR(ptr));
  return ptr;
}

#define OFFSETTOSCREEN(off) z80offsettoscreen(state, off)

/** Return backbuffer[] pointer given byte offset. */
#define OFFSETTOBACKBUF_M(off) \
  (&state->backbuffer[off])

/**
 * Return a backbuffer[] pointer for a given byte offset.
 *
 * Conv: helper backing the OFFSETTOBACKBUF macro; not a Z80 routine, so there
 *       is no single originating address. Asserts the offset is in range both
 *       before and after conversion.
 *
 * \param[in] off Byte offset into the backbuffer.
 * \return        Backbuffer pointer.
 */
static u8 *z80offsettobackbuf(chqstate_t *state, int off)
{
  u8 *ptr;
  assert(VALID_BACKBUF_OFFSET(off));
  ptr = OFFSETTOBACKBUF_M(off);
  assert(VALID_BACKBUF_PTR(ptr));
  return ptr;
}

#define OFFSETTOBACKBUF(off) z80offsettobackbuf(state, off)

/* ----------------------------------------------------------------------- */

/**
 * Mark a rectangular screen-bitmap region dirty and redraw it.
 *
 * Decodes the ZX Spectrum pixel row/column encoded in [screen] and converts
 * to a zxbox_t (bottom-left origin, per zxspectrum_t::draw) covering
 * [width] x [height] pixels from there.
 *
 * \param[in] screen Z80 screen bitmap address of the region's top-left pixel.
 * \param[in] width  Region width in pixels.
 * \param[in] height Region height in pixels.
 */
void update_screen(chqstate_t *state, int screen, int width, int height)
{
  zxbox_t pixelbox;
  int     x;
  int     y;

  assert(VALID_SCREEN_ADDR(screen));

  x = (screen & 0x1F) * 8;
  y = ((screen >> 11) & 3) * 64 + ((screen >> 5) & 7) * 8 + ((screen >> 8) & 7);

  pixelbox.x0 = x;
  pixelbox.y0 = SCREEN_HEIGHT - (y + height);
  pixelbox.x1 = x + width;
  pixelbox.y1 = SCREEN_HEIGHT - y;

  state->speccy->draw(state->speccy, &pixelbox);
}

/**
 * Mark a rectangular screen-attributes region dirty and redraw it.
 *
 * Decodes the ZX Spectrum attribute row/column encoded in [attrs] and
 * converts to a zxbox_t (bottom-left origin, per zxspectrum_t::draw)
 * covering [width] x [height] pixels from there.
 *
 * \param[in] attrs  Z80 screen attributes address of the region's top-left
 *                   attribute cell.
 * \param[in] width  Region width in pixels.
 * \param[in] height Region height in pixels.
 */
void update_attrs(chqstate_t *state, int attrs, int width, int height)
{
  zxbox_t attrsbox;
  int     offset;
  int     x;
  int     y;

  assert(VALID_ATTRS_ADDR(attrs));

  offset = attrs - SCREEN_ATTRIBUTES_START_ADDRESS;
  x      = (offset % SCREEN_ATTRIBUTES_ROWBYTES) * 8;
  y      = (offset / SCREEN_ATTRIBUTES_ROWBYTES) * 8;

  attrsbox.x0 = x;
  attrsbox.y0 = SCREEN_HEIGHT - (y + height);
  attrsbox.x1 = x + width;
  attrsbox.y1 = SCREEN_HEIGHT - y;

  state->speccy->draw(state->speccy, &attrsbox);
}

/**
 * Mark the entire playfield area as dirty.
 *
 * Avoid calling this in favour of the above menthods where possible.
 */
void update_whole_playfield(chqstate_t *state)
{
  static const zxbox_t playfield_box = {
    8, 0, SCREEN_WIDTH - 8, PLAYFIELD_HEIGHT
  };

  state->speccy->draw(state->speccy, &playfield_box); /* Conv: added */
}

/**
 * Mark the entire playfield area as dirty, including the leftmost 8-pixel column.
 *
 * update_whole_playfield excludes that column. The regular driving
 * playfield never draws into it (it stays border), but the hiscore and
 * name-entry screens draw text right up to the screen edge, so their own
 * redraws -- and whatever restores the driving screen afterwards -- need
 * the wider rectangle to avoid leaving stale pixels behind in that column.
 */
void update_whole_playfield_full_width(chqstate_t *state)
{
  static const zxbox_t playfield_box = {
    0, 0, SCREEN_WIDTH, PLAYFIELD_HEIGHT
  };

  state->speccy->draw(state->speccy, &playfield_box); /* Conv: added */
}

/* ----------------------------------------------------------------------- */

/* Road buffer macros */

/** Given a road buffer pointer return a new wrapped-around buffer index. */
#define ROADBUF_PTR2IDX(PTR) \
  (((PTR) - state->roadbuf_start) & 0xFF)

/** Given a road buffer delta return a new wrapped-around buffer index. */
#define ROADBUF_FWD2IDX(N) \
  ROADBUF_PTR2IDX(state->roadbufptr + N)

/** Given a road buffer delta return a pointer. */
#define ROADBUF_FWD2PTR(N) \
  (&state->roadbuf_start[ROADBUF_FWD2IDX(N)])

/**
 * Fill a run of the ring-wrapped road buffer with a constant byte
 *
 * Fills 'count' bytes of the (256-byte, ring-wrapped) road buffer starting
 * 'offset' bytes ahead of roadbufptr. Splits at the wrap point into at most
 * two memsets rather than one, since the run may cross the end of the array
 * and continue from offset 0.
 *
 * \param[in] offset Distance ahead of roadbufptr to start filling.
 * \param[in] value  Byte value to fill with.
 * \param[in] count  Number of bytes to fill.
 */
static void roadbuf_fill(chqstate_t *state, int offset, u8 value, int count)
{
  int idx;   /* wrapped start index for this fill */
  int first; /* bytes available before the buffer wraps */

  idx   = ROADBUF_FWD2IDX(offset);
  first = 256 - idx;
  if (first > count)
    first = count;

  memset(&state->roadbuf_start[idx], value, first);
  if (first < count)
    memset(&state->roadbuf_start[0], value, count - first);
}

/* ----------------------------------------------------------------------- */

/* Perspective table stuff */

/** Scale a raw speed counter (multiples of 32) to a persp_y_scale row offset
 * (multiples of PERSP_TABLE_COLS). */
#define COUNTER_TO_PERSP_Y_ROW(x) ((x) - ((x) >> 2) - ((x) >> 4))

/** Map state->fast_counter to a perspective table row index (0..7). */
#define FAST_COUNTER_PERSP_ROW(s) \
  (COUNTER_TO_PERSP_Y_ROW((s)->fast_counter & 0xE0) / PERSP_TABLE_COLS)

/* ----------------------------------------------------------------------- */

/**
 * Read a little-endian 16-bit word from an arbitrary byte pointer.
 *
 * Conv: generic helper standing in for the many Z80 `LD E,(HL) / INC HL / LD
 *       D,(HL)` word-load idioms; not a Z80 routine, so there is no single
 *       originating address.
 *
 * \param[in] addr Pointer to the low byte of the word.
 * \return         The 16-bit word.
 */
u16 wordat(const u8 *addr)
{
  return (addr[0] << 0) | (addr[1] << 8);
}

/**
 * Write a little-endian 16-bit word to an arbitrary byte pointer.
 *
 * Conv: generic helper standing in for the many Z80 `LD (HL),E / INC HL / LD
 *       (HL),D` word-store idioms; not a Z80 routine, so there is no single
 *       originating address.
 *
 * \param[in] addr  Pointer to the low byte of the word.
 * \param[in] value 16-bit value to write.
 */
void setwordat(u8 *addr, int value)
{
  addr[0] = value;
  addr[1] = value >> 8;
}

/**
 * Move to next screen row (downwards)
 *
 * ZX screen addresses put the pixel row within a character cell in the high
 * byte's low three bits, so stepping a scanline is +256. When those three bits
 * wrap the next character row starts, which is +32 on the low byte; if that
 * addition does not carry we are still in the same screen third, so the high
 * byte drops back by the 8 scanlines it just climbed.
 *
 * Conv: Extracted to function. Bank7.c has its own copy, also called
 *       next_screen_row, because it cannot see this one.
 */
static u16 next_screen_row(int screen)
{
  int t;

  screen += 256;
  if (((screen >> 8) & 7) == 0)
  {
    t      = (screen & 0xFF) + 32;
    screen = (screen & 0xFF00) | (t & 0xFF);
    if (t < 0x100) { /* didn't carry: same screen third */
      t = (screen >> 8) - 8;
      screen = (t << 8) | (screen & 0xFF);
    }
  }
  return screen;
}

/**
 * Returns the previous row for the back buffer (visually upwards)
 *
 * Back buffer addresses are of the form 0b_1111_LLLL_RRRC_CCCC.
 *
 * Conv: Extracted to function.
 */
static u16 prev_buf_row(int backbuf)
{
  int orig;
  int t;

  assert(VALID_BACKBUF_ADDR(backbuf));

  orig     = backbuf;
  backbuf -= 0x0100;
  if ((orig & 0x0F00) == 0) { /* field LLLL was zero on entry */
    t = (backbuf & 0xFF) - 32; /* decrement field RRRC */
    backbuf = (backbuf & 0xFF00) | (t & 0xFF);
    /* Conv: skool $B763 JR C,$B71C only restores the 1111 marker nibble
     * (1110 -> 1111) when the RRRC subtraction above did NOT borrow. When
     * RRR itself wraps past zero the marker is deliberately left
     * uncompensated. A previous translation applied this unconditionally,
     * corrupting the address whenever a sprite's row advance crossed the
     * very top of the back buffer (visible as missing top rows on tall,
     * close objects). */
    if (t >= 0)
      backbuf += 0x1000; /* 1110 -> 1111 */
  }
  // assert(VALID_BACKBUF_ADDR(backbuf));
  return backbuf;
}

/**
 * Map a Z80 address to its equivalent C conversion pointer
 *
 * Given a ZX Chase HQ Z80 map address return the equivalent C conversion
 * pointer. This is for mapping addresses left in-place rather than given a
 * dedicated C representation.
 *
 * \param[in] current_stage_number Stage whose per-stage lookup table to fall
 *                                 back on for addresses not handled by the
 *                                 fork/escape tables below.
 * \param[in] z80                  Z80 address to map.
 *
 * \return                         Pointer to the equivalent C data.
 */
static const void *stage_lookup_map_goto(int current_stage_number, u16 z80)
{
  static const struct stage_map_goto_table
  {
    const map_goto_entry_t *table;
    size_t                  count;
  } stage_tables[] = {
    { stage1_map_goto_table, NELEMS(stage1_map_goto_table) },
    { stage2_map_goto_table, NELEMS(stage2_map_goto_table) },
    { stage3_map_goto_table, NELEMS(stage3_map_goto_table) },
    { stage4_map_goto_table, NELEMS(stage4_map_goto_table) },
    { stage5_map_goto_table, NELEMS(stage5_map_goto_table) },
#ifdef CHQ_ENABLE_TEST_STAGE
    { stage6_map_goto_table, NELEMS(stage6_map_goto_table) },
#endif
  };

  const struct stage_map_goto_table *stage;
  const map_goto_entry_t            *table;
  int                                lo, hi, mid;

  assert(current_stage_number >= 1 &&
         current_stage_number <= (int)NELEMS(stage_tables));

  stage = &stage_tables[current_stage_number - 1];
  table = stage->table;
  lo    = 0;
  hi    = (int)stage->count - 1;
  while (lo <= hi)
  {
    mid = lo + (hi - lo) / 2;
    if (table[mid].z80 == z80) return table[mid].ptr;
    if (table[mid].z80 < z80) lo = mid + 1;
    else                      hi = mid - 1;
  }
  assert(!"Unknown Z80 address (stage map goto)");
  return NULL;
}

static const void *lookup_map_goto(int current_stage_number, int z80)
{
  switch (z80)
  {
  case PERP_ESCAPE_CURVATURE_ADDR:     return &perp_escape_curvature[0];
  case PERP_ESCAPE_HEIGHT_ADDR:        return &perp_escape_height[0];
  case FORK_HAZARDS_ADDR:              return &fork_hazards[0];
  case FORK_LEFTRIGHTOBJS_ADDR:        return &fork_leftrightobjs[0];
  case FORK_LEFTRIGHTOBJS_ADDR + 1:    return &fork_leftrightobjs[1];
  case FORKED_ROAD_CURVATURE_ADDR:     return &forked_road_curvature[0];
  case FORKED_ROAD_CURVATURE_ADDR + 1: return &forked_road_curvature[1];
  case FORKED_ROAD_HEIGHT_ADDR:        return &forked_road_height[0];
  case FORKED_ROAD_LANES_ADDR:         return &forked_road_lanes[0];
  default:
    return stage_lookup_map_goto(current_stage_number, (u16)z80);
  }
}

/* ----------------------------------------------------------------------- */

typedef void dso_callback_t(chqstate_t     *state,
                            int             B_depth,
                            const bitmap_t *HL_bitmap,
                            const s16      *IX_xpos,
                            const u8       *IY_height);

typedef void draw_object_entrypt_t(chqstate_t       *state,
                                   int               A_col_offset,
                                   int               B_depth,
                                   const depthset_t *DE_depthset,
                                   const s16        *IX_xpos,
                                   const u8         *IY_height);

/* ----------------------------------------------------------------------- */

static void load_stage(chqstate_t *state);

static void setup_engine_sfx_48k(chqstate_t *state);
static void play_engine_sfx_48k(chqstate_t *state);

static void attract_mode_48k(chqstate_t *state);

static void start_siren_hook(chqstate_t *state);
static void play_regular_sfx_hook(chqstate_t *state);
static void silence_audio_hook(chqstate_t *state);
static void write_audio_registers_hook(chqstate_t *state);
static void setup_engine_sfx_hook(chqstate_t *state);
static void play_engine_sfx_hook(chqstate_t *state);
static void play_speech_hook(chqstate_t *state, int A_sample);
static void attract_mode_hook(chqstate_t *state);

static void show_loading_screen(chqstate_t *state);
static void bootstrap(chqstate_t *state);
static void main_loop(chqstate_t *state);

static void drive_attract_demo(chqstate_t *state);

static void run_pregame_screen(chqstate_t *state);
static int run_pregame_screen_loop(chqstate_t *state);
static void reveal_perp_car(chqstate_t *state);
static void animate_meters(chqstate_t *state);
static void am_set_attrs(int counter, u8 *attrs);
static void draw_pregame(chqstate_t *state);

static void escape_scene(chqstate_t *state);

static void set_up_stage(chqstate_t *state, const scenedata_t *scene_data);
static void set_up_stage_reset_lights(u8 *attrptr);

static void check_user_input(chqstate_t *state);
static void check_user_input_quit_key(chqstate_t *state);

static void clear_playfield_attrs(chqstate_t *state);

static void start_sfx(chqstate_t *state, int index, int priority);
static void drive_sfx(chqstate_t *state);
static void sfx_crash(chqstate_t *state, int param1, int param2);
static void sfx_thud(chqstate_t *state, int param1, int param2);
static void sfx_cornering(chqstate_t *state, int param1, int param2);
static void sfx_cornering_loop_outer(chqstate_t *state, int param1, int param2);

static int handle_perp_caught(chqstate_t *state);
static void hpc_set_perp_speed(chqstate_t *state, int speed);

static void fully_smashed(chqstate_t *state);

static void transition(chqstate_t *state);
static void transition_fade_chunk(chqstate_t *state, int mask, u8 *backbuf);

static void setup_transition(chqstate_t *state, int stride);

static void fill_attributes(chqstate_t *state);

static void draw_overlay_messages(chqstate_t *state);

static const u8 *print_message(chqstate_t *state,
                               int         style,
                               const u8   *messages);

static void setup_overlay_messages(chqstate_t *state, const u8 *message);
static void setup_overlay_messages_with_transition(chqstate_t *state,
                                                   int         transition,
                                                   const u8   *message);

static void draw_mugshots(chqstate_t *state);

static void draw_mugshot(chqstate_t *state,
                         int         BC_attrs,
                         int         DE_backbuf,
                         const u8   *HL_mugshot);
static void draw_smash_bar(chqstate_t *state);
static u16 draw_smash_bar_segments(chqstate_t *state,
                                   int         C_nsegs,
                                   int         HL_backbuf);
static u16 draw_smash_bar_solid_bit(chqstate_t *state,
                                    int         B_nrows,
                                    int         HL_backbuf);

static void draw_scene_objects(chqstate_t *state);

static void draw_stretchy_object_common(chqstate_t       *state,
                                        int               B_depth,
                                        const stretchy_t *DE_stretchy,
                                        dso_callback_t   *HL_callback,
                                        const s16        *IX_xpos,
                                        const u8         *IY_height);

static void draw_tunnel_light_common(chqstate_t            *state,
                                     int                    B_depth,
                                     const depthset_t      *DE_depthset,
                                     draw_object_entrypt_t *HL_callback,
                                     const s16             *IX_xpos,
                                     const u8              *IY_height);

static void draw_object_left_entrypt(chqstate_t       *state,
                                     int               A_col_offset,
                                     int               B_depth,
                                     const depthset_t *DE_depthset,
                                     const s16        *IX_xpos,
                                     const u8         *IY_height);

static void draw_object_left_stretchy_entrypt(chqstate_t     *state,
                                              int             B_depth,
                                              const bitmap_t *HL_bitmap,
                                              const s16      *IX_xpos,
                                              const u8       *IY_height);

static void draw_object_left_width_entrypt(chqstate_t     *state,
                                           int             A_width_bytes,
                                           const bitmap_t *HL_bitmap,
                                           const u8       *IY_height);

static void draw_object_right_entrypt(chqstate_t       *state,
                                      int               A_col_offset,
                                      int               B_depth,
                                      const depthset_t *DE_depthset,
                                      const s16        *IX_xpos,
                                      const u8         *IY_height);

static void draw_object_right_stretchy_entrypt(chqstate_t     *state,
                                               int             B_depth,
                                               const bitmap_t *HL_bitmap,
                                               const s16      *IX_xpos,
                                               const u8       *IY_height);

static void draw_object_right_width_entrypt(chqstate_t     *state,
                                            int             A_width_bytes,
                                            const bitmap_t *HL_bitmap,
                                            const u8       *IY_height);

static void draw_object_perspective_entrypt(chqstate_t     *state,
                                            int             A_width_bytes,
                                            int             C_padding,
                                            const bitmap_t *HL_bitmap,
                                            const u8       *IY_height);

static void draw_object_common_flipped(chqstate_t     *state,
                                       int             B_height,
                                       int             C_padding,
                                       int             E_bitmap_stride,
                                       const bitmap_t *HL_bitmap,
                                       int             Adash_width_bytes,
                                       int             Fdash_zero,
                                       int             Fdash_carry,
                                       const u8       *IY_height);

static void draw_object_clipped(chqstate_t     *state,
                                int             zero_flipped,
                                int             carry_masked_flag,
                                int             A_width_bytes,
                                int             B_height,
                                int             C_padding,
                                int             E_bitmap_stride,
                                const bitmap_t *HL_bitmap,
                                const u8       *IY_height);

static void plot_sprite(chqstate_t *state,
                        int         width_bytes,
                        u8         *backbuf_addr,
                        int         height,
                        int         bitmap_stride,
                        const u8   *bitmap_data);
static u8 *plot_sprite_even(chqstate_t *state,
                            int         jump_offset,
                            u8         *backbuf_addr,
                            int         height,
                            int         bitmap_stride,
                            const u8   *bitmap_data);
static u8 *plot_sprite_odd(chqstate_t *state,
                           int         width_bytes,
                           u8         *backbuf_addr,
                           int         height,
                           int         bitmap_stride,
                           const u8   *bitmap_data);
static u8 *plot_sprite_odd_entrypt(chqstate_t *state,
                                   int         jump_offset,
                                   u8         *backbuf_addr,
                                   int         height,
                                   int         bitmap_stride,
                                   const u8   *bitmap_data);

static void plot_sprite_flipped(chqstate_t *state,
                                int         width_bytes,
                                u8         *backbuf_addr,
                                int         height,
                                int         bitmap_stride,
                                const u8   *bitmap_data);
static void plot_sprite_flipped_even(chqstate_t *state,
                                     int         jump_offset,
                                     const u8   *flip_table,
                                     u8         *backbuf_addr,
                                     int         height,
                                     int         bitmap_stride,
                                     const u8   *bitmap_data);
static void plot_sprite_flipped_odd(chqstate_t *state,
                                    int         width_bytes,
                                    u8         *backbuf_addr,
                                    int         height,
                                    int         bitmap_stride,
                                    const u8   *bitmap_data);

static u8 rng(chqstate_t *state);

static void print_chatter(chqstate_t *state);
static void pc_chatter_message(chqstate_t *state, const u8 *chatterblk);
static void pc_clear_line(chqstate_t *state, int x);

static void drive_noise_effect(chqstate_t *state, int counter);
static void draw_noise_effect(chqstate_t *state, int counter);
static void clear_face_attributes(chqstate_t *state, int attr);

static void plot_face(chqstate_t *state, int screen, const u8 *face);
static void plot_face_attributes(chqstate_t *state, int screen, const u8 *face);

static void plot_mini_font_cursor_off(chqstate_t *state, int x, char character);
static void plot_mini_font_cursor_on(chqstate_t *state, int x, char character);
static void plot_mini_font_char(chqstate_t *state,
                                int         x,
                                char        ascii,
                                int         extrabm1,
                                int         extrabm2);

static void clear_message_line(chqstate_t *state);

static void check_time_up(chqstate_t *state);
/* play_start_noise is shared with Bank3.c -- declared in Internal.h */

static void speed_score(chqstate_t *state);

static void add_bonus(chqstate_t *state, int A_lo, int D_hi, int E_md);
static int bonus_digit(int A_digit, int *pCzeroflag, char **pHLoutput);

static void calc_overtake_bonus(chqstate_t *state);

static void update_scoreboard(chqstate_t *state);

static void toggle_light_brightness(chqstate_t *state, u8 *attrs);

static void plot_turbos_and_digits(chqstate_t *state);

static u8 *ledfont_plot(chqstate_t *state, int ord, u8 *screen);

static const u8 *draw_string_with_style(chqstate_t *state,
                                        int         attrval,
                                        u8         *attrs,
                                        u8         *backbuf,
                                        const u8   *string,
                                        int         style);
static const u8 *draw_string_screen(chqstate_t *state,
                                    int         attrval,
                                    u8         *attrs,
                                    u8         *dst,
                                    const u8   *string);
static const u8 *draw_string_core(chqstate_t *state,
                                  u8         *dst,
                                  const u8   *string,
                                  int         style,
                                  int         attrval,
                                  int         attrsstride,
                                  u8         *attrs);

static void draw_char(chqstate_t *state,
                      int         character,
                      u8         *dst,
                      int         style,
                      int         attrval,
                      int         attrstride,
                      u8         *attrs,
                      u8        **new_screen,
                      u8        **new_attrs);

static u8 keyscan_keydefs(chqstate_t *state,
                          u8          E_stopbit,
                          const u8   *HL_keydefs);
static int keyscan_inner(const chqstate_t *state, int A_input);

static void check_scenery_collisions(chqstate_t *state);
static void csc_hit_scenery(chqstate_t *state,
                            int         A_flip_flag,
                            int         Adash_speed);

static void scenery_hit(chqstate_t *state,
                        int         A_flip_flag,
                        int         Adash_threshold);

static void check_fork_scenery_collisions(chqstate_t *state,
                                          int         DEdash,
                                          int         HLdash);

static void layout_objects(chqstate_t *state);

static void cycle_counters(chqstate_t *state);

static void spawn_cars(chqstate_t *state);

static u16 get_spawn_lanes(chqstate_t *state, int extra);

static void choose_dirt_and_stones(chqstate_t *state);

static void layout_dirt_and_stones(chqstate_t *state);

static void draw_dirt_and_stones(chqstate_t *state,
                                 int         B_iterations,
                                 const u8   *IY_height);

static void draw_helicopter(chqstate_t *state, int B_distance, u8 *IY_height);
static void draw_helicopter_part(chqstate_t                *state,
                                 int                        A_col_pos,
                                 const heli_bitmap_xonly_t *DE_innerbitmap,
                                 const u8                  *IY_height);

static void move_helicopter(chqstate_t *state);

static void drive_helicopter(chqstate_t *state);

static void spawn_hazards(chqstate_t *state);
static int sh_find_free(chqstate_t *state,
                        int         B_horz_pos,
                        int         C_distance,
                        int         DE_hittable_offset);

static hazard_handler_t hazard_hit;

static void check_hazard_collisions(chqstate_t *state);

static u8 check_collision(chqstate_t *state,
                          int         default_retval,
                          int         HL,
                          hazard_t   *hazard);

static void advance_hazards(chqstate_t *state);
static void advance_hazard(chqstate_t *state,
                           hazard_t   *IX_hazard,
                           const u8   *IY_base);
static void draw_hazard_sprites(chqstate_t *state,
                                int         B_iterations,
                                const u8   *IY_height);
static void dhs_smoke(chqstate_t *state, u8 *HL_smoke, const u8 *IY_height);
static void dhs_draw(chqstate_t     *state,
                     int             B_x,
                     int             C_y,
                     int             DE_offset,
                     const bitmap_t *HL_bitmaps,
                     const u8       *IY_height);
static void dhs_draw_bitmap(chqstate_t     *state,
                            int             B_x,
                            int             C_y,
                            const bitmap_t *HL_bitmap,
                            const u8       *IY_height);

static void move_hero_car(chqstate_t *state);

static void animate_hero_car(chqstate_t *state);
static void ahc_check_hand_flag(chqstate_t *state);

static void start_chase(chqstate_t *state);

static void smash(chqstate_t *state);

static void draw_debris(chqstate_t *state);

static void draw_hero_car(chqstate_t *state, int A_turn_speed, int B_wobble);

static const carpart_t *draw_hero_car_part(chqstate_t      *state,
                                           int              C_width_bytes,
                                           int              D_y,
                                           int              E_x,
                                           const carpart_t *HL_part);

static void draw_smoke(chqstate_t *state,
                       int         A_anim_frame,
                       int         Adash_flip_flag);

static void draw_cherry_light(chqstate_t *state,
                              int         A_frame_index,
                              int         B_turn_limit,
                              int         C_turn_delta);
static void draw_crash_unflipped(chqstate_t *state, int A_frame_index);

static void draw_crash(chqstate_t *state,
                       int         A_frame_index,
                       int         Bdash_flip_flag,
                       int         Cdash);

static void draw_masked_sprite_rel_car(chqstate_t *state,
                                       int         height,
                                       int         width,
                                       int         y,
                                       int         x,
                                       const u8   *bitmap,
                                       int         Bdash_flip_flag,
                                       int         Cdash,
                                       int         Edash_bitmap_stride);
static void draw_masked_sprite(chqstate_t *state,
                               int         B_height,
                               int         C_width_bytes,
                               int         D_y,
                               int         E_x,
                               const u8   *HL_bitmap_data,
                               int         Bdash_flip_flag,
                               int         Cdash,
                               int         Edash_bitmap_stride);
static void plot_masked_sprite_by_width(chqstate_t *state,
                                        int         A_width_bytes,
                                        u8         *HL_backbuf_addr,
                                        int         Bdash_height,
                                        int         Edash_bitmap_stride,
                                        const u8   *HLdash_bitmap_data);

static u8 *plot_masked_sprite(chqstate_t *state,
                              int         jump_offset,
                              int         height,
                              int         bitmap_stride,
                              const u8   *bitmap_data,
                              u8         *backbuf_addr);

static void plot_masked_sprite_flipped(chqstate_t *state,
                                       int         width_bytes,
                                       u8         *backbuf_addr,
                                       int         height,
                                       int         bitmap_stride,
                                       const u8   *bitmap_data);
static void plot_masked_sprite_flipped_entrypt2(chqstate_t *state,
                                                int         width_bytes,
                                                u8         *backbuf_addr,
                                                int         height,
                                                int         bitmap_stride,
                                                const u8   *bitmap_data);

static void plot_masked_sprite_inverted(chqstate_t *state,
                                        int         A_width_bytes,
                                        u8         *HL_backbuf_addr,
                                        int         Bdash_height,
                                        int         Edash_bitmap_stride,
                                        const u8   *HLdash_bitmap_data);

static void scroll_horizon(chqstate_t *state);

static void update_road_level(chqstate_t *state);

static void layout_road(chqstate_t *state);

static void exit_fork(chqstate_t *state);

static void send_playfield(chqstate_t *state);

static void set_playfield_attrs(chqstate_t *state);

static void read_map(chqstate_t *state);
static void rm_cycle_buffer_offset(chqstate_t *state, u8 *HL_fast_counter);

static void prepare_tunnel(chqstate_t *state);

static void draw_tunnel(chqstate_t *state, u8 *IY_height);

static void draw_road_lanes_change(chqstate_t *state,
                                   int         B_fill_pattern,
                                   int         C_horizon,
                                   int         DE_backbuf,
                                   int         H_left_hand_table_hi,
                                   int         L_row,
                                   u8        **IX_lanesptr,
                                   const u8  **IY_heightptr);

static void draw_road(chqstate_t *state);

static void pre_shift_backdrop(chqstate_t *state);

static void draw_forked_road(chqstate_t *state,
                             int         B_fill_pattern,
                             int         C_counter,
                             int         DE_backbuf,
                             int         L_row,
                             const u8   *IX_lanes,
                             const u8   *IY_height);

static void dr_start_backdrop_fill(chqstate_t *state,
                                   int         DE_backbuf,
                                   int         L_row);
static void build_curve_table(chqstate_t *state, int forked);
static void build_curve_table_fill(chqstate_t *state,
                                   int         DE_roadpos,
                                   s16        *HL_tableend,
                                   int         Bdash_alwayszero);

static void build_height_table(chqstate_t *state);

static int8_t scale_curvature_or_height(int8_t a, int8_t c);

static void entry_48k(chqstate_t *state);
static void entry_128k(chqstate_t *state);
static void entry_common(chqstate_t *state, int A_mode_128k, int B_nrelocs);

void stop_the_tape_48k(chqstate_t *state);

void menu_draw_strings(chqstate_t *state, const u8 *strings);
const u8 *menu_draw_string(chqstate_t *state, const u8 *HL_string);
static void menu_draw_char(int  A_char,
                           int  Fdash,
                           int  Cdash,
                           u8  *DEdash,
                           u8  *HLdash,
                           u8 **DEdash_out,
                           u8 **HLdash_out);

static void clear_screen(chqstate_t *state);

static void redefine_keys_48k(chqstate_t *state);
static u8 redefine_keyscan(chqstate_t *state, u8 *D_keydef_out);
static int define_a_key(chqstate_t *state,
                        int         B_index,
                        int         C_index,
                        int         DE_screen);
static u16 dak_move_down(int DE_screen);

static void setup_interrupts(chqstate_t *state);
static void reset_music(chqstate_t *state);
static void next_pattern(chqstate_t *state);
static void next_pattern_at_addr(chqstate_t *state, const u8 *HL_pataddr);
static void play_music_48k(chqstate_t *state);
static void playdrum_2(chqstate_t *state, int A_speed);
static void playdrum_1(chqstate_t *state, int A_speed);
static void playdrum_start(chqstate_t *state,
                           int         A_speed,
                           int         D_length,
                           u8         *HL_data);
static void playdrum_bank_go(chqstate_t *state,
                             int         Ddash_length,
                             u8         *HLdash_data);
static void playdrum_go(chqstate_t *state, int D_length, u8 *HL_data);

static void start_siren_128k(chqstate_t *state);
static void play_siren_sfx_128k(chqstate_t *state);
static void silence_audio_128k(chqstate_t *state);
static void write_audio_registers_128k(chqstate_t *state);
static void engine_sfx_from_speed_128k(chqstate_t *state);
static void setup_turbo_sfx_128k(chqstate_t *state);
static void play_engine_or_turbo_sfx_128k(chqstate_t *state);
static void handle_perp_caught_128k(chqstate_t *state);
static void reset_paging_128k(chqstate_t *state);
static void attract_mode_128k(chqstate_t *state);

/* ----------------------------------------------------------------------- */

/**
 * $8014: Switch the active stage data to the wanted stage
 *
 * Returns immediately if the wanted stage is already loaded. Otherwise records
 * the new stage number and updates the stage pointer.
 *
 * In the Z80 version this is a full tape-loading routine: it clears the screen,
 * initiates a reverse transition, reads a header from tape to identify the
 * stage, then loads 6896 bytes of stage data to $5C00. All tape handling is
 * removed in C; stage data is pre-loaded as read-only arrays in
 * Stage1Data.c (and future stage files).
 *
 * Conv: Tape loading, header validation, screen clearing and transition setup
 *       are all removed. C switches state->stage to the pre-loaded data table
 *       for the requested stage.
 */
static void load_stage(chqstate_t *state)
{
  int wanted; /* wanted stage number (was A) */

  wanted = state->wanted_stage_number;
  if (wanted == state->current_stage_number)
    return;

  state->current_stage_number = wanted;
  state->stage = stages[wanted - 1]; /* stages[] has no pregame [0] entry */
}

// $80B9 tape_load_stage

// $81DD start_stage_chatter - was hoisted

/**
 * $8204: Derive 48K engine tone parameters from speed and gear
 *
 * Computes the iteration count (nloops) and off/on-phase delay counts for the
 * 48K border-port engine sound. The speed is halved and complemented to give an
 * inverse-speed divisor, right-shifted by 2 and OR'd with 1 to keep it odd and
 * non-zero. In high gear nloops is halved again (higher speed → more loops →
 * higher pitch). In a tunnel, the off-phase delay is reduced from 3 to 1. The
 * computed values are stored in SM fields and play_engine_sfx_48k is called to
 * emit a tone pulse.
 *
 * Conv: Z80 stores nloops and delays via self-modifying LD C,n / LD B,n
 *       instructions inside play_engine_sfx_48k at $8243/$8249/$8251; C stores
 *       to the SM fields engine_sfx.nloops, engine_sfx.off_cycle and
 *       engine_sfx.on_cycle in chqstate.
 */
static void setup_engine_sfx_48k(chqstate_t *state)
{
  int nloops;    /* tone pulse iteration count (was L) */
  int off_cycle; /* off-phase delay loop count (was H) */

  /* Conv: mask to 8 bits — the Z80 CPL and SRLs at $820B-$820E operate on
   * A. Without the mask C's ~ yields a negative int and nloops | 1 stays
   * negative, collapsing every engine burst to a single pulse. */
  nloops    = (((~(state->speed >> 1)) & 0xFF) >> 2) | 1;
  off_cycle = 3;

  if (state->gear == 0)
    nloops >>= 1;

  if (state->tunnel_sfx)
    off_cycle = 1;

  state->engine_sfx.nloops    = nloops;
  state->engine_sfx.off_cycle = off_cycle;
  state->engine_sfx.on_cycle  = 5 - off_cycle;

  play_engine_sfx_48k(state);
}

/**
 * $8234: Emit one 48K border-port engine tone burst
 *
 * Runs only on every 4th call (the counter skips three out of four
 * invocations). Suppressed when the perp-caught phase has the car stopped.
 * Toggles port $FE between 0 and $18 (EAR+MIC) nloops times, with off-phase and
 * on-phase delay loops to tune the pitch. The Z80 inner loop body is: OUT
 * ($FE),0; B DJNZ loops; OUT ($FE),$18; B DJNZ loops; DEC C; JR NZ.
 *
 * Conv: Z80 uses OUT ($FE) to drive the border/speaker port and idle DJNZ
 *       busy-loops to set the duty cycle. C issues the OUTs via speccy->out and
 *       models the busy-loops as speccy->logtime so the host can reconstruct
 *       the pulse timing.
 */
static void play_engine_sfx_48k(chqstate_t *state)
{
  int phase;     /* perp-caught phase; suppresses effect when car is stopped (was A) */
  int counter;   /* per-call skip counter; fires every 4th call (was A) */
  int off_cycle; /* off-phase delay loop count; 0 means 256 as DJNZ (was B) */
  int on_cycle;  /* on-phase delay loop count; 0 means 256 as DJNZ (was B) */
  int nloops;    /* tone pulse iteration count (was C) */

  phase = state->perp_caught_phase;
  if (phase >= PERPCAUGHTPHASE_STOPPED)
    return;

  counter                   = (state->engine_sfx.counter + 1) & 3;
  state->engine_sfx.counter = counter;
  if (counter)
    return;

  /* Conv: DJNZ with B = 0 loops 256 times */
  off_cycle = state->engine_sfx.off_cycle ? state->engine_sfx.off_cycle : 256;
  on_cycle  = state->engine_sfx.on_cycle  ? state->engine_sfx.on_cycle  : 256;

  nloops = state->engine_sfx.nloops;
  do
  {
    state->speccy->out(state->speccy, port_BORDER_EAR_MIC, 0);
    /* $8248-$824C: LD B,$00; DJNZ; LD A,$18 (7 + loop + 7) */
    state->speccy->logtime(state->speccy,
                           14 + DJNZ_LOOP_TSTATES(off_cycle));
    state->speccy->out(state->speccy, port_BORDER_EAR_MIC,
                       port_MASK_EAR | port_MASK_MIC);
    /* $8250-$8255: LD B,$00; DJNZ; DEC C; JR NZ taken (7 + loop + 4 + 12),
     * plus next iteration's $8245 XOR A (4), pre-billed here */
    state->speccy->logtime(state->speccy,
                           27 + DJNZ_LOOP_TSTATES(on_cycle));
  }
  while (--nloops > 0);
}

/**
 * $8258: Run the 48K attract mode demo loop
 *
 * Sets up the attract stage and drives the game in demonstration mode. Each
 * frame: scans for the fire button (returns immediately if pressed), runs a
 * game tick, then draws the "CHASE HQ / PRESS GEAR TO PLAY" messages. The
 * second message blinks by rotating a pattern through RRCA each frame. When the
 * transition is stopped, alternates between showing the credits and copyright
 * messages via setup_overlay_messages.
 *
 * Conv: Z80 uses two self-modifying LD A,n operands: one at $8277 for the RRCA
 *       blink pattern (C field: state->attract_blinker) and one at $828C for
 *       the credits/copyright toggle (C local: blinker). The speed
 *       initialisation (LD HL,$0190; LD ($A24A),HL) is reproduced as
 *       state->speed = INITIAL_ATTRACT_SPEED.
 */
static void attract_mode_48k(chqstate_t *state)
{
  // clang-format off
  /** $82A6: attract_messages */
  static const u8 attract_messages[38] = {
    DRAWCHARSTYLE_DOUBLE,
    attribute_BLACK_OVER_BLACK,
    CHQBACKBUF(0xF02C),
    ZXATTRS(0x594C),
    'C', 'H', 'A', 'S', 'E', ' ', 'H', 'Q' | EOS,

    DRAWCHARSTYLE_SINGLE,
    attribute_BLACK_OVER_BLACK,
    CHQBACKBUF(0xF847),
    ZXATTRS(0x59A7),
    'P', 'R', 'E', 'S', 'S', ' ', 'G', 'E', 'A', 'R', ' ', 'T', 'O', ' ', 'P', 'L', 'A', 'Y' | EOS
  };

  /** $82CC: credits_messages */
  static const u8 credits_messages[84] = {
    10, // initial reveal delay (state->overlay.delay)

    8, // reveal gap before this block
    DRAWCHARSTYLE_SINGLE,
    attribute_RED_OVER_BLACK,
    CHQBACKBUF(0xF086),
    ZXATTRS(0x5A06),
    'P', 'R', 'O', 'G', 'R', 'A', 'M', ' ', ' ', ' ', ' ', ' ', ' ', 'J', 'O', 'B', 'B', 'E', 'E', 'E' | EOS,

    8, // reveal gap before this block
    DRAWCHARSTYLE_SINGLE,
    attribute_RED_OVER_BLACK,
    CHQBACKBUF(0xF0A6),
    ZXATTRS(0x5A46),
    'G', 'R', 'A', 'P', 'H', 'I', 'C', 'S', ' ', ' ', ' ', ' ', ' ', ' ', ' ', ' ', 'B', 'I', 'L', 'L' | EOS,

    0x28, // reveal gap before this block
    DRAWCHARSTYLE_SINGLE,
    attribute_RED_OVER_BLACK,
    CHQBACKBUF(0xF0C6),
    ZXATTRS(0x5A86),
    'M', 'U', 'S', 'I', 'C', ' ', ' ', ' ', ' ', ' ', ' ', ' ', 'J', 'O', 'N', ' ', 'D', 'U', 'N', 'N' | EOS,

    3, // transition_control once done
    DRAWOVERLAY_STOP
  };

  /** $8320: copyright_messages */
  static const u8 copyright_messages[92] = {
    10, // initial reveal delay (state->overlay.delay)

    8, // reveal gap before this block
    DRAWCHARSTYLE_SINGLE,
    attribute_RED_OVER_BLACK,
    CHQBACKBUF(0xF084),
    ZXATTRS(0x5A04),
    '(', 'C', ')', ' ', '1', '9', '8', '9', ' ', 'O', 'C', 'E', 'A', 'N', ' ', 'S', 'O', 'F', 'T', 'W', 'A', 'R', 'E' | EOS,

    8, // reveal gap before this block
    DRAWCHARSTYLE_SINGLE,
    attribute_RED_OVER_BLACK,
    CHQBACKBUF(0xF0A3),
    ZXATTRS(0x5A43),
    '(', 'C', ')', ' ', '1', '9', '8', '8', ' ', 'T', 'A', 'I', 'T', 'O', ' ', 'C', 'O', 'R', 'P', 'O', 'R', 'A', 'T', 'I', 'O', 'N' | EOS,

    8, // reveal gap before this block
    DRAWCHARSTYLE_SINGLE,
    attribute_RED_OVER_BLACK,
    CHQBACKBUF(0xF0C6),
    ZXATTRS(0x5A86),
    'A', 'L', 'L', ' ', 'R', 'I', 'G', 'H', 'T', 'S', ' ', 'R', 'E', 'S', 'E', 'R', 'V', 'E', 'D' | EOS,

    3, // transition_control once done
    DRAWOVERLAY_STOP
  };
  // clang-format on

  int       carry;           /* carry flag used by RRC (carry) */
  int       blinker;         /* credits/copyright toggle; SM at $828C (was $828C) */
  int       keys;            /* keyscan result (was A) */
  const u8 *messages;        /* pointer to current message record (was HL) */
  int       nmessages;       /* number of messages to draw (was B) */
  u8        attract_blinker; /* rotating blink pattern for the second message (was A) */
  int       style;           /* message style byte read from record (was A) */

  carry = 0;

  set_up_stage(state, &state->stage->attract_data);
  blinker      = 0;
  state->speed = INITIAL_ATTRACT_SPEED;
  for (;;)
  {
    CHECK_HOST_QUIT(state);

    keys = keyscan(state);
    if (keys == USERINPUTFLAG_FIRE)
      return;

    drive_attract_demo(state);

    messages        = &attract_messages[0];
    nmessages       = 1;
    attract_blinker = state->attract_blinker;
    RRC(attract_blinker);
    state->attract_blinker = attract_blinker;
    if (!carry)
      nmessages++;

    // Display 'nmessages' messages
    do
    {
      style    = *messages;
      messages = print_message(state, style, messages);
    }
    while (--nmessages > 0);

    if (state->transition_control == TRANSITIONCONTROL_STOP)
    {
      // Alternate between credits and copyright messages
      blinker  ^= 1;
      messages  = &credits_messages[0];
      if (blinker)
        messages = &copyright_messages[0];
      setup_overlay_messages(state, messages);
    }

    transition(state);
    send_playfield(state);
  }
}

/**
 * $83B5: Dispatch siren start to the 128K or 48K audio driver
 *
 * In the Z80, each hook address holds a single JP instruction. On 128K
 * hardware, bank 3 is paged in so the jump target contains the 128K audio code.
 * On 48K hardware, the target is a NOP stub at $8A56. C replaces the paged jump
 * with an explicit mode check throughout all eight hooks.
 */
static void start_siren_hook(chqstate_t *state)
{
  if (state->mode_128k)
    play_siren_sfx_128k(state);
  else
    start_siren_128k(state);
}

/**
 * $83B8: Dispatch engine or siren SFX to the 128K or 48K audio driver
 *
 * See start_siren_hook for the paged-jump dispatch pattern common to all hooks.
 */
static void play_regular_sfx_hook(chqstate_t *state)
{
  if (state->mode_128k)
    play_siren_sfx_128k(state);
  else
    play_engine_sfx_48k(state);
}

/**
 * $83BB: Silence audio via the 128K driver; no-op on 48K
 *
 * See start_siren_hook for the paged-jump dispatch pattern.
 */
static void silence_audio_hook(chqstate_t *state)
{
  if (state->mode_128k)
    silence_audio_128k(state);
}

/**
 * $83BE: Flush audio register writes via the 128K driver; no-op on 48K
 *
 * See start_siren_hook for the paged-jump dispatch pattern.
 */
static void write_audio_registers_hook(chqstate_t *state)
{
  if (state->mode_128k)
    write_audio_registers_128k(state);
}

/**
 * $83C1: Configure the engine SFX via the 128K driver; no-op on 48K
 *
 * See start_siren_hook for the paged-jump dispatch pattern.
 */
static void setup_engine_sfx_hook(chqstate_t *state)
{
  if (state->mode_128k)
    setup_turbo_sfx_128k(state);
}

/**
 * $83C4: Drive engine SFX via the 128K or 48K audio driver
 *
 * See start_siren_hook for the paged-jump dispatch pattern.
 */
static void play_engine_sfx_hook(chqstate_t *state)
{
  if (state->mode_128k)
    play_engine_or_turbo_sfx_128k(state);
  else
    setup_engine_sfx_48k(state);
}

/**
 * $83C7: Play a speech sample via the 128K driver; no-op on 48K
 *
 * See start_siren_hook for the paged-jump dispatch pattern.
 *
 * \param[in] A_sample Index of the sample to play. (was A)
 */
static void play_speech_hook(chqstate_t *state, int A_sample)
{
  if (state->mode_128k)
    play_speech_128k(state, A_sample);
}

/**
 * $83CA: Dispatch attract mode to the 128K or 48K driver
 *
 * See start_siren_hook for the paged-jump dispatch pattern.
 */
static void attract_mode_hook(chqstate_t *state)
{
  if (state->mode_128k)
    attract_mode_128k(state);
  else
    attract_mode_48k(state);
}

/**
 * $83CD: Build the flip table, then loop through attract → game → bank 3
 *
 * Builds a 256-entry byte bit-reversal lookup table at state->flipped: for each
 * index I, flipped[I] is I with its bits in reverse order. The table is
 * computed by iterating over all 256 byte values and rotating each bit out of A
 * (via RLCA) into C (via RR C) eight times.
 *
 * After the table is ready the function enters an infinite outer loop: call
 * attract_mode_hook (returns when the player hits fire), reset game state
 * (overtake bonus, score, stage number, credits), call main_loop, and
 * optionally call the 128K bank 3 bootstrap routine.
 *
 * Conv: Z80 loops back via JR $83CD; C uses for(;;). The five-byte clear (DJNZ
 *       loop) is replaced with memset.
 */
static void bootstrap(chqstate_t *state)
{
  int carry;        /* carry flag used by RLC/RR (carry) */
  u8  C_result;     /* bit-reversed result accumulator (was C) */
  u8 *HL_flipped;   /* pointer walking the 256-byte flip table (was HL) */
  int B_iterations; /* inner loop iteration count, 8 bits per byte (was B) */
  u8  A_index;      /* current table index; bit source for RLC (was A) */

  // Bootstrap is itself a loop
  for (;;)
  {
    CHECK_HOST_QUIT(state);

    /* Build a table of flipped bytes at "$EF00" */
    // It's unclear why this is part of the overall game loop when it's constant.
    carry      = 0;
    C_result   = 0; // Conv: Original didn't initialise C
    HL_flipped = &state->flipped[0];
    do
    {
      B_iterations = 8;
      A_index      = HL_flipped - &state->flipped[0];
      do
      {
        RLC(A_index);
        RR(C_result);
      }
      while (--B_iterations > 0);
      *HL_flipped++ = C_result;
    }
    while (HL_flipped < &state->flipped[256]);

    // Start attract mode.
    attract_mode_hook(state);

    // When attract mode yields then we set up the game.
    state->overtake_bonus_bcd = 0;

    // Clear score_bcd and retry_count.
    memset(&state->score_bcd[0], 0, sizeof(state->score_bcd));
    state->retry_count = 0;

    // Reset wanted_stage_number and credits.
    state->wanted_stage_number = MINSTAGE;
    state->credits             = 2;

    // Run the main game loop.
    main_loop(state);

    // If in 128K mode, call the 128K/bank 3 high score routine.
    if (state->mode_128k)
      bank3_call(state, BANK3_HI_SCORE);
  }
}

/**
 * $8401: Per-stage game loop
 *
 * Drives all stages of the game in sequence. Each iteration loads the wanted
 * stage, runs the pregame radio screen, sets up the stage and then frames
 * through the game until the perp is caught or the player quits. When stage 6
 * is requested, the end screen runs and control returns to bootstrap. Called
 * "main loop" in the skool; it is really a subroutine of bootstrap.
 *
 * Conv: Z80 uses POP / JP to restart the frame loop on stage transition; C uses
 *       nested for(;;) loops and break. The quit path at $8A57 in the Z80 calls
 *       escape_scene then JP $8401; in C escape_scene returns to main_loop
 *       which then returns to bootstrap. Test-mode shortcuts (keys 1–3) are a C
 *       addition; the Z80 has no equivalent.
 */
static void main_loop(chqstate_t *state)
{
  int carry;              /* carry flag used by SRL (carry) */
  int start_speech_index; /* index into the 3-entry speech cycle (was A) */
  int start_speech;       /* speech sample index to play (was A) */
  u8  keys;               /* keyboard state in test mode (was A) */
  u8 *pstart_speech;      /* pointer to start_speech field (was HL) */
  int quit_state;         /* current quit-state value (was A) */

  carry = 0;

  for (;;)
  {
    CHECK_HOST_QUIT(state);

    load_stage(state);

    if (state->wanted_stage_number == MAXSTAGE + 1)
    {
      show_end_screen(state);
      state->wanted_stage_number = MINSTAGE;
      load_stage(state);
      state->wanted_stage_number = MAXSTAGE + 1; // not sure why
      return;
    }

    run_pregame_screen(state);
    while (run_pregame_screen_loop(state)) /* Conv: Split out */
      ;

    set_up_stage(state, &state->stage->stage_data);

    // Cycle start_speech_cycle 3,2,1 then repeat
    start_speech_index = state->start_speech_cycle - 1;
    if (start_speech_index == 0)
      start_speech_index = 3;
    state->start_speech_cycle = start_speech_index;

    // Choose the startup speech sample
    state->start_speech    = (start_speech_index * 4) | 2;
    state->hazards[0].used = HAZARD_USED; // keep perp spawned
    if (state->mode_128k == 0)
      start_chatter(state, 0xFF, chatterblk_start_stage);

    for (;;)
    {
      CHECK_HOST_QUIT(state);

      state->speccy->stamp(state->speccy);
      drive_sfx(state);
      (void) keyscan(state);
      check_time_up(state);
      check_user_input(state);
      read_map(state);
      if (handle_perp_caught(state))
      {
        state->speccy->sleep(state->speccy, 0); // balance the stamp above
        break; // Conv: Original would POP and goto main_loop to cause a restart
      }
      move_hero_car(state);
      spawn_cars(state);
      cycle_counters(state);
      play_regular_sfx_hook(state);
      build_height_table(state);
      scroll_horizon(state);
      play_regular_sfx_hook(state);
      layout_road(state);
      play_regular_sfx_hook(state);
      draw_road(state);
      play_regular_sfx_hook(state);
      layout_objects(state);
      prepare_tunnel(state);
      spawn_hazards(state);
      drive_helicopter(state);
      choose_dirt_and_stones(state);
      play_regular_sfx_hook(state);
      advance_hazards(state);
      layout_dirt_and_stones(state);
      play_regular_sfx_hook(state);
      move_helicopter(state);
      check_scenery_collisions(state);
      play_regular_sfx_hook(state);
      draw_scene_objects(state);
      play_regular_sfx_hook(state);
      animate_hero_car(state);
      speed_score(state);
      update_scoreboard(state);
      calc_overtake_bonus(state);
      play_regular_sfx_hook(state);
      drive_chatter(state);
      draw_smash_bar(state);
      transition(state);
      play_regular_sfx_hook(state);
      send_playfield(state);
      exit_fork(state);
      state->speccy->sleep(state->speccy, MAIN_LOOP_TSTATES);

      if (state->test_mode)
      {
        keys = ~state->speccy->in(state->speccy, port_KEYBOARD_12345) & 0x1F;
        if (keys)
        {
          start_sfx(state, EFFECT_BIP, 4); /* priority 4 */
          silence_audio_hook(state);

          /* RR keys x3, testing carry each time: each carry_out depends only
           * on the tested bit of the original byte, not on carry-in. */
          if (keys & 0x01) // Is bit 0 set? (key 1 to restart the level)
            break;

          if (keys & 0x02) { // Is bit 1 set? (key 2 to load the next level)
            state->wanted_stage_number++;
            break;
          }

          if (keys & 0x04) { // Is bit 2 set? (key 3 to load the end screen)
            state->wanted_stage_number = MAXSTAGE + 1;
            break;
          }

          if (state->credits < 9) // Increment credits unless maxed out at 9
            state->credits++;
        }
      }

      if (state->transition_control == TRANSITIONCONTROL_STOP)
      {
        // Play speech when we see a 1-bit shift out of start_speech.
        pstart_speech = &state->start_speech;
        SRL(*pstart_speech);
        if (carry)
        {
          start_speech   = *pstart_speech;
          *pstart_speech = 0;
          play_speech_hook(state, start_speech);
        }
        else
        {
          quit_state = state->quit_state;
          if (quit_state > 0)
          {
            // Quitting the game is in progress.
            if (quit_state == QUITSTATE_START)
            {
              escape_scene(state); /* tail call */
              return;
            }

            state->quit_state = QUITSTATE_DONE;
            setup_transition(state, TRANSITIONSTRIDE_FORWARD);
          }
        }
      }
      // break; //  temporary
    }
    //break; // temporary
  }
}

/**
 * $852A: Drive the attract mode demo with automatic input
 *
 * Generates simulated user input from the current road position: steers left
 * when the road is biased rightward (roadpos < ROAD_LEFTMOST), right when
 * biased leftward (roadpos >= ROAD_RIGHTMOST), otherwise straight. Adds a
 * gear-change flag whenever the actual gear does not match the speed-derived
 * target gear. Then executes a reduced frame tick (read_map → animate_hero_car)
 * without scoring, hazards or overlay logic.
 *
 * Conv: The host_quit longjmp check is a C addition (the Z80 has no clean-exit
 *       mechanism). The CHECK assert macros are also C-only debug guards. The
 *       sleep() at the end is a timing approximation.
 */
static void drive_attract_demo(chqstate_t *state)
{
  int roadpos; /* current lateral road position (was HL) */
  int input;   /* computed user-input flags (was A) */

  CHECK_HOST_QUIT(state);

  roadpos = state->scenedata.road_pos;
  input   = USERINPUTFLAG_UP | USERINPUTFLAG_RIGHT;
  if (roadpos < ROAD_LEFTMOST)
  {
    input = USERINPUTFLAG_UP | USERINPUTFLAG_LEFT;
    if (roadpos >= ROAD_RIGHTMOST)
      input = USERINPUTFLAG_UP;
  }

  if (state->gear != (state->speed < SPEED_GEAR_CHANGE))
    input |= USERINPUTFLAG_FIRE;

  state->user_input = input;

  state->speccy->stamp(state->speccy);

  read_map(state);
  spawn_cars(state);
  cycle_counters(state);
  build_height_table(state);
  scroll_horizon(state);
  layout_road(state);
  draw_road(state);
  layout_objects(state);
  prepare_tunnel(state);
  spawn_hazards(state);
  choose_dirt_and_stones(state);
  layout_dirt_and_stones(state);
  advance_hazards(state);
  move_hero_car(state);
  check_scenery_collisions(state);
  draw_scene_objects(state);
  animate_hero_car(state); /* tail call */

  state->speccy->sleep(state->speccy, ATTRACT_TSTATES);
}

/**
 * $858C: Initialise the pre-game "CHASE HQ MONITORING SYSTEM" screen
 *
 * Sets up the stage data, starts a reverse transition, clears the playfield and
 * initiates the chatter sequence that describes the current stage's target. The
 * perp car reveal counter is reset to zero so that reveal_perp_car gradually
 * uncovers the car each frame.
 *
 * The pregame frame loop was extracted into run_pregame_screen_loop so the
 * caller can drive it from main_loop.
 *
 * Conv: dont_draw_screen_attrs is set to 1; the Z80 used 0xF8 (non-zero but
 *       with palette bits set). Pregame loop extracted
 *       (run_pregame_screen_loop). Dead code at the end of the Z80 routine
 *       removed.
 */
static void run_pregame_screen(chqstate_t *state)
{
  set_up_stage(state, &state->stage->stage_data);

  state->dont_draw_screen_attrs = 1; // Conv: Was 0xF8.
  setup_transition(state, TRANSITIONSTRIDE_REVERSE);
  set_playfield_attrs(state);
  // Reset the counter in $85E4 that reveals the perp's car
  state->pregame_car_revealed_height = 0;
  start_chatter(state, 0xFF, state->stage->addrof_perp_description);

  // Conv: Pregame loop extracted (below)

  // Conv: Dead code removed
}

/**
 * $85A8: Execute one frame of the pre-game screen
 *
 * Called repeatedly from main_loop until it returns zero. Each frame: draws the
 * pregame scene (perp portrait, speed/distance meters, chatter text), advances
 * the perp car reveal animation, drives the transition and flushes the screen.
 * Returns zero once the transition has completed and the chatter sequence is
 * idle, or immediately if the player presses fire to skip the intro.
 *
 * \return 1 to continue looping; 0 when the pregame screen is complete.
 *
 * Conv: In the Z80 this is the tail of run_pregame_screen ($858C); C splits it
 *       into a separate function so main_loop can control the iteration. The
 *       sleep() call is a frame-timing approximation.
 */
static int run_pregame_screen_loop(chqstate_t *state)
{
  int rc; /* loop/stop flag: 1 = continue, 0 = done */
  rc = 1;

  CHECK_HOST_QUIT(state);

  state->speccy->stamp(state->speccy);

  draw_pregame(state);
  drive_chatter(state);
  reveal_perp_car(state);
  animate_meters(state);
  transition(state);
  send_playfield(state);
  if (state->transition_control == 0)
  {
    if (state->chatter_state == CHATTERSTATE_IDLE)
    {
      rc = 0; // stop
      goto exit;
    }
    if (state->chatter_state < CHATTERSTATE_STOP)
    {
      if (keyscan(state) & USERINPUTFLAG_FIRE)
      {
        drive_chatter_stop(state);
        play_start_noise(state); /* tail call */
        rc = 0;                  // stop
        goto exit;
      }
    }
    else
    {
      setup_transition(state, TRANSITIONSTRIDE_FORWARD);
    }
  }

exit:
  state->speccy->sleep(state->speccy, PREGAME_TSTATES);
  return rc; // loop
}

/**
 * $85E4: Reveal the perpetrator's car progressively from the bottom up
 *
 * Each call increments the reveal height counter by 1, capping at 50. The
 * perp's car sprite is then plotted using that height as a clip limit (so fewer
 * rows show until the counter reaches the sprite's full height). On stage 5 the
 * car is suppressed entirely.
 *
 * Conv: Z80 stores the reveal height in a self-modifying LD A,n operand at
 *       $85EB; C uses state->pregame_car_revealed_height. Z80 banks parameters
 *       via EXX before calling plot_sprite and uses JP (tail call); C passes
 *       parameters directly and calls plot_sprite.
 *
 * Conv: bitmaps_perp_car[0] is shared with the in-race near-frame vehicle
 *       sprite, which is drawn masked when CHQ_ENABLE_MASKED_VEHICLES is
 *       built. Dispatch on BITMAPFLAG_MASKED so this reveal plots the same
 *       mask/data pairs correctly instead of always assuming solid data.
 */
static void reveal_perp_car(chqstate_t *state)
{
  const int MaxHeight = 50;

  int             revealed_height; /* was A */
  const bitmap_t *perp_bitmap;     /* was HL */
  int             width_bytes;     /* was DE */
  int             height;          /* rows to draw: min(revealed_height, lod.height) (was B) */
  const u8       *bitmap;          /* address of the bitmap data read from the LOD (was HL) */

  if (state->wanted_stage_number == 5)
    return; // perp car is hidden on stage 5

  revealed_height = state->pregame_car_revealed_height + 1;
  if (revealed_height > MaxHeight)
    revealed_height--;
  state->pregame_car_revealed_height = revealed_height;

  // Get the largest of the perp car bitmaps
  perp_bitmap = state->stage->bitmaps_perp_car;
  width_bytes = perp_bitmap->width_bytes;
  height      = perp_bitmap->height;
  if (revealed_height < height)
    height = revealed_height;
  bitmap = perp_bitmap->data;

  if (perp_bitmap->flags & BITMAPFLAG_MASKED)
  {
    plot_masked_sprite_by_width(state,
                                width_bytes,
                                ADDRTOBACKBUF(0xF4CD),
                                height,
                                width_bytes,
                                bitmap); /* tail call */
  }
  else
  {
    plot_sprite(state,
                width_bytes,
                ADDRTOBACKBUF(0xF4CD),
                height,
                width_bytes,
                bitmap); /* tail call */
  }
}

/**
 * $860F: Animate the two signal-strength meters on the pregame screen
 *
 * Calls rng twice — once per meter — and uses the sign of the result to nudge
 * the meter level up (positive) or down (negative), clamping to 0–7. Each level
 * is rendered by am_set_attrs as a row of up to seven coloured attribute cells
 * (green = signal, red = noise).
 *
 * Conv: Z80 stores each meter level in a self-modifying LD A,n operand ($8614
 *       and $8631); C uses state->meter_level[0] and [1].
 */
static void animate_meters(chqstate_t *state)
{
  int random; /* signed RNG result; sign determines direction (was A) */
  int level;  /* current meter level, 0–7 (was A) */

  random = (s8) rng(state);
  level  = state->meter_level[0];

  /* Use sign of the random value to enlarge or reduce the apparent meter
   * level.
   */
  if (random < 0)
    if (--level >= 0)
      goto set_level;
  if (++level >= 8)
    --level;
set_level:
  state->meter_level[0] = level;
  am_set_attrs(level, ADDRTOATTRS(0x5A17));
  update_attrs(state, 0x5A17, 7 * 8, 8); /* Conv: added */

  // Update the second meter. Essentially duplicates the above code.
  random = (s8) rng(state);
  level  = state->meter_level[1];

  if (random < 0)
    if (--level >= 0)
      goto set_level2;
  if (++level >= 8)
    --level;
set_level2:
  state->meter_level[1] = level;
  am_set_attrs(level, ADDRTOATTRS(0x5A57));
  update_attrs(state, 0x5A57, 7 * 8, 8); /* Conv: added */
}

/**
 * $8646: Fill a 7-cell attribute bar with green then red segments
 *
 * Writes [counter] green (bright-black-on-green) attribute bytes then
 * `7 − [counter]` red (bright-black-on-red) bytes into consecutive screen
 * attribute cells. Used to draw each signal-strength meter bar on the
 * pregame screen.
 *
 * \param[in] counter Number of green (lit) segments, 0–7. (was A)
 * \param[in] attrs   Pointer to the first attribute cell of the bar. (was HL)
 *
 * Conv: Z80 computes `7 − [counter]` via CPL+ADD A,8 (two's-complement trick on
 *       the low three bits); C uses `7 - counter` directly.
 */
static void am_set_attrs(int counter, u8 *attrs)
{
  int iterations; /* DJNZ loop counter (was B) */

  if (counter)
  {
    iterations = counter;
    do
      *attrs++ = attribute_BRIGHT_BLACK_OVER_GREEN;
    while (--iterations > 0);
  }

  counter = 7 - counter;
  if (counter)
  {
    iterations = counter;
    do
      *attrs++ = attribute_BRIGHT_BLACK_OVER_RED;
    while (--iterations > 0);
  }
}

/**
 * $865A: Draw pregame
 *
 * Interprets a compact command stream in pregame_data[] to paint the pre-game
 * title screen into the back buffer. Commands select a draw direction
 * (horizontal/vertical), set a background attribute colour, set the current
 * write address, or plot one or more 8x1-row tiles from pregame_tiles[]. After
 * the STOP command, prints four overlay message strings via print_message.
 */
static void draw_pregame(chqstate_t *state)
{
  // clang-format off
  /**
   * $7798: pregame_messages
   *
   * Conv: Added unused bytes which original game omitted.
   */
  static const u8 pregame_messages[68] = {
    0xFF, // unused
    attribute_BRIGHT_BLACK_OVER_WHITE,
    CHQBACKBUF(0xF802),
    ZXATTRS(0x5922),
    'C', 'H', 'A', 'S', 'E', ' ', 'H', '.', 'Q', '.', ' ', 'M', 'O', 'N', 'I', 'T', 'O', 'R', 'I', 'N', 'G', ' ', 'S', 'Y', 'S', 'T', 'E', 'M' | EOS,

    0xFF, // unused
    0x60, // must be attr but doesn't seem to do what it should
    CHQBACKBUF(0xF863),
    ZXATTRS(0x59E3),
    'T', 'U', 'N', 'E' | EOS,

    0xFF, // unused
    0x60,
    CHQBACKBUF(0xF8A2),
    ZXATTRS(0x5A62),
    'V', 'O', 'L', 'U', 'M', 'E' | EOS,

    0xFF, // unused
    0x58,
    CHQBACKBUF(0xF077),
    ZXATTRS(0x59D7),
    'S', 'I', 'G', 'N', 'A', 'L' | EOS
  };

  /** $77D8: pregame_data */
  static const u8 pregame_data[207] = {
    0xDC, // Set colour 12 (Bright Green)
    0xE1, // Draw horizontally
    TWOBYTES(0x01F0), // Set address to (1,0)
    0x1F, // Plot tile 0
    0x1C, // Repeat 28
    0x25, // Plot tile 6
    0x20, // Plot tile 1
    TWOBYTES(0x21F0), // Set address to (1,0)
    0x21, // Plot tile 2
    0x1C, // Repeat 28
    0x24, // Plot tile 5
    0x22, // Plot tile 3
    TWOBYTES(0x01F8), // Set address to (1,1)
    0x23, // Plot tile 4
    TWOBYTES(0x1EF8), // Set address to (30,1)
    0x26, // Plot tile 7
    0xDD, // Set colour 13 (Bright Cyan)
    TWOBYTES(0x41F0), // Set address to (1,4)
    0x1F, // Plot tile 0
    0x1C, // Repeat 28
    0x25, // Plot tile 6
    0x20, // Plot tile 1
    TWOBYTES(0xE1F8), // Set address to (1,13)
    0x21, // Plot tile 2
    0x1C, // Repeat 28
    0x24, // Plot tile 5
    0x22, // Plot tile 3
    0xE2, // Draw vertically
    TWOBYTES(0x41F8), // Set address to (1,5)
    0x0A, // Repeat 10
    0x23, // Plot tile 4
    TWOBYTES(0x5EF8), // Set address to (30,5)
    0x0A, // Repeat 10
    0x26, // Plot tile 7
    0xD0, // Set colour 0 (Black)
    0xE1, // Draw horizontally
    TWOBYTES(0x97F0), // Set address to (23,9)
    0x07, // Repeat 7
    0x27, // Plot tile 8
    TWOBYTES(0xB7F0), // Set address to (23,9)
    0x07, // Repeat 7
    0x27, // Plot tile 8
    TWOBYTES(0x49F8), // Set address to (9,5)
    0xDF, // Set colour 15 (Bright White)
    0x2A, // Plot tile 11
    0x2B, // Plot tile 12
    0x09, // Repeat 9
    0x2C, // Plot tile 13
    0x2D, // Plot tile 14
    0x2E, // Plot tile 15
    0x2F, // Plot tile 16
    TWOBYTES(0x69F0), // Set address to (9,4)
    0xDF, // Set colour 15 (Bright White)
    0x35, // Plot tile 22
    0xDD, // Set colour 13 (Bright Cyan)
    0x36, // Plot tile 23
    0x09, // Repeat 9
    0x37, // Plot tile 24
    0x38, // Plot tile 25
    0x39, // Plot tile 26
    0xDF, // Set colour 15 (Bright White)
    0x3A, // Plot tile 27
    TWOBYTES(0x6BF8), // Set address to (11,5)
    0xD6, // Set colour 6 (Yellow)
    0x42, // Plot tile 35
    0x30, // Plot tile 17
    0x30, // Plot tile 17
    0x04, // Repeat 4
    0x31, // Plot tile 18
    0x30, // Plot tile 17
    0x30, // Plot tile 17
    0x43, // Plot tile 36
    TWOBYTES(0x8BF0), // Set address to (11,8)
    0xDE, // Set colour 14 (Bright Yellow)
    0x0A, // Repeat 10
    0x4B, // Plot tile 44
    TWOBYTES(0x8BF8), // Set address to (11,9)
    0x0A, // Repeat 10
    0x4B, // Plot tile 44
    TWOBYTES(0xABF0), // Set address to (11,8)
    0x0A, // Repeat 10
    0x4B, // Plot tile 44
    TWOBYTES(0xABF8), // Set address to (11,9)
    0x0A, // Repeat 10
    0x4B, // Plot tile 44
    TWOBYTES(0xCBF0), // Set address to (11,12)
    0x0A, // Repeat 10
    0x4B, // Plot tile 44
    0xE2, // Draw vertically
    TWOBYTES(0x69F8), // Set address to (9,5)
    0xD7, // Set colour 7 (White)
    0x40, // Plot tile 33
    0xDD, // Set colour 13 (Bright Cyan)
    0x40, // Plot tile 33
    0xD5, // Set colour 5 (Cyan)
    0x06, // Repeat 6
    0x40, // Plot tile 33
    TWOBYTES(0x76F8), // Set address to (22,5)
    0xD7, // Set colour 7 (White)
    0x45, // Plot tile 38
    0xDD, // Set colour 13 (Bright Cyan)
    0x45, // Plot tile 38
    0xD5, // Set colour 5 (Cyan)
    0x06, // Repeat 6
    0x45, // Plot tile 38
    TWOBYTES(0x6AF8), // Set address to (10,5)
    0x03, // Repeat 3
    0x41, // Plot tile 34
    TWOBYTES(0x75F8), // Set address to (21,5)
    0x03, // Repeat 3
    0x44, // Plot tile 37
    0xE1, // Draw horizontally
    TWOBYTES(0xCAF8), // Set address to (10,13)
    0xDD, // Set colour 13 (Bright Cyan)
    0x3B, // Plot tile 28
    0xDE, // Set colour 14 (Bright Yellow)
    0x3C, // Plot tile 29
    0x08, // Repeat 8
    0x3D, // Plot tile 30
    0x3E, // Plot tile 31
    0xDD, // Set colour 13 (Bright Cyan)
    0x3F, // Plot tile 32
    TWOBYTES(0xEAF0), // Set address to (10,12)
    0x46, // Plot tile 39
    0x47, // Plot tile 40
    0x08, // Repeat 8
    0x48, // Plot tile 41
    0x49, // Plot tile 42
    0x4A, // Plot tile 43
    TWOBYTES(0xEAF8), // Set address to (10,13)
    0xDD, // Set colour 13 (Bright Cyan)
    0x0C, // Repeat 12
    0x32, // Plot tile 19
    TWOBYTES(0x84F0), // Set address to (4,8)
    0xDF, // Set colour 15 (Bright White)
    0x28, // Plot tile 9
    0xDD, // Set colour 13 (Bright Cyan)
    0x29, // Plot tile 10
    TWOBYTES(0x84F8), // Set address to (4,9)
    0xDE, // Set colour 14 (Bright Yellow)
    0x33, // Plot tile 20
    0xD5, // Set colour 5 (Cyan)
    0x34, // Plot tile 21
    TWOBYTES(0xC4F0), // Set address to (4,12)
    0xDF, // Set colour 15 (Bright White)
    0x28, // Plot tile 9
    0xDD, // Set colour 13 (Bright Cyan)
    0x29, // Plot tile 10
    TWOBYTES(0xC4F8), // Set address to (4,13)
    0xDE, // Set colour 14 (Bright Yellow)
    0x33, // Plot tile 20
    0xD5, // Set colour 5 (Cyan)
    0x34, // Plot tile 21
    TWOBYTES(0xD8F0), // Set address to (24,13)
    0xDF, // Set colour 15 (Bright White)
    0x28, // Plot tile 9
    0xDD, // Set colour 13 (Bright Cyan)
    0x29, // Plot tile 10
    TWOBYTES(0xD8F8), // Set address to (24,13)
    0xDE, // Set colour 14 (Bright Yellow)
    0x33, // Plot tile 20
    0xD5, // Set colour 5 (Cyan)
    0x34, // Plot tile 21
    TWOBYTES(0xDBF0), // Set address to (27,13)
    0xDF, // Set colour 15 (Bright White)
    0x28, // Plot tile 9
    0xDD, // Set colour 13 (Bright Cyan)
    0x29, // Plot tile 10
    TWOBYTES(0xDBF8), // Set address to (27,13)
    0xDE, // Set colour 14 (Bright Yellow)
    0x33, // Plot tile 20
    0xD5, // Set colour 5 (Cyan)
    0x34, // Plot tile 21
    0x00 // Stop
  };

  /**
   * $78A7: pregame_tiles
   *
   * 45 tiles used to draw the pre-game screen.
   */
  static const pixel_t pregame_tiles[45 * 8] = {
    ________,
    _X_X_X_X,
    __XXXXXX,
    _XXXXXXX,
    __XXXXXX,
    _XXXXXXX,
    __XXXXXX,
    _XXXXXXX,

    ________,
    _X_X_X__,
    XXXXXXX_,
    XXXXXX__,
    XXXXXXX_,
    XXXXXX__,
    XXXXXXX_,
    XXXXXX__,

    __XXXXXX,
    _XXXXXXX,
    __XXXXXX,
    _XXXXXXX,
    __XXXXXX,
    _XXXXXXX,
    __X_X_X_,
    ________,

    XXXXXXX_,
    XXXXXX__,
    XXXXXXX_,
    XXXXXX__,
    XXXXXXX_,
    XXXXXX__,
    X_X_X_X_,
    ________,

    __XXXXXX,
    _XXXXXXX,
    __XXXXXX,
    _XXXXXXX,
    __XXXXXX,
    _XXXXXXX,
    __XXXXXX,
    _XXXXXXX,

    XXXXXXXX,
    XXXXXXXX,
    XXXXXXXX,
    XXXXXXXX,
    XXXXXXXX,
    XXXXXXXX,
    X_X_X_X_,
    ________,

    ________,
    _X_X_X_X,
    XXXXXXXX,
    XXXXXXXX,
    XXXXXXXX,
    XXXXXXXX,
    XXXXXXXX,
    XXXXXXXX,

    XXXXXXX_,
    XXXXXX__,
    XXXXXXX_,
    XXXXXX__,
    XXXXXXX_,
    XXXXXX__,
    XXXXXXX_,
    XXXXXX__,

    X_______,
    X_______,
    X_______,
    X_______,
    XXXXXXXX,
    XXXXXXXX,
    XXXXXXXX,
    XXXXXXXX,

    XXXXX___,
    XXX_____,
    XX___XXX,
    X___X_X_,
    X__X___X,
    __X___XX,
    __XX_XXX,
    __X_XXXX,

    ___XXXXX,
    _____XXX,
    XXX_X_XX,
    X_XXXXXX,
    _XXXX_XX,
    XXXXXXXX,
    XXXXXX_X,
    XXXXXXXX,

    XXXXXXXX,
    XXXXXXXX,
    XXXXXXXX,
    XXXXXXXX,
    XXXXXXXX,
    XXXXXXXX,
    XXXXXX__,
    XXXXXX__,

    XXXXXXXX,
    XXXXXXXX,
    XXXXXXXX,
    XXXXXXXX,
    XXXXXXXX,
    XXXXXXXX,
    ________,
    ________,

    XXXXXXXX,
    XXXXXXXX,
    XXXXXXXX,
    XXXXXXXX,
    XXXXXXXX,
    XXXXXXXX,
    ________,
    ________,

    XXXXXXXX,
    XXXXXXXX,
    XXXXXXXX,
    XXXXXXXX,
    XXXXXXXX,
    XXXXXXXX,
    ________,
    ________,

    XXXXXXXX,
    XXXXXXXX,
    XXXXXXXX,
    XXXXXXXX,
    XXXXXXXX,
    XXXXXXXX,
    ________,
    ________,

    XXXXXXXX,
    XXXXXXXX,
    XXXXXXXX,
    XXXXXXXX,
    XXXXXXXX,
    XXXXXXXX,
    __XXXXXX,
    __XXXXXX,

    XXXXXXXX,
    _X_X_X_X,
    X_X_X_X_,
    ________,
    ________,
    ________,
    ________,
    ________,

    XXXXXXXX,
    _X_X_X_X,
    ________,
    ________,
    ________,
    ________,
    ________,
    ________,

    ________,
    ________,
    XXXXXXXX,
    XXXXXXXX,
    XXXXXXXX,
    XXXXXXXX,
    X_X_X_X_,
    ________,

    __XX_XXX,
    __X_XXXX,
    __XXXXXX,
    X__XXXXX,
    X___XXXX,
    XX___XXX,
    XXX_____,
    XXXXX___,

    XXXXXX_X,
    XXXXXXXX,
    XXXXXX_X,
    XXXXX_XX,
    XXXXXXXX,
    XXX_X_XX,
    _____XXX,
    ___XXXXX,

    XXXXXX__,
    XXXXXX__,
    XXXXXX__,
    XXXXXX__,
    XXXXXX__,
    XXXXXX__,
    XXXXXX__,
    XXXXXX__,

    _XXXXXXX,
    XXXXXXXX,
    XX_X_X_X,
    XXX_X_X_,
    XX_X_X_X,
    XXX_XXXX,
    XX_X_XXX,
    XXX_XXXX,

    XXXXXXXX,
    XXXXXXXX,
    _X_X_X_X,
    X_X_X_X_,
    _X_X_X_X,
    XXXXXXXX,
    XXXXXXXX,
    XXXXXXXX,

    XXXXXXXX,
    XXXXXXXX,
    _X_X_X_X,
    X_X_X_X_,
    _X_X_X_X,
    XXXXXXXX,
    XXXXXXXX,
    XXXXXXXX,

    XXXXXXX_,
    XXXXXXXX,
    _X_X_XXX,
    X_X_X_XX,
    _X_X_XXX,
    XXX_X_XX,
    XXXX_XXX,
    XXX_X_XX,

    __XXXXXX,
    __XXXXXX,
    __XXXXXX,
    __XXXXXX,
    __XXXXXX,
    __XXXXXX,
    __XXXXXX,
    __XXXXXX,

    XXXXXXXX,
    XXXXXXXX,
    XXXXXXXX,
    XXXXXXX_,
    XXXXXX_X,
    XXXXXXX_,
    XXXXXX_X,
    XXXXXX__,

    X_______,
    X_______,
    X_______,
    X_______,
    X_______,
    _X______,
    XX______,
    __XX____,

    ________,
    ________,
    ________,
    ________,
    ________,
    ________,
    ________,
    ________,

    _______X,
    _______X,
    _______X,
    _______X,
    _______X,
    ______XX,
    ______X_,
    ____XX__,

    XXXXXXXX,
    XXXXXXXX,
    XXXXXXXX,
    _XXXXXXX,
    X_XXXXXX,
    _XXXXXXX,
    X_XXXXXX,
    __XXXXXX,

    XXXXXX__,
    XXXXXX__,
    XXXXXX__,
    XXXXXX__,
    XXXXXX__,
    XXXXXX__,
    XXXXXX__,
    XXXXXX__,

    XX_X_XXX,
    XXX_XXXX,
    XX_X_XXX,
    XXX_XXXX,
    XX_X_XXX,
    XXX_XXXX,
    XX_X_XXX,
    XXX_XXXX,

    XXXXXXXX,
    XXXX_X_X,
    XX__X_X_,
    XX______,
    X_X_____,
    XX______,
    X_______,
    XX______,

    XXXXXXXX,
    _X_XXXXX,
    X_X_X_XX,
    _____XXX,
    _______X,
    ______XX,
    _______X,
    ______XX,

    XXXX_XXX,
    XXX_X_XX,
    XXXX_XXX,
    XXX_X_XX,
    XXXX_XXX,
    XXX_X_XX,
    XXXX_XXX,
    XXX_X_XX,

    __XXXXXX,
    __XXXXXX,
    __XXXXXX,
    __XXXXXX,
    __XXXXXX,
    __XXXXXX,
    __XXXXXX,
    __XXXXXX,

    XXXXXX__,
    XXXXXX__,
    XXXXXX__,
    XXXXXXX_,
    XXXXXXXX,
    XXXXXXXX,
    XXXXXXXX,
    _XXXXXXX,

    ____XXXX,
    _____X_X,
    __X_X_X_,
    _X_X_X_X,
    XXXXXXXX,
    XXXXXXXX,
    XXXXXXXX,
    XXXXXXXX,

    XXXXXXXX,
    _X_X_X_X,
    X_X_X_X_,
    _X_X_X_X,
    XXXXXXXX,
    XXXXXXXX,
    XXXXXXXX,
    XXXXXXXX,

    XXXXX___,
    _X_X_X__,
    X_X_X___,
    _X_X_X_X,
    XXXXXXXX,
    XXXXXXXX,
    XXXXXXXX,
    XXXXXXXX,

    __XXXXXX,
    __XXXXXX,
    __XXXXXX,
    _XXXXXXX,
    XXXXXXXX,
    XXXXXXXX,
    XXXXXXXX,
    XXXXXXX_,

    ________,
    ________,
    ________,
    ________,
    ________,
    ________,
    ________,
    ________
  };
  // clang-format on

  int       carry;      /* carry from attribute-address shift computation (carry) */
  const u8 *cmds;       /* pointer walking pregame_data[] command stream (was HL) */
  int       cmd;        /* current command byte from the stream (was A) */
  u16       cmdaddr;    /* current Z80 back-buffer write address from SET_ADDR command (was DE) */
  int       tileidx;    /* tile index into pregame_tiles[] (was A) */
  const u8 *srctile;    /* pointer to the current tile pixel data in pregame_tiles[] (was DE) */
  u8       *backbuf;    /* back-buffer pointer derived from cmdaddr (was HL) */
  int       tile_count; /* number of tiles to repeat from a REPEAT command (was B) */
  int       iterations; /* 8: row counter for one tile; 4: message loop counter (was B) */
  u16       bufoffset;  /* BACKBUF offset after tile draw; encodes column + row field (was BC) */
  int       E;          /* column portion of attribute address: (offset & 0x1F) | row-bit (was E) */
  u8        rows;       /* row field from bufoffset, shifted left for attribute address; bit 6 falls out as the third-of-screen carry (was A at $86B7) */
  int       bgattr;     /* draw_pregame.background: OR'd into attribute cell if non-zero (was A) */
  const u8 *messages;   /* pointer walking pregame_messages[] for print_message calls (was HL) */
  u16       attrs;      /* computed attribute address for the tile just drawn (was DE) */

  carry   = 0;
  cmdaddr = 0; // Conv: pregame_data[] always issues SET_ADDR before the
               // first Plot-tile/Repeat command; this default is never read.

  cmds = &pregame_data[0];
dp_get_command:
  cmd = *cmds;
  if (cmd != PREGAMECMD_STOP)
  {
    cmds++;

    if (cmd < PREGAMECMD_SET_BG_0) // either "Repeat" or "Plot tile"
      goto dp_repeat_or_plot_tile;
    if (cmd < PREGAMECMD_DRAW_BASE) // "Set background colour"
      goto dp_set_bg_colour;
    if (cmd >= PREGAMECMD_SET_ADDR)
      goto dp_set_address;

    // Set direction
    state->draw_pregame.direction = (cmd - PREGAMECMD_DRAW_BASE);
    goto dp_get_command;

dp_set_bg_colour:
    state->draw_pregame.background = (cmd - PREGAMECMD_SET_BG_0) << 3;
    goto dp_get_command;

dp_set_address:
    cmdaddr = (cmd << 8) | *cmds++; // cmd is 0xF0
    goto dp_get_command;

    // $00..$CF could be either "Repeat" or "Plot tile".
dp_repeat_or_plot_tile:
    tile_count = 1;
    if (cmd < PREGAMECMD_REPEAT) { // Multiple tiles
      tile_count = cmd;
      tileidx    = *cmds++;
    }
    else
    {
      tileidx = cmd;
    }
    srctile = &pregame_tiles[(tileidx - PREGAMECMD_REPEAT) * 8];
    backbuf = ADDRTOBACKBUF(cmdaddr);
    do
    {
      // Plot a tile
      iterations = 8; // 8 rows per tile
      do
      {
        *backbuf  = *srctile++;
        backbuf  += 256;
      }
      while (--iterations > 0);

      // Build attribute address from back buffer ptr
      bufoffset = BACKBUFTOOFFSET(backbuf - 256 * 8);
      E     = (bufoffset & 0x1F) | ((bufoffset >> 6) & 0x20); // columns + 1 row
      rows  = (bufoffset & 0xE0);
      carry = (bufoffset & 0x80) >> 7;
      rows <<= 1;

      attrs = (SCREEN_ATTRIBUTES_START_ADDRESS + 256) + E; // playfield attrs base
      if (carry)
        attrs += 256;
      attrs += rows;

      bgattr = state->draw_pregame.background;
      if (bgattr)
        *ADDRTOATTRS(attrs) = bgattr;

      // dp_direction
      if (state->draw_pregame.direction != 1)
      {
        bufoffset = BACKBUFTOOFFSET_M(backbuf);
        // vertical
        if ((bufoffset & 0x0F00) == 0)
        {
          /* $86D2-$86D5 SUB $10. Back-buffer addresses are 1111_LLLL_RRRC_CCCC;
           * the eight INC H's that plotted the tile have just carried LLLL out
           * of its nibble and destroyed the $F marker. Undo that carry, then
           * step RRR to the next character row. In the offset domain the carry
           * shows up as bit 12, so the same correction is -0x1000. */
          bufoffset -= 0x1000;
          bufoffset = (bufoffset & 0xFF00) | (((bufoffset & 0xFF) + 0x20) &
                                              0xFF); // L += 32
        }
      }
      else
      {
        // horizontal
        bufoffset++;
      }

      backbuf  = OFFSETTOBACKBUF(bufoffset);
      srctile -= 8; /* was POP */
    }
    while (--tile_count > 0);
    /* was EX DE,HL ; DE = Back buffer ptr */
    cmdaddr = BACKBUFFER_START_ADDRESS + bufoffset;
    goto dp_get_command;
  } // !CMD_STOP

  // Print strings
  iterations = 4;
  // Conv: Removed (messages-1) adjustment and pregame_messages adjusted.
  messages = &pregame_messages[0];
  do
    messages = print_message(state,
                             DRAWCHARSTYLE_SINGLE_INVERTED,
                             messages);
  while (--iterations > 0);
  update_whole_playfield(state); /* Conv: added */
}

/**
 * $873C: Run the "game over" escape scene
 *
 * Drives the time-limit expiry sequence: silences audio, sets up the escape
 * scene (the perp's car escaping into a tunnel), plays the "game over" chatter,
 * then loops the road/hazard/object pipeline until the perp car clears the
 * tunnel and the chatter finishes. At that point three barriers are activated
 * as the final obstacle.
 *
 * Called from main_loop when escape_scene_requested is set.
 */
static void escape_scene(chqstate_t *state)
{
  // clang-format off
  /** $E2A4: perp_escape_hazards */
  static const u8 perp_escape_hazards[6 + 5] = {
    MAP_HAZARD_WAIT(27),
    MAP_CMD_START_TWO_BARRIERS,
    MAP_HAZARD_WAIT(1),
    MAP_CMD_STOP_BARRIERS,
    /* Conv: original would fall through to perp_escape_curvature, must make it explicit here */
    MAP_HAZARD_WAIT(255),
    MAP_CMD_GOTO(PERP_ESCAPE_CURVATURE_ADDR) // loop
  };

  /** $E2B4: perp_escape_lanes */
  static const u8 perp_escape_lanes[4] = {
    MAP_LANES_3L(53),
    MAP_LANES_TUNNEL_ENTRY(255) // no explicit stop
  };

  /** $871A: escape_scene_data */
  static const scenedata_t escape_scene_data = {
    308, // road_pos
    &perp_escape_curvature[-1],
    &perp_escape_height[-1],
    &perp_escape_lanes[-1],
    &perp_escape_curvature[-1],
    &perp_escape_curvature[-1],
    &perp_escape_hazards[-1],
  };

  /** $8728: escape_scene_perp */
  static const hazard_t escape_scene_perp = {
    HAZARD_USED,
    1,      // distance
    0,
    0,
    0,
    0x4C,   // horz_pos_on_road
    0,
    0,
    {
      0x2C,
      NULL,
    },
    no_op,  // hit_handler (ptr!)
    250,    // speed of hazard
    0,
    0,
    0,
    0,
    0
  };

  /** $8CF4: game_over_message */
  static const u8 game_over_message[20] = {
    0x01, 0x1E, 0x03,
    attribute_BLACK_OVER_BLACK,
    CHQBACKBUF(0xF02B),
    ZXATTRS(0x594B),
    'G', 'A', 'M', 'E', ' ', 'O', 'V', 'E', 'R' | EOS,
    3, 0
  };
  // clang-format on

  silence_audio_hook(state);
  set_up_stage(state, &escape_scene_data);
  state->speed = 250; // speed of camera
  memcpy(&state->hazards[0], &escape_scene_perp, sizeof(escape_scene_perp));
  state->hazards[0].hittable.bitmaps = state->stage->bitmaps_perp_car;
  state->inhibit_collision_detection = 0xFF;
  start_chatter(state, 0xFF, &chatterblk_nancy_berates_hero[0]);

  for (;;)
  {
    CHECK_HOST_QUIT(state);

    // Print "GAME OVER" once the transition has completed.
    if (state->transition_control != TRANSITIONCONTROL_FADE)
      setup_overlay_messages(state, &game_over_message[0]);

    state->speccy->stamp(state->speccy);
    read_map(state);
    build_height_table(state);
    scroll_horizon(state);
    layout_road(state);
    draw_road(state);
    layout_objects(state);
    prepare_tunnel(state);
    spawn_hazards(state);
    advance_hazards(state);
    draw_scene_objects(state);
    update_scoreboard(state);
    drive_chatter(state);
    transition(state);
    send_playfield(state);
    state->speccy->sleep(state->speccy, ESCAPE_SCENE_TSTATES);

    /* $879C-$87A7: keep looping until the tunnel is both visible and close.
     * dt.tunnel_distance counts down as the tunnel nears -- 15 when it is a
     * distant square, 6 once it fills the screen -- so "< 7" is the moment the
     * perp car has reached it. */
    if (state->dt.tunnel_visible == 0 || state->dt.tunnel_distance >= 7)
      continue;

    // Activate the three barriers once close enough
    if (state->hazards[0].distance == 5)
      state->hazards[1].hit_timer =
        state->hazards[2].hit_timer =
          state->hazards[3].hit_timer = -1; // $FF

    state->speed = 0; // Set speed to zero [speed of camera]

    if (state->hazards[0].used == HAZARD_USED ||
        state->chatter_state > CHATTERSTATE_IDLE)
      continue;

    if (state->transition_control == TRANSITIONCONTROL_STOP)
      return;

    if (state->transition_control != TRANSITIONCONTROL_FADE)
      setup_transition(state, TRANSITIONSTRIDE_FORWARD);
  }
}

/**
 * $87DC: Initialise stage state from a scene data block
 *
 * Resets the road buffer, copies the saved game session back into the active
 * state, clears all hazard slots except slot 0, copies the supplied scene data
 * into state->scenedata, pre-shifts the backdrop image, resets the horizon
 * attribute table, disables helicopter and tunnel draw calls, primes the map
 * reader by cycling it 32 times, then sets up a reverse transition, clears the
 * playfield, resets the marquee lights and silences audio.
 *
 * \param[in] scene_data Scene data to load (attract, stage or escape). (was HL)
 *
 * Conv: Z80 uses PUSH HL before zeroing the road buffer (to preserve the data
 *       pointer) and POP HL after; C has no equivalent need. LDIR zero fills
 *       are replaced with memset. Struct assignment replaces field-by- field
 *       LDIR copies.
 */
static void set_up_stage(chqstate_t *state, const scenedata_t *scene_data)
{
  // clang-format off
  /** $A13E: saved_game_state */
  static const session_t saved_game_state = {
    1, // spawn_accumulator
    100, // idle_timer
    USERINPUTFLAGMASK_ALLOW_ALL,
    INITIAL_BOOSTS, // turbos
    0x54, // horizon_level
    20, // perp_halt_counter
    0xFF, // displayed_gear
    { 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF }, // score digits
    15, // sixteenths
    INITIAL_TIME_BCD,
    { 0xFF, 0xFF }, // time_digits
    { 0xFF, 0xFF, 0xFF, 0xFF }, // distance_digits
    1, // no_objects_flag
    0x59BF // horizon_attribute
  };
  #define PERP_INITIAL_DISTANCE (868)

  /** $A159: saved_game_state_perp_hazard */
  static const hazard_t saved_game_state_perp_hazard = {
    0,
    PERP_INITIAL_DISTANCE & 0xFF,
    0,
    0,
    0,
    0x47,
    0,
    0,
    0x2C,
    0x0000,
    perp_behaviour,
    0x003C,
    0xFF,
    0,
    PERP_INITIAL_DISTANCE >> 8,
    2,
    0
  };

  #undef PERP_INITIAL_DISTANCE
  // clang-format on

  int iterations; /* map reader prime loop count (was B) */

  state->roadbufptr = &state->road_buffer[0];
  memset(&state->road_buffer[0], 0, 256);

  state->session    = saved_game_state;
  state->hazards[0] = saved_game_state_perp_hazard;

  memset(&state->hazards[1], 0, sizeof(hazard_t) * (MAXHAZARDS - 1));

  state->ay_regs.chan_a_pitch        = 0;
  state->ay_regs.chan_b_pitch        = 0;
  state->ay_regs.chan_c_pitch        = 0;
  state->ay_regs.noise_pitch         = 0;
  state->ay_regs.mixer               = 0;
  state->ay_regs.chan_a_vol          = 0;
  state->ay_regs.chan_b_vol          = 0;
  state->ay_regs.chan_c_vol          = 0;
  state->ay_regs.env_fine            = 0;
  state->dont_draw_screen_attrs      = 0;
  state->inhibit_collision_detection = 0;
  state->n_hazards                   = 0;
  state->displayed_stage             = 0;
  state->helicopter_control          = 0;
  state->dont_spawn_cars             = 0;
  state->correct_fork                = 0;
  state->floating_arrow              = 0;
  state->cherry_light                = 0;
  state->time_up_state               = 0;
  state->car_y                       = 0;
  state->overtake_bonus_counter      = 0;
  state->trigger_bonus_flag          = 0;
  state->bonus_counter               = 0;
  state->sighted_flag                = 0;
  state->hand_flag                   = 0;
  state->perp_caught_phase           = 0;
  state->transition_control          = 0;
  state->smash_level                 = 0;
  state->smash_counter               = 0;
  state->anim_counter                = 0;
  state->frame_toggle                = 0;
  state->slow_anim_counter           = 0;
  state->sfx_index                   = 0;
  state->sfx_priority                = 0;
  state->siren_enabled               = 0;
  state->turbo_sfx_pitch             = 0;
  state->tunnel_sfx                  = 0;
  state->trigger_righthand_sfx       = 0;
  state->trigger_lefthand_sfx        = 0;
  state->off_road                    = 0;
  state->fast_counter                = 0;
  state->roadbufptr = &state->road_buffer[0];   // $EE00
  state->curvature_byte              = 0;
  state->height_byte                 = 0;
  state->leftside_byte               = 0;
  state->rightside_byte              = 0;
  state->hazards_counter             = 0;
  state->lanes_counter               = 0;
  state->on_dirt_track               = 0;
  state->fork_taken                  = 0;
  state->speed                       = 0;
  state->inclined_counter            = 0;
  state->cornering                   = 0;
  state->boost                       = 0;
  state->smoke                       = 0;
  state->turn_speed                  = 0;
  state->flip_car                    = 0;
  state->gear_lockout                = 0;
  state->gear                        = 0;
  state->allow_spawning              = 0;
  state->distance_bcd[0]             = 0;
  state->distance_bcd[1]             = 0;
  state->incline                     = 0;
  state->prev_road_height            = 0;
  state->horizon_y_accum             = 0;
  state->horizon_y_step              = 0;
  state->current_curvature           = 0;
  state->horizon_curve_index         = 0;
  state->horizon_x_scroll            = 0;
  state->horizontal_adjust           = 0;
  state->horizon_scroll_sub          = 0;
  state->curvature_ticks             = 0;
  state->right_turn                  = 0;
  state->left_turn                   = 0;
  state->fork_visible                = 0;
  state->fork_countdown              = 0;
  state->fork_distance               = 0;
  state->fork_in_progress            = 0;
  state->quit_state                  = 0;
  state->start_speech                = 0;

  state->scenedata = *scene_data;

  pre_shift_backdrop(state);

  // Set backdrop position in horizon table (used to draw attributes)
  state->horizon_attr[0] = 8;
  state->horizon_attr[1] = state->horizon_attr[2] = 0;

  // Disable the helicopter and tunnel drawing calls in draw_scene_objects
  state->dee.draw_tunnel_far_slot   = 0;
  state->dee.draw_helicopter = 0;
  state->dee.draw_tunnel_each_slot   = 0;

  state->rm.hazard_byte = 0; // clear current hazard command
  state->mhc.y_offset   = 0; // reset car jump counter

  state->hazards[0].hittable.bitmaps = state->stage->bitmaps_perp_car;

  // Conv: Duplicate work removed.

  // Run the map reader 32 times
  iterations = 32;
  do
    rm_cycle_buffer_offset(state, &state->fast_counter);
  while (--iterations > 0);

  // Disallow spawning
  state->allow_spawning = 0;

  setup_transition(state, TRANSITIONSTRIDE_REVERSE);

  set_playfield_attrs(state);

  // Clear the lights' BRIGHT bit
  set_up_stage_reset_lights(ADDRTOATTRS(MARQUEELIGHT_LEFT_ATTR_ADDR));
  set_up_stage_reset_lights(ADDRTOATTRS(MARQUEELIGHT_RIGHT_ATTR_ADDR));

  silence_audio_hook(state);
  update_scoreboard(state); /* tail call */
}

/**
 * $8860: Clear the BRIGHT bit from a marquee light attribute block
 *
 * Walks a MARQUEELIGHT_HEIGHT × MARQUEELIGHT_WIDTH block of screen attribute
 * bytes, masking out the ATTR_BRIGHT bit in each cell to return the lights to
 * their dim state. Called twice by set_up_stage (once for each side light).
 *
 * \param[in,out] attrptr Pointer to the top-left attribute cell of the light
 *                        block. (was HL)
 */
static void set_up_stage_reset_lights(u8 *attrptr)
{
  int rows; /* row counter, MARQUEELIGHT_HEIGHT down to 1 (was C) */
  int cols; /* column counter, MARQUEELIGHT_WIDTH down to 1 (was B) */

  rows = MARQUEELIGHT_HEIGHT;
  do
  {
    cols = MARQUEELIGHT_WIDTH;
    do
      *attrptr++ &= ~ATTR_BRIGHT;
    while (--cols > 0);
    attrptr += SCREEN_ATTRIBUTES_ROWBYTES - MARQUEELIGHT_WIDTH;
  }
  while (--rows > 0);
}

/**
 * $8876: Filter user input and dispatch to the active-button handler
 *
 * Suppresses all user input during a FADE transition. Otherwise masks
 * user_input with the stage's input-mask to yield the effective input. If any
 * of the quit, pause or boost bits are set, dispatches to the appropriate
 * handler: quit → check_user_input_quit_key; pause → spin until the button is
 * released then wait for any key then debounce; boost → arm a 60-tick boost and
 * start turbo chatter.
 *
 * Conv: Z80 tests for TRANSITIONCONTROL_FADE with CP $04; C uses the named
 *       constant. The quit-key path at $88A9 is a separate function in C
 *       (check_user_input_quit_key) rather than a fall-through at $88A9.
 */
static void check_user_input(chqstate_t *state)
{
  int transctl;   /* transition control value; FADE suppresses input (was A) */
  u8 *puserinput; /* pointer to user_input field (was HL) */
  int input;      /* masked user input flags (was A) */
  u8 *pboost;     /* pointer to boost timer field (was HL) */
  int keys;       /* keyscan result during pause/debounce loop (was A) */

  transctl   = state->transition_control;
  puserinput = &state->user_input;
  if (transctl == TRANSITIONCONTROL_FADE)
  {
    *puserinput = USERINPUTFLAGMASK_NONE;
    return;
  }

  *puserinput = input = (state->session.user_input_mask & *puserinput);
  if ((input & (USERINPUTFLAG_QUIT | USERINPUTFLAG_PAUSE | USERINPUTFLAG_BOOST)) == 0)
    return;

  if (input & USERINPUTFLAG_QUIT)
  {
    check_user_input_quit_key(state);
    return;
  }

  if ((input & USERINPUTFLAG_PAUSE) == 0)
  {
    // (If it's not pause it's...) Turbo pressed
    pboost = &state->boost;
    if (*pboost > 0 || state->session.turbos == 0)
      return; // already boosting or no turbos remain

    *pboost = 60; // set 60 ticks of boost

    start_chatter(state, 2, &chatterblk_turbo[0]);
    setup_engine_sfx_hook(state); /* tail call */
  }
  else
  {
    // Conv: check_user_input_quit_key hoisted out from here.

    silence_audio_hook(state);
    do
    {
      CHECK_HOST_QUIT(state);
      keys = keyscan(state);
    }
    while (keys & USERINPUTFLAG_PAUSE);
    do
    {
      CHECK_HOST_QUIT(state);
      keys = keyscan(state);
    }
    while ((keys & USERINPUTFLAGMASK_NOT_QUIT) == 0);
    do
    {
      CHECK_HOST_QUIT(state);
      keys = keyscan(state);
    }
    while ((keys & USERINPUTFLAGMASK_NOT_QUIT) != 0);
  }
}

/**
 * $88A9: Initiate the quit sequence when the quit key is pressed
 *
 * Ignores the request if a quit is already in progress. Otherwise stops
 * chatter, fills the attribute file (to blank the screen) and arms the quit
 * state machine so that escape_scene runs on the next transition.
 */
static void check_user_input_quit_key(chqstate_t *state)
{
  if (state->quit_state != QUITSTATE_IDLE)
    return;

  drive_chatter_stop(state);
  fill_attributes(state);

  state->session.user_input_mask = USERINPUTFLAGMASK_ALLOW_NONE;
  state->quit_state              = QUITSTATE_START;
}

/**
 * $88D5: Zero all attribute bytes in the playfield area
 *
 * Sets the 512 attribute bytes covering the lower 16 character rows (the
 * playfield) to black-on-black. The Z80 primes HL = $5900, writes zero to (HL),
 * then LDIRs 511 bytes from $5900 → $5901, producing a rolling zero fill across
 * $5900–$58FF.
 */
static void clear_playfield_attrs(chqstate_t *state)
{
  memset(ADDRTOATTRS(SCREEN_PLAYFIELD_ATTRS_ADDR),
         attribute_BLACK_OVER_BLACK,
         SCREEN_ATTRIBUTES_ROWBYTES * PLAYFIELD_HEIGHT / 8);
  update_whole_playfield(state); /* Conv: added */
}

/**
 * $88E2: Zero all attribute and bitmap bytes in the playfield area
 *
 * Calls clear_playfield_attrs to zero the 512 attribute bytes, then zeros the
 * 4096 bitmap bytes covering the lower 16 character rows. The Z80 uses an LDIR
 * rolling-zero fill for each block.
 */
void clear_playfield(chqstate_t *state)
{
  clear_playfield_attrs(state);
  memset(ADDRTOSCREEN(SCREEN_PLAYFIELD_BITMAP_ADDR),
         ________,
         SCREEN_BITMAP_ROWBYTES * PLAYFIELD_HEIGHT);
  update_whole_playfield_full_width(state); /* Conv: added -- full width so
                                            * the edge columns lose any
                                            * loading screen remnants */
}

/**
 * $88F2: Request a sound effect, replacing the current one if priority allows
 *
 * Stores [index] and [priority] only when no effect is active (curr == 0) or
 * when the incoming [priority] is at least as high as the current one (lower
 * numeric value = higher precedence; 1 is highest). The Z80 tests for zero
 * first (JR Z to assign), then CP C / RET C to bail when the current effect
 * outranks the request.
 *
 * \param[in] index    Sound effect index 1–9, indexing the table at $893C.
 *                     (was B)
 * \param[in] priority Priority; lower value = higher precedence. (was C)
 */
static void start_sfx(chqstate_t *state, int index, int priority)
{
  int A_curr; /* current sfx priority; 0 means no active effect (was A) */

  A_curr = state->sfx_priority;
  if (A_curr == 0 || A_curr >= priority)
  {
    state->sfx_index    = index;
    state->sfx_priority = priority;
  }
}

/**
 * $8903: Drive the SFX state machine
 *
 * Each frame: if not in a tunnel, ORs left and right cornering triggers and
 * queues the cornering SFX if the result is non-zero. Then invokes the engine,
 * siren and register-write hooks. If sfx_index is non-zero, looks up the SFX
 * entry in the 9-entry table ($893C), clears the index and priority, and calls
 * the handler with the entry's two parameters.
 *
 * Conv: Z80 uses RLCA+RLCA to multiply sfx_index by 4 for a 4-byte stride
 *       table; C uses sfx_index−1 as a direct array index into a struct array
 *       and calls the handler via a function pointer.
 */
static void drive_sfx(chqstate_t *state)
{
  /* $893C — four-byte stride: arg1, arg2, hi(handler), lo(handler) */
  static const struct sfxtab
  {
    u8     arg1;
    u8     arg2;
    void (*handler)(chqstate_t *state, int arg1, int arg2);
  } sfx_table[9] = {
    { 0x64, 0x01, sfx_cornering            },
    { 0x08, 0x00, sfx_thud                 },
    { 0x08, 0x00, sfx_crash                },
    { 0x0C, 0x00, sfx_crash                },
    { 0x03, 0x00, sfx_thud                 },
    { 0x1A, 0x04, sfx_cornering_loop_outer },
    { 0x04, 0x78, sfx_cornering_loop_outer },
    { 0x78, 0x78, sfx_bipbow               },
    { 0xC8, 0xC8, sfx_bipbow               },
  };

  const struct sfxtab *sfx; /* pointer to the active SFX table entry (was HL) */

  if (state->tunnel_sfx == 0)
  {
    state->trigger_lefthand_sfx |= state->trigger_righthand_sfx;
    if (state->trigger_lefthand_sfx)
      start_sfx(state, EFFECT_CORNERING, 4); /* priority 4 */
  }

  play_engine_sfx_hook(state);
  play_regular_sfx_hook(state);
  write_audio_registers_hook(state);

  if (state->sfx_index == 0)
    return;

  sfx = &sfx_table[state->sfx_index - 1];

  state->sfx_index    = 0;
  state->sfx_priority = 0;

  sfx->handler(state, sfx->arg1, sfx->arg2);
}

/**
 * $8960: Play the 48K crash sound effect
 *
 * Cycles through a 93-byte waveform table (sfx_crash_table) in state. For each
 * byte, runs an inner loop of [param1] iterations: if the byte's top bit is set
 * the EAR output bit is set, otherwise it is cleared. Each iteration rotates
 * the byte left in place via RLC so the next iteration uses the next bit. The
 * table is modified in place, so successive calls produce a different waveform.
 *
 * \param[in] param1 Inner loop count; controls pulse width. (was D)
 * \param[in] param2 Unused. (was E)
 *
 * Conv: Z80 drives the border port via OUT ($FE); C issues the equivalent write
 *       via speccy->out and models the delay code as speccy->logtime so the
 *       host can reconstruct the pulse timing. RLC (HL) modifies the table in
 *       place, matching the Z80's in-RAM table at $897C.
 */
static void sfx_crash(chqstate_t *state, int param1, int param2)
{
  zxspectrum_t *speccy; /* hoisted state->speccy (Conv: added) */
  int           carry;  /* carry flag used by RLC (carry) */
  u8           *tab;    /* pointer walking sfx_crash_table (was HL) */
  int           j;      /* outer iteration count, 93 bytes (was C) */
  int           i;      /* inner loop counter, param1 times per byte (was B) */
  int           bits;   /* EAR output bit state (was A) */

  NOT_USED(param2);

  speccy = state->speccy;
  carry  = 0;
  tab    = &state->sfx_crash_table[0];
  j      = NELEMS(sfx_crash_table);
  do
  {
    i = param1;
    do
    {
      bits = port_MASK_EAR;
      /* Conv: $896A JR NZ skips the RES when bit 7 is set, so EAR follows
       * bit 7 — the previous C inverted this. */
      if ((*tab & (1 << 7)) == 0)
        bits &= ~port_MASK_EAR; /* i.e. bits = 0 */
      speccy->out(speccy, port_BORDER_EAR_MIC, bits);
      RLC(*tab);
      /* $8970: RLC (HL); NOP; NOP; DJNZ; LD A,$10; BIT 7,(HL); JR —
       * inter-pulse cost 15+4+4+13+7+12+12 (bit-set path) */
      speccy->logtime(speccy, 67);
    }
    while (--i > 0);
    tab++;
    /* $8976: INC HL; DEC C; JP NZ (6+4+10), less the DJNZ not-taken saving */
    speccy->logtime(speccy, 15);
  }
  while (--j > 0);
}

/**
 * $89D9: Play the 48K "thud" impact sound effect
 *
 * Steps through a 32-byte delay table ($89EF). Each byte gives the number of
 * output pulses at the current EAR level. After each group, the EAR bit is
 * toggled. [param1] controls the delay between pulses (larger = lower pitch).
 * Used for car landings ([param1]=8) and hazard hits ([param1]=3).
 *
 * \param[in] param1 Delay multiplier between pulses; larger = lower pitch.
 *                   (was D)
 * \param[in] param2 Unused. (was E)
 *
 * Conv: Z80 drives the border port via OUT ($FE); C issues the equivalent write
 *       via speccy->out and models the delay loops as speccy->logtime so the
 *       host can reconstruct the pulse timing.
 */
static void sfx_thud(chqstate_t *state, int param1, int param2)
{
  /* $89EF — each byte is a toggle-count between EAR-bit flips */
  static const u8 sfx_thud_table[32] = {
    0x02, 0x07, 0x05, 0x02, 0x04, 0x0A, 0x01, 0x04,
    0x09, 0x09, 0x06, 0x45, 0x01, 0x01, 0x04, 0x03,
    0x01, 0x03, 0x31, 0x04, 0x25, 0x02, 0x01, 0xBD,
    0x8E, 0xED, 0x01, 0x01, 0x01, 0x06, 0x07, 0x01
  };

  zxspectrum_t *speccy; /* hoisted state->speccy (Conv: added) */
  int           j;      /* outer iteration count, 32 bytes (was C) */
  const u8     *tab;    /* pointer walking sfx_thud_table (was HL) */
  int           bits;   /* EAR output bit state, toggled between 0 and port_MASK_EAR (was A) */
  int           i;      /* pulse count for this table entry (was B) */

  NOT_USED(param2);

  speccy = state->speccy;
  j      = NELEMS(sfx_thud_table);
  tab    = &sfx_thud_table[0];
  bits   = 0;
  do
  {
    i = *tab;
    do
    {
      speccy->out(speccy, port_BORDER_EAR_MIC, bits);
      /* $89E2: LD E,D; DEC E/JR NZ x param1; DJNZ (4 + loop + 13) */
      speccy->logtime(speccy, 17 + DECJR_LOOP_TSTATES(param1));
    }
    while (--i > 0);
    bits ^= port_MASK_EAR;
    tab++;
    /* $89E8: XOR $10; INC HL; DEC C; JR NZ; LD B,(HL) (7+6+4+12+7), less
     * the DJNZ not-taken saving */
    speccy->logtime(speccy, 31);
  }
  while (--j > 0);
}

/**
 * $8A0F: Play the 48K cornering noise, running every other call
 *
 * Maintains a toggle flag (sfx_cornering_toggle) so that only every other call
 * proceeds to sfx_cornering_loop_outer; the intervening call returns
 * immediately. This halves the rate at which the noise fires. The game always
 * passes duty factor 100 and count 1.
 *
 * \param[in] param1 Duty factor and outer loop count. (was D)
 * \param[in] param2 Inner loop count. (was E)
 *
 * Conv: Z80 uses a self-modifying LD A,n at $8A10 as the toggle; C uses
 *       state->sfx_cornering_toggle. Z80 falls through to
 *       sfx_cornering_loop_outer at $8A17; C calls it.
 */
static void sfx_cornering(chqstate_t *state, int param1, int param2)
{
  state->sfx_cornering_toggle ^= 1;
  if (state->sfx_cornering_toggle)
    return;

  sfx_cornering_loop_outer(state, param1, param2); /* was FALLTHROUGH */
}

/**
 * $8A17: Inner cornering noise loop
 *
 * Runs a random-noise burst: for each of [param2] inner iterations, calls rng
 * and — if bit 4 is set — toggles the EAR+MIC output bit with two delay loops
 * (off-phase: 24−[param1] cycles; on-phase: [param1] cycles). The outer loop
 * runs [param1] times, so heavier cornering (larger [param1]) gives more
 * iterations but shorter individual delays.
 *
 * \param[in] param1 Outer loop count and on-phase delay. (was D)
 * \param[in] param2 Inner loop count. (was E)
 *
 * Conv: Z80 drives the border port via OUT ($FE); C issues the equivalent write
 *       via speccy->out and models the delay loops as speccy->logtime so the
 *       host can reconstruct the pulse timing.
 */
static void sfx_cornering_loop_outer(chqstate_t *state, int param1, int param2)
{
  zxspectrum_t *speccy; /* hoisted state->speccy (Conv: added) */
  int           i;      /* inner loop counter, param2 down to 1 (was C) */
  int           delay;  /* delay loop counter (was B) */

  speccy = state->speccy;
  do
  {
    i = param2;
    do
    {
      /* $8A18: CALL rng; AND $10 */
      speccy->logtime(speccy, RNG_TSTATES + 7);
      if (rng(state) & (1 << 4))
      {
        /* u8 wrap when param1 > 24; B == 0 makes the DJNZ loop 256 times */
        delay = (24 - param1) & 0xFF;
        if (delay == 0)
          delay = 256;
        /* JR Z not taken; LD A; SUB; LD B (7+7+4+4) + DJNZ */
        speccy->logtime(speccy, 22 + DJNZ_LOOP_TSTATES(delay));
        /* $8A25: LD A,$18 (7) */
        speccy->logtime(speccy, 7);
        speccy->out(speccy,
                    port_BORDER_EAR_MIC,
                    port_MASK_EAR | port_MASK_MIC);
        /* $8A29: LD B,D; DJNZ; XOR A (4 + loop + 4) */
        speccy->logtime(speccy, 8 + DJNZ_LOOP_TSTATES(param1));
        speccy->out(speccy, port_BORDER_EAR_MIC, 0);

        /* $8A2F-$8A30: DEC C; JR NZ taken (4+12) */
        speccy->logtime(speccy, 16);
      }
      else
      {
        /* $8A1D: JR Z taken; DEC C; JR NZ (12+4+12) */
        speccy->logtime(speccy, 28);
      }
    }
    while (--i > 0);
  }
  while (--param1 > 0);
}

/**
 * $8A36: Play the 48K "bip-bow" descending tone effect
 *
 * Produces a descending-pitch tone by running 20 outer iterations with a
 * shrinking on-phase delay (B = C each iteration) and a fixed 5-step inner
 * burst. Each inner step: delays [param1] cycles (the initial delay), restores
 * [param1] from [param2], delays 24−C cycles, drives EAR+MIC high, delays C
 * cycles, drives it low. As C counts down from 20 the on-phase shortens and
 * off-phase lengthens, creating the falling pitch.
 *
 * \param[in] param1 Initial per-step delay (restored from [param2] each step).
 *                   (was D)
 * \param[in] param2 Per-step delay reset value. (was E)
 *
 * Conv: Z80 drives the border port via OUT ($FE); C issues the equivalent write
 *       via speccy->out and models the delay loops as speccy->logtime so the
 *       host can reconstruct the pulse timing.
 */
void sfx_bipbow(chqstate_t *state, int param1, int param2)
{
  zxspectrum_t *speccy; /* hoisted state->speccy (Conv: added) */
  int           j;      /* outer iteration counter, 20 down to 1 (was C) */
  int           i;      /* inner burst counter, restored from L each outer step (was H) */
  int           inner;  /* inner burst reset value, 5 (was L) */

  speccy = state->speccy;
  j      = 20;
  i      = inner = 5;
  do
  {
    do
    {
      /* $8A3B: DEC D/JR NZ x param1; LD D,E (loop + 4) */
      speccy->logtime(speccy, 4 + DECJR_LOOP_TSTATES(param1));
      param1 = param2;
      /* $8A3F: LD A,$18; SUB C; LD B,A; DJNZ (7+4+4 + loop) */
      speccy->logtime(speccy, 15 + DJNZ_LOOP_TSTATES(24 - j));
      /* $8A45: LD A,$18 (7) */
      speccy->logtime(speccy, 7);
      speccy->out(speccy,
                  port_BORDER_EAR_MIC,
                  port_MASK_EAR | port_MASK_MIC);
      /* $8A49: LD B,C; DJNZ; XOR A (4 + loop + 4) */
      speccy->logtime(speccy, 8 + DJNZ_LOOP_TSTATES(j));
      speccy->out(speccy, port_BORDER_EAR_MIC, 0);

      /* $8A4F-$8A50: DEC H; JR NZ taken (4+12) */
      speccy->logtime(speccy, 16);
    }
    while (--i > 0);
    i = inner;
  }
  while (--j > 0);
}

/**
 * $8A57: Drive the perp-caught celebration sequence each frame
 *
 * Runs a multi-phase state machine, advancing one phase at a time across
 * successive frames. Returns non-zero only at phase 6, signalling main_loop to
 * skip the rest of the frame and proceed to the next stage.
 *
 * Phase 0 (NONE)      — not in the catch sequence; return 0 immediately.
 * Phase 1 (ALIGNING)  — steers the perp car to x=35 and approaches the hero.
 *                       Once close enough both cars stop and phase advances
 *                       to 2.
 * Phase 2 (STOPPING)  — moves hero car upward (car_y += 4) and scrolls
 *                       road_pos toward ROAD_126; also increments
 *                       fast_counter to keep the road scrolling. Advances to
 *                       phase 3 once car_y reaches 16.
 * Phase 3 (STOPPED)   — counts down 4 frames then triggers the arrest
 *                       overlay and advances to phase 4.
 * Phase 4 (SCORE)     — computes the stage-clear bonus (×100,000, or
 *                       ×10,000 on retry) and time-remaining bonus, formats
 *                       them into score_messages[] and shows the score
 *                       overlay.
 * Phase 5 (FADING)    — advances phase to 6 and starts a forward fade.
 * Phase 6 (ADVANCING) — silences audio, increments wanted_stage_number and
 *                       returns 1 so main_loop skips to the next stage.
 *
 * Conv: At phase 6, the Z80 uses `POP HL; JP $8401` to discard the return
 *       address and jump directly into main_loop, bypassing the rest of the
 *       frame. C returns 1 and the caller skips the loop body instead.
 *
 * Conv: At the phase 5/6 boundary ($8A69) the Z80 banks the remaining phase
 *       value in A' via EX AF,AF' so that A can test transition_control without
 *       losing A. C uses explicit conditionals without banking.
 *
 * Conv: EX AF,AF' pairs throughout the score phase bank ASCII digits via A'; C
 *       uses Adash to hold the banked value.
 *
 * Conv: The Z80 at $8B3D has a known bug (credit: Russell Marks): EX AF,AF'
 *       before LD B,A causes B to receive the wrong (pre-exchange) value, so
 *       the time-bonus increment loop runs zero times for any non-zero low
 *       digit. C applies the fix: B_iterations is assigned from A (the low
 *       digit) directly, before it could be clobbered.
 *
 * \return 1 when phase 6 is reached (advance to next stage); 0 otherwise.
 */
static int handle_perp_caught(chqstate_t *state)
{
  int       carry;          /* carry flag from SBC/RLC operations (carry) */
  int       zero;           /* zero flag from SBC operations (zero) */
  int       phase;          /* perp_caught_phase value read at entry (was A) */
  int       car_y;          /* hero car y position advancing during phase 2 (was A) */
  int       HL_roadpos;     /* road_pos adjusted in phases 2 and 1 (was HL) */
  int       fastcounter;    /* fast_counter incremented during phase 2 (was A) */
  u8        A;              /* general accumulator across phase 3 and score phases (was A) */
  const u8 *HL_messages;    /* pointer to the stage arrest message list (was HL) */
  int       H;              /* high ASCII digit for the stage clear bonus (was H) */
  u8        D;              /* wanted_stage_number, rotated for score increment (was D) */
  int       L;              /* low ASCII digit for the stage clear bonus (was L) */
  int       C;              /* (phase 4) time BCD copy; (phase 1) perp x temp (was C) */
  int       Adash;          /* ASCII digit banked via EX AF,AF' in Z80 (was A') */
  int       B_iterations;   /* score increment loop counter (was B) */
  u8        C_flag;         /* non-zero once a non-space score digit has been seen (was C) */
  u8       *DE;             /* pointer walking score_bcd from the high end (was DE) */
  u8       *HL_score;       /* pointer walking the score message buffer (was HL) */
  int       B_delta;        /* perp horizontal position step: +5 or −5 (was B) */
  int       A_input;        /* hero input flags before moving into C_input (was A) */
  int       C_input;        /* user input flags computed for the hero car (was C) */
  u8       *HL_phc;         /* pointer to session.perp_halt_counter (was HL) */
  int       DE_speed;       /* perp target speed passed to hpc_set_perp_speed (was DE) */
  int       A_perpdistance; /* perp's current distance from the hero (was A) */
  int       HL_speed;       /* current speed in comparisons (was HL) */
  int       HL_speedpushed; /* hero speed saved across a PUSH/POP pair (was HL) */

  carry = 0;
  zero  = 0;

  phase = state->perp_caught_phase;
  switch (phase)
  {
  case PERPCAUGHTPHASE_NONE:
    return 0;
  case PERPCAUGHTPHASE_ALIGNING:
    goto move_perp;
  case PERPCAUGHTPHASE_STOPPING:
    goto phase2;
  case PERPCAUGHTPHASE_STOPPED:
    goto phase3;
  case PERPCAUGHTPHASE_SCORE:
    goto phase4;
  default:
    break;
  }

  // Otherwise 5/6
  if (state->transition_control)
    return 0;
  if (phase == PERPCAUGHTPHASE_FADING)
    goto phase5;

  // Must be 6
  silence_audio_hook(state);
  state->wanted_stage_number++;
  return 1; // Conv: signal to bypass remainder of main loop

phase5:
  state->perp_caught_phase = PERPCAUGHTPHASE_ADVANCING;
  setup_transition(state, TRANSITIONSTRIDE_FORWARD); /* tail call */
  return 0;

phase2:
  car_y = state->car_y;
  if (car_y >= 16)
    goto start_phase_3;
  state->car_y = car_y + 4;

  HL_roadpos = state->scenedata.road_pos + 12;
  if (HL_roadpos >= ROAD_126)
    HL_roadpos = ROAD_126;
  state->scenedata.road_pos = HL_roadpos;

  fastcounter = state->fast_counter + 32;
  if (state->fast_counter + 32 > 255)
    return 0;
  state->fast_counter = fastcounter;
  return 0;

start_phase_3:
  state->perp_caught_phase        = 3;
  state->handle_perp_caught_delay = 4;
  fill_attributes(state); /* tail call */
  return 0;

phase3:
  A                               = state->handle_perp_caught_delay - 1;
  state->handle_perp_caught_delay = A;
  if (A)
    return 0;

  state->perp_caught_phase = PERPCAUGHTPHASE_SCORE;
  HL_messages = state->stage->addrof_arrest_messages;
  setup_overlay_messages_with_transition(state,
                                         TRANSITIONCONTROL_DRAW_MUGSHOTS,
                                         HL_messages); /* tail call */
  return 0;

phase4:
  if (state->mode_128k)
    handle_perp_caught_128k(state);
  if (state->transition_control)
    return 0;
  if (state->mode_128k)
    handle_perp_caught_128k(state);

  state->perp_caught_phase = PERPCAUGHTPHASE_FADING;

  // Calc bonus

  H = '0';
  D = state->wanted_stage_number;
  L = D + '0';

  if (state->retry_count)
  {
    D = (D << 4) | (D >> 4); /* RLC D x4: swap nibbles */

    H = L;
    L = ' ';
  }
  /* Write to CLEAR BONUS line
   * Conv: Split up
   */
  state->score_messages[0x8C6F - SCORE_MESSAGES_BASE] = L;
  state->score_messages[0x8C70 - SCORE_MESSAGES_BASE] = H;

  D = (D << 4) | (D >> 4); /* RLC D x4: swap nibbles */
  increment_score(state, 0, D, 0);

  A = state->session.time_bcd;
  // Write to TIME BONUS line
  state->score_messages[0x8C8A - SCORE_MESSAGES_BASE] = A;
  C = A;
  A = (A >> 4) & 0x0F; /* RLC A x4; AND 0x0F: high nibble */
  if (A)
    goto have_high_digit;

  Adash = ' ';
  goto store_time_bonus_high;

have_high_digit:
  B_iterations  = A;
  A            += '0';
  Adash         = A;
  do
    increment_score(state, 0, 0x05, 0x00); // 50,000 lo,hi,mid
  while (--B_iterations > 0);

store_time_bonus_high:
  A = Adash;
  /* $8B34 EX AF,AF' is a swap: A' takes the old main A, which is 0 on both
   * entry paths, so a zero low digit later stores '0' not the high digit.
   */
  Adash = 0;
  // Write to TIME BONUS line
  state->score_messages[0x8C8A - SCORE_MESSAGES_BASE] = A;
  A = C & 0x0F;
  if (A == 0)
    goto store_time_bonus_low;

  /* The $8B3D EX AF,AF' bug is fixed here: B_iterations takes the low digit
   * directly, so the time-bonus loop runs once per unit as intended. See the
   * prologue.
   */
  B_iterations = A;
  Adash        = A;
  do
    increment_score(state, 0, 0x00, 0x50); // 5,000 lo,hi,mid
  while (--B_iterations > 0);

store_time_bonus_low:
  A = Adash + '0';
  // Write to TIME BONUS line
  state->score_messages[0x8C8B - SCORE_MESSAGES_BASE] = A;

  // Display score
  B_iterations = 4;
  C_flag       = 0; // flag
  DE           = &state->score_bcd[3];
  HL_score     = &state->score_messages[0x8CA8 - SCORE_MESSAGES_BASE];
  do
  {
    A = *DE;
    A = (A >> 4) & 0x0F; /* RLC A x4; AND 0x0F: high nibble */
    if (A)
      goto score_have_high_digit;

    RLC(C_flag); /* test the saw-a-digit flag, not A */
    if (carry)
      goto score_have_high_digit;

    A = ' ';
    goto score_store_high;

score_have_high_digit:
    C_flag  = 0xFF;
    A      += '0';

score_store_high:
    *HL_score++ = A;
    A           = *DE & 0x0F;
    if (A)
      goto score_have_low_digit;

    RLC(C_flag);
    if (carry)
      goto score_have_low_digit;

    A = ' ';
    goto score_store_low;

score_have_low_digit:
    C_flag  = 0xFF;
    A      += '0';

score_store_low:
    *HL_score++ = A;
    DE--;
  }
  while (--B_iterations > 0);

  *--HL_score |= EOS;

  setup_overlay_messages(state, &state->score_messages[0]); /* tail call */
  return 0;

move_perp:
  A       = state->hazards[0].horz_pos_on_road;
  B_delta = 5;
  if (A == 35)
  {
    C = A;
    goto assign_perp_pos;
  }
  else if (A < 35)
    goto change_perp_pos;
  B_delta = -5; // else greater than

change_perp_pos:
  C = A + B_delta;

assign_perp_pos: // $8B9D, entered directly from the "already at 35" test
  A                                  = C;
  state->hazards[0].horz_pos_on_road = A;
  HL_roadpos                         = state->scenedata.road_pos;
  /* Conv: $8BA8 SBC HL,$0105 has carry_in=1 when the perp moved right-to-left
   * ($8B9B ADD A,$FB set carry), making the Z80 test road_pos < 0x0106 in
   * that case; this models carry_in=0 unconditionally (one boundary value).
   */
  carry   = (HL_roadpos < ROAD_LEFTMOST); /* was PUSH/SUB/POP */
  A_input = USERINPUTFLAG_UP | USERINPUTFLAG_RIGHT;
  if (!carry)
    goto assign_hero_pos;

  HL_roadpos -= ROAD_RIGHTMOST;
  carry = (HL_roadpos <= 0); /* Z80: SBC HL,DE with carry_in=1; fires if road_pos <= ROAD_RIGHTMOST */
  A_input = USERINPUTFLAG_UP | USERINPUTFLAG_LEFT;
  if (carry)
    goto assign_hero_pos;

  A_input = USERINPUTFLAG_UP;

assign_hero_pos:
  /* C_input keeps the full input; the AND below only tests the LEFT/RIGHT
   * bits. C_input must retain UP or the hero never accelerates. */
  C_input = A_input;
  if (A_input & (USERINPUTFLAG_LEFT | USERINPUTFLAG_RIGHT))
    goto perp_too_far_away;

  if (state->hazards[0].distance >= 3)
    goto perp_too_far_away;

  HL_phc = &state->session.perp_halt_counter;
  (*HL_phc)--;
  if (*HL_phc)
    goto perp_too_far_away;

  state->speed                = 0;
  state->hazards[0].dist_frac = 0;
  state->hazards[0].distance  = 1;
  state->perp_caught_phase    = PERPCAUGHTPHASE_STOPPING;
  state->smoke                = 3;
  DE_speed                    = 0; // Conv
  goto set_perp_speed;

perp_too_far_away:
  A_perpdistance = state->hazards[0].distance;
  HL_speed       = SPEED_PERP_CHASE;
  if (A_perpdistance < 15)
    /* Conv: $8BEF CPL; ADD A,$0F gives 14-distance (not 16-), and the ADD
     * leaves carry set so the first SBC HL,DE subtracts 21. Z80 edge case
     * distance==14 gives B=0 so DJNZ loops 256 times; here it subtracts 1.
     */
    HL_speed -= 20 * (14 - A_perpdistance) + 1;
  DE_speed = HL_speed; // perp's adjusted speed
  HL_speed        = state->speed; // our speed
  HL_speedpushed  = HL_speed; // PUSH HL
  carry           = (HL_speed < DE_speed);
  HL_speed       -= DE_speed;
  if (!carry)
  {
    C_input  &= ~USERINPUTFLAG_UP;
    carry     = (HL_speed < 50);
    HL_speed -= 50;
    if (!carry)
      C_input |= USERINPUTFLAG_DOWN;
  }
  HL_speed  = HL_speedpushed; // POP HL
  carry     = (HL_speed < SPEED_GEAR_CHANGE);
  HL_speed -= SPEED_GEAR_CHANGE;
  A         = state->gear - carry; // set low speed if speed<SPEED_GEAR_CHANGE
  if (A == 0)
    C_input |= USERINPUTFLAG_FIRE; // change gear
  state->user_input = C_input;

  HL_speed        = state->hazards[0].speed;
  HL_speedpushed  = HL_speed; // PUSH HL
  DE_speed        = SPEED_PERP_MIN;
  carry           = (HL_speed < DE_speed);
  HL_speed       -= DE_speed;
  zero            = (HL_speed == 0);
  HL_speed        = HL_speedpushed; // POP HL
  if (zero || carry)
  goto set_perp_speed; // with DE=70
  HL_speed -= 5;
  DE_speed  = HL_speed;

set_perp_speed:
  hpc_set_perp_speed(state, DE_speed); /* was FALLTHROUGH */
  return 0;
}

/**
 * $8C35: Set the perp car's scripted drive speed
 *
 * Writes the given [speed] to hazards[0].[speed] so that the perp car follows
 * its scripted velocity during the pull-over sequence.
 *
 * The Z80 function is labelled hpc_set_perp_pos_or_accel in the skool because
 * the role of the written field was unclear during disassembly; the C port maps
 * it to the [speed] field of hazards[0].
 *
 * \param[in] speed Scripted drive speed to assign. (was DE)
 */
static void hpc_set_perp_speed(chqstate_t *state, int speed)
{
  state->hazards[0].speed = speed;
}

/**
 * $8C3A: Initiate the pull-over sequence after the perp is fully smashed
 *
 * Called once the player's smash_counter reaches its maximum, signalling that
 * the perp has been disabled. Starts the perp car alignment phase, raises the
 * stop hand, suppresses player input (only pause and quit are allowed), shows
 * the "OK! PULL OVER CREEP!" overlay and sets the perp to its post-arrest
 * scripted drive speed.
 */
static void fully_smashed(chqstate_t *state)
{
  // clang-format off
  /** $8CD6: pull_over_message */
  static const u8 pull_over_message[30] = {
    0x01, 0x1E, 0x02,
    attribute_BLACK_OVER_BLACK,
    CHQBACKBUF(0xF026),
    ZXATTRS(0x5946),
    'O', 'K', '!', ' ', 'P', 'U', 'L', 'L', ' ', 'O', 'V', 'E', 'R', ' ', 'C', 'R', 'E', 'E', 'P', '!' | EOS,
    0, 0
  };
  // clang-format on

  state->perp_caught_phase       = PERPCAUGHTPHASE_ALIGNING;
  state->hand_flag               = HANDFLAG_STOP;
  state->smash_counter           = SMASHCOUNTER_MAX;
  state->session.user_input_mask = USERINPUTFLAG_PAUSE | USERINPUTFLAG_QUIT;
  setup_overlay_messages(state, &pull_over_message[0]);
  hpc_set_perp_speed(state, SPEED_PERP_CAUGHT);
}

/**
 * $8D8F: Drive the scene transition or overlay effect each frame
 *
 * Dispatches on transition_control to perform the per-frame transition work.
 * Non-FADE modes delegate immediately to draw_mugshots, draw_overlay_messages
 * or fill_attributes. FADE mode draws eight pairs of back-buffer stripes per
 * frame by ORing a fade mask into the pixels, stepping through the mask table
 * by transition.frame_stride each frame until transition.nframes reaches zero.
 *
 * The Z80 uses self-modifying instructions to track state: the SM field at
 * $8DA1 holds the remaining frame count, the word at $8DBB holds the current
 * mask pointer and the word at $8DB1 holds the per-frame stride. In C these
 * three values are stored in state->transition.nframes, state->transition.mask
 * and state->transition.frame_stride respectively.
 */
static void transition(chqstate_t *state)
{
  int       mask;        /* fade mask byte ORed into each back-buffer pixel (was E) */
  u16       backbuf;     /* back-buffer high byte packed in u16; L forced per call (was HL) */
  const u8 *maskptr;     /* pointer walking the transition mask table (was HL') */
  int       iterations;  /* shadow iteration count, 8 chunks (was B') */
  u16       backbufcopy; /* saved backbuf restored after the odd-chunk call (was D) */

  switch (state->transition_control)
  {
  case TRANSITIONCONTROL_STOP:
    return;
  case TRANSITIONCONTROL_DRAW_MUGSHOTS:
    draw_mugshots(state); /* tail call */
    return;
  case TRANSITIONCONTROL_OVERLAY_MESSAGES:
    draw_overlay_messages(state); /* tail call */
    return;
  case TRANSITIONCONTROL_FILL_ATTRIBUTES:
    fill_attributes(state); /* tail call */
    return;
  case TRANSITIONCONTROL_FADE:
    break;
  default:
    assert(0);
  }

  if (--state->transition.nframes == 0)
    state->transition_control = TRANSITIONCONTROL_STOP;
  else
    // Advance before use — initial mask points one entry before the first frame
    state->transition.mask += state->transition.frame_stride;

  backbuf    = 0xFF00; /* $8DB7: H=$FF — top-of-back-buffer high byte */
  maskptr    = state->transition.mask;
  iterations = 8;
  do
  {
    mask         = *maskptr;
    backbufcopy  = backbuf; // Conv: Z80 saved only H in D; C saves the full u16
    backbuf      = (backbuf & ~0xFF) | 0xFE;
    transition_fade_chunk(state, mask, ADDRTOBACKBUF(backbuf));
    backbuf -= 8 << 8;
    transition_fade_chunk(state, mask, ADDRTOBACKBUF(backbuf));
    backbuf = backbufcopy - 256; // restore H, step down one row
    maskptr++;
  }
  while (--iterations > 0);
}

/**
 * $8DD8: OR a fade mask into one 8-row stripe of the back buffer
 *
 * Writes [mask] into 30 bytes per row (6 iterations of 5 ORs each) across 8
 * rows, stepping backward through the buffer. The two-byte skip at the end of
 * each row skips the two bytes that fall outside the playfield width. Called
 * twice per chunk by transition — once for the upper stripe and once for the
 * lower stripe 8 rows higher.
 *
 * \param[in] mask    Fade mask byte ORed into each pixel. (was E)
 * \param[in] backbuf Pointer to the last byte of the first row to process.
 *                    (was HL)
 */
static void transition_fade_chunk(chqstate_t *state, int mask, u8 *backbuf)
{
  int rows;       /* outer row counter, 8 rows per stripe (was C) */
  int iterations; /* inner column iteration count, 6 × 5 = 30 bytes per row (was B) */

  NOT_USED(state);

  rows = 8;
  do
  {
    iterations = 6; /* 6 iterations × 5 ORs = 30 bytes written per row */
    do
    {
      *backbuf-- |= mask;
      *backbuf-- |= mask;
      *backbuf-- |= mask;
      *backbuf-- |= mask;
      *backbuf-- |= mask;
    }
    while (--iterations > 0);
    backbuf -= 2; /* skip the 2 bytes beyond the playfield edge */
  }
  while (--rows > 0);
}

/**
 * $8DF9: Set up a new scene transition
 *
 * Picks a random entry from the forward or reverse half of the transition
 * table, then stores the frame count, initial mask pointer and per-frame
 * [stride] into state so that transition() can drive the effect each frame. A
 * positive [stride] (TRANSITIONSTRIDE_FORWARD = 8) selects the first four table
 * entries; a negative [stride] (TRANSITIONSTRIDE_REVERSE = -8) selects the last
 * four.
 *
 * The Z80 stores these values via self-modification: nframes into the operand
 * of `LD A,n` at $8DA1, the mask pointer into the word at $8DBB and the
 * [stride] into the word at $8DB1. C replaces those SM locations with
 * state->transition.nframes, state->transition.mask and
 * state->transition.frame_stride.
 *
 * Conv: Z80 table index is A * 3 into a byte-packed layout; C reads from a
 *       transition_t struct array directly.
 *
 * Conv: Z80 widens the [stride] into BC by setting B = $FF when negative; C
 *       uses a signed int throughout.
 *
 * Conv: Points at non-relocated table transitions_e88e rather than $EC00.
 *
 * \param[in] stride Per-frame mask-pointer step: +8 forward, −8 reverse.
 *                   (was A)
 */
static void setup_transition(chqstate_t *state, int stride)
{
  int                 frame_stride;   /* signed per-frame pointer step (was BC) */
  const transition_t *transition_set; /* base of forward or reverse table half (was DE) */
  const transition_t *transition;     /* randomly chosen entry (was HL) */

  assert(stride == 8 || stride == -8);

  frame_stride = stride;
  transition_set = &transitions[(frame_stride >= 0) ? 0 : 4]; /* select forward or reverse set */

  state->transition.frame_stride = frame_stride;

  transition = &transition_set[rng(state) & 3];

  state->transition.nframes = transition->nframes;
  state->transition.mask    = transition->frames;
  state->transition_control = TRANSITIONCONTROL_FADE;
}

/**
 * $8E29: Propagate the leftmost attribute byte across each playfield row
 *
 * The caller (e.g. scenery_hit) has already set the attribute at column 1 of
 * each row; this routine extends it rightward across the next 28 columns. The
 * Z80 does this with a rolling LDIR: DE = HL + 1, BC = 28, LDIR copies byte 0 →
 * bytes 1..28, then HL advances to the start of the next row. After 16 rows,
 * transition_control is set to TRANSITIONCONTROL_STOP.
 */
static void fill_attributes(chqstate_t *state)
{
  u8 *HL_src;     /* pointer to first attribute of current row (was HL) */
  u8 *DE_dst;     /* destination: HL_src + 1 each iteration (was DE) */
  int A_rows;     /* row counter, 16 down to 1 (was A) */
  int BC_columns; /* column copy count, 28 (was BC) */

  HL_src  = ADDRTOATTRS(0x5901);
  A_rows = 16;
  do
  {
    DE_dst     = HL_src + 1;
    BC_columns = 28;
    do
      *DE_dst++ = *HL_src++;
    while (--BC_columns > 0);
    HL_src += SCREEN_ATTRIBUTES_WIDTH - 28;
  }
  while (--A_rows > 0);

  state->transition_control = TRANSITIONCONTROL_STOP;
  update_whole_playfield(state); /* Conv: added */
}

/**
 * $8E42: Progressively reveal overlay messages into the back buffer
 *
 * Drives the frame-by-frame reveal of a sequence of overlay message blocks
 * (e.g. the arrest bonus screen). Each call draws messages [0..count-1] from
 * the current overlay.message list, then decrements overlay.delay. When the
 * delay reaches zero a new delay is read from the message stream and
 * overlay.count is incremented, causing one additional message to appear on the
 * next call. This continues until a DRAWOVERLAY_STOP sentinel is reached, at
 * which point transition_control is updated from the byte preceding the
 * sentinel to trigger the next state.
 *
 * The Z80 uses self-modification to track state: HL at $8E45 holds the base
 * message pointer, B at $8E46 holds the current count and the delay is the
 * operand at $8E4A. In C these are stored in state->overlay.message,
 * state->overlay.count and state->overlay.delay respectively.
 */
static void draw_overlay_messages(chqstate_t *state)
{
  const u8 *message; /* base pointer to the overlay message stream (was HL) */
  int       count;   /* number of messages to draw this call (was B) */
  int       style;   /* style byte of the current message block (was A) */

  message = state->overlay.message;
  count   = state->overlay.count;
  for (;;)
  {
    if (--count == 0)
    {
      if (--state->overlay.delay)
        return;

      state->overlay.delay = *message; // set new delay
      state->overlay.count++;
      count++;
    }

    style = *++message;
    if (style == DRAWOVERLAY_STOP) // special marker (rename)
      break;

    message = print_message(state, style, message);
  }

  state->transition_control = message[-1];
}

/**
 * $8E6C: Draw one overlay-message block to the back buffer
 *
 * Reads a 6-byte header from messages[], decoding the attribute byte,
 * back-buffer destination address and screen attribute address, then calls
 * draw_string_with_style to render the NUL-terminated string that follows.
 * Returns a pointer to the byte after the NUL so the caller can chain calls.
 *
 * The Z80 banks the [style] byte in A' via EX AF,AF' at entry, reads the header
 * with successive INC HL / LD r,(HL) pairs, then tail-calls $9F99
 * (draw_string_with_style via its alternate entry point).
 *
 * Conv: messages[0] (the flags byte) is skipped with INC HL in the Z80; C reads
 *       messages[1] directly and ignores messages[0].
 *
 * Conv: Z80 preserves BC with PUSH/POP around the call; C locals survive calls
 *       without banking.
 *
 * \param[in] style    Rendering style selector. (was A)
 * \param[in] messages Pointer to the start of the message data block. (was HL)
 * \return             Pointer to the byte following the NUL terminator.
 */
static const u8 *print_message(chqstate_t *state, int style, const u8 *messages)
{
  u8  A_attr;     /* attribute byte for the string (was A) */
  u16 DE_backbuf; /* back-buffer destination address (was DE) */
  u16 BC_target;  /* screen attribute address (was BC) */

  /* Conv: header fields read explicitly rather than via INC HL chains */
  A_attr     = messages[1]; /* messages[0] is the flags byte skipped by INC HL */
  DE_backbuf = wordat(messages + 2);
  BC_target  = wordat(messages + 4);
  messages  += 6;

  return draw_string_with_style(state,
                                A_attr,
                                ADDRTOATTRS(BC_target),
                                ADDRTOBACKBUF(DE_backbuf),
                                messages,
                                style);
}

/**
 * $8E7E: Arm the overlay-message display for a time-up or arrest sequence
 *
 * Convenience wrapper: loads A with TRANSITIONCONTROL_OVERLAY_MESSAGES (2) then
 * falls through to setup_overlay_messages_with_transition. In the Z80 the
 * fall-through is literal; in C it is an explicit call.
 *
 * \param[in] message Pointer to the message data block (delay byte, then
 *                    records). (was HL)
 */
static void setup_overlay_messages(chqstate_t *state, const u8 *message)
{
  setup_overlay_messages_with_transition(state,
                                         TRANSITIONCONTROL_OVERLAY_MESSAGES,
                                         message);
}

/**
 * $8E80: Arm the overlay-message display with a caller-supplied transition code
 *
 * Stores the four values needed by draw_overlay_messages so that the main loop
 * starts rendering the [message] sequence on the next frame.
 *
 * The Z80 uses self-modifying code at $8E49/$8E43/$8E46 (inside
 * draw_overlay_messages) to store the delay, [message] pointer and initial
 * count; C stores them in state fields with equivalent semantics.
 *
 * Conv: Z80 SM writes to instructions inside draw_overlay_messages; C uses
 *       struct fields overlay.delay, overlay.message and overlay.count.
 *
 * \param[in] transition Transition mode to activate (e.g.
 *                       TRANSITIONCONTROL_OVERLAY_MESSAGES). (was A)
 * \param[in] message    Pointer to the message data block; message[0] is the
 *                       frame delay. (was HL)
 */
static void setup_overlay_messages_with_transition(chqstate_t *state,
                                                   int         transition,
                                                   const u8   *message)
{
  state->transition_control = transition;
  state->overlay.delay      = message[0];  /* $8E83–$8E84 SM frame delay */
  state->overlay.message    = &message[1]; /* $8E87–$8E88 SM message pointer */
  state->overlay.count      = 1;           /* $8E8B–$8E8D SM initial count */
}

/**
 * $8E91: Draw the perp's and officers' mugshots to the back buffer
 *
 * Draws three 4×5-character (32×40-pixel) face bitmaps to the back buffer: the
 * perp (from stage data), Tony (bitmap_faces row 2) and Raymond (row 1). Each
 * face is drawn from the end of its bitmap upwards via draw_mugshot. Afterwards
 * falls through to draw_overlay_messages via JR in the Z80.
 *
 * Conv: Z80 loads the perp mugshot address from ($5CF0) — the end of the
 *       per-stage mugshot data; C reads it from
 *       state->stage->addrof_perp_mugshot_attributes.
 *
 * Conv: Z80 JR $8E42 tail-calls draw_overlay_messages; C calls it directly.
 */
static void draw_mugshots(chqstate_t *state)
{
  draw_mugshot(state,
               0x48A5,
               0xFF88,
               state->stage->addrof_perp_mugshot_attributes);
  draw_mugshot(state,
               0x48B4,
               0xFF97,
               &bitmap_faces[2 * FACEBYTES + FACEBITMAPBYTES]);
  draw_mugshot(state,
               0x48B9,
               0xFF9C,
               &bitmap_faces[1 * FACEBYTES + FACEBITMAPBYTES]);

  draw_overlay_messages(state);
}

/**
 * $8EB7: Copy one mugshot bitmap into the back buffer and set its attributes
 *
 * Copies FACEBITMAPBYTES (160 = 32×5 pixels) of bitmap data from the byte
 * immediately before [HL_mugshot] down to the back buffer at [DE_backbuf]. The
 * copy proceeds four bytes at a time (four LDD instructions per iteration),
 * each batch writing one four-byte slice across a 4-pixel-wide column and then
 * advancing the back-buffer pointer to the previous scanline via prev_buf_row.
 * After all bytes are copied, falls through to plot_face_attributes.
 *
 * The Z80 PUSH HL / POP HL preserves the mugshot pointer so that the attribute
 * address is still in HL after the loop. C preserves it in HL_saved.
 *
 * Conv: Z80 LDD copies (HL)→(DE) with decrement; C indexes backbuffer directly.
 *
 * Conv: Z80 PUSH/POP HL saves the mugshot attributes pointer; C uses HL_saved.
 *
 * Conv: Z80 DEC H / rollover for scanline advance; C uses prev_buf_row().
 *
 * Conv: JP PO branches when BC wraps to zero after LDD; C checks counter == 0.
 *
 * \param[in] BC_attrs   Screen attribute address for the face. (was BC)
 * \param[in] DE_backbuf Back-buffer address of the last bitmap byte. (was DE)
 * \param[in] HL_mugshot Pointer to the start of the mugshot attribute data; the
 *                       bitmap immediately precedes it. (was HL)
 */
static void draw_mugshot(chqstate_t *state,
                         int         BC_attrs,
                         int         DE_backbuf,
                         const u8   *HL_mugshot)
{
  const u8 *HL_saved; /* saved HL: mugshot attribute pointer (was PUSH HL / POP HL) */
  int       BC_count; /* remaining bytes to copy; JP PO exits when 0 (was BC) */

  HL_saved  = HL_mugshot--; /* step back to end of bitmap data */
  BC_count = FACEBITMAPBYTES;
  for (;;)
  {
    DE_backbuf -= BACKBUFFER_START_ADDRESS; /* Conv: Z80 address → array offset */
    state->backbuffer[DE_backbuf--] = *HL_mugshot--; BC_count--;
    state->backbuffer[DE_backbuf--] = *HL_mugshot--; BC_count--;
    state->backbuffer[DE_backbuf--] = *HL_mugshot--; BC_count--;
    state->backbuffer[DE_backbuf--] = *HL_mugshot--; BC_count--;
    DE_backbuf += BACKBUFFER_START_ADDRESS; /* Conv: offset → Z80 address */
    DE_backbuf += 4;   /* restores E to pre-LDD value (Conv: see above) */
    if (BC_count == 0) /* $8EC7 JP PO — parity overflow = BC wrapped to 0 */
      break;

    DE_backbuf = prev_buf_row(DE_backbuf);
  }

  plot_face_attributes(state, BC_attrs, HL_saved);
}

/**
 * $8EE7: Draw the smash-counter bar in the back buffer
 *
 * The bar runs vertically on the right edge of the playfield. It is composed of
 * three sections drawn bottom-to-top:
 *
 * BorderHeight (2) solid rows at the bottom. smash_counter segments, each 3
 * rows (2 dashed + 1 solid gap). Remaining solid rows up to the total bar
 * height.
 *
 * Returns early (invisible bar) when the perp has not yet been sighted or when
 * the perp has been stopped (perp_caught_phase >= PERPCAUGHTPHASE_STOPPED).
 *
 * The Z80 uses D=$0F (scanline mask) and E=$10 (row stride) for the
 * prev-scanline address arithmetic; C abstracts this into prev_buf_row().
 *
 * Conv: Z80 uses EX AF,AF' to preserve smash_counter across the segment call; C
 *       keeps it in A_nsmashsegs which survives the call naturally.
 *
 * Conv: Z80 computes nsolid as CPL(A*3)+$3F (bit-complement + 63); C uses the
 *       equivalent arithmetic expression.
 */
static void draw_smash_bar(chqstate_t *state)
{
  const int MaxSegments    = SMASHCOUNTER_MAX; /* maximum smash-counter value */
  const int SegmentHeight  = 3;                /* scanlines per segment */
  const int BorderHeight   = 2;                /* solid border rows top and bottom */
  const int TotalBarHeight = MaxSegments * SegmentHeight + BorderHeight * 2;

  u16 HL_backbuf;   /* back-buffer address walking upward through the bar (was HL) */
  int A_nsmashsegs; /* current smash_counter value; banked to A' around $8F05 (was A) */
  int B_nsolid;     /* number of solid rows to fill above the segments (was B) */

  if (state->sighted_flag == 0 ||
      state->perp_caught_phase >= PERPCAUGHTPHASE_STOPPED)
    return;

  HL_backbuf = 0xF7A2; /* bottom of bar in back buffer */

  HL_backbuf   = draw_smash_bar_solid_bit(state, BorderHeight, HL_backbuf);
  A_nsmashsegs = state->smash_counter;
  if (A_nsmashsegs > 0)
    HL_backbuf = draw_smash_bar_segments(state, A_nsmashsegs, HL_backbuf);

  B_nsolid = TotalBarHeight - BorderHeight - A_nsmashsegs * SegmentHeight;
  (void) draw_smash_bar_solid_bit(state, B_nsolid, HL_backbuf);
}

/**
 * $8F13: Draw smash-counter segments (dashed pairs with a solid gap)
 *
 * Each segment is three scanlines: two dashed (X______X) rows and one solid row
 * drawn by draw_smash_bar_solid_bit. The loop runs nsegs times upward through
 * the back buffer.
 *
 * The Z80 uses the DEC H / rollover pattern for prev-scanline movement; C uses
 * prev_buf_row() throughout.
 *
 * \param[in] C_nsegs    Number of segments to draw. (was C)
 * \param[in] HL_backbuf Back-buffer address at which to start. (was HL)
 * \return               Back-buffer address after the last row written.
 */
static u16 draw_smash_bar_segments(chqstate_t *state,
                                   int         C_nsegs,
                                   int         HL_backbuf)
{
  do
  {
    *ADDRTOBACKBUF(HL_backbuf) = X______X;
    HL_backbuf                 = prev_buf_row(HL_backbuf);
    *ADDRTOBACKBUF(HL_backbuf) = X______X;
    HL_backbuf                 = prev_buf_row(HL_backbuf);
    HL_backbuf                 = draw_smash_bar_solid_bit(state, 1, HL_backbuf);
  }
  while (--C_nsegs > 0);
  return HL_backbuf;
}

/**
 * $8F47: Draw a run of solid (fully filled) smash-bar scanlines
 *
 * Writes $FF (XXXXXXXX) to nrows consecutive scanlines, walking upward through
 * the back buffer with prev_buf_row(). Used for both the border rows and the
 * solid fill above the segments.
 *
 * \param[in] B_nrows    Number of solid rows to draw. (was B)
 * \param[in] HL_backbuf Back-buffer address at which to start. (was HL)
 * \return               Back-buffer address after the last row written.
 */
static u16 draw_smash_bar_solid_bit(chqstate_t *state,
                                    int         B_nrows,
                                    int         HL_backbuf)
{
  do
  {
    *ADDRTOBACKBUF(HL_backbuf) = XXXXXXXX;
    HL_backbuf                 = prev_buf_row(HL_backbuf);
  }
  while (--B_nrows > 0);
  return HL_backbuf;
}

/**
 * $8F5F: Draw scene objects
 *
 * Draws all non-road, non-hero scene elements each frame: road-edge scenery
 * (signs, poles, trees, barriers), the perp-vehicle floating arrow, overhead
 * objects (bridges), and hazard cars via draw_hazard_sprites. Adjusts
 * height_table and clamped_heights by +32 to convert from road-buffer
 * coordinates to screen coordinates, then walks the object table for the
 * current road section drawing each object through its type-specific callback.
 */
static void draw_scene_objects(chqstate_t *state)
{
  // clang-format off
  // Conv: Made these bitmap_t's and used NULL for the pre-shifted bitmap field.
  /** $E1DF: floating_arrow_left_defn */
  static const bitmap_t floating_arrow_left_defn = {
    3, BITMAPFLAG_MASKED, 21, bitmap_arrow, NULL
  };

  /** $E1E4: floating_arrow_right_defn */
  static const bitmap_t floating_arrow_right_defn = {
    3, BITMAPFLAG_MASKED | BITMAPFLAG_FLIPPED, 21, bitmap_arrow, NULL
  };
  // clang-format on

  u8             *HL_height_table;     /* pointer walking height_table[], adjusted +32 (was HL) */
  u8             *DE_clamped_heights;  /* pointer walking clamped_heights[], adjusted +32 (was DE) */
  int             B_iterations;        /* loop counter for table-adjustment and object passes (was B) */
  u8             *IY_height_table;     /* pointer into height_table for per-object calls (was IY) */
  u8             *HL_roadbuf;          /* pointer into road_buffer for right-side object scan (was HL) */
  s16            *IX_table_ea00;       /* pointer into xpos.centre at offset 88 ($EAB0) (was IX) */
  int             A_obj;               /* current object byte from the road buffer (was A) */
  int             A_floating_arrow;    /* non-zero when the floating target arrow should be drawn (was A) */
  const bitmap_t *HL_arrow_defn;       /* pointer to the floating arrow bitmap definition (was HL) */
  int             E_x;                 /* horizontal position for the arrow draw (was E) */
  int             D_y;                 /* vertical position for the arrow draw (was D) */
  int             C_width_bytes;       /* sprite byte width for the arrow (was C) */
  int             Bdash_flip_flag;     /* flip flag banked at EXX for the arrow draw (was B') */
  int             Edash_bitmap_stride; /* bitmap stride banked at EXX for the arrow draw (was E') */
  int             Cdash;               /* start offset banked at EXX for the arrow draw (was C') */
  int             B_height;            /* sprite row count for the arrow (was B) */
  const u8       *HL_bitmap;           /* pointer to arrow pixel data (was HL) */
  int             E_obj;               /* object index used to look up the object table entry (was E) */
  const obj_t    *HL_obj;              /* pointer to the current scene object descriptor (was HL) */

  assert(state->stage != NULL);
  assert(state->roadbuf_start == &state->road_buffer[0]);
  assert(state->roadbuf_end   == &state->road_buffer[256]);

  state->ddas.particle = (u8 *) state->xpos.fork_right + 0x28; // $ED28
  state->dhs.xpos_table = &state->xpos.centre_left[0];
  assert(state->ddas.particle >= (u8 *) &state->xpos.fork_right[0] &&
         state->ddas.particle < (u8 *) &state->xpos.fork_right[128]);
  assert(state->dhs.xpos_table >= &state->xpos.centre_left[0] &&
         state->dhs.xpos_table < &state->xpos.centre_left[128]);

  HL_height_table    = &state->height_table[1];
  DE_clamped_heights = &state->clamped_heights[0];
  B_iterations       = ROAD_SLOT_COUNT;
  do
  {
    assert(HL_height_table >= &state->height_table[0]
           && HL_height_table < &state->height_table[PERSP_TABLE_COLS]);
    assert(DE_clamped_heights >= &state->clamped_heights[0]
           && DE_clamped_heights < &state->clamped_heights[ROAD_SLOT_COUNT]);
    *HL_height_table++    += 32;
    *DE_clamped_heights++ += 32;
  }
  while (--B_iterations > 0);
  assert(HL_height_table == &state->height_table[PERSP_TABLE_COLS]);
  assert(DE_clamped_heights == &state->clamped_heights[ROAD_SLOT_COUNT]);

  IY_height_table = &state->height_table[ROAD_SLOT_COUNT];
  assert(IY_height_table == &state->height_table[ROAD_SLOT_COUNT]);
  if (state->dee.draw_tunnel_far_slot)
    draw_tunnel(state, IY_height_table);
  IY_height_table--;
  assert(IY_height_table == &state->height_table[20]);

  HL_roadbuf = ROADBUF_FWD2PTR(115); // right side objects
  assert(HL_roadbuf >= state->roadbuf_start
         && HL_roadbuf < state->roadbuf_end);

  IX_table_ea00 = &state->xpos.centre[88]; // $EAB0
  assert(IX_table_ea00 == &state->xpos.centre[88]);
  B_iterations = 20; // iterations
  do
  {
    assert(B_iterations >= 1 && B_iterations <= 20);
    assert(HL_roadbuf >= state->roadbuf_start
           && HL_roadbuf < state->roadbuf_end);
    assert(IY_height_table >= &state->height_table[0]
           && IY_height_table < &state->height_table[PERSP_TABLE_COLS]);
    assert(IX_table_ea00 >= &state->xpos.centre[0]
           && IX_table_ea00 < &state->xpos.centre[128]);

    if (state->n_hazards)
      draw_hazard_sprites(state, B_iterations, IY_height_table);

    draw_dirt_and_stones(state, B_iterations, IY_height_table);

    if (state->dee.draw_helicopter)
      draw_helicopter(state, B_iterations, IY_height_table);

    if (state->dee.draw_tunnel_each_slot)
      draw_tunnel(state, IY_height_table);

    A_obj = *HL_roadbuf; // fetch right side object from road buffer
    assert(A_obj <= 9);  // object indices are 0..9
    if (A_obj)
      goto right_hand_stuff;

continue_after_right_hand_done:
    IX_table_ea00++;
    WRAP_ASSIGN(HL_roadbuf, 32,
             state->roadbuf_start); // advance to left-side column
    assert(HL_roadbuf >= state->roadbuf_start
           && HL_roadbuf < state->roadbuf_end);

    A_obj = *HL_roadbuf; // fetch left side object from road buffer
    assert(A_obj <= 9);  // object indices are 0..9
    if (A_obj)
      goto left_hand_stuff;

continue_after_left_hand_done:
    IX_table_ea00++;
    WRAP_ASSIGN(HL_roadbuf, -33, state->roadbuf_start); // retreat one row
    assert(HL_roadbuf >= state->roadbuf_start
           && HL_roadbuf < state->roadbuf_end);

    IY_height_table--;
  }
  while (--B_iterations > 0);
  assert(IY_height_table == &state->height_table[0]);
  assert(IX_table_ea00 ==
         &state->xpos.centre[128]); // one-past-end after 20*2 advances from [88]

  if (state->dee.draw_helicopter)
    return;

  A_floating_arrow = state->floating_arrow;
  if (A_floating_arrow == 0)
    return;

  // Draw the floating arrow
  assert(A_floating_arrow == 1 || A_floating_arrow == 2);
  if (A_floating_arrow == 1)
  {
    HL_arrow_defn = &floating_arrow_left_defn;
    E_x           = 120;
  }
  else
  {
    HL_arrow_defn = &floating_arrow_right_defn;
    E_x           = 128;
  }
  assert(HL_arrow_defn != NULL);
  assert(HL_arrow_defn->data != NULL);
  assert(E_x == 120 || E_x == 128);
  D_y           = 48;
  C_width_bytes = HL_arrow_defn->width_bytes;
  assert(C_width_bytes == 3); // both arrow bitmaps have width_bytes=3
  Bdash_flip_flag     = HL_arrow_defn->flags >> 1;
  Edash_bitmap_stride = C_width_bytes;
  assert(Edash_bitmap_stride == C_width_bytes);
  Cdash        = 0; // this must be passed in
  B_height      = HL_arrow_defn->height;
  assert(B_height == 21); // both arrow bitmaps have height=21
  assert(B_height > 0);
  HL_bitmap      = HL_arrow_defn->data;
  assert(HL_bitmap != NULL);
  draw_masked_sprite(state,
                     B_height,
                     C_width_bytes,
                     D_y,
                     E_x,
                     HL_bitmap,
                     Bdash_flip_flag,
                     Cdash,
                     Edash_bitmap_stride); /* tail call */
  return;

right_hand_stuff:
  E_obj = A_obj;
  assert(E_obj >= 1
         && E_obj <= 9); // valid index range given base ptr at [-1] of a 9-element array
  assert(state->stage->addrof_right_hand_objects != NULL);
  // assert(B_height != 255);
  if (((u8 *)IX_table_ea00)[1] ==
      0) { // Z80: LD A,(IX+1) -- buffer offset/distance (high byte of road pos)
    HL_obj = &state->stage->addrof_right_hand_objects[E_obj];
    assert(HL_obj->handler != NULL);
    HL_obj->handler(state, B_iterations, HL_obj->arg, IX_table_ea00, IY_height_table);
  }
  goto continue_after_right_hand_done;

left_hand_stuff:
  E_obj = A_obj;
  assert(E_obj >= 1
         && E_obj <= 9); // valid index range given base ptr at [-1] of a 9-element array
  assert(state->stage->addrof_left_hand_objects != NULL);
  /* Conv: Z80 $9024 jumps to handler directly if A==2 (skips IX[1] check).
   *       $902C exits without calling handler if IX[1] != 0.
   *       Handler runs when: A_obj == 2 OR IX[1] == 0.
   */
  if (A_obj == 2
      || !((u8 *)IX_table_ea00)[1]) { // Z80: LD A,(IX+1) -- buffer offset/distance
    HL_obj = &state->stage->addrof_left_hand_objects[E_obj];
    assert(HL_obj->handler != NULL);
    HL_obj->handler(state, B_iterations, HL_obj->arg, IX_table_ea00, IY_height_table);
  }
  goto continue_after_left_hand_done;
}

/* Total byte writes in the unrolled deck-fill loop at $9117-$9151. */
#define BRIDGE_DECK_LOOP_WRITES (30)

/**
 * $9052: Draw overhead objects
 *
 * Draws overhead spanning objects such as bridges. First calls
 * draw_stretchy_object_left if IX_xpos[1] is zero. Looks up the perspective
 * y-scale for the current frame row, computes the vertical offset written to
 * overhead.vert_sub, and selects the depth-set pair index as MIN([B_param] − 1, 9).
 * Then checks the xpos table entries on both sides of the current position to
 * determine visibility and clipping extent (D and E width fields). Draws the
 * overhead deck row-by-row: each depth level has an overhead_span_t entry
 * (a row count plus one solid fill byte per row) selected by B_minheight;
 * every row is a single-colour memset spanning the clipped width.
 *
 * \param[in] B_param   Depth scale index; also selects the pair entry (0..9).
 *                      (was B)
 * \param[in] arg       Pointer to the stretchy object descriptor array.
 *                      (was DE)
 * \param[in] IX_xpos   Pointer into xpos.centre for this object slot. (was IX)
 * \param[in] IY_height Pointer into height_table for this object slot. (was IY)
 */
void draw_overhead(chqstate_t *state,
                   int         B_param,
                   const void *arg,
                   const s16  *IX_xpos,
                   const u8   *IY_height)
{
  const stretchy_t      *DE_stretchy;  /* pointer to the stretchy object descriptor array (was DE) */
  const stretchy_t      *HL_stretchy;  /* pointer to the stretchy descriptor (was HL) */
  const depthset_pair_t *DE_pairs;     /* pointer to the depth-set pairs array (was DE) */
  u8                    *HL_dst;       /* destination pointer during row copy (was HL) */
  const u8              *DE_src;       /* source pointer during row copy (was DE) */
  int                    A_vertical;   /* raw vertical scale value from persp_y_scale (was A) */
  int                    C_param;      /* scratch: computed vertical offset (was C) */
  int                    A;            /* scratch accumulator: visibility tests and offsets (was A) */
  int                    A_minheight;  /* MIN(B_param−1, 9): pair index into depth-set (was A) */
  int                    B_minheight;  /* copy of A_minheight for draw loop (was B) */
  const u8              *HL_vertical;  /* pointer into persp_y_scale for current frame row (was HL) */
  int                    D;            /* left-clip width in bytes for the right edge of the span (was D) */
  int                    E;            /* right-clip extent: 0x1F minus visibility offset (was E) */
  const depthset_pair_t *HL_pair;      /* pointer to the chosen depth-set pair entry (was HL) */
  int                    C_depth;      /* depth value from the selected pair entry (was C) */
  const overhead_span_t *HL_span;      /* chosen overhead span-fill entry (was HL) */
  int                    A_copy;       /* scratch copy of A during sub-loop (was A) */
  int                    B;            /* sub-loop counter for per-row byte writes (was B) */

  DE_stretchy = (const stretchy_t *) arg;

  /* PUSH IX_xpos/DE/BC
   * Conv: IX_xpos[1] would index the *next* s16 element (see pitfall: index-
   * before-u8-cast); (IX+1) in the Z80 is the high byte of *this* entry.
   */
  if (((const u8 *) IX_xpos)[1] == 0) // buffer offset/distance
    draw_stretchy_object_left(state, B_param, arg, IX_xpos, IY_height);
  // POP BC/HL/IX_xpos

  HL_stretchy = DE_stretchy; // e.g. $6F26 in Stage 3's data, loads $6F2D
  //HL_stretchy++; - accounted for
  DE_pairs = &HL_stretchy->set->pairs[0];

  HL_vertical = &persp_y_scale[FAST_COUNTER_PERSP_ROW(state)][B_param];

  C_param    = IY_height[0] - IY_height[0x35];
  A_vertical = *HL_vertical;
  A = (A_vertical >> 1) + A_vertical - C_param; // Conv: removed use of L
  state->overhead.vert_sub = A;                 // Self modify 'SUB x' at $90F1
  A_minheight              = MIN(B_param - 1, 9);
  B_minheight              = A_minheight;
  HL_pair                  = &DE_pairs[A_minheight];
  C_depth                  = HL_pair->depth;
  HL_span                  = &HL_stretchy->set->spans[B_minheight];

  D = 1;
  A = ((const u8 *) IX_xpos)[1]; // buffer offset/distance
  if ((s8) A >= 0)
  {
    if (A)
      return;
    A = (IX_xpos[0] + 24) & 0xFF; // $90AD-$90B0: ADD A,$18 (8-bit wrap)
    /* Conv: each Z80 SUB below sets carry (borrow) when the subtrahend
     * exceeds A; a sign-bit test on the difference is only reliable while
     * the difference fits -128..+127; direct unsigned comparisons are used
     * instead (see pitfall: borrow detection via bit 7).
     */
    if (A >= C_depth) { // $90B2-$90B3: SUB C; JR C (skip on borrow)
      A -= C_depth;
      if (A >= 8) { // $90B5-$90B7: SUB $08; JR C (skip on borrow)
        A -= 8;
        if (A >= 8) // $90B9-$90BB: CP $08; JR C (skip on carry)
          D = A >> 3;
      }
    }
  }

  /* Conv: Z80 `DEC IX; DEC IX` moves back 2 *bytes* = 1 entry in a table of
   * s16 words (the paired right-hand slot for this row). IX_xpos -= 2 on a
   * s16* moves back 2 *elements* (4 bytes), landing one row too far.
   */
  IX_xpos -= 1;

  E = 0x1F;
  A = ((const u8 *) IX_xpos)[1]; // buffer offset/distance
  if ((s8) A < 0)
    return;
  if (A == 0)
  {
    A = IX_xpos[0] + C_depth;
    if (A <= 255)
    {
      if (A)
      {
        if (A < 0xF7) // -8
          E = A >> 3;
      }
    }
  }

  C_param                          = D;
  state->overhead.span_width_words = ~((E - C_param) * 2) + 61;

  A = IY_height[0x35] - state->overhead.vert_sub;
  if ((s8) A < 0)
    return;

  // PUSH AF
  A_copy  = A + 1;
  B       = HL_span->nrows;
  A_copy -= B;
  if ((s8) A_copy < 0)
  {
    A_copy += B;
    B       = A_copy;
  }
  DE_src = HL_span->fill_bytes;
  // POP AF
  HL_dst = ADDRTOBACKBUF((((A & 0x0F) + 0xF0) << 8) | ((A & 0x70) * 2 + C_param));
  goto do_draw_span;

  for (;;)
  {
    DE_src++;
    if (--B == 0) // iterations
      return;

do_draw_span:
    /* Conv: state->overhead.span_width_words is the JR displacement self-modified
     * at $9116, which selects an entry point into the 30-write unrolled
     * fill loop ($9117-$9151, LD (HL),A / INC L pairs, 2 bytes each). A
     * larger displacement skips further into the loop, leaving FEWER writes
     * before the fixed end at $9151 — so the byte count is (30 - words/2),
     * not words/2. Using words/2 directly inverts the clip: as the deck
     * narrows towards the right edge (words grows), the span was drawn
     * *wider* instead of narrower, overrunning past the edge.
     */
    memset(HL_dst, *DE_src, BRIDGE_DECK_LOOP_WRITES - state->overhead.span_width_words / 2);
    HL_dst = ADDRTOBACKBUF(prev_buf_row(BACKBUFTOADDR(HL_dst)));
  }
}

/**
 * $916C: Draw a left-side stretchy object (e.g. a tree)
 *
 * Entry point for left-side objects whose width scales with distance. Selects
 * draw_object_left_stretchy_entrypt as the per-segment drawing callback and
 * delegates to draw_stretchy_object_common.
 *
 * Conv: The Z80 stores the callback address ($9293) via self-modification at
 *       $91CE/$9244; C passes it as an explicit function pointer.
 *
 * \param[in] B_depth   Depth index of the object. (was B)
 * \param[in] DE_arg    Pointer to the stretchy_t data for this object. (was DE)
 * \param[in] IX_xpos   X-position table pointer. (was IX)
 * \param[in] IY_height Height table pointer. (was IY)
 */
void draw_stretchy_object_left(chqstate_t *state,
                               int         B_depth,
                               const void *DE_arg,
                               const s16  *IX_xpos,
                               const u8   *IY_height)
{
  draw_stretchy_object_common(state,
                              B_depth,
                              DE_arg,
                              draw_object_left_stretchy_entrypt,
                              IX_xpos,
                              IY_height);
}

/**
 * $9171: Draw a right-side stretchy object (e.g. a tree)
 *
 * Entry point for right-side objects whose width scales with distance. Selects
 * draw_object_right_stretchy_entrypt as the per-segment drawing callback and
 * delegates to draw_stretchy_object_common.
 *
 * Conv: The Z80 stores the callback address ($92FC) via self-modification at
 *       $91CE/$9244; C passes it as an explicit function pointer.
 *
 * \param[in] B_depth   Depth index of the object. (was B)
 * \param[in] DE_arg    Pointer to the stretchy_t data for this object. (was DE)
 * \param[in] IX_xpos   X-position table pointer. (was IX)
 * \param[in] IY_height Height table pointer. (was IY)
 */
void draw_stretchy_object_right(chqstate_t *state,
                                int         B_depth,
                                const void *DE_arg,
                                const s16  *IX_xpos,
                                const u8   *IY_height)
{
  draw_stretchy_object_common(state,
                              B_depth,
                              DE_arg,
                              draw_object_right_stretchy_entrypt,
                              IX_xpos,
                              IY_height);
}

/**
 * $9174: Draw stretchy objects
 *
 * Draws depth-scaled repeating scenery objects (trees, poles, signs) using a
 * variable-resolution representation called "stretchy" objects. Iterates
 * through a stretchy_t[] array; each entry supplies a depthset (a set of
 * bitmaps at different scales) and a type byte. Type 1 (STRETCHY_TYPE_END)
 * terminates the loop. Type 2 draws via SM_91CD_callback. Other types draw a
 * scaled single pixel column via SM_9244_callback with a derived vertical
 * height from persp_y_scale. SM_91BA_bitmap_offset and SM_91CD/9244_callback
 * are stored as SM fields to share state between this function and its
 * callbacks.
 *
 * \param[in] B_depth     Depth scale index; caps at DEPTHSET_MAX. (was B)
 * \param[in] DE_stretchy Pointer to the stretchy_t descriptor array. (was DE)
 * \param[in] HL_callback Per-entry draw callback stored in SM fields. (was HL)
 * \param[in] IX_xpos     Pointer into the xpos table for this object slot.
 *                        (was IX)
 * \param[in] IY_height   Pointer into height_table for this object slot.
 *                        (was IY)
 */
static void draw_stretchy_object_common(chqstate_t       *state,
                                        int               B_depth,
                                        const stretchy_t *DE_stretchy,
                                        dso_callback_t   *HL_callback,
                                        const s16        *IX_xpos,
                                        const u8         *IY_height)
{
  dso_callback_t        *SM_91CD_callback;      /* SM: type-2 draw callback (was $91CD) */
  dso_callback_t        *SM_9244_callback;      /* SM: single-column draw callback (was $9244) */
  int                    A;                     /* scratch accumulator: type check and vertical scale (was A) */
  int                    SM_91DB_vertical;      /* SM: vertical scale value from persp_y_scale (was $91DB) */
  const stretchy_t      *HL_stretchy;           /* pointer walking DE_stretchy[] (was HL) */
  u16                    DE_bitmapoffset;       /* (MIN(B_depth,DEPTHSET_MAX) * 2 − 1): pair index (was DE) */
  int                    C_total;               /* running column total; negated into doc.col_pos (was C) */
  u16                    SM_91BA_bitmap_offset; /* SM: copy of DE_bitmapoffset for use by callbacks (was $91BA) */
  int                    B_stretchy_type;       /* stretchy type byte minus 1; 0=end, 1=type2, else=column (was B) */
  const depthset_t      *DE_depthset;           /* depthset pointer from the current stretchy entry (was DE) */
  const depthset_t      *HL_depthset;           /* copy of DE_depthset after EX DE,HL (was HL) */
  const bitmap_t        *DE_bitmap;             /* pointer to the depthset's bitmap array (was DE) */
  const depthset_pair_t *HL_pair;               /* pointer to the chosen depth-set pair entry (was HL) */
  int                    A_pairdepth;           /* depth value from the selected pair (was A) */
  u16                    HL_offset;             /* bitmap offset from the pair entry (was HL) */
  const bitmap_t        *HL_bitmap;             /* pointer to the selected bitmap definition (was HL) */
  int                    B_coltotal_delta;      /* amount added to C_total after each band's draw (was B) */
  int                    B_pairdepth;           /* copy of A_pairdepth passed to SM_91CD_callback (was B) */
  int                    A_vertical;            /* vertical scale from SM_91DB, halved for column height (was A) */
  int                    B_vertical;            /* half of A_vertical: column height in pixels (was B) */

  // These just duplicate the HL_callback arg so could be removed in time.
  SM_91CD_callback = HL_callback;
  SM_9244_callback = HL_callback;

  SM_91DB_vertical = persp_y_scale[FAST_COUNTER_PERSP_ROW(state)][B_depth];
  HL_stretchy = DE_stretchy; // was EX DE,HL
  DE_bitmapoffset = MIN(B_depth,
                       DEPTHSET_MAX) * 2 - 1; // prob 1-indexed so the -1 is +1
  C_total = 0; // increases with loop
  SM_91BA_bitmap_offset = DE_bitmapoffset;

  for (;;)
  {
    state->doc.col_pos = -C_total;
    // read "n" count byte from graphic stream, e.g. stretchy_shortpole + 0
    B_stretchy_type = HL_stretchy->type - 1;
    if (B_stretchy_type == 0)
      return; /* Return if count byte was terminator STRETCHY_TYPE_END (1) */

    //HL++; - replaced
    DE_depthset = HL_stretchy->set;
    //HL += 2; - replaced
    HL_stretchy++; // Replaces nearby decrements
    // PUSH HL_stretchy/IX_xpos/(B_stretchy_n,C_total)
    HL_depthset = DE_depthset; // was EX DE,HL
    DE_bitmap   = HL_depthset->bitmaps;
    assert(DE_bitmap);
    HL_pair = &HL_depthset->pairs[(SM_91BA_bitmap_offset - 1) /
                                2]; // use of BC removed here
    A_pairdepth = HL_pair->depth;
    // HL++; - replaced
    HL_offset = HL_pair->offset;           // loads byte and widens to HL
    HL_bitmap = &DE_bitmap[HL_offset / 7]; // undo table built-in offset scale
    // POP (B_stretchy_n,C_total)
    if (--B_stretchy_type)
      break;

    /* Type 2
     * Conv: $91C8 `LD B,(HL)` reads *before* the `DEC HL` x2 at $91C9-$91CA
     * that backs HL up to the bitmap struct's start (byte 0 = width_bytes)
     * for the callback call below. So at $91C8, HL still points at
     * struct_start + 2, which is the `height` field, not `width_bytes`.
     */
    B_coltotal_delta = HL_bitmap->height;
    // PUSH (B_coltotal_delta,C_total)
    B_pairdepth = A_pairdepth;
    SM_91CD_callback(state, B_pairdepth, HL_bitmap, IX_xpos, IY_height);

dso_loop_continue:
    // POP (B_coltotal_delta,C_total)
    C_total += B_coltotal_delta;
    // POP IX_xpos/HL_stretchy
  }

  // EX AF,AF' -- save Adepth

  A_vertical = SM_91DB_vertical;
  /* Conv: Dispatch ladder converted to switch.
   * B_stretchy_type = data_type - 2 (two decrements already applied).
   */
  switch (B_stretchy_type)
  {
  case 1: goto dso_case_150pc;  /* data type STRETCHY_TYPE_150PC */
  case 2: goto dso_case_50pc;   /* data type STRETCHY_TYPE_50PC */
  case 3: goto dso_case_113pc;  /* data type STRETCHY_TYPE_113PC */
  case 4: goto dso_case_38pc;   /* data type STRETCHY_TYPE_38PC */
  case 5: goto dso_case_75pc;   /* data type STRETCHY_TYPE_75PC */
  case 6: goto dso_case_25pc;   /* data type STRETCHY_TYPE_25PC */
  case 7: goto dso_continue;    /* data type STRETCHY_TYPE_100PC */
  default: break;                /* data type STRETCHY_TYPE_200PC (and any higher) */
  }
  A_vertical *= 2;               /* data type STRETCHY_TYPE_200PC */
  goto dso_continue;

dso_case_25pc:
  // Scale A to 25%
  A_vertical >>= 2;
  goto dso_continue;

dso_case_75pc:
  // Scale A to 75%
  A_vertical = (A_vertical >> 1) + (A_vertical >> 2);
  goto dso_continue;

dso_case_38pc:
  // Scale A to 37.5%
  A_vertical = (A_vertical >> 1) - (A_vertical >> 3);
  goto dso_continue;

dso_case_113pc:
  // Scale A to 112.5%
  A_vertical += (A_vertical >> 3);
  goto dso_continue;

dso_case_50pc:
  // Scale A to 50%
  A_vertical = (A_vertical >> 1);
  goto dso_continue;

dso_case_150pc:
  // Scale A to 150%
  A_vertical += (A_vertical >> 1);

dso_continue:
  A_vertical -= C_total;
  if (A_vertical <= 0)
    A_vertical = 1;

  B_vertical = A_vertical;
  // PUSH BC
  A = IY_height[53] + 1 - C_total - B_vertical;
  if (A < 0) // was carry
    B_vertical += A;

  state->doc.rows_main = B_vertical;
  /* Conv: $9236 `LD A,(HL)` reads the same HL_bitmap pointer as the Type 2
   * case above ($91C8), which is the bitmap struct's `height` field, not
   * `width_bytes` (see the Conv: comment at the Type 2 assignment). This is
   * the per-tile repeat height for the doc.rows_main/doc.rows_2nd split loop
   * in draw_object_clipped; reading width_bytes here made each repeat
   * section too short, doubling the visible repeat count at half height.
   */
  state->doc.rows_2nd  = HL_bitmap->height;
  state->doc.plot_mode = 2; // inverted

  // EX AF,AF' -- restore Adepth

  B_pairdepth = A_pairdepth;
  SM_9244_callback(state, B_pairdepth, HL_bitmap, IX_xpos, IY_height);
  B_coltotal_delta = B_vertical; // $91D0-$91D3: POP BC restores saved B_vertical; C += B
  state->doc.plot_mode = 0; // reset
  goto dso_loop_continue;
}

/**
 * $924D: Draw a left-side tunnel light
 *
 * Entry point for tunnel lights on the left side of the road. Selects
 * draw_object_left_entrypt as the callback and delegates to
 * draw_tunnel_light_common.
 *
 * Conv: The Z80 stores the callback address ($9279) in HL then uses PUSH HL /
 *       RET to dispatch; C passes it as an explicit function pointer.
 *
 * \param[in] B_depth   Depth index of the light (0 = nearest). (was B)
 * \param[in] DE_arg    Depth-set pointer for the light object. (was DE)
 * \param[in] IX_xpos   X-position table pointer. (was IX)
 * \param[in] IY_height Height table pointer. (was IY)
 */
void draw_tunnel_light_left(chqstate_t *state,
                            int         B_depth,
                            const void *DE_arg,
                            const s16  *IX_xpos,
                            const u8   *IY_height)
{
  draw_tunnel_light_common(state,
                           B_depth,
                           DE_arg,
                           draw_object_left_entrypt,
                           IX_xpos,
                           IY_height);
}

/**
 * $9252: Draw a right-side tunnel light
 *
 * Entry point for tunnel lights on the right side of the road. Selects
 * draw_object_right_entrypt as the callback and delegates to
 * draw_tunnel_light_common.
 *
 * Conv: The Z80 stores the callback address ($92E2) in HL then uses PUSH HL /
 *       RET to dispatch; C passes it as an explicit function pointer.
 *
 * \param[in] B_depth   Depth index of the light (0 = nearest). (was B)
 * \param[in] DE_arg    Depth-set pointer for the light object. (was DE)
 * \param[in] IX_xpos   X-position table pointer. (was IX)
 * \param[in] IY_height Height table pointer. (was IY)
 */
void draw_tunnel_light_right(chqstate_t *state,
                             int         B_depth,
                             const void *DE_arg,
                             const s16  *IX_xpos,
                             const u8   *IY_height)
{
  draw_tunnel_light_common(state,
                           B_depth,
                           DE_arg,
                           draw_object_right_entrypt,
                           IX_xpos,
                           IY_height);
}

/**
 * $9255: Draw tunnel light common
 *
 * Shared core for draw_tunnel_light_left and draw_tunnel_light_right. Returns
 * immediately if the light's depth index is out of the visible range ($10).
 * Otherwise looks up the perspective scale for the current animation frame and
 * depth, derives a negative column offset from it, and invokes the left- or
 * right-specific drawing callback with that offset.
 *
 * The Z80 dispatches to the callback via PUSH HL / RET; here the callback is
 * passed explicitly.
 *
 * \param[in] B_depth     Depth index of the light (0 = nearest). (was B)
 * \param[in] DE_depthset Depth-set table for the light object. (was DE)
 * \param[in] HL_callback Left or right object drawing entry point. (was HL)
 * \param[in] IX_xpos     X-position table pointer. (was IX)
 * \param[in] IY_height   Height table pointer. (was IY)
 */
static void draw_tunnel_light_common(chqstate_t            *state,
                                     int                    B_depth,
                                     const depthset_t      *DE_depthset,
                                     draw_object_entrypt_t *HL_callback,
                                     const s16             *IX_xpos,
                                     const u8              *IY_height)
{
  int A; /* perspective-adjusted column offset passed to callback (was A) */

  if (B_depth >= 16) /* light beyond visible depth */
    return;

  A = persp_y_scale[FAST_COUNTER_PERSP_ROW(state)][B_depth];
  /* Conv: Z80 LD C,A; SRL C; SRL C; SUB C; NEG → -(A - A/4) = A/4 - A. */
  A = (A >> 2) - A;

  HL_callback(state, A, B_depth, DE_depthset, IX_xpos, IY_height);
}

/**
 * $9278: Draw a left-side road object with no column offset
 *
 * Entry point used by the object dispatch table for standard left-side scenery
 * objects (turn signs, lamp posts, etc.). Calls draw_object_left_entrypt with a
 * column offset of zero.
 *
 * Conv: The Z80 uses XOR A (A = 0) then falls through to $9279
 *       (draw_object_left_entrypt); C calls it directly with col_offset = 0.
 *
 * \param[in] B_depth     Depth index of the object. (was B)
 * \param[in] DE_depthset Pointer to the depthset_t for this object. (was DE)
 * \param[in] IX_xpos     X-position table pointer. (was IX)
 * \param[in] IY_height   Height table pointer. (was IY)
 */
void draw_object_left(chqstate_t *state,
                      int         B_depth,
                      const void *DE_depthset,
                      const s16  *IX_xpos,
                      const u8   *IY_height)
{
  draw_object_left_entrypt(state, 0, B_depth, DE_depthset, IX_xpos, IY_height);
}

/**
 * $9279: Resolve depth and bitmap for a left-side object, then draw it
 *
 * Stores the column offset, caps the depth index to DEPTHSET_MAX, then looks up
 * the depth value and bitmap pointer from the depthset table and dispatches to
 * draw_object_left_stretchy_entrypt.
 *
 * In the Z80, this function falls through to the same entrypt after computing
 * the depth/bitmap via EX DE,HL and indexed HL arithmetic. The col_offset (A)
 * is stored to state->doc.col_pos via a self-modified `LD D,x` at $933D; C
 * writes it to doc.col_pos directly.
 *
 * Conv: Z80 self-modifies the operand at $933E to hold [A_col_offset] (later
 *       read as D in draw_object_common); C stores it in state->doc.col_pos.
 *
 * Conv: Z80 index arithmetic `HL += A*2−1` / byte reads replaced by struct
 *       field access on depthset_t. The Z80 indexing is 1-based (A=1 →
 *       pair[0]); C uses pairs[B_depth-1] to match.
 *
 * \param[in] A_col_offset Column offset added to the object position. (was A)
 * \param[in] B_depth      Depth index into the depthset table. (was B)
 * \param[in] DE_depthset  Pointer to the depthset for this object. (was DE)
 * \param[in] IX_xpos      X-position table pointer. (was IX)
 * \param[in] IY_height    Height table pointer. (was IY)
 */
static void draw_object_left_entrypt(chqstate_t       *state,
                                     int               A_col_offset,
                                     int               B_depth,
                                     const depthset_t *DE_depthset,
                                     const s16        *IX_xpos,
                                     const u8         *IY_height)
{
  const depthset_t *ds;      /* depthset pointer from DE_depthset arg (was HL) */
  const bitmap_t   *bitmaps; /* bitmap array base from ds->bitmaps (was DE) */
  int               depth;   /* depth value at pairs[B_depth] (was B) */
  const bitmap_t   *bitmap;  /* selected bitmap within bitmaps (was HL) */

  state->doc.col_pos = A_col_offset;

  if (B_depth >= DEPTHSET_MAX)
    B_depth = DEPTHSET_MAX;

  ds = DE_depthset; /* EX DE,HL */

  bitmaps = ds->bitmaps;
  // Conv: Z80 uses A*2-1 indexing (1-based); pairs[B_depth-1] corrects for C's 0-based array.
  depth   = ds->pairs[B_depth - 1].depth;
  bitmap  = &bitmaps[ds->pairs[B_depth - 1].offset / 7];

  draw_object_left_stretchy_entrypt(state, depth, bitmap, IX_xpos, IY_height);
}

/**
 * $9293: Compute left-side screen width then draw the object
 *
 * Adds 16 to the x-position table value, subtracts the depth, and returns early
 * if the result is negative (object entirely off-screen to the left). Otherwise
 * passes the remaining screen width to draw_object_left_width_entrypt.
 *
 * \param[in] B_depth   Depth value from the depthset, subtracted from width.
 *                      (was B)
 * \param[in] HL_bitmap Source bitmap data. (was HL)
 * \param[in] IX_xpos   X-position table pointer. (was IX)
 * \param[in] IY_height Height table pointer. (was IY)
 */
static void draw_object_left_stretchy_entrypt(chqstate_t     *state,
                                              int             B_depth,
                                              const bitmap_t *HL_bitmap,
                                              const s16      *IX_xpos,
                                              const u8       *IY_height)
{
  int A_width_bytes; /* available screen width = IX[0] + 16 − depth (was A) */

  A_width_bytes = IX_xpos[0] + 16;
  if (A_width_bytes >= B_depth)
    draw_object_left_width_entrypt(state,
                                   A_width_bytes - B_depth,
                                   HL_bitmap,
                                   IY_height); /* was FALLTHROUGH */
}

/**
 * $929A: Draw object — left-side clipping entry point
 *
 * Entry point for objects that arrive at the left-hand edge of the screen.
 * Returns immediately if [A_width_bytes] < 8 (object fully off-screen left).
 * Otherwise computes the visible column count and padding from the bitmap width
 * and the clipping width, sets doc.shift_select, and dispatches to
 * draw_object_clipped or draw_object_common_flipped depending on the
 * BITMAPFLAG_FLIPPED bit.
 *
 * \param[in] A_width_bytes Available pixel width at the left edge. (was A)
 * \param[in] HL_bitmap     Pointer to the bitmap descriptor. (was HL)
 * \param[in] IY_height     Pointer into height_table for this object slot.
 *                          (was IY)
 */
static void draw_object_left_width_entrypt(chqstate_t     *state,
                                           int             A_width_bytes,
                                           const bitmap_t *HL_bitmap,
                                           const u8       *IY_height)
{
  int zero;            /* non-zero when bitmap is NOT flipped (BITMAPFLAG_FLIPPED clear) (was Z) */
  int carry;           /* non-zero when bitmap uses a mask (BITMAPFLAG_MASKED set) (carry) */
  int C_padding;       /* byte padding between visible and full-width columns (was C) */
  int E_bitmap_stride; /* full bitmap row stride in bytes from HL_bitmap->width_bytes (was E) */
  int B_height;        /* height correction: 1 in both paths; decremented in flipped path (was B) */
  int D_width_bytes;   /* visible width saved while padding is computed (was D) */
  int Adash;           /* A_width_bytes banked for EX AF,AF' into flipped path (was A') */
  int Fdash_zero;      /* zero flag banked for EX AF,AF' into flipped path (was Z in F') */
  int Fdash_carry;     /* carry banked for EX AF,AF' into flipped path (was carry in F') */

  if (A_width_bytes < 8)
    return;

  C_padding        = 0;
  E_bitmap_stride  = HL_bitmap->width_bytes << 3;
  A_width_bytes   -= E_bitmap_stride;
  if (A_width_bytes >= 0)
  {
    if (A_width_bytes >= 8)
    {
      draw_object_perspective_entrypt(state,
                                      A_width_bytes,
                                      C_padding,
                                      HL_bitmap,
                                      IY_height); /* tail call */
      return;
    }

    E_bitmap_stride = HL_bitmap->width_bytes;
    /* Conv: Z80 $92AE-$92AF is RRCA RRCA on the raw (unmasked) byte, not a
     * shift -- unlike the negative-width branch below, which ANDs off the low
     * 2 bits with $FC before rotating. Here bits rotated off the bottom wrap
     * into bits 7-6, so a plain >>= 2 silently drops them instead of setting
     * them (pitfall: rotate mistranslated as shift).
     */
    A_width_bytes = ((A_width_bytes >> 2) | (A_width_bytes << 6)) & 0xFF;
    state->doc.shift_select = A_width_bytes;
    A_width_bytes           = E_bitmap_stride - 1;
    // Conv: if width_bytes == 1, A_width_bytes == 0 → nothing to draw.
    if (A_width_bytes == 0)
      return;

    B_height  = 1;
    C_padding = 1;
  }
  else
  {
    E_bitmap_stride         = HL_bitmap->width_bytes;
    A_width_bytes           = ((u8)A_width_bytes & 0xFC) >> 2;
    state->doc.shift_select = A_width_bytes;
    A_width_bytes >>= 1; /* was RR with carry forced to 0; carry-out overwritten below unread */
    B_height = A_width_bytes;
    A_width_bytes += E_bitmap_stride;
    A_width_bytes -= 33;
    if ((s8) A_width_bytes <= 0)
      return;

    D_width_bytes = A_width_bytes;
    C_padding     = E_bitmap_stride - A_width_bytes;
    A_width_bytes = D_width_bytes;
    B_height      = 1;
  }

  carry = HL_bitmap->flags & BITMAPFLAG_MASKED; /* gets bit 0 */
  zero  = (HL_bitmap->flags >> 1) == 0;
  if (zero) { /* check if not BITMAPFLAG_FLIPPED */
    draw_object_clipped(state,
                        zero,
                        carry,
                        A_width_bytes,
                        B_height,
                        C_padding,
                        E_bitmap_stride,
                        HL_bitmap,
                        IY_height); /* tail call */
  }
  else
  {
    B_height--;      /* $92D9 */
    A_width_bytes++; /* $92DA */
    C_padding = 0;
    /* $92DD EX AF,AF' -- banks the width *and* the flags. draw_object_common_
     * flipped swaps both back at $9332 so that $9333's JR NC tests the masked
     * flag in the banked carry, with the width waiting in A. Conv: modelled as
     * three explicit arguments rather than a shadow register set.
     */
    Adash       = A_width_bytes;
    Fdash_zero  = zero;
    Fdash_carry = carry;
    draw_object_common_flipped(state,
                               B_height,
                               C_padding,
                               E_bitmap_stride,
                               HL_bitmap,
                               Adash,
                               Fdash_zero,
                               Fdash_carry,
                               IY_height); /* tail call */
  }
}

/**
 * $92E1: Draw a right-side road object with no column offset
 *
 * Entry point used by the object dispatch table for standard right-side scenery
 * objects. Calls draw_object_right_entrypt with a column offset of zero.
 *
 * Conv: The Z80 uses XOR A (A = 0) then falls through to $92E2
 *       (draw_object_right_entrypt); C calls it directly with col_offset = 0.
 *
 * \param[in] B_depth     Depth index of the object. (was B)
 * \param[in] DE_depthset Pointer to the depthset_t for this object. (was DE)
 * \param[in] IX_xpos     X-position table pointer. (was IX)
 * \param[in] IY_height   Height table pointer. (was IY)
 */
void draw_object_right(chqstate_t *state,
                       int         B_depth,
                       const void *DE_depthset,
                       const s16  *IX_xpos,
                       const u8   *IY_height)
{
  draw_object_right_entrypt(state, 0, B_depth, DE_depthset, IX_xpos, IY_height);
}

/**
 * $92E2: Resolve depth and bitmap for a right-side object, then draw it
 *
 * Right-side mirror of draw_object_left_entrypt ($9279). Stores the column
 * offset, caps the depth index and looks up the depth value and bitmap pointer
 * from the depthset table before calling draw_object_right_stretchy_entrypt.
 *
 * Conv: Z80 self-modifies the operand at $933E to hold [A_col_offset]; C writes
 *       it to state->doc.col_pos.
 *
 * Conv: Z80 index arithmetic `HL += A*2−1` / byte reads replaced by struct
 *       field access on depthset_t. The Z80 indexing is 1-based (A=1 →
 *       pair[0]); C uses pairs[B_depth-1] to match.
 *
 * \param[in] A_col_offset Column offset added to the object position. (was A)
 * \param[in] B_depth      Depth index into the depthset table. (was B)
 * \param[in] DE_depthset  Pointer to the depthset for this object. (was DE)
 * \param[in] IX_xpos      X-position table pointer. (was IX)
 * \param[in] IY_height    Height table pointer. (was IY)
 */
static void draw_object_right_entrypt(chqstate_t       *state,
                                      int               A_col_offset,
                                      int               B_depth,
                                      const depthset_t *DE_depthset,
                                      const s16        *IX_xpos,
                                      const u8         *IY_height)
{
  const depthset_t *ds;      /* depthset pointer from DE_depthset arg (was HL) */
  const bitmap_t   *bitmaps; /* bitmap array base from ds->bitmaps (was DE) */
  int               depth;   /* depth value at pairs[B_depth] (was B) */
  const bitmap_t   *bitmap;  /* selected bitmap within bitmaps (was HL) */

  state->doc.col_pos = A_col_offset;

  if (B_depth >= DEPTHSET_MAX)
    B_depth = DEPTHSET_MAX;

  ds = DE_depthset; /* EX DE,HL */

  bitmaps = ds->bitmaps;
  // Conv: Z80 uses A*2-1 indexing (1-based); pairs[B_depth-1] corrects for C's 0-based array.
  depth   = ds->pairs[B_depth - 1].depth;
  bitmap  = &bitmaps[ds->pairs[B_depth - 1].offset / 7];

  draw_object_right_stretchy_entrypt(state, depth, bitmap, IX_xpos, IY_height);
}

/**
 * $92FC: Compute right-side available width then draw the object
 *
 * Reads the x-position table value and adds the (signed) depth. Returns early
 * if the result is zero or overflows u8 (i.e. the object is off-screen to the
 * right). Otherwise passes the remaining screen width to
 * draw_object_right_width_entrypt.
 *
 * Z80 flow: `BIT 7,B; JR Z,$9306` — positive B jumps to $9306 which does `ADD
 * A,B; RET C` (return on u8 carry, i.e. A+B > 255); negative B path ($9303)
 * adds without a carry check. Both paths share `RET Z` at $9308.
 *
 * \param[in] B_depth   Signed depth value from the depthset. (was B)
 * \param[in] HL_bitmap Source bitmap data. (was HL)
 * \param[in] IX_xpos   X-position table pointer. (was IX)
 * \param[in] IY_height Height table pointer. (was IY)
 */
static void draw_object_right_stretchy_entrypt(chqstate_t     *state,
                                               int             B_depth,
                                               const bitmap_t *HL_bitmap,
                                               const s16      *IX_xpos,
                                               const u8       *IY_height)
{
  int A_width_bytes; /* available screen width = IX[0] ± depth (was A) */

  A_width_bytes = IX_xpos[0];
  if ((s8) B_depth < 0)
  {
    A_width_bytes += B_depth; /* negative B_depth, no carry check */
  }
  else
  {
    A_width_bytes += B_depth;
    if (A_width_bytes > 255) return;
  }
  if (A_width_bytes)
    draw_object_right_width_entrypt(state, A_width_bytes, HL_bitmap, IY_height);
}

/**
 * $9309: Guard for right-side perspective draw: skip if width >= 247
 *
 * Returns immediately if [A_width_bytes] >= 247 ($F7), indicating the object is
 * at least partly off the right edge of the screen. Otherwise falls through to
 * draw_object_perspective_entrypt with a zero padding value.
 *
 * \param[in] A_width_bytes Available screen width for the object. (was A)
 * \param[in] HL_bitmap     Source bitmap data. (was HL)
 * \param[in] IY_height     Height table pointer. (was IY)
 */
static void draw_object_right_width_entrypt(chqstate_t     *state,
                                            int             A_width_bytes,
                                            const bitmap_t *HL_bitmap,
                                            const u8       *IY_height)
{
  if (A_width_bytes < 247)
    draw_object_perspective_entrypt(state,
                                    A_width_bytes,
                                    0,
                                    HL_bitmap,
                                    IY_height);
}

/**
 * $930E: Draw object — perspective height/width entry point
 *
 * Derives the height and draw-width for a depth-scaled object from the clipping
 * width [A_width_bytes]. Right-shifts by 2 (then 1 more) to get the height
 * index, stores it in doc.shift_select, and computes the visible column count
 * as MAX(width_bytes, 31 − height). Dispatches to draw_object_clipped or
 * draw_object_common_flipped depending on the BITMAPFLAG_FLIPPED bit.
 *
 * \param[in] A_width_bytes Clipping pixel width from the xpos table. (was A)
 * \param[in] C_padding     Byte padding between visible and full columns.
 *                          (was C)
 * \param[in] HL_bitmap     Pointer to the bitmap descriptor. (was HL)
 * \param[in] IY_height     Pointer into height_table for this object slot.
 *                          (was IY)
 */
static void draw_object_perspective_entrypt(chqstate_t     *state,
                                            int             A_width_bytes,
                                            int             C_padding,
                                            const bitmap_t *HL_bitmap,
                                            const u8       *IY_height)
{
  int carry;             /* carry from RRA steps; always 0 at entry (carry) */
  int B_height;          /* height index: A_width_bytes >> 3, used as doc.shift_select (was B) */
  int E_bitmap_stride;   /* full bitmap row stride from HL_bitmap->width_bytes (was E) */
  int Zflipped;          /* non-zero when bitmap is NOT flipped (BITMAPFLAG_FLIPPED clear) (was Z) */
  int C_width_bytes;     /* computed draw width: MIN(E_bitmap_stride, 31 − B_height) (was C) */
  int Adash_width_bytes; /* C_width_bytes banked for EX AF,AF' into flipped path (was A') */
  int Fdash_zero;        /* Zflipped banked for EX AF,AF' (was Z in F') */
  int Fdash_carry;       /* carry banked for EX AF,AF' (was carry in F') */

  A_width_bytes           >>= 2; /* was AND-RRCA-RRCA */
  state->doc.shift_select   = A_width_bytes;
  A_width_bytes           >>= 1; /* was RRA */
  B_height                  = A_width_bytes;
  E_bitmap_stride           = HL_bitmap->width_bytes;
  A_width_bytes             = 31 - A_width_bytes;
  if (E_bitmap_stride < A_width_bytes)
    A_width_bytes = E_bitmap_stride;
  /* Conv: B_height=31 gives A_width_bytes=0 (no columns to draw); Z80 executes a
   * zero-width sprite which reads past the jump table — skip it.
   */
  if (A_width_bytes <= 0)
    return;

  // Conv: HL_bitmap++ removed, now passed as-is into draw_object_common/_9333
  Zflipped = (HL_bitmap->flags >> 1) == 0;
  carry    = HL_bitmap->flags & BITMAPFLAG_MASKED;
  if (Zflipped)
  {
    draw_object_clipped(state,
                        Zflipped,
                        carry,
                        A_width_bytes,
                        B_height,
                        C_padding,
                        E_bitmap_stride,
                        HL_bitmap,
                        IY_height);
  }
  else
  {
    C_width_bytes = A_width_bytes;
    Adash_width_bytes = A_width_bytes; Fdash_zero = Zflipped;
    Fdash_carry = carry; // was EX AF,AF' -- banking A & carry
    C_padding = E_bitmap_stride - C_width_bytes;
    draw_object_common_flipped(state,
                               B_height,
                               C_padding,
                               E_bitmap_stride,
                               HL_bitmap,
                               Adash_width_bytes,
                               Fdash_zero,
                               Fdash_carry,
                               IY_height); /* was FALLTHROUGH */
  }
}

/**
 * $932B: Draw a flipped object, A_toggling the shift selector
 *
 * Entry point for horizontally-flipped objects. Inverts the shift-selector byte
 * so that the complementary (shifted) bitmap variant is chosen, then unbanks
 * the width and flag values passed through the shadow registers before
 * delegating to draw_object_clipped ($9333).
 *
 * \param[in] B_height          Initial height parameter from caller. (was B)
 * \param[in] C_padding         Padding bytes between bitmap rows. (was C)
 * \param[in] E_bitmap_stride   Full stride of one bitmap row, in bytes. (was E)
 * \param[in] HL_bitmap         Pointer to the bitmap descriptor. (was HL)
 * \param[in] Adash_width_bytes Draw width of bitmap, in bytes. (was A')
 * \param[in] Fdash_zero        Non-zero if the object is NOT flipped.
 *                              (was Z in F')
 * \param[in] Fdash_carry       Non-zero if the bitmap uses a mask.
 *                              (was carry in F')
 * \param[in] IY_height         Pointer to the Y-height table entry for this
 *                              object slot. (was IY)
 */
static void draw_object_common_flipped(chqstate_t     *state,
                                       int             B_height,
                                       int             C_padding,
                                       int             E_bitmap_stride,
                                       const bitmap_t *HL_bitmap,
                                       int             Adash_width_bytes,
                                       int             Fdash_zero,
                                       int             Fdash_carry,
                                       const u8       *IY_height)
{
  int A_width_bytes; /* draw width in bytes, unbanked from shadow (was A) */
  int zero;          /* not-flipped flag, unbanked from shadow F' (was Z flag) */
  int carry;         /* masked flag, unbanked from shadow F' (was carry) */

  /* Conv: Z80 reads/complements/writes the byte at $9396 directly;
   *       here we complement the state field that models that byte.
   */
  state->doc.shift_select = ~state->doc.shift_select;

  // EX AF,AF' - unbank A' and F' into main registers
  A_width_bytes = Adash_width_bytes;
  zero          = Fdash_zero;
  carry         = Fdash_carry;

  draw_object_clipped(state,
                      zero,
                      carry,
                      A_width_bytes,
                      B_height,
                      C_padding,
                      E_bitmap_stride,
                      HL_bitmap,
                      IY_height);
}

/**
 * $9333: Clip object to visible area and dispatch to plot function
 *
 * Determines how many rows of the bitmap are visible given the object's
 * position in the Y-height table, skips invisible leading rows, then dispatches
 * to the appropriate sprite-plot routine (masked/unmasked,
 * normal/flipped/inverted, even/odd width).
 *
 * \param[in] zero_flipped      Non-zero if the object is NOT flipped.
 *                              (was Z flag)
 * \param[in] carry_masked_flag Non-zero if the bitmap uses a transparency mask.
 *                              (was C flag / carry)
 * \param[in] A_width_bytes     Draw width of bitmap, in bytes. (was A)
 * \param[in] B_height          Initial height parameter from caller. (was B)
 * \param[in] C_padding         Padding bytes between bitmap rows. (was C)
 * \param[in] E_bitmap_stride   Full stride of one bitmap row, in bytes. (was E)
 * \param[in] HL_bitmap         Pointer to the bitmap descriptor. (was HL)
 * \param[in] IY_height         Pointer to the Y-height table entry for this
 *                              object slot. (was IY)
 */
static void draw_object_clipped(chqstate_t     *state,
                                int             zero_flipped,
                                int             carry_masked_flag,
                                int             A_width_bytes,
                                int             B_height,
                                int             C_padding,
                                int             E_bitmap_stride,
                                const bitmap_t *HL_bitmap,
                                const u8       *IY_height)
{
  int               carry;               /* carry flag */
  int               D_col_pos;           /* self-modified col position ($933D) (was D) */
  int               Adash_y_range;       /* IY[0]-IY[$35]: vertical range of object (was A') */
  int               Adash_y_pos;         /* working row-position accumulator (was A') */
  int               Adash_clip_rows;     /* height - 1 - y_range: rows clipped (was A') */
  int               Adash_col_adj;       /* col_pos adjusted for bitmap height (was A') */
  int               D_height;            /* bitmap height in rows (was D) */
  int               D_y_range;           /* y-range difference used for row skip (was D) */
  int               A_y_remaining;       /* remaining rows after adjustment (was A) */
  int               BC_padding;          /* row padding bytes, B=0 (was BC) */
  const u8         *HL_bitmap_data;      /* pointer into selected bitmap row data (was HL) */
  int               Adash_row_skip;      /* rows to skip before drawing (was A') */
  int               Bdash_height;        /* banked draw height for row loop (was B') */
  int               Adash_inverted;      /* doc.plot_mode value for dispatch (was A') */
  int               IX_jump_offset;      /* jump-table offset into plot routine (was IX) */
  plot_sprite_cb_t *BCdash_callback;     /* banked pointer to plot callback (was BC') */
  int               DE_bitmap_stride;    /* bitmap stride, widened to int (was DE) */
  int               Adash_y_pos_pushed;  /* banked row base, preserved across clipping (was A') */
  u8               *HLdash_backbuf_addr; /* back-buffer write address (was HL') */
  u8                D_clip_rows;
  u16               BC_bitmap_stride;
  u8                B_clip_rows;

  if (carry_masked_flag)
  {
    // EX AF,AF'  - preserve carry while we double these args (since they're masked)
    C_padding *= 2;
    E_bitmap_stride *= 2;
    // EX AF,AF'  - restore
  }

  /* EX AF,AF'  - bank A_width_bytes & carry_masked_flag
   * INC HL  - point HL at height field -- removed
   */

  /* $933D doc_loop. The single back edge is $938B, taken only by the inverted
   * re-clip path at the bottom, so this iterates once per band of the object
   * that has to be discarded: each pass subtracts one bitmap's height from
   * doc.col_pos and doc.rows_main and tries again from the top. Every other
   * route out is a break to the plot code ($9350, $9370) or an abandoning RET
   * once the object has nothing left to show. */
  for (;;)
  {
    D_col_pos     = state->doc.col_pos;
    Adash_y_range = IY_height[0] - IY_height[53];
    if (Adash_y_range == 0)
    {
doc_y_range_is_zero:
      Adash_clip_rows = IY_height[53] + D_col_pos;
      if ((s8) Adash_clip_rows < 0)
        return;

      Adash_y_pos_pushed = Adash_clip_rows; // PUSH AF  -- push Adash_y_pos (& flags)
      Adash_clip_rows++;

      D_height = HL_bitmap->height; /* Conv: HL_bitmap adjusted, this loads from bitmap.height */
      /* Conv: Z80 $934F SUB D; JR C,$9353 tests unsigned borrow (was
       * Adash_clip_rows < D_height before the subtraction), not the sign of
       * the wrapped 8-bit difference. Close-up objects give height values
       * large enough that (s8)(Adash_clip_rows - D_height) does not track
       * true borrow (pitfall #8) -- use a direct unsigned comparison, giving
       * Adash_clip_rows = min(Adash_clip_rows, D_height).
       */
      if ((u8) Adash_clip_rows >= (u8) D_height)
        Adash_clip_rows = D_height;
      // INC HL  - point HL at data field -- removed
      D_y_range = 1;
      goto doc_compute_bitmap;
    }

    /* Conv: Z80 $9359 BIT 7,D; JR NZ,$9361 selects ADD A,D (D negative) or
     * SUB D (D positive/zero) -- net effect is always A -= |D|. doc.col_pos
     * (D_col_pos) is s8 and CAN be positive: draw_hazard_sprites sets it to
     * persp_col - hit_wobble ($AF04-$AF0A), which is commonly positive for
     * cars and hazards. A plain `+= D_col_pos` only matches the Z80 for D_col_pos <= 0;
     * for positive D_col_pos it added instead of subtracted, inflating
     * Adash_y_range and pushing close-range objects into the "inverted"
     * re-clip path below, which then chops rows off their top.
     */
    if (D_col_pos < 0)
      Adash_y_range += D_col_pos;
    else
      Adash_y_range -= D_col_pos;

    D_y_range = Adash_y_range;
    if ((s8) Adash_y_range <= 0)
      goto doc_y_range_is_zero;

    Adash_y_pos        = IY_height[53];
    Adash_y_pos_pushed = Adash_y_pos; // PUSH AF  -- push Adash_y_pos (& flags)

    /* Conv: $936F SUB D; $9370 JP NC tests true unsigned borrow (whether
     * height-1 < D_y_range), not the sign of the wrapped 8-bit difference --
     * same pitfall as the zero-y-range branch's clamp above ($9350). Close-up
     * percentage bands push HL_bitmap->height past 127, at which point
     * (s8)(height-1-D_y_range) stops tracking the true borrow and this branch
     * wrongly falls into the "inverted" re-clip path instead of breaking out
     * to draw, chopping rows off the top of the band.
     */
    D_height = HL_bitmap->height; /* Conv: HL_bitmap adjusted, this loads from bitmap.height */
    if ((u8) (D_height - 1) >= (u8) D_y_range)
    {
      Adash_clip_rows = D_height - 1 - D_y_range;
      break;
    }

    // POP AF - discard Adash_y_pos_pushed

    if (state->doc.plot_mode == 0) // set to 0 or 2
      return;

    // inverted

    Adash_col_adj  = state->doc.col_pos;
    D_height       = HL_bitmap->height; // reads bitmap.height again
    Adash_col_adj -= D_height;
    /* $937E RET P tests the sign of an 8-bit A, so the cast is load-bearing.
     * doc.col_pos is s8 and bitmap heights run past 127 on close-up bands, so
     * the difference can fall below -128; there the Z80's wrapped byte reads
     * positive while the widened int is still negative, and dropping the cast
     * would keep clipping an object the original abandons. */
    if ((s8) Adash_col_adj >= 0)
      return;

    state->doc.col_pos = Adash_col_adj;

    // $9382
    A_y_remaining = state->doc.rows_main - D_height;
    if (A_y_remaining <= 0)
      return;

    state->doc.rows_main = A_y_remaining;
  }

  // AF (Adash_y_pos & flags) is still pushed when the loop exits here.

  Adash_clip_rows++;
  D_y_range++;
  // INC HL  - point HL at data field -- removed

  // $9390
doc_compute_bitmap:
  /* PUSH BC - store B_height & C_padding
   * PUSH DE - store D_iy_diff & E_bitmap_stride
   */
  D_clip_rows = Adash_clip_rows;
  BC_padding = C_padding; // widen. was B = 0
  HL_bitmap_data = (state->doc.shift_select & 1) ? HL_bitmap->shifted : HL_bitmap->data;
  // was HL += 2; Conv: removed - points HL at bitmap.shifted

  // $939C
  HL_bitmap_data += BC_padding; BC_padding = 0xAAAA; // deliberately wipe
  state->doc.bitmap_ptr = HL_bitmap_data;
  BC_bitmap_stride = E_bitmap_stride; // was LD C,E (B is zero)
  Adash_row_skip = D_y_range - 1; // was POP AF restoring PUSH DE, then DEC A

  // $93A9 - skip leading rows
  HL_bitmap_data += BC_bitmap_stride * Adash_row_skip; // Conv: was multiply-increment routine

  // $93AE
  B_clip_rows = D_clip_rows; // LD B,D
  DE_bitmap_stride = E_bitmap_stride; // widen

  // $93B1 - EXX - BANK - first banking op in this routine

  /* Conv: B_height = 0 from perspective calc means A_width_bytes was in [1,3]; the Z80
   * would wrap B to 255 and plot 256 garbage rows — treat as nothing to draw.
   */
  if (B_height <= 0)
    return;

  // POP BC - restoring B_height & C_padding to Bdash and Cdash
  Bdash_height = B_height;
  /* Cdash_padding = C_padding; // restore if we find this is used
   * Conv: $93AE/$93B1 bank B_clip_rows into shadow B' before the POP BC above
   * restores the unrelated B_height/C_padding pair into main BC. Every plot
   * dispatched below reads its row count from shadow B', i.e. B_clip_rows,
   * not from B_height — Bdash_height (unclamped B_height) is used only for
   * the backbuf address calculation just below. A previous translation
   * instead clamped B_height to B_clip_rows (min of the two), which is only
   * correct when B_height > B_clip_rows; whenever B_height <= B_clip_rows
   * (the common case for perspective-derived and fixed-height=1 callers)
   * it wrongly drew B_height rows instead of B_clip_rows, truncating the
   * top of tall/close objects. This mirrors the fix already applied to the
   * doc_masked_rows loop below (see its comment at $945C).
   */
  B_height = B_clip_rows;
  // POP AF - restoring Adash_y_pos_pushed & flags

  /* $93B4
   * 0b_1111_LLLL_RRRC_CCCC so A holds ?RRRLLLL and B holds ???CCCCC
   */
  HLdash_backbuf_addr = OFFSETTOBACKBUF(
      ((Adash_y_pos_pushed & 0x0F) << 8) |
      ((((Adash_y_pos_pushed & 0x70) << 1) + Bdash_height) & 0xFF)); // Conv: $93BE ADD A,B wraps
                                                                      /* 8-bit; mask before OR'ing
                                                                       * into high byte
                                                                       */
  assert(VALID_BACKBUF_PTR(HLdash_backbuf_addr));

  // $93C0
  Adash_inverted = state->doc.plot_mode; // set to 0 or 2

  if (Adash_inverted)
  {
    if (--Adash_inverted)
      goto doc_unmasked_rows;

    // $93D0 - EX AF,AF'  -- unbank flags (carry => masked flagz) and A_width_bytes

    if (carry_masked_flag)
    {
      plot_masked_sprite_inverted(state,
                                  A_width_bytes,
                                  HLdash_backbuf_addr,
                                  B_height,
                                  DE_bitmap_stride,
                                  HL_bitmap_data); /* tail call */
      return;
    }
    else
    {
      goto unmasked_inverted;
    }
  }

  // EX AF,AF'  -- unbank flags (carry => masked) and A_width_bytes

  if (zero_flipped) { // Z set if flipped
    if (carry_masked_flag)
    {
      plot_masked_sprite_by_width(state,
                                  A_width_bytes,
                                  HLdash_backbuf_addr,
                                  B_height,
                                  DE_bitmap_stride & 0xFF, /* Conv: Original only used E' */
                                  HL_bitmap_data); /* tail call */
    }
    else
    {
      plot_sprite(state,
                  A_width_bytes,
                  HLdash_backbuf_addr,
                  B_height,
                  DE_bitmap_stride,
                  HL_bitmap_data); /* tail call */
    }
  }
  else
  {
    if (carry_masked_flag)
    {
      plot_masked_sprite_flipped(state,
                                 A_width_bytes,
                                 HLdash_backbuf_addr,
                                 B_height,
                                 DE_bitmap_stride,
                                 HL_bitmap_data); /* tail call */
    }
    else
    {
      plot_sprite_flipped(state,
                          A_width_bytes,
                          HLdash_backbuf_addr,
                          B_height,
                          DE_bitmap_stride,
                          HL_bitmap_data); /* tail call */
    }
  }
  return; /* all possible paths prior are tail call */

doc_unmasked_rows:
  // EX AF,AF'  -- unbank flags (carry => masked) and A_width_bytes
  if (carry_masked_flag)
    goto doc_masked_rows;
  SRL(A_width_bytes); // carry set if odd
  if (carry)
    goto doc_unmasked_odd;

  IX_jump_offset  = (4 - A_width_bytes) * 5;
  BCdash_callback = plot_sprite_even;

doc_set_callbacks:
  state->doc.plot_fn   = BCdash_callback;
  state->doc.plot_fn_2 = BCdash_callback;

  // EXX - UNBANK

  /* Conv: $9404–$941D is a loop (back-edge at $9417 JP $9404), structurally
   * identical to the doc_masked_rows loop below.  Each iteration subtracts the
   * current section height (B = B_clip_rows, then doc.rows_2nd) from
   * doc.rows_main; exits via $9407 JR Z / $9409 JR C when remaining ≤ 0.
   * $941A ADD A,B recovers the final (partial) section height; $941D JP falls
   * through to doc.plot_fn_2.  B' (= D_draw_height, banked) carries the actual
   * row count into each plot call; main B ($941B LD B,A) is for the back-buffer
   * address only.
   */
  BC_padding = B_clip_rows; /* $9403 EXX: MAIN B = B_clip_rows for first iteration */
  for (;;)
  {
    A_width_bytes = state->doc.rows_main - BC_padding; // $9404/$9406
    if (A_width_bytes > 0) {                           // $9407 JR Z / $9409 JR C
      state->doc.rows_main = A_width_bytes;            // $940B: update SM
      /* Conv: the Z80 leaves the advanced backbuffer address in shadow HL'
       * across the CALL (it is never reloaded from a fixed value); the C
       * callback returns it explicitly so it carries into the next iteration.
       * Conv: the row count drawn each call is the section height just
       * subtracted (BC_padding), not the outer B_height — mirrors the
       * doc_masked_rows loop below, which reuses the same variable for both
       * roles instead of a separate constant.
       */
      HLdash_backbuf_addr = state->doc.plot_fn(state,
                                               IX_jump_offset,
                                               HLdash_backbuf_addr,
                                               BC_padding,
                                               DE_bitmap_stride,
                                               HL_bitmap_data); // $940F: CALL doc.plot_fn
      HL_bitmap_data = state->doc.bitmap_ptr; // $9412: HL = SM bitmap ptr
      BC_padding = state->doc.rows_2nd;      // $9415: B = SM doc.rows_2nd
    }
    else
    {
      A_width_bytes += BC_padding;                   // $941A: A += B
      break;
    }
  }
  Bdash_height = A_width_bytes;                     // $941B: B = A
  // $941C EXX: B' = remaining rows (= Bdash_height); $941D JP doc.plot_fn_2
  state->doc.plot_fn_2(state,
                       IX_jump_offset,
                       HLdash_backbuf_addr,
                       Bdash_height,
                       DE_bitmap_stride,
                       HL_bitmap_data); /* tail call $941D */
  return;

doc_unmasked_odd:
  // this will need to become a jump offset and a new entry point for plot_sprite_odd is needed
  IX_jump_offset  = 5 * (3 - A_width_bytes);
  BCdash_callback = plot_sprite_odd_entrypt;
  goto doc_set_callbacks;

doc_masked_rows:
  IX_jump_offset = (8 - A_width_bytes) * 6; // plot_masked_sprite needs * 6
  state->doc.mask_bitmap_ptr = state->doc.bitmap_ptr;

  state->doc.mask_rows_2nd  = state->doc.rows_2nd;
  state->doc.mask_rows_main = state->doc.rows_main;

  // Bdash = 0xF; // mask [commented out - purpose unclear, appears unused]

  // EXX - UNBANK

  DE_bitmap_stride &= 0xFF; // clear top of DE_bitmap_stride
  /* Conv: $9442 `LD B,$00` (masked jump-table offset scratch) clobbers the
   * B_height that was popped into this bank at $93B2 before it is ever read;
   * the value the real Z80 actually uses for the first iteration below is
   * B_clip_rows, banked away at $93AE and restored by the $945C EXX -- this
   * mirrors the unmasked loop above, which explicitly seeds its first
   * iteration with `BC_padding = B_clip_rows`. Using the raw B_height
   * parameter here (unclipped) skipped the first-section split for
   * tall/close objects, truncating their top rows.
   */
  B_height = B_clip_rows; /* $945C EXX: MAIN B = B_clip_rows for first iteration */
  for (;;)
  {
    A_y_remaining = state->doc.mask_rows_main - B_height;
    if (A_y_remaining > 0)
    {
      state->doc.mask_rows_main = A_y_remaining;

      /* Conv: same backbuffer-address carry as the unmasked repeat loop
       * above (see the doc.plot_fn comment) — must be captured across calls.
       */
      HLdash_backbuf_addr = plot_masked_sprite(state,
                                               IX_jump_offset,
                                               B_height,
                                               DE_bitmap_stride,
                                               HL_bitmap_data,
                                               HLdash_backbuf_addr);

      HL_bitmap_data = state->doc.mask_bitmap_ptr;
      B_height       = state->doc.mask_rows_2nd;
    }
    else
    {
      B_height += A_y_remaining;
      plot_masked_sprite(state,
                         IX_jump_offset,
                         B_height,
                         DE_bitmap_stride,
                         HL_bitmap_data,
                         HLdash_backbuf_addr); /* tail call */
      return;
    }
  }

unmasked_inverted:
  DE_bitmap_stride  = E_bitmap_stride;
  HL_bitmap_data   += (B_height - 1) * DE_bitmap_stride;
  DE_bitmap_stride  = -DE_bitmap_stride;

  plot_sprite(state,
              A_width_bytes,
              HLdash_backbuf_addr,
              B_height,
              DE_bitmap_stride,
              HL_bitmap_data); /* was FALLTHROUGH */
}

/**
 * $949C: Plot an unmasked sprite to the back buffer
 *
 * Dispatches to the odd- or even-width inner loop based on whether
 * [width_bytes] is odd or even. For odd widths the low bit is the remainder
 * byte after dividing by 2; for even widths a jump-table offset selects where
 * in the unrolled POP loop to enter.
 *
 * Conv: Z80 uses `SRL A` to test the carry (bit 0 of A) and halve A
 *       simultaneously; C uses a bit test and a right shift separately.
 *
 * Conv: Row advance is via DEC H with a multi-step rollover in the Z80; C
 *       delegates to prev_buf_row().
 *
 * \param[in] width_bytes   Draw width of bitmap, in bytes. (was A)
 * \param[in] backbuf_addr  Back-buffer address to draw at. (was HL)
 * \param[in] height        Number of rows to draw. (was B')
 * \param[in] bitmap_stride Stride of bitmap data, in bytes. (was DE')
 * \param[in] bitmap_data   Source bitmap data. (was HL')
 */
static void plot_sprite(chqstate_t *state,
                        int         width_bytes,
                        u8         *backbuf_addr,
                        int         height,
                        int         bitmap_stride,
                        const u8   *bitmap_data)
{
  int odd;         /* non-zero when width_bytes is odd, selecting the odd path (was carry) */
  int jump_offset; /* byte offset into the unrolled POP jump table (was IX) */

  assert(width_bytes >= 1);
  assert(VALID_BACKBUF_PTR(backbuf_addr));
  assert(height >= 1);
  assert(bitmap_data != NULL);

  odd           = width_bytes & 1;
  width_bytes >>= 1;
  if (odd)
  {
    plot_sprite_odd(state,
                    width_bytes,
                    backbuf_addr,
                    height,
                    bitmap_stride,
                    bitmap_data);
  }
  else
  {
    jump_offset = 5 * (4 - width_bytes); // 5 bytes/op
    plot_sprite_even(state,
                     jump_offset,
                     backbuf_addr,
                     height,
                     bitmap_stride,
                     bitmap_data);
  }
}

/**
 * $94B1: Plot an unmasked sprite (even byte widths)
 *
 * Draws up to 8 bytes per row (4 pairs of 2) into the back buffer using a
 * POP-unroll inner loop, entered via [jump_offset]. Each row advances backward
 * through the back buffer using prev_buf_row.
 *
 * Conv: Z80 sets SP = HL (bitmap pointer) and uses POP DE to load two bytes at
 *       a time — the fastest possible load on Z80. C uses a plain src pointer
 *       with `*src++` pairs.
 *
 * Conv: Z80 enters the unrolled POP loop via `JP (IX)` (IX = table base +
 *       [jump_offset]); C uses switch/case with fallthrough.
 *
 * Conv: Z80 self-modifies `LD SP,$0000` at $94BF to save the original SP; not
 *       needed in C.
 *
 * Conv: Row advance uses DEC H with multi-step carry correction in Z80; C
 *       delegates to prev_buf_row().
 *
 * \param[in] jump_offset   Byte offset into the unrolled POP table. (was IX)
 * \param[in] backbuf_addr  Back-buffer address to draw at. (was HL)
 * \param[in] height        Number of rows to draw. (was B')
 * \param[in] bitmap_stride Stride of bitmap data, in bytes. (was DE')
 * \param[in] bitmap_data   Source bitmap data. (was HL')
 *
 * \return                  Back-buffer address of the last row drawn.
 */
static u8 *plot_sprite_even(chqstate_t *state,
                            int         jump_offset,
                            u8         *backbuf_addr,
                            int         height,
                            int         bitmap_stride,
                            const u8   *bitmap_data)
{
  const u8 *src;          /* bitmap source pointer; Z80 used SP via POP (was SP) */
  u8       *backbuf_orig; /* row start in back buffer, saved for prev_buf_row (was A) */
  int       n;            /* bytes to copy this row: (4 − case) × 2 (Conv: no Z80 register) */

  assert(jump_offset % 5 == 0);
  /* Conv: case 4 (jump_offset=20) is valid: Z80 offset 20 lands at $94DC
   * (LD L,A), the post-table row-restore that follows all four plot entries,
   * drawing 0 pairs. This happens when the sprite is clipped to 0 bytes wide
   * at the right edge. */
  assert(jump_offset / 5 >= 0 && jump_offset / 5 <= 4);
  assert(VALID_BACKBUF_PTR(backbuf_addr));
  assert(height >= 1 && height < 192);
  assert(bitmap_data != NULL);

  /* Conv: B & C moved into prev_buf_row
   * EXX - bank
   */
  goto plot_sprite_even_start;

  for (;;)
  {
    // EXX - bank
    if (--height == 0)
      return backbuf_addr;

    bitmap_data += bitmap_stride; // Advance to start of next row

plot_sprite_even_start:
    src = bitmap_data;
    // EXX - unbank
    backbuf_orig = backbuf_addr;
    /* Conv: Z80 jump table (4 − case) POP pairs → (4 − case)×2 bytes. */
    n = (4 - jump_offset / 5) * 2;
    assert(VALID_BACKBUF_PTR(backbuf_addr));
    memcpy(backbuf_addr, src, (size_t)n);
    backbuf_addr = ADDRTOBACKBUF(prev_buf_row(BACKBUFTOADDR(backbuf_orig)));
  }
}

/**
 * $94F2: Plot an unmasked sprite (odd byte widths)
 *
 * Derives the jump-table offset from [width_bytes] and delegates to
 * plot_sprite_odd_entrypt, which runs the odd-width unrolled inner loop. The
 * Z80 function falls through directly to ps_odd_jumptable.
 *
 * Conv: Z80 uses INC A; CPL; ADD A,5 to compute (4 - A) for the jump offset; C
 *       uses a direct expression.
 *
 * Conv: Z80 uses SP and POP for source reads; C uses a plain src pointer.
 *
 * Conv: Row advance uses DEC H with carry correction; C uses prev_buf_row().
 *
 * \param[in] width_bytes   Number of byte pairs in the bitmap width (halved).
 *                          (was A)
 * \param[in] backbuf_addr  Back-buffer address to draw at. (was HL)
 * \param[in] height        Number of rows to draw. (was B')
 * \param[in] bitmap_stride Stride of bitmap data, in bytes. (was DE')
 * \param[in] bitmap_data   Source bitmap data. (was HL')
 *
 * \return                  Back-buffer address of the last row drawn.
 */
static u8 *plot_sprite_odd(chqstate_t *state,
                           int         width_bytes,
                           u8         *backbuf_addr,
                           int         height,
                           int         bitmap_stride,
                           const u8   *bitmap_data)
{
  int jump_offset; /* byte offset into the unrolled POP jump table (was IX) */

  assert(width_bytes >= 0 && width_bytes <= 3);
  assert(VALID_BACKBUF_PTR(backbuf_addr));
  assert(height >= 1);
  assert(bitmap_data != NULL);

  jump_offset = 5 * (3 - width_bytes); // 5 bytes/op

  return plot_sprite_odd_entrypt(state,
                                 jump_offset,
                                 backbuf_addr,
                                 height,
                                 bitmap_stride,
                                 bitmap_data); /* was FALLTHROUGH */
}

/**
 * $9503: Direct entry point for plot_sprite_odd (ps_odd_entry)
 *
 * Runs the odd-width unrolled POP inner loop directly from a precomputed
 * [jump_offset], skipping the width-to-offset calculation done by
 * plot_sprite_odd. Used as a callback where the offset is already known.
 *
 * Conv: Z80 self-modifies `LD SP,$0000` at $9510 to save the original SP; not
 *       needed in C.
 *
 * Conv: Row advance uses DEC H with carry correction; C uses prev_buf_row().
 *
 * \param[in] jump_offset   Byte offset into the unrolled POP table. (was IX)
 * \param[in] backbuf_addr  Back-buffer address to draw at. (was HL)
 * \param[in] height        Number of rows to draw. (was B')
 * \param[in] bitmap_stride Stride of bitmap data, in bytes. (was DE')
 * \param[in] bitmap_data   Source bitmap data. (was HL')
 *
 * \return                  Back-buffer address of the last row drawn.
 */
static u8 *plot_sprite_odd_entrypt(chqstate_t *state,
                                   int         jump_offset,
                                   u8         *backbuf_addr,
                                   int         height,
                                   int         bitmap_stride,
                                   const u8   *bitmap_data)
{
  const u8 *src;          /* was SP */
  u8       *backbuf_orig; /* was A */
  int       n;            /* bytes to copy this row: (4 − case)×2 − 1 (Conv: no Z80 register) */

  assert(jump_offset % 5 == 0);
  assert(jump_offset / 5 >= 0 && jump_offset / 5 <= 3);
  assert(VALID_BACKBUF_PTR(backbuf_addr));
  assert(height >= 1);
  assert(bitmap_data != NULL);

  /* Conv: B & C moved into prev_buf_row
   * EXX - bank
   */
  goto plot_sprite_odd_start;

  for (;;)
  {
    // EXX - bank
    if (--height == 0)
      return backbuf_addr;

    bitmap_data += bitmap_stride;

plot_sprite_odd_start:
    src = bitmap_data;
    // EXX - unbank
    backbuf_orig = backbuf_addr;
    /* Conv: Z80 jump table 3 POP pairs + 1 odd byte → (4 − case)×2 − 1 bytes. */
    n = (4 - jump_offset / 5) * 2 - 1;
    memcpy(backbuf_addr, src, (size_t)n);
    backbuf_addr = ADDRTOBACKBUF(prev_buf_row(BACKBUFTOADDR(backbuf_orig)));
  }
}

/**
 * $9542: Plot a horizontally flipped unmasked sprite to the back buffer
 *
 * Advances [backbuf_addr] by [width_bytes] so that the back buffer is filled
 * right-to-left, then dispatches to the odd- or even-width flipped inner loop.
 * Each byte is bit-reversed via the flip table (state->flipped) before being
 * written, giving a horizontal mirror of the source sprite.
 *
 * Conv: Z80 uses `SRL A` to test the carry (bit 0 of A) and halve A
 *       simultaneously; C uses a bit test and a right shift separately.
 *
 * Conv: Row advance via DEC H with carry correction in Z80; C uses
 *       prev_buf_row().
 *
 * \param[in] width_bytes   Draw width of bitmap, in bytes. (was A)
 * \param[in] backbuf_addr  Back-buffer address of the leftmost byte to draw.
 *                          (was HL)
 * \param[in] height        Number of rows to draw. (was B')
 * \param[in] bitmap_stride Stride of bitmap data, in bytes. (was E')
 * \param[in] bitmap_data   Source bitmap data. (was HL')
 */
static void plot_sprite_flipped(chqstate_t *state,
                                int         width_bytes,
                                u8         *backbuf_addr,
                                int         height,
                                int         bitmap_stride,
                                const u8   *bitmap_data)
{
  int odd;         /* non-zero when width_bytes is odd, selecting the odd path (was carry) */
  int jump_offset; /* byte offset into the flipped-POP jump table (was IX) */

  assert(width_bytes >= 1);
  assert(VALID_BACKBUF_PTR(backbuf_addr));
  assert(height >= 1);
  assert(bitmap_data != NULL);

  backbuf_addr += width_bytes;

  odd           = width_bytes & 1;
  width_bytes >>= 1;
  if (odd)
  {
    plot_sprite_flipped_odd(state,
                            width_bytes,
                            backbuf_addr,
                            height,
                            bitmap_stride,
                            bitmap_data);
    return;
  }

  // sprite has even width

  jump_offset = 9 * (4 - width_bytes); // 9 bytes/op
  plot_sprite_flipped_even(state,
                           jump_offset,
                           state->flipped,
                           backbuf_addr,
                           height,
                           bitmap_stride,
                           bitmap_data); /* was FALLTHROUGH */
}

/**
 * $9565: Plot a horizontally flipped sprite (even byte widths)
 *
 * Draws up to 8 bytes per row right-to-left into the back buffer, bit-
 * reversing each source byte via [flip_table]. Each pair of bytes is written
 * using POP reads in the Z80 (SP as source); C uses a plain src pointer. The
 * unrolled inner loop is entered via [jump_offset] (9 bytes per operation).
 *
 * Conv: Z80 uses SP = HL bitmap pointer and POP DE for two-byte reads; C uses a
 *       plain src pointer.
 *
 * Conv: Z80 enters the flip+write loop via `JP (IX)`; C uses switch/case with
 *       fallthrough.
 *
 * Conv: Row advance via DEC H with carry correction; C uses prev_buf_row().
 *
 * \param[in] jump_offset   Byte offset into the unrolled flip-POP table.
 *                          (was IX)
 * \param[in] flip_table    256-entry bit-reversal look-up table. (was DE)
 * \param[in] backbuf_addr  Back-buffer address to draw at. (was HL)
 * \param[in] height        Number of rows to draw. (was B')
 * \param[in] bitmap_stride Stride of bitmap data, in bytes. (was DE')
 * \param[in] bitmap_data   Source bitmap data. (was HL')
 */
static void plot_sprite_flipped_even(chqstate_t *state,
                                     int         jump_offset,
                                     const u8   *flip_table,
                                     u8         *backbuf_addr,
                                     int         height,
                                     int         bitmap_stride,
                                     const u8   *bitmap_data)
{
  const u8 *src;    /* bitmap source pointer; Z80 used SP via POP (was SP) */
  u8 *backbuf_orig; /* row start in back buffer, saved for prev_buf_row (was A) */

  assert(jump_offset % 9 == 0);
  assert(jump_offset / 9 >= 0 && jump_offset / 9 <= 3);
  assert(flip_table != NULL);
  assert(VALID_BACKBUF_PTR(backbuf_addr));
  assert(height >= 1);
  assert(bitmap_data != NULL);

  goto plot_sprite_flipped_even_start;

  for (;;)
  {
    // EXX - UNBANK
    if (--height == 0)
      return;

    bitmap_data += bitmap_stride;

plot_sprite_flipped_even_start:
    src = bitmap_data;
    // EXX - BANK
    backbuf_orig = backbuf_addr;
    // EX AF,AF' - BANK
    switch (jump_offset / 9)
    {
    default:
      assert(0);
    case 0:
      *backbuf_addr-- = flip_table[*src++];
      *backbuf_addr-- = flip_table[*src++];
    case 1:
      *backbuf_addr-- = flip_table[*src++];
      *backbuf_addr-- = flip_table[*src++];
    case 2:
      *backbuf_addr-- = flip_table[*src++];
      *backbuf_addr-- = flip_table[*src++];
    case 3:
      *backbuf_addr-- = flip_table[*src++];
      *backbuf_addr-- = flip_table[*src++];
    }
    // EX AF,AF' - UNBANK
    backbuf_addr = ADDRTOBACKBUF(prev_buf_row(BACKBUFTOADDR(backbuf_orig)));
  }
}

/**
 * $95B3: Plot a horizontally flipped sprite (odd byte widths)
 *
 * Draws up to 7 bytes per row (the odd trailing byte plus up to 3 pairs)
 * right-to-left into the back buffer, bit-reversing each byte via
 * state->flipped. The Z80 function adds 1 to [width_bytes] before computing the
 * jump offset, making the effective range ([width_bytes]+1) = 1..4 pairs.
 *
 * Conv: Z80 uses SP and POP for source reads; C uses a plain src pointer.
 *
 * Conv: Z80 enters the unrolled loop via `JP (IX)`; C uses switch/case with
 *       fallthrough.
 *
 * Conv: Row advance via DEC H with carry correction; C uses prev_buf_row().
 *
 * \param[in] width_bytes   Number of byte pairs (halved width from caller).
 *                          (was A)
 * \param[in] backbuf_addr  Back-buffer address to draw at. (was HL)
 * \param[in] height        Number of rows to draw. (was B')
 * \param[in] bitmap_stride Stride of bitmap data, in bytes. (was E')
 * \param[in] bitmap_data   Source bitmap data. (was HL')
 */
static void plot_sprite_flipped_odd(chqstate_t *state,
                                    int         width_bytes,
                                    u8         *backbuf_addr,
                                    int         height,
                                    int         bitmap_stride,
                                    const u8   *bitmap_data)
{
  int       jump_offset;  /* unroll jump index into the flip-write table (was IX) */
  const u8 *src;          /* bitmap source pointer; Z80 used SP via POP (was SP) */
  u8       *backbuf_orig; /* row start in back buffer, saved for prev_buf_row (was A) */

  assert(width_bytes >= 0 && width_bytes <= 3);
  assert(VALID_BACKBUF_PTR(backbuf_addr));
  assert(height >= 1);
  assert(bitmap_data != NULL);

  width_bytes++;
  jump_offset = 4 - width_bytes; // 9 bytes/op mult - removed

  /* Conv: Removed D' the flipped bytes table ptr
   * EXX - bank
   * Ddash = 0;  widen bitmap_stride to DE'
   */

  goto psf_odd_body;

  for (;;)
  {
    // EXX - bank
    if (--height == 0)
      return;

    bitmap_data += bitmap_stride;

psf_odd_body:
    src = bitmap_data;
    // EXX - unbank
    backbuf_orig = backbuf_addr;
    switch (jump_offset)
    {
    default:
      assert(0);
    case 0:
      // Conv: Original uses POP that loads 16 bits at a time
      *backbuf_addr-- = state->flipped[*src++];
      *backbuf_addr-- = state->flipped[*src++];
    case 1:
      *backbuf_addr-- = state->flipped[*src++];
      *backbuf_addr-- = state->flipped[*src++];
    case 2:
      *backbuf_addr-- = state->flipped[*src++];
      *backbuf_addr-- = state->flipped[*src++];
    case 3:
      *backbuf_addr-- = state->flipped[*src++];
    }
    backbuf_addr = ADDRTOBACKBUF(prev_buf_row(BACKBUFTOADDR(backbuf_orig)));
  }
}

/**
 * $961B: Advance the three-byte LFSR and return a pseudo-random byte
 *
 * Each call mutates the three-byte seed in state->rng_seed as follows:
 *
 * seed[0] -= 141            ($961E–$9621) seed[1] += 3
 * ($9623–$9625) A        = seed[0] + seed[1], then rotated right ($9626–$9628)
 * seed[2]  = A + RRCA(seed[2])  ($9629–$962C)
 *
 * The returned value is A (= updated seed[2]).
 *
 * Conv: Z80 uses RRCA at $9628 (rotate A right circular) and RRC (HL) at $9629
 *       (rotate seed[2] right circular, setting carry). The C macro RRC(r) uses
 *       the local variable `carry` as a scratch; it is not read before being
 *       written, so any prior value is irrelevant.
 *
 * \return Pseudo-random byte.
 */
static u8 rng(chqstate_t *state)
{
  u8 *HL_seed; /* pointer walking rng_seed[0..2] (was HL) */
  u8  A;       /* accumulator; final result (was A) */
  int carry;   /* carry scratch required by the RRC macro (carry) */

  HL_seed     = &state->rng_seed[0];
  A           = *HL_seed - 141;
  *HL_seed++  = A;
  *HL_seed   += 3;
  A          += *HL_seed++;
  RRC(A);
  RRC(*HL_seed);
  A          += *HL_seed;
  *HL_seed    = A;
  return A;
}

/**
 * $9945: Initiate a chatter sequence if priority allows it
 *
 * Sets up a new chatter display. If chatter is already in progress and the
 * running [priority] is at least as high as the requested [priority], the new
 * request is silently ignored. Otherwise the state machine is primed with the
 * new block pointer and reset to CHATTERSTATE_START.
 *
 * \param[in] priority   Priority of this chatter; higher values win. (was A)
 * \param[in] chatterblk Pointer to the chatter data block to play. (was HL)
 */
void start_chatter(chqstate_t       *state,
                   chatterpriority_t priority,
                   const u8         *chatterblk)
{
  int chatter_state; /* current FSM state, checked against IDLE and STOP (was A) */

  assert(chatterblk);

  chatter_state = state->chatter_state;
  if (chatter_state != CHATTERSTATE_IDLE &&
      chatter_state < CHATTERSTATE_STOP)
    if (state->chatter_priority >= priority)
      return;

  state->chatter_priority = priority;
  state->chatterblk_ptr   = chatterblk;
  state->chatter_delay    = 0;
  state->chatter_state    = CHATTERSTATE_START;
}

/**
 * $9965: Advance the chatter state machine one frame
 *
 * Drives the four-state chatter FSM each frame: - STARTING (1): transitions to
 * RUN, clears the message line and starts the noise-in effect. - RUN (2): if
 * the noise effect is still counting down, drives it; otherwise advances the
 * message cursor with an optional blink animation, or reads the next chatter
 * command (STOP, PAUSE or a new message block). - STOPPING (3): counts down
 * noise.counter; on expiry enters IDLE and wipes the face attributes to black.
 * - IDLE (0): blinks a space cursor off-screen (purely cosmetic).
 *
 * Triggers a screen draw at the end of every call.
 *
 * Conv: The idle cursor blink byte ($AA/$55 alternator) was self-modified at
 *       $9982; C reads and writes state->chatter_cursor_blink instead.
 */
void drive_chatter(chqstate_t *state)
{
  int          carry;         /* carry from RRC/RR operations (carry) */
  int          chatter_state; /* FSM state at entry, decremented to dispatch (was A) */
  char         character;     /* character to display: space or message char (was D) */
  u8           rotating;      /* cursor blink byte, RRC-rotated each frame (was A) */
  int          x;             /* x position for mini-font cursor plot (was A) */
  int          delay;         /* chatter display delay counter (was A) */
  u8           B;             /* copy of chatter_delay used for RR blink-rate test (was B) */
  const char  *HL_nextchar;   /* pointer to current character in message string (was HL) */
  const u8    *chatterblk;    /* pointer into the chatter data block (was HL) */
  int          chattercmd;    /* command byte from chatterblk: $FF=stop, $FE=pause (was A) */

  carry = 0;

  chatter_state = state->chatter_state;
  if (--chatter_state == 0) // starting (1)
    goto starting;

  if (--chatter_state == 0) // displaying (2)
    goto do_noise_effect;

  if (--chatter_state == 0) { // stopping (3)
    if (--state->noise.counter)
    {
      draw_noise_effect(state, state->noise.counter); /* tail call */
      goto exit;
    }

    // enter idle state, hide face by wiping attrs to black on black
    state->chatter_state = CHATTERSTATE_IDLE;
    clear_face_attributes(state, 0 /* black on black attrs */);
  }

  // idle state (0)

  character = ' ';
  rotating  = state->chatter_cursor_blink; // Conv: Was self modified
  RRC(rotating);
  state->chatter_cursor_blink = rotating;
  x                           = 0xFF; // ie -1
  if (carry)
    plot_mini_font_cursor_on(state, x, character); /* tail call */
  else
    plot_mini_font_cursor_off(state, x, character); /* tail call */
  goto exit;

do_noise_effect:
  if (state->noise.counter)
  {
    drive_noise_effect(state, state->noise.counter); /* tail call */
    goto exit;
  }
  delay = state->chatter_delay;
  if (delay == 0)
    goto clear_line;

  delay--;
  state->chatter_delay = delay;
  B                    = state->chatter_delay;
  if (delay == 0)
    goto read_message;

  HL_nextchar = state->next_character - 1; // addr of next char
  character = *HL_nextchar & ~EOS; // load char and clear any terminator
  x           = state->message_x - 1;
  RR(B);
  if (carry)
    plot_mini_font_cursor_on(state, x, character); /* tail call */
  else
    plot_mini_font_cursor_off(state, x, character); /* tail call */
  goto exit;

clear_line:
  x = state->message_x;
  if (x)
  {
    pc_clear_line(state, x); /* tail call */
    goto exit;
  }

read_message:
  chatterblk = state->chatterblk_ptr;
  chattercmd = *chatterblk;
  if (chattercmd == CHATTERCMD_STOP)
  {
    drive_chatter_stop(state);
    goto exit;
  }
  if (chattercmd != CHATTERCMD_PAUSE)
  {
    pc_chatter_message(state, chatterblk); /* tail call */
    goto exit;
  }
  /* Conv: The next byte is no longer an address but an index into table of
   * chatter blocks.
   */
  state->chatterblk_ptr = chatter_blocks[*++chatterblk];
  goto clear;

  // Conv: drive_chatter_stop lived here.

starting:
  state->chatter_state = CHATTERSTATE_RUN;

clear:
  clear_message_line(state);
  drive_noise_effect(state, 4); /* tail call */

exit:
  return;
}

/**
 * $99D3: Begin the chatter stop sequence
 *
 * Primes the noise-out countdown (noise.counter = 4), switches the FSM to
 * STOPPING, and clears the on-screen message line. The noise effect will count
 * down over the next four frames before entering IDLE.
 */
void drive_chatter_stop(chqstate_t *state)
{
  state->noise.counter = 4;
  state->chatter_state = CHATTERSTATE_STOP;
  clear_message_line(state); /* tail call */
}

/**
 * $99EC: Resolve the speaking character and start showing the message
 *
 * Walks the current chatter block, skipping RANDOM ($FC) command bytes each of
 * which triggers a three-way random branch to select the actual sub-block. The
 * first non-$FC byte is the speaking character's ID (0=pilot, 1=Nancy,
 * 2=Raymond, 3=Tony). The corresponding face bitmap is plotted at screen
 * position (176,8), then pc_chatter_message is called to queue the message.
 *
 * Conv: Z80 computes face bitmap address via repeated ADD HL,DE (multiply by
 *       $B4=180); C indexes directly into bitmap_faces[].
 *
 * Conv: Chatter block entries were Z80 addresses; C uses table indices into
 *       chatter_blocks[].
 */
static void print_chatter(chqstate_t *state)
{
  const u8 *chatterblk; /* pointer walking the chatter block data (was HL) */
  int       cmd;        /* command byte: $FC=random choice, or character ID (was A) */
  int       rnd;        /* random byte used for three-way branch (was A) */
  const u8 *face;       /* pointer to the face bitmap for the speaking character (was HL) */

  chatterblk = state->chatterblk_ptr;
  assert(chatterblk);

  for (;;)
  {
    cmd = *chatterblk++; /* read a command (0xFC) or speaking character's ID */
    if (cmd != CHATTERCMD_RANDOM)
      break;

    /* Three-way random choice */
    rnd = rng(state);
    if (rnd >= 0x55)
    {
      chatterblk += 1; // Conv: was += 2 in Z80 (2-byte address), now 1-byte index
      if (rnd >= 0xAA)
        chatterblk += 1;
    }
    /* Conv: This is now an index and no longer an address */
    assert(*chatterblk < CHATTERBLK__LIMIT);
    chatterblk = chatter_blocks[*chatterblk];
  }

  /* cmd is now the character ID */
  assert(cmd <= CHATTERCHR_TONY);
  face = state->stage->addrof_perp_mugshot_bitmap;
  if (cmd != CHATTERCHR_PILOT)
    face = &bitmap_faces[(cmd - 1) * FACEBYTES]; // Conv: Simplified

  plot_face(state, 0x4036, face); /* Set screen plot address to (176,8) */

  pc_chatter_message(state, chatterblk); /* was FALLTHROUGH */
}

/**
 * $9A24: Load the next message string from a chatter block
 *
 * Reads a string index from the chatter block, resolves it to a C string (from
 * common_chatter_strings[] or the stage's per-stage strings), saves the updated
 * block pointer and the string start in state, then falls through to
 * pc_clear_line to begin displaying from column 0.
 *
 * \param[in] chatterblk Pointer to the current position in the chatter block.
 *                       (was HL)
 *
 * Conv: Z80 stores a 2-byte message address; C stores a 1-byte index into
 *       common_chatter_strings[] or stage->chatter_strings[].
 */
static void pc_chatter_message(chqstate_t *state, const u8 *chatterblk)
{
  int         string_index; /* index into chatter string tables (Conv: no Z80 register) */
  const char *DE_string;    /* pointer to the resolved message string (was DE) */

  // Conv: Original game loads an address directly here.
  assert(*chatterblk < CHATTERSTR__LIMIT);
  string_index = *chatterblk++;
  if (string_index < CHATTERSTR_PERP_DESC_1)
  {
    DE_string = common_chatter_strings[string_index];
  }
  else
  {
    assert(string_index < CHATTERSTR__LIMIT);
    DE_string = state->stage->chatter_strings[string_index - CHATTERSTR_PERP_DESC_1];
  }
  assert(DE_string);
  state->chatterblk_ptr = chatterblk;
  state->next_character = DE_string;
  pc_clear_line(state, 0); /* was FALLTHROUGH */
}

/**
 * $9A30: Plot the next character into the chatter message line
 *
 * If [x] is zero, clears the message line first. Reads the next character from
 * state->next_character (masking the EOS bit), plots it with a cursor block at
 * column [x], and advances the message position. If the EOS bit was set the
 * character is the last one; a delay of 10 frames is set so the player can read
 * it before the display cycles on.
 *
 * \param[in] x Column at which to plot the character. Zero triggers a line
 *              clear first. (was A)
 */
static void pc_clear_line(chqstate_t *state, int x)
{
  const char *nextch;    /* pointer to the current character in the message string (was HL) */
  char        character; /* character to plot, with EOS bit cleared (was D) */

  if (x == 0)
    clear_message_line(state);

  nextch = state->next_character;
  assert(nextch);
  character = *nextch & ~EOS; // remove any terminator
  assert(character >= ' ' && character <= 'Z');
  plot_mini_font_cursor_on(state, x, character);
  if (*nextch++ & EOS)         // if terminated
    state->chatter_delay = 10; // pause at end of string
  state->message_x      = x + 1;
  state->next_character = nextch;
}

/**
 * $9A55: Advance the noise effect counter and dispatch
 *
 * Decrements noise.counter and stores it. If the [counter] has reached zero the
 * noise effect is over: calls print_chatter to reveal the face and message.
 * Otherwise falls through to draw_noise_effect to render the next static frame.
 *
 * \param[in] counter Current noise counter value, decremented before use.
 *                    (was A)
 */
static void drive_noise_effect(chqstate_t *state, int counter)
{
  state->noise.counter = --counter;
  if (counter == 0)
    print_chatter(state); /* tail call */
  else
    draw_noise_effect(state, counter); /* was FALLTHROUGH */
}

/**
 * $9A5C: Render one frame of the noise/static effect over the face area
 *
 * Uses the bottom bit of [counter] (via RRA) to alternate between showing a
 * cursor-on or cursor-off space at x=-1. Then iterates 40 screen rows of 4
 * bytes each, computing pseudo-random pixel values by XOR-rotating the
 * noise.bytes[] state array and writing the result directly to screen memory in
 * the face area starting at (176,8). Finishes by setting the face attributes to
 * bright-white-on-black.
 *
 * \param[in] counter Noise counter; bit 0 selects cursor style. (was A)
 *
 * Conv: Z80 uses RRA to shift bit 0 into carry; C uses RR([counter]) which
 *       updates the local carry variable.
 */
static void draw_noise_effect(chqstate_t *state, int counter)
{
  int   carry;           /* carry from RR(counter), selects cursor-on or off (carry) */
  int   x;               /* cursor x position, always -1 (0xFF) (was A) */
  char  character;       /* character to plot, always space (was D) */
  u16   DE_screen;       /* screen address walking through the face area rows (was DE) */
  int   C;               /* outer row counter, 40 rows (was C) */
  int   B;               /* inner column counter, 4 bytes per row (was B) */
  u16   DE_screen_saved; /* row start saved across the inner column loop (was stack) */
  u8   *noisebytes;      /* pointer into state->noise.bytes[] (was HL) */
  u8    A;               /* accumulated noise byte written to screen (was A) */

  carry = 0;

  RR(counter);
  x         = 0xFF;
  character = ' ';
  if (!carry)
    plot_mini_font_cursor_on(state, x, character);
  else
    plot_mini_font_cursor_off(state, x, character);

  DE_screen = 0x4036; // Set plot address to (176,8)
  C = 40; // rows
  do
  {
    B = 4; // columns
    DE_screen_saved = DE_screen; /* was PUSH */
    noisebytes      = &state->noise.bytes[0];
    do
    {
      A             = *noisebytes - B;
      *noisebytes++ = A;
      RLC(A);
      A           += *noisebytes;
      *noisebytes  = A;
      state->speccy->screen.pixels[DE_screen - SCREEN_START_ADDRESS] = A;
      DE_screen++; /* was E++ */
    }
    while (--B > 0);
    DE_screen = DE_screen_saved; /* was POP - restore row ptr */
    DE_screen = next_screen_row(DE_screen);
  }
  while (--C > 0);

  /* the following will call draw() for us */
  clear_face_attributes(state, attribute_BRIGHT_WHITE_OVER_BLACK); /* was FALLTHROUGH */
}

/**
 * $9A98: Fill the face-area screen attributes
 *
 * Writes [attr] to a 4-column × 5-row block of attribute bytes starting at
 * screen attribute address $5836 (row 22, column 1). Called with
 * attribute_BRIGHT_WHITE_OVER_BLACK when drawing noise, and 0 (black on black)
 * when wiping the face after the chatter sequence ends.
 *
 * \param[in] attr Attribute byte to fill the face area with. (was A)
 */
static void clear_face_attributes(chqstate_t *state, int attr)
{
  u8 *addr;       /* pointer to the current attribute row in the face area (was HL) */
  int iterations; /* row countdown, 5 rows (was B) */

  // Screen attribute (22,1) (Conv: address -> offset)
  addr       = ADDRTOATTRS(FACE_ATTRS_ADDR);
  iterations = FACEATTRHEIGHT; // 5 rows
  do
  {
    // Conv: Screen write now goes via state.
    memset(addr, attr, FACEATTRWIDTH);
    addr += SCREEN_ATTRIBUTES_WIDTH;
  }
  while (--iterations > 0);

  update_attrs(state, FACE_ATTRS_ADDR, 4 * 8, 5 * 8); /* Conv: added */
}

/**
 * $9AAB: Plot a face bitmap and its attribute block to the screen
 *
 * Copies FACEBITMAPBYTES (160) bytes of [face] bitmap data to the ZX Spectrum
 * starting at [screen], advancing one scanline at a time using the standard
 * ZX Spectrum row-advance logic. Falls through to plot_face_attributes to
 * write the matching colour attribute block.
 *
 * \param[in] screen ZX Spectrum screen address to start drawing at (always
 *                   $4036, i.e. row 8 pixel 6 of the display). (was DE)
 * \param[in] face   Pointer to face data: bitmap bytes followed immediately by
 *                   attribute bytes. (was HL)
 */
static void plot_face(chqstate_t *state, int screen, const u8 *face)
{
  u16 saved_screen; /* screen start address saved for the attribute pass (was PUSH DE) */
  int counter;      /* byte countdown: FACEBITMAPBYTES (160) down to 0 (was BC) */

  assert(screen >= SCREEN_START_ADDRESS && screen < SCREEN_END_ADDRESS);
  assert(face);

  counter       = FACEBITMAPBYTES;
  saved_screen  = screen;
  screen       -= SCREEN_START_ADDRESS; // Conv: address -> offset
  for (;;)
  {
    memcpy(&state->speccy->screen.pixels[screen], face, 4); /* Conv: memcpy */
    face    += 4;
    counter -= 4;
    if (counter == 0)
      break;

    screen = next_screen_row(screen);
  }

  /* the following will call draw() for us */
  plot_face_attributes(state, saved_screen, face); /* was FALLTHROUGH */
}

/**
 * $9ACE: Write the attribute block for a face bitmap
 *
 * Derives the attribute-area start address from the saved bitmap [screen]
 * address: the high byte encodes the pixel band (0–2), which maps to attribute
 * rows $58xx–$5Axx. Copies FACEATTRBYTES (20) attribute bytes in runs of 4,
 * advancing by one attribute row (32 bytes) between runs.
 *
 * \param[in] screen ZX Spectrum screen address saved from the bitmap pass; its
 *                   high byte encodes the display band. (was stack/POP DE)
 * \param[in] face   Pointer to the attribute bytes that follow the bitmap data
 *                   in the [face] data block. (was HL)
 */
static void plot_face_attributes(chqstate_t *state, int screen, const u8 *face)
{
  u8 A_attrhi; /* screen high byte, rotated to extract band, then biased to $58 (was A) */
  int counter; /* byte countdown: FACEATTRBYTES (20) down to 0 (was BC) */

  A_attrhi  = screen >> 8;
  A_attrhi  = (A_attrhi >> 3) & 3;
  A_attrhi += 0x58;
  screen    = (A_attrhi << 8) | (screen & 0xFF);
  screen   -= SCREEN_ATTRIBUTES_START_ADDRESS; // Conv: address -> offset
  counter   = FACEATTRBYTES;
  for (;;)
  {
    memcpy(&state->speccy->screen.attributes[screen], face, 4); /* Conv: memcpy */
    screen  += 4;
    face    += 4;
    counter -= 4;
    if (counter == 0)
      break;

    /* Conv: Z80 moves down a row via byte-split ADD A,$1C + carry-into-D,
     * because it walks real $58xx-$5Axx addresses. screen is already a flat
     * offset into attributes[] here, so the equivalent move is a plain +32
     * (this +0x1C plus the +4 already applied above). */
    screen += 0x1C;
  }

  update_attrs(state, FACE_ATTRS_ADDR, 4 * 8, 5 * 8); /* Conv: added */
}

/**
 * $9AEC: Plot a mini-font character with no cursor underline
 *
 * Entry point with BC=0: both extra bitmap bytes are zero so no cursor block
 * appears beneath the [character].
 *
 * \param[in] x         Column index (0–based); 0xFF means the special
 *                      off-screen cursor position. (was A)
 * \param[in] character ASCII character to draw. (was D)
 */
static void plot_mini_font_cursor_off(chqstate_t *state, int x, char character)
{
  plot_mini_font_char(state, x, character, ________, ________);
}

/**
 * $9AF1: Plot a mini-font character with a cursor underline
 *
 * Entry point with BC=$0780: B=$07 ORs three bits into the left glyph byte (the
 * cursor underline row) and C=$80 sets the MSB of the right glyph byte,
 * producing a visible cursor block beneath the [character].
 *
 * \param[in] x         Column index (0–based); 0xFF means the special
 *                      off-screen cursor position. (was A)
 * \param[in] character ASCII character to draw. (was D)
 */
static void plot_mini_font_cursor_on(chqstate_t *state, int x, char character)
{
  plot_mini_font_char(state, x, character, _____XXX, X_______);
}

/**
 * $9AF4: Plot one mini-font character to the chatter message line
 *
 * Computes the screen column byte address and right-shift amount from [x],
 * converts the ASCII character to a glyph ID, looks up the 6-row glyph bitmap
 * in minifont[], ORs in the extra bitmap bytes (used by the cursor underline),
 * right-shifts the combined 16-bit word to align it to the pixel column, masks
 * the left screen byte to preserve adjacent pixels, and writes two bytes per
 * row for MFHEIGHT (6) rows.
 *
 * \param[in] x        Column slot (0-based); 0xFF selects the off-screen cursor
 *                     slot. (was A)
 * \param[in] ascii    ASCII character to draw. (was D)
 * \param[in] extrabm1 Extra bits ORed into the left glyph byte (cursor
 *                     underline pattern or 0). (was B, self-modifies $9B64)
 * \param[in] extrabm2 Extra bits placed in the right glyph byte (cursor
 *                     underline MSB or 0). (was C, self-modifies $9B61)
 *
 * Conv: Z80 self-modifies three operands ($9B61, $9B64, $9B89) and uses a
 *       jump-table cascade (SRL B; RR C repeated) for the pixel shift; C uses
 *       local variables and a single right-shift of a 16-bit composite word.
 *
 * Conv: Row counter banked to A' in Z80 (EX AF,AF'); C uses a plain local.
 */
static void plot_mini_font_char(
    chqstate_t *state, int x, char ascii, int extrabm1, int extrabm2)
{
  // clang-format off
  /** $DFF8: minifont */
  static const pixel_t minifont[31 * MINIFONT_HEIGHT] = {
    _XX_____,
    X__X____,
    X__X____,
    XXXX____,
    X__X____,
    X__X____,

    XXX_____,
    X__X____,
    XXX_____,
    X__X____,
    X__X____,
    XXX_____,

    _XX_____,
    X__X____,
    X_______,
    X_______,
    X__X____,
    _XX_____,

    XXX_____,
    X__X____,
    X__X____,
    X__X____,
    X__X____,
    XXX_____,

    XXXX____,
    X_______,
    XXX_____,
    X_______,
    X_______,
    XXXX____,

    XXXX____,
    X_______,
    XXX_____,
    X_______,
    X_______,
    X_______,

    _XX_____,
    X__X____,
    X_______,
    X_XX____,
    X__X____,
    _XXX____,

    X__X____,
    X__X____,
    XXXX____,
    X__X____,
    X__X____,
    X__X____,

    _XXX____,
    __X_____,
    __X_____,
    __X_____,
    __X_____,
    _XXX____,

    ___X____,
    ___X____,
    ___X____,
    ___X____,
    X__X____,
    _XX_____,

    X__X____,
    X__X____,
    X_X_____,
    XXX_____,
    X__X____,
    X__X____,

    X_______,
    X_______,
    X_______,
    X_______,
    X_______,
    XXXX____,

    X__X____,
    XXXX____,
    X__X____,
    X__X____,
    X__X____,
    X__X____,

    X__X____,
    XX_X____,
    XX_X____,
    X_XX____,
    X_XX____,
    X__X____,

    _XX_____,
    X__X____,
    X__X____,
    X__X____,
    X__X____,
    _XX_____,

    XXX_____,
    X__X____,
    X__X____,
    XXX_____,
    X_______,
    X_______,

    _XX_____,
    X__X____,
    X__X____,
    XX_X____,
    X_XX____,
    _XX_____,

    XXX_____,
    X__X____,
    X__X____,
    XXX_____,
    X__X____,
    X__X____,

    _XX_____,
    X_______,
    _XX_____,
    ___X____,
    X__X____,
    _XX_____,

    _XXX____,
    __X_____,
    __X_____,
    __X_____,
    __X_____,
    __X_____,

    X__X____,
    X__X____,
    X__X____,
    X__X____,
    X__X____,
    _XX_____,

    X__X____,
    X__X____,
    X__X____,
    X__X____,
    _XX_____,
    _XX_____,

    X__X____,
    X__X____,
    X__X____,
    XXXX____,
    XXXX____,
    X__X____,

    X__X____,
    X__X____,
    _XX_____,
    _XX_____,
    X__X____,
    X__X____,

    _X_X____,
    _X_X____,
    _X_X____,
    __X_____,
    __X_____,
    __X_____,

    XXXX____,
    ___X____,
    __X_____,
    _X______,
    X_______,
    XXXX____,

    ________,
    ________,
    ________,
    ________,
    _XX_____,
    _XX_____,

    ________,
    ________,
    ________,
    __X_____,
    __X_____,
    _X______,

    __X_____,
    __X_____,
    __X_____,
    __X_____,
    ________,
    __X_____,

    ________,
    ________,
    ________,
    ________,
    ________,
    ________,

    __X_____,
    __X_____,
    _X______,
    ________,
    ________,
    ________
  };
  // clang-format on

  int       carry;     /* carry from SRL/RR shift operations (carry) */
  int       extra2;    /* extra bits for right (low) glyph byte; self-modifies $9B61 (was C) */
  int       extra1;    /* extra bits ORed into left (high) glyph byte; self-modifies $9B64 (was B) */
  int       mask;      /* left-column pixel mask preserving adjacent bits; self-modifies $9B89 (was A) */
  int       rotate;    /* right-shift count for pixel column alignment; self-modifies $9B67 (was A) */
  int       A;         /* scaled x position, reduced to find column and shift (was A) */
  int       ascii2;    /* copy of ascii used for character classification (was A) */
  int       row;       /* row countdown, MFHEIGHT down to 1 (was A, banked to A') */
  int       gid;       /* glyph ID for punctuation lookup (was C) */
  int       sgid;      /* ASCII value of the glyph, for font table indexing (was A) */
  u16       screen;    /* ZX Spectrum screen address: D=high byte, E=column offset (was DE) */
  const u8 *fontdata;  /* pointer to current glyph row in minifont[] (was DE after EX DE,HL) */
  u16       HL_screen; /* working screen address advanced one scanline per row (was HL) */
  u8        bm2;       /* right (low) bitmap byte after shift (was C) */
  u8        bm1;       /* left (high) bitmap byte: font byte OR'd with extra1, then shifted (was B) */
  unsigned  bm;        /* combined 16-bit bitmap word before split into bm1/bm2 (Conv: no Z80 reg) */
  u8       *screen2;   /* pointer into ZX Spectrum pixel buffer derived from HL_screen (Conv: no Z80 reg) */

  carry = 0;

#define MFWIDTH  (5)
#define MFHEIGHT (6)

  extra1 = extrabm1; // ORed with hi font bytes
  extra2 = extrabm2; // lo font bytes
  if (x == 0xFF)
  {
    screen = 0xBF; // low byte of screen addr
    A      = MFWIDTH;
  }
  else
  {
    A      = x * MFWIDTH + 2;
    screen = 0xC0; // low byte of screen addr
  }
  /* A is a pixel x offset within the row: the character index times the
   * 5-pixel minifont cell, plus a 2-pixel left margin ($9B08-$9B0C). The $FF
   * case skips that and starts at column $BF with a fixed 5. */

  // find rotate/shift by reducing scaled-x (A) until it's less than 8 bits
  do
  {
    screen++; /* was E++ */
    carry  = 8 > A;
    A     -= 8;
  }
  while (!carry);
  A = -A;

  rotate = A;         // Conv: multiply by 4 removed
  mask   = 0xFF << A; // Conv: Loop replaced with shift

  // Turn ASCII into glyph IDs
  ascii2 = ascii; // remove ascii2 later
  screen |= 0x4500; // high byte of screen addr
  switch (ascii2)
  {
  case '.':  gid = 26; break;
  case ',':  gid = 27; break;
  case '!':  gid = 28; break;
  case ' ':  gid = 29; break;
  case '\'': gid = 30; break;
  default:
    if (ascii2 >= ';') { sgid = ascii2; goto pmf_have_ascii; }
    assert(0);
    gid = 30 + ascii2 - '/'; // not convinced this is ever used in the game
    break;
  }

  sgid = gid + 'A'; // Turn the glyph ID in C into ASCII in A

pmf_have_ascii:
  fontdata  = &minifont[(sgid - 'A') * MFHEIGHT];
  HL_screen = screen; /* was EX */
  row       = MFHEIGHT;
  do
  {
    bm2 = extra2;
    bm1 = *fontdata | extra1; // first pixel written

    if (0)
    {
      switch (rotate)
      {
      default: assert(0);
      case 0: SRL(bm1); RR(bm2);
      case 1: SRL(bm1); RR(bm2);
      case 2: SRL(bm1); RR(bm2);
      case 3: SRL(bm1); RR(bm2);
      case 4: SRL(bm1); RR(bm2);
      case 5: SRL(bm1); RR(bm2);
      case 6: SRL(bm1); RR(bm2);
      case 7: SRL(bm1); RR(bm2);
      case 8: break;
      }
    }
    else
    {
      // Conv: "modern" version
      bm    = (bm1 << 8) | bm2;
      bm  >>= (8 - rotate);
      bm1   = bm >> 8;
      bm2   = bm & 0xff;
    }

    screen2    = ADDRTOSCREEN(HL_screen); // Conv: Z80 address to host pointer
    screen2[0] = (mask & screen2[0]) | bm1;
    screen2[1] = bm2;
    fontdata++;
    HL_screen = next_screen_row(HL_screen);
  }
  while (--row > 0);

  update_screen(state, screen, 16, MFHEIGHT); /* Conv: added */
}

/**
 * $9BA7: Zero the six-scanline message-line area on the bitmap
 *
 * Wipes six consecutive scanlines starting at screen address $45C1 (pixel row 8
 * within character row 8, column 33 = approximately the chatter area). Each
 * scanline is zeroed by the rolling LDIR technique: LD (HL),B clears the first
 * byte, then LDIR from HL to HL+1 propagates the zero across the next 29 bytes
 * (30 bytes total per row). After each row HL is restored from the stack and
 * advanced to the next scanline via INC H with the standard ZX Spectrum
 * character-row wrap.
 *
 * The row counter starts in A and is banked to A' during each loop body so that
 * B can hold the zero fill value.
 *
 * Conv: the Z80's LD (HL),B + LDIR pair zeros 30 bytes, HL through HL+29; the C
 *       memset does the same in one call. HL itself ($45C1) must be included:
 *       it holds the left byte of the message line's first character (column 0
 *       plots to $45C1/$45C2), so skipping it leaves a sliver of the last
 *       message on screen until something else plots over that byte.
 */
static void clear_message_line(chqstate_t *state)
{
  u16 HL_screen; /* screen address of first byte in the current scanline (was HL) */
  int A_rows;    /* scanline counter, 6 down to 1; banked to A' during loop body (was A) */

  HL_screen = 0x45C1;
  A_rows    = MFHEIGHT;
  do
  {
    memset(ADDRTOSCREEN(HL_screen), ________, 30); /* Conv: replaces LD (HL),B + LDIR */
    HL_screen = next_screen_row(HL_screen);
  }
  while (--A_rows);

  update_screen(state, 0x45C1, 30 * 8, MFHEIGHT); /* Conv: added */
}

/**
 * $9BCF: Handle time running out, countdown and continue
 *
 * Drives the time-up state machine, called once per frame from the main loop: -
 * INIT (0): decrements time every 15 frames (1 second); when 15s remain Nancy
 * warns that time is running out; when time hits 0 suppresses player input and
 * moves to CHECK_TIME_UP. - CHECK_TIME_UP (1): waits until the hero car stops,
 * then moves to CHECK_CREDITS. - CHECK_CREDITS (2): if credits remain, consumes
 * one, shows the 10-second continue countdown and moves to CHECK_RESTART. -
 * CHECK_RESTART (3): ticks the countdown with a BIP/BOW effect every half
 * second; FIRE resets the mission and restarts; expiry triggers quit. - WAITING
 * (4): quitting is in progress; do nothing.
 *
 * Conv: Z80 implements the FSM via self-modifying JP; C uses a switch dispatch.
 *
 * Conv: BCD time decrement uses DAA_sub with the Z80 half-borrow (H flag).
 */
static void check_time_up(chqstate_t *state)
{
  // clang-format off
  /** $8D07: time_up_message */
  static const u8 time_up_message[20] = {
    0x01, 0x19, 0x03,
    attribute_BLACK_OVER_BLACK,
    CHQBACKBUF(0xF02C),
    ZXATTRS(0x594C),
    'T', 'I', 'M', 'E', ' ', 'U', 'P' | EOS,
    3, 0
  };
  // clang-format on

  const u8 *ptime_bcd;            /* pointer to BCD time counter in session state (was HL) */
  int       time_bcd;             /* updated BCD time value after DAA_sub decrement (was A) */
  int       time_up_state;        /* FSM state at entry, used as switch index (was A) */
  int       half_borrow;          /* H flag: low BCD nibble was 0 before decrement (was H flag) */
  int       remaining_seconds_x2; /* doubled countdown: 21 (= 10 seconds × 2 + 1) down to 0 (was L) */
  int       remaining_subseconds; /* sub-second frame counter, 6 down to 1 (was H) */
  int       effect;               /* SFX index: EFFECT_BIP or EFFECT_BOW for the tick-tock sound (was B) */
  int       seconds;              /* countdown in whole seconds, derived by halving remaining_seconds_x2 (was A) */
  u8       *time_digits;          /* pointer to the two-digit time field in continue_messages (was DE) */
  int       hidigit;              /* ASCII high digit of the countdown display: '1' or space (was A) */
  int       lodigit;              /* low digit of the countdown as integer, converted to ASCII on write (was L) */

  if (state->perp_caught_phase > PERPCAUGHTPHASE_NONE ||
      state->transition_control == TRANSITIONCONTROL_FADE)
    return;

  ptime_bcd     = &state->session.time_bcd;
  time_up_state = state->time_up_state;
  switch (time_up_state)
  {
  case TIMEUPSTATE_INIT:          break;
  case TIMEUPSTATE_CHECK_TIME_UP: goto check_time_up;
  case TIMEUPSTATE_CHECK_CREDITS: goto check_credits;
  case TIMEUPSTATE_CHECK_RESTART: goto check_restart;
  case TIMEUPSTATE_WAITING:       return;
  default: assert(0);
  }

  // Otherwise it's state 0

  if (*ptime_bcd == 0)
  {
    // Ran out of time
    state->time_up_state = TIMEUPSTATE_CHECK_TIME_UP;
    // Stop acceleration/brake/turbo/pause
    state->session.user_input_mask = USERINPUTFLAG_RIGHT |
                                     USERINPUTFLAG_LEFT |
                                     USERINPUTFLAG_FIRE |
                                     USERINPUTFLAG_QUIT;
    return;
  }

update_remaining_time:
  if (--state->session.subsecond_ticks > 0)
    return;

  state->session.subsecond_ticks = SUBSECOND_TICKS_PER_SECOND;
  half_borrow = (state->session.time_bcd & 0x0F) == 0;
  state->session.time_bcd = time_bcd = DAA_sub(state->session.time_bcd - 1, half_borrow, NULL);

  // When 15s remain Nancy warns that time is running out.
  if (time_bcd == LOW_TIME_WARNING_BCD)
    // Note: This passes time_bcd as the priority which is 21.
    start_chatter(state, time_bcd,
                  chatterblk_nancy_time_running_out); /* tail call */
  return;

check_time_up:
  if (*ptime_bcd != 0)
  {
    state->time_up_state           = TIMEUPSTATE_INIT;
    state->session.user_input_mask = USERINPUTFLAGMASK_ALLOW_ALL;
    goto update_remaining_time;
  }

  setup_overlay_messages(state, &time_up_message[0]);
  if (state->speed > 0)
    return;

  state->time_up_state = TIMEUPSTATE_CHECK_CREDITS;
  play_speech_hook(state, SAMPLE_TIME_UP);

check_credits:
  if (state->transition_control > TRANSITIONCONTROL_STOP)
    return;

  if (state->credits == 0)
  {
    check_user_input_quit_key(state); /* tail call */
  }
  else
  {
    // Display the pre-decrement count: Z80 loads A before DEC (HL) ($9C39/$9C3E)
    state->continue_messages[CONTINUE_MESSAGES_CREDIT_N] = (state->credits + '0') | EOS;
    state->credits--;
    state->time_up_state = TIMEUPSTATE_CHECK_RESTART;
    state->tick.remaining_seconds_x2 = 21; // a 10 second countdown, doubled, plus 1
    state->tick.remaining_subseconds = 1;  // force an initial decrement
  }
  return;

check_restart:
  if (state->user_input & USERINPUTFLAG_FIRE)
  {
    // Reset mission
    state->time_up_state           = TIMEUPSTATE_INIT;
    state->smash_level             = 0;
    state->smash_counter           = 0;
    state->session.user_input_mask = USERINPUTFLAGMASK_ALLOW_ALL;
    state->gear_lockout            = 3;
    state->transition_control      = TRANSITIONCONTROL_FILL_ATTRIBUTES;
    state->session.turbos          = RESTART_BOOSTS;
    state->session.time_bcd        = RESTART_TIME_BCD;
    state->retry_count++;

    play_start_noise(state);
    return;
  }

  setup_overlay_messages(state, &state->continue_messages[0]);

  // Conv: Original loads these two vars at once.
  remaining_seconds_x2 = state->tick.remaining_seconds_x2;
  remaining_subseconds = state->tick.remaining_subseconds;
  if (--remaining_subseconds == 0)
  {
    remaining_subseconds = 6; // game timing dependent
    --remaining_seconds_x2;

    // Play a "bip" or a "bow" sound effect every half second (this is why we double the countdown)
    effect = (remaining_seconds_x2 & 1) ? EFFECT_BOW : EFFECT_BIP; // odd = bow ($9C92 JR NC keeps bip)
    start_sfx(state, effect, 1); /* priority 1 => high */

    if (remaining_seconds_x2 == 0)
    {
      state->quit_state    = QUITSTATE_START;
      state->time_up_state = TIMEUPSTATE_WAITING;
    }
  }

  state->tick.remaining_seconds_x2 = remaining_seconds_x2;
  state->tick.remaining_subseconds = remaining_subseconds;

  seconds = remaining_seconds_x2 >> 1;

  time_digits = &state->continue_messages[CONTINUE_MESSAGES_TIME_NN]; // Load address of nn in "TIME nn"
  if (seconds == 10)
  {
    hidigit = '1'; // ASCII
    lodigit = 0;   // integer
  }
  else
  {
    lodigit = seconds; // integer
    hidigit = ' ';     // ASCII
  }

  time_digits[0] = hidigit; // write first digit (must be ASCII)
  time_digits[1] = (lodigit + '0') | EOS;
}

/**
 * $9C79: Trigger the "START" voice sample
 *
 * Tail-calls play_speech_hook with SAMPLE_START (index 5). In the Z80 this is a
 * JP rather than CALL/RET; in C it is a regular call with the same effect.
 * Called from check_time_up when the countdown reaches zero and the
 * continue-mission sequence begins.
 *
 * Conv: Z80 JP $83C7 is a tail call; C uses a normal call.
 */
void play_start_noise(chqstate_t *state)
{
  play_speech_hook(state, SAMPLE_START);
}

/**
 * $9CC2: Award a speed-proportional score increment
 *
 * Derives a small BCD bonus from the current speed and adds it to the running
 * score via increment_score. The derivation is unusual: the low byte of speed
 * is rotated using the carry from the high byte (RR H; RL A), then divided by
 * four (SRL×2), then BCD-corrected and any remaining carry is folded in. The
 * result is treated as the low BCD digit pair of the increment; the high pairs
 * are zero.
 *
 * Conv: Z80 comment in skool notes "This code makes little sense" — the
 *       rotation direction and carry handling appear to be a coding quirk
 *       rather than an intentional algorithm.
 */
static void speed_score(chqstate_t *state)
{
  int carry; /* carry from RR/RL shift operations (carry) */
  u16 speed; /* current speed value (was HL) */
  u8  A;     /* speed low byte, shifted and BCD-corrected for score increment (was A) */
  u8  H;     /* speed high byte, bottom bit merged into A via RR then RL (was H) */

  carry = 0;

  // The original code makes little sense...

  speed = state->speed;
  A     = speed & 0xFF;
  H     = speed >> 8;
  RR(H);
  RL(A);
  SRL(A);
  SRL(A);
  // E = A;
  A += carry;
  DAA_add(A, &carry);
  increment_score(state, A, 0, 0); /* tail call */
}

/**
 * $9CD6: Format a BCD bonus value as a decimal string and add it to the score
 *
 * Formats the six packed-BCD digits of ([D_hi], [E_md], [A_lo]) as a
 * right-aligned decimal string in state->bonus_string, suppressing leading and
 * trailing zeros. A non-zero-to-zero digit transition terminates the chain
 * early (see bonus_digit), so bonus values with an internal zero (e.g. 50500)
 * are not rendered correctly — this is a Z80 original bug. Sets
 * score_digits_start to point to the first significant digit, sets
 * trigger_bonus_flag, then falls through to increment_score to add the bonus to
 * the running score.
 *
 * The Z80 fills the string right-to-left starting from one byte past the end of
 * the six-byte buffer ($9D57). C models this with a double pointer (pHLoutput).
 *
 * \param[in] A_lo Low two BCD digits of the bonus. (was A)
 * \param[in] D_hi High two BCD digits of the bonus. (was D)
 * \param[in] E_md Middle two BCD digits of the bonus. (was E)
 */
static void add_bonus(chqstate_t *state, int A_lo, int D_hi, int E_md)
{
  char *HL_output;  /* pointer walking bonus_string right-to-left (was HL) */
  int   C_zeroflag; /* $FF until first non-zero digit is seen, then 0 (was C) */

  HL_output  = &state->bonus_string[6]; /* one past the 6-byte buffer, like Z80's $9D57 */
  C_zeroflag = 0xFF;
  (void) bonus_digit(A_lo >> 0, &C_zeroflag, &HL_output);
  *HL_output |= EOS; /* Conv: SET 7,(HL) — top-bit-terminate the lowest digit */

  /* Conv: Z80 alternates CALL $9CF8 (bonus_high_nibble: RRA×4 then fall into
   * $9CFC) and CALL $9CFC (bonus_digit) for each byte.  C passes (value >> 4)
   * directly and uses short-circuit && so a -1 return terminates the chain,
   * mirroring the Z80's POP AF early-exit. */
  (void)(bonus_digit(A_lo >> 4, &C_zeroflag, &HL_output) >= 0 &&
         bonus_digit(E_md >> 0, &C_zeroflag, &HL_output) >= 0 &&
         bonus_digit(E_md >> 4, &C_zeroflag, &HL_output) >= 0 &&
         bonus_digit(D_hi >> 0, &C_zeroflag, &HL_output) >= 0 &&
         bonus_digit(D_hi >> 4, &C_zeroflag, &HL_output) >= 0);

  state->score_digits_start = (const u8 *)HL_output;
  state->trigger_bonus_flag = 1;
  increment_score(state, A_lo, D_hi, E_md); /* Conv: Z80 falls through to $9D17 */
}

/**
 * $9CFC: Write one BCD nibble into the bonus string
 *
 * Masks the low nibble of [A_digit] and writes the corresponding decimal
 * character into the bonus string at (*[pHLoutput] - 1), filling right-to-left
 * (least-significant digit first). Tracks whether any non-zero digit has been
 * seen via *[pCzeroflag] ($FF = all-zero so far, 0 = at least one non-zero
 * seen).
 *
 * The entry point at $9CF8 (bonus_high_nibble) RRA×4-shifts the high nibble
 * into the low nibble before reaching this code; in C, callers pass (value >>
 * 4) directly so bonus_digit is always entered at $9CFC.
 *
 * Returns -1 on a non-zero-to-zero digit transition (suppressing trailing
 * zeros). The Z80 models this with POP AF to discard the return address and
 * jump to bonus_exit; C callers use short-circuit && to achieve the same
 * early-exit behaviour.
 *
 * \param[in]     A_digit    BCD digit to write; only the low nibble is used.
 *                           (was A)
 * \param[in,out] pCzeroflag Flag: $FF while all digits so far are zero, 0 once
 *                           a non-zero digit is seen. (was C)
 * \param[in,out] pHLoutput  Address of the output pointer; decremented before
 *                           each write. (was HL)
 * \return                   0 on success; -1 on non-zero-to-zero transition
 *                           (stop writing).
 */
static int bonus_digit(int A_digit, int *pCzeroflag, char **pHLoutput)
{
  A_digit &= 0x0F;

  if (A_digit == 0)
  {
    if (*pCzeroflag != 0)
      goto bd_store;

    /* Conv: Z80 uses POP AF to discard the return address and jump to
     * bonus_exit, causing the caller's call chain to terminate early.
     * C models this as return -1; callers use short-circuit &&. */
    return -1;
  }

  *pCzeroflag = 0;
bd_store:
  (*pHLoutput)--;
  **pHLoutput = A_digit + '0';
  return 0;
}

/**
 * $9D17: Increment the score by a three-byte BCD value
 *
 * Adds ([D_hi], [E_md], [A_lo]) to the four-byte packed-BCD score in
 * state->score_bcd[0..3], propagating carry through all four bytes. Each byte
 * holds two decimal digits. The fourth byte absorbs any carry out of the high
 * byte so the score never wraps silently.
 *
 * \param[in] A_lo Low two BCD digits of the increment. (was A)
 * \param[in] D_hi High two BCD digits of the increment. (was D)
 * \param[in] E_md Middle two BCD digits of the increment. (was E)
 */
void increment_score(chqstate_t *state, int A_lo, int D_hi, int E_md)
{
  int  carry;        /* carry flag propagated between BCD additions (was carry flag) */
  u8  *HL_score_bcd; /* pointer walking state->score_bcd (was HL) */

  carry         = 0;
  HL_score_bcd  = &state->score_bcd[0];
  *HL_score_bcd = DAA_add(A_lo + *HL_score_bcd,         &carry); HL_score_bcd++;
  *HL_score_bcd = DAA_add(E_md + *HL_score_bcd + carry, &carry); HL_score_bcd++;
  *HL_score_bcd = DAA_add(D_hi + *HL_score_bcd + carry, &carry); HL_score_bcd++;
  *HL_score_bcd = DAA_add(*HL_score_bcd + carry, NULL);
}

/**
 * $9D2E: Calculate and apply the overtake bonus
 *
 * Called once per frame from the main loop. Runs overtake_bonus_counter
 * iterations (one per pending overtake), each time advancing the BCD
 * accumulator overtake_bonus_bcd by 2 (clamped to $80) and calling add_bonus
 * with that value as the middle-digit pair (E_md), so the bonus applied each
 * iteration is accumulator × 100 (e.g. $02 → 200, $04 → 400). After all
 * iterations the counter is cleared.
 *
 * Conv: The Z80 uses EXX before calling add_bonus ($9CD6) to bank B and HL into
 *       shadow registers, protecting them from clobbering during the call, and
 *       a second EXX on return to restore them. C has no register pressure so
 *       the banking is omitted — B_iterations and HL_bcd are plain locals that
 *       survive the call naturally.
 */
static void calc_overtake_bonus(chqstate_t *state)
{
  int A_counter;    /* BCD accumulator: current overtake bonus value (was A) */
  int B_iterations; /* loop count: number of pending overtakes (was B) */
  u8 *HL_bcd;       /* pointer to state->overtake_bonus_bcd (was HL) */

  A_counter = state->overtake_bonus_counter;
  if (A_counter == 0)
    return;

  B_iterations = A_counter;
  HL_bcd       = &state->overtake_bonus_bcd;
  do
  {
    A_counter = DAA_add(*HL_bcd + 2, NULL);
    if (A_counter >= 0x80) A_counter = 0x80;
    *HL_bcd = A_counter;
    add_bonus(state, 0, 0, A_counter); /* bonus = A_counter * 100 */
  }
  while (--B_iterations > 0);

  state->overtake_bonus_counter = 0;
}

/**
 * $9D62: Refresh the scoreboard HUD for the current frame
 *
 * Covers five sections in sequence:
 *
 * 1. Stage display ($9D62): on the first call after a stage change
 * (displayed_stage == 0), formats the current stage number into the "STAGE N"
 * string, marks it displayed, and draws it to screen $4486.
 *
 * 2. Bonus trigger ($9D7C us_bonus_start): if trigger_bonus_flag is set, clears
 * the 5×7-pixel bonus area at screen $4168 and redraws it from
 * score_digits_start (the start of the significant digits in
 * bonus_string, set by add_bonus via the SM field at $9D9C). Resets
 * bonus_counter to 8 to start the flash sequence.
 *
 * 3. Bonus flash ($9DAC us_bonus_set_counter): decrements bonus_counter each
 * frame while it is non-zero. Uses SRL to derive a colour: zero → black, odd →
 * bright red, even → bright yellow. Writes the colour to the five attribute
 * cells at $5868 covering the bonus digit area.
 *
 * 4. Gear display ($9DC3 us_gear): redraws the "HI"/"LO" gear string at screen
 * $448E only when gear differs from session.displayed_gear.
 *
 * 5. Lights ($9DDC us_lights): when a perp is sighted and frame_toggle is set,
 * toggles the BRIGHT bit on the two marquee light attribute blocks. Falls
 * through to plot_turbos_and_digits.
 *
 * Conv: The Z80 instruction at $9D9B is self-modified by add_bonus ($9D0E LD
 *       ($9D9C),HL) to point HL at the first significant digit of bonus_string.
 *       C models this via state->score_digits_start.
 *
 * Conv: The five-byte clear loop ($9D8D) and the five-cell attribute write
 *       ($9DBF) are replaced by memset.
 *
 * Conv: INC H to advance one ZX scanline is modelled as += 256 in the pixel
 *       array.
 *
 * Conv: draw_string_screen passes 0/dummy attrs because style=0 ignores them.
 */
static void update_scoreboard(chqstate_t *state)
{
  /* $9D57: "HI"/"LO" gear strings */
  static const u8 gear_hi[] = { 'H', 'I' | EOS };
  static const u8 gear_lo[] = { 'L', 'O' | EOS };

  int  A_stagechar;  /* stage digit as EOS-terminated ASCII character (was A) */
  int  A_bonus_flag; /* trigger_bonus_flag snapshot (was A) */
  u8  *HL_screen;    /* pixel pointer walking the bonus clear area (was HL) */
  int  B_iterations; /* scanline loop counter for the bonus clear (was B) */
  int  A_counter;    /* bonus counter; shared between trigger and countdown paths (was A) */
  int  carry;        /* bit 0 of A_counter before SRL; selects red vs yellow (was carry) */
  int  C_attrval;    /* bonus flash attribute colour written to five cells (was C) */
  int  A_gear;       /* current gear value (was A) */

  /* $9D62 — stage display: draw stage text once per stage */
  if (state->displayed_stage == 0)
  {
    A_stagechar            = ('0' + state->wanted_stage_number) | EOS;
    state->stage_n[6]      = A_stagechar;
    state->displayed_stage = A_stagechar;
    draw_string_screen(state,
                       0,
                       ADDRTOATTRS(SCREEN_ATTRIBUTES_START_ADDRESS), /* Conv: dummy */
                       ADDRTOSCREEN(0x4486),
                       &state->stage_n[0]);
  }

  /* $9D7C us_bonus_start — draw new bonus value if flagged */
  A_bonus_flag = state->trigger_bonus_flag;
  if (A_bonus_flag != 0)
  {
    state->trigger_bonus_flag = 0;
    /* $9D86 — clear 5×7 pixel area at screen $4168 */
    HL_screen    = ADDRTOSCREEN(0x4168);
    B_iterations = 7;
    do
    {
      memset(HL_screen, ________, 5);
      HL_screen += 256; /* Conv: INC H = one ZX scanline = +256 in pixel array */
    }
    while (--B_iterations);
    /* $9D9B — draw bonus digits; HL is self-modified by add_bonus ($9D0E) */
    draw_string_screen(state,
                       0,
                       ADDRTOATTRS(SCREEN_ATTRIBUTES_START_ADDRESS), /* Conv: dummy */
                       ADDRTOSCREEN(0x4168),
                       state->score_digits_start);
    A_counter = 8;
  }
  else
  {
    /* $9DA5 us_bonus_countdown — decrement bonus flash counter */
    A_counter = state->bonus_counter;
    if (A_counter == 0)
      goto us_gear;
    A_counter--;
  }

  /* $9DAC us_bonus_set_counter */
  state->bonus_counter = A_counter;
  /* zero = no colour, odd = red, even = yellow */
  carry       = A_counter & 1;
  A_counter >>= 1;
  C_attrval   = A_counter;
  if (C_attrval != 0)
    C_attrval = carry ? attribute_BRIGHT_RED_OVER_BLACK : attribute_BRIGHT_YELLOW_OVER_BLACK;
  /* $9DBA — write colour to 5 attribute cells at $5868 */
  memset(ADDRTOATTRS(0x5868), C_attrval, 5);
  update_attrs(state, 0x5868, 5 * 8, 8); /* Conv: added */

us_gear:
  /* $9DC3 — gear display: redraw only on change */
  A_gear = state->gear;
  if (A_gear != state->session.displayed_gear)
  {
    state->session.displayed_gear = (u8)A_gear;
    /* Conv: Z80 AND A / JR Z selects LO string when A=0; collapsed to ternary */
    draw_string_screen(state,
                       0,
                       ADDRTOATTRS(SCREEN_ATTRIBUTES_START_ADDRESS), /* Conv: dummy */
                       ADDRTOSCREEN(0x448E),
                       (A_gear == 0) ? gear_lo : gear_hi);
  }

  /* $9DDC us_lights — toggle marquee lights while perp is sighted */
  if (state->sighted_flag & state->frame_toggle)
  {
    toggle_light_brightness(state, ADDRTOATTRS(MARQUEELIGHT_LEFT_ATTR_ADDR));
    toggle_light_brightness(state, ADDRTOATTRS(MARQUEELIGHT_RIGHT_ATTR_ADDR));
  }

  plot_turbos_and_digits(state);
}

/**
 * $9DF4: XOR the BRIGHT bit across the marquee light attribute block
 *
 * Toggles the BRIGHT attribute ($40) across a MARQUEELIGHT_HEIGHT ×
 * MARQUEELIGHT_WIDTH (4 × 5) block of screen attribute bytes starting at
 * [attrs]. Each row is processed by XORing five consecutive bytes, then
 * advancing to the next attribute row (+ SCREEN_ATTRIBUTES_ROWBYTES).
 *
 * Conv: The Z80 uses INC L to step within the attribute page, relying on L
 *       wrapping within a 256-byte page boundary. C uses a plain pointer which
 *       stays in-bounds for the same reason (the block fits within one page).
 *
 * \param[in,out] attrs Pointer to the first attribute byte of the light block.
 *                      (was HL)
 */
static void toggle_light_brightness(chqstate_t *state, u8 *attrs)
{
  int       B_rows;      /* row counter, MARQUEELIGHT_HEIGHT down to 1 (was B) */
  int       C_attr;      /* attribute XOR mask, $40 = BRIGHT (was C) */
  const u8 *start_attrs; /* first attribute byte, saved for the dirty-box call (Conv: added) */

  start_attrs = attrs;
  B_rows      = MARQUEELIGHT_HEIGHT;
  C_attr      = ATTR_BRIGHT;
  do
  {
    *attrs++ ^= C_attr;
    *attrs++ ^= C_attr;
    *attrs++ ^= C_attr;
    *attrs++ ^= C_attr;
    *attrs   ^= C_attr; /* fifth byte (INC L not applied after last) */
    attrs    += SCREEN_ATTRIBUTES_ROWBYTES - (MARQUEELIGHT_WIDTH - 1);
  }
  while (--B_rows > 0);

  update_attrs(state, ATTRSTOADDR(start_attrs), MARQUEELIGHT_WIDTH * 8, MARQUEELIGHT_HEIGHT * 8); /* Conv: added */
}

/**
 * $9E11: Plot turbo boost sprites and all HUD digit displays
 *
 * Covers three sections:
 *
 * 1. Turbo sprites ($9E11): draws one 2-wide × 14-high back-buffer sprite for
 * each remaining turbo boost at successive column offsets. The last turbo uses
 * the current spin-animation frame; all others use frame 0 (the resting
 * position).
 *
 * 2. Speed digits ($9E7B): scales the internal speed (0–511) by 82%, then
 * extracts 10,000s, 1,000s and 100s digits and plots them with ledfont_plot.
 *
 * 3. Time/distance/score digits ($9EC7–$9F12): delegates to ptad_led_digits for
 * each of the three remaining HUD digit groups.
 *
 * Conv: Z80 uses SP as a fast bitmap source pointer (LD SP,HL; POP DE); C uses
 *       a typed u16* (SP_bitmap) with explicit *SP_bitmap++ reads.
 *
 * Conv: Z80 self-modifies $9E45 to store the animation frame address and $9E79
 *       to restore SP; C uses local variables SM_9e45 and restores nothing.
 *
 * Conv: EXX banks main DE/HL/BC into shadow registers before the speed
 *       multiply; C uses distinct DEdash/HLdash/BCdash names.
 */
static void plot_turbos_and_digits(chqstate_t *state)
{
  // clang-format off
  /** $76F0: bitmap_turbospin */
  static const pixel_t bitmap_turbospin[TURBOFRAMELENGTH * TURBOFRAMES] = {
    ________, ________, ___XXXXX, ________,
    ________, _XXXXXXX, ____XXXX, XXX_____,
    ________, _XXXXXXX, _____XXX, XXXX____,
    ________, ________, ______XX, __XXX___,
    ________, _XXX____, _______X, _X_XXX__,
    ________, _XXX_XX_, _______X, _X__XX__,
    X_______, __XX___X, _______X, X___XX__,
    X_______, __XX___X, _______X, X___XX__,
    X_______, __XX__X_, ________, _XX_XXX_,
    X_______, __XXX_X_, ________, ____XXX_,
    XX______, ___XXX__, ________, ________,
    XXX_____, ____XXXX, ________, XXXXXXX_,
    XXXX____, _____XXX, ________, XXXXXXX_,
    XXXXX___, ________, ________, ________,

    ________, ________, ___XXXXX, ________,
    ________, _XXXXXXX, ____XXXX, XXX_____,
    ________, _XXXXXXX, _____XXX, XXXX____,
    ________, ________, ______XX, __XXX___,
    ________, _XXX__X_, _______X, ___XXX__,
    ________, _XXX___X, _______X, __X_XX__,
    X_______, __XX___X, _______X, XX__XX__,
    X_______, __XX__XX, _______X, X___XX__,
    X_______, __XX_X__, ________, X___XXX_,
    X_______, __XXX___, ________, _X__XXX_,
    XX______, ___XXX__, ________, ________,
    XXX_____, ____XXXX, ________, XXXXXXX_,
    XXXX____, _____XXX, ________, XXXXXXX_,
    XXXXX___, ________, ________, ________,

    ________, ________, ___XXXXX, ________,
    ________, _XXXXXXX, ____XXXX, XXX_____,
    ________, _XXXXXXX, _____XXX, XXXX____,
    ________, ________, ______XX, __XXX___,
    ________, _XXX___X, _______X, ___XXX__,
    ________, _XXX____, _______X, X___XX__,
    X_______, __XX__XX, _______X, X_X_XX__,
    X_______, __XX_X_X, _______X, XX__XX__,
    X_______, __XX___X, ________, ____XXX_,
    X_______, __XXX___, ________, X___XXX_,
    XX______, ___XXX__, ________, ________,
    XXX_____, ____XXXX, ________, XXXXXXX_,
    XXXX____, _____XXX, ________, XXXXXXX_,
    XXXXX___, ________, ________, ________
  };
  // clang-format on

  int        carry;            /* carry from RL/SBC operations in the speed multiply (carry) */
  int        A_turbos;         /* number of turbo boost sprites remaining to draw (was A) */
  int        C_turbos;         /* turbo countdown; decremented to select frame (was C) */
  int        A_boost;          /* current boost time: non-zero means turbos are spinning (was A) */
  const u8  *HL_bitmap;        /* pointer to the turbo sprite frame to draw (was HL) */
  int        A_frame;          /* turbo spin animation frame index 0–2 (was A, SM $9E22) */
  const u16 *SM_9e45;          /* frame data pointer for the last turbo sprite (was SM $9E45) */
  int        A;                /* back-buffer column offset for each turbo position (was A) */
  const u16 *SP_bitmap;        /* pointer walking the turbo frame bitmap data (was SP) */
  u8        *HL_backbuf;       /* back-buffer pointer for sprite row writes (was HL) */
  int        B;                /* row counter for the sprite draw loop, TURBOHEIGHT down to 1 (was B) */
  int        DE_bitmap;        /* combined mask+bitmap word from the frame data (was DE) */
  int        E_mask;           /* pixel mask byte extracted from DE_bitmap (was E) */
  int        D_bitmap;         /* pixel bitmap byte extracted from DE_bitmap (was D) */
  u8        *DE_screen;        /* pointer to the speed digit area on screen (was DE) */
  int        DEdash_speed;     /* raw speed value, banked to shadow DE (was DE') */
  int        HLdash;           /* accumulated scaled speed value (was HL') */
  int        Bdash_iterations; /* bit count for the multiply loop, 7 iterations (was B') */
  u8         A_scale;          /* scale factor 82, RLA-shifted through for multiply (was A') */
  int        BCdash;           /* divisor for digit extraction: 10000, 1000, or 100 (was BC') */
  int        Ddash;            /* extracted 10,000s digit (was D') */
  int        Edash;            /* extracted 1,000s digit (was E') */
  u8        *DE_bcd;           /* pointer into distance_bcd for conversion output (was DE) */
  int        HL_distance;      /* distance to perp in integer units (was HL) */
  int        BC_divisor;       /* divisor for distance digit extraction: 1000, 100 or 10 (was BC) */

  carry = 0;

  A_turbos = state->session.turbos;
  if (A_turbos)
  {

    C_turbos  = A_turbos;
    A_boost   = state->boost;
    HL_bitmap = &bitmap_turbospin[0];
    if (A_boost == 0)
      goto ptad_turbo_setup;

    A_frame = state->turbo_spin_frame + 1;
    if (A_frame == 3)
      A_frame = 0;
    state->turbo_spin_frame = A_frame;
    if (A_frame == 0)
      goto ptad_turbo_setup;

    HL_bitmap += 56 * A_frame;

ptad_turbo_setup:
    SM_9e45 = (const u16 *) HL_bitmap; // local
    //SM_9e79 = SP; // save old SP

    A = 0xE1; // Low byte of back buffer draw address
    do
    {
      SP_bitmap = (const u16 *) &bitmap_turbospin[0];
      C_turbos--;
      if (C_turbos == 0)
        SP_bitmap = SM_9e45;
      C_turbos++;
      HL_backbuf = ADDRTOBACKBUF(0xFE00 | A);
      // EX AF,AF'
      B = TURBOHEIGHT;
      do
      {
        DE_bitmap   = *SP_bitmap++; // POP DE_bitmap
        E_mask      = DE_bitmap & 0xFF;
        D_bitmap    = DE_bitmap >> 8;
        *HL_backbuf = (*HL_backbuf & E_mask) | D_bitmap, HL_backbuf++;

        DE_bitmap   = *SP_bitmap++; // POP DE_bitmap
        E_mask      = DE_bitmap & 0xFF;
        D_bitmap    = DE_bitmap >> 8;
        *HL_backbuf = (*HL_backbuf & E_mask) | D_bitmap, HL_backbuf--;

        HL_backbuf = ADDRTOBACKBUF(prev_buf_row(BACKBUFTOADDR(HL_backbuf)));
      }
      while (--B > 0);
      // EX AF,AF'
      A += 2;
    }
    while (--C_turbos > 0);

    // LD SP was here
  }

  DE_screen = ADDRTOSCREEN(0x4132); // speed digits pos (144,9)
  // EXX
  DEdash_speed = state->speed;

  // Scale speed by 82%
  HLdash           = 0;
  Bdash_iterations = 7;
  A_scale          = 82; // speed scale
  do
  {
    RL(A_scale);
    if (carry)
      HLdash += DEdash_speed;
    HLdash <<= 1;
  }
  while (--Bdash_iterations > 0);

  /* Count 10,000s
   * Conv: $9E97 XOR A and $9E9E AND A exist to clear the carry flag, which
   * SBC HL,BC takes as a borrow input. Each loop below derives its borrow
   * from a direct comparison instead, so there is no carry to pre-clear.
   * $9EA8's XOR A does double duty and is still needed: it also zeroes the
   * 100s counter, which unlike the other two starts at 0 rather than -1.
   */
  BCdash = 10000;
  Ddash = Edash = -1; // Conv: original inited both at once
  do
  {
    Ddash++;
    carry = (BCdash > HLdash), HLdash -= BCdash;
  }
  while (!carry);
  HLdash += BCdash; // correct overshoot

  // Count 1,000s
  BCdash = 1000;
  do
  {
    Edash++;
    carry = (BCdash > HLdash), HLdash -= BCdash;
  }
  while (!carry);
  HLdash += BCdash; // correct overshoot

  // Count 100s
  A      = 0; // counter
  BCdash = 100;
  do
  {
    A++;
    carry = (BCdash > HLdash), HLdash -= BCdash;
  }
  while (!carry);
  A--; // correct for starting early

  // Plot speed digits
  DE_screen = ledfont_plot(state, Ddash, DE_screen); // draw 10,000s
  DE_screen = ledfont_plot(state, Edash, DE_screen); // draw  1,000s
  (void) ledfont_plot(state, A, DE_screen); // draw    100s

  /* Time
   * EXX
   */
  ptad_led_digits(state, 1, &state->session.time_bcd,
                  &state->session.time_digits[1],
                  ADDRTOSCREEN(0x412F)); // (120,9)

  // Distance (to perp)

  DE_bcd = &state->distance_bcd[1];
  // lane_or_perp_dist_hi is the high byte of the perp's distance
  HL_distance = (state->hazards[0].lane_or_perp_dist_hi << 8) |
                state->hazards[0].distance;
  assert(HL_distance >= 0 && HL_distance < 10000);

  // Count 1,000s (no loop required)
  BC_divisor = 1000;
  carry = (BC_divisor > HL_distance), HL_distance -= BC_divisor;
  A = 0x10; // BCD
  if (carry)
  {
    HL_distance += BC_divisor; // correct overshoot
    A = 0x00; // BCD
  }

  // Count 100s
  BC_divisor = 100;
  do
  {
    A++;
    carry = (BC_divisor > HL_distance), HL_distance -= BC_divisor;
  }
  while (!carry);
  HL_distance += BC_divisor; // correct overshoot
  A--;                       // correct for starting early
  DE_bcd[0] = A;

  // Count 10s
  BC_divisor = 10;
  // AND A
  A = 0xF0; // BCD
  do
  {
    A     += 0x10;
    carry = (BC_divisor > HL_distance), HL_distance -= BC_divisor;
  }
  while (!carry);
  HL_distance += BC_divisor; // correct overshoot

  A          |= HL_distance & 0xFF; // OR in remainder
  DE_bcd[-1]  = A;

  ptad_led_digits(state,
                  2,
                  &state->distance_bcd[1],
                  &state->session.distance_digits[3],
                  ADDRTOSCREEN(0x4191)); /* was FALLTHROUGH */

  // Score
  ptad_led_digits(state,
                  4,
                  &state->score_bcd[3],
                  &state->session.score_digits[7],
                  ADDRTOSCREEN(0x4126)); /* was FALLTHROUGH */
}

/**
 * $9F1E: Selectively redraw changed LED digit pairs
 *
 * Walks a packed-BCD buffer and a parallel "already-drawn" shadow buffer. For
 * each digit pair, unpacks the high nibble and low nibble separately; if either
 * digit differs from the shadow, updates the shadow and calls ledfont_plot to
 * redraw it. Unchanged [digits] advance the [screen] pointer without a redraw,
 * saving time.
 *
 * \param[in]     iterations Number of BCD byte pairs to process. (was B)
 * \param[in]     digits     Pointer to the end of the packed-BCD source buffer;
 *                           walked backwards one byte per pair. (was DE)
 * \param[in,out] stored     Pointer to the end of the shadow digit buffer;
 *                           updated in-place when a digit changes. (was HL)
 * \param[in,out] screen     Pointer to the screen column for the first digit;
 *                           advanced one column per plotted or skipped digit.
 *                           (was DE')
 */
void ptad_led_digits(chqstate_t *state,
                     int         iterations,
                     const u8   *digits,
                     u8         *stored,
                     u8         *screen)
{
  int A_digits; /* packed BCD digit pair read from the digits buffer (was A) */
  int C_digits; /* saved copy of A_digits for the low-nibble pass (was C) */

  do
  {
    A_digits = *digits;
    C_digits = A_digits; //tmp copy

    A_digits >>= 4;
    if (A_digits != *stored)
      goto ptad_led_plot_1st;

    screen++; // move screen pos

ptad_led_next_half:
    stored--;
    A_digits = C_digits & 0x0F;
    if (A_digits != *stored)
      goto ptad_led_plot_2nd;

    screen++; // move screen pos

ptad_led_next_whole:
    stored--;
    digits--;
  }
  while (--iterations > 0);
  return;

ptad_led_plot_1st:
  *stored = A_digits;
  screen  = ledfont_plot(state, A_digits, screen);
  goto ptad_led_next_half;

ptad_led_plot_2nd:
  *stored = A_digits;
  screen  = ledfont_plot(state, A_digits, screen);
  goto ptad_led_next_whole;
}

/**
 * $9F47: Plot one LED font digit to the screen
 *
 * Draws a single 8×15 LED font glyph at the given [screen] pointer. The glyph
 * is stored as 15 bytes: the first 7 occupy the top 7 scanlines of the first
 * character row, then the final 8 span the top 8 scanlines of the next
 * character row below. The Z80 uses LDI with INC D/DEC E to step one scanline
 * down while holding the column fixed; C models this with += 256 (one scanline)
 * and -= 256 + 32 (one scanline up and one column right) to advance to the
 * second character row.
 *
 * \param[in]     ord    Digit index 0–9. (was A)
 * \param[in,out] screen Pointer to the screen byte to draw the digit at.
 *                       (was DE')
 * \return               Pointer to the next digit column (orig_screen + 1).
 *
 * Conv: Z80 uses EXX to bank main registers around LDI; C uses plain locals.
 *
 * Conv: LDI (HL→DE, both increment, BC--) unrolled to indexed loops.
 */
static u8 *ledfont_plot(chqstate_t *state, int ord, u8 *screen)
{
  // clang-format off
  /** $DF62: ledfont */
  static const pixel_t ledfont[10 * LEDFONT_HEIGHT] = {
    _XXXXX__,
    X_XXX_X_,
    XX___XX_,
    XX___XX_,
    XX___XX_,
    XX___XX_,
    X_____X_,
    X_____X_,
    XX___XX_,
    XX___XX_,
    XX___XX_,
    XX___XX_,
    XX___XX_,
    X_XXX_X_,
    _XXXXX__,

    ________,
    ______X_,
    _____XX_,
    _____XX_,
    _____XX_,
    _____XX_,
    ______X_,
    ______X_,
    _____XX_,
    _____XX_,
    _____XX_,
    _____XX_,
    _____XX_,
    ______X_,
    ________,

    _XXXXX__,
    __XXX_X_,
    _____XX_,
    _____XX_,
    _____XX_,
    _____XX_,
    __XXX_X_,
    X_XXX___,
    XX______,
    XX______,
    XX______,
    XX______,
    XX______,
    X_XXX___,
    _XXXXX__,

    _XXXXX__,
    __XXX_X_,
    _____XX_,
    _____XX_,
    _____XX_,
    _____XX_,
    __XXX_X_,
    __XXX_X_,
    _____XX_,
    _____XX_,
    _____XX_,
    _____XX_,
    _____XX_,
    __XXX_X_,
    _XXXXX__,

    ________,
    X_____X_,
    XX___XX_,
    XX___XX_,
    XX___XX_,
    XX___XX_,
    X_XXX_X_,
    __XXX_X_,
    _____XX_,
    _____XX_,
    _____XX_,
    _____XX_,
    _____XX_,
    ______X_,
    ________,

    _XXXXX__,
    X_XXX___,
    XX______,
    XX______,
    XX______,
    XX______,
    X_XXX___,
    __XXX_X_,
    _____XX_,
    _____XX_,
    _____XX_,
    _____XX_,
    _____XX_,
    __XXX_X_,
    _XXXXX__,

    _XXXXX__,
    X_XXX___,
    XX______,
    XX______,
    XX______,
    XX______,
    X_XXX___,
    X_XXX_X_,
    XX___XX_,
    XX___XX_,
    XX___XX_,
    XX___XX_,
    XX___XX_,
    X_XXX_X_,
    _XXXXX__,

    _XXXXX__,
    __XXX_X_,
    _____XX_,
    _____XX_,
    _____XX_,
    _____XX_,
    ______X_,
    ______X_,
    _____XX_,
    _____XX_,
    _____XX_,
    _____XX_,
    _____XX_,
    ______X_,
    ________,

    _XXXXX__,
    X_XXX_X_,
    XX___XX_,
    XX___XX_,
    XX___XX_,
    XX___XX_,
    X_XXX_X_,
    X_XXX_X_,
    XX___XX_,
    XX___XX_,
    XX___XX_,
    XX___XX_,
    XX___XX_,
    X_XXX_X_,
    _XXXXX__,

    _XXXXX__,
    X_XXX_X_,
    XX___XX_,
    XX___XX_,
    XX___XX_,
    XX___XX_,
    X_XXX_X_,
    __XXX_X_,
    _____XX_,
    _____XX_,
    _____XX_,
    _____XX_,
    _____XX_,
    __XXX_X_,
    _XXXXX__,
  };
  // clang-format on

  const u8 *src;         /* pointer walking the LED font glyph data (was HL) */
  u8       *orig_screen; /* screen start for this digit, saved for next-column advance (was PUSH DE) */
  int       i;           /* loop index for unrolled LDI sequences (Conv: no Z80 register) */

  assert(ord >= 0 && ord < 10);

  src         = &ledfont[ord * LEDFONT_HEIGHT];
  orig_screen = screen;
  /* Conv: rolled */
  for (i = 0; i < 7; i++)
  {
    *screen  = *src++;
    screen  += 256;
  }
  screen = orig_screen - 256 + 32;
  /* Conv: rolled */
  for (i = 0; i < 8; i++)
  {
    *screen  = *src++;
    screen  += 256;
  }
  update_screen(
      state, SCREENTOADDR(orig_screen), 8, LEDFONT_HEIGHT); /* Conv: added */
  return orig_screen + 1;
}

//0b_010BBLLL_RRRCCCCC (B = band, L = scanline, R = row (group), C = column)

/**
 * $9F99: Draw a NUL-terminated string to the back buffer with a specified style
 *
 * Adapter entry point called from print_message ($8E6C) and keyscan_keydefs
 * ($A112). Reorders parameters to match the Z80 register layout expected by
 * draw_string_core and supplies the constant attribute stride of 32 bytes (one
 * attribute row).
 *
 * \param[in] attrval Attribute byte to write at each character cell. (was A)
 * \param[in] attrs   Pointer to the first screen attribute to write. (was BC)
 * \param[in] backbuf Pointer to the first back-buffer byte to write. (was DE)
 * \param[in] string  NUL-terminated (top-bit-set) string data. (was HL)
 * \param[in] style   Draw style selector (e.g. DRAWCHARSTYLE_SINGLE). (was A')
 * \return            Pointer to the byte after the NUL terminator.
 */
static const u8 *draw_string_with_style(chqstate_t *state,
                                        int         attrval,
                                        u8         *attrs,
                                        u8         *backbuf,
                                        const u8   *string,
                                        int         style)
{
  return draw_string_core(state,
                          backbuf,
                          string,  /* HL */
                          style,   /* A' */
                          attrval, /* C' */
                          32,      /* DE' — one attribute row */
                          attrs);  /* HL' */
}

/**
 * $9FA3: Draw a NUL-terminated string directly to the screen bitmap
 *
 * Wrapper around draw_string_core that fixes the draw style to
 * DRAWCHARSTYLE_SCREEN and supplies the constant attribute stride of 32.
 * Equivalent to draw_string_with_style with style = DRAWCHARSTYLE_SCREEN.
 *
 * \param[in] attrval Attribute byte to write at each character cell. (was A)
 * \param[in] attrs   Pointer to the first screen attribute to write. (was BC)
 * \param[in] dst     Pointer to the first screen bitmap byte to write. (was DE)
 * \param[in] string  NUL-terminated (top-bit-set) string data. (was HL)
 * \return            Pointer to the byte after the NUL terminator.
 */
static const u8 *draw_string_screen(chqstate_t *state,
                                    int         attrval,
                                    u8         *attrs,
                                    u8         *dst,
                                    const u8   *string)
{
  return draw_string_core(state,
                          dst,
                          string,               /* HL */
                          DRAWCHARSTYLE_SCREEN, /* A' */
                          attrval,              /* C' */
                          32,                   /* DE' — one attribute row */
                          attrs);               /* HL' */
}

/**
 * $9FA6: Draw a NUL-terminated string to the screen or back buffer
 *
 * Core string-rendering loop. Reads each character byte, masks off the EOS
 * (top-bit) sentinel, passes it to draw_char, then advances the destination and
 * attribute pointers. Stops after the byte with the EOS bit set.
 *
 * \param[in,out] dst         Destination bitmap pointer (screen or back
 *                            buffer). (was DE)
 * \param[in]     string      NUL-terminated (top-bit-set) string data. (was HL)
 * \param[in]     style       Draw style selector. (was A')
 * \param[in]     attrval     Attribute byte to write at each cell. (was C')
 * \param[in]     attrsstride Bytes between successive attribute rows. (was DE')
 * \param[in,out] attrs       Pointer to the first screen attribute to write.
 *                            (was HL')
 * \return                    Pointer to the byte after the NUL terminator.
 */
static const u8 *draw_string_core(chqstate_t *state,
                                  u8         *dst,
                                  const u8   *string,
                                  int         style,
                                  int         attrval,
                                  int         attrsstride,
                                  u8         *attrs)
{
  int A_char; /* current character (EOS bit masked off) (was A) */

  do
  {
    A_char = *string & ~EOS;
    draw_char(state,
              A_char,
              dst,
              style,
              attrval,
              attrsstride,
              attrs,
             &dst,
             &attrs);
  }
  while ((*string++ & EOS) == 0);

  return string;
}

/**
 * $9FB4: Draw one character glyph to the screen or back buffer
 *
 * Maps an ASCII [character] to a glyph index, then dispatches on [style] to one
 * of six render modes: - DRAWCHARSTYLE_SCREEN (1): single-height, directly to
 * screen with ZX scanline row-advance. - DRAWCHARSTYLE_SINGLE (2):
 * single-height to back buffer (9 scanlines: blank, 7 glyph rows, blank). -
 * DRAWCHARSTYLE_DOUBLE (3): double-height to back buffer (each row repeated on
 * two consecutive scanlines). - DRAWCHARSTYLE_SINGLE_INV (4): single-height,
 * inverted. - DRAWCHARSTYLE_DOUBLE_INV (5): double-height, inverted. - 0:
 * double-height via two separate 4- and 3-row passes with a column advance
 * mid-glyph. Writes the attribute byte ([attrval]) to the attribute buffer for
 * single-row styles and to two rows for double-height styles.
 *
 * \param[in]  character  ASCII character to draw. (was A)
 * \param[in]  dst        Destination: screen or back-buffer pointer. (was DE)
 * \param[in]  style      Render style selector (0–5). (was A')
 * \param[in]  attrval    Attribute byte to OR into the attribute cells.
 *                        (was C')
 * \param[in]  attrstride Bytes between successive attribute rows. (was DE')
 * \param[in]  attrs      Pointer to the attribute cell for this [character].
 *                        (was HL')
 * \param[out] new_screen Updated screen pointer after drawing. (was DE on exit)
 * \param[out] new_attrs  Updated attribute pointer after drawing.
 *                        (was HL' on exit)
 *
 * Conv: Z80 uses EX AF,AF' / EXX to bank [style] and attribute registers; C
 *       passes all values as explicit parameters.
 *
 * Conv: Z80 dispatch is a DEC C; JP Z ladder; C uses a switch.
 */
static void draw_char(chqstate_t *state,
                      int         character,
                      u8         *dst,
                      int         style,
                      int         attrval,
                      int         attrstride,
                      u8         *attrs,
                      u8        **new_screen,
                      u8        **new_attrs)
{
  int       glyphid;    /* glyph index into the font table (was C) */
  int       data;       /* font byte for the current scanline row (was A) */
  int       iterations; /* row countdown for each drawing loop (was B) */
  const u8 *fontdata;   /* pointer to current row of the glyph in font[] (was HL) */
  u8       *orig;       /* saved dst start; restored to advance one column after drawing (was PUSH DE) */
  int       i;          /* loop index for rolled-up row copy (Conv: no Z80 register) */

  assert(VALID_SCREEN_PTR(dst) || VALID_BACKBUF_PTR(dst));
  assert(style <= DRAWCHARSTYLE__LIMIT);
  assert(VALID_ATTRS_PTR(attrs));

  character -= ' ';
  if (character == 0)
  {
    // Space
    dst++;
    attrs++;
    goto dc_return;
  }

  // Map ASCII to glyph IDs
  glyphid = 0x12;
  if (character >= ('A' - ' '))
    goto dc_have_range;
  glyphid = 0x0B;
  if (character >= ('0' - ' '))
    goto dc_have_range;
  glyphid = 0;
  character--;
  if (character == 0)
    goto dc_have_single;
  glyphid++;
  character -= 7;
  if (character == 0)
    goto dc_have_single;
  glyphid++;
  character--;
  if (character == 0)
    goto dc_have_single;
  glyphid++;
  character -= 3;
  if (character == 0)
    goto dc_have_single;
  glyphid++;
  goto dc_have_single;

dc_have_range:
  glyphid = character - glyphid;

dc_have_single:
  fontdata = &font[glyphid * 7]; // add symbol for glyph height

  /* Conv: if-else ladder replaced with switch. */
  switch (style)
  {
  case 1: goto dc_screen;
  case 2: goto dc_single_height;
  case 3: goto dc_double_height;
  case 4: goto dc_single_height_inverted;
  case 5: goto dc_double_height_inverted;
  case 0: break;
  default: assert(0);
  }

  // Otherwise it's type 0 or anything else
  orig       = dst;
  iterations = 4;
  do
  {
    data  = *fontdata++;
    *dst  = data;
    dst  += 256;
    *dst  = data;
    dst  += 256;
  }
  while (--iterations > 0);

  dst        -= 8 * 256;
  dst        += 32;
  iterations  = 3;
  do
  {
    data  = *fontdata++;
    *dst  = data;
    dst  += 256;
    *dst  = data;
    dst  += 256;
  }
  while (--iterations > 0);

  goto dc_set_double_attrs;

  // double height inverted
dc_double_height_inverted:
  orig       = dst;
  iterations = 7;
  do
  {
    data  = ~*fontdata++;
    *dst  = data;
    dst  += 256;
    *dst  = data;
    dst  += 256;
  }
  while (--iterations > 0);

  goto dc_set_double_attrs;

dc_single_height_inverted:
  orig       = dst;
  iterations = 7;
  do
  {
    *dst  = ~*fontdata++;
    dst  += 256;
  }
  while (--iterations > 0);

  goto dc_set_single_attrs;

  // Plots double-height glyphs. dst->dst font->glyph def
dc_double_height:
  orig = dst;
  *dst = 0; // leave gap at top
  dst += 256;
  for (i = 0; i < 7; i++)
  { // Conv: rolled up
    *dst = *fontdata;
    dst += 256;
    *dst++ = *fontdata++; /* was LDI, could reuse A */
    dst--; /* was DEC E, could remove if dst++ above is dropped */
    dst += 256;
  }
  *dst = 0; // leave gap at bottom

dc_set_double_attrs:
  dst     = orig + 1; /* was POP dst, INC E */
  *attrs |= attrval;
  attrs  += attrstride;
  *attrs |= attrval;
  attrs  -= attrstride; /* was POP attrs */
  attrs++;              /* was INC L */
  goto dc_return;

dc_single_height: // seems to store 9 rows
  orig = dst;
  *dst = 0; // leave gap at top
  dst += 256;
  for (i = 0; i < 7; i++)
  { // Conv: rolled up
    *dst++ = *fontdata++;
    dst--; // could drop
    dst += 256;
  }
  if (dst < &state->backbuffer[BACKBUFFER_LENGTH]) /* Conv: avoid scribble */
    *dst = 0;                                      // leave gap at bottom

dc_set_single_attrs:
  dst     = orig + 1; /* was POP dst, INC E */
  *attrs |= attrval;
  attrs++; /* was INC L */
  goto dc_return;

dc_screen:
  orig       = dst;
  iterations = 7;
  do
  {
    *dst = *fontdata++;
    dst  = ADDRTOSCREEN(next_screen_row(SCREENTOADDR(dst)));
  }
  while (--iterations > 0);
  dst = orig + 1;                                 /* was POP dst */
  update_screen(state, SCREENTOADDR(orig), 8, 7); /* Conv: added */

dc_return:
  *new_screen = dst;
  *new_attrs  = attrs;
}

/**
 * $A0D6: Read all active inputs and store the result
 *
 * Scans the keyboard (and optionally the Kempston joystick) and resolves
 * conflicting inputs: - Kempston path: reads the joystick port (5 bits, active
 * high), then scans the keyboard with a 3-bit stop mask and rotates the result
 * into the high bits before merging with the joystick reading. - Keyboard-only
 * path: scans with a 1-bit stop mask, collecting 8 bits. After merging,
 * simultaneous LEFT+RIGHT or UP+DOWN are cleared (both cancel). The result is
 * written to state->user_input and returned.
 *
 * \return The new user_input byte.
 *
 * Conv: Z80 PUSH AF/POP DE to shuttle the Kempston reading past the
 *       keyscan_keydefs call; C uses a local variable A_kempston instead.
 */
u8 keyscan(chqstate_t *state)
{
  int A_kempston;       /* raw Kempston joystick reading, 5 bits active-high (was A) */
  int A_keys;           /* keyboard scan result used for left/right conflict check (was A) */
  int E_keys;           /* merged input byte: keyboard bits and/or Kempston bits (was E) */
  u8  A_left_and_right; /* left and right bits isolated for simultaneous-press check (was A) */
  u8  A_orig;           /* working copy of E_keys during conflict stripping (was A) */

  if (state->kempston_flag)
  {
    A_kempston = state->speccy->in(state->speccy, port_KEMPSTON_JOYSTICK) & 0x1F;
    // PUSH AF
    A_keys = keyscan_keydefs(state, 0x20, &state->keydefs[0]); // 3 bits max
    A_keys = (A_keys & 0x07) << 5;
    // POP DE
    E_keys = A_keys | A_kempston;
  }
  else
  {
    E_keys = A_keys = keyscan_keydefs(state, 0x01, &state->keydefs[0]); // 8 bits max
  }

  A_left_and_right = A_keys & (USERINPUTFLAG_RIGHT | USERINPUTFLAG_LEFT);
  A_orig           = E_keys;
  /* if left and right are both pressed then clear them both */
  if (A_left_and_right == (USERINPUTFLAG_RIGHT | USERINPUTFLAG_LEFT))
  {
    A_orig &= ~(USERINPUTFLAG_RIGHT | USERINPUTFLAG_LEFT);
    E_keys  = A_orig;
  }
  /* if up and down are both pressed then clear them both */
  state->user_input = ((A_orig & (USERINPUTFLAG_DOWN | USERINPUTFLAG_UP)) != (USERINPUTFLAG_DOWN | USERINPUTFLAG_UP)) ? E_keys : E_keys & ~(USERINPUTFLAG_DOWN | USERINPUTFLAG_UP);
  return state->user_input;
}

/**
 * $A112: Scan a keydef list, rotating each result into an accumulator
 *
 * Walks [HL_keydefs] one byte at a time, passing each byte to keyscan_inner to
 * test whether the corresponding key is pressed. The result (active low in Z80,
 * inverted to active high in C) is left-rotated into [E_stopbit]. Scanning
 * continues until the stop bit rotates into carry (i.e. all slots have been
 * filled). The number of keys scanned equals the number of bits between the
 * stop bit's initial position and bit 8.
 *
 * \param[in] E_stopbit  Sentinel: $01 for 8-key scan, $20 for 3-key scan;
 *                       scanning stops when this bit rotates out of the byte.
 *                       (was E)
 * \param[in] HL_keydefs Pointer to the keydef byte array. (was HL)
 * \return               Packed key state in bits 7..0 (or 7..5 for the 3-key
 *                       path).
 *
 * Conv: Z80 CCF inverts carry after CALL keyscan_inner (active-low result); C
 *       uses logical NOT on the return value instead.
 */
static u8 keyscan_keydefs(chqstate_t *state, u8 E_stopbit, const u8 *HL_keydefs)
{
  int carry; /* carry from RL(E_stopbit): set when the stop bit rotates out (carry) */

  do
  {
    carry = !keyscan_inner(state, *HL_keydefs++); // active low<>high
    RL(E_stopbit);
  }
  while (!carry);
  return E_stopbit;
}

/**
 * $A11E: Test whether a single key is pressed
 *
 * Decodes [A_input] (%RRRRRPPP: P = port shift, R = result bit shift), reads
 * the corresponding keyboard half-row port, and rotates the result down to
 * bit 0. Called once per key slot by keyscan_keydefs.
 *
 * \param[in] A_input Packed port/result shift byte. (was A)
 * \return            Carry: the tested key's pressed state (active low, as in
 *                    Z80).
 */
static int keyscan_inner(const chqstate_t *state, int A_input)
{
  int carry = 0;
  int B_port_shift; /* was B */
  int C_key_shift;  /* was C */
  u8  A_port;       /* was A */
  u8  keys;         /* was A */

  assert(state->speccy);

  // A_input = %RRRRRPPP where P is port shift and R is result shift (key)
  B_port_shift = (A_input & 7) + 1;
  C_key_shift  = 5 - (A_input >> 3);
  A_port       = 0xFE;
  do
    RRC(A_port);
  while (--B_port_shift > 0);
  keys = state->speccy->in(state->speccy, (A_port << 8) | 0xFE);
  do
    RR(keys);
  while (--C_key_shift > 0);
  return carry;
}

/**
 * $A399: Test for off-road and object collisions each frame
 *
 * Checks whether the hero car has gone off-road or struck a roadside object:
 *
 * 1. Fork shortcut: if the fork is visible and fork_countdown is zero,
 * delegates entirely to check_fork_scenery_collisions and returns.
 *
 * 2. Left/right edge: reads xpos.centre[127] and [126] to determine
 * whether the car is on-road (0), partially off-road (1) or fully off-road (2).
 * Inside a tunnel, off-road means hitting a wall; the road_pos high byte
 * selects which wall. The result is stored in state->off_road and
 * state->ahc.crash_spin.
 *
 * 3. Object collision: reads right- then left-side object IDs from the road
 * buffer, looks up their collision thresholds, and calls csc_hit_scenery if the
 * car's x position falls within the zone.
 *
 * Conv: EXX at entry banks HLdash_road_pos_min/$0048 and DEdash_road_pos_max/
 *       $01D8 into shadow registers as default ahc_road_pos values; a second
 *       EXX inside the tunnel path overwrites them with tunnel-specific values.
 *       C models both banks as named locals that are written to state fields at
 *       store_crash_spin.
 */
static void check_scenery_collisions(chqstate_t *state)
{
  int          carry;               /* carry from RL operations testing the road buffer (carry) */
  int          HLdash_road_pos_min; /* road position A, banked to shadow HL, written to ahc.road_pos_min (was HL') */
  int          DEdash_road_pos_max; /* road position B, banked to shadow DE, written to ahc.road_pos_max (was DE') */
  int          A_fork_countdown;    /* fork_countdown snapshot; decremented to detect imminent fork (was A) */
  s16          HL_xpos;             /* x position from xpos.centre, used for boundary checks (was HL') */
  int          A_off_road;          /* off-road level: 0=on, 1=one wheel off, 2=both wheels off (was A) */
  int          C_crash_spin;        /* crash spin type: 0=none, 1=left tunnel wall, 2=right wall (was C) */
  u8          *HL_bufptr;           /* pointer into the road buffer at the relevant object offset (was HL') */
  u8           A_lanes;             /* road buffer lanes byte, tested for tunnel/fork/dirt flags (was A) */
  int          Ztunnel_body;        /* non-zero when inside a tunnel body (not a portal) (was Z flag) */
  int          A_road_pos_hi;       /* high byte of road_pos, distinguishes left/right tunnel wall (was A) */
  int          C_road_pos_hi;       /* road_pos high byte saved to shadow C before scenery_hit call (was C') */
  int          A_speed;             /* speed cap (20) passed to scenery_hit for tunnel wall impact (was A) */
  int          Adash_flip;          /* flip flag for tunnel wall: low bit of road_pos high byte (was A') */
  u8           A;                   /* road buffer forward index used for RL carry test (was A) */
  int          raw_byte1;           /* first road-buffer byte before OR (no Z80 register) */
  int          A_obj;               /* object ID byte OR'd from two consecutive road buffer positions (was A) */
  int          raw_byte2;           /* second road-buffer byte after optional pointer advance (no Z80 register) */
  const obj_t *HL_obj;              /* pointer to the struck object's data record (was HL') */
  int          BCdash_max;          /* upper x collision threshold from right-side object data (was BC') */
  int          DEdash_min;          /* lower x collision threshold from right-side object data (was DE') */
  int          A_speed_cap;         /* impact speed cap read from object data (was A') */
  int          BCdash_min;          /* lower x collision threshold from left-side object data (was BC') */
  int          DEdash_max;          /* upper x collision threshold from left-side object data (was DE') */

  carry = 0;

  // Note: EXX is treated as a 'stash' operation in this routine.

  HLdash_road_pos_min = 72;
  DEdash_road_pos_max = 472;
  // EXX - deliberate bank

  if (state->fork_visible)
  {
    /* The fork is visible. */
    A_fork_countdown = state->fork_countdown;
    if (A_fork_countdown == 0)
    {
      /* Conv: parameter order is (DEdash, HLdash) — passing (HL, DE) here
       * stored the road clamp bounds swapped (min 472, max 72), making
       * animate_hero_car slam road_pos to alternate ends every fork frame
       * (the whole-screen left/right flicker). */
      check_fork_scenery_collisions(state, DEdash_road_pos_max, HLdash_road_pos_min); /* tail call */
      return;
    }

    if (--A_fork_countdown == 0)
      return;
  }

  /* Check left hand side
   *
   * high byte ≠ 0, or value < 64 => trigger_lefthand_sfx = 0; fall through to right hand check
   * 64 – 105                     => on-road; jump to right hand check
   * 106 – 132                    => off_road = 1 (one wheel left of road)
   * ≥ 133                        => off_road = 2 (both wheels left of road)
   *
   * Note that is where an object *could be*. There's not necessarily an
   * object always there.
   */
  HL_xpos = state->xpos.centre[127];
  if ((HL_xpos >> 8) == 0 && HL_xpos >= 64) { // 64..255
    if (HL_xpos < 106)
      goto check_right_hand; // 64..105 => not close enough to be off-road
    // how far off-road are we? partially/fully off-road is 1/2
    A_off_road = (HL_xpos < 133) ? 1 : 2;
    goto store_off_road;
  }

  // If we don't arrive here we're close to the left hand object
  state->trigger_lefthand_sfx = 0;

  /* Check right hand side
   *
   * high byte ≠ 0 (off-screen right) => trigger_righthand_sfx = 0; skip off-road
   * high byte = 0, ≥ 190             => on-road right; trigger_righthand_sfx = 0
   * high byte = 0, 142 – 189         => off_road = 0 (borderline, still on-road), goto store_off_road
   * high byte = 0, 125 – 141         => off_road = 1
   * high byte = 0, < 125             => off_road = 2
   *
   * $A3EE JR NC uses the carry from the $A3EB SBC HL,$8E test, which is still
   * live when $A3F2 SBC HL,$7C executes, making the effective lower threshold
   * $7C+1 = 125 (not $7C = 124).
   */
check_right_hand:
  // "pos" here is approx 75..368 for (centred .. off-screen on the right).
  HL_xpos    = state->xpos.centre[126];
  A_off_road = 0;
  if ((HL_xpos >> 8) == 0 && HL_xpos < 190) { // 0..189
    if (HL_xpos >= 142) // 142..189 => on-road
      goto store_off_road;
    A_off_road = (HL_xpos >= 125) ? 1 : 2; /* carry from $A3EB makes threshold $7C+1=125 */
    goto store_off_road; /* $A3F5/$A3F8 JR: bypass trigger_righthand_sfx reset */
  }

  // If we don't arrive here we're close to the right hand object
  state->trigger_righthand_sfx = 0;

store_off_road:
  // 0/1/2 => on-road/one wheel off-road/both wheels off-road
  state->off_road = A_off_road;

  C_crash_spin = 0;
  if (A_off_road)
  {
    // Otherwise we're off-road.

    HL_bufptr = ROADBUF_FWD2PTR(ROADBUF_LANES_OFFSET);
    A_lanes   = *HL_bufptr;
    if ((A_lanes & (1 << 6)) == 0) /* jump if normal road */
      goto store_crash_spin;
    RL(A_lanes); /* jump if forked road or dirt track */
    if (carry)
      goto store_crash_spin;

    /* tunnel */

    Ztunnel_body = ((A_lanes & (1 << 3)) == 0); // Test lanes bit 2 (note: RLA moved it)
    A_road_pos_hi = state->scenedata.road_pos >> 8;
    if (!Ztunnel_body)
    {
      C_road_pos_hi = A_road_pos_hi; // save road_pos
      A_speed       = 20;
      // EX AF,AF' - bank
      Adash_flip = C_road_pos_hi & 1;
      scenery_hit(state, Adash_flip, A_speed); /* tail call */
      return;
    }

    HLdash_road_pos_min = 209;
    DEdash_road_pos_max = 405;
    // EXX - deliberate bank ($A42C)

    C_crash_spin = (A_road_pos_hi) ? 2 : 1;

    // Hit tunnel wall.
    start_sfx(state, EFFECT_WALL_HIT, 4); /* priority 4 */
  }

store_crash_spin:
  state->ahc.crash_spin = C_crash_spin; // Conv: use of A removed

  // EXX - unbank ($A43F)
  state->ahc.road_pos_min = HLdash_road_pos_min;
  state->ahc.road_pos_max = DEdash_road_pos_max;
  if (C_crash_spin) // Conv: use of A removed
    return;

  /* -- RIGHT SIDE OBJECT HIT CHECKING --
   * Conv: $A44F banks the right-side offset in A' purely so $A480 can
   * recover it and reach the left-side data with a single ADD A,$20. The
   * left-side pointer below is built from ROADBUF_LEFTOBJS_OFFSET directly,
   * so no shadow variable is needed.
   */
  HL_bufptr = ROADBUF_FWD2PTR(ROADBUF_RIGHTOBJS_OFFSET);
  A         = ROADBUF_FWD2IDX(0);
  RL(A);
  raw_byte1 = *HL_bufptr; /* Read a right side object data byte */
  A_obj     = raw_byte1;
  if (carry)
    WRAP_INCREMENT_ASSIGN(HL_bufptr, state->roadbuf_start);
  raw_byte2  = *HL_bufptr;
  A_obj     |= raw_byte2;
  if (A_obj)
  {
    HL_obj = &state->stage->addrof_right_hand_objects[A_obj];
    // Read collision values.
    BCdash_max = HL_obj->hit_max_or_min; /* Conv: was LD C,(HL) but B already zero */
    DEdash_min = HL_obj->hit_min_or_max; /* Conv: was LD E,(HL) but D set to zero */
    A_speed_cap = HL_obj->impact_speed_cap;

    // Check for collisions with scenery (right hand side).
    HL_xpos = state->xpos.centre[126];
    if (HL_xpos < BCdash_max && HL_xpos > DEdash_min) { /* > not >=: SBC carry-in=1 at $A478 */
      // EX AF,AF' -- deliberate bank A_speed_cap
      csc_hit_scenery(state, 0 /* no flip */, A_speed_cap); /* tail call */
      return;
    }
  }

  // $A480 EX AF,AF' -- unbanks the right-side offset banked at $A44F

  // -- LEFT SIDE OBJECT HIT CHECKING --
  HL_bufptr = ROADBUF_FWD2PTR(ROADBUF_LEFTOBJS_OFFSET);
  A         = ROADBUF_FWD2IDX(0);
  RL(A);
  raw_byte1 = *HL_bufptr; /* Read a left side object data byte */
  A_obj     = raw_byte1;
  if (carry)
    WRAP_INCREMENT_ASSIGN(HL_bufptr, state->roadbuf_start);
  raw_byte2  = *HL_bufptr;
  A_obj     |= raw_byte2;
  if (A_obj)
  {
    HL_obj = &state->stage->addrof_left_hand_objects[A_obj];
    // Read collision values.
    BCdash_min  = HL_obj->hit_max_or_min;
    DEdash_max  = HL_obj->hit_min_or_max;
    A_speed_cap = HL_obj->impact_speed_cap;

    // Check for collisions with scenery (left hand side).
    HL_xpos = state->xpos.centre[127];
    if (HL_xpos >= BCdash_min && HL_xpos < DEdash_max)
    {
      // EX AF,AF' -- deliberate bank A_speed_cap
      csc_hit_scenery(state, 1 /* flip */, A_speed_cap); /* was FALLTHROUGH */
    }
  }
}

/**
 * $A4B0: Play the scenery-hit sound then initiate the crash sequence
 *
 * Plays EFFECT_SCENERY_HIT at priority 3, then falls through to scenery_hit to
 * set up the crash state. Called when the hero car drives into a tree, lamp
 * post or other roadside object.
 *
 * \param[in] A_flip_flag Flip flag: 0 = right-side hit, 1 = left-side hit.
 *                        (was A)
 * \param[in] Adash_speed Impact speed cap passed to scenery_hit. (was A')
 */
static void csc_hit_scenery(chqstate_t *state, int A_flip_flag, int Adash_speed)
{
  start_sfx(state, EFFECT_SCENERY_HIT, 3);      /* priority 3 */
  scenery_hit(state, A_flip_flag, Adash_speed); /* was FALLTHROUGH */
}

/**
 * $A4B8: Set up the crash state after a scenery or tunnel-wall impact
 *
 * Guards against double-entry (returns immediately if already crashed).
 * Computes the initial crash spin speed as max(24, speed/16 + 16) and the crash
 * speed threshold as min([Adash_threshold], current speed). Writes the crash
 * flags, flip direction, delay counter, spin speed and speed threshold into the
 * appropriate state fields.
 *
 * \param[in] A_flip_flag     Flip flag: 0 = right-side, 1 = left-side. (was A)
 * \param[in] Adash_threshold Speed cap for the crash: the animation starts at
 *                            min(speed, threshold). (was A')
 *
 * Conv: Z80 self-modifies operands at $B357 (spin speed) and $B32F (threshold)
 *       via LD (addr),HL; C writes directly to state->ahc.crash_spin_speed and
 *       state->ahc.crash_speed_threshold.
 */
static void scenery_hit(chqstate_t *state, int A_flip_flag, int Adash_threshold)
{
  int speed;        /* hero car speed at time of impact (was HL) */
  int scaled_speed; /* speed scaled to crash spin rate: speed/16 + 16 (was A) */
  int spin_speed;   /* actual spin speed: max(24, scaled_speed) (was L) */
  int threshold;    /* crash speed cap: min(Adash_threshold, speed) (was HL) */

  if (state->ahc.crashed_flag)
    return; /* already crashed */

  state->ahc.crashed_flag     = 1;
  state->ahc.flip_flag        = A_flip_flag;
  state->ahc.crash_flip_count = A_flip_flag + 1;
  state->ahc.delay            = 5;

  speed        = state->speed;
  scaled_speed = (speed >> 4) + 16;

  // i.e. spin_speed = MAX(24, A_speed);
  spin_speed = 24;
  if (scaled_speed >= spin_speed)
    spin_speed = scaled_speed;
  state->ahc.crash_spin_speed = (u16) spin_speed; /* SRL H at $A4D0 always zeros high byte for speed <= 511 */

  // i.e. HL_threshold = MIN(Adash_threshold, state->speed);
  threshold = Adash_threshold;
  if (threshold >= state->speed)
    threshold = state->speed;
  state->ahc.crash_speed_threshold = threshold;
}

/**
 * $A4F6: Check off-road and pole collisions at a road fork
 *
 * Variant of check_scenery_collisions used when the road fork is visible and
 * fork_countdown has reached zero. Uses xpos.left[127] and
 * xpos.fork_right[126] rather than the normal centre tables to detect
 * off-road, and checks the short pole object on whichever side of the fork the
 * player did NOT take.
 *
 * \param[in] DEdash Road position B value inherited from
 *                   check_scenery_collisions; stored directly to
 *                   ahc.road_pos_max. (was DE')
 * \param[in] HLdash Road position A value inherited from
 *                   check_scenery_collisions; stored directly to
 *                   ahc.road_pos_min. (was HL')
 */
static void check_fork_scenery_collisions(chqstate_t *state,
                                          int         DEdash,
                                          int         HLdash)
{
  int          pos;            /* x position from road table used for off-road check (was HL) */
  int          off_road;       /* off-road level: 0=on, 1=one wheel off, 2=both off (was A) */
  const obj_t *shortpoleobj;   /* pointer to the short pole object on the non-taken fork side (was HL) */
  int          hit_max_or_min; /* upper collision threshold from the pole object data (was BC') */
  int          hit_min_or_max; /* lower collision threshold from the pole object data (was DE') */
  int          A;              /* impact_speed_cap loaded from object, dead in the original -- $A546 LD A,(HL) is annotated "unused" in the skool (was A) */
  int          pos2;           /* x position from xpos.centre for the final collision test (was HL') */

  /* $A4FB/$A4FD: both JR NZ,$A510 (H!=0) and JR C,$A510 (pos<0x6A) fall into
   * the fc_check_right_side check below; only pos in [0x6A,0xFF] with H==0
   * resolves off-road here without checking the right side.
   */
  pos = state->xpos.left[127];
  if ((pos >> 8) == 0 && pos >= 0x6A)
  {
    off_road = (pos >= 0x85) ? 2 : 1;
    goto set_off_road;
  }

  pos      = state->xpos.fork_right[126];
  off_road = 0;
  if ((pos >> 8) == 0)
    if (pos < 0x8E)
      off_road = (pos >= 0x7D) ? 1 : 2;

set_off_road:
  state->off_road         = off_road;
  state->ahc.crash_spin   = 0;
  state->ahc.road_pos_min  = HLdash;
  state->ahc.road_pos_max  = DEdash;
  if (state->fork_taken == 0)
  {
    // Left fork was taken, short pole object is on right hand of road.
    shortpoleobj = state->stage->addrof_right_hand_short_pole_object;

    // Read collision values
    hit_max_or_min = shortpoleobj->hit_max_or_min; // max
    hit_min_or_max = shortpoleobj->hit_min_or_max; // min
    A              =
      shortpoleobj->impact_speed_cap;  // overridden to 0x8C in the call below
    NOT_USED(A);

    pos2 = state->xpos.centre[127];
    if (pos2 < hit_max_or_min && pos2 >= hit_min_or_max)
      csc_hit_scenery(state, 0 /* no flip */, 0x8C); /* tail call */
  }
  else
  {
    // Right fork was taken, short pole object is on left hand of road.
    shortpoleobj = state->stage->addrof_left_hand_short_pole_object;

    // Read collision values
    hit_max_or_min = shortpoleobj->hit_max_or_min; // min
    hit_min_or_max = shortpoleobj->hit_min_or_max; // max

    pos2 = state->xpos.centre[126];
    if (pos2 >= hit_max_or_min && pos2 < hit_min_or_max)
      csc_hit_scenery(state, 1 /* flip */, 0x8C); /* tail call */
  }
}

/**
 * $A579: Populate the object x-position pairs for the current frame
 *
 * Two passes over up to 21 road slots:
 *
 * 1. Prefix-sum ($A57F): walks object_positions[] and converts the run of
 * per-slot sizes into cumulative totals, so each entry holds the starting
 * offset of that slot's object strip.
 *
 * 2. Position fill ($A5A7): for each slot reads the lanes byte from the road
 * buffer, then pushes a (left, right) pair of s16 x positions onto a stack that
 * grows down from $EB00 (xpos.centre_right[]). The lane offset bits (bits
 * 1:0) select which xpos table to use for the left boundary; bits 7:2 determine
 * the right boundary table via a separate lane-shift calculation. Fork slots
 * use the centre and centre-right tables directly.
 *
 * Conv: Z80 uses SP as a descending stack pointer into $EB00; C uses an
 *       explicit s16 pointer SP walked with prefix decrement.
 *
 * Conv: Z80 byte offset L' = (~(IY[0]*2)) & 0xFF; C translates directly to the
 *       s16 array index 127 - (objpos2[0] & 0x7F).
 *
 * Conv: EXX banks DE (lanes byte) and IY/HL' (tables) around the inner loop
 *       body; C uses distinct named locals.
 */
static void layout_objects(chqstate_t *state)
{
  int       carry;      /* carry from RL(lanesbyte2), selects tunnel vs. fork/dirt path (carry) */
  u8       *objpos;     /* pointer walking object_positions[] in the prefix-sum pass (was HL) */
  int       iterations; /* loop countdown: 21 slots, or fork_countdown for the fork path (was B) */
  int       total;      /* running prefix sum accumulated across object_positions[] (was A) */
  s16      *SP;         /* descending stack pointer into xpos.centre_right[] (was SP) */
  u8       *bufptr;     /* pointer to current road-buffer lane byte for this slot (was DE) */
  const u8 *objpos2;    /* pointer walking object_positions[] in the position-fill pass (was IY) */
  int       countdown;  /* fork_countdown snapshot used to split normal vs. fork iterations (was A) */
  int       lanesbyte;  /* lanes byte read from road buffer before EXX bank (was A) */
  u8        lanesbyte2; /* lanes byte after EXX, rotated to test fork/tunnel/dirt flags (was E') */
  int       L;          /* xpos row index for the fork tail pass (was L) */
  int       Ldash;      /* xpos table row index: 127 - (objpos2[0] & 0x7F) (was L') */
  int       laneoffset; /* lane offset bits 1:0 from lanesbyte2, selects left table (was A) */
  s16      *tabptr;     /* pointer into the selected xpos table for right-boundary lookup (was HL') */
  int       laneshift;  /* right-boundary table selector, derived from lanes byte bit pattern (was A) */
  int       A;          /* remaining slots for the fork tail pass: 21 - fork_countdown (was A) */

  carry  = 0;
  tabptr = NULL; // Conv: laneoffset is masked to 0-3 and every switch below
                 // covers its remaining 1-3 range; this default is never read.

  objpos     = &state->object_positions[0];
  iterations = ROAD_SLOT_COUNT; // iterations
  total      = 0;
  do
  {
    total     += *objpos;
    *objpos++  = total;
  }
  while (--iterations > 0);

  /* $A588 LD SP,$EB00. The stack descends, and every write below pre-decrements,
   * so the results land in the $EA00 page -- xpos.centre. $EB00 is one past
   * its end, which is exactly &xpos.centre_right[0]; writing it as
   * &xpos.centre[128] would name the same address. */
  SP         = &state->xpos.centre_right[0];
  bufptr     = ROADBUF_FWD2PTR(ROADBUF_LANES_OFFSET);
  objpos2    = &state->object_positions[0];
  iterations = ROAD_SLOT_COUNT; // iterations
  if (state->fork_visible == 0)
    goto positions_loop;

  countdown = state->fork_countdown;
  if (countdown > 0)
  {
    iterations = countdown;
    do
    {
positions_loop:
      lanesbyte = *bufptr;
      // EXX
      lanesbyte2 = lanesbyte;
      /* Conv: Z80 $A5AA-$A5AF: L' = (~(*IY*2)) & 0xFF — odd byte offset into the
       * xpos page; s16 is read at L'-1 (even) giving index (L'-1)/2 = 127-(N&0x7F).
       * C translates directly to the s16 index rather than the byte offset. */
      Ldash = 127 - ((int)*objpos2 & 0x7F);

      // Read left hand offset bits (0+1).
      laneoffset = lanesbyte2 & 3;
      if (laneoffset == 0)
      {
        // Otherwise no left hand offset is set.
        --SP; *SP = state->xpos.left[Ldash];
set_right_hand:
        tabptr = &state->xpos.right[Ldash];
        goto load_and_store_right;
      }

      /* The left hand position of the road in A is 1/2/3 here. Use that to
       * select table $E8xx/$E9xx/$EAxx.
       * Conv: switch rather than computed struct-member offset, since C
       * gives no portable guarantee of xpos member layout/spacing.
       */
      switch (laneoffset)
      {
      case 1: tabptr = &state->xpos.left[Ldash]; break;
      case 2: tabptr = &state->xpos.centre_left[Ldash]; break;
      case 3: tabptr = &state->xpos.centre[Ldash]; break;
      default: assert(0);
      }
      --SP; *SP = *tabptr;

      RL(lanesbyte2); // Shift bit 7 of lanes byte into carry (checked later)
      if ((lanesbyte2 & (1 << 7)) != 0)
      {
        if (carry)
          goto set_right_hand; // dirt track or fork
        // Otherwise it's a tunnel piece.
        laneshift = 3;
      }
      else
      {
        // Normal road
        laneshift = 3;
        if (!carry)
          // It's 2 lane or 2/3 lane widening/narrowing.
          laneshift--;
        // Otherwise it's 3 lane or 3/4 lane widening/narrowing
      }

      /* Right table page = $E8 + (laneoffset-1) + laneshift, i.e. left table + laneshift. */
      switch (laneoffset + laneshift - 1)
      {
      case 2: tabptr = &state->xpos.centre[Ldash]; break;
      case 3: tabptr = &state->xpos.centre_right[Ldash]; break;
      case 4: tabptr = &state->xpos.right[Ldash]; break;
      case 5: tabptr = &state->xpos.fork_right[Ldash]; break;
      default: assert(0);
      }

load_and_store_right:
      --SP; *SP = *tabptr;

      // EXX
      objpos2++;
      WRAP_INCREMENT_ASSIGN(bufptr, state->roadbuf_start);
    }
    while (--iterations > 0);

    // $EB00 now contains pairs of 16-bit left,right object positions.
    countdown = state->fork_countdown;
    if (countdown == 0)
      return; // no fork
  }

  /* Forking. $A5EB is reached two ways, with different countdowns: from $A5A4
   * when the fork is visible and fork_countdown is 0, filling all 21 slots
   * from the fork tables; or by falling out of the positions loop with a
   * non-zero fork_countdown, filling only the slots beyond the fork point.
   */
  A = ROAD_SLOT_COUNT - countdown;
  if (A == 0)
    return; /* fork_countdown == 21: fork past the last slot, no tail to fill */

  iterations = A;
  do
  {
    /* Conv: same byte-offset → s16-index translation as main loop above */
    L = 127 - ((int)*objpos2 & 0x7F);
    --SP; *SP = state->xpos.centre[L];
    --SP; *SP = state->xpos.centre_right[L];
    objpos2++;
  }
  while (--iterations > 0);
}

/**
 * $A60E: Advance the three frame-rate counters
 *
 * Called once per frame from the main loop. Updates:
 *
 * anim_counter      cycles 0–3 every frame  ($A234; AND $03) frame_toggle
 * alternates 0/1 every frame  ($A235; XOR $01) slow_anim_counter cycles 0–3
 * every other frame  ($A236; AND $03, only when frame_toggle becomes 1)
 *
 * The Z80 uses RET Z after the XOR to bail when frame_toggle becomes 0 (i.e. on
 * even frames); slow_anim_counter is advanced only on odd frames.
 */
static void cycle_counters(chqstate_t *state)
{
  state->anim_counter = (state->anim_counter + 1) & 3;
  state->frame_toggle = (state->frame_toggle + 1) & 1;
  if (state->frame_toggle == 0)
    return;
  state->slow_anim_counter = (state->slow_anim_counter + 1) & 3;
}

/**
 * $A637: perp_behaviour
 *
 * Controls the perp car each frame: reacts to collisions, manages lane changes
 * and scales approach speed by distance.
 *
 * IX[7] (hit_timer) drives a three-way FSM on entry: - positive: just hit;
 * branch to pb_set_delay to apply crash penalty, add bonus and reset timer to
 * $FC. - negative ($FC–$FF): still counting down; increment and return. - zero:
 * normal frame; run full lane/speed management.
 *
 * In the normal path the function first walks the five non-perp hazard slots to
 * check whether any active vehicle is in the same lane and within range,
 * forcing a random lane change if so. It then picks a new lane via a random ±1
 * walk biased by road width, clamps the result to the spawn-lane bounds, slides
 * horz_pos toward the target position and finally scales the perp's approach
 * speed by the remaining distance.
 *
 * \param[in,out] IX_perp Perp hazard slot. (was IX)
 */
void perp_behaviour(chqstate_t *state, hazard_t *IX_perp)
{
  int       carry;              /* modelled Z80 carry flag: hazard proximity check, then SBC HL,DE carry-in (carry) */
  int       A_hit_timer;         /* hit timer from perp slot: positive=just hit, negative=counting down (was A) */
  int       C_perp_distance;     /* perp's road buffer offset, used for vehicle proximity check (was C) */
  int       B_iterations;        /* hazard slot loop counter: 5 iterations (was B) */
  hazard_t *IY_hazard;           /* pointer walking the five non-perp hazard slots (was IY) */
  u8        A_distancediff;      /* distance difference between hazard car and perp, mod 256 (was A) */
  u8        A_changing_lane_flag; /* pb.changing_lane flag read (was A) */
  u8        A_dist_lane_gate;    /* perp distance compared to 7, gating the lane-change timer path (was A) */
  int       HL;                 /* road position remainder for iterative lane-boundary checks (was HL) */
  int       DE;                 /* lane-boundary step value: 70 (was DE) */
  u8        A_lane_timer;        /* lane-change countdown value, decremented then reloaded on zero (was A) */
  int       B_min_lane;          /* lower lane bound from road-width table (was B) */
  int       C_max_lane;          /* upper lane bound from road-width table (was C) */
  u8        A_currlane_bound;    /* current_lane re-read for boundary check against B_min_lane/C_max_lane (was A) */
  int       C_currentlane;       /* current_lane captured before random ±1 walk (was C) */
  int       C_newlane;           /* candidate new lane after random ±1 step (was C) */
  int       A_currlane;          /* perp's current_lane, updated during lane management (was A) */
  int       C_delta;             /* lane correction delta: +2 or −2 when lane is out of range (was C) */
  int       BC_spawn_lanes;      /* packed return from get_spawn_lanes: high byte=min, low byte=max (was BC) */
  int       B_min_spawn_lane;    /* minimum valid lane from road buffer, unpacked from BC_spawn_lanes (was B) */
  int       C_max_spawn_lane;    /* maximum valid lane from road buffer, unpacked from BC_spawn_lanes (was C) */
  const u8 *HL_tab;              /* pointer into hazard_pos_speed for the perp's target lane column (was HL) */
  int       A_horzpos;           /* perp's horizontal position, slid toward target column each frame (was A) */
  int       changing_lane;      /* 1 while perp is mid-lane-change, 0 once it reaches target (was C) */
  int       A_delay;             /* outer approach-delay countdown, 10..1 before distance boost fires (was A) */
  int       DE_speedmult;        /* speed increment per missing-distance unit: 30 (was DE) */
  int       HL_speed;            /* perp's approach speed accumulator, base 230 (was HL) */
  int       A_counter;           /* inner approach-timer countdown; resets from perp_approach_base+rng (was A) */
  int       A_distance;          /* perp's buffer distance, compared to 13 for close-approach boost (was A) */
  u8        A_dist_minus_6;      /* distance-6 scratch value; result is discarded (dead code) (was A) */
  int       Adash_threshold;    /* crash speed threshold: 200 normally, 230 during turbo boost (was A') */
  int       D_bonus_hi;          /* high bonus digit: 0 base, +4 for a second smash (was D) */
  int       smash_twice;        /* 1 when hit hard enough to call smash() twice (was second PUSH HL) */
  int       E_bonus_mid;         /* middle bonus digit, rotated into position when retry_count is set (was E) */
  u8        A_bonus_rotate;      /* bonus digit rotated left 4 bits for the retry_count case (was A) */
  carry = 0;

  if (state->perp_caught_phase > 0)
    return;

  /* Start the chase if required (enables flashing lights, smash bar, sirens,
   * etc.)
   */
  if (state->sighted_flag == 0)
    start_chase(state);

  /* hit_timer is a post-collision cooldown. hazard_hit leaves it positive
   * when the hero has just rammed the perp; pb_set_delay then reloads it with
   * $FC (-4) and it counts up one per frame. While it is negative this
   * function returns immediately, so the perp holds its last lane and speed
   * for four frames after a hit.
   */
  A_hit_timer = IX_perp->hit_timer; // Read IX_perp[7] e.g. $A18F
  if (A_hit_timer == 0)
    goto pb_hit_timer_clear; // cooldown over: run the normal frame
  else if (A_hit_timer > 0)
    goto pb_set_delay; // Jump to set delay if positive
  // Otherwise A is negative.

  /* This line gets hit 4 times when we smash into the perp's car - matching
   * the $FC value it's reset to.
   */
  if (++IX_perp->hit_timer)
    return; // do nothing

  /* IX_perp[7] must be zero to arrive here. We now iterate over all non-perp
   * hazards.
   */
pb_hit_timer_clear:
  // PUSH IY
  C_perp_distance =
      IX_perp->distance; // Read perp's distance (buffer offset) into C
  B_iterations = 5;      // iterations
  IY_hazard    = &state->hazards[1];
  do
  {
    if (IY_hazard->used == HAZARD_USED) // (was RLC) hazard active
      goto pb_ensure_vehicle;

pb_find_unused_hazard_continue:
    IY_hazard++; // Move to next hazard
  }
  while (--B_iterations > 0);
  // POP IY

  goto pb_check_changing_lane_flag;

pb_ensure_vehicle:
  // It's $80 for vehicles, 0+ for hazards or $FF if unused
  if ((IY_hazard->hazard_flags & (1 << 7)) ==
      0) // it's not a vehicle, continue to next hazard
    goto pb_find_unused_hazard_continue;

  /* Calculate distance between current hazard-car and the perp. The two arms
   * form one proximity window: the hazard counts as blocking when it sits
   * within two distance units behind the perp or three ahead of it.
   */
  A_distancediff = (u8) (IY_hazard->distance - C_perp_distance);
  if (IY_hazard->distance < C_perp_distance)
  {
    // Otherwise hazard-car is behind perp...
    carry = A_distancediff > (u8) (0xFF - 2); // carry out of ADD A,2
    A_distancediff += 2;
  }
  else
  {
    carry           = A_distancediff < 3; // borrow out of SUB A,3
    A_distancediff -= 3;
  }

  if (!carry) // out of range: hazard too far from perp's distance to matter
    goto pb_find_unused_hazard_continue;

  // compare to perp's lane
  if (IY_hazard->lane_or_perp_dist_hi != IX_perp->current_lane)
    goto pb_find_unused_hazard_continue;

  /* So the lanes match
   * POP IY
   */
  goto pb_random_move_left_or_right;

pb_check_changing_lane_flag:
  /* load "changing lane" flag that appears to be set to 1 when the perp
   * changes lane
   */
  A_changing_lane_flag = state->pb.changing_lane;
  if (A_changing_lane_flag)
    goto pb_check_lane;

  /* Not mid lane-change, so a new one may be started -- but only once the perp
   * is within 7 slots of the player ($A697). Further away than that and $A699
   * skips straight to pb_check_lane, leaving the delay counter below untouched.
   */
  A_dist_lane_gate = IX_perp->distance;
  if (A_dist_lane_gate >= 7)
    goto pb_check_lane;
  carry = 1; // Conv: CP $07 ($A697) leaves carry set here (distance < 7); it
             // survives to the SBC HL,DE at $A6B4 on the fall-through path.

  /* Delay between perp lane changes: pb.lane_change_timer counts down; on
   * zero it resets to perp_lane_change_base + (rng & 31).
   * In-place decrementing counter.
   */
  A_lane_timer = state->pb.lane_change_timer - 1;
  if (A_lane_timer)
    goto pb_update_counter;

  // When it hits zero we pick a random number...
  A_lane_timer = state->stage->perp_lane_change_base + (rng(state) & 31);
  carry = 0; // Conv: carry from ADD A,C ($A6AA); never set for any stage's
             // perp_lane_change_base, so this path subtracts 164 exactly.

pb_update_counter:
  state->pb.lane_change_timer = A_lane_timer;

  /* Turn the road position into a min/max lane pair by stepping down through
   * the road-width bands (164, then 70 per band), the same banding
   * get_spawn_lanes uses. B_min_lane and C_max_lane bound the lane the perp
   * may pick below.
   */

  HL = state->scenedata.road_pos - 164 - carry; // SBC HL,DE ($A6B4) takes carry-in
  B_min_lane = 4; C_max_lane = 4;
  if ((s16) HL < 0) // carried, HL < 164
    goto pb_check_lane_bounds;
  DE          = 70;
  B_min_lane  = 3;
  HL         -= DE;
  if ((s16) HL < 0) // carried, HL < 70
    goto pb_check_lane_bounds;
  B_min_lane = 2; C_max_lane = 3;
  HL -= DE;
  if ((s16) HL < 0) // carried, HL < 70
    goto pb_check_lane_bounds;
  B_min_lane = 1; C_max_lane = 2;
  HL -= DE;
  if ((s16) HL < 0) // carried, HL < 70
    goto pb_check_lane_bounds;
  C_max_lane = 1;

pb_check_lane_bounds:
  A_currlane_bound = IX_perp->current_lane;
  if (A_currlane_bound == C_max_lane)
    goto pb_random_move_left_or_right;
  if (A_currlane_bound != B_min_lane)
    goto pb_check_lane;

pb_random_move_left_or_right:
  C_currentlane = IX_perp->current_lane; // current_lane
  C_newlane = ((s8) rng(state) >= 0) ? C_currentlane + 1 : C_currentlane - 1;

  A_currlane = C_newlane;
  C_delta    = 2; // lane delta
  if (A_currlane != 0)
  {
    /* Lanes are numbered 1..4 (get_spawn_lanes returns that range at $A8A7),
     * and the step above is +/-1, so the new value is 0..5. The two out-of-
     * range results are reflected back inside by +/-2: 0 becomes 2, 5
     * becomes 3.
     */
    if (A_currlane < 5)
      goto pb_set_current_lane;

    // Arrive here if the updated current_lane is >= 5.
    C_delta = -2; // delta -2
  }
  A_currlane += C_delta;

pb_set_current_lane:
  IX_perp->current_lane = A_currlane; // Update current_lane

pb_check_lane:
  BC_spawn_lanes   = get_spawn_lanes(state, IX_perp->distance);
  B_min_spawn_lane = BC_spawn_lanes >> 8; // Conv: added unpacking
  C_max_spawn_lane = BC_spawn_lanes & 0xFF;

  A_currlane = IX_perp->current_lane; // read current_lane
  if (A_currlane >= B_min_spawn_lane)
    goto pb_min_lane_set;

  /* Otherwise the perp needs to move right to stay on the road. The clamp
   * steps two lanes so the perp lands inside the legal band rather than on
   * its boundary, where the next random walk could step straight back out.
   */
  A_currlane            += 2;
  IX_perp->current_lane  = A_currlane;

pb_min_lane_set:
  if (A_currlane <= C_max_spawn_lane)
    goto pb_reread_current_lane;

  // Otherwise the perp needs to move left to stay on the road.

  A_currlane            -= 2; // Move left by two lanes
  IX_perp->current_lane  = A_currlane;

  // current_lane is 1/2/3/4

pb_reread_current_lane:
  A_currlane =
    IX_perp->current_lane; // Re-read current_lane [not convinced this is required]
  HL_tab = &hazard_pos_speed[A_currlane - 1];
  A_horzpos = IX_perp->horz_pos_on_road;
  /* changing_lane is set here and cleared on every path that snaps horz_pos
   * to the table value, so it ends up 1 while the perp is still sliding
   * toward its target column and 0 once it has arrived. The slide is +/-10
   * per frame.
   */
  changing_lane = 1;

  if (A_horzpos == *HL_tab)
    goto pb_set_lane_from_table_2;
  if (A_horzpos < *HL_tab)
    goto pb_check_high;
  A_horzpos -= 10;
  if (A_horzpos < 0) // carried: original position was < 10 ($A725 JR C)
    goto pb_set_lane_from_table_1;

  if (A_horzpos >= *HL_tab)
    goto pb_set_horz_pos;

  // Redundant code path; jump to pb_set_lane_from_table_2 instead.

pb_set_lane_from_table_1:
  changing_lane--; // Decrement 1 to 0 so we're not changing lane
  A_horzpos = *HL_tab;
  goto pb_set_horz_pos;

pb_check_high:
  A_horzpos += 10;
  if (A_horzpos < 10) // carried
    goto pb_set_lane_from_table_2;
  if (A_horzpos < *HL_tab)
    goto pb_set_horz_pos;

pb_set_lane_from_table_2:
  changing_lane--;
  A_horzpos = *HL_tab;

pb_set_horz_pos:
  IX_perp->horz_pos_on_road = A_horzpos;
  state->pb.changing_lane   = changing_lane;
  A_delay                   = state->pb.delay; // load delay counter

  DE_speedmult = 30;  // multiplicand
  HL_speed     = 230; // base speed
  if (A_delay)
    goto pb_bypass;

  // Countdown+rng stuff again... as at $A69B

  // In-place decrementing counter.
  A_counter                = state->pb.approach_timer - 1;
  state->pb.approach_timer = A_counter;
  if (A_counter)
    goto pb_close_range;

  // When it hits zero we pick a random number...
  A_delay = state->stage->perp_approach_base + (rng(state) & 0xF);

  state->pb.approach_timer = A_delay;
  A_delay                  = 10; // reset the delay loop

  // Count down outer delay loop.
pb_bypass:
  state->pb.delay = --A_delay;
  if (A_delay == 0) // $A766 JR Z: skip boost only on the frame delay reaches 0
    goto pb_close_range;

  A_distance = IX_perp->distance;
  if (A_distance >= 13)
    goto pb_close_range;

  /* Distance to perp is 12 or less. The perp's speed is raised by 30 for each
   * unit the hero has closed inside 13, so it pulls away hardest just as the
   * hero draws alongside. IX[13] is speed, not a position.
   */

  HL_speed += (13 - A_distance) * DE_speedmult;

pb_close_range:
  A_dist_minus_6 = IX_perp->distance - 6;
  if ((s8) A_dist_minus_6 < 0)
  {
    /* Distance to perp is 5 or less. $A77D-$A781 scales the difference up by
     * 8 and then discards it: nothing reads A before the next store and
     * ADD HL,DE does not consume flags, so the calculation is dead in the
     * original. Only the flat +30 below has any effect. Kept for fidelity.
     */
    A_dist_minus_6  = (A_dist_minus_6 + 5) * 8;
    HL_speed       += DE_speedmult;
  }
  IX_perp->speed = HL_speed;
  return;

pb_set_delay:
  IX_perp->hit_timer = -4; // $FC
  carry = A_hit_timer < 3; // carry from CP $03, saved by PUSH AF before the SUB
  // PUSH AF // A_hit_timer
  if (A_hit_timer >= 3)
    A_hit_timer -= 3;

  Adash_threshold = (state->boost == 0) ? 200 : 230;
  scenery_hit(state, A_hit_timer, Adash_threshold);

  state->ahc.crash_speed_threshold += 40;

  D_bonus_hi = 0; // Zero bonus high digit

  smash_twice = 0;

  // POP AF  Restore A_hit_timer which holds IX_perp[7] and flags from earlier
  if (!carry || A_hit_timer == 2)
    goto pb_add_stage_bonus;

  smash_twice = 1; /* was PUSH HL -- Put another call to smash on the stack */

  D_bonus_hi = 4; // Set bonus high digit to 4
pb_add_stage_bonus:
  D_bonus_hi  += state->wanted_stage_number;
  E_bonus_mid  = 0;
  if (state->retry_count)
  {
    A_bonus_rotate = D_bonus_hi;
    D_bonus_hi = E_bonus_mid;
    A_bonus_rotate = (A_bonus_rotate << 4) | (A_bonus_rotate >> 4); /* RLC x4: swap nibbles */
    E_bonus_mid = A_bonus_rotate;
  }
  add_bonus(state, 0, D_bonus_hi, E_bonus_mid);
  state->pb.delay = 5; // set delay counter to 5 turns
  start_chatter(state, 5, &chatterblk_raymond_smash[0]);
  start_sfx(state, EFFECT_CAR_HIT, 1); /* priority 1 */ /* tail call */

  smash(state); // Conv: Direct call rather than stack push
  if (smash_twice)
    smash(state);
}

/**
 * $A7F3: spawn_cars
 *
 * Spawns a new traffic car into an empty hazard slot each time the inline
 * self-modifying counter sc_spawn_counter reaches zero.
 *
 * Skips spawning if perp_caught_phase or dont_spawn_cars are set, or if
 * allow_spawning is zero. On each call sc_spawn_counter is decremented by
 * allow_spawning (1 or 2); when it fires, a new delay is drawn from
 * car_spawn_delay plus a random 0–15 jitter (with an extra +25 when the perp
 * has been sighted).
 *
 * It then walks the five non-perp hazard slots looking for an unused one. If
 * three or more vehicles are already active it aborts. Otherwise it copies
 * hazard_template into the free slot, picks a random lane clamped to the road
 * bounds, sets the initial horizontal position and speed from hazard_pos_speed,
 * and assigns a random car bitmap (avoiding the perp lookalike when sighted).
 */
static void spawn_cars(chqstate_t *state)
{
  // clang-format off
  /** $A623: hazard_template */
  static const hazard_t hazard_template = {
    HAZARD_USED,
    21, // distance
    0,
    0,
    0,
    0,
    0,
    0,
    { 0x28, NULL },
    hazard_handler,
    0, // speed
    0x80, // hazard_flags = spawned vehicle
    0,
    0,
    0,
    0
  };
  // clang-format on

  int       allow_spawning;     /* allow_spawning flag: 0=disabled, 1/2=normal/fast (was A) */
  int       random_extra_delay; /* random 0–15 jitter added to spawn delay (was C) */
  int       spawn_delay;        /* total spawn delay: base + sighted boost + jitter (was A) */
  int       iterations;         /* hazard slot loop counter: 5 iterations (was B) */
  int       cars_seen;          /* bitmask: one bit set per active vehicle seen in the loop (was C) */
  hazard_t *hazard;             /* pointer to the hazard slot under examination (was IX) */
  int       spawn_lanes;        /* packed return from get_spawn_lanes: high byte=min, low=max (was BC) */
  u8        min_lane;           /* minimum spawn lane, unpacked from spawn_lanes (was B) */
  int       max_lane;           /* maximum spawn lane, unpacked from spawn_lanes (was C) */
  int       new_lane;           /* randomly chosen spawn lane, clamped to min..max (was A) */
  const u8 *phazard_pos_speed;  /* pointer into hazard_pos_speed for the chosen lane (was HL) */
  int       bitmap_index;       /* random even index 0–6 selecting the car bitmap pair (was C) */

  /* Return without spawning anything if perp_caught_phase is non-zero or the
   * dont_spawn_cars flag is set.
   */
  if (state->perp_caught_phase > PERPCAUGHTPHASE_NONE || state->dont_spawn_cars)
    return;

  // Return without spawning anything if allow_spawning is zero.
  allow_spawning = state->allow_spawning;
  if (allow_spawning == 0)
    return;

  /* Reduce inline spawn delay counter by the value of allow_spawning (1 or 2
   * here).
   */
  state->sc_spawn_counter -= allow_spawning;
  if (state->sc_spawn_counter > allow_spawning)
    return;

  random_extra_delay = rng(state) & 0x0F;

  spawn_delay = state->stage->car_spawn_delay;
  if (state->sighted_flag)
    // Perp was sighted so increase the spawn delay by 25.
    spawn_delay += 25;
  spawn_delay             += random_extra_delay;
  state->sc_spawn_counter  = spawn_delay;

  // Now walk the hazards array to find an unused slot.
  iterations = 5;
  cars_seen = 0;  // one bit is set each time a car is seen
  hazard     = &state->hazards[1];
  do
  {
    if (hazard->used == HAZARD_UNUSED)
      goto fill_in;
    if (hazard->hazard_flags & (1 << 7)) // top bit is set for vehicles
      cars_seen = (cars_seen << 1) | 1;
    hazard++;
  }
  while (--iterations > 0);
  return;

fill_in:
  // Don't spawn if there are three or more cars already spawned.
  if (cars_seen & (1 << 2))
    return;

  // Copy template hazard to unused slot.
  memcpy(hazard, &hazard_template, sizeof(hazard_template));

  // Select a random lane in which to spawn the hazard.
  spawn_lanes = get_spawn_lanes(state, 20);
  min_lane    = spawn_lanes >> 8;
  max_lane    = spawn_lanes & 0xFF;

  new_lane = rng(state) & 3;

  // Clamp new lane to valid range.
  new_lane += min_lane;
  if (new_lane > max_lane)
    new_lane = max_lane;

  hazard->lane_or_perp_dist_hi = new_lane;
  hazard->current_lane                = new_lane;

  // Copy hazard_pos_speed values to hazard position and speed.
  phazard_pos_speed        = &hazard_pos_speed[new_lane - 1];
  hazard->horz_pos_on_road = phazard_pos_speed[0];
  hazard->speed            = phazard_pos_speed[state->sighted_flag ? 8 : 4];

  // Now pick a random car bitmap to show.
  bitmap_index = rng(state) & 6;
  /* If we've sighted the perp then don't spawn any generic cars (offset 6)
   * since they look just like the perp's. Instead use offset 4.
   */
  if (state->sighted_flag && bitmap_index == 6)
    bitmap_index -= 2; // 6 -> 4

  hazard->hittable.bitmaps = state->stage->bitmaps_vehicles[bitmap_index / 2];
}

/**
 * $A89C: get_spawn_lanes
 *
 * Reads the lanes byte from the road buffer at the given offset and returns the
 * min/max lane pair valid for car spawning at that position.
 *
 * The return value is a packed u16: high byte = min lane, low byte = max lane.
 * Possible returns: $0104 — four-lane road (or dirt track / fork): lanes 1–4
 * $0103 — three-lane road or tunnel: lanes 1–3 $0204 — three-lane road,
 * right-biased: lanes 2–4 $0102 — two-lane road, left-biased: lanes 1–2 $0304 —
 * two-lane road, right-biased: lanes 3–4
 *
 * \param[in] extra Road buffer offset added to the base index when reading the
 *                  lane byte. (was C)
 * \return          Packed min/max lane pair (high byte = min, low byte = max).
 */
static u16 get_spawn_lanes(chqstate_t *state, int extra)
{
  u8 *roadbuf;     /* pointer into road buffer lanes data at the queried offset (was HL) */
  u8  lanes;       /* raw lanes byte read from road buffer (was A) */
  int lanes_copy;  /* preserved copy of lanes before masking to $C1 (was E) */
  int carry;       /* carry from SLA of masked lanes byte (carry) */

  roadbuf = ROADBUF_FWD2PTR(ROADBUF_LANES_OFFSET + 2 + extra);
  lanes   = *roadbuf;
  if (lanes == MAP_LANES_4_VAL) // 0
    return 0x0104;
  lanes_copy = lanes;
  lanes &= MAP_LANES_DIRTTRACK_VAL; // mask keeps bits 7,6,0; both DIRTTRACK and FORKED survive
  if (lanes == MAP_LANES_DIRTTRACK_VAL) // dirt track or forked road: treat as 4-lane
    return 0x0104;
  if (lanes == MAP_LANES_TUNNEL_VAL) // tunnel (masked: entry/exit/body all reduce to this)
    return 0x0103;
  lanes = lanes_copy & 0x82;
  carry = lanes & (1 << 7), lanes <<= 1;
  if (carry)
  {
    if (lanes)
      return 0x0204;
    else
      return 0x0103;
  }
  else
  {
    if (lanes == 0) // note: swapped vs above
      return 0x0102;
    else
      return 0x0304;
  }
}

/**
 * $A8CD: hazard_handler
 *
 * Updates one traffic hazard slot each frame: clamps its lane to the current
 * road bounds, slides its horizontal position toward the target and handles a
 * collision with the hero car.
 *
 * If perp_caught_phase or dont_spawn_cars are set the hazard is pushed
 * off-screen by setting its speed word to $01FF.
 *
 * Lane clamping: get_spawn_lanes is called for the hazard's current road
 * position. If the hazard's assigned lane (lane_or_perp_dist_hi) falls
 * outside the returned min/max range, current_lane is clamped. When
 * current_lane differs from the assigned lane the function slides horz_pos ±5
 * per frame toward the target column in hazard_pos_speed; on arrival the
 * assigned lane is updated to match.
 *
 * Hit detection: if hit_timer is non-zero (set by the collision engine), the
 * hazard is marked unused, the overtake bonus is cleared and scenery_hit is
 * called to apply the crash penalty.
 *
 * \param[in,out] IX_hazard Hazard slot to update. (was IX)
 */
void hazard_handler(chqstate_t *state, hazard_t *IX_hazard)
{
  int       spawn_lanes;        /* packed return from get_spawn_lanes: high byte=min, low byte=max (was BC) */
  u8        min_lane;           /* minimum valid lane for this hazard's road position (was B) */
  int       max_lane;           /* maximum valid lane for this hazard's road position (was C) */
  int       lane;               /* hazard's assigned lane from lane_or_perp_dist_hi (was A) */
  int       current_lane;       /* hazard's current_lane after clamping to road bounds (was A) */
  int       carry;              /* current_lane < lane, selects left/right slide direction (carry) */
  const u8 *phazard_pos_speed;  /* pointer into hazard_pos_speed for the target lane column (was HL) */
  int       horz_pos;           /* hazard's horizontal position, slid ±5 toward target each frame (was A) */
  int       hit_timer;          /* hit_timer from hazard slot; non-zero triggers a crash (was A) */

  if (state->perp_caught_phase != 0 || state->dont_spawn_cars != 0)
    IX_hazard->speed = 0x1FF;

  spawn_lanes = get_spawn_lanes(state, IX_hazard->distance);
  min_lane    = spawn_lanes >> 8;
  max_lane    = spawn_lanes & 0xFF;

  lane = IX_hazard->lane_or_perp_dist_hi;
  if (lane < min_lane)
    IX_hazard->current_lane = min_lane;
  if (lane > max_lane)
    IX_hazard->current_lane = max_lane;

  current_lane = IX_hazard->current_lane;
  if (current_lane != IX_hazard->lane_or_perp_dist_hi)
  {
    /* $A8FB CP (IX+$11) borrow, carried through the RL/RR B round trip
     * ($A900-$A90B); min_lane itself is never read again, so the round
     * trip collapses to the comparison it was shuttling.
     */
    carry             = current_lane < lane;
    phazard_pos_speed = &hazard_pos_speed[current_lane - 1];
    horz_pos          = IX_hazard->horz_pos_on_road;
    if (carry)
    {
      horz_pos -= 5;
      if (horz_pos < *phazard_pos_speed)
      {
        horz_pos                        = *phazard_pos_speed;
        IX_hazard->lane_or_perp_dist_hi = current_lane;
      }
    }
    else
    {
      horz_pos += 5;
      if (horz_pos >= *phazard_pos_speed)
      {
        horz_pos                        = *phazard_pos_speed;
        IX_hazard->lane_or_perp_dist_hi = current_lane;
      }
    }

    IX_hazard->horz_pos_on_road = horz_pos;
  }

  hit_timer = IX_hazard->hit_timer;
  if (hit_timer == 0)
    return;

  IX_hazard->hit_timer = 0;

  if (state->ahc.crashed_flag)
    return; // already crashed

  IX_hazard->used           = HAZARD_UNUSED;
  state->overtake_bonus_bcd = 0;

  if (hit_timer >= 3)
    hit_timer -= 3;

  // Crashed
  scenery_hit(state, hit_timer, 0x96);
  start_chatter(state, 3, &chatterblk_raymond_random_yelps[0]);
  start_sfx(state, EFFECT_CAR_HIT, 2); /* priority 2 */ /* tail call */
}

/**
 * $A955: choose_dirt_and_stones
 *
 * Initialises one stone or dirt particle entry per frame on dirt-track
 * sections. Returns immediately unless on_dirt_track and allow_spawning are
 * both non-zero.
 *
 * A random byte from rng() determines the particle type: non-negative gives 1
 * (stone), negative gives 2 (dirt). A second random byte provides the
 * horizontal position. Both are written to the $ED28 particle table and the
 * three SM flags driving layout_dirt_and_stones and draw_dirt_and_stones are set
 * to 1.
 */
static void choose_dirt_and_stones(chqstate_t *state)
{
  u8 *table;  /* byte pointer into the $ED28 particle table: [0]=type, [1]=position (was DE) */

  if (state->on_dirt_track == 0 || state->allow_spawning == 0)
    return;

  /* Conv: byte offset 0x28 into the $ED00 page = $ED28, the first particle
   * table entry: [0]=type, [1]=position.
   */
  table = (u8 *) state->xpos.fork_right + 0x28;
  table[0] = ((s8) rng(state) >= 0) ? 1 : 2; // choose stone or dirt
  table[1] = rng(state); // choose random position
  state->ldas_enabled = 1;
  state->rm.scroll_dirt_particles = 1;
  state->ddas.enabled             = 1;
}

/**
 * $A97E: layout_dirt_and_stones
 *
 * Computes screen x-positions for up to 20 stone/dirt particles each frame.
 * Returns immediately if the ldas_enabled SM flag is zero.
 *
 * The function walks the $ED28 particle table in 4-byte entries: type byte,
 * position byte then a result word. For each entry whose type byte is non-zero
 * it reads the road left and right edge words at the object's road position
 * and multiplies the position byte by the road width using an 8-bit
 * shift-and-add loop. The x-position, left edge + (position * width) / 256, is
 * written back into the entry word for draw_dirt_and_stones to render.
 *
 * When the pass completes with a zero total (all entries were zero), the three
 * SM flags ldas_enabled, rm.scroll_dirt_particles and ddas.enabled are
 * cleared.
 */
static void layout_dirt_and_stones(chqstate_t *state)
{
  const u8 *obj_pos;           /* pointer walking object_positions backward from index 18 (was IY) */
  int       iterations;        /* outer loop counter: 20 table entries (was B) */
  int       total;             /* count of non-zero particle entries processed this call (was C) */
  u8       *particle;          /* byte pointer walking the $ED28 particle table (was HL) */
  u8        pos;               /* particle position byte: fraction of the road width (was A) */
  u8        Ldash;             /* ~(IY[1] * 2): byte index into the road edge tables, always odd (was L') */
  int       DEdash_left_edge;  /* left road edge word; stays live for the POP at $A9D2 (was DE') */
  int       HLdash_right_edge; /* right road edge word (was HL') */
  int       DEdash_width;      /* road width: right edge minus left edge (was DE' after SBC and EX) */
  u16       result;            /* multiply accumulator, zeroed for each particle (was HL') */
  int       carry;             /* carry linking RLA, ADD HL,HL and RRA in the multiply (carry) */
  int       iterations2;       /* multiply loop counter: 8 iterations (was B') */
  int       Cdash;             /* product high byte recovered by RRA (was C') */

  if (state->ldas_enabled == 0)
    return;

  obj_pos    = &state->object_positions[18];
  iterations = 20;
  total      = 0;
  particle = (u8 *) state->xpos.fork_right + 0x28; // $ED28
  do
  {
    if (*particle++)
      goto ldas_do_work;
    particle += 3;
ldas_loop1_continue:
    obj_pos--;
  }
  while (--iterations > 0);

  if (total == 0)
  {
    state->ldas_enabled             = 0;
    state->rm.scroll_dirt_particles = 0;
    state->ddas.enabled             = 0;
  }
  return;

ldas_do_work:
  pos = *particle++; /* position byte: the multiplicand */
  total++;

  // EXX - bank ($A9AA)

  // EX AF,AF' - bank A ($A9AB)

  /* Conv: ADD A,A and CPL are 8-bit so Ldash is (255 - 2 * obj_pos[1]) & 0xFF,
   * always odd. Both edge reads are the little-endian word at bytes
   * Ldash-1/Ldash, i.e. word index Ldash / 2.
   */
  Ldash             = (u8) ~(obj_pos[1] * 2);
  DEdash_left_edge  = state->xpos.left[Ldash / 2];
  HLdash_right_edge = state->xpos.right[Ldash / 2];

  // PUSH DE ($A9BE) - DEdash_left_edge stays live for the POP at $A9D2
  DEdash_width = HLdash_right_edge - DEdash_left_edge;
  result       = 0;

  // EX AF,AF' - unbank A ($A9C5); carry arrives clear from AND A at $A98F
  carry = 0;

  // Multiply the position byte by the road width.
  iterations2 = 8;
  do
  {
    RL(pos);
    if (carry)
      result += DEdash_width;
    carry = (result >> 15) & 1; /* ADD HL,HL carry out; feeds the next RLA and the final RRA */
    result <<= 1;
  }
  while (--iterations2 > 0);

  pos = result >> 8;
  RR(pos);           /* halve the doubled product; carry restores its top bit */
  Cdash = pos;

  // POP HL ($A9D2) - retrieve the left edge pushed at $A9BE
  result = (u16) (DEdash_left_edge + Cdash); /* B is zero after DJNZ */

  // PUSH HL / EXX / POP DE ($A9D4-$A9D6)

  particle[0]  = result & 0xFF; /* little-endian x-position word */
  particle[1]  = result >> 8;
  particle    += 2;

  goto ldas_loop1_continue;
}

/**
 * $A9DE: draw_dirt_and_stones
 *
 * Renders one stone or dirt particle per frame using position data written by
 * layout_dirt_and_stones. Returns immediately if the ddas.enabled SM flag is
 * zero.
 *
 * On each call it reads the current entry from ddas_particle_ptr. If the type
 * byte is zero the slot is inactive and the pointer advances past it. Otherwise
 * it selects stones_lods or dust_lods based on the type byte, clamps
 * [B_iterations] to 10, halves it as a LOD index and dispatches to
 * draw_object_left/right_width_entrypt with the computed x-position.
 *
 * \param[in] B_iterations Distance-based counter; clamped to 10 for LOD
 *                         selection. (was B)
 * \param[in] IY_height    Pointer into the height table. (was IY)
 */
static void draw_dirt_and_stones(chqstate_t *state,
                                 int         B_iterations,
                                 const u8   *IY_height)
{
  u8              *HL_particle;               /* byte pointer into the $ED28 table via ddas_particle_ptr (was HL) */
  u8               A_type;                    /* type byte: 1=stone, 2=dirt (was A) */
  const bitmap_t (*DEbitmaps)[SPRITE_FRAMES]; /* bitmap LOD array: stones_lods or dust_lods (was DE) */
  int              C_x;                       /* x-position low byte from the particle table (was C) */
  int              A_x;                       /* x-position byte, low then high (was A) */
  const bitmap_t  *HL_bitmap;                 /* selected bitmap frame for the current LOD level (was HL) */
  int              E_width;                   /* pixel width of selected bitmap: width_bytes * 8 (was E) */
  int              saved_A;                   /* banked x-position high byte; sign selects the draw path (was A') */
  int              A_iterations;              /* (was A) */
  int              A_width_bytes;             /* A_x + E_width once past the edge check: available draw width (was A) */

  if (state->ddas.enabled == 0)
    return;

  HL_particle  = state->ddas.particle; // table ptr
  A_type = *HL_particle;  /* type byte */
  HL_particle += 2;                    /* skip the type and position bytes */
  if (A_type)
    goto ddas_bitmaps;

  HL_particle += 2;  /* skip the unused x-position word */
  state->ddas.particle  = HL_particle;
  return;

ddas_bitmaps:
  DEbitmaps = state->stage->bitmaps_stones;
  if (--A_type)
    DEbitmaps = state->stage->bitmaps_dust;

  C_x = *HL_particle++; /* x-position low byte */
  A_x = *HL_particle++; /* x-position high byte */
  // EX AF,AF' -- bank the x-position high byte ($A9FF)
  saved_A = (s8) A_x; /* Conv: JP M at $AA26 tests bit 7 so sign-extend */
  state->ddas.particle = HL_particle;
  state->doc.col_pos   = 0;
  // H = 0;
  A_iterations = B_iterations - 1;
  if (A_iterations > 10)
    A_iterations = 10;

  A_iterations >>= 1;
  /* Conv: $AA13-$AA19: L = A * 7; ADD HL,DE — each LOD entry is 7 bytes, so
   * this selects the A-th bitmap_t within the single table. DEbitmaps[A]
   * would step A whole 6-entry tables (A*6 bitmap_t) and read out of bounds.
   */
  HL_bitmap = &(*DEbitmaps)[A_iterations];
  E_width   = HL_bitmap->width_bytes * 8;

  // EX AF,AF' -- unbank A' (table byte 3) into A ($AA21)
  A_x = C_x;
  C_x = 0;
  if (saved_A >= 0)
  {
    if (saved_A)
      return;

    // So it's zero
    if (A_x >= 128)
    {
      draw_object_right_width_entrypt(state, A_x, HL_bitmap,
                                      IY_height); /* tail call */
    }
    else
    {
      A_width_bytes = A_x + E_width;
      draw_object_left_width_entrypt(state, A_width_bytes, HL_bitmap,
                                     IY_height); /* tail call */
    }
  }
  else
  {
    if (A_x + E_width <= 255) /* fully off-screen when the add doesn't overflow */
      return;

    A_width_bytes = A_x + E_width; /* Conv: wraps as the Z80 ADD does */
    draw_object_left_width_entrypt(state, A_width_bytes, HL_bitmap,
                                   IY_height);  /* tail call */
  }
}

/**
 * $AA38: draw_helicopter
 *
 * Renders the helicopter sprite at the current frame. Returns immediately
 * unless [B_iterations] equals 3, the only distance at which the helicopter is
 * visible.
 *
 * The rotor animation position is derived by multiplying the top three bits of
 * fast_counter by the height delta object_positions[B_iterations] −
 * object_positions[B_iterations − 1], using an 8-bit shift-and-add loop. The
 * high byte of the result, halved, becomes dheli.rotor_pos. The body
 * y-offset is computed from dheli.vert_base minus
 * object_positions[B_iterations − 1].
 *
 * Conv: the original reads these two bytes via IY+$4E/IY+$4F, where IY is the
 *       same pointer draw_scene_objects walks down through height_table ($E300
 *       + B_iterations). Because the Z80 address space is flat, those two
 *       offsets actually land past height_table, past clamped_heights, past
 *       horizon_attr and one unused byte, inside the separate 21-byte
 *       object_positions buffer at $E34F (see layout_objects, $A579) —
 *       specifically at object_positions[B_iterations − 1] and
 *       object_positions[B_iterations]. A literal port that kept indexing off
 *       the height_table pointer would read 78 and 79 bytes past a 32-byte C
 *       array instead.
 *
 * Five body parts are drawn in a loop via draw_helicopter_part, followed by a
 * sixth rotor entry drawn separately using the self-modified rotor position.
 *
 * \param[in] B_distance Distance counter; must equal 3 to render. (was B)
 * \param[in] IY_height  Pointer into the height table, passed through to
 *                       draw_helicopter_part for object plotting. (was IY)
 */
static void draw_helicopter(chqstate_t *state, int B_distance, u8 *IY_height)
{
  int                        carry;         /* carry from RLA in the rotor multiply loop (carry) */
  int                        diff;          /* object_positions height delta, multiply operand (was DE) */
  u16                        total;         /* shift-and-add multiply accumulator (was HL) */
  u8                         fast_counter;  /* top three bits of fast_counter, shifted through multiply (was A) */
  int                        B_iterations2; /* loop counter: 8 for multiply, 5 for body-part draw (was B) */
  u8                         A_total;       /* high byte of multiply result, halved for rotor position (was A) */
  int                        frame;         /* animation frame index: anim_counter bit 0 selects bitmap set (was A) */
  const heli_part_ptr_t     *heliframes;    /* pointer to current 6-entry table of part pointers (was HL) */
  const heli_bitmap_t       *helipart;      /* body part block: y_offset + bitmap_x bitmap (was DE) */
  const heli_bitmap_xonly_t *helirotor;     /* rotor block: bare bitmap_x bitmap, no y_offset (was DE) */

  carry = 0;

  if (B_distance != 3)
    return;

  if (state->stage->addrof_helicopter_frames[0] == NULL)
    return;

  /* Conv: see prologue for the IY+$4E/IY+$4F addressing. $AA42-$AA46 widens
   * the SUB result into DE as an *unsigned* byte (LD D,$00), so the delta is
   * truncated to match. object_positions holds a prefix sum stored in u8, so
   * a wrap between these two slots would make a plain int subtraction go
   * negative and feed the multiply below an operand the Z80 never sees.
   * Instrumenting the test suite showed slots 2 and 3 sit early enough in the
   * sum that they do not wrap in practice (sampled at 41 and 50), so this is
   * fidelity to the Z80 rather than a fix for observed behaviour.
   */
  diff = (u8) (state->object_positions[B_distance] -
                       state->object_positions[B_distance - 1]);
  total         = 0;
  fast_counter  = state->fast_counter & 0xE0;
  B_iterations2 = 8;
  // Multiplier
  do
  {
    RL(fast_counter);
    if (carry)
      total += diff;
    total <<= 1;
  }
  while (--B_iterations2 > 0);

  A_total = total >> 8;
  /* $AA56 RRA rotates in the carry left by the loop's final ADD HL,HL, i.e.
   * bit 15 of the product before that last doubling. The loop computes
   * diff * (fast_counter & $E0), so that value is at most 255 * 7 * 16 =
   * 28560 and its bit 15 is always clear -- the rotate is therefore always a
   * plain halve, undoing the extra doubling the 8-iteration loop performs on
   * a 3-bit multiplier. C reaches the same place from the other direction:
   * total <<= 1 does not touch [carry], so [carry] still holds the last bit
   * shifted out of fast_counter, which is likewise always 0 by this point.
   */
  RR(A_total);
  state->dheli.rotor_pos = A_total;

  state->dheli.y_offset =
      state->dheli.vert_base - state->object_positions[B_distance - 1];

  B_iterations2 = 5;                       // iterations (draw first five)
  frame         = state->anim_counter & 1; // heli frame

  heliframes = state->stage->addrof_helicopter_frames[frame];

  /* Conv: the table is six 16-bit pointers to per-part blocks (HL advances 2
   * bytes per part; pitfall #29), not six consecutive heli_bitmap_t structs.
   * Parts 1-5 are heli_bitmap_t (y_offset + bitmap_x); part 6 (rotor, $AA86) is
   * a bare heli_bitmap_xonly_t with no y_offset byte, so it is read via a
   * separate pointer type after the loop.
   */
  do
  {
    helipart = (*heliframes++).part;
    draw_helicopter_part(state, helipart->y_offset + state->dheli.y_offset,
                        &helipart->bitmap_x, IY_height);
  }
  while (--B_iterations2 > 0);

  helirotor = (*heliframes).rotor;
  // A = 0; // an apparently useless op
  draw_helicopter_part(state, state->dheli.rotor_pos, helirotor, IY_height);
}

/**
 * $AA94: Draw one helicopter body part or its rotor
 *
 * Computes the on-screen column from [A_col_pos] plus the current helicopter
 * screen position, and the draw width from the part's bitmap width plus the
 * low byte of that column. Dispatches to the left- or right-edge stretchy
 * object entry point depending on which side of the screen the part falls,
 * matching draw_object_common's clipping logic.
 *
 * \param[in] A_col_pos      Column offset of this part from the helicopter's
 *                           centre (negated and stored to doc.col_pos). (was A)
 * \param[in] DE_innerbitmap Part bitmap block (x-offset + bitmap, or bare
 *                           bitmap for the rotor). (was DE)
 * \param[in] IY_height      Pointer into the height table, forwarded to the
 *                           stretchy-object draw routines. (was IY)
 */
static void draw_helicopter_part(chqstate_t                *state,
                                 int                        A_col_pos,
                                 const heli_bitmap_xonly_t *DE_innerbitmap,
                                 const u8                  *IY_height)
{
  int             carry;
  int             BC_helipos; /* was BC */
  int             screen_pos; /* was HL/DE */
  const bitmap_t *HL_bitmap;   /* was HL */
  int             B_width;     /* was B */
  int             A_top;       /* was A */
  u8              A_bot;       /* was A; Conv: u8 so += wraps mod 256 like the Z80 ADD A,B */
  int             C;          /* was C */
  u8              A_width_bytes; /* A_bot + B_width once past the edge check: available draw width (was A) */

  BC_helipos         = state->helicopter_x;
  state->doc.col_pos = -A_col_pos; // in draw_object_common

  screen_pos = DE_innerbitmap->x_offset + BC_helipos;

  HL_bitmap  = &DE_innerbitmap->bm; // Conv: Ops shuffled a bit

  B_width = HL_bitmap->width_bytes * 8;
  A_top   = screen_pos >> 8;
  // AND A_top  set flags here
  A_bot = screen_pos & 0xFF;
  C     = 0; // can't see what's using this
  NOT_USED(C);
  if (A_top >= 0)
  {
    if (A_top != 0)
      return;

    /* $AAB8 is CP $80 / JP NC, an unsigned "at or above 128" test, which this
     * mirrors literally. The sign test in this function is the separate JP M
     * on D at $AAB4 above; this one selects the right-hand clipping entry
     * point for a part whose x position starts in the right half.
     */
    if (A_bot >= 0x80)
    {
      draw_object_right_width_entrypt(state, A_bot, HL_bitmap,
                                           IY_height); /* tail call */
    }
    else
    {
      A_width_bytes = A_bot + B_width;
      draw_object_left_width_entrypt(state, A_width_bytes, HL_bitmap,
                                          IY_height); /* tail call */
    }
  }
  else
  {
    carry         = (A_bot + B_width) > 255;
    A_width_bytes = A_bot + B_width; /* Conv: wraps as the Z80 ADD does */
    if (!carry)
      return;

    draw_object_left_width_entrypt(state, A_width_bytes, HL_bitmap,
                                        IY_height); /* tail call */
  }
}

/**
 * $AAC6: move_helicopter
 *
 * Advances the helicopter's position and animation each frame. Returns
 * immediately if helicopter_control is zero.
 *
 * The vertical position (mh.height) descends by 2 pixels per frame toward 97.
 * The animation frame cycles 0–3; when it wraps back to 0 the horizontal swing
 * direction is negated. The direction value accumulates into mh.offset which,
 * added to height, gives dheli.vert_base for the draw function.
 *
 * The horizontal screen position helicopter_x is updated by adding the road_pos
 * delta since the last frame. The result is then stepped 8 pixels per frame
 * toward mh.centre_y (normally 112, the screen centre; drive_helicopter
 * redirects it to −56 to fly the helicopter off-screen during the exit
 * sequence), clamping when it would overshoot.
 */
static void move_helicopter(chqstate_t *state)
{
  int height;      /* helicopter height SM field, descending toward 97 each frame (was A, then C) */
  int direction;   /* horizontal swing direction: +1 or −1, negated each anim cycle (was A) */
  int offset;      /* accumulated swing offset, added to height for dheli.vert_base (was A) */
  int helipos;     /* horizontal position: helicopter_x adjusted by road_pos delta (was HL) */
  int centre;      /* screen centre column target for helipos: mh.centre_y (was DE) */
  int newhelipos;  /* updated helipos after one 8-pixel step toward centre (was HL) */

  if (state->helicopter_control == 0)
    return;

  // Helicopter descends while moving to height 97 (smaller = lower).
  height = state->mh.height;
  if (height != 97)
    height -= 2;
  state->mh.height = height;

  // Animate
  state->mh.anim_frame = (state->mh.anim_frame + 1) & 3;

  // Switch direction at the end of each cycle
  direction = state->mh.direction;
  if (state->mh.anim_frame == 0)
    direction = -direction;
  state->mh.direction = direction;

  offset           = direction + state->mh.offset;
  state->mh.offset = offset;

  state->dheli.vert_base = offset + height;

  helipos = state->scenedata.road_pos - state->mh.prev_road_pos; // delta
  state->mh.prev_road_pos = state->scenedata.road_pos;           // update

  helipos += state->helicopter_x;
  centre = state->mh.centre_y; // Conv: SM constant, redirected by drive_helicopter
  if (helipos != centre)
  {
    newhelipos = helipos + (helipos > centre ? -8 : 8);
    if (newhelipos >= centre)
    {
      if (helipos > centre) // note: rechecking earlier calc
        goto set_newpos;
      goto set_centre;
    }
    if (helipos > centre) { // note: rechecking earlier calc
set_centre:
      newhelipos = centre;
    }
  }
  else
  {
    newhelipos = helipos; // Conv: one register in the Z80; copy across the split
  }

set_newpos:
  state->helicopter_x = newhelipos;
}

/**
 * $AB33: drive_helicopter
 *
 * State machine controlling the helicopter event sequence. Returns immediately
 * if helicopter_control is zero.
 *
 * States on entry: 1: redirect mh.centre_y to −56 (off-screen) so
 * move_helicopter flies the helicopter away, and transition to state 2. 2:
 * helicopter departing; waits while helicopter_x is still non-negative
 * (on-screen), then disables the helicopter (state 0) once it has gone
 * negative. 3: helicopter turning left; initialise SM fields, play pilot
 * chatter and set centre_y to 112, transition to state 5. 4: helicopter
 * turning right; same as state 3 with right-turn chatter. 5+: not yet active;
 * return immediately.
 *
 * When the helicopter is enabled, dee.draw_helicopter is set to 1 and the call
 * site at $8FA4 is self-modified to CALL draw_helicopter. When disabled it is
 * patched back to NOPs.
 */
static void drive_helicopter(chqstate_t *state)
{
  int       heli_ctl;      /* helicopter_control value on entry; decremented to dispatch (was A) */
  int       helipos;       /* helicopter_x; sign checked in state 2 (was A, high byte of HL) */
  int       draw_heli;     /* 1 to enable helicopter rendering, 0 to disable (was A) */
  int       new_heli_ctl;  /* new value to write back to helicopter_control (was A) */
  int       HL_centre_y;   /* starting centre_y for mh.centre_y: −56 or 112 (was HL) */
  const u8 *chatterblk;    /* pointer to pilot chatter block for turn-left or turn-right (was HL) */

  heli_ctl = state->helicopter_control;
  if (heli_ctl == 0)
    return;

  if (--heli_ctl == 0) // 1
    goto hc_1;

  if (--heli_ctl) // 3+
    goto hc_pick_direction;

  // Otherwise helicopter_control is 2.

  helipos = state->helicopter_x;
  /* Conv: original tests the high byte of the 16-bit helicopter_x word for
   * zero (RET Z), i.e. waits while helicopter_x is still non-negative and
   * falls through to disable once it has gone negative (flown off-screen).
   */
  if (helipos >= 0)
    return;

  draw_heli    = 0; // false
  new_heli_ctl = 0; // New value for helicopter_control is 0
  goto hc_exit;

hc_1:
  HL_centre_y  = -56;
  new_heli_ctl = 2; // New value for helicopter_control is 2
  goto hc_set_draw;

hc_pick_direction:
  heli_ctl--;

  chatterblk = &chatterblk_pilot_turn_left[0];
  if (heli_ctl)
  {
    if (--heli_ctl)
      return;

    chatterblk = &chatterblk_pilot_turn_right[0];
  }

  state->mh.prev_road_pos = state->scenedata.road_pos;
  state->helicopter_x     = -24;
  state->mh.anim_frame    = 0;
  state->mh.offset        = 0;
  state->mh.direction     = 1;
  start_chatter(state, 15, chatterblk);
  HL_centre_y = 112;
  // Set starting vertical position of the helicopter.
  state->mh.height = 133;
  new_heli_ctl     = 5; // New value for helicopter_control is 5
hc_set_draw:
  state->mh.centre_y = HL_centre_y;
  draw_heli          = 1; // true
hc_exit:
  state->dee.draw_helicopter = draw_heli;
  state->helicopter_control  = new_heli_ctl;
}

/**
 * $AB9A: spawn_hazards
 *
 * Spawns hittable obstacles (barriers or tumbleweeds) into hazard slots based
 * on the road-buffer hazard byte at the current spawning distance. Returns
 * immediately if allow_spawning is zero.
 *
 * The spawning distance is 20 − allow_spawning (18 or 19). If the road-buffer
 * hazard byte at that offset is zero, nothing is spawned.
 *
 * The byte is the map command minus 3 ($C02C), so it reads as: 0 stop, 1/2/3
 * tumbleweeds left/right/both, 4/5/6 barriers left/right/both. A value of 4 or
 * more therefore means "barrier": it selects the heavier hittable variant
 * (index 3) and subtracts 3, folding the barrier codes onto the same 1/2/3
 * placement cases as the tumbleweeds.
 *
 * The remaining value controls count and placement: 1: one obstacle at x=50.
 * 2: one obstacle at x=220. 3: a pair, at x=70/180 for tumbleweeds or x=80/160
 * for barriers — except that barriers become a triple at x=32/86/140 when
 * inhibit_collision_detection is set. That flag is raised at $875C when the
 * perp escapes, and it makes check_hazard_collisions ($AD0D) return
 * immediately, so the triple only ever appears where nothing can be hit.
 */
static void spawn_hazards(chqstate_t *state)
{
  int allow_spawning;     /* allow_spawning flag: 0=disabled, 1/2=normal/fast (was A) */
  int C_distance;         /* spawn distance: 20 − allow_spawning; used as road-buffer offset (was C) */
  u8 *roadbuf;            /* pointer into road buffer at the hazards data offset (was HL) */
  int hazard;             /* hazard type byte from road buffer, dispatches spawn variant (was A) */
  int DE_hittable_offset; /* hittable object table offset: 0=light variant, 3=heavy variant (was DE) */
  int horz_pos;           /* x position for the final (or only) spawned hazard (was B) */

  allow_spawning = state->allow_spawning;
  if (allow_spawning == 0)
    return;

  // Calculate a spawning distance.
  C_distance = 20 - allow_spawning;

  // Point HL at hazards data.
  roadbuf = ROADBUF_FWD2PTR(ROADBUF_HAZARDS_OFFSET + C_distance);

  /* The hazard byte is the map command minus 3, written by $C02C. So 0 is
   * MAP_CMD_STOP_BARRIERS (nothing to spawn), 1/2/3 are the tumbleweed
   * commands left/right/both, and 4/5/6 are the barrier commands left/right/
   * both. Subtracting 3 from the barrier codes below folds them onto the same
   * 1/2/3 placement cases, with the hittable offset carrying the difference.
   */
  hazard = *roadbuf;
  if (hazard == 0)
    return;

  DE_hittable_offset = 0; // index 0: tumbleweed
  if (hazard >= 4)
  {
    DE_hittable_offset  = 3; // index 1, times sizeof(hittable): barrier
    hazard             -= 3;
  }

  horz_pos = 50; // x coord
  if (--hazard == 0)
    goto sh_add_hazards_done; /* 1: one obstacle, left */

  horz_pos = 220;
  if (--hazard == 0)
    goto sh_add_hazards_done; /* 2: one obstacle, right */

  WRAP_ASSIGN(roadbuf, 2, state->roadbuf_start);
  *roadbuf = DE_hittable_offset >> 8; // D is zero

  WRAP_ASSIGN(roadbuf, 2, state->roadbuf_start);
  *roadbuf = DE_hittable_offset >> 8; // D is zero

  hazard = DE_hittable_offset & 0xFF;
  if (hazard != 3)
    goto sh_add_two_tumbleweeds;

  /* Three barriers rather than two whenever collisions are switched off.
   * inhibit_collision_detection is set to $FF at $875C, in the sequence run
   * when the perp escapes, and check_hazard_collisions ($AD0D) returns
   * immediately while it is set. So the three-barrier arrangement below is
   * only ever placed when none of the barriers can be driven into.
   */
  hazard = state->inhibit_collision_detection;
  if (hazard == 0)
    goto sh_add_two_barriers;

  // Flag was set.

  /* Populate hazards with three barriers (e.g. for perp escape screen).
   * Conv: POP HL used in original code to cause
   * spawn_hazards to return when the hazards table is full.
   * We have to specifically check in the C port.
   */
  if (sh_find_free(state, 32, C_distance, DE_hittable_offset)) return;
  if (sh_find_free(state, 86, C_distance, DE_hittable_offset)) return;
  horz_pos = 140;
  goto sh_add_hazards_done;

  // Populate hazards with two barriers (e.g. for dirt track).
sh_add_two_barriers:
  if (sh_find_free(state, 80, C_distance, DE_hittable_offset)) return;
  horz_pos = 160;
  goto sh_add_hazards_done;

  // Populate hazards with two tumbleweeds (e.g. for dirt track).
sh_add_two_tumbleweeds:
  if (sh_find_free(state, 70, C_distance, DE_hittable_offset)) return;
  horz_pos = 180;

sh_add_hazards_done:
  (void) sh_find_free(state, horz_pos, C_distance, DE_hittable_offset);
}

/**
 * $ABF6: Populate the first free hazard slot
 *
 * Scans state->hazards[] for the first unused entry and, if found,
 * initialises it with the given horizontal position, distance and hittable
 * table offset, marking it used. Called by spawn_hazards once per barrier or
 * tumbleweed to be placed.
 *
 * \param[in] B_horz_pos         X coordinate for the new hazard. (was B)
 * \param[in] C_distance         Distance slot for the new hazard. (was C)
 * \param[in] DE_hittable_offset Offset into the hittable table selecting the
 *                               light or heavy variant. (was DE)
 * \return                       Non-zero if no free slot was found (Conv: was
 *                               POP HL, causing spawn_hazards to return early).
 */
static int sh_find_free(chqstate_t *state,
                        int         B_horz_pos,
                        int         C_distance,
                        int         DE_hittable_offset)
{
  int       iterations; /* was B */
  hazard_t *hazard;     /* was HL */
  hazard_t *IX_hazard;  /* was IX */

  iterations = 6;
  hazard     = &state->hazards[0];
  do
  {
    if (hazard->used == HAZARD_UNUSED)
      goto sh_found_free;
    hazard++;
  }
  while (--iterations > 0);
  return 1; // cause an exit (Conv: was POP HL)

sh_found_free:
  IX_hazard = hazard;
  memset(hazard, 0, sizeof(*hazard));
  IX_hazard->hit_handler = hazard_hit;
  // orig sizeof(hittable) is 3
  IX_hazard->hittable          =
      state->stage->addrof_hittable_objects[DE_hittable_offset / 3];
  IX_hazard->horz_pos_on_road = B_horz_pos;
  IX_hazard->distance         = C_distance;
  IX_hazard->used             = HAZARD_USED;
  return 0;
}

/**
 * $AC3C: hazard_hit
 *
 * Hit handler for static road hazards (barriers and tumbleweeds). Registered as
 * the hit_handler function pointer in each hazard slot spawned by
 * spawn_hazards.
 *
 * hazard_flags drives a three-state FSM: 0: first-hit phase. If hit_timer is
 * zero the hit has not yet registered; return immediately. Otherwise look up
 * wobble parameters in wobble_params_by_speed based on hero speed, store them in
 * lane_or_perp_dist_hi and current_lane, scale the approach speed, play
 * EFFECT_HAZARD_HIT and set hazard_flags to 2. 1: wobble complete; return
 * immediately (--flags reaches zero). 2+: wobble animation. Each call advances
 * the hit_wobble index through wobble_amplitudes, decays speed by 1/32, toggles the
 * inverted bit and decrements the current_lane countdown. When it reaches zero,
 * speed and inverted are zeroed and hazard_flags reverts to 1.
 *
 * \param[in,out] IX_hazard Hazard slot that was hit. (was IX)
 */
static void hazard_hit(chqstate_t *state, hazard_t *IX_hazard)
{
  /* $ACDB
   *
   * Per-frame wobble amplitudes: a series of ever-smaller humps, each
   * rising to a peak, falling back and ending in a zero. A hit enters
   * part-way through (see wobble_params_by_speed) and reads one value
   * per frame, so the hazard's shudder decays away to nothing.
   */
  static const u8 wobble_amplitudes[] = {
    0x19, 0x28, 0x32, 0x37, 0x39, 0x37, 0x32, 0x28,
    0x19, 0x00, 0x0F, 0x19, 0x1F, 0x22, 0x24, 0x22,
    0x1F, 0x19, 0x0F, 0x00, 0x0A, 0x10, 0x13, 0x15,
    0x13, 0x10, 0x0A, 0x00, 0x06, 0x09, 0x0B, 0x09,
    0x06, 0x00, 0x02, 0x00, 0x02, 0x00, 0x01, 0x00
  };

  /* $AD03
   *
   * Pairs of (start index into wobble_amplitudes, wobble frame countdown)
   * for five speed brackets, slowest first. Faster hits start earlier in
   * the amplitude table so the wobble is bigger and lasts longer.
   */
  static const u8 wobble_params_by_speed[5 * 2] = {
    0x06, 0x22,
    0x0C, 0x1C,
    0x0E, 0x14,
    0x12, 0x0A,
    0x14, 0x00
  };

  int       A_hazard_flags; /* hazard_flags on entry; drives three-state FSM (was A) */
  int       hit_timer;  /* IX[7]: zero=no hit yet, negative=max-speed hit, positive=normal hit (was A) */
  int       speed;      /* hero car speed at time of impact; 280 when hit_timer is negative (was DE, BC) */
  int       index;      /* speed-derived index into wobble_params_by_speed, two bytes per entry (Conv: added) */
  const u8 *ptable;     /* pointer into wobble_params_by_speed for the current speed bracket (was HL) */
  int       DE_decay;   /* per-frame speed decay: D holds speed>>9, E holds (speed>>5)&$0F (was DE) */
  int       borrow;     /* carry out of the final SRL E, consumed by SBC HL,DE (carry) */

  A_hazard_flags = IX_hazard->hazard_flags;
  if (A_hazard_flags == 0)
  {
    if ((hit_timer = IX_hazard->hit_timer) == 0)
      return;

    // If we arrive here then a hit has occurred.
    speed = (hit_timer >= 0) ? state->speed : 280;

    /* Conv: $AC56-$AC60: RL E/RLA/AND 3 yields (speed >> 7) & 3; RR D puts
     * bit 8 of speed into carry which ADC A,D adds back.
     */
    index  = ((speed >> 7) & 3) + ((speed >> 8) & 1);
    ptable = &wobble_params_by_speed[index * 2];

    IX_hazard->lane_or_perp_dist_hi = ptable[0];
    IX_hazard->current_lane         = ptable[1];

    /* $AC6D-$AC76: SLA C / RL B doubles the retained impact speed, then
     * CP $02 on the high byte clamps anything that reaches 512 back to the
     * perp's base chase speed of 350 ($015E).
     */
    speed *= 2;
    if ((speed >> 8) >= 2)
      speed = SPEED_PERP_CHASE;
    IX_hazard->speed = (IX_hazard->speed & 0xFF00) | (speed &
                      0x00FF); // set bottom byte only (weird)
    if (++IX_hazard->hit_timer)          // hit counter
      IX_hazard->speed = (IX_hazard->speed & 0x00FF) | (speed &
                        0xFF00); // set top byte only
    IX_hazard->distance++;

    start_sfx(state, EFFECT_HAZARD_HIT, 3);

    IX_hazard->hazard_flags = 2;
  }
  else if (A_hazard_flags == 1)
  {
    /* was DEC A */
    return;
  }

  /* Conv: wobble_params_by_speed entry 4 starts the index at 20 with a countdown of 0,
   * which wraps to 255 and marches the index past the 40-byte table. The Z80
   * harmlessly reads whatever follows $ACDB; here we clamp to 0 (the table's
   * settled value) to avoid the out-of-bounds read.
   */
  if (IX_hazard->lane_or_perp_dist_hi < sizeof(wobble_amplitudes))
    IX_hazard->hit_wobble = wobble_amplitudes[IX_hazard->lane_or_perp_dist_hi];
  else
    IX_hazard->hit_wobble = 0;
  IX_hazard->lane_or_perp_dist_hi++;

  /* Conv: $ACAC-$ACB8 is not a plain speed/32. SRL D/RR E shifts the pair
   * right once, then four SRL E shift the low byte alone -- so D retains
   * speed>>9 and E is masked to (speed>>5)&$0F. The last SRL E leaves bit 4
   * of speed in carry, which the following SBC HL,DE subtracts as a borrow.
   */
  DE_decay = (((IX_hazard->speed >> 9) & 0xFF) << 8)
             | ((IX_hazard->speed >> 5) & 0x0F);
  borrow               = (IX_hazard->speed >> 4) & 1;
  IX_hazard->speed    -= DE_decay + borrow;
  IX_hazard->inverted ^= 1; // toggle inverted
  if (--IX_hazard->current_lane == 0)
  {
    IX_hazard->speed        = 0;
    IX_hazard->inverted     = 1;
    IX_hazard->hazard_flags = 1;
  }
}

/**
 * $AD0D: Test every active hazard for a collision with the player car.
 *
 * Walks all 6 hazard slots. Skips any slot whose `used` field is HAZARD_UNUSED
 * (0x00). For active slots the function also skips the deferred-hit state: when
 * `hazard_flags == 0xFF` and the perpendicular distance high byte
 * (`lane_or_perp_dist_hi`) is non-zero the hazard is too far laterally
 * for a hit this frame. Otherwise, if the hazard is within distance 20 and
 * `check_collision` returns a positive result, the slot's `hit_handler` is
 * dispatched (provided `hazard_flags` has not already been set to 0xFF by a
 * prior hit).
 *
 * Conv: Z80 uses `RLC (IX+$00); JR NC` to test bit 7 of `used`; C uses `!=
 *       HAZARD_UNUSED`. Equivalent because `used` is always 0x00 or 0xFF.
 *
 * Conv: Z80 pushes $AD4B (the loop-advance address) before the per-slot checks
 *       so that early `RET`s jump directly to the DJNZ tail; C uses `goto
 *       chc_continue` for the same effect.
 */
static void check_hazard_collisions(chqstate_t *state)
{
  hazard_t *IX_hazard;   /* pointer to current hazard slot under test (was IX) */
  int       B_iterations; /* countdown over 6 hazard slots (was B) */

  if (state->inhibit_collision_detection)
    return;

  IX_hazard    = &state->hazards[0];
  B_iterations = 6;
  do
  {
    if (IX_hazard->used != HAZARD_UNUSED)
    {
      /* $AD26: when hazard_flags == 0xFF the slot is in deferred-hit mode;
       * skip if the perpendicular distance high byte is still non-zero */
      if (IX_hazard->hazard_flags == 0xFF &&
          IX_hazard->lane_or_perp_dist_hi)
        goto chc_continue;

      /* $AD31: skip if distance >= 20 or no collision; dispatch hit handler */
      if (IX_hazard->distance < 20 &&
          check_collision(state, 0, 0, IX_hazard) > 0 &&
          IX_hazard->hazard_flags != 0xFF)
        IX_hazard->hit_handler(state, IX_hazard);
    }

chc_continue:
    IX_hazard++;
  }
  while (--B_iterations > 0);
}

/**
 * $AD51: Test whether the player car has hit a given hazard.
 *
 * Returns 1 (and arms the [hazard]'s hit_timer) if all of the following hold: -
 * hit_timer is zero (no recent hit cooldown) - horz_clip is zero ([hazard]
 * fully on screen) - distance is below the threshold (2 or 3 depending on
 * hazard_flags) - fast_counter sign passes the speed gate for the current
 * distance - horizontal position overlaps the player car's bounding zone
 * ($68..$8F)
 *
 * The hit_timer value written (1, 2, or 4) encodes the hit severity: 1 for a
 * glancing blow at close range, 4 for a dead-centre strike.
 *
 * Conv: Z80 uses D as both the "no-hit" return value (caller sets D=0 before
 *       the CALL) and the collision flag (set to 1 at $AD9D). C separates these
 *       into the [default_retval] parameter and the u8 return value.
 *
 * Conv: Z80 leaves [HL] = (horz_clip<<8)|horz_pos at the point of return, but
 *       the one call site that mattered ($AE7A) discards it --
 *       horz_pos/horz_clip are written by the caller before the CALL, not read
 *       back after -- so the C port has no output parameter.
 *
 * \param[in]     default_retval value returned when no collision (was D).
 * \param[in]     HL             Initial HL; unused within the function body,
 *                               kept for skool traceability of the original
 *                               register (was [HL]).
 * \param[in,out] hazard         Hazard being tested; hit_timer written on hit
 *                               (was IX).
 * \return                       1 on collision, [default_retval] otherwise
 *                               (was D).
 */
static u8 check_collision(chqstate_t *state,
                          int         default_retval,
                          int         HL,
                          hazard_t   *hazard)
{
  int L_horz_pos;  /* hazard horizontal position byte (was L) */
  int H_horz_clip; /* hazard clip flag byte; non-zero means off-screen (was H) */
  int A_flags;     /* hazard_flags + 1; non-zero selects 3-distance threshold (was A) */
  int A_distance;  /* hazard distance; decremented to test range (was A) */
  int C_max_dist;  /* distance threshold: 3 if A_flags != 0, else 2 (was C) */
  int E_hit_timer; /* hit severity: 1 glancing, 2 normal, 4 dead centre (was E) */
  int A_fast_cnt;  /* fast_counter; sign-tested to gate collision at distance 1 (was A) */
  int A_horz_pos;  /* L_horz_pos masked to $F8; used for bounding-box overlap (was A) */

  NOT_USED(HL);

  if (hazard->hit_timer) /* still in hit cooldown */
    return default_retval;

  L_horz_pos  = hazard->horz_pos;
  H_horz_clip = hazard->horz_clip;

  if (H_horz_clip) /* hazard clipped off-screen; no collision */
    return default_retval;

  A_flags    = (u8) (hazard->hazard_flags + 1); /* Conv: truncate to 8 bits so 0xFF wraps to 0, matching Z80 INC A */
  A_distance = hazard->distance;
  C_max_dist = (A_flags != 0) ? 3 : 2;
  if (A_distance >= C_max_dist)
    return default_retval;

  E_hit_timer = 4;
  A_distance--;
  A_fast_cnt = state->fast_counter;
  if (A_distance == 0)
  {
    /* at distance 1, only hit if fast_counter is negative */
    if ((s8) A_fast_cnt < 0)
      E_hit_timer = 1;
  }
  else
  {
    /* at distance > 1, skip collision if fast_counter >= 0 */
    if ((s8) A_fast_cnt >= 0)
      return default_retval;
  }

  // Check horizontal position
  A_horz_pos = L_horz_pos & 0xF8;
  if (A_horz_pos >= 144)
    return default_retval;

  A_horz_pos += hazard->hittable.width;
  if (A_horz_pos < 112)
    return default_retval;

  A_horz_pos -= hazard->hittable.width;
  if (A_horz_pos >= 104)
  {
    E_hit_timer--;
    if (A_horz_pos >= 120)
      E_hit_timer += 2;
  }

  hazard->hit_timer = E_hit_timer;
  return 1;
}

/**
 * $ADA0: advance_hazards
 *
 * Resets n_hazards to zero then walks all six hazard slots, calling
 * advance_hazard for each active slot.
 *
 * advance_hazard advances the hazard's distance, performs perspective
 * projection, inserts it into the depth-sorted draw list and fires its hit
 * handler. The height table pointer passed to it indexes the $E300 buffer.
 */
static void advance_hazards(chqstate_t *state)
{
  const u8 *height_table; /* pointer to state->height_table[0] at $E300 (was IY) */
  hazard_t *hazard;       /* pointer to current hazard slot under examination (was IX) */
  int       iterations;   /* loop counter: 6 hazard slots (was B) */

  state->n_hazards = 0;
  height_table     = &state->height_table[0];
  hazard           = &state->hazards[0];
  iterations       = 6;
  do
  {
    if (hazard->used == HAZARD_USED)
      advance_hazard(state, hazard, height_table); // called with regs banked
    hazard++;
  }
  while (--iterations > 0);
}

/**
 * $ADBE: Advance one hazard and insert it into the depth-sorted draw list.
 *
 * Called for each in-use hazard slot. The function has two phases.
 *
 * Phase 1 — distance advance ($ADBE–$ADFF): Subtracts the hazard's speed
 * (IX[13]/IX[4]) from dist_frac; any borrow increments C_dist. Adds IX[1] to
 * C_dist to get the new total distance. For ordinary hazards (A_flags != 0):
 * retire if C_dist >= 23, else store and fall through to phase 2 if < 20. For
 * the perp-car path (A_flags == 0): the lane counter IX[17] is advanced with
 * wrap at 4 before the distance update; if the lane counter was already zero
 * the function drops into phase 2 immediately.
 *
 * Phase 2 — perspective + draw list ($AE00–$AECE): Two 8-bit
 * shift-and-accumulate multiplies map dist_frac × height-delta to a perspective
 * column, then horz_pos_on_road × road-width to a screen x-position. The result
 * is passed to check_collision ($AE7A), which also updates IX[2]/IX[3]
 * (horz_pos/horz_clip). The hazard is then inserted into the depth-sorted draw
 * list at state->xpos.centre_left. Finally the hit handler is called via
 * the hazard's function pointer.
 *
 * Conv: Z80 uses PUSH IX / POP DE to get IX as a pointer into DE; C stores the
 *       hazard slot index ([IX_hazard] - hazards[0]) instead.
 *
 * Conv: Z80 calls the hit handler via JP (HL) ($AEC8–$AECE); C calls the
 *       function pointer directly.
 *
 * Conv: Z80 LDDR at $AEBA shifts the draw list down by bytes; C uses a
 *       pointer-decrement loop over s16 words.
 *
 * \param[in,out] IX_hazard Hazard slot to advance and render (was IX).
 * \param[in]     IY_base   Base of the height table at $E300 (was IY).
 */
static void advance_hazard(chqstate_t *state,
                           hazard_t   *IX_hazard,
                           const u8   *IY_base)
{
  int       C_dist;       /* distance accumulator; speed borrow + IX[1] (was C) */
  u8        A_old_frac;   /* dist_frac before the speed subtraction, for borrow detection (was A) */
  u8        A_speed_lo;   /* speed low byte subtracted from dist_frac (was A) */
  int       A_flags;      /* IX[15]+1; zero selects perp path, non-zero car path (was A) */
  int       A_lane;       /* IX[17] lane counter; advanced on perp path only (was A) */
  int       zero;         /* Z-flag: A_lane was zero before distance overwrite */
  int       A_dist;       /* new distance value to be written to IX[1] (was A) */
  int       A_fc_inv;     /* ~(fast_counter & $E0); speed gate for overtake check (was A) */
  int       B_flags;      /* IX[15]+1; carry after RL signals overtake bonus (was B) */
  int       carry;        /* Z80 carry/borrow flag */
  const u8 *IY;           /* height table row pointer; IYl = dist offset (was IY) */
  int       C_ht_hi;      /* IY[1]; upper height bound, held across first multiply (was C) */
  int       DE;           /* height delta → xpos.left → road width (was DE) */
  u16       HL_result;    /* 8-bit multiply accumulator (was HL) */
  u8        A_mult;       /* multiplicand for each shift-accumulate loop (was A) */
  int       B_iterations; /* 8-iteration multiply counter; reused for draw-list scan (was B) */
  int       A_persp;      /* perspective column: (HL_result>>8)>>1 from first multiply (was A) */
  int       A_xidx;       /* xpos table index derived from C_ht_hi and A_persp (was A) */
  s16      *HL_table;     /* xpos table and draw-list pointer (was HL) */
  s16       HL;           /* xpos.right value; later hazard screen x-position (was HL) */
  int       A_xresult;    /* xpos offset: (HL_result>>8)>>1 from second multiply (was A) */
  int       hl_carry;     /* ADD HL,HL carry-out, captured for the post-loop RRA (Conv: added) */
  int       D_distance;   /* hazard distance for draw-list depth comparison (was D) */
  int       E_dist_frac;  /* hazard dist_frac for draw-list depth comparison (was E) */
  u8       *HL_n_hazards; /* pointer to state->n_hazards (was HL) */
  int       A_n_hazards;  /* n_hazards count before increment (was A) */
  u16       HL_word0;     /* draw-list record word0: distance | (frac << 8) (Conv: added) */
  int       BC_words;     /* draw-list entries × 2; word count for shift-down (Conv: added) */
  s16      *DE_table;     /* destination pointer during draw-list upward shift (was DE) */
  s16      *HL_start;     /* freed record slot for the new entry (Conv: added) */

  carry = 0;

  /* $ADBE: role of this top byte of speed is uncertain */
  C_dist               = IX_hazard->speed >> 8;
  A_old_frac           = IX_hazard->dist_frac;
  A_speed_lo           = IX_hazard->speed & 0xFF;
  IX_hazard->dist_frac = A_old_frac - A_speed_lo;
  if (A_old_frac < A_speed_lo)
    C_dist++;
  C_dist += IX_hazard->distance;

  A_flags = (u8) (IX_hazard->hazard_flags + 1);
  /* Conv: truncate to 8 bits so 0xFF wraps to 0, matching Z80 INC A */
  if (A_flags == 0)
  {
    /* Perp path: advance lane counter IX[17] */
    A_lane = IX_hazard->lane_or_perp_dist_hi;
    if (C_dist > 255)
    {
      A_lane++;
      if (A_lane >= 4)
      {
        A_lane--;
        C_dist = 0xFF;                  /* $ADE3: cap and mark distance max */
      }
      IX_hazard->lane_or_perp_dist_hi = A_lane;
    }
    zero   = (A_lane == 0);
    A_dist = C_dist;
    if (zero)
      goto ah_store_distance;
    IX_hazard->distance = A_dist;
    return;
  }

  A_dist = C_dist;
  if (A_dist >= 23)
  {
    IX_hazard->used = HAZARD_UNUSED; /* $ADF5: hazard scrolled past player */
    return;
  }

ah_store_distance:
  IX_hazard->distance = A_dist;
  if (A_dist >= 20)
    return;

  if (--A_dist == 0)
  {
    /* At closest visible distance: check if hazard has been overtaken */
    /* Conv: CPL is 8-bit. A plain ~ promotes to int and yields a negative
     * value, which always compares below dist_frac and retires every hazard
     * at distance 1. Mask back to 8 bits. */
    A_fc_inv = 0xFF ^ (state->fast_counter & 0xE0);
    if (A_fc_inv < IX_hazard->dist_frac)
    {
      B_flags = (u8) (IX_hazard->hazard_flags + 1);
      /* Conv: truncate to 8 bits so 0xFF wraps to 0, matching Z80 INC A */
      if (B_flags)
      {
        /* Car hazard overtaken: retire slot; carry from RL signals bonus */
        IX_hazard->used = HAZARD_UNUSED;
        RL(B_flags);
        if (carry)
          state->overtake_bonus_counter++;
        return;
      }
      IX_hazard->dist_frac = A_fc_inv;         /* $AE20: perp path stores speed gate */
    }
    A_dist = 0;
  }

  /* select height table row */
  IY = &IY_base[A_dist + 0x4E];

  /* height range delta */
  C_ht_hi = IY[1];
  /* Conv: $AE2F-$AE33 DE=A, HL=0 setup inlined; $AE2C SUB becomes direct expr */
  DE = C_ht_hi - IY[0]; /* height delta; multiplier for first loop */

  /* $AE34-$AE3E: 8-bit shift-accumulate: HL_result = dist_frac * height_delta */
  HL_result    = 0;
  A_mult       = IX_hazard->dist_frac;
  B_iterations = 8;
  do
  {
    RL(A_mult);
    if (carry) HL_result += DE;
    hl_carry = (HL_result >> 15) & 1; /* ADD HL,HL carry-out, before it is lost to truncation */
    HL_result <<= 1;
  }
  while (--B_iterations > 0);

  /* perspective column */
  A_persp = HL_result >> 8;
  carry = hl_carry; /* Conv: RRA consumes the final loop's ADD HL,HL carry, not RLA's */
  RR(A_persp);
  IX_hazard->persp_col = A_persp;

  /* xpos table index */
  A_xidx = ~((C_ht_hi - A_persp) << 1) & 0xFF; /* 8-bit NEG/ADD/CPL chain wraps mod 256 */

  /* $AE4A-$AE54: D=(E8|A), E=(E8|A-1), H=(EC|A+1), L=(EC|A)
   * Conv: Z80 uses hardcoded pages $E8/$EC for xpos.left/right;
   *       C uses named arrays. Index A/2 because entries are 16-bit words. */
  HL_table = &state->xpos.left[A_xidx / 2];
  DE       = *HL_table;
  HL_table = &state->xpos.right[A_xidx / 2];
  HL       = *HL_table;

  state->ah_road_left_xpos = DE;

  /* $AE56-$AE6E: 8-bit shift-accumulate: HL_result = horz_pos * road_width */
  /* borrow feeds the loop's first RLA below */
  carry       = (u16) HL < (u16) DE;
  DE           = HL - DE; /* road width = right_xpos − left_xpos */
  HL_result    = 0;
  A_mult       = IX_hazard->horz_pos_on_road;
  B_iterations = 8;
  do
  {
    RL(A_mult);
    if (carry) HL_result += DE;
    hl_carry = (HL_result >> 15) & 1; /* ADD HL,HL carry-out, before it is lost to truncation */
    HL_result <<= 1;
  }
  while (--B_iterations > 0);

  /* xpos offset within road width */
  A_xresult = HL_result >> 8;
  carry     = hl_carry; /* Conv: RRA consumes the final loop's ADD HL,HL carry, not RLA's */
  RR(A_xresult);

  /* $AE6F-$AE79: C=A; HL=SM+BC (SM was patched to left_xpos at $AE57);
   * then IX[2]=L, IX[3]=H — write xpos back to hazard
   * Conv: Z80 self-modifies LD HL at $AE70 to load ah_road_left_xpos then
   *       adds BC; C computes directly and writes the two fields below. */
  HL = state->ah_road_left_xpos + A_xresult;
  /* $AE74-$AE79: IX[2],IX[3] = HL (horz_pos, horz_clip); written before the
   * call, matching skool -- $AE7A's result is discarded by the caller. */
  IX_hazard->horz_pos  = HL & 0xFF;
  IX_hazard->horz_clip = HL >> 8;
  (void) check_collision(state, 0, HL, IX_hazard);

  D_distance  = IX_hazard->distance;
  E_dist_frac = IX_hazard->dist_frac;

  /* $AE83-$AE8C: load/increment n_hazards; Conv: $AE88 LD HL,$E900 →
   *              state->xpos.centre_left named array */
  HL_n_hazards  = &state->n_hazards;
  A_n_hazards   = *HL_n_hazards;
  (*HL_n_hazards)++;
  HL_table = &state->xpos.centre_left[0];

  /* $AE8E-$AE9D: scan draw list for insertion point (front-to-back order).
   * Each record is 2 words: word0 = distance (low byte) | frac (high byte),
   * word1 = hazard slot. HL_table stays on word0 of the current record so
   * both bytes can be tested without walking into the next record. */
  if (A_n_hazards)
  {
    B_iterations = A_n_hazards;
    do
    {
      HL_word0 = (u16) *HL_table;
      if (D_distance >= (int)(u8) HL_word0)
      {
        if (D_distance != (int)(u8) HL_word0)
          goto ah_insert;
        if (E_dist_frac < (int)(u8) (HL_word0 >> 8))
          goto ah_insert;
      }
      HL_table += 2;
    }
    while (--B_iterations > 0);
  }

  /* $AE9F-$AEAA: append (distance,dist_frac) pair then hazard slot index */
  *HL_table++ = D_distance | (E_dist_frac << 8);
  *HL_table++ = IX_hazard - &state->hazards[0]; /* Conv: slot index, not ptr */
  goto ah_call_handler;

ah_insert:
  /* $AEAB-$AEC7: PUSH DE; BC=B*4; LDDR; POP DE — shift the remaining
   * B_iterations records (this one and all after it) up by one record to
   * make room, then write the new record into the freed slot.
   * Conv: LDDR shifts bytes; C shifts s16 words (BC_words = B*2 entries).
   * LDDR copies (DE) <- (HL): HL_table is the source (last word of the
   * block), DE_table is the destination (last word of the shifted block,
   * one record higher); both walk backward together. */
  HL_start = HL_table;
  BC_words = B_iterations * 2;
  DE_table = HL_table + BC_words + 1; /* dest: one record past the shift block */
  HL_table = HL_table + BC_words - 1; /* src: both computed from the original HL_table */
  do *DE_table-- = *HL_table--; while (--BC_words > 0);
  HL_start[0] = D_distance | (E_dist_frac << 8);
  HL_start[1] = IX_hazard - &state->hazards[0]; /* Conv: slot index, not ptr */

ah_call_handler:
  IX_hazard->hit_handler(state, IX_hazard);
}

/**
 * $ADF9: No-op stub used as a null hazard handler
 *
 * The Z80 draws hazards through a table of function pointers. When a slot needs
 * no behaviour, the table entry points to the lone RET at $ADF9. In C this is a
 * genuinely empty function; the compiler emits no code.
 *
 * Conv: The Z80 RET is shared as a call target; in C we give it its own body.
 *
 * \param[in] hazard Hazard entry (unused).
 */
void no_op(chqstate_t *state, hazard_t *hazard)
{
  NOT_USED(state);
  NOT_USED(hazard);
}

/**
 * $AECF: draw_hazard_sprites
 *
 * Per-hazard render callback invoked for each depth-sorted draw-list entry
 * whose distance matches [B_iterations]. Returns immediately if the first
 * draw-table word does not match.
 *
 * For each hazard at the current depth it fetches the bitmap via the LOD table,
 * computes the screen x position from horz_pos/horz_clip and dispatches to
 * draw_object_left/right_width_entrypt. The perp-car path (hazard_flags ==
 * 0xFF) additionally saves the position into SM fields used by dhs_draw_bitmap,
 * then draws: the floating "HERE!" arrow (if smash_level < 5), fire overlays
 * (if smash_level >= 4) and trailing smoke (smash_level 1–3 via a fallthrough
 * switch).
 *
 * \param[in] B_iterations Current draw depth; must match draw-table entry.
 *                         (was B)
 * \param[in] IY_height    Pointer into the height table. (was IY)
 */
static void draw_hazard_sprites(chqstate_t *state,
                                int         B_iterations,
                                const u8   *IY_height)
{
  // clang-format off
  /** $7AB1: bitmap_fire1 */
  static const pixel_t bitmap_fire1[4 * 16] = {
    ___XXXX_, XXXXXXXX, XXXXXXXX, XXX_____,
    _______X, ________, ________, _X_XXX__,
    __X_____, ________, ________, ____X___,
    _X______, ________, ________, ______X_,
    _X______, ________, ________, _______X,
    _XX_____, ________, ________, _______X,
    _X______, ________, ________, _______X,
    X____X__, ________, ________, _____X_X,
    X_______, _X______, X___X_X_, X_____X_,
    X_X__X__, __X____X, ___XX__X, ____X__X,
    _X___XX_, _X_____X, ___X_X_X, _______X,
    __X__X_X, _XX____X, X__X_X_X, ____X__X,
    X_X__X__, X_X___X_, _X_X__X_, X___X__X,
    _XXX__XX, _X____X_, __XXX___, X___X_X_,
    _X_X__X_, X__X__X_, __X__X__, _X_X_X__,
    X__X_X__, ____XX__, ___X_X__, __X_____
  };

  /** $7AF1: bitmap_fire2 */
  static const pixel_t bitmap_fire2[4 * 16] = {
    ___XXXX_, XXXXXXXX, XXXXXXXX, XXX_____,
    __X____X, ________, ________, _X_XXX__,
    _X______, ________, ________, ____X_X_,
    _XX_____, ________, ________, _______X,
    _X______, ________, ________, ______X_,
    X_______, ________, ________, _______X,
    _X______, ________, ________, ______XX,
    X____X__, ________, ________, ________,
    X_____X_, ___X____, ________, ______X_,
    X_X__X__, ________, X_______, ______X_,
    X____XX_, ___X___X, _______X, __X_X__X,
    X_X__XX_, __X____X, X______X, X_XX_X_X,
    X_X__X_X, _X_X__XX, _X__X___, _X_X__X_,
    _X_X__XX, _X_X__X_, _X_X_X_X, X_X__XX_,
    ____XX_X, _X_X_X__, _X_X__XX, _X__X__X,
    ________, X___X___, __X____X, X____X_X
  };

  /** $7B31: bitmap_fire3 */
  static const pixel_t bitmap_fire3[6 * 8] = {
    XX______, __XXXXXX, ________, XXXXXXXX, ___XXXXX, XXX_____,
    X_______, _X______, ________, ________, ____XXXX, ___X____,
    ________, X_______, ________, ________, _____XXX, ____X___,
    ________, X__X__X_, ________, ________, _____XXX, ____X___,
    ________, X______X, ________, _X__X__X, _____XXX, _X__X___,
    ________, X_X__X_X, ________, X___X___, _____XXX, X___X___,
    X_____XX, _XX__X__, X_______, _X__X___, ____XXXX, XX_X____,
    XX____XX, __XX_X__, X___X___, _X_X_X_X, X___XXXX, _X_X____
  };

  /** $7B61: bitmap_fire4 */
  static const pixel_t bitmap_fire4[6 * 8] = {
    XX____X_, __XXXX_X, ________, XXXXXXXX, ___XXXXX, XXX_____,
    X_______, _X____X_, ________, ________, ____XXXX, __XX____,
    ________, X_______, ________, ________, _____XXX, ____X___,
    ________, X_______, ________, ________, _____XXX, ___XX___,
    ________, X_______, ________, X_____X_, _____XXX, ____X___,
    ________, X_X_____, ________, _X__X__X, _____XXX, ___XX___,
    ________, X_X__X__, ____X___, XX_X_X_X, ____XXXX, X_XX____,
    X_X_____, _X_X_XX_, ____XX__, XX_X__XX, _XX_XXXX, ___X____
  };

  /** $7B91: bitmap_fire5 */
  static const pixel_t bitmap_fire5[4 * 5] = {
    X_______, _XXXXXXX, ___XXXXX, XXX_____,
    ________, X_______, ____XXXX, ___X____,
    ________, ___X____, ____XXXX, X__X____,
    ________, X_XX_X_X, X___XXXX, _X_X____,
    XXXX_X_X, ____X_X_, XX_XXXXX, __X_____
  };

  /** $7BA5: bitmap_fire5s */
  static const pixel_t bitmap_fire5s[4 * 5] = {
    XXXXX___, _____XXX, _______X, XXXXXXX_,
    XXXX____, ____X___, ________, _______X,
    XXXX____, _______X, ________, ____X__X,
    XXXX____, ____X_XX, ____X___, _X_X_X_X,
    XXXXXXXX, ________, _X_XXX_X, X_X___X_
  };

  /** $7BB9: bitmap_fire6 */
  static const pixel_t bitmap_fire6[4 * 6] = {
    X_______, _XXXXXXX, __XXXXXX, XX______,
    ________, X_______, ___XXXXX, __X_____,
    ________, X_____X_, ____XXXX, _X_X____,
    ________, _X_X__XX, ____XXXX, X__X____,
    _X____XX, X_XX_X__, X_X_XXXX, _X_X____,
    XXXX_XXX, ____X___, XXXXXXXX, ________
  };

  /** $7BD1: bitmap_fire6s */
  static const pixel_t bitmap_fire6s[4 * 6] = {
    XXXXX___, _____XXX, ______XX, XXXXXX__,
    XXXX____, ____X___, _______X, ______X_,
    XXXX____, ____X___, ________, __X__X_X,
    XXXX____, _____X_X, ________, __XXX__X,
    XXXX_X__, ____X_XX, __XXX_X_, _X___X_X,
    XXXXXXXX, ________, _XXXXXXX, X_______
  };

  /** $E0B2: fire1_defns */
  static const bitmap_t fire1_defns[SPRITE_FRAMES] = {
    { 4, BITMAPFLAG_DEFAULT, 16, bitmap_fire1,      bitmap_fire1       },
    { 3, BITMAPFLAG_MASKED,   8, bitmap_fire3,      bitmap_fire3       },
    { 2, BITMAPFLAG_MASKED,   5, bitmap_fire5,      bitmap_fire5s      },
    { 2, BITMAPFLAG_MASKED,   4, bitmap_fire5 + 4,  bitmap_fire5s + 4  },
    { 2, BITMAPFLAG_MASKED,   3, bitmap_fire5 + 8,  bitmap_fire5s + 8  },
    { 2, BITMAPFLAG_MASKED,   2, bitmap_fire5 + 12, bitmap_fire5s + 12 }
  };

  /** $E0DC: fire2_defns */
  static const bitmap_t fire2_defns[SPRITE_FRAMES] = {
    { 4, BITMAPFLAG_DEFAULT, 16, bitmap_fire2,      bitmap_fire2       },
    { 3, BITMAPFLAG_MASKED,   8, bitmap_fire4,      bitmap_fire4       },
    { 2, BITMAPFLAG_MASKED,   6, bitmap_fire6,      bitmap_fire6s      },
    { 2, BITMAPFLAG_MASKED,   5, bitmap_fire6 + 4,  bitmap_fire6s + 4  },
    { 2, BITMAPFLAG_MASKED,   4, bitmap_fire6 + 8,  bitmap_fire6s + 8  },
    { 2, BITMAPFLAG_MASKED,   3, bitmap_fire6 + 12, bitmap_fire6s + 12 }
  };

  /** $E106: fire3_defns */
  static const bitmap_t fire3_defns[SPRITE_FRAMES] = {
    { 4, BITMAPFLAG_DEFAULT, 11, bitmap_fire1 + 20, bitmap_fire1 + 20  },
    { 3, BITMAPFLAG_MASKED,   6, bitmap_fire3 + 12, bitmap_fire3 + 12  },
    { 2, BITMAPFLAG_MASKED,   4, bitmap_fire5 + 4,  bitmap_fire5s + 4  },
    { 2, BITMAPFLAG_MASKED,   3, bitmap_fire5 + 8,  bitmap_fire5s + 8  },
    { 2, BITMAPFLAG_MASKED,   2, bitmap_fire5 + 12, bitmap_fire5s + 12 },
    { 2, BITMAPFLAG_MASKED,   1, bitmap_fire5 + 16, bitmap_fire5s + 16 }
  };

  /** $E130: fire4_defns */
  static const bitmap_t fire4_defns[SPRITE_FRAMES] = {
    { 4, BITMAPFLAG_DEFAULT, 11, bitmap_fire2 + 20, bitmap_fire2 + 20  },
    { 3, BITMAPFLAG_MASKED,   6, bitmap_fire4 + 12, bitmap_fire4 + 12  },
    { 2, BITMAPFLAG_MASKED,   5, bitmap_fire6 + 4,  bitmap_fire6s + 4  },
    { 2, BITMAPFLAG_MASKED,   4, bitmap_fire6 + 8,  bitmap_fire6s + 8  },
    { 2, BITMAPFLAG_MASKED,   3, bitmap_fire6 + 12, bitmap_fire6s + 12 },
    { 2, BITMAPFLAG_MASKED,   2, bitmap_fire6 + 16, bitmap_fire6s + 16 }
  };

  /** $E15A: fire5_defns */
  static const bitmap_t fire5_defns[SPRITE_FRAMES] = {
    { 4, BITMAPFLAG_DEFAULT,  6, bitmap_fire1 + 40, bitmap_fire1 + 40  },
    { 3, BITMAPFLAG_MASKED,   3, bitmap_fire3 + 30, bitmap_fire3 + 30  },
    { 2, BITMAPFLAG_MASKED,   3, bitmap_fire5 + 8,  bitmap_fire5s + 8  },
    { 2, BITMAPFLAG_MASKED,   2, bitmap_fire5 + 12, bitmap_fire5s + 12 },
    { 2, BITMAPFLAG_MASKED,   1, bitmap_fire5 + 16, bitmap_fire5s + 16 },
    { 2, BITMAPFLAG_MASKED,   1, bitmap_fire5 + 16, bitmap_fire5s + 16 }
  };

  /** $E184: fire6_defns */
  static const bitmap_t fire6_defns[SPRITE_FRAMES] = {
    { 4, BITMAPFLAG_DEFAULT, 6, bitmap_fire2 + 40, bitmap_fire2 + 40  },
    { 3, BITMAPFLAG_MASKED,  3, bitmap_fire4 + 30, bitmap_fire4 + 30  },
    { 2, BITMAPFLAG_MASKED,  3, bitmap_fire6 + 12, bitmap_fire6s + 12 },
    { 2, BITMAPFLAG_MASKED,  2, bitmap_fire6 + 16, bitmap_fire6s + 16 },
    { 2, BITMAPFLAG_MASKED,  1, bitmap_fire6 + 20, bitmap_fire6s + 20 },
    { 2, BITMAPFLAG_MASKED,  1, bitmap_fire6 + 20, bitmap_fire6s + 20 }
  };

  /** $E1D8: floating_arrow_here_defn */
  static const bitmap_t floating_arrow_here_defn = {
    3, BITMAPFLAG_MASKED, 28, bitmap_arrow, bitmap_arrow
  };
  // clang-format on

  /* $CDEC
   *
   * 4 pair of X,Y
   */
  static const u8 arrow_offsets[4 * 2] = {
    0xDE, 0x30,
    0xE6, 0x20,
    0xEA, 0x18,
    0xEE, 0x10
  };

  // $CDF4
  static const bitmap_t *fire_bitmaps[SPRITE_FRAMES] = {
    &fire5_defns[0],
    &fire6_defns[0],
    &fire3_defns[0],
    &fire4_defns[0],
    &fire1_defns[0],
    &fire2_defns[0]
  };

  /* $CE00
   *
   * 6 pair of X,Y
   */
  static const u8 smoke_offsets[6 * 2] = {
    0xEE, 0x08,
    0xF3, 0x08,
    0xF8, 0x08,
    0xFA, 0x04,
    0xFC, 0x00,
    0xFE, 0x00
  };

  s16            *HL_table;             /* pointer into the depth-sorted draw table at dhs.xpos_table (was HL) */
  int             A;                    /* B_iterations copy: distance comparison and LOD index (was A) */
  int             DE_bitmapoffset;      /* bitmap frame index × 7: byte offset into hittable.bitmaps (was DE) */
  const hazard_t *IX_hazard;            /* hazard slot loaded from the current draw-list entry (was IX) */
  const bitmap_t *HL_bitmap;            /* selected bitmap for the current hazard (was HL) */
  int             E_width_bits;         /* pixel width of selected bitmap: width_bytes * 8 (was E) */
  int             A_horz_clip;          /* hazard's horizontal clip flag: zero=on-screen, non-zero=clipped (was A) */
  u8              A_horz_pos;           /* hazard's horizontal screen position (was A) */
  int             A_sum;                /* A_horz_pos + E_width_bits; wide int to detect the 8-bit carry (was A) */
  u8              A_width_bytes;        /* A_horz_pos turned into an available draw width past the edge check (was A) */
  int             A_index;              /* dhs.lod_index: LOD level for the arrow offset lookup (was A) */
  const u8       *HL_arrows;            /* pointer into arrow_offsets for the floating arrow x,y (was HL) */
  int             A_smash_level;        /* smash_level at time of fire/smoke dispatch (was A) */
  int             A_smash_level_scaled; /* (smash_level − 4) * 4 plus animation frame offset (was A) */
  const u8       *HL_smokes;            /* pointer into smoke_offsets for the smoke x,y (was HL) */
  u8              B_x;                  /* smoke or fire x position read from smoke_offsets (was B) */
  u8              C_y;                  /* smoke or fire y position read from smoke_offsets (was C) */

  /* Yes: the draw list is a run of two-word records, (distance, hazard). $AED3
   * CP (HL) compares the distance word's low byte against B, and $AEEB reads
   * the hazard word after L += 2. The producer above builds the same shape,
   * whether it appends ($AE9F) or inserts ($AEAB). The list is laid over
   * xpos.centre_left, whose Z80 page is $E900. */

  HL_table = state->dhs.xpos_table;
  A        = B_iterations;
  if (A != (*HL_table & 0xFF)) // Conv: original CP (HL) tests only the low byte
    return;

  if (--A >= 11)
    A = 10;
  A                    >>= 1;
  state->dhs.lod_index   = A;

  DE_bitmapoffset = A * 7;
  do
  {
    HL_table++; // Conv: halved
    // Conv: adjusted to expect an offset
    IX_hazard =
        &state->hazards[*HL_table++]; // sampled = $A19C/hazard_1 $A1B0/hazard_2

    // PUSH HL (HL_table), BC (B_iterations), DE (DE_bitmapoffset)

    HL_bitmap = &IX_hazard->hittable.bitmaps[DE_bitmapoffset / 7];

    E_width_bits         = HL_bitmap->width_bytes << 3;
    state->doc.col_pos   = IX_hazard->persp_col - IX_hazard->hit_wobble;
    state->doc.plot_mode = IX_hazard->inverted;

    if ((u8) (IX_hazard->hazard_flags + 1) == 0) /* Conv: truncate to 8 bits so 0xFF wraps to 0, matching Z80 INC A */
      goto dhs_draw_perp;

    A_horz_clip = IX_hazard->horz_clip;
    // AND A3
    A_horz_pos = IX_hazard->horz_pos;
    if (A_horz_clip < 0)
    {
      A_sum = A_horz_pos + E_width_bits;
      if (A_sum < 0x100) // no carry
        goto dafs_draw_done_1;
      A_width_bytes = (u8)A_sum;
    }
    else if (A_horz_clip != 0)
    {
      goto dafs_draw_done_1;
    }
    else
    {
      if (A_horz_pos >= 128)
        goto dafs_draw_right_1;

      A_width_bytes = A_horz_pos + E_width_bits;
    }

    draw_object_left_width_entrypt(state, A_width_bytes, HL_bitmap, IY_height);
    goto dafs_draw_done_1;

dafs_draw_right_1:
    draw_object_right_width_entrypt(state, A_horz_pos, HL_bitmap, IY_height);

dafs_draw_done_1:
    /* $AF3B-$AF3C: unwinds the PUSH HL/BC/DE trio at $AEF3. DE is the LOD byte
     * offset, BC the depth counter; HL, the draw-list pointer, comes back at
     * $AF45 below. */
    // POP DE (DE_bitmapoffset), BC (B_iterations)

    state->doc.plot_mode = 0;

    if (--state->n_hazards == 0)
      return; // no more hazards

    // POP HL (HL_table)
  }
  while ((*HL_table & 0xFF) == B_iterations); // Conv: original CP B tests only the low byte

  state->dhs.xpos_table = HL_table;
  return;

dhs_draw_perp:
  A_horz_clip          = IX_hazard->horz_clip;
  state->dhs.horz_clip = A_horz_clip;
  A_horz_pos           = IX_hazard->horz_pos;
  state->dhs.horz_pos  = A_horz_pos;
  if (A_horz_clip < 0)
  {
    A_sum = A_horz_pos + E_width_bits;
    if (A_sum < 0x100) // no carry
      goto dafs_draw_done_1;
    A_horz_pos = (u8)A_sum;
  }
  else if (A_horz_clip != 0)
  {
    goto dafs_draw_done_1;
  }
  else
  {
    if (A_horz_pos >= 128)
      goto dafs_draw_right_2;

    A_horz_pos += E_width_bits;
  }

  draw_object_left_width_entrypt(state, A_horz_pos, HL_bitmap, IY_height);
  goto dafs_done_draw_object;

dafs_draw_right_2:
  draw_object_right_width_entrypt(state, A_horz_pos, HL_bitmap, IY_height);

dafs_done_draw_object:
  state->dhs.col_pos = state->doc.col_pos;

  if (state->smash_level < 5 && (A_index = state->dhs.lod_index) < 4)
  {
    HL_arrows = &arrow_offsets[A_index * 2];
    dhs_draw_bitmap(state, HL_arrows[0], HL_arrows[1], &floating_arrow_here_defn, IY_height);
  }

  A_smash_level = state->smash_level;
  if (A_smash_level >= 4)
  {
    A_smash_level_scaled = (A_smash_level - 4) * 4;

    // EX AF,AF' Bank A_smash_level_scaled

    HL_smokes = &smoke_offsets[state->dhs.lod_index * 2];
    B_x       = HL_smokes[0];
    C_y       = HL_smokes[1];

    // EX AF,AF' Unbank A_smash_level_scaled

    // Conv: shuffled around
    A_smash_level_scaled += (state->slow_anim_counter & 1) * 2;
    HL_bitmap             = fire_bitmaps[A_smash_level_scaled / 2];

    /* POP DE (DE_bitmapoffset)
     * PUSH DE (DE_bitmapoffset)
     */

    dhs_draw(state, B_x, C_y, DE_bitmapoffset, HL_bitmap, IY_height);
  }

  /* Conv: Converted to switch */
  switch (state->smash_level)
  {
  case 0:
    break;
  case 1:
    dhs_smoke(state, state->smokes[1], IY_height);
    break;
  case 2:
    dhs_smoke(state, state->smokes[0], IY_height);
    dhs_smoke(state, state->smokes[1], IY_height);
    break;
  default: /* Conv: 3 and above all fall through to the same smoke draw */
    dhs_smoke(state, state->smokes[2], IY_height);
    dhs_smoke(state, state->smokes[0], IY_height);
    dhs_smoke(state, state->smokes[1], IY_height);
    break;
  }

  /* $AFEE: JP $AF3B — every smash_level rejoins the shared loop-continue
   * block. Falling out of the function here would skip the n_hazards
   * decrement and the dhs.xpos_table advance, so any hazard sharing the
   * perp's draw depth would never be drawn. */
  goto dafs_draw_done_1;
}

/**
 * $AFF1: dhs_smoke
 *
 * Advances one smoke particle's frame counter and draws a smoke puff at the
 * computed position.
 *
 * The counter in HL_smoke[0] counts down 5..1 and resets to 5. The smoke
 * animation index is dhs.lod_index + counter. If this exceeds 5 the
 * particle is not yet visible and the function returns. Otherwise it reads x,y
 * offsets from [HL_smoke] at stride index*2, subtracts counter from x and calls
 * dhs_draw with the matching smoke_defns frame.
 *
 * \param[in,out] HL_smoke  Smoke particle data: [0]=counter, [1+]=x,y pairs.
 *                          (was HL)
 * \param[in]     IY_height Pointer into the height table. (was IY)
 */
static void dhs_smoke(chqstate_t *state, u8 *HL_smoke, const u8 *IY_height)
{
  // clang-format off
  /** $7A0F: bitmap_smoke1 */
  static const pixel_t bitmap_smoke1[4 * 13] = {
    XXXX____, ____XXXX, __XXXXXX, XX______,
    XX______, __XXXXXX, _____XXX, XXXXX___,
    X_______, _XXXXX_X, ______XX, _XXXXX__,
    X_______, _X_X_XXX, _______X, X_X_XXX_,
    X_______, __X_____, _______X, _X_X_XX_,
    X_______, _X______, _______X, _____XX_,
    X_______, ________, ______XX, ____XX__,
    X_______, _X______, ______XX, _____X__,
    X_______, ________, _______X, ______X_,
    X_______, _X______, ______XX, ________,
    XX______, ________, _______X, ______X_,
    XX______, __X____X, ______XX, ___X_X__,
    XXXX____, ____X_X_, ___XXXXX, X_X_____
  };

  /** $7A43: bitmap_smoke2 */
  static const pixel_t bitmap_smoke2[4 * 11] = {
    XXXXX___, _____XXX, _XXXXXXX, X_______,
    XXX_____, ___XXXXX, ____XXXX, XXXX____,
    XX______, __XX_XXX, _____XXX, XXXXX___,
    XX______, __X_X_XX, ______XX, XX_XXX__,
    XX______, ________, ______XX, _XX_XX__,
    XX______, ___X____, ______XX, ___X_X__,
    XX______, __X_____, _____XXX, ____X___,
    XX______, ________, _____XXX, ________,
    XX______, ________, _____XXX, ____X___,
    XX______, __X_____, ____XXXX, ________,
    XXX____X, ___XX_X_, ____XXXX, X_XX____
  };

  /** $7A6F: bitmap_smoke3 */
  static const pixel_t bitmap_smoke3[4 * 9] = {
    XXXX____, ____XXXX, __XXXXXX, XX______,
    XXX_____, ___XXXXX, ____XXXX, XXXX____,
    XX______, __XXX_XX, _____XXX, XXXXX___,
    XX______, __X____X, _____XXX, _XX_X___,
    XX______, ___X____, _____XXX, ___X____,
    XXX_____, ________, _____XXX, ____X___,
    XXX_____, ___X____, ____XXXX, ________,
    XXX_____, ____X___, ____XXXX, ___X____,
    XXXXX___, ______X_, ___XXXXX, X_X_____
  };

  /** $7A93: bitmap_smoke4 */
  static const pixel_t bitmap_smoke4[2 * 7] = {
    X_____XX, _XXXXX__,
    ________, XXXXXXXX,
    ________, X_X_X_XX,
    ________, X____X_X,
    ________, ________,
    ________, X______X,
    XX_____X, __X_X_X_
  };

  /** $7AA1: bitmap_smoke5 */
  static const pixel_t bitmap_smoke5[2 * 5] = {
    XX_____X, __XXXXX_,
    X______X, _XX_XXX_,
    X______X, _X___X__,
    X______X, _X____X_,
    XX____XX, ___X_X__
  };

  /** $7AAB: bitmap_smoke6 */
  static const pixel_t bitmap_smoke6[2 * 3] = {
    XX____XX, __XXXX__,
    XX____XX, __X__X__,
    XX____XX, __X_X___
  };

  /** $E1AE: smoke_defns */
  static const bitmap_t smoke_defns[SPRITE_FRAMES] = {
    { 2, BITMAPFLAG_MASKED, 13, bitmap_smoke1, bitmap_smoke1 },
    { 2, BITMAPFLAG_MASKED, 11, bitmap_smoke2, bitmap_smoke2 },
    { 2, BITMAPFLAG_MASKED,  9, bitmap_smoke3, bitmap_smoke3 },
    { 1, BITMAPFLAG_MASKED,  7, bitmap_smoke4, bitmap_smoke4 },
    { 1, BITMAPFLAG_MASKED,  5, bitmap_smoke5, bitmap_smoke5 },
    { 1, BITMAPFLAG_MASKED,  3, bitmap_smoke6, bitmap_smoke6 }
  };
  // clang-format on

  int counter;   /* frame counter: counts down 5..1, resets to 5 at zero (was A, then E) */
  int index;     /* dhs.lod_index: base LOD level (was A) */
  int newindex;  /* combined index: dhs.lod_index + counter; selects smoke frame (was A, C, D) */
  u8  x;         /* smoke x position from table, shifted left by counter (was B) */
  u8  y;         /* smoke y position from table (was C) */

  counter = HL_smoke[0] - 1;
  if (counter <= 0)
    counter = 5; // It became zero, reset to 5
  HL_smoke[0] = counter;

  index    = state->dhs.lod_index; // smoke animation index
  newindex = index + counter;
  if (newindex >= 6)
    return;

  x = HL_smoke[1 + index * 2] - counter;
  y = HL_smoke[1 + index * 2 + 1];
  dhs_draw(state, x, y, newindex * 7, &smoke_defns[0],
          IY_height); /* was FALLTHROUGH */
}

/**
 * $B01B: dhs_draw
 *
 * Wrapper around dhs_draw_bitmap that selects a bitmap entry from an array by
 * byte offset. [DE_offset] is divided by 7 (size of bitmap_t) to produce the
 * array index before forwarding to dhs_draw_bitmap.
 *
 * \param[in] B_x        Horizontal offset added to doc.col_pos. (was B)
 * \param[in] C_y        Vertical offset applied to horz_pos. (was C)
 * \param[in] DE_offset  Byte offset into [HL_bitmaps]; divided by 7 for index.
 *                       (was DE)
 * \param[in] HL_bitmaps Base of the bitmap_t array to index into. (was HL)
 * \param[in] IY_height  Pointer into the height table. (was IY)
 */
static void dhs_draw(chqstate_t     *state,
                     int             B_x,
                     int             C_y,
                     int             DE_offset,
                     const bitmap_t *HL_bitmaps,
                     const u8       *IY_height)
{
  dhs_draw_bitmap(state, B_x, C_y, &HL_bitmaps[DE_offset / 7], IY_height);
}

/**
 * $B01C: dhs_draw_bitmap
 *
 * Draws a single sprite bitmap at a position derived from the SM fields
 * dhs.horz_clip and dhs.horz_pos, shifted by [B_x] and [C_y]. These
 * SM fields are written by draw_hazard_sprites for the current perp hazard.
 *
 * If horz_clip is positive and non-zero the sprite is fully off-screen and the
 * function returns without drawing. Otherwise it adds [C_y] to horz_pos, checks
 * for carry and dispatches to draw_object_left/right based on whether the
 * result is >= 128.
 *
 * \param[in] B_x       Horizontal column offset added to dhs.col_pos. (was B)
 * \param[in] C_y       Vertical offset added to the SM horz_pos value. (was C)
 * \param[in] HL_bitmap Bitmap definition to draw. (was HL)
 * \param[in] IY_height Pointer into the height table. (was IY)
 */
static void dhs_draw_bitmap(chqstate_t     *state,
                            int             B_x,
                            int             C_y,
                            const bitmap_t *HL_bitmap,
                            const u8       *IY_height)
{
  int E_width_bits;  /* pixel width of bitmap: width_bytes * 8 (was E) */
  int A_horz_clip;   /* SM horz_clip value: sign and zero determine draw path (was A) */
  u8  A_horz_pos;    /* SM horz_pos value adjusted by C_y; unsigned for carry detection (was A) */
  u8  A_width_bytes; /* A_horz_pos + E_width_bits once past the edge check: available draw width (was A) */

  E_width_bits       = HL_bitmap->width_bytes * 8;
  state->doc.col_pos = state->dhs.col_pos + B_x;
  A_horz_clip        = state->dhs.horz_clip;
  // Set flags for A here
  A_horz_pos = state->dhs.horz_pos;
  if (A_horz_clip >= 0)
  {
    if (A_horz_clip)
      return;

    A_horz_pos += C_y;
    if (A_horz_pos < C_y) // carried
      return;

    if (A_horz_pos >= 128)
    {
      draw_object_right_width_entrypt(state, A_horz_pos, HL_bitmap,
                                           IY_height); /* tail call */
    }
    else
    {
dhs_exit_1:
      A_width_bytes = A_horz_pos + E_width_bits; // add pixel width
      draw_object_left_width_entrypt(state, A_width_bytes, HL_bitmap,
                                          IY_height); /* tail call */
    }
  }
  else
  {
    A_horz_pos += C_y;
    if (A_horz_pos < C_y) // carried
      goto dhs_exit_1;

    A_width_bytes = A_horz_pos + E_width_bits;
    if (A_width_bytes < E_width_bits) // carried
      draw_object_left_width_entrypt(state, A_width_bytes, HL_bitmap,
                                          IY_height); /* tail call */
  }
}

/**
 * $B063: Move hero car
 *
 * Called every frame from the main loop to advance the hero car's physical
 * state. Decrements the jump counter and feeds pitch and y-position from the
 * jump table while airborne. Manages the boost timer, smoke counter and
 * gear-change lockout. Computes the speed limit from gear, boost and off-road
 * state, applies a pitch-derived correction when inclined, then clamps speed to
 * [0, 511]. Accumulates left/right turning forces from user input and caps them
 * against the current speed. Converts curvature scroll ticks to a road_pos
 * delta. Writes turn_speed (0/1/2) and flip_car for the sprite renderer.
 */
static void move_hero_car(chqstate_t *state)
{
  /* Gear-speed thresholds */
  const int SpeedIdleChatter     = 120; /* trigger "get moving" chatter below this speed */
  const int SpeedOffRoad1        = 120; /* max speed with one wheel off-road */
  const int SpeedOffRoad2        = 110; /* max speed with both wheels off-road */
  const int SpeedHighGearMin     = 220; /* high gear uses two different max speeds above/below this */
  const int SpeedLowGear         = 230; /* low gear max without boost; high gear max below SpeedHighGearMin */
  const int SpeedBoosted         = 470; /* max speed with boost active (low gear, or high gear < SpeedHighGearMin) */
  const int SpeedHighGear        = 360; /* high gear max without boost */
  const int SpeedHighGearBoosted = 695; /* high gear max with boost */

  int        y_offset;              /* jump counter: 8..1 while airborne, 0 when landed (was A) */
  const s8  *jump_data;             /* pointer into hero_car_jump_table for current air frame (was HL) */
  int        C_input;               /* latched user_input; masked to fire-only when crashed (was C) */
  int        A_input;               /* copy of C_input used for fire and brake/accel checks (was A) */
  int        fire_pressed;          /* non-zero when FIRE held and gear lockout is zero (Conv: extracted) */
  u8        *pgear;                 /* pointer to state->gear for toggle/read (was HL) */
  int        gear_lockout;          /* gear-change lockout counter; counts down each frame (was A) */
  int        smoke;                 /* value written to state->smoke on gear change (was A) */
  int        gear;                  /* current gear: 0=low, 1=high (was A) */
  int        speed;                 /* current hero car speed in game units (was HL) */
  int        off_road;              /* off-road flags: 0=on, 1=one wheel off, 2=both off (was A) */
  int        BC_max_speed;          /* speed cap for current gear/boost/off-road combination (was BC) */
  int        BC_speed_diff;         /* signed delta applied to speed each frame (was BC) */
  int        boost;                 /* turbo boost active flag; non-zero while boosting (was A) */
  int        A_inclined;            /* inclined_counter decremented; negative triggers pitch adjust (was A) */
  int        A_pitch;               /* dhc.pitch value: selects pitch-speed-delta entry (was A) */
  int        BC_pitch_speed_delta;  /* speed correction from road pitch: (A_pitch − 5) | 1 (was BC) */
  int        DE_oldspeed;           /* pre-pitch speed, restored if result exceeds 695 (was DE) */
  int        H_input;               /* copy of C_input used for left/right turn detection (was H) */
  int        B_right_turn;          /* rightward turning force accumulator, capped at 36 (was B) */
  int        C_left_turn;           /* leftward turning force accumulator, capped at 36 (was C) */
  int        A_turn_speed;          /* speed-derived cap applied to turning forces (was A) */
  int        saved_Bright_turn;     /* B_right_turn saved across curvature scroll section (was B) */
  int        saved_Cleft_turn;      /* C_left_turn saved across curvature scroll section (was C) */
  int        B_count;               /* horizon scroll ticks consumed this frame (was B) */
  int        BC_count_scaled;       /* B_count x 3, negated when scrolling right (was BC) */
  int        E_negative_scrolling;  /* non-zero when curvature is negative (rightward) (was E) */
  int        A_current_curvature;   /* current_curvature magnitude; index into horizon_table (was A) */
  const u8  *HL_horizon_table;      /* pointer into horizon_table for the current curvature (was HL) */
  int        C_horizon_scroll_sub;  /* horizon_scroll_sub: sub-pixel carry from last frame (was C) */
  int        A_horizon_scroll_sub;  /* accumulated horizon scroll sub, updated after each tick (was A) */
  int        A_counter;             /* remaining fast_counter ticks minus horizon_scroll_sub (was A') */
  int        C_horz_tab_value;      /* horizon_table entry for this curvature (was C) */
  int        A_count;               /* copy of B_count for curvature_ticks accumulation (was A') */
  int        HL_horizontal_adjust;  /* horizontal position delta: curvature scroll + net turn (was HL) */
  int        DE_adjust;             /* horizontal adjustment when crashed: low byte of HL (was DE) */
  int        A_crashedflag;         /* ahc.crashed_flag on entry (was A) */
  int        A_net_turn;            /* net turning force: left_turn − right_turn (was A) */
  int        A_cornering;           /* cornering flag written back to state (was A) */
  int        D_flip_car;            /* car sprite flip direction: 1=right, 0=left (was D) */
  int        A_turn_mag;            /* abs(DE_adjust): magnitude of the SRA'd net turn (was A, $B2F2-$B2F8) */
  int        B_turn_speed;          /* animation rate: 0=straight, 1=turn, 2=turn-hard (was B) */

  y_offset = state->mhc.y_offset; // load jump counter, highest is 10
  assert(y_offset >= 0 && y_offset <= 10);
  if (y_offset)
  {
    state->mhc.y_offset = --y_offset;
    if (y_offset == 0)
    {
      // Hero car has landed
      state->smoke = 3;
      start_sfx(state, EFFECT_LANDING, 3); /* priority 3 */
    }

    // Hero car is in mid-air, or has just landed
    jump_data       = state->mhc.jump_data; // points into hero_car_jump_table
    state->off_road = 0;
    state->user_input &= ~(USERINPUTFLAG_RIGHT | USERINPUTFLAG_LEFT | USERINPUTFLAG_DOWN |
                           USERINPUTFLAG_UP);
    state->dhc.pitch      = jump_data[0];
    y_offset              = state->dhc.jump_y + jump_data[1];
    state->mhc.jump_data  = jump_data + 2;
  }

  state->dhc.jump_y = y_offset;

  if (state->boost && --state->boost == 0) // Conv: Uses state directly
    state->session.turbos--;

  // Handle smoke effect
  if (state->smoke) // Conv: Uses state directly
    state->smoke--;

  // Handle gear changes
  C_input = state->user_input;
  if (state->ahc.crashed_flag)
    C_input &= USERINPUTFLAG_FIRE;

  A_input = C_input;
  // PUSH A_input (PUSH AF)
  fire_pressed = (A_input & USERINPUTFLAG_FIRE) != 0;
  pgear        = &state->gear; // could use state
  gear_lockout = (s8) state->gear_lockout;
  if (fire_pressed != 0 && gear_lockout == 0)
  {
    *pgear ^= 1; // Toggle gear flag
    smoke = gear_lockout = 4;
    if (*pgear)
      state->smoke = smoke;
  }

  if (--gear_lockout >= 0)
    state->gear_lockout = gear_lockout;

  gear = *pgear;
  // EX AF,AF
  speed = state->speed;
  if (speed < SpeedIdleChatter &&
      state->perp_caught_phase == 0 &&
      --state->session.idle_timer == 0)
      {
    state->session.idle_timer = 100;
    start_chatter(state, 10, &chatterblk_raymond_get_moving[0]);
  }
  /* Conv: $B102-$B103 copies the speed into DE only so $B116-$B117 can
   * restore HL after `SBC HL,BC` destroys it comparing against the max
   * speed. The comparisons below leave [speed] alone, so the copy is dropped.
   */
  off_road = state->off_road;
  if (off_road)
  {
    // Handle off-road (A_off_road can be 1 or 2 here)
    BC_max_speed = (off_road == 1) ? SpeedOffRoad1 : SpeedOffRoad2;
    if (speed >= BC_max_speed)
    {
      // Conv: Removed RR/RLA sequence.
      BC_speed_diff = -(((speed >> 5) & 0x0F) | 1);
      goto mhc_check_brake;
    }
  }

  boost = state->boost;
  // EX AF,AF'
  if (!gear)
  {
    BC_max_speed = SpeedBoosted;
    // EX AF,AF' (unbank boost+flags)
    if (!boost) // No turbo boost
      BC_max_speed = SpeedLowGear;

mhc_low_gear_slowing:
    if (speed < BC_max_speed)
      BC_speed_diff = (((BC_max_speed - speed) >> 4) & 0x3F) | 1;
    else
      BC_speed_diff = -((((speed - BC_max_speed) >> 4) & 0x1F) |
                        1); /* $B15A: excess over cap */
  }
  else
  {
    if (speed < SpeedHighGearMin) { // mhc_high_gear_slowing
      BC_max_speed = SpeedBoosted;
      // EX AF,AF' (unbank boost+flags)
      if (!boost)
      {
        BC_speed_diff = ((speed >> 4) | 1) & 0x1F; // $B18C JR $B19A (skip accel/decel check)
        goto mhc_check_brake;
      }
    }
    else
    {
      BC_max_speed = SpeedHighGearBoosted;
      // EX AF,AF' (unbank boost+flags)
      if (!boost)
        BC_max_speed = SpeedHighGear;
    }
    goto mhc_low_gear_slowing; // jumps backwards!
  }

mhc_check_brake:
  A_input = C_input;                          // Conv: was POP AF-PUSH AF
  if (A_input & USERINPUTFLAG_DOWN)           // checks BRAKE key
    BC_speed_diff = -20;                      // braking
  else if ((A_input & USERINPUTFLAG_UP) == 0) // accelerate NOT pressed
    BC_speed_diff = -10; // slow down at half the speed of braking

  speed += BC_speed_diff;
  if (speed < 0)
    speed = 0; // clamp to zero

  A_inclined = state->inclined_counter - 1;
  if ((s8) A_inclined < 0)
  {
    A_pitch = state->dhc.pitch;
    if (A_pitch == 0 || speed == 0)
    {
      /* Level ($B1C2) or stopped ($B1C7): no pitch adjustment. Both exits
       * reach $B1E4 with A already zero -- from the pitch byte itself, or
       * from the H OR L that tested the speed -- so the counter resets to 0
       * and the check runs again next frame, where the adjusting path below
       * instead sets 3 and skips the following two.
       */
      A_inclined = 0;
    }
    else
    {
      // New speed is non-zero
      BC_pitch_speed_delta  = (A_pitch - 5) | 1; // 0/3/6 in Cpitch => -5/-1/1
      DE_oldspeed           = speed;
      speed                += BC_pitch_speed_delta;
      /* $B1D8-$B1DF: unreachable. state->speed is stored through a cap of 511
       * ($B1EC), the largest speed delta any path above can add is 63 (the
       * low-gear accelerate term), and the pitch term adds at most 1, so
       * [speed] cannot exceed 575 here. The skool's "surely always the case?!"
       * at $B1DF is correct: the branch is never taken. Kept for fidelity.
       */
      if (speed >= 695)
        speed = DE_oldspeed; // clamp to max
      A_inclined = 3;
    }
  }
  state->inclined_counter = A_inclined;
  state->speed            = MIN(speed, 511); // clamp to 511 max

  H_input      = C_input; /* was POP HL (get user input) */
  B_right_turn = state->right_turn;
  C_left_turn  = state->left_turn;
  /* $B1FB-$B1FF: mhc.y_offset is the jump counter, non-zero for the whole of a
   * jump, so steering input is ignored while the car is airborne.
   */
  if (state->mhc.y_offset == 0)
  {
    if (H_input & USERINPUTFLAG_RIGHT)
      goto mhc_turning_right;
    if (H_input & USERINPUTFLAG_LEFT)
      goto mhc_turning_left;

    // User input is not left or right

    // Reduce left turning force
    C_left_turn  = MAX(C_left_turn - 9, 0);
    // Reduce right turning force:
    B_right_turn = MAX(B_right_turn - 9, 0);
    goto mhc_handle_speed;

mhc_turning_right:
    // = MIN(36, B + 4) -- 36 is the max turning force
    B_right_turn = ((B_right_turn + 4 >= 36) ? 36 : B_right_turn + 4);
    // = MAX(C - B, 0)
    C_left_turn  = ((C_left_turn >= B_right_turn) ? C_left_turn - B_right_turn : 0);
    goto mhc_handle_speed;

mhc_turning_left:
    // = MIN(36, C + 4)
    C_left_turn  = ((C_left_turn + 4 >= 36) ? 36 : C_left_turn + 4);
    // = MAX(B - C, 0)
    B_right_turn = ((B_right_turn >= C_left_turn) ? B_right_turn - C_left_turn : 0);

mhc_handle_speed:
    speed        = state->speed >> 3; // a new use of 'speed'
    A_turn_speed = speed + (speed >> 1);
    if (A_turn_speed < B_right_turn)
      B_right_turn = A_turn_speed;
    if (A_turn_speed < C_left_turn)
      C_left_turn = A_turn_speed;
  }

  // Store turning forces for later (was PUSH BC)
  saved_Bright_turn = B_right_turn;
  saved_Cleft_turn  = C_left_turn;

  // initing B_count and BC_count_scaled here
  B_count = BC_count_scaled = E_negative_scrolling = 0;
  A_current_curvature                              = state->current_curvature;
  if (A_current_curvature)
  {
    if ((s8) A_current_curvature < 0)
    {
      // Negative scroll => scroll horizon right.
      E_negative_scrolling++;                           // 0 -> 1
      A_current_curvature = (u8)(-A_current_curvature); /* Z80 NEG is u8 */
    }

    /* Positive scroll => scroll horizon left. (or negative - it falls through)
     *
     * horizon_table is 32 bytes, despite the skool rendering it as DEFW. This
     * site, $B898 and $B9C1 all index it a byte at a time; only $B864 reads two
     * adjacent bytes as a pair, and even there it takes them high byte first.
     * $B265 loads horizon_table - 1 before adding the curvature magnitude, so
     * the index is 1-based and curvature 1 selects entry 0. */
    HL_horizon_table     = &horizon_table[A_current_curvature - 1];
    C_horizon_scroll_sub = A_horizon_scroll_sub = state->horizon_scroll_sub;
    // EX AF,AF'
    A_counter = state->fast_counter - C_horizon_scroll_sub;
    if (A_counter)
    {
      C_horz_tab_value = *HL_horizon_table;
      for (;;)
      {
        A_counter -= C_horz_tab_value;
        if ((s8) A_counter < 0)
          break;
        B_count++;
        // EX AF,AF'
        A_horizon_scroll_sub += C_horz_tab_value;
        // EX AF,AF'
      }

      A_count = B_count; // could perhaps merge A_count and B_count
      if (A_count)
      {
        state->curvature_ticks += A_count;

        BC_count_scaled = B_count * 3; /* was A and B */
        if (E_negative_scrolling)
          BC_count_scaled = -BC_count_scaled;
      }

      // EX AF,AF' - bank BC_count_scaled for scroll_horizon ($B854) to read
      state->shadow.curvature_scroll = (u8) BC_count_scaled;
      state->horizon_scroll_sub      = A_horizon_scroll_sub;
    }
  }

  /* $B29A mhc_straight_road: shared continuation, not a straight-road-only
   * branch. The zero-curvature test at $B25C jumps here, the zero-tick test at
   * $B274 jumps here, and the scrolling path falls through. BC is still zero on
   * both jumps, so those two arrive with no scroll to apply. */
  HL_horizontal_adjust     = state->horizontal_adjust + BC_count_scaled;
  DE_adjust                = 0;
  state->horizontal_adjust = 0;
  A_crashedflag            = state->ahc.crashed_flag;
  if (A_crashedflag)
  {
    /* was EX DE,HL */
    DE_adjust            = HL_horizontal_adjust & 0xFF;
    HL_horizontal_adjust = 0;
  }

  state->right_turn = saved_Bright_turn; /* was POP BC */
  state->left_turn  = saved_Cleft_turn;
  A_net_turn = saved_Cleft_turn - saved_Bright_turn; /* net turning: left − right ($B2B2/$B2B6) */
  if (A_net_turn < 0)
    DE_adjust = 0xFF00;
  DE_adjust             = (DE_adjust & 0xFF00) | (A_net_turn >> 1);
  HL_horizontal_adjust += DE_adjust;
  if (A_net_turn < 0)
    A_net_turn = -A_net_turn; /* take magnitude for cornering/turn_speed below */

  A_cornering = 0;
  if (A_net_turn >= 17)
  {
    if ((s16) HL_horizontal_adjust < 0)
    {
      if ((s16) DE_adjust < 0)
        goto mhc_set_cornering;
      // Conv: Removed duplicated test from here.
    }
    else
    {
      if ((s16) DE_adjust >= 0 || (s16) HL_horizontal_adjust < 0)
        goto mhc_set_cornering;
    }
    A_cornering = 1;
  }

mhc_set_cornering:
  state->cornering           = A_cornering;
  state->scenedata.road_pos += HL_horizontal_adjust;
  D_flip_car                 = 1;
  if (DE_adjust < 0) /* rightward net turn → flip sprite */
    D_flip_car = 0;

  /* $B2FA: turn_speed from |SRA(net_turn)|, compared to 12/6. Conv: must use
   * DE_adjust (the already-SRA'd value) rather than re-deriving from the
   * truncating-divide A_net_turn/2 — they differ by 1 for odd negative
   * net_turn values, e.g. |SRA(-5)|=3 but |-5|/2=2. */
  A_turn_mag   = (DE_adjust < 0) ? -DE_adjust : DE_adjust;
  B_turn_speed = (A_turn_mag < 12) ? (A_turn_mag < 6) ? 0 : 1 :
                2; // straight/turn/turn-hard

  state->turn_speed = B_turn_speed; // should be 0/1/2
  state->flip_car   = D_flip_car;   // should be 0/1
  if (state->mhc.y_offset)
    state->cornering = 0; // reset cornering if jumping
}

/**
 * $B318: Animate hero car
 *
 * Called every frame after move_hero_car. Handles the crash-spin FSM: while
 * ahc.crashed_flag is set, decays speed by a quarter each frame, clears the
 * flag when speed falls below ahc.crash_speed_threshold, and advances the
 * crash-spin position via ahc.crash_spin_speed. Clamps road_pos to
 * ahc.road_pos_min/b bounds. Drives the perp-caught animation phase. Calls
 * draw_debris, ahc_check_hand_flag, draw_hero_car and (when cornering or
 * boosting) draw_smoke.
 */
static void animate_hero_car(chqstate_t *state)
{
  int HL_speed;            /* current hero car speed (was HL) */
  int A_crashed_flag;      /* ahc.crashed_flag on entry (was A) */
  int DE_quartered_speed;  /* speed / 4 | 3: friction ramp during crash (was DE) */
  int A_turn_speed;        /* turn_speed value set during crash (was A) */
  int HL_b356;             /* crash spin speed decayed by 1/16 each frame (was HL) */
  int DE_b356;             /* copy of HL_b356 after EX DE,HL (was DE) */
  int HL_road_pos;         /* scenedata.road_pos, clamped to bounds (was HL) */
  int C_flip_flag;         /* ahc.flip_flag: selects add or subtract spin direction (was C) */
  int A_delay;             /* ahc.delay countdown; 0 triggers crash-spin frame advance (was A) */
  int DE_other_road_pos;   /* road_pos bound from ahc.road_pos_min or ahc.road_pos_max (was DE) */
  int A;                   /* scratch: high-byte comparison result (was A) */
  int A_perp_caught_phase; /* perp_caught_phase: drives caught-criminal animation (was A) */
  int A_flipping;          /* ahc.crash_spin value: non-zero while crash spinning (was A) */
  int C_flipping;          /* spin frame index: A_flipping * 3 + 24, adjusted for turn rate (was C) */
  int A_counter_A;         /* anim_counter used to compute Bdash_anim_counter (was A) */
  int Bdash_anim_counter;  /* anim_counter & 1: selects even/odd crash frame (was B) */
  int Cdash;               /* Bdash_anim_counter << 1: second frame parity argument (was A) */
  int B_wobble;            /* off-road vertical wobble offset: 0 or 3 at half rate (was B) */
  int B_smoke_anim_frame;  /* animation counter fed to draw_smoke (was B) */

  if ((HL_speed = state->speed) == 0)
  {
    state->ahc.crash_spin = 0;
    state->off_road       = 0;
  }

  // $B325
  if ((A_crashed_flag = state->ahc.crashed_flag) != 0)
  {
    state->cornering = A_crashed_flag;
    if (HL_speed < state->ahc.crash_speed_threshold)
      goto ahc_speed_less_or_eq;

    DE_quartered_speed = (HL_speed >> 2) | 3;
    if (HL_speed == DE_quartered_speed)
      goto ahc_speed_less_or_eq;

    A_turn_speed = 2; // fast turning
    if (HL_speed < DE_quartered_speed)
    {
ahc_speed_less_or_eq:
      state->ahc.crashed_flag = 0;
      A_turn_speed            = 1; // normal turning
    }
    else
    {
      state->speed = HL_speed - DE_quartered_speed;
    }

    // $B353
    state->turn_speed = A_turn_speed;

    // $B356
    HL_b356 = state->ahc.crash_spin_speed - (state->ahc.crash_spin_speed >> 4);
    state->ahc.crash_spin_speed = HL_b356;
    DE_b356                     = HL_b356; /* was EX DE,HL */

    // $B36B
    HL_road_pos     = state->scenedata.road_pos;
    C_flip_flag     = state->ahc.flip_flag;
    state->flip_car = C_flip_flag & 1;
    if (C_flip_flag != 1)
    {
      if (C_flip_flag != 2)
        HL_road_pos += DE_b356; // presumably zero
    }
    else
    {
      HL_road_pos -= DE_b356; // case 1
    }

    // $B381
    state->scenedata.road_pos = HL_road_pos;

    // Decrement this counter
    A_delay = state->ahc.delay;
    if (A_delay)
    {
      state->ahc.delay = --A_delay;
      A_delay          = state->ahc.crash_flip_count;
    }
    state->ahc.crash_spin = A_delay;
  }

  // Arrive here if not crashed
  HL_road_pos       = state->scenedata.road_pos;
  DE_other_road_pos = state->ahc.road_pos_min;
  A                 = HL_road_pos >> 8;
  if ((s8) A >= 0)
  {
    if (A == 0)
    {
      A = (HL_road_pos & 0xFF) - (DE_other_road_pos & 0xFF); // low diff
      if ((HL_road_pos & 0xFF) < (DE_other_road_pos & 0xFF)) // JR C: borrow
        goto ahc_clamp_to_limit;
    }

    DE_other_road_pos = state->ahc.road_pos_max;
    A = HL_road_pos >> 8;
    if (A >= (DE_other_road_pos >> 8)) { // carry
      if (A == (DE_other_road_pos >> 8)) { // JR NZ: high bytes equal, check low
        A = (HL_road_pos & 0xFF) - (DE_other_road_pos & 0xFF); // low diff
        if ((HL_road_pos & 0xFF) < (DE_other_road_pos & 0xFF)) // JR C: borrow
          goto ahc_assign_road_pos_2;
      }

ahc_clamp_to_limit:
      // EX DE,HL_road_pos
      HL_road_pos = DE_other_road_pos;
    }
  }
  else
  {
    // JP M: high byte negative → clamp to lower bound ($B39A EX DE,HL with DE=ahc.road_pos_min)
    HL_road_pos = DE_other_road_pos;
  }

ahc_assign_road_pos_2:
  state->scenedata.road_pos = HL_road_pos;
  if (state->cornering || state->smoke)
    start_sfx(state, EFFECT_SQUEAL, 5); /* priority 5 */

  A_perp_caught_phase = state->perp_caught_phase;
  if (A_perp_caught_phase)
  {
    if (--A_perp_caught_phase != 0) { /* was > 1: update turn_speed and flip */
      A_turn_speed = (A_perp_caught_phase >= 2) ? 2 : A_perp_caught_phase;
      state->turn_speed = A_turn_speed;
      state->flip_car   = 1;
    }
    /* draw_debris always called regardless of phase ($B3D8) */
  }

  draw_debris(state);

  A_flipping = state->ahc.crash_spin;
  if (A_flipping)
  {
    C_flipping   = A_flipping * 3 + 24;
    A_turn_speed = state->turn_speed;
    if (A_turn_speed >= 2)
    {
      if (state->flip_car)
        C_flipping++; // 2 -> 3
      C_flipping++;   // 2/3 -> 3/4
    }

    // EXX - bank
    A_counter_A = state->anim_counter;
    Bdash_anim_counter = A_counter_A & 1; // animation counter OR flip flag, not sure
    Cdash = Bdash_anim_counter << 1;
    // EXX - unbank

    draw_crash(state, C_flipping, Bdash_anim_counter, Cdash);
    state->off_road = 0;
  }

  ahc_check_hand_flag(state);

  // Make the car bounce up and down when it goes off-road
  B_wobble = 0;
  if (state->off_road == 1)
    B_wobble = (state->slow_anim_counter & 1) * 3; // half rate counter

  draw_hero_car(state, state->turn_speed, B_wobble);

  if (state->cherry_light)
    draw_cherry_light(state, 0, 1, 2);

  // Check to see if smoke needs drawing
  B_smoke_anim_frame = state->anim_counter;
  if (state->cornering == 0)
  {
    // Not cornering
    B_smoke_anim_frame = state->slow_anim_counter; // could move down
    if (state->boost == 0 && state->smoke == 0 && state->off_road != 2)
      return; // Return if no boost, no smoke and not fully off-road
  }

  draw_smoke(state, B_smoke_anim_frame, 0); // right hand
  draw_smoke(state, B_smoke_anim_frame, 1); // left hand; tail call
}

/**
 * $B457: AHC check hand flag
 *
 * Draws the "stop" hand overlay shown when the perp has been caught. Three
 * modes: HANDFLAG_NONE returns immediately; any other non-HANDFLAG_ANIMATING
 * value draws the static hand at frame 36 or 37 via draw_crash;
 * HANDFLAG_ANIMATING advances a two-speed delay counter
 * (ahc.hand_delay/ahc.hand_step) through 7 animation frames, enables the cherry
 * light on the final frame, and draws one or two hand sprites per tick via
 * draw_crash_unflipped.
 */
static void ahc_check_hand_flag(chqstate_t *state)
{
  int A_hand_flag;     /* hand_flag on entry: HANDFLAG_NONE/ANIMATING/static (was A) */
  int Bdash_flip_flag; /* hand_flag banked for EXX; passed to draw_crash (was B) */
  int Cdash;           /* hand_flag banked for EXX; passed to draw_crash (was C) */
  int C_hand_flag;     /* ahc.hand_step: current animation step 0..6 (was C) */
  int A_hand_frame;    /* animation frame index derived from ahc.hand_delay/step (was A) */
  int B_hand_frame;    /* reset delay value: 2 normally, 3 on step 2 (was B) */
  int C_hand_frame;    /* copy of A_hand_frame used for the second draw_crash_unflipped call (was C) */

  A_hand_flag = state->hand_flag;
  if (A_hand_flag == HANDFLAG_NONE)
    return;

  if (A_hand_flag != HANDFLAG_ANIMATING)
  {
    // Show the "stop" hand

    // EXX BANK
    Bdash_flip_flag = A_hand_flag;
    Cdash           = A_hand_flag;
    // EXX UNBANK

    /* The hand is drawn from whichever sprite matches the car's angle.
     * turn_speed is 0/1/2 for straight/turn/turn hard ($A250, set at $B2FA
     * from the turning force), so only a hard turn needs the angled pair at
     * 37/38, chosen by flip_car; everything else uses the straight-on hand.
     */
    if (state->turn_speed != 2)
      draw_crash(state, 36, Bdash_flip_flag, Cdash); /* tail call */
    else
      draw_crash(state, state->flip_car + 37, Bdash_flip_flag, Cdash); /* tail call */
    return;
  }

  // Start the animation
  C_hand_flag  = state->ahc.hand_step; // zeroed in start_chase
  A_hand_frame          = state->ahc.hand_delay - 1; // hand animation frame
  state->ahc.hand_delay = A_hand_frame;
  if (A_hand_frame == 0)
  {
    B_hand_frame = 2;
    A_hand_frame = ++C_hand_flag;
    if (A_hand_frame < 4)
    {
      C_hand_flag = ++A_hand_frame;
      if (A_hand_frame == 2)
        B_hand_frame++;
    }
    state->ahc.hand_delay = B_hand_frame;
  }
  state->ahc.hand_step = C_hand_flag;

  if (A_hand_frame >= 7)
  {
    // Hide the "stop" hand
    state->hand_flag = HANDFLAG_NONE;
    return;
  }

  if (state->turn_speed != 2)
    A_hand_frame = 6;
  else
    // $B4A9-$B4B1 computes flip_car * 7 + 13 by RLCA x3 then SUB B.
    A_hand_frame = (state->flip_car * 7) + 13;

  /* Same angle-matching as the static hand above, one base per car angle: 6
   * straight-on, 13 or 20 for the two hard-turn directions. The step index
   * then selects the frame within that run of seven.
   */
  A_hand_frame += C_hand_flag;
  // PUSH AF
  draw_crash_unflipped(state, A_hand_frame);
  // POP AF
  C_hand_frame = A_hand_frame;
  A_hand_flag  = state->ahc.hand_step;
  if (A_hand_flag < 4)
  {
    // A < 4
    A_hand_flag = ++C_hand_frame;
    draw_crash_unflipped(state, A_hand_flag); /* tail call */
  }
  else
  {
    state->cherry_light = 1;
  }
}

/**
 * $B4CC: Start chase
 *
 * Triggers when the perp vehicle is first sighted. Resets the hand animation
 * state (ahc.hand_step, ahc.hand_delay) and sets hand_flag to
 * HANDFLAG_ANIMATING. Enables sighted_flag (flashing lights and smash bar).
 * Resets the time limit (15 sixteenths, BCD 60 seconds). Toggles the marquee
 * left light brightness, shows the sighting overlay message, and starts the
 * siren.
 */
static void start_chase(chqstate_t *state)
{
  // clang-format off
  /** $8CB2: sighting_message */
  static const u8 sighting_message[36] = {
    0x01, 0x1E, 0x02,
    attribute_BLACK_OVER_BLACK,
    CHQBACKBUF(0xF023),
    ZXATTRS(0x5943),
    'S', 'I', 'G', 'H', 'T', 'I', 'N', 'G', ' ', 'O', 'F', ' ', 'T', 'A', 'R', 'G', 'E', 'T', ' ', 'V', 'E', 'H', 'I', 'C', 'L', 'E' | EOS,
    0, 0
  };
  // clang-format on

  state->ahc.hand_step = 0;
  // Starts the animation that puts the cherry light on the roof
  state->hand_flag = HANDFLAG_ANIMATING;
  // Enable flashing lights and smash bar
  state->sighted_flag = 1;
  /* Frames to hold each animation step, not a frame index: ahc_check_hand_flag
   * counts it down and only advances ahc.hand_step when it reaches zero.
   */
  state->ahc.hand_delay = 2;

  state->session.subsecond_ticks = SUBSECOND_TICKS_PER_SECOND;
  state->session.time_bcd        = CHASE_TIME_BCD;

  // Toggle the left light's brightness
  toggle_light_brightness(state, ADDRTOATTRS(MARQUEELIGHT_LEFT_ATTR_ADDR));

  // Show the "SIGHTING OF TARGET VEHICLE" message
  setup_overlay_messages(state, &sighting_message[0]);

  start_siren_hook(state); /* tail call */
}

/**
 * $B4F0: Smash
 *
 * Called each time the hero car rams the perp. Advances the
 * smash_cycling_counter (0..3) to select the next debris sub-table, resets the
 * debris frame counter to 9, and increments smash_counter. When smash_counter
 * reaches SMASHCOUNTER_MAX the perp is fully smashed via fully_smashed; one
 * below that triggers a "one more time" chatter. Updates smash_level (0..6)
 * from a stepped threshold table of hit counts.
 */
static void smash(chqstate_t *state)
{
  int counter; /* smash_cycling_counter incremented mod 4; selects debris sub-table (was A) */
  int hits;    /* smash_counter after increment: total ram count this stage (was A) */
  int level;   /* smash_level 0..6 derived from hit count thresholds (was C) */

  counter                      = (state->smash_cycling_counter + 1) & 3;
  state->smash_cycling_counter = counter;

  // Setup debris_table entry in draw_debris
  state->dd.subtables_start = &state->debris_table[counter * 3];
  state->dd.frame_counter   = 9; // set counter

  hits = state->smash_counter + 1;
  if (hits >= SMASHCOUNTER_MAX)
  {
    fully_smashed(state); /* tail call */
    return;
  }
  if (hits == SMASHCOUNTER_MAX - 1)
    start_chatter(state, 10, &chatterblk_raymond_one_more_time[0]);
  state->smash_counter = hits;

  /* Conv: the Z80 walks a chain of INC C / CP n / JR C tests ($B525-$B543);
   * each test becomes one arm here, in the same order.
   */
  if (hits == 0)      level = 0;
  else if (hits < 4)  level = 1;
  else if (hits < 7)  level = 2;
  else if (hits < 11) level = 3;
  else if (hits < 14) level = 4;
  else if (hits < 17) level = 5;
  else                level = 6;
  state->smash_level = level;
}

/**
 * $B549: Draw debris
 *
 * Draws the three debris pieces that fly off when the perp is rammed.
 * dd.frame_counter counts down from 9; when it reaches zero the
 * function returns early and draws nothing. Each of the three sub-tables
 * pointed to by dd.subtables_start holds a 0..3 per-piece cycling
 * counter followed by a 9-entry y/x position table. The counter selects the
 * bitmap frame (12 bytes per frame in bitmap_debris); the current
 * dd.frame_offset selects the y/x pair within the sub-table. Each piece is
 * drawn via draw_masked_sprite at 6×1 bytes masked.
 */
static void draw_debris(chqstate_t *state)
{
  // clang-format off
  /**
   * $CEAA-$CED9: four 12-byte debris frames, contiguous in the original binary.
   * draw_debris indexes this as one 48-byte table (frame * 12), so it must stay
   * a single array; C does not guarantee the relative placement of four
   * separate globals.
   */
  static const pixel_t bitmap_debris[4][2 * 6] = {
    { // $CEAA
      XXXX___X, ____XXX_,
      _______X, XXXX__X_,
      ________, X______X,
      ________, X_____XX,
      X______X, _X__XXX_,
      XX__XXXX, __XX____
    },
    { // $CEB6
      XXX___XX, ___XXX__,
      X______X, _XXX_XX_,
      X______X, _X____X_,
      X______X, _X____X_,
      XX_____X, __X_XXX_,
      XX__XXXX, __XX____
    },
    { // $CEC2
      XXX__XXX, ___XX___,
      XX___XXX, __X_X___,
      XX____XX, __X__X__,
      XX____XX, __X__X__,
      XXX___XX, ___X_X__,
      XXXX_XXX, ____X___
    },
    { // $CECE
      XXX___XX, ___XXX__,
      X______X, _XXX_XX_,
      X______X, _X____X_,
      X______X, _X____X_,
      XX_____X, __X_XXX_,
      XX__XXXX, __XX____
    }
  };
  // clang-format on

  int       A_frame_counter;   /* dd.frame_counter: counts 9..1, 0=skip (was A) */
  int       B_iterations;      /* loop counter: 3 debris pieces per smash (was B) */
  u8      **HL_subtables;      /* pointer walking dd.subtables_start array (was HL) */
  u8       *DE_subtable;       /* pointer into the current debris sub-table (was DE) */
  int       BC_frame_offset;   /* piece cycling counter x 12: byte offset into bitmap_debris (was BC) */
  int       HL_offset;         /* dd.frame_offset: selects y/x pair within the sub-table (was HL) */
  u8       *HL_subtable;       /* pointer to the y byte in the sub-table position entry (was HL) */
  u8        D_y;               /* y screen position for this debris piece (was D) */
  u8        E_x;               /* x screen position for this debris piece (was E) */
  const u8 *HL_bitmap;         /* pointer into bitmap_debris at the chosen frame offset (was HL) */
  int       B_height;          /* sprite height: 6 rows (was B) */
  u8        C_width_bytes;     /* sprite width in bytes: 1 (was C) */
  int       BCdash;            /* shadow BC banked at EXX: 0 for no extra offset (was BC) */
  u8        Edash_width_bytes; /* shadow E banked at EXX: 1 byte wide (was E) */

  A_frame_counter = state->dd.frame_counter;
  if (A_frame_counter == 0)
    return;
  state->dd.frame_counter = --A_frame_counter;

  state->dd.frame_offset = A_frame_counter * 2;

  B_iterations = 3;
  HL_subtables = state->dd.subtables_start;
  do
  {
    // PUSH BC
    DE_subtable = *HL_subtables++;
    // PUSH HL

    // First sub-table byte seems to be a 0..3 counter
    A_frame_counter = (*DE_subtable + 1) & 3;
    *DE_subtable++  = A_frame_counter;

    BC_frame_offset = A_frame_counter * 12; // sizeof bitmap_debris images
    HL_offset       = state->dd.frame_offset;

    // BC_frame_offset = C_frame_offset;
    HL_subtable = DE_subtable + HL_offset;
    D_y         = *HL_subtable++;
    E_x         = *HL_subtable;

    HL_bitmap = &bitmap_debris[0][0] + BC_frame_offset;

    /* bitmap_debris is [4][2 * 6]: four frames of six rows, each row one mask
     * byte plus one data byte. So the sprite really is a single byte wide.
     */
    B_height      = 6; // rows
    C_width_bytes = 1;
    // EXX - bank
    BCdash            = 0;
    Edash_width_bytes = 1;
    // EXX - unbank
    draw_masked_sprite(state,
                       B_height,
                       C_width_bytes,
                       D_y,
                       E_x,
                       HL_bitmap,
                       BCdash >> 8,
                       BCdash & 0xFF,
                       Edash_width_bytes);

    /* POP HL // addr
     * POP BC // iterations
     */
  }
  while (--B_iterations > 0);
}

/**
 * $B58E: Draw hero car
 *
 * Draws the full hero car sprite at its current vertical position. First draws
 * the shadow (56-px wide) at y=120. Computes the car body index (0..8) from
 * turn_speed, [B_wobble] and dhc.pitch, looks up the hero_car_parts entry,
 * computes the back-buffer address from the adjusted y, then calls plot_sprite
 * or plot_sprite_flipped depending on flip_car. Finishes by drawing the
 * windscreen, wheels and both side panels via draw_hero_car_part.
 *
 * \param[in] A_turn_speed Turning speed index 0..2: straight/turn/turn-hard.
 *                         (was A)
 * \param[in] B_wobble     Vertical wobble offset added to car body index.
 *                         (was B)
 */
static void draw_hero_car(chqstate_t *state, int A_turn_speed, int B_wobble)
{
  // clang-format off
  /** $D40D: bitmap_hero_centre_straight */
  static const pixel_t bitmap_hero_centre_straight[5 * 14] = {
    XXXXXXXX, XXXXXXX_, ________, __XXXXXX, XXXXXXXX,
    XXXXXXXX, XXXXXXX_, ________, __XXXXXX, XXXXXXXX,
    XXXXXXXX, XXXXXXX_, ________, __XXXXXX, XXXXXXXX,
    XXXXXXXX, XXXXXXXX, XXXXXXXX, XXXXXXXX, XXXXXXXX,
    XXXXXXXX, XXXXXXXX, XXXXXXXX, XXXXXXXX, XXXXXXXX,
    X_______, ___XXXXX, XXXXXXXX, XXXXXX__, ________,
    _X_X_XXX, XX_XXXXX, XXXXXXXX, XXXXXX_X, XXXX_X_X,
    X_X_X___, __XXXXXX, XXX_X_XX, XXXXXXX_, ____X_X_,
    _X_XX___, __XXXXXX, XXX___XX, XXXXXXX_, ____XX_X,
    XXXXXXXX, XXXXXXXX, XXXXXXXX, XXXXXXXX, XXXXXXXX,
    XXXXX_XX, XXXXXXXX, XXXXXXXX, XXXXXXXX, XXX_XXXX,
    XXXXX__X, XXXXXXXX, XXXXXXXX, XXXXXXXX, XX__XXXX,
    XXXXX___, ________, ________, ________, ____XXXX,
    __XX_XXX, XXXXXXXX, XXXXXXXX, XXXXXXXX, XXXX_XX_
  };

  /** $D453: bitmap_hero_centre_straight_right */
  static const pixel_t bitmap_hero_centre_straight_right[5 * 17] = {
    XXXXXXX_, XX__XXXX, XXXXXXXX, XX_XX__X, XXXXXXXX,
    XXXXXXXX, ___XX___, ________, XXX___XX, XXXXXXXX,
    XXXXXXXX, XXXXX___, ________, XXXXXXXX, XXXXXXXX,
    XXXXXXXX, XXXXX___, ________, XXXXXXXX, XXXXXXXX,
    XXXXXXXX, XXXXX___, ________, XXXXXXXX, XXXXXXXX,
    XXXXXXXX, XXXXXXXX, XXXXXXXX, XXXXXXXX, XXXXXXXX,
    XXXXXXXX, XXXXXXXX, XXXXXXXX, XXXXXXXX, XXXXXXXX,
    ________, _XXXXXXX, XXXXXXXX, XXXX____, ______XX,
    _X_XXXXX, _XXXXXXX, XXXXXXXX, XXXX_XXX, XX_X_X_X,
    X_X_____, XXXXXXXX, X_X_XXXX, XXXXX___, __X_X_XX,
    _XX_____, XXXXXXXX, X___XXXX, XXXXX___, __XX_X_X,
    XXXXXXXX, XXXXXXXX, XXXXXXXX, XXXXXXXX, XXXXXXXX,
    XXX_XXXX, XXXXXXXX, XXXXXXXX, XXXXXXXX, X_XXXXXX,
    XXX___XX, XXXXXXXX, XXXXXXXX, XXXXXXXX, X_XXXXXX,
    XXX_____, ________, ________, ________, __XXXXXX,
    _XXXXXXX, XXXXXXXX, XXXXXXXX, XXXXXXXX, XXXXXXX_,
    ___XXXXX, _XXXXXXX, XX__X_X_, XXXXXXXX, ___XX___
  };

  /** $D4A8: bitmap_hero_centre_straight_right_hard */
  static const pixel_t bitmap_hero_centre_straight_right_hard[5 * 16] = {
    XXXX_XX_, _XXXXXXX, XXXXXXX_, XX___XXX, XXXXXXXX,
    XXXXX___, XXX_____, ______XX, ____XXXX, XXXXXXXX,
    XXXXXXXX, XXX_____, ______XX, XXXXXXXX, XXXXXXXX,
    XXXXXXXX, XXX_____, ______XX, XXXXXXXX, XXXXXXXX,
    XXXXXXXX, XXX_____, ______XX, XXXXXXXX, XXXXXXXX,
    XXXXXXXX, XXXXXXXX, XXXXXXXX, XXXXXXXX, XXXXXXXX,
    XXXXXXXX, XXXXXXXX, XXXXXXXX, XXXXXXXX, XXXXXXXX,
    _______X, XXXXXXXX, XXXXXXXX, XX______, ____XXXX,
    _XXXXX_X, XXXXXXXX, XXXXXXXX, XX_XXXXX, _X_X_XXX,
    X_____XX, XXXXXXX_, X_XXXXXX, XXX_____, X_X_XXXX,
    X_____XX, XXXXXXX_, __XXXXXX, XXX_____, XX_X_XXX,
    XXXXXXXX, XXXXXXXX, XXXXXXXX, XXXXXXXX, XXXXXXXX,
    X__XXXXX, XXXXXXXX, XXXXXXXX, XXXXXXX_, XXXXXXXX,
    X____XXX, XXXXXXXX, XXXXXXXX, XXXXXXX_, _XXXXXXX,
    X_______, ________, ________, ________, _XXXXXXX,
    _XXXXXXX, XXXXXXXX, XXXXXXXX, XXXXXXXX, XXX__XXX
  };

  /** $D4F8: bitmap_hero_centre_up */
  static const pixel_t bitmap_hero_centre_up[5 * 14] = {
    XXXXXXXX, XXXXXXX_, ________, __XXXXXX, XXXXXXXX,
    XXXXXXXX, XXXXXXXX, XXXXXXXX, XXXXXXXX, XXXXXXXX,
    XXXXXXXX, XXXXXXXX, XXXXXXXX, XXXXXXXX, XXXXXXXX,
    X_______, ___XXXXX, XXXXXXXX, XXXXXX__, ________,
    _X_X_XXX, XX_XXXXX, XXXXXXXX, XXXXXX_X, XXXX_X_X,
    X_X_X___, __XXXXXX, XXX_X_XX, XXXXXXX_, ____X_X_,
    _X_XX___, __XXXXXX, XXX___XX, XXXXXXX_, ____XX_X,
    XXXXXXXX, XXXXXXXX, XXXXXXXX, XXXXXXXX, XXXXXXXX,
    XXXXX_XX, XXXXXXXX, XXXXXXXX, XXXXXXXX, XXX_XXXX,
    XXXXX_XX, XXXXXXXX, XXXXXXXX, XXXXXXXX, XXX_XXXX,
    XXXXX___, ________, ________, ________, ____XXXX,
    XXXXXX__, ________, ________, ________, ___XXXXX,
    XXXXXXXX, XXXXXXXX, XXXXXXXX, XXXXXXXX, XXXXXXXX,
    __XXXXXX, XXXXXXXX, XXXXXXXX, XXXXXXXX, XXXXXXX_
  };

  /** $D53E: bitmap_hero_centre_up_right */
  static const pixel_t bitmap_hero_centre_up_right[5 * 17] = {
    XXXXXXXX, X__XX___, ________, XXXX__XX, XXXXXXXX,
    XXXXXXXX, XXXXX___, ________, XXXXXXXX, XXXXXXXX,
    XXXXXXXX, XXXXX___, ________, XXXXXXXX, XXXXXXXX,
    XXXXXXXX, XXXXXXXX, XXXXXXXX, XXXXXXXX, XXXXXXXX,
    XXXXXXXX, XXXXXXXX, XXXXXXXX, XXXXXXXX, XXXXXXXX,
    ________, _XXXXXXX, XXXXXXXX, XXXX____, ______XX,
    _X_XXXXX, _XXXXXXX, XXXXXXXX, XXXX_XXX, XX_X_X_X,
    X_X_____, XXXXXXXX, X_X_XXXX, XXXXX___, __X_X_XX,
    _XX_____, XXXXXXXX, X___XXXX, XXXXX___, __XX_X_X,
    XXXXXXXX, XXXXXXXX, XXXXXXXX, XXXXXXXX, XXXXXXXX,
    XXX_XXXX, XXXXXXXX, XXXXXXXX, XXXXXXXX, X_XXXXXX,
    XXX__XXX, XXXXXXXX, XXXXXXXX, XXXXXXXX, X_XXXXXX,
    XXX_____, ________, ________, ________, __XXXXXX,
    XXXX____, ________, ________, ________, __XXXXXX,
    XXXXXXXX, XXXXXXXX, XXXXXXXX, XXXXXXXX, XXXXXXXX,
    _XXXXXXX, XXXXXXXX, XXXXXXXX, XXXXXXXX, XXXXXXXX,
    ___XXXXX, XXXXXXXX, XXXXXXXX, XXXXXXXX, XX_XXX__
  };

  /** $D593: bitmap_hero_centre_up_right_hard */
  static const pixel_t bitmap_hero_centre_up_right_hard[5 * 15] = {
    XXXXXXXX, XXX_____, ______XX, XXXXXXXX, XXXXXXXX,
    XXXXXXXX, XXXXXXXX, XXXXXXXX, XXXXXXXX, XXXXXXXX,
    XXXXXXXX, XXXXXXXX, XXXXXXXX, XXXXXXXX, XXXXXXXX,
    _______X, XXXXXXXX, XXXXXXXX, XX______, ____XXXX,
    _XXXXX_X, XXXXXXXX, XXXXXXXX, XX_XXXXX, _X_X_XXX,
    X_____XX, XXXXXXX_, X_XXXXXX, XXX_____, X_X_XXXX,
    X_____XX, XXXXXXX_, __XXXXXX, XXX_____, XX_X_XXX,
    XXXXXXXX, XXXXXXXX, XXXXXXXX, XXXXXXXX, XXXXXXXX,
    X_XXXXXX, XXXXXXXX, XXXXXXXX, XXXXXXX_, XXXXXXXX,
    X___XXXX, XXXXXXXX, XXXXXXXX, XXXXXXX_, XXXXXXXX,
    X_______, ________, ________, ________, _XXXXXXX,
    XXX_____, ________, ________, ________, _XXXXXXX,
    _XXXXXXX, XXXXXXXX, XXXXXXXX, XXXXXXXX, XXXXXXXX,
    ___XXXXX, XXXXXXXX, XXXXXXXX, XXXXXXXX, XX__XXXX,
    ____XXXX, XXXXXXXX, XXXXXXXX, XXXXXXXX, XX__XXX_
  };

  /** $D5DE: bitmap_hero_centre_down */
  static const pixel_t bitmap_hero_centre_down[5 * 14] = {
    XXXXXXXX, X____XXX, XXXXXXXX, XXXX____, XXXXXXXX,
    XXXXXXXX, X_XX_XX_, ________, __XX_XX_, XXXXXXXX,
    XXXXXXXX, XX__XXX_, ________, __XXX__X, XXXXXXXX,
    XXXXXXXX, XXXXXXX_, ________, __XXXXXX, XXXXXXXX,
    XXXXXXXX, XXXXXXX_, ________, __XXXXXX, XXXXXXXX,
    XXXXXXXX, XXXXXXXX, XXXXXXXX, XXXXXXXX, XXXXXXXX,
    XXXXXXXX, XXXXXXXX, XXXXXXXX, XXXXXXXX, XXXXXXXX,
    X_______, ___XXXXX, XXXXXXXX, XXXXXX__, ________,
    _X_X_XXX, XX_XXXXX, XXXXXXXX, XXXXXX_X, XXXX_X_X,
    X_X_X___, __XXXXXX, XXX_X_XX, XXXXXXX_, ____X_X_,
    _X_XX___, __XXXXXX, XXX___XX, XXXXXXX_, ____XX_X,
    XXXXXXXX, XXXXXXXX, XXXXXXXX, XXXXXXXX, XXXXXXXX,
    XXXXX_XX, XXXXXXXX, XXXXXXXX, XXXXXXXX, XX_XXXXX,
    __XXX__X, XXXXXXXX, XXXXXXXX, XXXXXXXX, X__XXXX_
  };

  /** $D624: bitmap_hero_centre_down_right */
  static const pixel_t bitmap_hero_centre_down_right[5 * 16] = {
    XXXXXXXX, XXXXXXXX, XXXXXXXX, XXXXXXXX, XXXXXXXX,
    XXXXXXXX, X__XXXXX, XXXXXXXX, XXXX__XX, XXXXXXXX,
    XXXXXXXX, ____XXXX, XXXXXXXX, XXX____X, XXXXXXXX,
    XXXXXXX_, XX_XX___, ________, XX_XX_XX, XXXXXXXX,
    XXXXXXXX, __XXX___, ________, XXX__XXX, XXXXXXXX,
    XXXXXXXX, XXXXX___, ________, XXXXXXXX, XXXXXXXX,
    XXXXXXXX, XXXXX___, ________, XXXXXXXX, XXXXXXXX,
    XXXXXXXX, XXXXXXXX, XXXXXXXX, XXXXXXXX, XXXXXXXX,
    XXXXXXXX, XXXXXXXX, XXXXXXXX, XXXXXXXX, XXXXXXXX,
    ________, _XXXXXXX, XXXXXXXX, XXXX____, ______XX,
    _X_XXXXX, _XXXXXXX, XXXXXXXX, XXXX_XXX, XX_X_X_X,
    X_X_____, XXXXXXXX, X_X_XXXX, XXXXX___, __X_X_XX,
    _XX_____, XXXXXXXX, X___XXXX, XXXXX___, __XX_X_X,
    XXXXXXXX, XXXXXXXX, XXXXXXXX, XXXXXXXX, XXXXXXXX,
    XXX_XXXX, XXXXXXXX, XXXXXXXX, XXXXXXXX, X_XXXXXX,
    _XX___XX, XXXXXXXX, XXXXXXXX, XXXXXXXX, X_XXXX__
  };

  /** $D674: bitmap_hero_centre_down_right_hard */
  static const pixel_t bitmap_hero_centre_down_right_hard[5 * 16] = {
    XXXXXXXX, XXXXXXXX, XXXXXXXX, XXXXXXXX, XXXXXXXX,
    XXXXXXX_, _XXXXXXX, XXXXXXXX, XX__XXXX, XXXXXXXX,
    XXXXX___, __XXXXXX, XXXXXXXX, _____XXX, XXXXXXXX,
    XXXX_XX_, _XX_____, ______X_, XX__XXXX, XXXXXXXX,
    XXXXX___, XXX_____, ______XX, ___XXXXX, XXXXXXXX,
    XXXXXXXX, XXX_____, ______XX, XXXXXXXX, XXXXXXXX,
    XXXXXXXX, XXX_____, ______XX, XXXXXXXX, XXXXXXXX,
    XXXXXXXX, XXXXXXXX, XXXXXXXX, XXXXXXXX, XXXXXXXX,
    XXXXXXXX, XXXXXXXX, XXXXXXXX, XXXXXXXX, XXXXXXXX,
    _______X, XXXXXXXX, XXXXXXXX, XX______, ____XXXX,
    _XXXXX_X, XXXXXXXX, XXXXXXXX, XX_XXXXX, _X_X_XXX,
    X_____XX, XXXXXXX_, X_XXXXXX, XXX_____, X_X_XXXX,
    X_____XX, XXXXXXX_, __XXXXXX, XXX_____, XX_X_XXX,
    XXXXXXXX, XXXXXXXX, XXXXXXXX, XXXXXXXX, XXXXXXXX,
    X__XXXXX, XXXXXXXX, XXXXXXXX, XXXXXXX_, _XXXXXXX,
    X____XXX, XXXXXXXX, XXXXXXXX, XXXXXXX_, _XXXXXXX
  };

  /** $D6C4: bitmap_hero_top_straight */
  static const pixel_t bitmap_hero_top_straight[5 * 2 * 9] = {
    XX__XX__, ___X__XX, XX______, __XXXXXX, __X_X_X_, XX_X_X_X, _______X, XXXXXXX_, X__XX__X, _XX__X__,
    XXX__X__, ____X_XX, XXX_____, ___XXXXX, XXXXXXXX, ________, X_____XX, _XXXXX__, X__X__XX, _XX_X___,
    XXX__XX_, ____X__X, _XX_____, X__XXXXX, _XXXXXXX, X_______, ______XX, XXXXXX__, __XX__XX, XX__X___,
    XXXX__X_, _____X_X, _XX_____, X__XXXXX, _X_____X, X_XXXXX_, ______XX, XXXXXX__, __X__XXX, XX_X____,
    XXXXX__X, ______X_, __X_____, XX_XXXXX, _X_____X, X_XXXXX_, ______X_, XXXXXX_X, _X__XXXX, X_X_____,
    XXXXXX__, _______X, ___X____, XXX_XXXX, XXXX_XXX, ____X___, X____X__, _XXXX_XX, ___XXXXX, XX______,
    XXXXXXX_, ________, ________, _XXXXXXX, ________, XXXXXXXX, ________, XXXXXXXX, __XXXXXX, ________,
    XXXXXXXX, ________, X_______, ___XXXXX, ________, XXXXXXXX, ________, XXXXXX__, XXXXXXXX, ________,
    XXXXXXXX, ________, XXX_____, ________, ________, ________, ______XX, ________, XXXXXXXX, ________
  };

  /** $D71E: bitmap_hero_bottom_straight */
  static const pixel_t bitmap_hero_bottom_straight[5 * 2 * 6] = {
    XXX_____, ___XXXXX, XXXXXXXX, ________, XXXXXXXX, ________, XXXXXXXX, ________, X_____XX, _XXXXX__,
    XX______, __X_____, _XXXXXXX, X_______, XXXXXXXX, ________, XXXXXXXX, ________, _______X, X_____X_,
    X_______, _X_X_X_X, ____XXXX, _XXX____, XXXXXXXX, ________, XXXXX___, _____XXX, ________, _X_X_X_X,
    X_______, _XXXXXXX, _____XXX, XX__X___, XXXXXXXX, ________, XXXX____, ____X__X, ________, XXXXXXXX,
    X_______, _XXXXXXX, ________, X_XX_XXX, ________, XXXXXXXX, ________, XXXX_XX_, ________, XXXXXXXX,
    X_______, _XXXXXXX, ________, XX__XXX_, ________, ________, ________, __XXX__X, ________, XXXXXXXX
  };

  /** $D75A: bitmap_hero_left_straight */
  static const pixel_t bitmap_hero_left_straight[1 * 2 * 14] = {
    XXXXXXX_, ________,
    XXXXXXX_, ________,
    XXXXXX__, _______X,
    XXXXXX__, _______X,
    XXXXX___, ______XX,
    XXXXX___, ______XX,
    XXXXX___, ______XX,
    XXXXX___, ______XX,
    XXXXX___, ______XX,
    XXXXX___, ______XX,
    XXXXXX__, _______X,
    XXXXXX__, _______X,
    XXXXXXX_, ________,
    XXXXXXXX, ________
  };

  /** $D776: bitmap_hero_right_straight */
  static const pixel_t bitmap_hero_right_straight[1 * 2 * 14] = {
    __XXXXXX, X_______,
    __XXXXXX, X_______,
    ___XXXXX, XX______,
    ___XXXXX, XX______,
    ____XXXX, XXX_____,
    ____XXXX, XXX_____,
    ____XXXX, _XX_____,
    ____XXXX, XXX_____,
    ____XXXX, _XX_____,
    ____XXXX, XXX_____,
    ___XXXXX, XX______,
    ___XXXXX, XX______,
    __XXXXXX, X_______,
    _XXXXXXX, ________
  };

  /** $D792: bitmap_hero_top_straight_right */
  static const pixel_t bitmap_hero_top_straight_right[5 * 2 * 8] = {
    XXX___XX, ____XX__, XXX_____, ___XXXXX, _XXXXXXX, X_______, XX____XX, __XXXX__, XXX__XXX, ___X____,
    XXXX__XX, _____X__, XXXX____, ____XXXX, _XXXXXXX, X_______, X______X, _XXXXXX_, XX___XXX, __XX____,
    XXXXX__X, ______X_, XXXX____, ____XXXX, __XX____, XX__XXXX, _______X, XXXXXXX_, XX__XXXX, __X_____,
    XXXXXX__, _______X, XXXX____, ____XXXX, __XX____, XX__XXXX, _______X, XXXXXXX_, X__XXXXX, _X______,
    XXXXXXX_, ________, _XXXX___, X____XXX, _XXXXX_X, X_____X_, XX____XX, __XXXX__, __XXXXXX, X_______,
    XXXXXXXX, ________, ________, _XXXXXXX, ________, XXXXXXXX, ________, XXXXXXXX, _XXXXXXX, ________,
    XXXXXXXX, ________, X_______, ___XXXXX, ________, XXXXXXXX, ________, XXXXXX__, XXXXXXXX, ________,
    XXXXXXXX, ________, XXX_____, ________, ________, ________, ______XX, ________, XXXXXXXX, ________
  };

  /** $D7E2: bitmap_hero_bottom_straight_right */
  static const pixel_t bitmap_hero_bottom_straight_right[5 * 2 * 4] = {
    XX_____X, __XXXXX_, XXXXXXXX, ________, XXXXXXXX, ________, XXXXXXXX, ________, _____XXX, XXXXX___,
    X_______, _X_____X, XXXXXXXX, ________, XXXXXXXX, ________, XXXXXXX_, _______X, ______XX, _____X__,
    ________, X_X_X_XX, ___XXXXX, XXX_____, XXXXXXXX, ________, XXX_____, ___XXXX_, _______X, X_X_XXX_,
    ________, XXXXXXXX, ____XXXX, ___X____, XXXXXXXX, ________, XX______, __X___XX, _______X, XXXXXXX_
  };

  /** $D80A: bitmap_hero_left_straight_left */
  static const pixel_t bitmap_hero_left_straight_left[1 * 2 * 13] = {
    XXXXXXX_, ________,
    XXXXXX__, _______X,
    XXXXXX__, _______X,
    XXXXX___, ______XX,
    XXXXX___, ______X_,
    XXXXX___, _______X,
    XXXXX___, ______X_,
    XXXXX___, _______X,
    XXXXX___, ______XX,
    XXXXXX__, _______X,
    XXXXXX__, _______X,
    XXXXXXX_, ________,
    XXXXXXXX, ________
  };

  /** $D824: bitmap_hero_right_straight_right */
  static const pixel_t bitmap_hero_right_straight_right[1 * 2 * 13] = {
    __XXXXXX, X_______,
    ___XXXXX, XX______,
    ____XXXX, XXX_____,
    _____XXX, XXXX____,
    _____XXX, XXXX____,
    _____XXX, XXXX____,
    _____XXX, XXXX____,
    _____XXX, XXXX____,
    _____XXX, XXXX____,
    ____XXXX, XXX_____,
    ____XXXX, XXX_____,
    ___XXXXX, XX______,
    __XXXXXX, ________
  };

  /** $D83E: bitmap_hero_top_straight_right_hard */
  static const pixel_t bitmap_hero_top_straight_right_hard[5 * 2 * 9] = {
    X_______, ___XXXXX, ________, XXXXXXXX, ______X_, XXXXXX_X, X_X_____, _X_XXXXX, ___XX___, XXX__XX_,
    XXX____X, _____XX_, X_XXXX__, _X____XX, ____XXXX, XXXX____, XXXXX___, _____XXX, __XXX__X, XX___X__,
    XXXXX__X, ______X_, X_XXXXX_, _X_____X, ____XXXX, XXXX____, XXXXX___, _____XXX, __XX__XX, XX__X___,
    XXXXXX__, _______X, XX_XXXX_, __X____X, _____XX_, XXXXX__X, ________, XXXXXXXX, __X__XXX, XX_X____,
    XXXXXXX_, ________, _X_XXXX_, X_X____X, _____XX_, XXXXX__X, ________, XXXXXXXX, _X__XXXX, X_X_____,
    XXXXXXXX, ________, ____XXXX, _XXX____, ____XXXX, XXXX____, X_XXX___, _X___XXX, X__XXXXX, _X______,
    XXXXXXXX, ________, X_______, __XXXXXX, ________, XXXXXXXX, ________, XXXXXXXX, __XXXXXX, X_______,
    XXXXXXXX, ________, XX______, ____XXXX, ________, XXXXXXXX, ________, XXXXXXXX, _XXXXXXX, ________,
    XXXXXXXX, ________, XXXX____, ________, ________, ________, ________, ________, XXXXXXXX, ________
  };

  /** $D898: bitmap_hero_bottom_straight_right_hard */
  static const pixel_t bitmap_hero_bottom_straight_right_hard[5 * 2 * 4] = {
    XX____XX, __XXXX__, XXXXXXXX, ________, XXXXXXXX, ________, XXXXXXX_, _______X, ____XXXX, XXXX____,
    X______X, _X____X_, XXXXXXXX, ________, XXXXXXXX, ________, XXXXXX__, ______X_, _____XXX, ____X___,
    ________, X_X_XXXX, XXXXXXXX, ________, XXXXXXXX, ________, ____X___, XXXX_X_X, ______XX, _X_XXX__,
    ________, XXXXX___, _XXXXXXX, X_______, XXXXXXX_, _______X, ________, ____XXXX, ______XX, XXXXXX__
  };

  /** $D8C0: bitmap_hero_left_straight_right_hard */
  static const pixel_t bitmap_hero_left_straight_right_hard[1 * 2 * 12] = {
    XXXXXXX_, ________,
    XXXXXX__, _______X,
    XXXXXX__, _______X,
    XXXXX___, ______XX,
    XXXXX___, ________,
    XXXXX___, _______X,
    XXXXX___, ______X_,
    XXXXX___, _______X,
    XXXXX___, ______XX,
    XXXXX___, ______XX,
    XXXXXX__, _______X,
    XXXXXXX_, ________
  };

  /** $D8D8: bitmap_hero_right_straight_right_hard */
  static const pixel_t bitmap_hero_right_straight_right_hard[1 * 2 * 15] = {
    _XXXXXXX, X_______,
    ___XXXXX, XX______,
    ____XXXX, XXX_____,
    _____XXX, XXXX____,
    _____XXX, XXXX____,
    ______XX, XXXXX___,
    ______XX, XXXXX___,
    ______XX, XXXXX___,
    ______XX, XXXXX___,
    ______XX, XXXXX___,
    ______XX, XXXXX___,
    ______XX, XXXXX___,
    _____XXX, XXXX____,
    ____XXXX, XXX_____,
    ___XXXXX, ________
  };

  /** $D8F6: bitmap_hero_top_up */
  static const pixel_t bitmap_hero_top_up[5 * 2 * 10] = {
    XX___XX_, ___XX__X, ________, XXXXXXXX, ________, XXXXXXXX, ________, XXXXXXXX, __XX___X, XX__XX__,
    XXX___X_, _____X_X, _X______, X_XXXXXX, __X_X_X_, XX_X_X_X, _______X, XXXXXXX_, __X___XX, XX_X____,
    XXXX__X_, _____X_X, _X______, X_XXXXXX, XXXXXXXX, ________, X_____X_, _XXXXX_X, _XX__XXX, X__X____,
    XXXXX___, ______XX, _XX_____, X__XXXXX, XXXXXXXX, ________, X_____XX, _XXXXX__, _X__XXXX, X_X_____,
    XXXXX___, ______XX, _XX_____, X__XXXXX, _X_____X, X_XXXXX_, ______XX, XXXXXX__, ____XXXX, XXX_____,
    XXXXXX__, _______X, __X_____, XX_XXXXX, _X_____X, X_XXXXX_, ______XX, XXXXXX__, ___XXXXX, XX______,
    XXXXXXX_, ________, ________, XXXXXXXX, ________, XXXXXXXX, ______X_, XXXXXX_X, __XXXXXX, X_______,
    XXXXXXXX, ________, ________, _XXXXXXX, ________, XXXXXXXX, ________, XXXXXXXX, _XXXXXXX, ________,
    XXXXXXXX, ________, X_______, ___XXXXX, ________, XXXXXXXX, ________, XXXXXX__, XXXXXXXX, ________,
    XXXXXXXX, ________, XXX_____, ________, ________, ________, ______XX, ________, XXXXXXXX, ________
  };

  /** $D95A: bitmap_hero_bottom_up */
  static const pixel_t bitmap_hero_bottom_up[5 * 2 * 6] = {
    XXX_____, ___XXXXX, _X__XXXX, X_XX____, XXXXXXXX, ________, XXXXX__X, _____XX_, ______XX, XXXXXX__,
    XX______, __X_____, ______XX, XX__XX__, XXXXXXXX, ________, XXXX____, ____X__X, _______X, X_____X_,
    X_______, _X_X_X_X, ________, X_XX_XXX, ________, XXXXXXXX, ________, XXXX_XX_, ________, XX_X_X_X,
    X_______, _XXXXXXX, ________, X____XX_, ________, ________, ________, __XX____, ________, XXXXXXXX,
    X_______, _XXXXXXX, ________, XX__XXX_, ________, ________, ________, __XXX__X, ________, XXXXXXXX,
    X_______, _XXXXXXX, ________, XXXXXXX_, ________, ________, ________, __XXXXXX, ________, XXXXXXXX
  };

  /** $D996: bitmap_hero_left_up */
  static const pixel_t bitmap_hero_left_up[1 * 2 * 13] = {
    XXXXXXX_, ________,
    XXXXXX__, _______X,
    XXXXXX__, _______X,
    XXXXXX__, _______X,
    XXXXX___, ______XX,
    XXXXX___, ______XX,
    XXXXX___, ______XX,
    XXXXX___, ______XX,
    XXXXX___, ______XX,
    XXXXX___, ______XX,
    XXXXXX__, _______X,
    XXXXXX__, _______X,
    XXXXXXX_, ________
  };

  /** $D9B0: bitmap_hero_right_up */
  static const pixel_t bitmap_hero_right_up[1 * 2 * 14] = {
    __XXXXXX, X_______,
    ___XXXXX, XX______,
    ___XXXXX, XX______,
    ____XXXX, XXX_____,
    ____XXXX, _XX_____,
    ____XXXX, XXX_____,
    ____XXXX, _XX_____,
    ____XXXX, XXX_____,
    ____XXXX, XXX_____,
    ____XXXX, XXX_____,
    ___XXXXX, XX______,
    ___XXXXX, XX______,
    __XXXXXX, X_______,
    _XXXXXXX, ________
  };

  /** $D9CC: bitmap_hero_top_right */
  static const pixel_t bitmap_hero_top_right[5 * 2 * 9] = {
    XXX_____, _____XXX, ________, XXXXXXXX, ____X_X_, XXXX_X_X, X_______, _XXXXXXX, XXX___XX, ___X____,
    XXXX__XX, _____X__, XXX_____, ___XXXXX, _XXXXXXX, X_______, XX____XX, __XXXX__, XX__XXXX, __X_____,
    XXXXX__X, ______X_, XXXX____, ____XXXX, _XXXXXXX, X_______, X______X, _XXXXXX_, XX__XXXX, __X_____,
    XXXXXX__, _______X, XXXX____, ____XXXX, __XX____, XX__XXXX, _______X, XXXXXXX_, X__XXXXX, _X______,
    XXXXXXX_, ________, _XXX____, X___XXXX, __XX____, XX__XXXX, ________, XXXXXXXX, __XXXXXX, X_______,
    XXXXXXXX, ________, ________, _XXXXXXX, ________, XXXXXXXX, ________, XXXXXXXX, _XXXXXXX, ________,
    XXXXXXXX, ________, X_______, ___XXXXX, ________, XXXXXXXX, ________, XXXXXXX_, XXXXXXXX, ________,
    XXXXXXXX, ________, XXX_____, ______XX, ________, XXXXXXXX, _______X, XXXXX___, XXXXXXXX, ________,
    XXXXXXXX, ________, XXXXXX__, ________, ________, ________, _____XXX, ________, XXXXXXXX, ________
  };

  /** $DA26: bitmap_hero_bottom_right */
  static const pixel_t bitmap_hero_bottom_right[5 * 2 * 4] = {
    XX______, __XXXXXX, ___XXXXX, XXX_____, XXXXXXXX, ________, XXX_____, ___XXXXX, _____XXX, XXXXX___,
    X_______, _X_____X, ____XXXX, ___X____, XXXXXXXX, ________, XX______, __X___XX, ______XX, _____X__,
    ________, X_X_X_X_, ________, XX__XXXX, ________, XXXXXXXX, ________, XX_XX__X, _______X, X_X_XXX_,
    ________, XXXXXXXX, ________, ____X___, ________, ________, ________, XXX____X, _______X, XXXXXXX_
  };

  /** $DA4E: bitmap_hero_left_right */
  static const pixel_t bitmap_hero_left_right[1 * 2 * 12] = {
    XXXXXXX_, ________,
    XXXXXX__, _______X,
    XXXXXX__, ________,
    XXXXX___, _______X,
    XXXXX___, ______X_,
    XXXXX___, _______X,
    XXXXX___, ______XX,
    XXXXX___, ______XX,
    XXXXX___, ______XX,
    XXXXXX__, _______X,
    XXXXXX__, _______X,
    XXXXXXX_, ________
  };

  /** $DA66: bitmap_hero_right_right */
  static const pixel_t bitmap_hero_right_right[1 * 2 * 14] = {
    __XXXXXX, X_______,
    ___XXXXX, XX______,
    ____XXXX, XXX_____,
    ____XXXX, XXX_____,
    _____XXX, XXXX____,
    _____XXX, XXXX____,
    _____XXX, XXXX____,
    _____XXX, XXXX____,
    _____XXX, XXXX____,
    _____XXX, XXXX____,
    ____XXXX, XXX_____,
    ____XXXX, XXX_____,
    ___XXXXX, XX______,
    __XXXXXX, ________
  };

  /** $DA82: bitmap_hero_up_right_hard */
  static const pixel_t bitmap_hero_up_right_hard[5 * 2 * 9] = {
    XXXX____, _____XXX, ________, XXXXXXXX, ______X_, XXXXXX_X, X_X_____, _X_XXXXX, _XXX___X, X___X___,
    XXXXX__X, ______X_, X_XXXX__, _X____XX, ____XXXX, XXXX____, XXXXX___, _____XXX, _XXX__XX, X___X___,
    XXXXXX__, _______X, X_XXXXX_, _X_____X, ____XXXX, XXXX____, XXXXX___, _____XXX, _XX__XXX, X__X____,
    XXXXXXX_, ________, _X_XXXX_, X_X____X, _____XX_, XXXXX__X, ________, XXXXXXXX, XX__XXXX, __X_____,
    XXXXXXXX, ________, ___XXXX_, _XX____X, _____XX_, XXXXX__X, ________, XXXXXXXX, X__XXXXX, _X______,
    XXXXXXXX, ________, X_______, __XXXXXX, ________, XXXXXXXX, ________, XXXXXXXX, ___XXXXX, XX______,
    XXXXXXXX, ________, XX______, ____XXXX, ________, XXXXXXXX, ________, XXXXXXXX, __XXXXXX, ________,
    XXXXXXXX, ________, XXXX____, ________, ________, XXXXXXXX, ________, XXXXX___, XXXXXXXX, ________,
    XXXXXXXX, ________, XXXXXXXX, ________, ________, ________, _____XXX, ________, XXXXXXXX, ________
  };

  /** $DADC: bitmap_hero_bottom_right_hard */
  static const pixel_t bitmap_hero_bottom_right_hard[5 * 2 * 6] = {
    XX__X___, __XX_XXX, XXXXXXXX, ________, XXXXXXXX, ________, ___XXXX_, XXX____X, ____XXXX, XXXX____,
    X_______, _X__X___, __XXXXXX, XX______, XXXXXXX_, _______X, ________, ___XXXX_, _____XXX, ____X___,
    ________, X_XX_XX_, ________, __XXXXXX, ________, XXXXXXX_, ________, XX___X_X, ______XX, _X_XXX__,
    ________, XXXXX___, ________, __X_____, ________, ______XX, ________, _____XXX, ______XX, XXXXXX__,
    ________, XXXXXXX_, ________, _XX_____, ________, ______XX, ________, XX__XXXX, _______X, XXXXXXX_,
    ________, XXXXXXXX, ________, XXX_____, ________, ______XX, ________, XXXXXXXX, ________, XXXXXXXX
  };

  /** $DB18: bitmap_hero_left_right_hard */
  static const pixel_t bitmap_hero_left_right_hard[1 * 2 * 11] = {
    XXXXXXX_, ________,
    XXXXXX__, _______X,
    XXXXXX__, ________,
    XXXXX___, _______X,
    XXXXX___, ______X_,
    XXXXX___, _______X,
    XXXXX___, ______XX,
    XXXXX___, ______XX,
    XXXXX___, ______XX,
    XXXXXX__, _______X,
    XXXXXXX_, ________
  };

  /** $DB2E: bitmap_hero_right_right_hard */
  static const pixel_t bitmap_hero_right_right_hard[1 * 2 * 15] = {
    ___XXXXX, XX______,
    ____XXXX, XXX_____,
    _____XXX, XXXX____,
    _____XXX, XXXX____,
    ______XX, XXXXX___,
    ______XX, XXXXX___,
    ______XX, XXXXX___,
    ______XX, XXXXX___,
    ______XX, XXXXX___,
    ______XX, XXXXX___,
    ______XX, XXXXX___,
    ______XX, XXXXX___,
    _____XXX, XXXX____,
    ____XXXX, XX______,
    __XXXXXX, ________
  };

  /** $DB4C: bitmap_hero_top_down */
  static const pixel_t bitmap_hero_top_down[5 * 2 * 8] = {
    XX______, ___XXX__, ________, ________, ________, ________, ________, ________, _______X, __XXXX__,
    XXX_____, ____XXXX, ________, XXXXXXXX, ________, XXXXXXXX, ________, XXXXXXXX, ______XX, XXXXX___,
    XXXX__X_, _____X_X, _XX_____, X__XXXXX, _X_____X, X_XXXXX_, _____XXX, XXXXX___, __X__XXX, XX_X____,
    XXXXX__X, ______X_, __XX____, XX__XXXX, XXXX_XXX, ____X___, X___XXX_, _XXX___X, _X__XXXX, X_X_____,
    XXXXXX__, _______X, ___X____, XXX_XXXX, ________, XXXXXXXX, _____X__, XXXXX_XX, ___XXXXX, XX______,
    XXXXXXX_, ________, ________, XXXXXXXX, ________, XXXXXXXX, ________, XXXXXXXX, __XXXXXX, X_______,
    XXXXXXXX, ________, ________, ___XXXXX, ________, XXXXXXXX, ________, XXXXXX__, _XXXXXXX, ________,
    XXXXXXXX, ________, XXX_____, ________, ________, ________, ______XX, ________, XXXXXXXX, ________
  };

  /** $DB9C: bitmap_hero_bottom_down */
  static const pixel_t bitmap_hero_bottom_down[5 * 2 * 6] = {
    XXX_____, ___XXXXX, XXXXXXXX, ________, XXXXXXXX, ________, XXXXXXXX, ________, X_____XX, _XXXXX__,
    XX______, __X_____, _XXXXXXX, X_______, XXXXXXXX, ________, XXXXXXXX, ________, _______X, X_____X_,
    X_______, _X_X_X_X, __XXXXXX, _X______, XXXXXXXX, ________, XXXXXXX_, _______X, ________, _X_X_X_X,
    X_______, _XXXXXXX, ____XXXX, XXXX____, XXXXXXXX, ________, XXXXX___, _____XXX, ________, XXXXXXXX,
    X_______, _XXXXXXX, ________, XXXXXXXX, ________, XXXXXXXX, ________, XXXXXXXX, ________, XXXXXXXX,
    X_______, _XXXXXXX, ________, XX__XXXX, ________, XXXXXXXX, ________, XXXXX__X, ________, XXXXXXXX
  };

  /** $DBD8: bitmap_hero_left_down */
  static const pixel_t bitmap_hero_left_down[1 * 2 * 13] = {
    XXXXXXX_, ________,
    XXXXXXX_, ________,
    XXXXXX__, _______X,
    XXXXXX__, _______X,
    XXXXX___, ______XX,
    XXXXX___, ______XX,
    XXXXX___, ______XX,
    XXXXX___, ______XX,
    XXXXX___, ______XX,
    XXXXX___, ______XX,
    XXXXXX__, _______X,
    XXXXXX__, _______X,
    XXXXXXX_, ________
  };

  /** $DBF2: bitmap_hero_right_down */
  static const pixel_t bitmap_hero_right_down[1 * 2 * 14] = {
    __XXXXXX, X_______,
    __XXXXXX, X_______,
    ___XXXXX, XX______,
    ___XXXXX, XX______,
    ____XXXX, XXX_____,
    ____XXXX, XXX_____,
    ____XXXX, XXX_____,
    ____XXXX, XXX_____,
    ____XXXX, _XX_____,
    ____XXXX, XXX_____,
    ___XXXXX, _X______,
    ___XXXXX, XX______,
    __XXXXXX, X_______,
    _XXXXXXX, ________
  };

  /** $DC0E: bitmap_hero_top_down_right */
  static const pixel_t bitmap_hero_top_down_right[5 * 2 * 8] = {
    X_______, ___X____, ________, ________, ________, ________, ________, ________, ______XX, __XXX___,
    XXX_____, ____XXXX, ________, XXXXXXXX, ________, XXXXXXXX, ________, XXXXXXXX, _____XXX, XXX_____,
    XXXX___X, ______X_, XXXX____, ____XXXX, __XX____, XX__XXXX, ________, XXXXXXXX, XX__XXXX, __X_____,
    XXXXXX__, _______X, XXXX____, ____XXXX, __XX____, XX__XXXX, _______X, XXXXXXX_, X__XXXXX, _X______,
    XXXXXXX_, ________, _XXXX___, X____XXX, _XXXXX_X, X_____X_, XX_____X, __XXXXX_, __XXXXXX, X_______,
    XXXXXXXX, ________, ________, _XXXXXXX, ________, XXXXXXXX, ________, XXXXXXXX, _XXXXXXX, ________,
    XXXXXXXX, ________, X_______, ___XXXXX, ________, XXXXXXXX, ________, XXXXX___, XXXXXXXX, ________,
    XXXXXXXX, ________, XXX_____, ________, ________, ________, _____XXX, ________, XXXXXXXX, ________
  };

  /** $DC5E: bitmap_hero_bottom_down_right */
  static const pixel_t bitmap_hero_bottom_down_right[5 * 2 * 4] = {
    XX_____X, __XXXXX_, XXXXXXXX, ________, XXXXXXXX, ________, XXXXXXXX, ________, _____XXX, XXXXX___,
    X_______, _X_____X, XXXXXXXX, ________, XXXXXXXX, ________, XXXXXXX_, _______X, ______XX, _____X__,
    ________, X_X_X_XX, _XXXXXXX, X_______, XXXXXXXX, ________, XXXXXX__, ______X_, _______X, X_X_XXX_,
    ________, XXXXXXXX, ___XXXXX, XXX_____, XXXXXXXX, ________, XXXX____, ____XXXX, _______X, XXXXXXX_
  };

  /** $DC86: bitmap_hero_left_down_right */
  static const pixel_t bitmap_hero_left_down_right[1 * 2 * 13] = {
    XXXXXXX_, ________,
    XXXXXX__, _______X,
    XXXXXX__, _______X,
    XXXXX___, ______XX,
    XXXXX___, ______XX,
    XXXXX___, ______XX,
    XXXXX___, ______X_,
    XXXXX___, _______X,
    XXXXX___, ______X_,
    XXXXX___, _______X,
    XXXXX___, ______XX,
    XXXXXX__, _______X,
    XXXXXXX_, ________
  };

  /** $DCA0: bitmap_hero_right_down_right */
  static const pixel_t bitmap_hero_right_down_right[1 * 2 * 13] = {
    __XXXXXX, ________,
    ___XXXXX, XX______,
    ____XXXX, XXX_____,
    _____XXX, XXXX____,
    _____XXX, XXXX____,
    _____XXX, XXXX____,
    _____XXX, XXXX____,
    _____XXX, XXXX____,
    _____XXX, XXXX____,
    ____XXXX, XXX_____,
    ____XXXX, XXX_____,
    ___XXXXX, XX______,
    __XXXXXX, ________
  };

  /** $DCBA: bitmap_hero_top_down_right_hard */
  static const pixel_t bitmap_hero_top_down_right_hard[5 * 2 * 8] = {
    ________, X_______, ________, ________, ________, ________, ________, ________, ___XX___, XXX__XX_,
    ________, _XXXXXXX, ________, XXXXXXXX, ________, XXXXXXXX, ________, XXXXXXXX, ___XX__X, XXX__X__,
    X______X, ______X_, X_XXXXX_, _X_____X, _____XX_, XXXXX__X, ________, XXXXXXXX, _XXX__XX, X___X___,
    XXXXXX__, _______X, XX_XXXX_, __X____X, _____XX_, XXXXX__X, ________, XXXXXXXX, _XX__XXX, X__X____,
    XXXXXXX_, ________, _X_XXXXX, X_X_____, _____XXX, XXXXX___, X_XX____, _X__XXXX, X___XXXX, _XX_____,
    XXXXXXXX, ________, ________, _XXXXXXX, ________, XXXXXXXX, ________, XXXXXXXX, ___XXXXX, X_______,
    XXXXXXXX, ________, X_______, ___XXXXX, ________, XXXXXXXX, ________, XXXXXXXX, _XXXXXXX, ________,
    XXXXXXXX, ________, XXX_____, ________, ________, ________, ________, ________, XXXXXXXX, ________
  };

  /** $DD0A: bitmap_hero_bottom_down_right_hard */
  static const pixel_t bitmap_hero_bottom_down_right_hard[5 * 2 * 4] = {
    XX____XX, __XXXX__, XXXXXXXX, ________, XXXXXXXX, ________, XXXXXXX_, _______X, ____XXXX, XXXX____,
    X______X, _X____X_, XXXXXXXX, ________, XXXXXXXX, ________, XXXXXX__, ______X_, _____XXX, ____X___,
    _______X, X_X_XXX_, XXXXXXXX, ________, XXXXXXXX, ________, XXXXX___, _____X_X, ______XX, _X_XXX__,
    ________, XXXXXXXX, ___XXXXX, XXX_____, XXXXXXXX, ________, XX______, __XXXXXX, ______XX, XXXXXX__
  };

  /** $DD32: bitmap_hero_left_down_right_hard */
  static const pixel_t bitmap_hero_left_down_right_hard[1 * 2 * 13] = {
    XXXXXXX_, ________,
    XXXXXX__, _______X,
    XXXXXX__, _______X,
    XXXXX___, ______XX,
    XXXXX___, ______XX,
    XXXXX___, ______XX,
    XXXXX___, ________,
    XXXXX___, _______X,
    XXXXX___, ______X_,
    XXXXX___, _______X,
    XXXXX___, ______XX,
    XXXXXX__, _______X,
    XXXXXXX_, ________
  };

  /** $DD4C: bitmap_hero_right_down_right_hard */
  static const pixel_t bitmap_hero_right_down_right_hard[1 * 2 * 15] = {
    __XXXXXX, XX______,
    ____XXXX, XXX_____,
    _____XXX, XXXX____,
    ______XX, XXXXX___,
    ______XX, XXXXX___,
    ______XX, XXXXX___,
    ______XX, XXXXX___,
    ______XX, XXXXX___,
    ______XX, XXXXX___,
    ______XX, XXXXX___,
    ______XX, XXXXX___,
    _____XXX, XXXX____,
    ____XXXX, XXX_____,
    ___XXXXX, X_______,
    _XXXXXXX, ________
  };

  /** $DD6A: bitmap_shadow_straight */
  static const pixel_t bitmap_shadow_straight[7 * 2 * 12] = {
    XXXXXX__, ______XX, ________, XXXXXXXX, ________, XXXXXXXX, ________, XXXXXXXX, ________, XXXXXXXX, ________, XXXXXXXX, ___XXXXX, XXX_____,
    XXXX____, ____XXXX, ________, XXXXXXXX, ________, XXXXXXXX, ________, XXXXXXXX, ________, XXXXXXXX, ________, XXXXXXXX, _____XXX, XXXXX___,
    XXX_____, ___XXXXX, ________, XXXXXXXX, ________, XXXXXXXX, ________, XXXXXXXX, ________, XXXXXXXX, ________, XXXXXXXX, ______XX, XXXXXX__,
    XXX_____, ___XXXXX, ________, XXXXXXXX, ________, XXXXXXXX, ________, XXXXXXXX, ________, XXXXXXXX, ________, XXXXXXXX, ______XX, XXXXXX__,
    XXXX____, ____XXXX, ________, XXXXXXXX, ________, XXXXXXXX, ________, XXXXXXXX, ________, XXXXXXXX, ________, XXXXXXXX, _____XXX, XXXXX___,
    XXXX____, ____XXXX, ________, XXXXXXXX, ________, XXXXXXXX, ________, XXXXXXXX, ________, XXXXXXXX, ________, XXXXXXXX, _____XXX, XXXXX___,
    XXXXX___, _____XXX, ________, XXXXXXXX, ________, XXXXXXXX, ________, XXXXXXXX, ________, XXXXXXXX, ________, XXXXXXXX, ____XXXX, XXXX____,
    XXXXX___, _____XXX, ________, XXXXXXXX, ________, XXXXXXXX, ________, XXXXXXXX, ________, XXXXXXXX, ________, XXXXXXXX, ____XXXX, XXXX____,
    XXXXXX__, ______XX, ________, XXXXXXXX, ________, XXXXXXXX, ________, XXXXXXXX, ________, XXXXXXXX, ________, XXXXXXXX, ___XXXXX, XXX_____,
    XXXXXX__, ______XX, ________, XXXXXXXX, ________, XXXXXXXX, ________, XXXXXXXX, ________, XXXXXXXX, ________, XXXXXXXX, ___XXXXX, XXX_____,
    XXXXXXX_, _______X, ________, XXXXXXXX, ________, XXXXXXXX, ________, XXXXXXXX, ________, XXXXXXXX, ________, XXXXXXXX, __XXXXXX, XX______,
    XXXXXXXX, ________, X_______, _XXXXXXX, ________, XXXXXXXX, ________, XXXXXXXX, ________, XXXXXXXX, ________, XXXXXXXX, XXXXXXXX, ________
  };

  /** $DE12: bitmap_shadow_turn_right */
  static const pixel_t bitmap_shadow_turn_right[7 * 2 * 12] = {
    XXXX____, ____XXXX, ________, XXXXXXXX, ________, XXXXXXXX, ________, XXXXXXXX, ________, XXXXXXXX, ________, XXXXXXXX, ___XXXXX, XXX_____,
    XXX_____, ___XXXXX, ________, XXXXXXXX, ________, XXXXXXXX, ________, XXXXXXXX, ________, XXXXXXXX, ________, XXXXXXXX, ____XXXX, XXXX____,
    XXX_____, ___XXXXX, ________, XXXXXXXX, ________, XXXXXXXX, ________, XXXXXXXX, ________, XXXXXXXX, ________, XXXXXXXX, _____XXX, XXXXX___,
    XXX_____, ___XXXXX, ________, XXXXXXXX, ________, XXXXXXXX, ________, XXXXXXXX, ________, XXXXXXXX, ________, XXXXXXXX, _____XXX, XXXXX___,
    XXXX____, ____XXXX, ________, XXXXXXXX, ________, XXXXXXXX, ________, XXXXXXXX, ________, XXXXXXXX, ________, XXXXXXXX, _____XXX, XXXXX___,
    XXXXX___, _____XXX, ________, XXXXXXXX, ________, XXXXXXXX, ________, XXXXXXXX, ________, XXXXXXXX, ________, XXXXXXXX, _____XXX, XXXXX___,
    XXXXXX__, ______XX, ________, XXXXXXXX, ________, XXXXXXXX, ________, XXXXXXXX, ________, XXXXXXXX, ________, XXXXXXXX, _____XXX, XXXXX___,
    XXXXXXX_, _______X, ________, XXXXXXXX, ________, XXXXXXXX, ________, XXXXXXXX, ________, XXXXXXXX, ________, XXXXXXXX, _____XXX, XXXXX___,
    XXXXXXXX, ________, ________, XXXXXXXX, ________, XXXXXXXX, ________, XXXXXXXX, ________, XXXXXXXX, ________, XXXXXXXX, _____XXX, XXXXX___,
    XXXXXXXX, ________, X_______, _XXXXXXX, ________, XXXXXXXX, ________, XXXXXXXX, ________, XXXXXXXX, ________, XXXXXXXX, _____XXX, XXXXX___,
    XXXXXXXX, ________, XX______, __XXXXXX, ________, XXXXXXXX, ________, XXXXXXXX, ________, XXXXXXXX, ________, XXXXXXXX, ____XXXX, XXXX____,
    XXXXXXXX, ________, XXXX____, ____XXXX, ________, XXXXXXXX, ________, XXXXXXXX, ________, XXXXXXXX, ________, XXXXXXXX, ___XXXXX, XXX_____
  };

  /** $DEBA: bitmap_shadow_turn_right_hard */
  static const pixel_t bitmap_shadow_turn_right_hard[7 * 2 * 12] = {
    XXXXXX__, ______XX, ________, XXXXXXXX, ________, XXXXXXXX, ________, XXXXXXXX, ________, XXXXXXXX, ________, XXXXXXXX, XXXXXXXX, ________,
    XXXX____, ____XXXX, ________, XXXXXXXX, ________, XXXXXXXX, ________, XXXXXXXX, ________, XXXXXXXX, ________, XXXXXXXX, __XXXXXX, XX______,
    XXX_____, ___XXXXX, ________, XXXXXXXX, ________, XXXXXXXX, ________, XXXXXXXX, ________, XXXXXXXX, ________, XXXXXXXX, ___XXXXX, XXX_____,
    XXX_____, ___XXXXX, ________, XXXXXXXX, ________, XXXXXXXX, ________, XXXXXXXX, ________, XXXXXXXX, ________, XXXXXXXX, ____XXXX, XXXX____,
    XXXX____, ____XXXX, ________, XXXXXXXX, ________, XXXXXXXX, ________, XXXXXXXX, ________, XXXXXXXX, ________, XXXXXXXX, _____XXX, XXXXX___,
    XXXXX___, _____XXX, ________, XXXXXXXX, ________, XXXXXXXX, ________, XXXXXXXX, ________, XXXXXXXX, ________, XXXXXXXX, _____XXX, XXXXX___,
    XXXXXXX_, _______X, ________, XXXXXXXX, ________, XXXXXXXX, ________, XXXXXXXX, ________, XXXXXXXX, ________, XXXXXXXX, ______XX, XXXXXX__,
    XXXXXXXX, ________, X_______, _XXXXXXX, ________, XXXXXXXX, ________, XXXXXXXX, ________, XXXXXXXX, ________, XXXXXXXX, ______XX, XXXXXX__,
    XXXXXXXX, ________, XXX_____, ___XXXXX, ________, XXXXXXXX, ________, XXXXXXXX, ________, XXXXXXXX, ________, XXXXXXXX, _______X, XXXXXXX_,
    XXXXXXXX, ________, XXXXX___, _____XXX, ________, XXXXXXXX, ________, XXXXXXXX, ________, XXXXXXXX, ________, XXXXXXXX, _______X, XXXXXXX_,
    XXXXXXXX, ________, XXXXXXX_, _______X, ________, XXXXXXXX, ________, XXXXXXXX, ________, XXXXXXXX, ________, XXXXXXXX, _______X, XXXXXXX_,
    XXXXXXXX, ________, XXXXXXXX, ________, X_______, _XXXXXXX, ________, XXXXXXXX, ________, XXXXXXXX, ________, XXXXXXXX, ______XX, XXXXXX__
  };

  /** $CEDA: hero_car_parts */
  static const carpart_t hero_car_parts[9][5] = {
    {
      {  6, 14, bitmap_hero_centre_straight },
      { 20,  9, bitmap_hero_top_straight    },
      {  0,  6, bitmap_hero_bottom_straight },
      {  6, 14, bitmap_hero_left_straight   },
      {  6, 14, bitmap_hero_right_straight  }
    },
    {
      {  4, 17, bitmap_hero_centre_straight_right },
      { 21,  8, bitmap_hero_top_straight_right    },
      {  0,  4, bitmap_hero_bottom_straight_right },
      {  7, 13, bitmap_hero_left_straight_left    },
      {  7, 13, bitmap_hero_right_straight_right  }
    },
    {
      {  4, 16, bitmap_hero_centre_straight_right_hard },
      { 20,  9, bitmap_hero_top_straight_right_hard    },
      {  0,  4, bitmap_hero_bottom_straight_right_hard },
      {  7, 12, bitmap_hero_left_straight_right_hard   },
      {  5, 15, bitmap_hero_right_straight_right_hard  }
    },
    {
      {  6, 14, bitmap_hero_centre_up },
      { 20, 10, bitmap_hero_top_up    },
      {  0,  6, bitmap_hero_bottom_up },
      {  6, 13, bitmap_hero_left_up   },
      {  6, 14, bitmap_hero_right_up  }
    },
    {
      {  4, 17, bitmap_hero_centre_up_right },
      { 21,  9, bitmap_hero_top_right       },
      {  0,  4, bitmap_hero_bottom_right    },
      {  7, 12, bitmap_hero_left_right      },
      {  6, 14, bitmap_hero_right_right     }
    },
    {
      {  6, 15, bitmap_hero_centre_up_right_hard },
      { 21,  9, bitmap_hero_up_right_hard        },
      {  0,  6, bitmap_hero_bottom_right_hard    },
      {  7, 11, bitmap_hero_left_right_hard      },
      {  6, 15, bitmap_hero_right_right_hard     }
    },
    {
      {  6, 14, bitmap_hero_centre_down },
      { 20,  8, bitmap_hero_top_down    },
      {  0,  6, bitmap_hero_bottom_down },
      {  6, 13, bitmap_hero_left_down   },
      {  6, 14, bitmap_hero_right_down  }
    },
    {
      {  4, 16, bitmap_hero_centre_down_right },
      { 20,  8, bitmap_hero_top_down_right    },
      {  0,  4, bitmap_hero_bottom_down_right },
      {  7, 13, bitmap_hero_left_down_right   },
      {  6, 13, bitmap_hero_right_down_right  }
    },
    {
      {  4, 16, bitmap_hero_centre_down_right_hard },
      { 20,  8, bitmap_hero_top_down_right_hard    },
      {  0,  4, bitmap_hero_bottom_down_right_hard },
      {  7, 13, bitmap_hero_left_down_right_hard   },
      {  5, 15, bitmap_hero_right_down_right_hard  }
    }
  };

  /** $CF8E: hero_car_shadow */
  static const carpart_t hero_car_shadow[3] = {
    { 0, 12, bitmap_shadow_straight        },
    { 0, 12, bitmap_shadow_turn_right      },
    { 0, 12, bitmap_shadow_turn_right_hard }
  };
  // clang-format on

  int              C_turn_speed;        /* copy of A_turn_speed preserved across shadow draw (was C) */
  u8               D_y;                 /* vertical screen position: 117 minus dhc.jump_y (was D) */
  int              A_car_direction;     /* body part index 0..8: turn + wobble + pitch (was A) */
  const carpart_t *HL_carpart;          /* pointer into hero_car_parts[A_car_direction] (was HL) */
  u8               E_y;                 /* adjusted y after subtracting car_y and part y offset (was E) */
  u16              DE_backbuf_addr;     /* back-buffer plot address derived from E_y (was DE) */
  int              Bdash_height;        /* sprite row count from carpart (was B') */
  const u8        *HL_bitmap_data;      /* pointer to car body bitmap data (was HL') */
  u8               A_width_bytes;       /* sprite byte width: 5 (was A) */
  u16              DE_bitmap_stride;    /* bitmap row stride: 5 (was DE') */
  u16              HLdash_backbuf_addr; /* copy of DE_backbuf_addr for plot call (was HL') */
  int              Adash_flip_car;      /* flip_car flag: 0=normal, 1=flipped (was A') */

  assert(A_turn_speed < 3);
  assert(B_wobble == 0 || B_wobble == 3);

  if (A_turn_speed == 0)
    state->flip_car = 0;

  C_turn_speed = A_turn_speed;
  // PUSH BC -- preserve C_turn_speed & B_wobble
  (void) draw_hero_car_part(state,
                            7, /* 56px wide */
                            120,
                            96,
                            &hero_car_shadow[A_turn_speed]);
  // POP BC -- restore

  /* 117 is the car's default vertical position. Smaller values make it move higher. */
  D_y = 117 - state->dhc.jump_y;

  /* Build an index into hero_car_parts[]. Valid indices are 0 to 8 inclusive. */
  A_car_direction = C_turn_speed + B_wobble + state->dhc.pitch;
  if (A_car_direction >= 9)
    A_car_direction -= 9;
  HL_carpart = &hero_car_parts[A_car_direction][0];

  /* Calculate the screen buffer address. */
  /* $B5C4 PUSH DE: only D is wanted. The Z80 has no 8-bit push, so E rides
   * along, and $B5FE overwrites the restored E with 104 before anything reads
   * it. */
  // PUSH DE -- preserve D_y
  E_y             = D_y - (state->car_y + HL_carpart->y);
  DE_backbuf_addr = (((E_y & 0x0F) | 0xF0) << 8) | (((E_y & 0x70) << 1) +
                   13); // Conv: merged to one stmt
  // INC HL
  Bdash_height = HL_carpart->rows;
  /* INC HL
   * orig only fetched low byte here allowing below PUSH to store HL_carpart
   */
  HL_bitmap_data = HL_carpart->bitmap; // Conv: shuffled around
  /* INC HL
   * PUSH HL_carpart .. saving halfway through address build
   * PUSH DE_backbuf_addr -- backbuffer plotaddr
   */

  A_width_bytes    = 5; // width & stride
  DE_bitmap_stride = 5;
  // EXX - Bank for plot_sprite (DE' = stride, HL' = address of bitmap data)
  HLdash_backbuf_addr =
      DE_backbuf_addr; /* was POP HL_backbuf_addr  -- backbuffer plotaddr */
  /* EX AF,AF'
   * $B5E9 EX AF,AF' banks the width (5) so that A is free to hold flip_car for
   * the test below; both branches swap it back before calling the plotter,
   * which takes the width in A. Same idiom as $B6E5 in draw_masked_sprite.
   */
  Adash_flip_car = state->flip_car;
  if (!Adash_flip_car)
  {
    // EX AF,AF' -- A is (width in bytes)
    plot_sprite(state,
                A_width_bytes,
                ADDRTOBACKBUF(HLdash_backbuf_addr),
                Bdash_height,
                DE_bitmap_stride,
                HL_bitmap_data);
  }
  else
  {
    // EX AF,AF'  -- unbank widthbytes
    HLdash_backbuf_addr--; // Adjust back buffer plot address to be a byte earlier
    plot_sprite_flipped(state,
                        A_width_bytes,
                        ADDRTOBACKBUF(HLdash_backbuf_addr),
                        Bdash_height,
                        DE_bitmap_stride,
                        HL_bitmap_data);
  }

  /* POP HL herocarpart ptr
   * POP DE car vert pos
   */
  HL_carpart++; // INC HL advance to next car part

  // Draw the windscreen (top) part
  HL_carpart = draw_hero_car_part(state, 5, D_y, 104, HL_carpart);
  // Draw the wheels
  HL_carpart = draw_hero_car_part(state, 5, D_y, 104, HL_carpart);
  // Draw left hand side
  HL_carpart = draw_hero_car_part(state, 1, D_y, (!state->flip_car) ? 96 : 144,
                                 HL_carpart);
  // Draw right hand side
  (void) draw_hero_car_part(state, 1, D_y, (state->flip_car) ? 96 : 144,
                            HL_carpart); /* was FALLTHROUGH */
}

/**
 * $B627: Draw a portion of the hero car
 *
 * Draws one car part (shadow, windscreen, wheels or side panel) by reading the
 * y-offset and row count from the carpart_t entry, subtracting the part's y
 * from [D_y], and calling draw_masked_sprite_rel_car. flip_car selects the
 * start offset (Cdash):
 * 0 when unflipped, [C_width_bytes] − 1 when flipped. Returns a pointer to the
 * next carpart_t entry so callers can chain draws.
 *
 * \param[in] C_width_bytes Sprite width in bytes; also the bitmap stride.
 *                          (was C)
 * \param[in] D_y           Base vertical screen position of the car body.
 *                          (was D)
 * \param[in] E_x           Horizontal screen position in pixels. (was E)
 * \param[in] HL_part       Pointer to the carpart_t entry to draw. (was HL)
 * \return                  Pointer to the following carpart_t entry. (was HL)
 */
static const carpart_t *draw_hero_car_part(chqstate_t      *state,
                                           int              C_width_bytes,
                                           int              D_y,
                                           int              E_x,
                                           const carpart_t *HL_part)
{
  int       A_y;                 /* copy of D_y: base y before part offset subtraction (was A) */
  u8        D_new_y;             /* A_y minus the part's y offset (was D) */
  int       B_height;            /* row count from the carpart entry (was B) */
  const u8 *HL_bitmap;           /* pointer to bitmap data from the carpart entry (was HL) */
  int       Bdash_flip_flag;     /* flip_car banked for EXX; passed on to the draw (was B') */
  u8        Edash_bitmap_stride; /* bitmap stride = C_width_bytes, banked at EXX (was E') */
  u8        Cdash;               /* start offset: 0 unflipped, C_width_bytes−1 flipped (was C') */

  A_y = D_y;
  // PUSH DE -- preserve x,y until return
  D_new_y  = A_y - HL_part->y;
  B_height = HL_part->rows;
  // PUSH HL_part -- orig stacks HL_part+1
  HL_bitmap = HL_part->bitmap;
  /* PUSH BC -- pres byte width
   * EXX BANK
   * POP BC -- restore byte width
   */
  Bdash_flip_flag = state->flip_car;
  /* $B63A LD E,C copies the byte width straight into the stride, so yes: for
   * hero car parts the two are always equal. $B63B-$B63F then sets C' to the
   * horizontal start column within the sprite -- 0 normally, or the last
   * column when flipped, so the flipped blit walks the rows backwards.
   */
  Edash_bitmap_stride = C_width_bytes;
  Cdash               = (Bdash_flip_flag) ? C_width_bytes - 1 : 0;
  // EXX UNBANK
  draw_masked_sprite_rel_car(state,
                             B_height,
                             C_width_bytes,
                             D_new_y,
                             E_x,
                             HL_bitmap,
                             Bdash_flip_flag,
                             Cdash,
                             Edash_bitmap_stride);
  /* POP HL_part
   * POP DE -- restore x,y
   */
  return HL_part + 1; // return next row
}

/**
 * $B648: Draw smoke
 *
 * Draws one turbo-exhaust smoke cloud. Looks up the frame in
 * hero_car_turbo_smoke[A_anim_frame]. Returns immediately if the car is airborne
 * (mhc.y_offset != 0). When unflipped, Cdash is set to 0 and x comes from
 * unflipped_x; when flipped, Cdash is width − 1 and x comes from flipped_x.
 * Draws via draw_masked_sprite_rel_car at y=119, centred at x + 127.
 *
 * \param[in] A_anim_frame    Index into hero_car_turbo_smoke[]. (was A)
 * \param[in] Adash_flip_flag Non-zero to draw flipped (left exhaust). (was A')
 */
static void draw_smoke(chqstate_t *state, int A_anim_frame, int Adash_flip_flag)
{
  // clang-format off
  /** $D20D: bitmap_turbo_1 */
  static const pixel_t bitmap_turbo_1[4 * 2 * 16] = {
    XX___XXX, __XXX___, XXXXXXXX, ________, XXXXXXXX, ________, XXXXXXXX, ________,
    X_______, _X__XXXX, ___XXXXX, XXX_____, XXXXXXXX, ________, XXXXXXXX, ________,
    ________, X______X, ______XX, _XXXXX__, ____XX__, XXXX__XX, _XXXXXXX, X_______,
    ________, X___X___, ________, __XX_XXX, ________, _XXXXXXX, ___XXXXX, XXX_____,
    X_______, _XXX____, ________, _X__XX__, ________, ____XXX_, ____XXXX, _XXX____,
    XXXX____, ____X_X_, ________, ____X___, ________, ______XX, _____XXX, __X_X___,
    XXXXX___, _____X__, ________, ________, ________, _______X, _____XXX, ____X___,
    XXXXXX__, ______X_, ________, __X_____, ________, _______X, _____XXX, ____X___,
    XXXXXX__, ______X_, ________, _X______, ________, ________, ____XXXX, __XX____,
    XXXXXXX_, _______X, ________, X___X___, ________, ________, ___XXXXX, __X_____,
    XXXXXXXX, ________, X_______, _XXX____, ________, ________, ____XXXX, ___X____,
    XXXXXXXX, ________, XXX_____, ___X____, ________, _______X, ____XXXX, ___X____,
    XXXXXXXX, ________, XXXX____, ____X__X, ________, X____XX_, ___XXXXX, X_X_____,
    XXXXXXXX, ________, XXXXX__X, _____XX_, ________, X__XX___, __XXXXXX, XX______,
    XXXXXXXX, ________, XXXXXXXX, ________, X_______, _XX___XX, XXXXXXXX, ________,
    XXXXXXXX, ________, XXXXXXXX, ________, XXX___XX, ___XXX__, XXXXXXXX, ________
  };

  /** $D28D: bitmap_turbo_2 */
  static const pixel_t bitmap_turbo_2[4 * 2 * 16] = {
    XX___XXX, __XXX___, XXXXXXXX, ________, XXXXXXXX, ________, XXXXXXXX, ________,
    X_______, _X___XXX, X__XXXXX, _XX_____, XXXX____, ____XXXX, XXXXXXXX, ________,
    ________, X_______, ______XX, X__XXX__, ________, XXXX___X, ____XXXX, XXXX____,
    ________, X____X__, ________, __XX_XXX, ________, XX______, _____XXX, XXXXX___,
    X_______, _XXXX___, ________, __X___XX, ________, ________, ______XX, _X_X_X__,
    XXXXX___, _____XX_, ________, _______X, ________, ________, ______XX, _X___X__,
    XXXXXX__, ______X_, ________, _X_____X, ________, ________, ______XX, _____X__,
    XXXXXXX_, _______X, ________, X_______, ________, X_______, ______XX, ____XX__,
    XXXXXXXX, ________, ________, XX______, ________, ________, _____XXX, __XXX___,
    XXXXXXXX, ________, XX______, __X_____, ________, ________, ____XXXX, ___X____,
    XXXXXXXX, ________, X_______, _X______, ________, ________, ____XXXX, ___X____,
    XXXXXXXX, ________, X_______, _X___X__, ________, _______X, _____XXX, ____X___,
    XXXXXXXX, ________, XX______, __XXX___, _______X, _____XX_, _____XXX, X___X___,
    XXXXXXXX, ________, XXXXX___, _____XX_, ________, X__X___X, ____XXXX, X__X____,
    XXXXXXXX, ________, XXXXXXX_, _______X, X__X___X, _XX_XXX_, ___XXXXX, XXX_____,
    XXXXXXXX, ________, XXXXXXXX, ________, XXXXXXXX, ________, XXXXXXXX, ________
  };

  /** $D30D: bitmap_turbo_3 */
  static const pixel_t bitmap_turbo_3[4 * 2 * 16] = {
    XX___XXX, __XXX___, XXXXXXXX, ________, XXXXXXXX, ________, XXXXXXXX, ________,
    X______X, _X___XX_, _X__XXXX, X_XX____, XXXXXXXX, ________, XXXXXXXX, ________,
    ________, X______X, ______XX, XXXXXX__, ___X___X, XXX_XXX_, ___XXXXX, XXX_____,
    ________, X__X____, ________, ___XXXXX, ________, _XXX___X, _____XXX, XXXXX___,
    X__X____, _XX_X_X_, ________, _____X__, ________, __X_____, ______XX, __XX_X__,
    XXXXX___, _____XX_, ________, ____X___, ________, __X_____, _______X, ___X__X_,
    XXXXXX__, ______X_, ________, _X__X___, ________, ________, _______X, ______X_,
    XXXXXXX_, _______X, ________, X_______, ________, ________, ______XX, _____X__,
    XXXXXXXX, ________, X_______, _X______, ________, ________, _______X, _____XX_,
    XXXXXXXX, ________, X_______, _X______, ________, ________, _______X, ______X_,
    XXXXXXXX, ________, XX______, __XX____, ________, ________, _______X, ______X_,
    XXXXXXXX, ________, XXX_____, ___X___X, ________, X__XX__X, ______XX, ___XXX__,
    XXXXXXXX, ________, XXXX____, ____XXXX, ________, _____XX_, ______XX, X_XXXX__,
    XXXXXXXX, ________, XXXXXXXX, ________, ________, XX___X_X, _______X, XX____X_,
    XXXXXXXX, ________, XXXXXXXX, ________, XX___X_X, __XXX_X_, XX_____X, __XX__X_,
    XXXXXXXX, ________, XXXXXXXX, ________, XXXXXXXX, ________, XXX___XX, ___XXX__
  };

  /** $D38D: bitmap_turbo_4 */
  static const pixel_t bitmap_turbo_4[4 * 2 * 16] = {
    XX___XXX, __XXX___, XXXXXXXX, ________, XXXXXXXX, ________, XXXXXXXX, ________,
    X_______, _X__XXXX, ___XXXXX, XXX_____, XXXXXXXX, ________, XXXXXXXX, ________,
    ________, X______X, ______XX, _XXXXX__, ____XX__, XXXX__XX, __XXXXXX, XX______,
    ________, X_______, ________, _X___XXX, ________, __XXXXXX, ____XXXX, XXXX____,
    X_______, _XXX_X__, ________, ____XX__, ________, XX_____X, _____XXX, XXX_X___,
    XXXX____, ____X___, ________, ____X___, ________, X_______, ______XX, X____X__,
    XXXXX___, _____XXX, ________, X_______, ________, ________, ______XX, X____X__,
    XXXXXXX_, _______X, ________, ________, ________, ________, ______XX, _____X__,
    XXXXXXXX, ________, ________, X__X____, ________, ________, _____XXX, __XXX___,
    XXXXXXXX, ________, ________, XXX_____, ________, ________, ___XXXXX, __X_____,
    XXXXXXXX, ________, X_______, _XX_X___, ________, ____X___, ____XXXX, ___X____,
    XXXXXXXX, ________, XXX_____, ___XX___, ________, _X_XXX_X, ____XXXX, ___X____,
    XXXXXXXX, ________, XXXXX___, _____X__, ________, X___XXXX, ___XX__X, X_X__XX_,
    XXXXXXXX, ________, XXXXXX__, ______XX, X______X, _XXX__X_, __XX____, XX__X__X,
    XXXXXXXX, ________, XXXXXXXX, ________, XXX___XX, ___XXX__, XXXXX___, _____X_X,
    XXXXXXXX, ________, XXXXXXXX, ________, XXXXXXXX, ________, XXXXXX_X, ______X_
  };

  /** $CF9A: hero_car_turbo_smoke */
  static const carsmokeframe_t hero_car_turbo_smoke[4] = {
    {
      16, 4,
      16, 216,
      &bitmap_turbo_1[0]
    },
    {
      16, 4,
      16, 216,
      &bitmap_turbo_2[0]
    },
    {
      16, 4,
      16, 216,
      &bitmap_turbo_3[0]
    },
    {
      16, 4,
      16, 216,
      &bitmap_turbo_4[0]
    }
  };
  // clang-format on

  const carsmokeframe_t *HL_frame;          /* pointer to the chosen smoke animation frame (was HL) */
  u8                     C_width;           /* sprite byte width from the frame (was C) */
  int                    B_height;          /* sprite row count from the frame (was B) */
  u8                     D_flipped_x;       /* horizontal position used when flipped (was D) */
  u8                     E_unflipped_x;     /* horizontal position used when unflipped (was E) */
  const u8              *HL_bitmap;         /* pointer to sprite pixel data from the frame (was HL) */
  u8                     Cdash;             /* start offset: 0 unflipped, width−1 flipped (was C') */
  u8                     Bdash_flip_flag;   /* Adash_flip_flag banked at EXX (was B') */
  u8                     Edash_width_bytes; /* stride = C_width, banked at EXX (was E') */
  u8                     A_x;               /* selected horizontal position, offset by 127 (was A) */

  HL_frame = &hero_car_turbo_smoke[A_anim_frame];

  /* Don't draw smoke if car's mid-jump */
  if (state->mhc.y_offset)
    return;

  /* Load dimensions, positions and frame bitmap data pointer */
  C_width       = HL_frame->width;
  B_height      = HL_frame->height;
  D_flipped_x   = HL_frame->flipped_x;
  E_unflipped_x = HL_frame->unflipped_x;
  HL_bitmap     = HL_frame->bitmap;

  /* PUSH BC -- preserve width/height
   * EXX - Bank
   * EX AF,AF' - Bank
   */
  Cdash             = C_width; /* was POP BCdash -- restore width/height */
  Bdash_flip_flag   = Adash_flip_flag;
  Edash_width_bytes = Cdash;
  Cdash--; // used if flipped
  if (Adash_flip_flag == 0) { // if not flipped
    Cdash = 0;
    // EXX Unbank
    A_x = E_unflipped_x;
  }
  else
  { // if flipped
    // EXX Unbank
    A_x = D_flipped_x;
  }
  draw_masked_sprite_rel_car(state,
                             B_height,
                             C_width,
                             119,
                             A_x + 127, // centre
                             HL_bitmap,
                             Bdash_flip_flag,
                             Cdash,
                             Edash_width_bytes); /* tail call */
}

/**
 * $B67C: Draw cherry light
 *
 * Draws the spinning cherry (police) light on the car roof. Advances
 * [A_frame_index] by the slow_anim_counter LSB for the base flicker. When
 * turn_speed is at or above [B_turn_limit], adds [C_turn_delta] once (straight)
 * or twice (flipped) to shift to the turned-light frames. Renders via
 * draw_crash_unflipped.
 *
 * \param[in] A_frame_index Base frame index into the cherry-light sprite table.
 *                          (was A)
 * \param[in] B_turn_limit  Minimum turn_speed that triggers the turn-offset
 *                          path. (was B)
 * \param[in] C_turn_delta  Frame delta applied once or twice when turning.
 *                          (was C)
 */
static void draw_cherry_light(chqstate_t *state,
                              int         A_frame_index,
                              int         B_turn_limit,
                              int         C_turn_delta)
{
  int A_turn_speed; /* turn-derived frame offset: C_turn_delta * 1 or 2 (was A) */
  int C_turn_speed; /* copy of A_turn_speed passed to A_frame_index (was C) */

  A_frame_index += state->slow_anim_counter & 1;

  // EX AF,AF'
  if (state->turn_speed >= B_turn_limit)
  {
    A_turn_speed = 0;
    if (state->flip_car)
      A_turn_speed += C_turn_delta;
    A_turn_speed += C_turn_delta;
    C_turn_speed  = A_turn_speed;
    // EX AF,AF'
    A_frame_index += C_turn_speed;
    // EX AF,AF'
  }
  // EX AF,AF'
  draw_crash_unflipped(state, A_frame_index); /* was FALLTHROUGH */
}

/**
 * $B699: Draw crash frame with no flip and no extra offset
 *
 * Convenience entry point that calls draw_crash with Bdash_flip_flag=0 and
 * Cdash=0, producing an unflipped render with no horizontal start offset.
 *
 * \param[in] A_frame_index Frame index into car_frames[]. (was A)
 */
static void draw_crash_unflipped(chqstate_t *state, int A_frame_index)
{
  draw_crash(state, A_frame_index, 0, 0); /* was FALLTHROUGH */
}

/**
 * $B69E: Draw crash
 *
 * Draws one frame of the crash/hand/smash animation. Looks up the
 * car_frames[A_frame_index] entry for the x/y offset and adornment index, reads
 * the adornment's dimensions and bitmap, adjusts y for jump height and road
 * pitch, then calls draw_masked_sprite_rel_car.
 *
 * \param[in] A_frame_index   Index into car_frames[]. (was A)
 * \param[in] Bdash_flip_flag Non-zero to draw the frame horizontally flipped.
 *                            (was B')
 * \param[in] Cdash           Horizontal start offset within the sprite (was C')
 */
static void draw_crash(chqstate_t *state,
                       int         A_frame_index,
                       int         Bdash_flip_flag,
                       int         Cdash)
{
  // clang-format off
  /** $D0E7: bitmap_cherry_light */
  static const pixel_t bitmap_cherry_light[1 * 2 * 7] = {
    ________, _X____X_,
    ________, _XXXXXX_,
    ________, _XX_X_X_,
    ________, _X_X_XX_,
    ________, _XX_X_X_,
    X______X, __XXXX__,
    XX____XX, ________
  };

  /** $D0F5: bitmap_cherry_light_lit */
  static const pixel_t bitmap_cherry_light_lit[3 * 2 * 14] = {
    XXXXXXXX, ________, XXXX_XXX, ____X___, XXXXXXXX, ________,
    XXXXXXXX, ________, XXX___XX, ___X_X__, XXXXXXXX, ________,
    XXXXXXXX, ________, XX____XX, __XX_X__, XXXXXXXX, ________,
    XXXXXXXX, ________, X______X, _X_X__X_, XXXXXXXX, ________,
    XXXXXXXX, ________, X______X, _XXX_XX_, XXXXXXXX, ________,
    XXXXX___, _____XXX, ________, XXX____X, ____XXXX, XXXX____,
    XXXX____, ____X_X_, ________, ________, _____XXX, __X_X___,
    XXXXX___, _____XXX, ________, XXX___XX, ____XXXX, XXXX____,
    XXXXXXXX, ________, XX_____X, __XX_XX_, XXXXXXXX, ________,
    XXXXXXXX, ________, XXX___XX, ___X_X__, XXXXXXXX, ________,
    XXXXXXXX, ________, XXX___XX, ___X_X__, XXXXXXXX, ________,
    XXXXXXXX, ________, XXX___XX, ___XXX__, XXXXXXXX, ________,
    XXXXXXXX, ________, XXX___XX, ___X_X__, XXXXXXXX, ________,
    XXXXXXXX, ________, XXXX_XXX, ____X___, XXXXXXXX, ________
  };

  /** $D149: bitmap_spark */
  static const pixel_t bitmap_spark[3 * 2 * 20] = {
    XXXXXXX_, _______X, XXX___XX, ___X_X__, XX_XXXXX, __X_____,
    XXXXXX__, ______X_, __X___X_, XX_XXX_X, X___XXXX, _X_X____,
    XXXXX_X_, _____X_X, ________, X_X_X_X_, _X_XXXXX, X_X_____,
    XXXX___X, ____X_X_, ________, XX_X_X_X, _X_XX_XX, X_X__X__,
    XXX_X___, ___X_XXX, ________, _X__X_X_, _______X, _X_XX_X_,
    _X______, X_X_XX_X, ________, ________, ___X__XX, X_X_XX__,
    ____X___, _XXX_XX_, ________, _____X__, ______XX, ___X_X__,
    ________, XX_XX_X_, ________, _______X, ___X_X_X, _XX_X_X_,
    XX_X____, __X_XX__, ________, ________, ____X___, ___X_X_X,
    X_X_____, _X_X_X__, ________, X_______, _____X_X, _XX_X_X_,
    _____X__, X_XXX_X_, ________, _____X__, ____XX_X, __XX__X_,
    X_______, _XX_XX__, ________, _X______, ____X___, X__X_X_X,
    XXX_XX__, ___X__X_, ________, X__X___X, _____X_X, _XX_X_X_,
    _XXX_X__, X___X_X_, ________, _XX__X__, __X_X_XX, XX_X_X__,
    __X_____, _X_X_X_X, ________, XX__XX_X, _______X, X_XXX_X_,
    _XXX_X__, X___X_XX, ________, _XX_XXX_, ______XX, XXX_XX__,
    XXX_X___, ___X_X_X, ________, XX_XX_XX, ____XXXX, X_XX____,
    XX___X_X, __X_X_X_, _X__X___, X_XX_XX_, ___XXXXX, XXX_____,
    XXX_XXX_, ___X___X, _____XX_, _XX_X__X, X___XXXX, _X_X____,
    XXXXXXXX, ________, _XX_XXXX, X__X____, XX_XXXXX, __X_____
  };

  /** $D1C1: bitmap_cherryout_1 */
  static const pixel_t bitmap_cherryout_1[2 * 2 * 4] = {
    XXXXXX__, ______XX, ___XXXXX, XXX_____,
    XXXXXXX_, _______X, X___XXXX, _XXX____,
    XXXXXXXX, ________, ____XXXX, XXXX____,
    XXXXXXXX, ________, ___XXXXX, XXX_____
  };

  /** $D1D1: bitmap_cherryout_2 */
  static const pixel_t bitmap_cherryout_2[2 * 2 * 9] = {
    XXXXXXX_, _______X, ___X_XXX, XXX_____,
    XXXXXX_X, ______X_, ______XX, XXXXX___,
    XXXXXXX_, _______X, ______XX, XXXXX___,
    XXXXXXXX, ________, XX_____X, ___XXX__,
    XXXXXXXX, ________, XXX____X, ____XX__,
    XXXXXXXX, ________, XXX_____, ____X_X_,
    XXXXXXXX, ________, XXXX____, ______X_,
    XXXXXXXX, ________, XXXX___X, _____X__,
    XXXXXXXX, ________, XXXXX_XX, ________
  };

  /** $D1F5: bitmap_cherryout_3 */
  static const pixel_t bitmap_cherryout_3[1 * 2 * 12] = {
    _____XXX, XXXXX___,
    ______XX, XXXXX___,
    XX_____X, __XXXX__,
    XX_____X, __XXXX__,
    XX______, ___XXXX_,
    XX______, ___XXXX_,
    XXX____X, ____XX__,
    XX_____X, ____XX__,
    X______X, __XXXX__,
    X_____XX, ___XX___,
    _____XXX, _XXX____,
    X___XXXX, ________
  };

  /** $CFB2: car_frames */
  static const carframe_t car_frames[39] = {
    { 0xE1, 0x00, 0x00 }, // Cherry light
    { 0xE4, 0xF8, 0x04 }, // Flashing cherry light
    { 0xE1, 0x00, 0x00 }, // Cherry light
    { 0xE4, 0xF8, 0x04 }, // Flashing cherry light
    { 0xE1, 0xF8, 0x00 }, // Cherry light
    { 0xE4, 0xF0, 0x04 }, // Flashing cherry light
    { 0xE8, 0x00, 0x0C }, // Putting-cherry-on-roof anim frame 1
    { 0xE3, 0x08, 0x00 }, // Cherry light
    { 0xE8, 0x00, 0x10 }, // Putting-cherry-on-roof anim frame 2
    { 0xE0, 0x08, 0x00 }, // Cherry light
    { 0xE8, 0x08, 0x14 }, // Putting-cherry-on-roof anim frame 3
    { 0xE8, 0x00, 0x10 }, // Putting-cherry-on-roof anim frame 2
    { 0xE8, 0x00, 0x0C }, // Putting-cherry-on-roof anim frame 1
    { 0xE8, 0x00, 0x0C }, // Putting-cherry-on-roof anim frame 1
    { 0xE3, 0x08, 0x00 }, // Cherry light
    { 0xE8, 0x00, 0x10 }, // Putting-cherry-on-roof anim frame 2
    { 0xE0, 0x08, 0x00 }, // Cherry light
    { 0xE8, 0x08, 0x14 }, // Putting-cherry-on-roof anim frame 3
    { 0xE8, 0x00, 0x10 }, // Putting-cherry-on-roof anim frame 2
    { 0xE8, 0x00, 0x0C }, // Putting-cherry-on-roof anim frame 1
    { 0xE8, 0xF8, 0x0C }, // Putting-cherry-on-roof anim frame 1
    { 0xE3, 0x00, 0x00 }, // Cherry light
    { 0xE8, 0xF8, 0x10 }, // Putting-cherry-on-roof anim frame 2
    { 0xE0, 0x00, 0x00 }, // Cherry light
    { 0xE8, 0x00, 0x14 }, // Putting-cherry-on-roof anim frame 3
    { 0xE8, 0xF8, 0x10 }, // Putting-cherry-on-roof anim frame 2
    { 0xE8, 0xF8, 0x0C }, // Putting-cherry-on-roof anim frame 1
    { 0xEC, 0x00, 0x08 }, // Crash/spark
    { 0xF0, 0x08, 0x08 }, // Crash/spark
    { 0xEE, 0xF8, 0x08 }, // Crash/spark
    { 0xEC, 0xE0, 0x08 }, // Crash/spark
    { 0xEE, 0xE8, 0x08 }, // Crash/spark
    { 0xF0, 0xD8, 0x08 }, // Crash/spark
    { 0xEC, 0xF0, 0x08 }, // Crash/spark
    { 0xEE, 0xF8, 0x08 }, // Crash/spark
    { 0xEE, 0xE8, 0x08 }, // Crash/spark
    { 0xE8, 0xF0, 0x10 }, // Putting-cherry-on-roof anim frame 2
    { 0xE8, 0xF8, 0x10 }, // Putting-cherry-on-roof anim frame 2
    { 0xE8, 0xF0, 0x10 }  // Putting-cherry-on-roof anim frame 2
  };

  /** $CFB2: car_adornments */
  static const caradornment_t car_adornments[6] = {
    {  7, 1, &bitmap_cherry_light[0] },
    { 14, 3, &bitmap_cherry_light_lit[0] },
    { 20, 3, &bitmap_spark[0] },
    {  4, 2, &bitmap_cherryout_1[0] },
    {  9, 2, &bitmap_cherryout_2[0] },
    { 12, 1, &bitmap_cherryout_3[0] }
  };
  // clang-format on

  const carframe_t     *frame;         /* pointer to car_frames[A_frame_index] (was HL) */
  u8                    y;             /* base vertical position: frame->y + 121 adjusted for jump/pitch (was D) */
  u8                    x;             /* horizontal position: 128 + frame->x (was E) */
  const caradornment_t *adornment;     /* pointer to car_adornments[frame->index / 4] (was HL) */
  u8                    height;        /* sprite row count from the adornment (was B) */
  u8                    width;         /* sprite byte width from the adornment (was C) */
  const u8             *bitmap;        /* pointer to sprite pixel data from the adornment (was HL) */
  u8                    bitmap_stride; /* bitmap row stride: equals width (was E) */
  int                   pitch;         /* dhc.pitch >> 1: 0/1/3 vertical correction from road incline (was A) */

  x          = 128;
  frame      = &car_frames[A_frame_index];
  y          = frame->y + 121; /* vertical */
  x += frame->x; /* horizontal */
  adornment  = &car_adornments[frame->index / 4];
  height     = adornment->height;
  width      = adornment->width;
  bitmap     = adornment->bitmap;
  // EXX
  bitmap_stride = width;
  // EXX

  y -= state->dhc.jump_y;

  pitch = state->dhc.pitch >> 1; // 0/3/6 -> 0/1/3
  if (pitch)
    // Otherwise pitch was 3/6
    y += pitch - 2; // make v.shift -1/1

  draw_masked_sprite_rel_car(state, height, width, y, x, bitmap,
                             Bdash_flip_flag, Cdash,
                             bitmap_stride); /* was FALLTHROUGH */
}

/**
 * $B6D6: Draw a masked sprite relative to the car
 *
 * Subtracts state->car_y from [y] before forwarding all parameters to
 * draw_masked_sprite. car_y encodes the on-screen vertical slot of the car;
 * subtracting it converts an absolute row number to a back-buffer row.
 *
 * \param[in] height              Number of pixel rows to draw. (was B)
 * \param[in] width               Sprite byte width. (was C)
 * \param[in] y                   Absolute vertical screen row before car_y
 *                                adjustment. (was D)
 * \param[in] x                   Horizontal screen position in pixels. (was E)
 * \param[in] bitmap              Source sprite data. (was HL)
 * \param[in] Bdash_flip_flag     Non-zero to draw horizontally flipped.
 *                                (was B')
 * \param[in] Cdash               Horizontal start offset within the sprite.
 *                                (was C')
 * \param[in] Edash_bitmap_stride Sprite row stride in bytes. (was E')
 */
static void draw_masked_sprite_rel_car(chqstate_t *state,
                                       int         height,
                                       int         width,
                                       int         y,
                                       int         x,
                                       const u8   *bitmap,
                                       int         Bdash_flip_flag,
                                       int         Cdash,
                                       int         Edash_bitmap_stride)
{
  draw_masked_sprite(state,
                     height,
                     width,
                     y - state->car_y,
                     x,
                     bitmap,
                     Bdash_flip_flag,
                     Cdash,
                     Edash_bitmap_stride); /* was FALLTHROUGH */
}

/**
 * $B6DD: Draw a masked sprite
 *
 * Core sprite compositor shared by the car parts and the direction arrow.
 * Computes the back-buffer
 * address from ([D_y], [E_x]) using the ZX Spectrum screen layout formula (bits
 * 3..6 of y to RRR, bits 0..3 of y to LLLL, x >> 3 to CCCCC), adds [Cdash] as a
 * horizontal sub-byte offset, then dispatches to
 * plot_masked_sprite_flipped_entrypt2 (when [Bdash_flip_flag] is set) or
 * plot_masked_sprite_by_width (when clear).
 *
 * \param[in] B_height            Number of pixel rows to draw. (was B)
 * \param[in] C_width_bytes       Sprite byte width. (was C)
 * \param[in] D_y                 Vertical screen row after car_y adjustment.
 *                                (was D)
 * \param[in] E_x                 Horizontal screen position in pixels. (was E)
 * \param[in] HL_bitmap_data      Source sprite data. (was HL)
 * \param[in] Bdash_flip_flag     Non-zero to draw horizontally flipped.
 *                                (was B')
 * \param[in] Cdash               Horizontal start offset within the sprite.
 *                                (was C')
 * \param[in] Edash_bitmap_stride Sprite row stride in bytes. (was E')
 */
static void draw_masked_sprite(chqstate_t *state,
                               int         B_height,
                               int         C_width_bytes,
                               int         D_y,
                               int         E_x,
                               const u8   *HL_bitmap_data,
                               int         Bdash_flip_flag,
                               int         Cdash,
                               int         Edash_bitmap_stride)
{
  int carry_flip_flag; /* LSB of Bdash_flip_flag: 1=flip, 0=normal (was carry) */
  u8  A_y;             /* copy of D_y banked across EX AF,AF' (was A) */
  u16 DE_backbuf;      /* back-buffer address assembled from x and y fields (was DE) */
  u8  E_stride;        /* bitmap stride doubled: C_width_bytes << 1 (was E) */
  u16 HLdash_backbuf;  /* copy of DE_backbuf with Cdash added for EXX (was HL') */
  u8  A_width_bytes;   /* sprite stride from Edash_bitmap_stride (was A) */

  // The buffer has the format 0b1111LLLLRRRCCCCC (L = scanline, R = row (group))

  DE_backbuf = (E_x & 0xF8) >> 3; // x pixel pos to field CCCCC
  A_y        = D_y;
  /* $B6E5 EX AF,AF' -- banks the unmasked y, because $B6EB overwrites D with
   * the masked value and $B6ED still needs the original. Nothing to do with
   * the flags; the carry-preserving pair is $B6FB/$B6FD below.
   * y pixel pos (bottom nibble) to field LLLL
   */
  DE_backbuf |= ((D_y & 0x0F) << 8) | BACKBUFFER_START_ADDRESS;
  // $B6EC EX AF,AF' -- unbanks it
  DE_backbuf |= (A_y & 0x70) << 1; // y pixel pos (remaining bits) to field RRR
  /* removed PUSH DE_backbuf */
  E_stride = C_width_bytes << 1;
  // EXX - Bank
  HLdash_backbuf = DE_backbuf; /* was POP HLdash_backbuf */
  A_width_bytes = Edash_bitmap_stride;
  carry_flip_flag = Bdash_flip_flag & 1; /* was shift (and zeroes the register) */
  // EX AF,AF'  -- preserve carry_flip_flag
  HLdash_backbuf += Cdash; /* was BCdash - B always zero here */
  // EX AF,AF'
  if (carry_flip_flag)
    plot_masked_sprite_flipped_entrypt2(state,
                                        A_width_bytes,
                                        ADDRTOBACKBUF(HLdash_backbuf),
                                        B_height,
                                        E_stride,
                                        HL_bitmap_data);
  else
    plot_masked_sprite_by_width(state,
                                A_width_bytes,
                                ADDRTOBACKBUF(HLdash_backbuf),
                                B_height,
                                E_stride,
                                HL_bitmap_data); /* was FALLTHROUGH */
}

/**
 * $B701: Plot a masked sprite of a given byte width
 *
 * Converts [A_width_bytes] (1..8) to an IX jump-table offset ((8 −
 * [A_width_bytes]) × 6) and forwards to plot_masked_sprite. The jump offset
 * selects the fall-through case in the unrolled byte-copy loop so that only
 * [A_width_bytes] bytes are written per row.
 *
 * \param[in] A_width_bytes       Sprite width in bytes, 1..8. (was A)
 * \param[in] HL_backbuf_addr     Back-buffer write address. (was HL')
 * \param[in] Bdash_height        Number of pixel rows to draw. (was B')
 * \param[in] Edash_bitmap_stride Sprite row stride in bytes. (was E')
 * \param[in] HLdash_bitmap_data  Source masked sprite data. (was HL')
 */
static void plot_masked_sprite_by_width(chqstate_t *state,
                                        int         A_width_bytes,
                                        u8         *HL_backbuf_addr,
                                        int         Bdash_height,
                                        int         Edash_bitmap_stride,
                                        const u8   *HLdash_bitmap_data)
{
  int IX_jump_offset; /* fall-through index: (8 − A_width_bytes) × 6 (was IX) */

  IX_jump_offset = (8 - A_width_bytes) * 6;
  /* B = 15; // Conv: Mask removed
   * EXX
   */

  plot_masked_sprite(state,
                     IX_jump_offset,
                     Bdash_height,
                     Edash_bitmap_stride, // Conv: Original clears top byte
                     HLdash_bitmap_data,
                     HL_backbuf_addr); /* was FALLTHROUGH */
}

/**
 * $B716: Plot a masked sprite
 *
 * Draws a masked sprite to the back buffer using a fall-through switch that
 * mimics the Z80's jump-table dispatch. Each row writes up to 8 pairs of (mask,
 * data) bytes: the back-buffer byte is ANDed with mask then ORed with data.
 * After each row the source pointer is advanced by [bitmap_stride] and the
 * back-buffer pointer is reset to the row-start address plus one (scanline
 * advance). Iterates until [height] rows are drawn.
 *
 * \param[in,out] state         Pointer to game state (unused but required by
 *                              signature).
 * \param[in]     jump_offset   Fall-through start index: (8 − width) × 6.
 *                              (was IX)
 * \param[in]     height        Number of pixel rows to draw. (was B)
 * \param[in]     bitmap_stride Source bitmap row stride in bytes. (was DE)
 * \param[in]     bitmap_data   Source masked sprite data (mask/data byte
 *                              pairs). (was HL)
 * \param[in]     backbuf_addr  Back-buffer write address for the first row.
 *                              (was HL')
 *
 * \return                      Back-buffer address of the last row drawn.
 */
static u8 *plot_masked_sprite(chqstate_t *state,
                              int         jump_offset,
                              int         height,
                              int         bitmap_stride,
                              const u8   *bitmap_data,
                              u8         *backbuf_addr)
{
  const u8 *src;          /* pointer to current mask/data byte pair in the source (was SP) */
  u8       *backbuf_orig; /* start of current back-buffer row; advanced each scanline (was C) */
  u8        mask;         /* mask byte: ANDed with back-buffer byte before OR (was E) */
  u8        data;         /* data byte: ORed into back-buffer byte after masking (was D) */

  assert(jump_offset / 6 >= 0);
  assert(jump_offset / 6 <= 7);
  assert(VALID_BACKBUF_PTR(backbuf_addr));

  goto plot_masked_sprite_entry;

  for (;;)
  {
    // EXX - Unbank
    if (--height == 0)
      return backbuf_addr;

    bitmap_data += bitmap_stride; // Advance to start of next row

    /* Conv: This entry point pms_entry is used directly. In this C version it's
     * just the same as calling the function.
     */
plot_masked_sprite_entry:
    src = bitmap_data;
    // EXX - Bank
    backbuf_orig = backbuf_addr; // Preserve start address
    switch (jump_offset / 6)
    {
    default: assert(0);
    case 0:
      // Conv: Original uses POP that loads 16 bits at a time
      mask = *src++, data = *src++, *backbuf_addr = (*backbuf_addr & mask) | data,
      backbuf_addr++;
    case 1:
      mask = *src++, data = *src++, *backbuf_addr = (*backbuf_addr & mask) | data,
      backbuf_addr++;
    case 2:
      mask = *src++, data = *src++, *backbuf_addr = (*backbuf_addr & mask) | data,
      backbuf_addr++;
    case 3:
      mask = *src++, data = *src++, *backbuf_addr = (*backbuf_addr & mask) | data,
      backbuf_addr++;
    case 4:
      mask = *src++, data = *src++, *backbuf_addr = (*backbuf_addr & mask) | data,
      backbuf_addr++;
    case 5:
      mask = *src++, data = *src++, *backbuf_addr = (*backbuf_addr & mask) | data,
      backbuf_addr++;
    case 6:
      mask = *src++, data = *src++, *backbuf_addr = (*backbuf_addr & mask) | data,
      backbuf_addr++;
    case 7:
      mask = *src++, data = *src++, *backbuf_addr = (*backbuf_addr & mask) | data,
      backbuf_addr++;
    }
    backbuf_addr = ADDRTOBACKBUF(prev_buf_row(BACKBUFTOADDR(
        backbuf_orig))); // Restore row start address
  }
}

/**
 * $B76C: Plot a flipped and masked sprite
 *
 * Adjusts [backbuf_addr] forward by [width_bytes] so that the second entry
 * point begins at the right edge of the sprite, then falls through to
 * plot_masked_sprite_flipped_entrypt2 which draws rightward-to-leftward.
 *
 * \param[in] width_bytes   Sprite width in bytes. (was A)
 * \param[in] backbuf_addr  Back-buffer address of the left edge of the sprite.
 *                          (was HL)
 * \param[in] height        Number of pixel rows to draw. (was B')
 * \param[in] bitmap_stride Source bitmap row stride in bytes. (was E')
 * \param[in] bitmap_data   Source masked sprite data. (was HL')
 */
static void plot_masked_sprite_flipped(chqstate_t *state,
                                       int         width_bytes,
                                       u8         *backbuf_addr,
                                       int         height,
                                       int         bitmap_stride,
                                       const u8   *bitmap_data)
{
  plot_masked_sprite_flipped_entrypt2(state,
                                    width_bytes,
                                    backbuf_addr + width_bytes, // moving dst ptr to end
                                    height,
                                    bitmap_stride,
                                    bitmap_data); /* was FALLTHROUGH */
}

/**
 * $B770: Plot a flipped and masked sprite — second entry point
 *
 * Draws a horizontally flipped masked sprite. [backbuf_addr] points one byte
 * past the right edge of the sprite (the first byte written is at
 * [backbuf_addr] − 1). Selects a fall-through case in a descending switch (case
 * 0 = widest, case 7 = narrowest): each step reads a (mask, data) pair from the
 * source, bit-reverses both via state->flipped[], and writes the combined byte
 * leftward through the back buffer. After each row the source pointer advances
 * by [bitmap_stride] and the back buffer returns to the row-start address less
 * one.
 *
 * \param[in,out] state         Pointer to game state (flipped[] lookup table).
 * \param[in]     width_bytes   Sprite width in bytes, 1..8. (was A)
 * \param[in]     backbuf_addr  Back-buffer address one byte past the right
 *                              edge. (was HL)
 * \param[in]     height        Number of pixel rows to draw. (was B')
 * \param[in]     bitmap_stride Source bitmap row stride in bytes. (was E')
 * \param[in]     bitmap_data   Source masked sprite data. (was HL')
 */
static void plot_masked_sprite_flipped_entrypt2(chqstate_t *state,
                                                int         width_bytes,
                                                u8         *backbuf_addr,
                                                int         height,
                                                int         bitmap_stride,
                                                const u8   *bitmap_data)
{
  int       jump_offset;   /* fall-through start: 8 − width_bytes (was IX) */
  const u8 *src;           /* pointer to current mask/data pair in the source (was SP) */
  u8       *backbuf_orig;  /* start of current back-buffer row; reset after each row (was A') */
  u8        mask;          /* mask byte, bit-reversed via state->flipped[] (was C) */
  u8        data;          /* data byte, bit-reversed via state->flipped[] (was B) */

  assert(VALID_BACKBUF_PTR(backbuf_addr));

  /* $B770 EX DE,HL: the back-buffer pointer moves to DE so that HL is free to
   * be the flip table pointer -- $B784 sets H to $EF and the jump table sets L
   * from the byte being reversed. */
  // EX DE,HL  -- move backbuffer ptr to DE
  jump_offset = 8 - width_bytes; // Conv: Multiplication removed

  /* HL = $EFxx  -- set reversing table addr top byte
   * EXX - Bank
   */
  /* $B787 LD D,$00: the caller passes the row stride in E' alone, so D' must be
   * cleared before $B795 ADD HL,DE advances the source by one row. */
  // Ddash = 0;
  goto pmsf_start;

  for (;;)
  {
    /* EX AF,AF' - Unbank
     * EXX - Bank
     */
    if (--height == 0)
      return;

    bitmap_data += bitmap_stride; // Advance to start of next row

pmsf_start:
    src = bitmap_data;
    // EXX - Unbank
    backbuf_orig = backbuf_addr; // Preserve start address
    // EX AF,AF' - Bank
    switch (jump_offset)
    {
    default: assert(0);
    // Conv: Original uses POP that loads 16 bits at a time
    case 0: mask = *src++; data = *src++;
      *backbuf_addr = (*backbuf_addr & state->flipped[mask]) | state->flipped[data];
      backbuf_addr--;
    case 1: mask = *src++; data = *src++;
      *backbuf_addr = (*backbuf_addr & state->flipped[mask]) | state->flipped[data];
      backbuf_addr--;
    case 2: mask = *src++; data = *src++;
      *backbuf_addr = (*backbuf_addr & state->flipped[mask]) | state->flipped[data];
      backbuf_addr--;
    case 3: mask = *src++; data = *src++;
      *backbuf_addr = (*backbuf_addr & state->flipped[mask]) | state->flipped[data];
      backbuf_addr--;
    case 4: mask = *src++; data = *src++;
      *backbuf_addr = (*backbuf_addr & state->flipped[mask]) | state->flipped[data];
      backbuf_addr--;
    case 5: mask = *src++; data = *src++;
      *backbuf_addr = (*backbuf_addr & state->flipped[mask]) | state->flipped[data];
      backbuf_addr--;
    case 6: mask = *src++; data = *src++;
      *backbuf_addr = (*backbuf_addr & state->flipped[mask]) | state->flipped[data];
      backbuf_addr--;
    case 7: mask = *src++; data = *src++;
      *backbuf_addr = (*backbuf_addr & state->flipped[mask]) | state->flipped[data];
      backbuf_addr--;
    }
    backbuf_addr = ADDRTOBACKBUF(prev_buf_row(BACKBUFTOADDR(
        backbuf_orig))); // Restore row start address
  }
}

/**
 * $B7EF: Plot a masked sprite drawn bottom-to-top
 *
 * Used when barriers are flipped upside-down. Computes the address of the last
 * row of the bitmap ((height − 1) × stride + base), negates the stride, and
 * calls plot_masked_sprite so the bitmap is consumed in reverse row order,
 * producing a vertically inverted render. Observed with BC' = $0704 (7 rows,
 * 4-byte stride) and HL' = bitmap_barrier_4s.
 *
 * \param[in] A_width_bytes       Sprite width in bytes. (was A)
 * \param[in] HL_backbuf_addr     Back-buffer write address for the first
 *                                (topmost) row. (was HL)
 * \param[in] Bdash_height        Number of pixel rows to draw. (was B')
 * \param[in] Edash_bitmap_stride Source bitmap row stride in bytes (positive).
 *                                (was E')
 * \param[in] HLdash_bitmap_data  Pointer to the first byte of the source
 *                                bitmap. (was HL')
 */
static void plot_masked_sprite_inverted(chqstate_t *state,
                                        int         A_width_bytes,
                                        u8         *HL_backbuf_addr,
                                        int         Bdash_height,
                                        int         Edash_bitmap_stride,
                                        const u8   *HLdash_bitmap_data)
{
  int       jump_offset;              /* fall-through index: (8 − A_width_bytes) × 6 (was IX) */
  u16       DEdash_bitmap_stride;     /* stride then negated; unsigned to allow 16-bit negation (was DE) */
  const u8 *HLdash_bitmap_data_final; /* pointer to the last bitmap row (was HL') */
  int       B_height;                 /* copy of Bdash_height passed to plot_masked_sprite (was B) */

  // Conv: Setting SP restore removed
  jump_offset = (8 - A_width_bytes) * 6; // jump table index * entry size
  /* Conv: Removed setting B to 15 for line stepping
   * EXX - Bank
   */
  DEdash_bitmap_stride = Edash_bitmap_stride;
  HLdash_bitmap_data_final = (Bdash_height - 1) * DEdash_bitmap_stride + HLdash_bitmap_data;
  B_height = Bdash_height;

  DEdash_bitmap_stride = -DEdash_bitmap_stride;

  // spot that the EXX is unpaired so we end up using the 'other' bank here
  plot_masked_sprite(state,
                     jump_offset,
                     B_height,
                     (s16)DEdash_bitmap_stride, /* Conv: sign-extend; u16 -> int
                                                    would otherwise drop the sign */
                     HLdash_bitmap_data_final,
                     HL_backbuf_addr); /* tail call pms_entry */
}

/**
 * $B848: Scroll horizon
 *
 * Updates the horizon scroll state each frame. Returns immediately when speed
 * is zero. Horizontal section: when current_curvature is non-zero, derives a
 * scroll-rate entry from horizon_table using a speed-scaled index, decrements
 * horizon_x_scroll, and on underflow wraps dr.horizon_x_scroll (0..19) by the
 * table value's direction byte. Vertical section: reads the current incline,
 * looks up the per-step threshold, counts how many ticks have elapsed since the
 * last horizon_y_step, accumulates the delta into horizon_y_accum, and adjusts
 * session.horizon_level and horizon_y_step.
 */
static void scroll_horizon(chqstate_t *state)
{
  int       carry;                     /* carry from RL operations on Adash (carry) */
  int       speed;                     /* hero car speed; early-out if zero (was HL) */
  int       current_curvature;         /* current_curvature: selects horizontal scroll path (was A) */
  u8        Adash;                     /* banked A': approximated as 0 — Z80 carried this in from $B296 (was A') */
  u8        B_horizon_table_value;     /* high byte of horizon_table entry: reload for horizon_x_scroll (was B) */
  u8        C_horizon_x_delta;         /* low byte of horizon_table entry: signed direction for x-scroll (was C) */
  int       A_regular;                 /* dr.horizon_x_scroll after wrap, 0..19 (was A) */
  int       A_horizon_y_a25a_delta;    /* accumulated sub-step delta added to horizon_y_step (was A') in loop */
  int       B_counter;                 /* number of horizon_y ticks consumed this frame (was B) */
  int       E_set_if_incline_negative; /* 1 when incline is negative (downhill); sign-extends BC_counter (was E) */
  int       A_incline;                 /* state->incline value; magnitude used for table index (was A) */
  const u8 *HL_horizon_table;          /* pointer into horizon_table for incline-rate lookup (was HL) */
  int       A_diff;                    /* fast_counter minus horizon_y_step: ticks since last advance (was A) */
  int       C_horizon_table_value;     /* threshold from horizon_table for the vertical scroll rate (was C) */
  int       BC_counter;                /* signed tick count: positive=uphill, negative=downhill (was BC) */

  carry = 0;

  if ((speed = state->speed) == 0)
    return;

  /* Horizontal scrolling
   *
   */

  if ((current_curvature = state->current_curvature) != 0)
  {
    /* Conv: current_curvature is banked into A' by EX AF,AF' at $B854 and is
     * never read back — it is immediately overwritten by LD A,C at $B873.
     * The RLA sequence instead operates on the old A' value (Adash), which
     * the Z80 carries in from move_hero_car ($B296): the last BC_count_scaled
     * it banked into shadow. state->shadow.curvature_scroll models that
     * shadow slot (see State.h) — none of the calls between $B296 and $B854
     * (spawn_cars, cycle_counters, play_engine_or_siren_sfx_hook,
     * build_height_table) execute EX AF,AF', so it survives unclobbered.
     * Conv: $B854: EX AF,AF' banks current_curvature; $B855: RR H gives carry
     */
    /* RL Adash x3; AND 6: top two bits of speed, scaled up by 2 */
    Adash = ((state->shadow.curvature_scroll >> 6) & 2) | (((speed >> 8) & 1) << 2);
    B_horizon_table_value = horizon_table[state->horizon_curve_index + Adash];
    C_horizon_x_delta     = horizon_table[state->horizon_curve_index + Adash + 1];

    // Decrement horizon_a25e
    if (--state->horizon_x_scroll == 0)
    {
      state->horizon_x_scroll = B_horizon_table_value;
      /* EX AF,AF' - $B872 restores AF from the bank made at $B854;
       * F now holds the Sign flag from AND A ($B851) which reflects the
       * sign of current_curvature.  JP P ($B874) therefore branches on the
       * sign of current_curvature, not on the sign of C.
       */
      A_regular = C_horizon_x_delta;
      if ((s8) current_curvature < 0)
        A_regular = -A_regular;

      A_regular += state->dr.horizon_x_scroll; // 0..19
      if ((s8) A_regular < 0)
        A_regular += 20;
      if (A_regular >= 20)
        A_regular -= 20;
      state->dr.horizon_x_scroll = A_regular;
    }
  }

  A_horizon_y_a25a_delta    = 0;
  B_counter                 = 0;
  E_set_if_incline_negative = 0;

  /* Vertical scrolling
   *
   */

  // EX AF,AF' - bank zeroed A_regular, unbank A_incline from earlier
  if ((A_incline = state->incline) == 0)
    return; // flat road

  if (A_incline < 0)
  {
    E_set_if_incline_negative = 1; /* was INC E */
    A_incline                 = -A_incline;
  }

  /* $B898: HL = horizon_table-1; $B89B: BC=A_incline; $B89C: HL+=BC → byte offset = A_incline-1 */
  HL_horizon_table = &horizon_table[A_incline - 1];
  A_diff           = state->fast_counter - state->horizon_y_step;
  if (!A_diff)
    return; /* no ticks elapsed, nothing to do */

  C_horizon_table_value = *HL_horizon_table;
  for (;;)
  {
    carry   = A_diff < C_horizon_table_value; // added
    A_diff -= C_horizon_table_value;
    if (carry)
      break;
    B_counter++;
    // EX AF,AF'
    A_horizon_y_a25a_delta += C_horizon_table_value;
    // EX AF,AF'
  }
  if (B_counter == 0)
    return;

  state->horizon_y_accum += B_counter;

  // Sign extend based on low bit of E_set_if_incline_negative
  BC_counter = (E_set_if_incline_negative) ? -B_counter : B_counter;

  // Adjust horizon_level
  state->session.horizon_level += BC_counter;
  // EX AF,AF' — unbanks A_horizon_y_a25a_delta (accumulated in loop)
  state->horizon_y_step += A_horizon_y_a25a_delta;
}

/**
 * $B8D2: Update per-frame road-level state
 *
 * Called once per frame from read_map. Covers six groups of state:
 *
 * 1. Horizon level: adjusts session.horizon_level by the accumulated incline
 * step, then resets the accumulator. 2. Incline: reads the next height byte
 * from the road buffer, halves it (SRA) to derive the new incline, and stores
 * it. 3. Pitch: derives the dhc.pitch animation value from the frontmost height
 * byte. 4. Car jump: detects whether the hero car should launch off a road
 * crest and selects jump parameters from car_jump_resume_params. 5. Curvature:
 * reads the new curvature byte (negating for the taken fork), derives
 * horizon_curve_index, and updates horizon_x_scroll. 6. Horizontal adjust:
 * computes the per-frame steering correction from the old-vs-new curvature
 * difference, then resets curvature counters.
 */
static void update_road_level(chqstate_t *state)
{
  // clang-format off
  /**
   * $B059: car_jump_params
   *
   * Five pairs of (jump_arc_offset, y_height)
   */
  static const u8 car_jump_params[5 * 2] = {
    0x08, 0x02,
    0x06, 0x04,
    0x04, 0x06,
    0x02, 0x08,
    0x00, 0x0A
  };
  // clang-format on

  int       carry;              /* carry/borrow flag */
  int       B_horizon_accum;     /* accumulated horizon step from scroll_horizon (was B) */
  int       C_negate_flag;       /* 1 if incline is negative (climbing) (was C) */
  int       A_incline;           /* current incline value, made positive for arith (was A) */
  const u8 *HL_roadbuf;          /* pointer into road buffer (was HL) */
  int       A_height;            /* road height byte, halved for new incline (was A) */
  int       C_height;            /* frontmost height byte, kept for pitch (was C) */
  int       B_pitch;             /* derived pitch value for dhc.pitch (was B) */
  s8       *HL_prev_road_height; /* pointer to state->prev_road_height (was HL) */
  int       A_prev_road_height;  /* previous road height byte (was A) */
  int       B_prev_road_height;  /* previous road height, positive copy (was B) */
  int       A_y_offset;          /* current mhc.y_offset jump counter (was A) */
  int       A_diff;              /* height difference triggering jump (was A) */
  int       car_jump_params_index; /* byte index into car_jump_params (no register) */
  const u8 *HL_jump_params;      /* pointer into car_jump_params (was HL) */
  int       E_hero_car_jump_table_index; /* jump table row offset into hero_car_jump_table (was E) */
  int       A_current_curvature; /* curvature value from previous frame (was A) */
  int       A_fork_visible;      /* fork_visible flag (was A) */
  int       A_curvature_byte;    /* curvature byte read from road buffer (was A) */
  int       A_fork_taken;        /* fork_taken flag (was A) */
  int       B_curv_idx;          /* scaled curvature index copy for BC indexing (was B) */
  int       A_x_scroll;          /* computed horizon x-scroll value (was A) */
  int       B_curvature_ticks;   /* accumulated curvature ticks from previous frame (was B) */
  int       C_curv_dir;         /* 1 if old curvature was negative (was C) */
  int       A_curv_diff;        /* old-minus-new curvature magnitude (was A) */
  int       B_sign_ext;         /* sign-extension byte for horizontal_adjust (was B) */

  carry           = 0;
  B_horizon_accum = state->horizon_y_accum; // load and widen
  C_negate_flag = 0;
  A_incline = state->incline;
  if (A_incline < 0) { // if road climbing
    A_incline = -A_incline;
    C_negate_flag = 1; /* was INC C */
  }

  A_incline -= B_horizon_accum;
  if (A_incline)
    state->session.horizon_level += (C_negate_flag) ? -A_incline : A_incline;

  HL_roadbuf = ROADBUF_FWD2PTR(ROADBUF_HEIGHT_OFFSET + 2);

  state->horizon_y_step = state->horizon_y_accum = 0;

  A_height = (s8) * HL_roadbuf >> 1;
  if (A_height < 0)
    A_height++;
  state->incline = A_height;

  // $B90F
  WRAP_ASSIGN(HL_roadbuf, -2, state->roadbuf_start);
  C_height = A_height = (s8) *HL_roadbuf;
  // OR A
  B_pitch = 0;
  if (A_height)
  {
    B_pitch = 6;
    if (A_height < 0)
    {
      A_height = -A_height;
      B_pitch  = 3;
    }
    if (A_height < 3)
      B_pitch = 0;
  }
  state->dhc.pitch = B_pitch;

  // $B92B
  HL_prev_road_height = &state->prev_road_height;
  A_prev_road_height = *HL_prev_road_height;
  if (A_prev_road_height < 0) { // could combine exprs
    if ((C_height & (1 << 7)) == 0) { // ie. positive
      A_prev_road_height = -A_prev_road_height;
      carry = A_prev_road_height < 2, A_prev_road_height -= 2;
      if (!carry)
      {
        B_prev_road_height = A_prev_road_height;
        A_y_offset = state->mhc.y_offset;
        assert(A_y_offset >= 0 && A_y_offset <= 10); /* table y_heights reach 10 */
        if (!A_y_offset) { /* Z80: JR NZ → skip if already airborne */
          A_diff = B_prev_road_height - (3 - ((state->speed >> 7) & 3)); // result = 1..6 // Conv: folded a lot here
          if (A_diff > 0) { /* was !C && !Z */
            /* PUSH HL_prev_road_height
             * Conv: $B95A-$B961: RLCA (A*=2) folded into the index. Z80 forms
             * HL = $B057 + 2A but the table starts at $B059, so the byte
             * offset is (A-1)*2 — always the first byte of a pair.
             * Conv: clamp A_diff to 5. For A_diff == 6 (height byte -8 at top
             * speed) the Z80 reads the two code bytes at $B063 that follow
             * the table, yielding a garbage jump; use the longest jump
             * instead.
             */
            if (A_diff > 5)
              A_diff = 5;
            car_jump_params_index = (A_diff - 1) * 2;
            assert(car_jump_params_index >= 0 && car_jump_params_index <= 8);
            HL_jump_params = &car_jump_params[car_jump_params_index];
            E_hero_car_jump_table_index = *HL_jump_params++; // an offset
            assert(*HL_jump_params <= 10);
            state->mhc.y_offset = *HL_jump_params;
            assert(E_hero_car_jump_table_index >= 0 && E_hero_car_jump_table_index <= 19);
            state->mhc.jump_data = &hero_car_jump_table[E_hero_car_jump_table_index];
            // POP HL_prev_road_height
          }
        }
      }
    }
  }
  *HL_prev_road_height = C_height;

  A_current_curvature = state->current_curvature;
  // EX AF,AF' - bank A_current_curvature
  HL_roadbuf       = ROADBUF_FWD2PTR(ROADBUF_CURVATURE_OFFSET);
  A_fork_visible   = state->fork_visible;
  A_curvature_byte = *HL_roadbuf; // load a curvature byte
  if (A_fork_visible && state->fork_in_progress)
  {
    A_fork_taken     = state->fork_taken;
    A_curvature_byte = *HL_roadbuf;
    if (A_fork_taken)
      A_curvature_byte = (-A_curvature_byte) & 0xFF; /* NEG */
  }

  state->current_curvature = A_curvature_byte;
  /* Conv: $B995/$B998/$B99D build a 1-or-2 sign code in E and $B9A1 copies
   * the magnitude into D. Neither is read again before the RET, and the
   * caller at $C05F reloads DE at $C066, so both are dropped here.
   */
  if (A_curvature_byte)
  {
    if ((s8) A_curvature_byte < 0)
      A_curvature_byte = (-A_curvature_byte) & 0xFF; /* NEG */
    A_curvature_byte           <<= 2;
    state->horizon_curve_index   = A_curvature_byte;
    B_curv_idx                   = A_curvature_byte;
    if (state->horizon_x_scroll)
      goto url_B9C5;

    A_x_scroll = horizon_table[((state->speed >> 6) & 6) +
                               (B_curv_idx & 0xFF)]; // use of BC removed
  }
  else
  {
    A_x_scroll = A_curvature_byte; // Conv: both are A in the Z80; copy across the split
  }
  state->horizon_x_scroll = A_x_scroll;

url_B9C5:
  B_curvature_ticks = state->curvature_ticks;
  C_curv_dir        = 0;
  // EX AF,AF' - unbank A_current_curvature
  if ((s8) A_current_curvature < 0)
  {
    A_current_curvature = (u8)(-A_current_curvature); /* Z80 NEG is u8 */
    C_curv_dir++;
  }

  A_curv_diff = A_current_curvature - B_curvature_ticks;
  if ((s8) A_curv_diff > 0)
  {
    A_curv_diff = (A_curv_diff << 2) + (A_curv_diff >> 1);
    B_sign_ext = 0;
    if (C_curv_dir & 1) { // invert BA
      B_sign_ext = 0xFF; /* was DEC B */
      A_curv_diff = -A_curv_diff;
    }
    state->horizontal_adjust = (B_sign_ext << 8) | A_curv_diff;
  }
  state->horizon_scroll_sub = state->curvature_ticks = 0;
}

/**
 * $B9F4: Lay out the road x-position tables for the current frame
 *
 * Called once per frame from read_map. Scans up to 20 lane-data entries looking
 * for a fork marker (byte & 0xE1 == 0xE1). Two paths:
 *
 * Non-fork: calls build_curve_table (straight road), then fills 104 entries of
 * xpos.centre, xpos.centre_right, and xpos.centre_left by
 * interpolating between the already-populated xpos.left and
 * xpos.right tables.
 *
 * Fork: records which fork the player is taking, triggers chatter, advances the
 * spawn accumulator and fork_distance, then calls build_curve_table twice (once
 * per road half, adjusting road_pos temporarily). The fork inner loop runs
 * Bdash_fork_iters iterations (from the height at the fork), with the remaining
 * entries handled by falling through to the non-fork path.
 */
static void layout_road(chqstate_t *state)
{
  u8       *DE_lanedata_base;   /* base of lane data in road buffer, for wrap-around (was DE) */
  u8       *DE_lanedata;        /* advancing pointer through lane data entries (was DE) */
  int       B_iterations;       /* entries to scan; counts down 20→0 (was B) */
  int       L_distance_to_fork; /* count of lane entries before a fork marker (was L) */
  s16      *SP_roadright;       /* pointer into xpos.right[], post-incremented per entry (was SP) */
  u8        A_iterations;       /* loop counter: 0x30→0 in steps of 2 (u8 wrap = 104 iters) (was A) */
  s16      *SMroadcentre;       /* pointer to current xpos.centre output slot (was $BA36 SM) */
  s16      *SMroadcentreleft;   /* pointer to current xpos.centre_left output slot (was $BA45 SM) */
  s16      *SMroadcentreright;  /* pointer to current xpos.centre_right output slot (was $BA40 SM) */
  s16      *SMroadleft;         /* pointer to current xpos.left input slot (was $BA29 SM) */
  int       DEdash;             /* road-left x-position read from xpos.left (was DE') */
  int       HLdash;             /* x-position accumulator; updated through each interpolation (was HL') */
  int       BCdash;             /* half-width copy for centre-right/centre-left calc (was BC') */
  u8       *HL_height_at_fork;  /* pointer into height_table at fork distance (was HL) */
  u8        Bdash_fork_iters;   /* DJNZ counter for fork inner loop; from PUSH AF at $BA60 (was B') */
  int       HL_forkdistance;    /* fork_distance; updated and written back (was HL) */
  int       A_forkinprogress;   /* fork_in_progress minus 1 (was A) */
  int       DE_roadpos;         /* road_pos for fork-side detection (was DE) */
  int       D_side;             /* road_pos high byte minus 1; sign/zero selects fork side (was D) */
  const u8 *HL_chatterblk;      /* pointer to chatter block for correct/incorrect fork (was HL) */
  int       C_spawn_accum;      /* candidate new spawn_accumulator (was C) */
  int       DE_forkdistance;    /* fork distance copy for temporary road_pos adjustment (was DE) */
  int       HL_roadpos;         /* road_pos shifted for one fork's curve build (was HL) */
  int       HL_roadpos_saved;   /* saved road_pos restored after both fork curve builds (was HL) */
  s16      *SMveryright;        /* pointer to current xpos.fork_right input slot (was SM) */
  s16      *SMroadright;        /* pointer to current xpos.right output slot (was SM) */

  // $B9F4: Point at lane data
  DE_lanedata_base = DE_lanedata = ROADBUF_FWD2PTR(ROADBUF_LANES_OFFSET);

  // $B9F9: Count the distance to the forked road
  B_iterations       = PERSP_TABLE_COLS;
  L_distance_to_fork = 0;
  do
  {
    if ((*DE_lanedata & 0xE1) == 0xE1)
      goto lr_forked_road;

    WRAP_INCREMENT_ASSIGN(DE_lanedata, DE_lanedata_base);
    L_distance_to_fork++;
  }
  while (--B_iterations > 0);

  // $BA0B: No forked road found
  build_curve_table(state, /*forked=*/0);
  SP_roadright = &state->xpos.right[48 >> 1];
  A_iterations = 48 >> 1; // 48..256 in steps of 2 = 104 iterations

  // $BA17: Forked code jumps back here
lr_calc_single_lane:
  do
  {
    // $BA20
    SMroadcentre      = &state->xpos.centre[A_iterations];
    SMroadcentreleft  = &state->xpos.centre_left[A_iterations];
    SMroadcentreright = &state->xpos.centre_right[A_iterations];
    SMroadleft        = &state->xpos.left[A_iterations];

    // $BA26 EXX Bank

    // $BA27: Centre = Left + (Right - Left) / 2
    DEdash = *SMroadleft; // read from road left (s16: negative when road_pos < 295)
    HLdash = *SP_roadright++; // POP from $ECxx
    HLdash = (HLdash - DEdash) >> 1; // halve total width
    BCdash = HLdash; // stash halved width
    HLdash += DEdash; // calc centre from left
    *SMroadcentre = HLdash; // store centre pos

    // $BA38
    DEdash               = BCdash;
    BCdash >>= 1; // halve again for quarter width
    HLdash              += BCdash; // calc centre+quarter width
    *SMroadcentreright   = HLdash; // store centre-right pos

    // $BA44
    HLdash            -= DEdash; // calc centre-halved width
    *SMroadcentreleft  = HLdash; // store centre-left pos

    /* $BA47 - moved below
     * $BA4A EXX Unbank
     */
  }
  while (++A_iterations != 128);
  return;

lr_forked_road:
  state->fork_countdown = L_distance_to_fork;
  HL_height_at_fork     = &state->height_table[L_distance_to_fork];
  A_iterations          = 96;
  state->fork_visible   = A_iterations; // just a flag AFACIT
  // Conv: Z80 $BA5C: SUB (HL); CPL; ADD A,$69 = (8 + *HL) & 0xFF
  A_iterations = (u8)(8 + *HL_height_at_fork);
  // Conv: models PUSH AF at $BA60; value recovered at $BB0B POP BC as DJNZ counter
  Bdash_fork_iters = A_iterations;
  HL_forkdistance  = state->fork_distance;
  if ((*DE_lanedata & 4) !=
      0) // check for forked road (have already checked flags for 0xE1)
    goto lr_fork_visible;
  /* $BA67 fell through, so the lanes byte's bit 2 is clear: this is the fork
   * itself, not the approach to it. fork_in_progress is a once-only latch, not
   * a counter -- $BC29 clears it and $BA71 is the only other writer, so it
   * holds 0 (the fork decision has not been made) or 1 (it has). The DEC/NEG
   * pair is how the Z80 spells that latch: 0 decrements to $FF, which negates
   * to 1; 1 decrements to 0 and takes the branch below instead.
   */
  A_forkinprogress = state->fork_in_progress - 1;
  if (A_forkinprogress == 0)
    goto lr_check_spawning; /* decision already made for this fork */
  state->fork_in_progress = -A_forkinprogress; /* i.e. latch to 1 */
  DE_roadpos              = state->scenedata.road_pos;
  A_iterations            = 1;
  D_side                  = ((DE_roadpos >> 8) - 1) & 0xFF; /* was DEC D */
  /* Chooses the fork taken based on car's distance from centre
   * Conv: Z80 $BA7B JP M,$BA89 fires when D−1 is negative as a byte (D==0 or
   *       D≥0x81): right fork with A==1. $BA7E JP NZ,$BA88 fires when D−1 is
   *       1..0x7F: left fork. Only D==1 falls through to the E<12 test.
   */
  if (D_side & 0x80)
  {
    // Right fork: A_iterations stays 1
  }
  else if (D_side != 0)
  {
    A_iterations--; // 1 → 0: left fork
  }
  else if ((DE_roadpos & 0xFF) >= 12)
  {                 // E >= 12: not close to centre
    A_iterations--; // 1 → 0: left fork
  }

  //lr_check_correct_fork_taken:
  state->fork_taken = A_iterations;
  A_iterations++; // 0/1 -> 1/2
  // PUSH HL_forkdistance (ok)
  if (A_iterations == state->correct_fork)
  {
    // Correct fork taken
    HL_chatterblk = &chatterblk_tony_lets_go[0];
  }
  else
  {
    // Incorrect fork taken
    state->hazards[0].speed = 95; // boost perp speed from normal 60 (writes $A195)
    /* The bonus lands on the wrong-fork branch only: $BA95 jumps the correct
     * fork straight to the chatter at $BAAA, skipping $BAA4 entirely. So
     * taking the wrong fork both speeds the perp up and pays 40,000 +
     * 10,000 * stage. The asymmetry is in the original binary, not a
     * translation slip, and is preserved here.
     */
    add_bonus(state, 0, state->wanted_stage_number + 4, 0);
    HL_chatterblk = &chatterblk_raymond_wrong_way[0];
  }
  start_chatter(state, 20, HL_chatterblk);
  // POP HL_forkdistance (ok)

lr_check_spawning:
  A_iterations = state->allow_spawning;
  if (A_iterations == 0)
    goto lr_no_car_spawning;
  A_iterations  += state->session.spawn_accumulator;
  C_spawn_accum  = A_iterations; // new value for $A16D
  A_iterations  -= 2;
  /* $BABE JR C: taken when the SUB borrowed, i.e. the accumulator was below 2.
   * A_iterations is u8, so 0 and 1 wrap to 254 and 255 and the test below
   * catches exactly those two. This is the borrow-via-wrap idiom rather than
   * the unreliable bit-7 test, and it is safe here because the subtrahend is 2.
   */
  if (A_iterations >= 256 - 2)
    goto lr_store_spawn_accumulator;
  C_spawn_accum         = A_iterations; // new value for $A16D
  HL_forkdistance      += 16;
  state->fork_distance  = HL_forkdistance;
lr_store_spawn_accumulator:
  state->session.spawn_accumulator = C_spawn_accum;
lr_no_car_spawning:
  /* RL A x4; AND 0x0F: low nibble = (fast_counter >> 5) | (spawn_accumulator & 1) << 3 */
  A_iterations  = ((state->fast_counter >> 5) & 0x07) |
                  ((state->session.spawn_accumulator & 1) << 3); // $BAD7
  A_iterations -= 0x10; // sets top nibble to $F
  // Conv: Z80 $BADB LD E,A; LD D,$FF forms signed DE = 0xFF00|A ∈ {−16..−1}
  HL_forkdistance += (s16)(0xFF00 | A_iterations);
lr_fork_visible:
  // PUSH HL_forkdistance
  if (state->fork_taken - 1 != 0)
  {
    build_curve_table(state, /*forked=*/0);
    DE_forkdistance = HL_forkdistance; /* was POP DE_forkdistance */
    HL_roadpos = state->scenedata.road_pos;
    HL_roadpos_saved = HL_roadpos; /* was PUSH HL_roadpos */
    HL_roadpos += DE_forkdistance;
    state->scenedata.road_pos = HL_roadpos; // adjust road pos for fork rendering
    build_curve_table(state, /*forked=*/1);
  }
  else
  {
    build_curve_table(state, /*forked=*/1);
    DE_forkdistance = HL_forkdistance; /* was POP DE_forkdistance */
    HL_roadpos = state->scenedata.road_pos;
    HL_roadpos_saved = HL_roadpos; /* was PUSH HL_roadpos */
    HL_roadpos -= DE_forkdistance;
    state->scenedata.road_pos = HL_roadpos; // adjust road pos for fork rendering
    build_curve_table(state, /*forked=*/0);
  }
  // $BB07
  HL_roadpos = HL_roadpos_saved; /* was POP HL_roadpos */
  state->scenedata.road_pos =
      HL_roadpos; // restore normal road pos after fork rendering
  /* Conv: $BB0B POP BC restores PUSH AF value into B = Bdash_fork_iters (DJNZ counter)
   * Conv: $BB0C/$BB10 restore SP to $EC30 (road right) for POP-based reads
   */
  SP_roadright = &state->xpos.right[0x30 >> 1];
  A_iterations = 0x30;
  do
  {
    SMroadcentre      = &state->xpos.centre[A_iterations >> 1];
    SMroadcentreleft  = &state->xpos.centre_left[A_iterations >> 1];
    SMroadleft        = &state->xpos.left[A_iterations >> 1];
    SMveryright       = &state->xpos.fork_right[A_iterations >> 1];
    SMroadcentreright = &state->xpos.centre_right[A_iterations >> 1];
    SMroadright       = &state->xpos.right[A_iterations >> 1];
    // EXX Bank for inner loop
    DEdash = *SMroadleft;
    HLdash = *SP_roadright++;
    // Conv: accumulate HLdash through each ADD HL,DE; SRA H; RR L step ($BB32-$BB3F)
    HLdash        = (HLdash + DEdash) / 2; // (right+left)/2 = new road centre
    *SMroadcentre = HLdash;
    HLdash = (HLdash + DEdash) / 2; // (centre+left)/2 = new road centre left
    *SMroadcentreleft = HLdash;

    DEdash = *SMveryright;
    HLdash = *SMroadcentreright;
    HLdash = (HLdash + DEdash) / 2; // (centre-right+fork-right)/2 = new centre-right
    *SMroadcentreright = HLdash;
    HLdash = (HLdash + DEdash) / 2; // (new-centre-right+fork-right)/2 = road right
    *SMroadright = HLdash;

    A_iterations += 2;
    // EXX Unbank
  }
  while (--Bdash_fork_iters != 0); /* Conv: models DJNZ $BB5C */
  // Conv: Z80 $BB5E JP Z,$BA4D: if A wrapped to 0, all 104 entries done → exit
  if (A_iterations == 0)
    return;
  SP_roadright = &state->xpos.right[A_iterations >> 1];
  // Conv: switch A_iterations from raw Z80 form (0x30..0xFE) to halved array index
  A_iterations >>= 1;
  goto lr_calc_single_lane;
}

/**
 * $BB69: Transition the road back to a single lane after a fork exit
 *
 * Guards on the high byte of fork_distance being non-zero; returns immediately
 * if the fork has not progressed far enough.
 *
 * Based on fork_taken, selects the left or right exit configuration: - Points
 * the road data stream pointers at the forked-road exit tables (curvature,
 * height, lanes, hazards, side objects). - Wires the per-command SM handlers
 * via lookup_map_goto for each stream on the chosen branch. - Fills 32
 * curvature bytes with the turn type, 32 lane bytes with the lane type, and
 * zeros 32 object bytes in the road buffer.
 *
 * Finally resets all fork and road counters so the engine resumes single-road
 * rendering.
 */
static void exit_fork(chqstate_t *state)
{
  /* Conv: the Z80 points each road_*_ptr one byte before its table and
   * pre-increments on read. Each table here starts with a pad byte which
   * stands in for that byte, so no pointer is made before the array. */
  // clang-format off
  /** $ED23: forked_road_exit_hazards */
  static const u8 forked_road_exit_hazards[4] = {
    0, /* pad */
    MAP_HAZARD_WAIT(18),
    MAP_CMD_FORK_END
  };

  /** $ED26: forked_road_exit_rightobjs */
  static const u8 forked_road_exit_rightobjs[5] = {
    0, /* pad */
    MAP_OBJ_SHORT_POLE(5),
    MAP_OBJ_NONE(13),
    MAP_CMD_FORK_END
  };

  /** $E2DA: forked_road_exit_leftobjs */
  static const u8 forked_road_exit_leftobjs[5] = {
    0, /* pad */
    MAP_OBJ_NONE(5),
    MAP_OBJ_NONE(13),
    MAP_CMD_FORK_END
  };

  /** $E2DE: forked_road_exit_curvature */
  static const u8 forked_road_exit_curvature[6] = {
    0, /* pad */
    MAP_CURVE_STRAIGHT(15), // 15 is max
    MAP_CURVE_STRAIGHT(15),
    MAP_CURVE_STRAIGHT(6),
    MAP_CMD_FORK_END
  };

  /** $E2E3: forked_road_exit_height */
  static const u8 forked_road_exit_height[6] = {
    0, /* pad */
    MAP_HEIGHT_LEVEL(15),
    MAP_HEIGHT_LEVEL(15),
    MAP_HEIGHT_LEVEL(6),
    MAP_CMD_FORK_END
  };

  /** $E2E8: forked_road_exit_left_lanes */
  static const u8 forked_road_exit_left_lanes[13] = {
    0, /* pad */
    MAP_LANES_2L(10),
    MAP_LANES_2LTO3L(2),
    MAP_LANES_3L(10),
    MAP_LANES_3LTO4(2),
    MAP_LANES_4(12),
    MAP_CMD_FORK_END
  };

  /** $E2F4: forked_road_exit_right_lanes */
  static const u8 forked_road_exit_right_lanes[13] = {
    0, /* pad */
    MAP_LANES_2R(10),
    MAP_LANES_2RTO3R(2),
    MAP_LANES_3R(10),
    MAP_LANES_3RTO4(2),
    MAP_LANES_4(12),
    MAP_CMD_FORK_END
  };
  // clang-format on

  int D_curve_type; /* curvature byte to fill: +4 (right turn) or -4 (left) (was D) */
  int E_lanes_type; /* lanes byte to fill: 0x03 (right fork) or 0x01 (left) (was E) */
  int C_obj_offset; /* extra road-buffer offset for zeroing object bytes (was C) */

  /* $BB69: return if fork_distance high byte is zero */
  if ((state->fork_distance & 0xFF00) == 0)
    return;

  if (state->fork_taken == 1)
  {
    /* $BBA1: ef_right */
    D_curve_type                        = 0x04;
    E_lanes_type                        = 0x03;
    state->scenedata.road_leftside_ptr  = forked_road_exit_rightobjs;
    state->scenedata.road_rightside_ptr = forked_road_exit_leftobjs;
    state->scenedata.road_lanes_ptr     = forked_road_exit_right_lanes;
    state->rm.curvature_fork_end_ptr = lookup_map_goto(state->current_stage_number,
      state->rm.rightfork_curve);
    state->rm.height_fork_end_ptr    = lookup_map_goto(state->current_stage_number,
                                                    state->rm.rightfork_height);
    state->rm.lanes_fork_end_ptr     = lookup_map_goto(state->current_stage_number,
      state->rm.rightfork_lanes);
    state->rm.hazards_fork_end_ptr   = lookup_map_goto(state->current_stage_number,
      state->rm.rightfork_hazards);
    state->rm.rightside_fork_end_ptr = lookup_map_goto(state->current_stage_number,
      state->rm.rightfork_rightside);
    state->rm.leftside_fork_end_ptr  = lookup_map_goto(state->current_stage_number,
      state->rm.rightfork_leftside);
    // Conv: Z80 $BBCA LD A,$20; maps to ROADBUF_LANES_OFFSET + 32 = ROADBUF_RIGHTOBJS_OFFSET
    C_obj_offset = 32;
  }
  else
  {
    /* $BB74: ef_left */
    D_curve_type                        = 0xFC;
    E_lanes_type                        = 0x01;
    state->scenedata.road_leftside_ptr  = forked_road_exit_leftobjs;
    state->scenedata.road_rightside_ptr = forked_road_exit_rightobjs;
    state->scenedata.road_lanes_ptr     = forked_road_exit_left_lanes;
    state->rm.curvature_fork_end_ptr = lookup_map_goto(state->current_stage_number,
      state->rm.leftfork_curve);
    state->rm.height_fork_end_ptr    = lookup_map_goto(state->current_stage_number,
      state->rm.leftfork_height);
    state->rm.lanes_fork_end_ptr     = lookup_map_goto(state->current_stage_number,
      state->rm.leftfork_lanes);
    state->rm.hazards_fork_end_ptr   = lookup_map_goto(state->current_stage_number,
      state->rm.leftfork_hazards);
    state->rm.rightside_fork_end_ptr = lookup_map_goto(state->current_stage_number,
      state->rm.leftfork_rightside);
    state->rm.leftside_fork_end_ptr  = lookup_map_goto(state->current_stage_number,
      state->rm.leftfork_leftside);
    // Conv: Z80 $BB9D LD A,$40; maps to ROADBUF_LANES_OFFSET + 64 = ROADBUF_LEFTOBJS_OFFSET
    C_obj_offset = 64;
  }

  /* $BBE3: common exit-fork road pointers */
  state->scenedata.road_curvature_ptr = forked_road_exit_curvature;
  state->scenedata.road_height_ptr    = forked_road_exit_height;
  state->scenedata.road_hazard_ptr    = forked_road_exit_hazards;

  /* $BBFD: fill 32 curvature bytes, 32 lanes bytes, 32 object bytes (zeroed).
   * Conv: Z80 uses three DJNZ loops (B=32 each); the buffer wraps modulo 256
   * (ROADBUF_FWD2IDX), so each fill goes through roadbuf_fill's two-memset
   * split rather than one straight memset. */
  roadbuf_fill(state, ROADBUF_CURVATURE_OFFSET, D_curve_type, 32);
  roadbuf_fill(state, ROADBUF_LANES_OFFSET, E_lanes_type, 32);
  roadbuf_fill(state, ROADBUF_LANES_OFFSET + C_obj_offset, 0, 32);

  /* $BC15: reset per-frame road state */
  state->curvature_byte            = 0;
  state->height_byte               = 0;
  state->leftside_byte             = 0;
  state->rightside_byte            = 0;
  state->hazards_counter           = 0;
  state->lanes_counter             = 0;
  state->fork_in_progress          = 0;
  state->fork_taken                = 0;
  state->fork_visible              = 0;
  state->session.no_objects_flag   = 1;
  state->session.spawn_accumulator = 1;
  state->fork_distance             = 0;
}

/* The screen has the format 0b010BBLLLRRRCCCCC (B = band, L = scanline, R = row (group), C = column)
 * The buffer has the format 0b1111LLLLRRRCCCCC (L = scanline, R = row (group))
 */

/**
 * $BC3E: Copy the backbuffer to the playfield and update attributes.
 *
 * Transfers all 128 rows of the road backbuffer to the playfield area of the ZX
 * Spectrum screen ($4800–$57FF), then updates the sky/ground horizon colour row
 * and the smash-meter attribute strip.
 *
 * The Z80 original temporarily hijacks SP to use PUSH/POP as a fast bulk-copy
 * engine: it POPs 16 (or 14) bytes forward out of the backbuffer via HL',
 * reverses them onto the screen by PUSHing from HL, and advances H of each
 * pointer by 1 (= +$100, one ZX scanline) per step. Two passes per row-group
 * cover the left 16 bytes ($BC49 ds_loop_16bytes) then the right 14 bytes
 * ($BCC8 ds_loop_14bytes) of each row. Eight groups of 16 scanlines account for
 * the full 128-row playfield. The ZX screen's non-linear three-band address
 * layout requires a pointer reset to $5011 at the 64-row midpoint ($BD45) and
 * an offset-based advance at $BD4D when the backbuffer high nibble overflows.
 * Conv: All PUSH/POP bulk-copy chains are replaced by memcpy.
 *
 * The attribute section ($BD5A ds_attributes) reads the one-frame-lagged
 * horizon delta from state->horizon_attr[2] to scroll the sky/ground colour
 * boundary up or down by that many attribute rows.
 *
 * The smash-meter section ($BD93 ds_smash_meter) paints six attribute rows at
 * $5962 with the smash-o-meter colour gradient when a perp is sighted.
 */
static void send_playfield(chqstate_t *state)
{
  /* Conv: Z80 restores SP via a self-modified instruction at $BDBE; C
   * has no equivalent and passes the dirty rect to the host draw callback. */

  u8        *HL_scr;       /* screen write pointer (was HL) */
  u8        *HL_buf;       /* backbuffer read pointer (was HL') */
  u16        bufoffset;    /* backbuffer offset for row-group boundary test (Conv: added) */
  ptrdiff_t  screen_off;   /* screen address offset for pointer arithmetic (Conv: added) */
  u8         H_bufpage;    /* backbuffer start page $F0, used as subtraction base (was H) */
  u8         A_buflo;      /* low byte of bufoffset; compared against H_bufpage (was A) */
  int        A_sub;        /* A_buflo − H_bufpage; result of $BD34 SUB H (was A) */
  int        carry;        /* unsigned borrow: set while row-groups remain */
  int        overflow;     /* signed overflow of $BD34 SUB H; fires at 64-row midpoint */
  u8         L_nextlo;     /* low byte of next row-group backbuffer start (was L) */
  u8         A_cur_delta;  /* current horizon attr delta, $E34C (was A) */
  u8         E_prev_delta; /* previous horizon attr delta, $E34D (was E) */
  u8         D_sign;       /* sign extension of E_prev_delta (was D) */
  s16        DE_level;     /* signed attr-row offset in bytes (was DE) */
  u8        *HL_attrs;     /* pointer into attr memory (was HL) */
  u16        BC_attrs;     /* attribute colour word (was BC) */
  u8         C_attr;       /* single attribute byte (was C) */

  HL_scr = ADDRTOSCREEN(0x4811);  // (136, 64)
  HL_buf = ADDRTOBACKBUF(0xF001); // (8, 1)

  for (;;)
  {
    /* Conv: $BC49-$BCB8 ds_loop_16bytes: Z80 uses SP/PUSH/POP chains to bulk-copy
     *       16 bytes per scanline; C uses memcpy. Left-half of each row (bytes 17-32).
     */
    do
    {
      memcpy(HL_scr - 16, HL_buf, 16); HL_scr += 256; HL_buf += 256;
      memcpy(HL_scr - 16, HL_buf, 16); HL_scr += 256; HL_buf += 256;
      memcpy(HL_scr - 16, HL_buf, 16); HL_scr += 256; HL_buf += 256;
      memcpy(HL_scr - 16, HL_buf, 16); HL_scr += 256; HL_buf += 256;
      bufoffset = BACKBUFTOOFFSET_M(HL_buf); // Conv: convert back to offset
      // Loop on the first pass (4 lines of 8 done) but not the second
    }
    while (bufoffset & (1 << 10));

    /* Conv: $BCBE-$BCC7: advance both pointers to the right-half start.
     * $BCC8-$BD27 ds_loop_14bytes: 14-byte copy per scanline (bytes 2-15).
     */
    HL_buf     = OFFSETTOBACKBUF(bufoffset - 0x07F0);
    screen_off = SCREENTOOFFSET_M(HL_scr) - 0x07F2;
    HL_scr     = OFFSETTOSCREEN(screen_off);
    do
    {
      memcpy(HL_scr - 14, HL_buf, 14); HL_scr += 256; HL_buf += 256;
      memcpy(HL_scr - 14, HL_buf, 14); HL_scr += 256; HL_buf += 256;
      memcpy(HL_scr - 14, HL_buf, 14); HL_scr += 256; HL_buf += 256;
      memcpy(HL_scr - 14, HL_buf, 14); HL_scr += 256; HL_buf += 256;
      bufoffset = BACKBUFTOOFFSET_M(HL_buf); // Conv: convert back to offset
      // Loop on the first pass (4 lines of 8 done) but not the second
    }
    while (bufoffset & (1 << 10));

    if ((bufoffset & (1 << 11)) == 0)
    {
      /* HL_buf has advanced past a 0x1000 boundary (bit 11 just cleared),
       * meaning another 16 backbuffer rows have been written and it is
       * time to advance to the next row-group.
       *
       * This is a Z80 "SUB H" on the low byte of bufoffset, using H set
       * to 0xF0 — the high byte of BACKBUFFER_START_ADDRESS.  Each time
       * the magic fires, A_buflo holds successive low bytes of the
       * end-of-group bufoffset: 0x11, 0x31, 0x51, 0x71, 0x91, 0xB1,
       * 0xD1, 0xF1.
       *
       * carry    (unsigned A_buflo < H_bufpage = 0xF0): set for the first
       *          seven groups (A_buflo = 0x11..0xD1); clear at 0xF1,
       *          meaning all eight groups of 16 rows (128 total) → break.
       *
       * overflow (signed 8-bit overflow of A_buflo - H_bufpage): fires
       *          when A_buflo + 16 exceeds +127, i.e. the first time
       *          A_buflo = 0x71. That is exactly the 64-row midpoint of
       *          the backbuffer, which corresponds to the boundary between
       *          the ZX Spectrum screen's middle third (rows 64-127,
       *          starting at 0x4811) and its bottom third (rows 128-191,
       *          starting at 0x5011).
       *
       * L_nextlo = (A_buflo - H_bufpage) & 0xFF is the low byte of the
       * next row-group's backbuffer start address, so
       * ADDRTOBACKBUF(0xF000 | L_nextlo) resets HL_buf to the next group.
       */
      H_bufpage = 0xF0;
      A_buflo   = bufoffset & 0xFF;
      A_sub     = A_buflo - H_bufpage;
      carry     = (A_buflo < H_bufpage); // unsigned: set while rows remain
      overflow  = ((H_bufpage ^ A_buflo) & (A_sub ^ A_buflo)) >> 7; // V-flag
      L_nextlo  = A_sub; // low byte of next group start

      if (!carry)
        break; // A_buflo >= 0xF0: all 128 rows written

      HL_buf = ADDRTOBACKBUF((H_bufpage << 8) | L_nextlo); // next row-group

      if (!overflow)
      {
        screen_off = SCREENTOOFFSET_M(HL_scr) - 0x07EE;
        HL_scr     = OFFSETTOSCREEN(screen_off);
      }
      else
      {
        // 64-row midpoint: jump to the ZX screen's bottom third
        HL_scr = ADDRTOSCREEN(0x5011); // (136, 128)
      }
    }
    else
    {
      screen_off  = SCREENTOOFFSET_M(HL_scr) - 0x07EE;
      HL_scr      = OFFSETTOSCREEN(screen_off);
      HL_buf     -= 16;
    }
  }

  /* Set screen attributes */
  {
    // Don't update the attributes if the level intro screen is being shown
    if (state->dont_draw_screen_attrs)
      goto exit;

    A_cur_delta            = state->horizon_attr[1]; // current delta ($E34C)
    E_prev_delta           = state->horizon_attr[2]; // previous delta ($E34D)
    state->horizon_attr[2] = A_cur_delta;            // $E34D = current
    // $BD67 LD A,E — use the *previous* delta for movement this frame
    if (E_prev_delta != 0)
    {
      // Sign-extend from E_prev_delta before shifting it
      D_sign       = (E_prev_delta >= 64) ? 0xFF : 0x00; /* was SBC A,A */
      E_prev_delta = (E_prev_delta << 2); /* previous * 4 (attr bytes) */
      DE_level      = (D_sign << 8) | E_prev_delta;

      assert(state->session.horizon_attribute != 0);

      HL_attrs = ADDRTOATTRS(state->session.horizon_attribute);

      // Set sky colour by default
      BC_attrs = (attribute_BRIGHT_BLACK_OVER_CYAN << 8) |
                 attribute_BRIGHT_BLACK_OVER_CYAN;
      // $BD76 JR Z — sky if D==0, ground if D!=0
      if (DE_level < 0)
      {
        // Set ground colour; adjust pointer up before filling
        BC_attrs  = state->stage->ground_colour;
        HL_attrs += DE_level;
      }

      /* Z80 fills 30 bytes backward via PUSH BC×15 from end-of-row pointer;
       * equivalent forward fill starts 30 bytes before HL_attrs.
       */
      memset(HL_attrs - 30, BC_attrs & 0xFF, 30);
      // $BD8F ADD HL,DE — sky only: advance pointer to next row
      if (DE_level >= 0)
        HL_attrs += DE_level;
      state->session.horizon_attribute = ATTRSTOADDR(HL_attrs);
    }

    /* Set smash meter attributes */

    if (state->sighted_flag == 0
        || state->perp_caught_phase >= PERPCAUGHTPHASE_STOPPED)
      goto exit;

    HL_attrs = ADDRTOATTRS(0x5962); // attr (2, 11)

    C_attr = attribute_BRIGHT_BLACK_OVER_RED;
    *HL_attrs = C_attr; HL_attrs += SCREEN_ATTRIBUTES_WIDTH;
    *HL_attrs = C_attr; HL_attrs += SCREEN_ATTRIBUTES_WIDTH;
    C_attr = attribute_BRIGHT_BLACK_OVER_MAGENTA;
    *HL_attrs = C_attr; HL_attrs += SCREEN_ATTRIBUTES_WIDTH;
    *HL_attrs = C_attr; HL_attrs += SCREEN_ATTRIBUTES_WIDTH;
    C_attr = attribute_BRIGHT_BLACK_OVER_GREEN;
    *HL_attrs = C_attr; HL_attrs += SCREEN_ATTRIBUTES_WIDTH;
    *HL_attrs = C_attr; HL_attrs += SCREEN_ATTRIBUTES_WIDTH;
    C_attr = attribute_BRIGHT_BLACK_OVER_WHITE;
    *HL_attrs = C_attr; HL_attrs += SCREEN_ATTRIBUTES_WIDTH;
    *HL_attrs = C_attr;
  }

exit:
  update_whole_playfield(state); /* Conv: added */
}

/**
 * $BDC1: Clear the playfield bitmap and set the attribute colour gradient.
 *
 * Clears the playfield (lower two-thirds of screen) via clear_playfield, then
 * resets its bitmap to $FF and lays in three attribute bands: two rows of plain
 * sky (black/cyan), three rows of bright sky (bright black/cyan), and eleven
 * rows of the stage ground colour. Finally stamps both edge columns of every
 * playfield attribute row with black-on-black to hide the road overdraw at the
 * screen borders.
 */
static void set_playfield_attrs(chqstate_t *state)
{
  u8  *HL_attrs;     /* attribute pointer walking left/right edge columns (was HL) */
  int  DE_offset;    /* byte distance from left to right edge column in one row (was DE) */
  int  B_iterations; /* row iteration count (was B) */

  clear_playfield(state);

  /* Conv: $BDC4-$BDCF: LDIR re-clears $4800-$57FF with $FF, duplicating work
   * done by clear_playfield. The Z80 BC=$0FFF causes the copy to overshoot
   * by one row into $5800-$58FF (top-third attribute rows), but those bytes
   * are restored by scoreboard drawing immediately after and are harmless. */
  memset(ADDRTOSCREEN(SCREEN_PLAYFIELD_BITMAP_ADDR), XXXXXXXX,
         PLAYFIELD_HEIGHT * SCREEN_BITMAP_ROWBYTES);

  /* $BDD1-$BDDB: rows 0-1 of playfield → $28 (black ink, cyan paper: sky) */
  memset(ADDRTOATTRS(SCREEN_PLAYFIELD_ATTRS_ADDR),
         attribute_BLACK_OVER_CYAN,
         2 * SCREEN_ATTRIBUTES_ROWBYTES);

  /* $BDDD-$BDE1: rows 2-4 of playfield → $68 (bright black/cyan: lit sky) */
  memset(ADDRTOATTRS(SCREEN_PLAYFIELD_ATTRS_ADDR + 2 * SCREEN_ATTRIBUTES_ROWBYTES),
         attribute_BRIGHT_BLACK_OVER_CYAN,
         3 * SCREEN_ATTRIBUTES_ROWBYTES);

  /* $BDE3-$BDEA: rows 5-15 of playfield → stage ground colour */
  memset(ADDRTOATTRS(SCREEN_PLAYFIELD_ATTRS_ADDR + 5 * SCREEN_ATTRIBUTES_ROWBYTES),
         state->stage->ground_colour,
         11 * SCREEN_ATTRIBUTES_ROWBYTES);

  /* $BDEC-$BDF8: write $00 (black/black) to attribute columns 0 and 31 of
   * each of the 16 playfield rows. HL starts at row 0 col 0; ADD HL,DE
   * (DE=$001F=31) steps to col 31 of the same row; INC HL then lands on
   * col 0 of the next row. D=$00 is both the write value and the high byte
   * of the stride, so attribute_BLACK_OVER_BLACK is used directly. */
  HL_attrs  = ADDRTOATTRS(SCREEN_PLAYFIELD_ATTRS_ADDR);
  DE_offset = SCREEN_ATTRIBUTES_ROWBYTES - 1; /* $1F = col 31 offset within a row */
  B_iterations = 16;
  do
  {
    *HL_attrs    = attribute_BLACK_OVER_BLACK; /* left edge: col 0 */
    HL_attrs    += DE_offset;
    *HL_attrs++  = attribute_BLACK_OVER_BLACK; /* right edge: col 31 */
  }
  while (--B_iterations > 0);

  update_whole_playfield(state); /* Conv: added */
}

/**
 * $BDFB: Read the next map frame into the road buffer.
 *
 * Resets the per-frame SFX triggers and the allow-spawning counter, then
 * decides how many times to advance the cyclic road buffer this frame. At
 * normal speed (high byte of speed = 0) the buffer advances once only when
 * fast_counter overflows after accumulating the speed value. At high speed
 * (high byte odd) the buffer is advanced once unconditionally before the
 * accumulation, and a second time if the accumulation overflows. All actual
 * buffer advancing and data-channel decoding are delegated to
 * rm_cycle_buffer_offset.
 */
static void read_map(chqstate_t *state)
{
  u8  *HL_fast_counter; /* pointer to the per-frame accumulator (was HL) */
  int  DE_speed;        /* current vehicle speed word (was DE) */
  int  A_speed_lo;      /* low byte of speed; added to fast_counter each frame (was A) */

  state->trigger_lefthand_sfx = state->trigger_righthand_sfx = 0;
  state->allow_spawning                                      = 0;

  HL_fast_counter = &state->fast_counter;
  DE_speed        = state->speed;
  A_speed_lo      = DE_speed & 0xFF;

  /* $BE0D-$BE10: RR D sets carry = D's old bit 0; JR NC skips when carry=0.
   * Extra cycle when D is odd (in practice D is 0 or 1, so this is
   * equivalent to D != 0). Conv: translated as (DE_speed & 0x100) which
   * checks bit 0 of D exactly; the prior C `speed > 255` was equivalent
   * for D in {0,1} but wrong for D >= 2. */
  if (DE_speed & 0x100)
    rm_cycle_buffer_offset(state, HL_fast_counter);

  *HL_fast_counter += (u8)A_speed_lo;

  /* $BE1A-$BE1C: LD A,$00; JP NC,$C0D9: if no carry skip to rm_inc_spawning
   * with A=0. Conv: the $C0D9 ADD A,(HL) with A=0 is a no-op (allow_spawning
   * stays 0); omitted. */
  if (*HL_fast_counter >= (u8)A_speed_lo) { /* JP NC: no overflow */
    check_hazard_collisions(state);
    return;
  }

  /* carry: cycle the buffer a second time this frame */
  rm_cycle_buffer_offset(state, HL_fast_counter);
}

/**
 * $BE1F: Cycle road buffer by one slot and decode all map data channels.
 *
 * Advances roadbufptr by one position in the cyclic road buffer, then decodes
 * six data channels into the new slot: curvature ($BE3A), height ($BEC4), lanes
 * ($BEF2), right-side objects ($BF55), left-side objects ($BF9E), and hazards
 * ($BFE7). Each channel is run-length encoded as $CT bytes where the high
 * nibble is a countdown counter and the low nibble carries the type. When the
 * counter expires (i.e. subtracting 16 produces carry), a new map byte is
 * loaded; a zero escape byte introduces a command — goto (0), fork-end (1), or
 * fork-split (2). After channel decoding the road level is advanced, all six
 * hazard slots are ticked ($C01D), and if the dirt/stones copy-back flag is set
 * ($C0BE) the xpos fork buffer is shifted down by one entry. Exits via
 * check_hazard_collisions.
 *
 * \param[in] HL_fast_counter Pointer to the fast_counter field; the Z80 used
 *                            HL+1 (= &road_buffer_offset) to advance the
 *                            buffer. Conv: unused in C — roadbufptr is advanced
 *                            directly via ROADBUF_FWD2PTR. (was HL)
 */
static void rm_cycle_buffer_offset(chqstate_t *state, u8 *HL_fast_counter)
{
  u8 *HL_rightside_ptr; /* road buffer right-side objects slot (was HL) */
  u8 *HL_leftside_ptr;  /* road buffer left-side objects slot (was HL) */

  u8        *HL_curve_ptr;       /* road buffer curvature slot (was HL) */
  u8         A_curve_byte;       /* raw curvature byte from map; format $CT (was A) */
  const u8  *DE_curve_ptr;       /* road curvature map read pointer (was DE) */
  int        A_curvature;        /* decoded curvature value written to road buffer (was A) */

  u8        *HL_height_ptr;      /* road buffer height slot (was HL) */
  u8         A_height_byte;      /* raw height byte from map; format $CT (was A) */
  const u8  *DE_height_ptr;      /* road height map read pointer (was DE) */

  u8        *HL_lanes_ptr;       /* road buffer lanes slot (was HL) */
  u8         A_lanes_counter;    /* lanes countdown; reloads at 0xFF (was A) */
  const u8  *DE_lanes_ptr;       /* road lanes map read pointer (was DE) */
  u8         A_lanes_byte;       /* lanes command/type byte from map (was A) */
  int        C_lanes_byte;       /* current lanes byte for count-resume path (was C) */

  u8        *HL_hazards_ptr;     /* road buffer hazards slot (was HL) */
  u8         A_rightside_byte;   /* raw right-side objects byte from map; format $CT (was A) */
  const u8  *DE_rightside_ptr;   /* right-side objects map read pointer (was DE) */
  u8         A_leftside_byte;    /* raw left-side objects byte from map; format $CT (was A) */
  const u8  *DE_leftside_ptr;    /* left-side objects map read pointer (was DE) */
  u8         A_hazards_counter;  /* hazards countdown; reloads at 0xFF (was A) */
  const u8  *DE_hazards_ptr;     /* hazards map read pointer (was DE) */
  u8         A_hazards_byte;     /* hazards command byte from map (was A) */

  hazard_t  *IX_hazard;          /* pointer to current hazard slot being updated (was IX) */
  int        C_overtake_bonus;   /* count of scored overtakes this cycle (was C) */
  int        B_iterations;       /* countdown over 6 hazard slots (was B) */
  u8         old_used;           /* hazard[0].used before RLC (was A) */
  int        A_flags_inc;        /* hazard_flags + 1 for signed/zero check (was A) */

  u8        *copy_base;          /* base of xpos.fork_right for copy-back */
  u8        *HL_src;             /* copy-back loop source pointer (was HL) */
  u8        *DE_dst;             /* copy-back loop destination pointer (was DE) */
  int        BC_count;           /* copy-back loop byte count (was BC) */

  NOT_USED(HL_fast_counter);

  /* Advance roadbufptr */
  state->roadbufptr = ROADBUF_FWD2PTR(1);

  /* Set sound effect triggers (before we clobber those bytes) */
  /* We fetch and store these flags separately but the sole user drive_sfx
   * ultimately just merges them together. */
  /* offset 96 -> first byte of right hand objects */
  HL_rightside_ptr              = ROADBUF_FWD2PTR(95);
  state->trigger_righthand_sfx |= *HL_rightside_ptr;
  /* offset 128 -> first byte of left hand objects */
  HL_leftside_ptr = &state->roadbuf_start[ROADBUF_PTR2IDX(HL_rightside_ptr + 32)];
  state->trigger_lefthand_sfx |= *HL_leftside_ptr;

  /* ---------------- *
   * $BE3A: CURVATURE *
   * ---------------- */

  /* We point at the FINAL byte of curvature data here. */
  HL_curve_ptr = &state->roadbuf_start[ROADBUF_PTR2IDX(HL_leftside_ptr - 96)];

  /* Format: $CT where [C]ounter; Curve [T]ype */
  A_curve_byte = state->curvature_byte - 16;
  /* If it carries we need to load a new curvature byte */
  if (A_curve_byte >= 240)
  {
    DE_curve_ptr = state->scenedata.road_curvature_ptr + 1;
    A_curve_byte = *DE_curve_ptr;
    if (A_curve_byte == 0)
    {
      // Escape byte (0): read command byte.

      // Conv: EX DE,HL register swap was folded in from $BE4E here to $BE75 below

      DE_curve_ptr++;
      A_curve_byte = *DE_curve_ptr++;
      if (A_curve_byte != MAP_CMDCODE_GOTO) { /* not 0 */
        if (A_curve_byte != MAP_CMDCODE_FORK_END) { /* not 1 */
          // $BE58 - Split command (2)
          state->rm.leftfork_curve  = wordat(DE_curve_ptr + 0);
          state->rm.rightfork_curve = wordat(DE_curve_ptr + 2);
          DE_curve_ptr              = &forked_road_curvature[0];
        }
        else
        {
          // $BE6C - Fork end command (1)
          DE_curve_ptr = state->rm.curvature_fork_end_ptr;
        }
      }
      else
      {
        // $BE71 - Goto command (0)
        DE_curve_ptr = lookup_map_goto(state->current_stage_number, wordat(DE_curve_ptr));
      }

      // $BE75
      A_curve_byte = *DE_curve_ptr;
    }

    // $BE77
    state->scenedata.road_curvature_ptr  = DE_curve_ptr;
    A_curve_byte                        -= 16;
  }

  // $BE7D - save curvature byte
  state->curvature_byte = A_curve_byte;
  A_curvature           = A_curve_byte & 0x0F;
  if (A_curvature & 8)
    A_curvature = -(A_curvature & 7); // was NEG
  *HL_curve_ptr = (u8) (A_curvature * 2); /* ADD A,A; may be < 0 */

  /* ------------- *
   * $BE90: HEIGHT *
   * ------------- */

  HL_height_ptr = &state->roadbuf_start[ROADBUF_PTR2IDX(HL_curve_ptr + 32)];

  /* Format: $CT where [C]ounter; Height [T]ype */
  A_height_byte = state->height_byte - 16;
  /* If it carries we need to load a new height byte */
  if (A_height_byte >= 240)
  {
    DE_height_ptr = state->scenedata.road_height_ptr + 1;
    A_height_byte = *DE_height_ptr;
    if (A_height_byte == 0)
    {
      // Escape byte (0): read command byte.

      // Conv: EX DE,HL register swap was folded in from $BE4E here to $BE75 below

      DE_height_ptr++;
      A_height_byte = *DE_height_ptr++;
      if (A_height_byte != MAP_CMDCODE_GOTO) { /* not 0 */
        if (A_height_byte != MAP_CMDCODE_FORK_END) { /* not 1 */
          // $BEAA - Split command (2)
          state->rm.leftfork_height  = wordat(DE_height_ptr + 0);
          state->rm.rightfork_height = wordat(DE_height_ptr + 2);
          DE_height_ptr              = &forked_road_height[0];
        }
        else
        {
          // $BEBE - Fork end command (1)
          DE_height_ptr = state->rm.height_fork_end_ptr;
        }
      }
      else
      {
        // $BEC3 - Goto command (0)
        DE_height_ptr = lookup_map_goto(state->current_stage_number, wordat(DE_height_ptr));
      }

      // $BEC7
      A_height_byte = *DE_height_ptr;
    }

    // $BEC9
    state->scenedata.road_height_ptr  = DE_height_ptr;
    A_height_byte                    -= 16;
  }

  // $BECF - save height byte
  state->height_byte = A_height_byte;
  *HL_height_ptr     = (A_height_byte & 0x0F) - 8;

  /* ------------ *
   * $BEDB: LANES *
   * ------------ */

  HL_lanes_ptr = state->roadbuf_start + ROADBUF_PTR2IDX(HL_height_ptr + 32);

  /* Format: $CC $TT where [CC]ounter; Lane [TT]ype */
  A_lanes_counter = state->lanes_counter - 1;
  /* If it runs out we need to load a new lanes byte */
  if (A_lanes_counter == 0xFF)
  {
    DE_lanes_ptr    = state->scenedata.road_lanes_ptr + 1;
    A_lanes_counter = *DE_lanes_ptr;
    if (A_lanes_counter == 0)
    {
      // Escape byte (0): read command byte.

      // Conv: EX DE,HL register swap was folded in from $BEEB here to $BF12 below

      DE_lanes_ptr++;
      A_lanes_byte = *DE_lanes_ptr++;
      switch (A_lanes_byte)
      {
      case MAP_CMDCODE_GOTO:
        // $BF0E - Goto command (0)
        DE_lanes_ptr = lookup_map_goto(state->current_stage_number, wordat(DE_lanes_ptr));
        break;
      case MAP_CMDCODE_FORK_END:
        // $BF09 - Fork end command (1)
        DE_lanes_ptr = state->rm.lanes_fork_end_ptr;
        break;
      default:
        // $BEF5 - Split command (2)
        state->rm.leftfork_lanes  = wordat(DE_lanes_ptr + 0);
        state->rm.rightfork_lanes = wordat(DE_lanes_ptr + 2);
        DE_lanes_ptr              = &forked_road_lanes[0];
        break;
      }

      /* $BF12-$BF13: the reload lands in A_lanes_counter — the Z80 keeps the
       * counter byte in A through $BF13/$BF14. Reading it into A_lanes_byte
       * left the $BF15 store computing 0 - 1 = 255 after any lanes command,
       * stalling the channel for ~256 steps (tunnel walls arrived long after
       * the tunnel lights). Same shape as the hazards-channel fix.
       */
      A_lanes_counter = *DE_lanes_ptr;
    }

    // $BF14 - save lanes bytes
    state->lanes_counter = A_lanes_counter - 1;
    DE_lanes_ptr++;
    state->scenedata.road_lanes_ptr = DE_lanes_ptr;
    *HL_lanes_ptr = *DE_lanes_ptr & 0xF7;
    state->rm.lanes_byte = *DE_lanes_ptr & 0xFB;
  }
  else
  {
    // $BF29 - rm_lanes_count_resume
    state->lanes_counter = A_lanes_counter;
    C_lanes_byte         = state->rm.lanes_byte;
    if (C_lanes_byte & 0x0C)
      state->rm.lanes_byte = C_lanes_byte & 0xF3;
    *HL_lanes_ptr = C_lanes_byte;
  }

  /* ----------------- *
   * $BF3E: SKIP CHECK *
   * ----------------- */

  // $BF3A - done
  HL_rightside_ptr = state->roadbuf_start + ROADBUF_PTR2IDX(HL_lanes_ptr + 32);

  if (state->session.no_objects_flag != 1)
  {
    *HL_rightside_ptr = 0; // rightside slot
    HL_leftside_ptr = state->roadbuf_start + ROADBUF_PTR2IDX(HL_rightside_ptr + 32);
    *HL_leftside_ptr = 0; // leftside slot
    HL_hazards_ptr = state->roadbuf_start + ROADBUF_PTR2IDX(HL_leftside_ptr + 32);
    *HL_hazards_ptr = 0; // hazards slot
    state->session.no_objects_flag = 1;
  }
  else
  {
    /* ------------------------- *
     * $BF55: RIGHT-SIDE OBJECTS *
     * ------------------------- */

    /* Format: $CT where [C]ounter; Height [T]ype */
    A_rightside_byte = state->rightside_byte - 16;
    /* If it carries we need to load a new right hand byte */
    if (A_rightside_byte >= 240)
    {
      DE_rightside_ptr = state->scenedata.road_rightside_ptr + 1;
      A_rightside_byte = *DE_rightside_ptr;
      if (A_rightside_byte == 0)
      {
        // Escape byte (0): read command byte.

        // Conv: EX DE,HL register swap was folded in from $BF65 here to $BF8E below

        DE_rightside_ptr++;
        A_rightside_byte = *DE_rightside_ptr++;
        if (A_rightside_byte != MAP_CMDCODE_GOTO) { /* not 0 */
          if (A_rightside_byte != MAP_CMDCODE_FORK_END) { /* not 1 */
            // $BF6F - Split command (2)
            state->rm.leftfork_rightside  = wordat(DE_rightside_ptr + 0);
            state->rm.rightfork_rightside = wordat(DE_rightside_ptr + 2);
            DE_rightside_ptr              = &fork_leftrightobjs[1]; // $E2C1
          }
          else
          {
            // $BF83 - Fork end command (1)
            DE_rightside_ptr = state->rm.rightside_fork_end_ptr;
          }
        }
        else
        {
          // $BF88 - Goto command (0)
          DE_rightside_ptr = lookup_map_goto(state->current_stage_number, wordat(DE_rightside_ptr));
        }

        // $BF8C
        A_rightside_byte = *DE_rightside_ptr;
      }

      // $BF8E
      state->scenedata.road_rightside_ptr  = DE_rightside_ptr;
      A_rightside_byte                    -= 16;
    }

    // $BF94 - save right side byte
    state->rightside_byte = A_rightside_byte;
    *HL_rightside_ptr     = A_rightside_byte & 0x0F;

    /* ------------------------ *
     * $BF9E: LEFT-SIDE OBJECTS *
     * ------------------------ */

    HL_leftside_ptr = state->roadbuf_start + ROADBUF_PTR2IDX(HL_rightside_ptr + 32);

    /* Format: $CT where [C]ounter; Height [T]ype */
    A_leftside_byte = state->leftside_byte - 16;
    /* If it carries we need to load a new left hand byte */
    if (A_leftside_byte >= 240)
    {
      DE_leftside_ptr = state->scenedata.road_leftside_ptr + 1;
      A_leftside_byte = *DE_leftside_ptr;
      if (A_leftside_byte == 0)
      {
        // Escape byte (0): read command byte.

        // Conv: EX DE,HL register swap was folded in from $BFAB here to $BFD5 below

        DE_leftside_ptr++;
        A_leftside_byte = *DE_leftside_ptr++;
        if (A_leftside_byte != MAP_CMDCODE_GOTO) { /* not 0 */
          if (A_leftside_byte != MAP_CMDCODE_FORK_END) { /* not 1 */
            // $BFB8 - Split command (2)
            state->rm.leftfork_leftside  = wordat(DE_leftside_ptr + 0);
            state->rm.rightfork_leftside = wordat(DE_leftside_ptr + 2);
            DE_leftside_ptr              = &fork_leftrightobjs[0]; // $E2C0
          }
          else
          {
            // $BFCC - Fork end command (1)
            DE_leftside_ptr = state->rm.leftside_fork_end_ptr;
          }
        }
        else
        {
          // $BFD1 - Goto command (0)
          DE_leftside_ptr = lookup_map_goto(state->current_stage_number, wordat(DE_leftside_ptr));
        }

        // $BFD5
        A_leftside_byte = *DE_leftside_ptr;
      }

      state->scenedata.road_leftside_ptr  = DE_leftside_ptr;
      A_leftside_byte                    -= 16;
    }

    // $BFDD - save left side byte
    state->leftside_byte = A_leftside_byte;
    *HL_leftside_ptr     = A_leftside_byte & 0x0F;

    /* -------------- *
     * $BFE7: HAZARDS *
     * -------------- */

    HL_hazards_ptr = state->roadbuf_start + ROADBUF_PTR2IDX(HL_leftside_ptr + 32);

    /* Format: single $CC counter bytes only — the written hazard value is
     * the self-modified rm.hazard_byte ($C058), set by commands 3..9. */
    A_hazards_counter = state->hazards_counter - 1;
    /* If it runs out we need to load a new hazards byte */
    if (A_hazards_counter == 0xFF)
    {
      DE_hazards_ptr = state->scenedata.road_hazard_ptr + 1;

rm_restart_hazards_read: // $BFF3
      A_hazards_counter = *DE_hazards_ptr;
      if (A_hazards_counter == 0)
      {
        // Escape byte (0): read command byte.

        // Conv: EX DE,HL register swap was folded in from $BFF7 here to $C04E below

        DE_hazards_ptr++;
        A_hazards_byte = *DE_hazards_ptr++;
        if (A_hazards_byte != MAP_CMDCODE_GOTO)
        {
          /* cmd was NOT 0 */
          A_hazards_byte--;
          if (A_hazards_byte != 0)
          {
            /* cmd was NOT 1 either */
            A_hazards_byte--;
            if (A_hazards_byte != 0)
            {
              /* cmd was NOT 2 either */
              A_hazards_byte--;
              if (A_hazards_byte >= 7)
              {
                /* cmd 10+ */
                if (A_hazards_byte >= 10)
                {
                  /* cmd 13+ */
                  if (A_hazards_byte >= 12)
                    /* cmd 15+: helicopter control = cmd - 14 */
                    state->helicopter_control = A_hazards_byte - 11;
                  else
                    /* $C018: cmd 13/14 → dont_spawn_cars = cmd - 13 */
                    state->dont_spawn_cars = A_hazards_byte - 10;
                  /* $C016/$C01D
                   * DE_hazards_ptr ↔ HL_lanes_ptr; // was EX DE,HL (folded away)
                   */
                  goto rm_restart_hazards_read;
                }
                else
                {
                  // $C01F: cmd 10/11/12 → floating_arrow = cmd - 10
                  A_hazards_byte -= 7; // floating_arrow = A - 7 (from A = cmd-3)
                  state->floating_arrow = A_hazards_byte;
                  if (A_hazards_byte != 0)
                    state->correct_fork = A_hazards_byte;
                  /* $C029
                   * DE_hazards_ptr ↔ HL_lanes_ptr; // was EX DE,HL (folded away)
                   */
                  goto rm_restart_hazards_read;
                }
              }
              else
              {
                // $C02C: cmd 3..9 → rm.hazard_byte = cmd - 3
                state->rm.hazard_byte = A_hazards_byte;
              }
            }
            else
            {
              // $C031 - Split command (2)
              state->rm.leftfork_hazards  = wordat(DE_hazards_ptr + 0);
              state->rm.rightfork_hazards = wordat(DE_hazards_ptr + 2);
              DE_hazards_ptr              = &fork_hazards[0];
            }
          }
          else
          {
            // $C045 - Fork end command (1)
            DE_hazards_ptr = state->rm.hazards_fork_end_ptr;
          }
        }
        else
        {
          // $C04A - Goto command (0)
          DE_hazards_ptr = lookup_map_goto(state->current_stage_number, wordat(DE_hazards_ptr));
        }

        /* $C04E: pointer already set up; byte is always regular here
         * DE_hazards_ptr ↔ HL_lanes_ptr; // was EX DE,HL (folded away)
         * Conv: the reload lands in A_hazards_counter — the Z80 keeps the
         * regular data byte in A through $C04F/$C054/$C055. Reading it into
         * A_hazards_byte left the $C055 store holding the escape byte (0),
         * swallowing the first WAIT after any command (the fork arrow
         * vanished ~2 steps after the SPLIT instead of after WAIT(12)).
         */
        A_hazards_counter = *DE_hazards_ptr;
      }

      // $C050
      state->scenedata.road_hazard_ptr = DE_hazards_ptr;
      A_hazards_counter--;
    }

    // $C055
    state->hazards_counter         = A_hazards_counter;
    *HL_hazards_ptr                = state->rm.hazard_byte;
    state->session.no_objects_flag = 2;
  }

  // $C05C (also entered from skip path with no_objects_flag=1)
  update_road_level(state);

  // Hazard update loop ($C062): iterate over all 6 hazard slots.
  IX_hazard        = &state->hazards[0];
  C_overtake_bonus = 0;
  for (B_iterations = 6; B_iterations > 0; B_iterations--, IX_hazard++)
  {
    old_used        = IX_hazard->used;
    IX_hazard->used = (u8)((old_used << 1) | (old_used >> 7)); // RLC
    if (!(old_used & 0x80)) // bit 7 was clear → skip
      continue;

    // rm_c080: bit 7 was set (hazard is active)
    A_flags_inc = (u8) (IX_hazard->hazard_flags + 1);
    /* Conv: truncate to 8 bits so 0xFF wraps to 0, matching Z80 INC A */
    if (A_flags_inc == 0) { // hazard_flags was 0xFF: rm_c096
      A_flags_inc = IX_hazard->distance; // value before the subtract, for the borrow test
      /* SUB $01 always executes and always stores, wrapping 0 -> 255 (Conv:
       * the u8 field assignment performs the wraparound).
       */
      IX_hazard->distance = (u8) (A_flags_inc - 1);
      if (A_flags_inc == 0) { // rm_c0b2: distance was already 0 -> borrowed
        IX_hazard->lane_or_perp_dist_hi--;
        continue;
      }
      if (IX_hazard->distance != 0) // non-zero result: keep going
        continue;
      // distance just hit 0 (no borrow)
      if (IX_hazard->lane_or_perp_dist_hi != 0)
        continue;
      IX_hazard->distance  = 1;
      IX_hazard->dist_frac = 0xFF;
      continue;
    }

    // hazard_flags != 0xFF: decrement distance
    if (--IX_hazard->distance == 0)
    {
      IX_hazard->used = 0; // mark unused
      if ((u8)(IX_hazard->hazard_flags + 1) & 0x80) // RLA carry: hazard_flags >= 0x7F
        C_overtake_bonus++;
    }
  }
  state->overtake_bonus_counter = C_overtake_bonus;

  // $C0BB: copy block if rm.scroll_dirt_particles is set
  if (state->rm.scroll_dirt_particles)
  {
    copy_base = (u8 *)state->xpos.fork_right;
    HL_src    = copy_base + 0x73;
    DE_dst    = copy_base + 0x77;
    BC_count  = 0x26;
    do
    {
      HL_src -= 2;
      DE_dst -= 2;
      *DE_dst-- = *HL_src--; BC_count--;
      *DE_dst-- = *HL_src--; BC_count--;
    }
    while (BC_count != 0);
    HL_src++;
    *HL_src = 0;
  }

  // rm_allow_car_spawning ($C0D7)
  state->allow_spawning++;

  check_hazard_collisions(state); /* tail call */
}

/**
 * $C0E1: Prepare tunnel rendering for the current frame.
 *
 * Three mutually exclusive paths:
 *
 * 1. Not yet in a tunnel (dt.tunnel_visible == 0, dr.in_tunnel == 0): clears
 * tunnel_sfx, NOPs out the draw_tunnel CALL hooks, returns.
 *
 * 2. In tunnel but tunnel not yet marked visible (dt.tunnel_visible == 0,
 * dr.in_tunnel != 0): scans adjacent pairs of xpos.centre entries working
 * inward from near-perspective rows, counting how many steps before the values
 * converge. Stores that count as dt.tunnel_distance, sets dt.tunnel_visible = 2
 * and falls through to arm the hooks.
 *
 * 3. Tunnel already visible (dt.tunnel_visible != 0): skips the scan and falls
 * straight through to arm the hooks.
 *
 * Sets the draw_tunnel hooks by patching dee.draw_tunnel_far_slot / dee.draw_tunnel_each_slot
 * with Z80_CALL_NN, and writes dt.far_wall_mode = dr.in_tunnel ^ 1.
 */
static void prepare_tunnel(chqstate_t *state)
{
  int   A_tunnel_visible; /* dt.tunnel_visible: 0 until tunnel appears (was A at $C0E1) */
  int   A_in_tunnel;      /* dr.in_tunnel value; doubles as loop counter (was A at $C0E5) */
  s16  *HL_main;          /* pointer into xpos.centre, main-register stream (was HL) */
  int   BC_main;          /* previous entry from main stream; updated each iteration (was BC) */
  s16  *HLdash;           /* pointer into xpos.centre, shadow-register stream (was HL') */
  int   DEdash;           /* previous entry from shadow stream (was DE') */
  int   carry;            /* carry out of SBC comparisons */
  int   DE_main;          /* current entry from main stream (was DE) */
  int   BCdash;           /* current entry from shadow stream (was BC') */

  /* AND A preserves Z flag through next LD */
  A_tunnel_visible = state->dt.tunnel_visible;
  /* $C0E5: read dr.in_tunnel into A without disturbing Z flag */
  A_in_tunnel = state->dr.in_tunnel;
  /* skip scan if tunnel already visible */
  if (A_tunnel_visible != 0)
    goto pt_arm_hooks;

  /* jump to scan if in tunnel but not yet marked */
  if (A_in_tunnel == 0)
  {
    /* not in tunnel; NOP out the CALL hooks */
    state->tunnel_sfx        = 0;
    state->dee.draw_tunnel_far_slot = 0;
    state->dee.draw_tunnel_each_slot = 0;
    return;
  }

  /* $C100: pt_yes_a_tunnel — in tunnel, not yet marked visible; scan xpos table */
  state->tunnel_sfx = 5; /* quietens road-sfx while inside the tunnel */

  /* $C105-$C10D: main-stream initial values at xpos.centre[121] and [119].
   * $EAF3/$EAF2 = index 121 (byte pointer at high byte of s16 pair). */
  HL_main  = &state->xpos.centre[0xF2 / 2]; /* index 121 */
  BC_main  = *HL_main;
  HL_main -= 2; /* HL -= 4 bytes = 2 s16 entries → index 119 */

  /* $C10E EXX Bank; $C10F-$C117: shadow-stream initial values at [120] and [118] */
  HLdash  = &state->xpos.centre[0xF0 / 2]; /* index 120 */
  DEdash  = *HLdash;
  HLdash -= 2; /* index 118 */

  /* $C118: pt_tunnel_loop.
   * Main stream reads at indices 119, 117, 115 … (step −2), breaks when
   * current < previous (SBC HL,BC carry: narrowing from one side).
   * Shadow stream reads at indices 118, 116, 114 … (step −2), breaks when
   * previous < current (SBC HL,BC carry: narrowing from the other side).
   * Conv: EX DE,HL pairs at $C120/$C126 and $C12E/$C133 are folded away;
   *       PUSH DE / POP BC at $C11C/$C123 collapsed to BC_main = DE_main. */
  do
  {
    /* $C118 EXX Unbank; $C119-$C11F: read next main-stream entry */
    DE_main  = *HL_main;
    HL_main -= 2;
    carry    = (DE_main < BC_main);
    BC_main  = DE_main; /* old DE → BC (was PUSH DE / POP BC) */
    if (carry)
      break;

    /* $C127 EXX Bank; $C128-$C12D: read next shadow-stream entry */
    BCdash  = *HLdash;
    HLdash -= 2;
    /* carry=0 from above: prev < current → converging */
    if (DEdash < BCdash)
      break;
    DEdash = BCdash;
  }
  while (--A_in_tunnel);

  /* store distance and mark visible */
  state->dt.tunnel_distance = 9 - A_in_tunnel;
  A_in_tunnel               = 2;
  state->dt.tunnel_visible  = A_in_tunnel; /* $C141 self-modify $C160 */

pt_arm_hooks:
  /* $C144-$C146: dt.far_wall_mode = dr.in_tunnel ^ 1
   * (= 3 on first appearance with A_in_tunnel=2; dr.in_tunnel^1 when already visible) */
  state->dt.far_wall_mode = A_in_tunnel ^ 1;

  /* $C149-$C157: patch $8F82/$8FA7 with Z80_CALL_NN to arm draw_tunnel hooks */
  state->dee.draw_tunnel_far_slot = state->dee.draw_tunnel_each_slot = Z80_CALL_NN;
}

/**
 * $C15B: Draw tunnel
 *
 * Renders the tunnel entrance, interior, and far wall into the back buffer for
 * the current road scanline. Called via a self-modified CALL instruction
 * patched into the main render loop at $8F82 and $8FA7 when the tunnel is
 * active.
 *
 * Three fill phases are drawn back-to-front using the PUSH-table mechanism (the
 * Z80 uses SP for speed; modelled here with memset):
 *
 * 1. Main body: right wall fill (dt.fill_start_right) then left wall fill
 *    (dt.fill_start_left)
 * 2. Transition rows: right fill only (C = $0F masks every row)
 * 3. Far wall: right fill only (dt.far_wall_mode controls depth)
 *
 * The horizontal fill extents are derived from the road centre-right and left
 * x-position tables, giving the left and right tunnel wall column positions.
 *
 * \param[in] IY_height Pointer to current row's entry in the height table.
 *                      (was IY)
 */
static void draw_tunnel(chqstate_t *state, u8 *IY_height)
{
  int       carry = 0;
  int       A_distance; /* row index of this call; compared to SM trigger (was A) */
  int       A_visible;  /* tunnel-visible countdown; 1 = entrance frame (was A) */
  u8        D_fill;     /* fill byte: $EE for entrance stripes, $FF for interior; rotated per row (was D) */
  u8        L;          /* low byte of HL: xpos byte-offset then backbuf low byte (was L) */
  u8        C;          /* fill width correction derived from road edge positions (was C) */
  s16      *HL;         /* pointer into xpos table during edge calculation (was HL) */
  u8        A;          /* Z80 accumulator; reused for multiple transient values (was A) */
  u8        D;          /* left fill boundary 0..22 (jump-table index), then fill byte (was D) */
  int       E;          /* right fill boundary 0..16 (jump-table index), then fill byte (was E) */
  u8        B;          /* road row data, then fill loop iteration count (was B) */
  int       H;          /* high byte of back-buffer row address ($F0..$FF) (was H) */
  const u8 *DE;         /* pointer into persp_y_scale table (was DE) */
  u16       DE_fill;    /* 16-bit fill word: fill byte repeated (was DE) */
  u8       *HL_backbuf; /* back-buffer row pointer for PUSH-based fill (was HL/SP) */
  u8       *SP_output;  /* per-scanline write pointer; simulates Z80 SP (was SP) */
  int       Adash;      /* A' = running row sum, banked via EX AF,AF' at $C1E5/$C21A/$C27B (was A') */
  u8        Bdash;      /* B' = 16 - IYl + E, banked via EXX at $C208 (was B') */
  int       n_a;        /* PUSH count for first fill: (16 - dt.fill_start_right) (Conv: added) */
  int       n_b;        /* PUSH count for second fill: (16 - dt.fill_start_left) (Conv: added) */

  /* Conv: dt_max_fill ($C188) and the $C1A4 JP M,$C1BC path leave E and B
   * unset in the Z80 too — both are genuine stale-register reads there.
   * For E, every path into dt_max_fill also sets dt.fill_start_right == 22,
   * which makes dt_start_fill's consumer skip dt.fill_start_left entirely, so
   * the stale value is never actually read. For B, dt_compute_fill_bounds
   * does use it (to derive C, the fill-width correction) — that path reads
   * whatever B held on entry to draw_tunnel, and we haven't traced callers
   * to know what that is. Zero-initialised here to avoid C-level UB; the B
   * case may not match original hardware behaviour. */
  E = 0;
  B = 0;

  A_distance = IY_height - &state->height_table[0];
  if (A_distance != state->dt.tunnel_distance)
    return;

  A_visible = state->dt.tunnel_visible;
  D_fill    = 0xEE;
  if (--A_visible)
    D_fill = 0xFF;

  state->dt.fill_pattern = D_fill * 0x0101; /* widen to $EEEE or $FFFF */

  // Conv: Removed SP store ($C16E LD ($C2E4),SP)

  L  = ~((IY_height[0x4E] - 2) << 1);
  C  = 0;
  HL = &state->xpos.centre_right[L / 2];
  A = (*HL >> 8) & 0xFF; /* Conv: LD A,(HL) with L odd reads the high byte of the little-endian s16 */
  if (A == 0)
    goto dt_centre_right_at_zero;

  D = 16;
  if ((s8) A >= 0)
    goto dt_check_left;

dt_max_fill: /* $C188: xpos is wide/positive — use maximum fill extents */
  D = 22;
  L = 31;
  goto dt_start_fill;

dt_centre_right_at_zero:
  /* Conv: Z80 DEC L; LD A,(HL); INC L. L is always odd so L/2 == (L-1)/2
   * (truncation), making HL[0] the same element as (HL) after DEC L. */
  A   = (u8)(*HL & 0xFF);
  A   = (A & 0xF8) >> 3;
  A >>= 1;
  RR(C);
  A++;
  D = A;

dt_check_left: /* $C19C: switch to left xpos table */
  HL = &state->xpos.left[L / 2];
  A = (*HL >> 8) & 0xFF; /* Conv: LD A,(HL) with L odd reads the high byte of the little-endian s16 */
  if (A == 0)
    goto dt_left_at_zero;

  E = 16;
  if ((s8) A < 0)
    goto dt_compute_fill_bounds;

  goto dt_max_fill;

dt_left_at_zero: /* $C1AA: left xpos sentinel is zero; read byte before and add 8 */
  /* Conv: Z80 DEC L then LD A,(HL). As above, L is odd so DEC L gives the same
   * s16 element — HL does not need to move. Carry from ADD A,$08 was missing. */
  L--;
  { int Atmp = (*HL & 0xFF) + 8; carry = Atmp > 0xFF; A = (u8) Atmp; }
  if (carry)
    goto dt_max_fill;
  A = (A & 0xF8) >> 3;

  B = A;
  E = 16 - (A >> 1);

dt_compute_fill_bounds: /* $C1BC: compute left fill width and correction C from B */
  A = 32 - B;
  L = 32;
  RL(C);
  if (carry)
    goto dt_set_fill_c;

  L--;
  A--;

dt_set_fill_c:
  C = A;

dt_start_fill: /* $C1C8: store fill boundaries; compute starting back-buffer address */
  state->dt.fill_start_right = D;
  state->dt.fill_start_left = E;

  A = IY_height[0x35];
  B = A;
  H = (A & 15) + 0xF0;
  /* Conv: Z80 ADD A,A then ADD A,L can overflow — capture the carry. */
  { int Atmp = ((B & 0x70) << 1) + L; carry = Atmp > 0xFF; A = (u8) Atmp; }
  if (carry)
    A--;

  L     = A;
  Adash = 128 - B;
  // EX AF,AF' — banks Adash = 128-B to A'
  E = state->fast_counter & 0xE0;
  /* Conv: Z80 $C1E6 LD A,(fast_counter) overwrites A immediately after EX AF,AF',
   * so COUNTER_TO_PERSP_Y_ROW operates on E (fast_counter & $E0), not on 128-B. */
  A  = E - (E >> 2) - (E >> 4); /* map (0,32,64,...,224) to (0,22,44,...,154) */
  A += (IY_height - &state->height_table[0]); /* was IYl */
  DE = &persp_y_scale[A / PERSP_TABLE_COLS][A % PERSP_TABLE_COLS];
  B  = *IY_height - B;
  A  = *DE;
  E  = A;
  A  = (16 - (IY_height - &state->height_table[0])) + E; /* was IYl */
  // EXX - bank ($C208)
  Bdash = A; /* $C209 LD B,A runs in the shadow bank: A → B' */
  // EXX - unbank ($C20A); B retains pre-EXX value (*IY_height - B_step35)
  A -= B;
  D  = A;
  // EX AF,AF' — restores Adash = 128-B to A
  A  = Adash;
  A += D;
  if ((s8) A >= 0)
    goto dt_draw_body;

  E  = A;
  D -= A - 0x81;
  A  = E;

dt_draw_body:
  // EX AF,AF' — bank the running row sum
  Adash = A; /* A → A'; retrieved at $C26A */
  B     = D;

  DE_fill = state->dt.fill_pattern;
  /* Conv: Z80 LD SP,HL at $C21F — init HL_backbuf from the H:L pair computed above.
   * Was missing; caused use of uninitialised pointer on first SP_output = HL_backbuf. */
  HL_backbuf = ADDRTOBACKBUF((H << 8) | L);
  do
  {
    SP_output = HL_backbuf;
    /* Conv: read the live pointer low byte — the tracked L
     * variable misses prev_buf_row's row-boundary adjustments. */
    A = BACKBUFTOADDR(HL_backbuf) & 0xFF;
    if (state->dt.fill_start_right == 22)
    {
      /* Conv: $C221 JR with offset 22 lands at $C239, midway into the
       * *second* PUSH chain: 15 PUSHes from the original SP, skipping the
       * $C233 SUB C and second LD SP,HL. One combined 30-byte fill. */
      SP_output -= 15 * 2;
      memset(SP_output, (u8)DE_fill, 15 * 2);
    }
    else
    {
      /* Conv: Z80 JR jump table indexed 0-16 where entry N executes (16-N)
       * PUSHes backward from SP. C computes the count and uses memset. */
      n_a        = 16 - state->dt.fill_start_right;
      SP_output -= n_a * 2;
      memset(SP_output, (u8)DE_fill, (size_t)(n_a * 2));
      A -= C;
      /* Conv: $C235 LD SP,HL with updated (L - C). H comes from the current
       * HL_backbuf row (Z80 DEC H advances H each iteration via the loop
       * header), not the frozen initial H variable. */
      SP_output = ADDRTOBACKBUF((BACKBUFTOADDR(HL_backbuf) & 0xFF00) | A);
      /* Conv: Z80 second fill JR table indexed 0-16; entry 16 → 0 PUSHes. */
      n_b = (state->dt.fill_start_left <= 15) ? (16 - state->dt.fill_start_left) : 0;
      SP_output -= n_b * 2;
      memset(SP_output, (u8)DE_fill, (size_t)(n_b * 2));
    }
    A += C;
    /* In the normal flow A is back to the original L, so this
     * is a no-op; the combined-fill path skipped SUB C, so L becomes L + C. */
    HL_backbuf = ADDRTOBACKBUF((BACKBUFTOADDR(HL_backbuf) & 0xFF00) | A);
    /* Conv: prev_buf_row models $C24B DEC H plus row-boundary L adjustment. */
    HL_backbuf = ADDRTOBACKBUF(prev_buf_row(BACKBUFTOADDR(HL_backbuf)));
    /* Rotate the fill word for the next row.
     * Conv: the fill lives in D_fill/DE_fill here, not the boundary index D. */
    RLC(D_fill);
    DE_fill = D_fill * 0x0101;
  }
  while (--B > 0);

  // EXX - unbank ($C260): shadow B (16 - IYl + E) banked at $C208
  B = (Bdash >> 1) - (Bdash >> 3);
  // EX AF,AF' — restores the row sum banked at $C21A
  A = Adash;
  if ((s8) A < 0)
    goto dt_exit;

  A += B;
  if ((s8) A >= 0)
    goto dt_draw_transition;

  E  = A;
  A -= 0x81;
  A  = -A;
  A += B;
  B  = A;
  A  = E;

dt_draw_transition:
  // EX AF,AF' — bank the updated row sum
  Adash = A; /* A → A'; retrieved at $C2AC */
  A     = B;
  // EXX
  B = A;
  /* Conv: the live L is HL_backbuf's low byte; the tracked L
   * variable is stale (it missed prev_buf_row's row-boundary adjustments). */
  A  = BACKBUFTOADDR(HL_backbuf) & 0xFF;
  A &= 0x0F;
  if (A == 0)
  {
    /* Step the fill pointer back one byte on 16-row alignment.
     * Conv: applied to HL_backbuf's low byte only, as the low-byte step cannot carry into the high byte. */
    L          = (BACKBUFTOADDR(HL_backbuf) - 1) & 0xFF;
    HL_backbuf = ADDRTOBACKBUF((BACKBUFTOADDR(HL_backbuf) & 0xFF00) | L);
  }

  /* $C285: dt_transition_fill */
  C = 0x0F;
  do
  {
    SP_output = HL_backbuf;
    /* Conv: no jump table here — the Z80 executes 15 unconditional PUSHes
     * ($C288-$C296), a full-width 30-byte fill every row. */
    SP_output -= 15 * 2;
    memset(SP_output, (u8)DE_fill, 15 * 2);
    HL_backbuf = ADDRTOBACKBUF(prev_buf_row(BACKBUFTOADDR(HL_backbuf)));
    /* rotate the fill word for the next row */
    RLC(D_fill);
    DE_fill = D_fill * 0x0101;
  }
  while (--B > 0);

  // EX AF,AF' — restores the row sum banked at $C27B
  A = Adash;
  if ((s8) A < 0)
    goto dt_exit;

  B = ~A + 0x82;
  /* far-wall fill word (not the persp_y_scale pointer DE) */
  DE_fill = 0x0000;
  A       = state->dt.far_wall_mode;
  if (A == 0)
    goto dt_far_wall_loop;
  A--;
  if (A)
    goto dt_exit;
  DE_fill = 0xFFFF;
dt_far_wall_loop:
  do
  {
    SP_output = HL_backbuf;
    /* Conv: no jump table — 15 unconditional PUSHes ($C2C2-$C2D0), a
     * full-width 30-byte fill every row. */
    SP_output -= 15 * 2;
    memset(SP_output, (u8)DE_fill, 15 * 2);
    HL_backbuf = ADDRTOBACKBUF(prev_buf_row(BACKBUFTOADDR(HL_backbuf)));
  }
  while (--B > 0);

dt_exit:
  ; // Conv: SP restore removed ($C2E3 LD SP,$0000)
}

/**
 * Map a Z80 road-position page high byte to its xpos table
 *
 * Selects the state->xpos_road_* table that corresponds to the high byte
 * of a Z80 road-position pointer ($E8..$ED).
 *
 * \param[in] hi High byte of the Z80 road-position address.
 *
 * \return       Pointer to the start of the matching xpos table.
 */
static s16 *hi_to_xpostab(chqstate_t *state, int hi)
{
  switch (hi)
  {
  case 0xE8: return state->xpos.left;
  case 0xE9: return state->xpos.centre_left;
  case 0xEA: return state->xpos.centre;
  case 0xEB: return state->xpos.centre_right;
  case 0xEC: return state->xpos.right;
  case 0xED: return state->xpos.fork_right;
  default:   assert(0); return NULL;
  }
}

/**
 * Return a byte pointer into a road-position table given a Z80 address.
 *
 * Conv: helper combining hi_to_xpostab's table lookup with the low byte offset;
 *       not a Z80 routine, so there is no single originating address.
 *
 * \param[in] H High byte of the Z80 road-position address ($E8..$ED).
 * \param[in] L Low byte of the Z80 road-position address.
 * \return      Pointer into the matching xpos table.
 */
static u8 *addr_to_xpos(chqstate_t *state, int H, int L)
{
  return (u8 *)hi_to_xpostab(state, H) + L;
}

/**
 * $C2E7: Draw road lane change
 *
 * Fills road-edge position table entries for a lane-change section (road
 * narrowing or widening). Uses a Bresenham-style algorithm to interpolate
 * road-edge x-positions between two height-table entries and writes them to the
 * appropriate road table via an SP-based write pointer.
 *
 * Conv: the Z80 JPs from here into draw_road's fill dispatch (via
 *       dr_set_lane_callback with dr_four_lane_highway). Since the dr_*
 *       recursion was merged back into draw_road, this is now a setup-only
 *       helper that returns after writing the tables; the caller sets
 *       callback_sel = CB_FOUR_LANE and resumes the dispatch itself.
 *
 * \param[in]     B_fill_pattern       Road fill pattern for the current
 *                                     scanline. (was B)
 * \param[in]     C_horizon            Horizon scanline counter. (was C)
 * \param[in]     DE_backbuf           Back-buffer row address. (was DE)
 * \param[in]     H_left_hand_table_hi High byte of left x-position table
 *                                     ($E8..$EC). (was H)
 * \param[in]     L_row                Low byte (row index) within the
 *                                     x-position table page. (was L)
 * \param[in,out] IX_lanesptr          Pointer into road buffer lane data.
 *                                     (was IX)
 * \param[in,out] IY_heightptr         Pointer into height table. (was IY)
 */
static void draw_road_lanes_change(chqstate_t *state,
                                   int         B_fill_pattern,
                                   int         C_horizon,
                                   int         DE_backbuf,
                                   int         H_left_hand_table_hi,
                                   int         L_row,
                                   u8        **IX_lanesptr,
                                   const u8  **IY_heightptr)
{
  u8   A_dist;              /* byte offset of IY_height within height_table (was A) */
  u8   L_lane_flags;        /* IX_lanes[0] (was L) */
  u8   Adash_masked_lane_flags; /* lane_flags & 0x0C: bits 2-3 encode curve type (was A') */
  u8   A_curve_step;        /* 0x20 or 0x00: per-curve step magnitude (was A) */
  u8   C_ref_height;        /* reference height for boundary check (IY_height[1] or [2]) (was C) */
  u8   SM_C345_bend_offset; /* stored A_curve_step: bend component of animation offset (SM $C345) */
  u8   A_bresen_range;      /* Bresenham range (was A) */
  u8   C_bresen_range;      /* Bresenham range = IY_height[0] - ref_height (was C) */
  u8   B_HLzone_stride;     /* table pointer stride = A_curve_step * 2 (was B) */
  u8   L_left_hand_table_lo; /* low byte of x-position table address (was L) */
  u8  *HL_left_hand_table;  /* current pointer into x-position table (was HL) */
  u8  *SP_output;           /* output pointer into road position buffer (was SP) */
  u16  DE_roadpos;          /* current road x-position being written (was DE) */
  u8   A_anim_offset;       /* animation offset: (fast_counter >> 3) & 0x1C + bend_offset (was A) */
  u8   SM_C3BD_bend_offset; /* stored A_curve_step: bend offset for path 2 (SM $C3BD) */
  u16  HL_pos_delta;        /* delta between two road x-positions (was HL) */
  s8   A_pos_delta_lo;      /* low byte of HL_pos_delta, clamped to become A_step (was A) */
  s8   A_step;              /* clamped per-scanline displacement for Bresenham (was A) */
  s8   L_step;              /* copy of A_step used in Bresenham loop (was L) */
  u8   B_range;             /* Bresenham range (was B) */
  u8   A_range;             /* Bresenham range copy for direction comparison (was A) */
  s8   A_direction;         /* Bresenham direction (+1/-1) (was A) */
  u8   A_accum;             /* Bresenham accumulator (was A) */

  /* Conv: these mirror registers still live at the $C2E7 entry point, but the
   * merge into draw_road (see prologue) moved this function's actual
   * continuation into the caller, so the values themselves go unused here. */
  NOT_USED(B_fill_pattern);
  NOT_USED(C_horizon);
  NOT_USED(DE_backbuf);
  NOT_USED(L_row);

  // $C2E7
  A_dist = *IY_heightptr - &state->height_table[0];
  assert(A_dist < PERSP_TABLE_COLS);
  if (A_dist < 19)
  {
    /* $C2EE -- bank A_dist
     * EX AF,AF'
     */

    // $C2EF
    L_lane_flags            = (*IX_lanesptr)[0];
    Adash_masked_lane_flags = L_lane_flags & 0x0C;
    if (Adash_masked_lane_flags)
    {
      /* Road is changing width. Any of:
       * {4TO3L, 4TO3R, 3TO4L, 3TO4R, 3TO2L, 3TO2R, 2TO3L, 2TO3R,
       * TUNNEL_ENTRY, TUNNEL_EXIT, FORKED}
       */

      // $C2F8
      (*IY_heightptr)--;

      /* $C2FA-$C304: adjust H based on bits 5 and 7 of L_lane_flags. */
      if (L_lane_flags & (1 << 5)) { /* bit 5 SET */
        // {4TO3L, 3TO4L, 2TO3L, FORKED}
        if (L_lane_flags & (1 << 7))
        {
          /* bit 7 SET */
          // {4TO3L, 3TO4L, FORKED}
          H_left_hand_table_hi = 0xEC;
        }
        else
          // {2TO3L}
          H_left_hand_table_hi = 0xEB; // was DEC H
      }

      // $C305
      if (L_lane_flags & (1 << 4)) { /* bit 4 SET */
        // {4TO3L, 3TO4R, 2TO3R, TUNNEL_EXIT}

        /* $C30A -- unbank A_dist / bank Adash_curve_bits
         * EX AF,AF'
         */


        if (A_dist < 2)
        {
          /* $C310 -- bank A_dist / unbank Adash_curve_bits
           * EX AF,AF'
           */

          /* $C311: path 1a -- bit4=1, dist<2 */
          if (Adash_masked_lane_flags != 4)
          {
            // {4TO3L, 3TO4R, 2TO3R, TUNNEL_EXIT}
            A_curve_step = 0x20;
            C_ref_height = (*IY_heightptr)[1];
          }
          else
          {
            /* Empty: masked_lane_flags == 4 comes only from 3LTO2M ($06) and
             * TUNNEL_ENTRY ($45), and both have bit 4 clear, so no shipped lane
             * value reaches here. The same holds for the == 4 test on the
             * far-boundary path below, making that block unreachable too. Dead
             * by data rather than by structure, so both are kept. */
            A_curve_step = 0x00;
            C_ref_height = (*IY_heightptr)[2];
          }

          // $C31E: C = IY[0] - ref_height (height span)
          SM_C345_bend_offset = A_curve_step;
          A_bresen_range      = (*IY_heightptr)[0] - C_ref_height;
          if ((s8) A_bresen_range <= 0)
            goto drlc_continue;

          // $C32B: B = C*2
          C_bresen_range  = A_bresen_range;
          B_HLzone_stride = A_bresen_range * 2;
          L_left_hand_table_lo = ~((96 - (*IY_heightptr)[0]) << 1); // byte offset
          HL_left_hand_table = addr_to_xpos(state, H_left_hand_table_hi, L_left_hand_table_lo);

          // $C336
          SP_output = HL_left_hand_table;
          /* L is ~(even) = odd → hi byte of s16 pair; [0]=hi, [-1]=lo */
          DE_roadpos = (HL_left_hand_table[0] << 8) + HL_left_hand_table[-1];

          // $C33A
          L_left_hand_table_lo -= B_HLzone_stride;
          H_left_hand_table_hi--; // widen to left
          HL_left_hand_table = addr_to_xpos(state, H_left_hand_table_hi, L_left_hand_table_lo);

          // $C33D
          A_anim_offset = ((state->fast_counter >> 3) & 0x1C) + SM_C345_bend_offset;

          // $C347-$C350: DE = road_pos - anim  ($C34E: SBC HL,DE; $C350: EX DE,HL)
          DE_roadpos -= A_anim_offset;
        }
        else
        {
          /* $C357: bit4=1, dist>=2 (must be 4): far-boundary setup, no animation offset */

          /* $C357 -- unbank A_dist / bank Adash_curve_bits
           * EX AF,AF'
           */

          if (Adash_masked_lane_flags != 4 ||
              (*IY_heightptr)[0] <= (*IY_heightptr)[2])
            goto drlc_continue;

          // $C369: C = IY[0] - IY[2] (height span), B = C*2
          C_bresen_range  = (*IY_heightptr)[0] - (*IY_heightptr)[2];
          B_HLzone_stride = C_bresen_range * 2;
          L_left_hand_table_lo = ~((96 - (*IY_heightptr)[0]) << 1); // byte offset
          HL_left_hand_table = addr_to_xpos(state, H_left_hand_table_hi, L_left_hand_table_lo);
          SP_output = HL_left_hand_table;
          /* L is ~(even) = odd → hi byte; [0]=hi, [-1]=lo */
          DE_roadpos = (HL_left_hand_table[0] << 8) + HL_left_hand_table[-1];

          L_left_hand_table_lo -= B_HLzone_stride;
          H_left_hand_table_hi--;
          HL_left_hand_table = addr_to_xpos(state, H_left_hand_table_hi, L_left_hand_table_lo);
        }
      }
      else
      { /* bit 4 CLEAR */
        // {4TO3R, 3TO4L, 3TO2L, 3TO2R, 2TO3L, TUNNEL_ENTRY, FORKED}

        /* $C37E: bit4=0 entry: dispatch to far-boundary or fall through to near-boundary */
        // EX AF,AF' -- unbank 'dist' / bank Adash_curve_bits
        if (A_dist < 2)
        {
          /* $C37E -- bank 'dist' again / unbank Adash_curve_bits
           * EX AF,AF'
           */

          /* $C37F: path 2 -- bit4=0, dist<2 */
          if (Adash_masked_lane_flags != 4)
          {
            // {4TO3R, 3TO4L, 3TO2R, 2TO3L, FORKED}
            A_curve_step = 0x20;
            C_ref_height = (*IY_heightptr)[1];
          }
          else
          {
            // {3TO2L, TUNNEL_ENTRY}
            A_curve_step = 0x00;
            C_ref_height = (*IY_heightptr)[2];
          }

          // $C392: C = IY[0] - ref_height (height span)
          SM_C3BD_bend_offset = A_curve_step;
          A_bresen_range      = (*IY_heightptr)[0] - C_ref_height;
          if ((s8) A_bresen_range <= 0)
            goto drlc_continue;

          // $C39F: B = C*2
          C_bresen_range  = A_bresen_range;
          B_HLzone_stride = A_bresen_range * 2;
          L_left_hand_table_lo = ~((96 - (*IY_heightptr)[0]) << 1); // byte offset
          HL_left_hand_table = addr_to_xpos(state, H_left_hand_table_hi, L_left_hand_table_lo);

          // $C3AA
          SP_output = HL_left_hand_table;
          H_left_hand_table_hi--; // widen to left
          HL_left_hand_table = addr_to_xpos(state, H_left_hand_table_hi, L_left_hand_table_lo);
          /* L unchanged (odd) → still hi byte; [0]=hi, [-1]=lo */
          DE_roadpos = (HL_left_hand_table[0] << 8) + HL_left_hand_table[-1];

          // $C3AF
          L_left_hand_table_lo -= B_HLzone_stride;
          H_left_hand_table_hi++; // widen to right
          HL_left_hand_table = addr_to_xpos(state, H_left_hand_table_hi, L_left_hand_table_lo);

          // $C3B2
          A_anim_offset = ((state->fast_counter >> 3) & 0x1C) + SM_C3BD_bend_offset;

          /* $C3BF-$C3C2: DE = road_pos + anim  ($C3C2: ADD HL,DE; $C3C3: EX DE,HL)
           * Conv: path 2a adds anim (Z80: ADD HL,DE) whereas path 1a subtracts it
           * (Z80: SBC HL,DE) — mirror-image treatment of the two road edges.
           */
          DE_roadpos += A_anim_offset;
        }
        else
        {
          /* $C3CA: bit4=0, dist>=2 (must be 4): far-boundary setup, no animation offset */

          /* $C3CA -- unbank A_dist / bank Adash_curve_bits
           * EX AF,AF'
           */

          if (Adash_masked_lane_flags != 4 ||
              (*IY_heightptr)[0] <= (*IY_heightptr)[2])
            goto drlc_continue;

          // $C3DB: C = IY[0] - IY[2] (height span), B = C*2
          C_bresen_range  = (*IY_heightptr)[0] - (*IY_heightptr)[2];
          B_HLzone_stride = C_bresen_range * 2;
          L_left_hand_table_lo = ~((96 - (*IY_heightptr)[0]) << 1); // byte offset
          HL_left_hand_table = addr_to_xpos(state, H_left_hand_table_hi, L_left_hand_table_lo);
          SP_output = HL_left_hand_table;
          H_left_hand_table_hi--; // widen to left
          HL_left_hand_table = addr_to_xpos(state, H_left_hand_table_hi, L_left_hand_table_lo);
          /* L unchanged (odd) → still hi byte; [0]=hi, [-1]=lo */
          DE_roadpos = (HL_left_hand_table[0] << 8) + HL_left_hand_table[-1];

          L_left_hand_table_lo -= B_HLzone_stride;
          H_left_hand_table_hi++; // widen to right
          HL_left_hand_table = addr_to_xpos(state, H_left_hand_table_hi, L_left_hand_table_lo);
        }
      }

      /* All four paths above read their pair of x positions from two *adjacent*
       * table pages, H and H-1; only the order differs. The two bit-4-set paths
       * take DE from page H then leave HL on H-1; the two bit-4-clear paths take
       * DE from H-1 then step HL back up to H. So the subtraction below is
       * always the span between the same two lane boundaries, and the path
       * decides its sign. */

      /* $C3EE-$C405: read second table value, compute clamped displacement */
      HL_pos_delta = ((HL_left_hand_table[0] << 8) + HL_left_hand_table[-1]) - DE_roadpos;
      A_pos_delta_lo = HL_pos_delta & 0xFF;
      if ((s16) HL_pos_delta >= 0)
        A_step = (A_pos_delta_lo < 0) ? 127 : A_pos_delta_lo;
      else
        A_step = (A_pos_delta_lo >= 0) ? -127 : A_pos_delta_lo;

      /* $C407-$C412: set up SP output pointer */
      SP_output++;
      if ((*IX_lanesptr)[0] & (1 << 5))
        // {4TO3L, 3TO4L, 2TO3L, FORKED}
        SP_output -= 256; /* step back by 256 bytes ($C408) */

      /* $C413-$C420: derive step and direction */
      L_step  = A_step;
      B_range = C_bresen_range;
      A_range = C_bresen_range;
      if (L_step < 0)
      {
        L_step      = -L_step;
        A_direction = -1;
        if (B_range < L_step) /* Conv: removed A shuffle */
          goto drlc_steep_step;
      }
      else
      {
        A_direction = +1;
        if (A_range < L_step)
          goto drlc_steep_step;
      }

      /* $C42B-$C437: normal Bresenham -- step <= range */
      A_accum = B_range >> 1;
      do
      {
        A_accum += L_step;
        if (A_accum >= C_bresen_range)
        {
          A_accum -= C_bresen_range;
          DE_roadpos += A_direction; /* Conv: self modified code replaced with direction */
        }
        SP_output    -= 2;
        SP_output[0]  = DE_roadpos & 0xFF;
        SP_output[1]  = DE_roadpos >> 8;
      }
      while (--B_range > 0);

drlc_continue:
      (*IY_heightptr)++;
    }
  }

  /* $C43B: the Z80 JPs into draw_road's dispatch via dr_set_lane_callback
   * (dr_four_lane_highway).  Conv: draw_road_lanes_change is now a setup-only
   * helper that returns here; the merged draw_road sets callback_sel to
   * CB_FOUR_LANE and resumes the dispatch itself.
   */
  return;

drlc_steep_step:
  /* $C441-$C450: alternate Bresenham -- step > range */
  A_accum = 0;
  do
  {
    for (;;)
    {
      DE_roadpos += A_direction;
      A_accum += C_bresen_range;
      if (A_accum < C_bresen_range || A_accum >= L_step) /* overflow or >= step */
        break;
    }
    A_accum      -= L_step;
    SP_output    -= 2;
    SP_output[0]  = DE_roadpos & 0xFF;
    SP_output[1]  = DE_roadpos >> 8;
  }
  while (--B_range > 0);
  goto drlc_continue;
}

/**
 * $C452: Draw road
 *
 * Main road-drawing entry point. Initialises per-frame road state: clears
 * on_dirt_track, dt.tunnel_visible and dr.in_tunnel; sets dr.edge_thickness to
 * 3. Computes the initial horizon counter (96 − height_table[1]). Determines
 * the stripe phase from the lane-data buffer offset (bit 0 = XOR base, bit 1 =
 * initial stripe state), sets the stripe parameters, then falls through to
 * dr_read_lanes to begin the row-by-row road render.
 */
static void draw_road(chqstate_t *state)
{
  /* ---- Merged draw_road: one register file for the whole $C452-$C79A routine.
   * The dr_* helpers were split out during the C conversion, which turned the
   * Z80 JP-based loops into recursion.  Here they are merged back: the former
   * parameters become the "spine" (threaded across the labelled sections by
   * direct mutation) and each helper's locals are hoisted below.  The two
   * self-modified JP/CALL operands become the enum selectors below. ---- */

  enum
  {
    CB_FOUR_LANE,
    CB_DISPATCH
  }; /* was self-modified CALL $C4B2 target */
  enum
  {
    FILL_UNFILLED,
    FILL_FILLED
  }; /* was self-modified JP NZ $C6AD target */

  /* spine: threaded across sections (were the dr_* parameters) */
  int        B_fill_pattern;      /* road fill pattern (was B) */
  int        C_counter;           /* horizon scanline counter (was C) */
  int        DE_backbuf;          /* back-buffer row address (was DE) */
  int        L_row;               /* row index within x-position page (was L) */
  u8        *IX_lanesptr;         /* road_buffer lane pointer (was IX) */
  const u8  *IY_heightptr;        /* height_table pointer (was IY) */
  int        Adash_fill_pattern;  /* road fill pattern banked in A' (was A') */
  u8        *SP_output;           /* back-buffer write pointer (was SP) */
  int        jump_index;          /* fill-switch entry index (was IX offset) */
  int        B_neg_lane_count;    /* negative lane count (was B) */
  int        Cdash_zerofill;      /* dead in the original: $C63E DEC C' result is never read back (was C') */
  u16        DEdash_backbuf;      /* banked back-buffer copy (was DE') */
  int        Hdash_fill;          /* fill word (was HL'/H') */
  int        callback_sel;        /* CB_FOUR_LANE | CB_DISPATCH (was dr_callback) */
  int        fill_sel;            /* FILL_FILLED | FILL_UNFILLED (was dr_fill_fn) */

  /* entry setup ($C452) */
  int        B_lanesdataoffset;    /* byte offset of IX_lanesptr in road_buffer (was B) */
  int        carry_stripe;         /* bit 1 of B_lanesdataoffset (carry) */
  int        H_table_offset;       /* stripe table offset $D0/$00 (was H) */
  int        L_stripe_height;      /* dr.edge_graphic_offset value 16/48 (was L) */
  int        A_xor_base;           /* dr.stripe_xor_base, always $D0 (was A) */

  /* read lanes ($C4AD) */
  int        carry;               /* carry from SLA / stripe XOR (carry) */
  int        A_left_offset;       /* left-offset field of the lane byte (was A) */
  u8         Ldash_lanes;         /* full lane byte banked in L' (was L') */
  int        A_left_hand_table_hi;/* high byte of left x-position table (was A) */
  int        H_left_hand_table_hi;/* copy for draw_road_lanes_change (was H) */
  int        Cdash_neg_lane_count;/* negative lane count -2/-3 (was C') */
  int        Hdash_in_tunnel;     /* 1 when inside a tunnel section (was H') */
  int        A_tunnel_visible;    /* tunnel visibility 1/2 (was A) */
  int        Cdash_fill_pattern;  /* tunnel fill override 0xFF/0x00 (was C') */

  /* dispatch ($C551) */
  int        A_fill_pattern;       /* copy of fill pattern; tested/derived (was A) */

  /* advance backbuffer ($C55F/$C5A1) */
  int        A_backbuf_hi;        /* high byte of DE_backbuf before decrement (was A) */

  /* write unfilled scanline ($C565) */
  u8         Ldash;               /* rightmost byte column low addr (was L') */
  u8         Hdash;               /* high byte of DEdash_backbuf (was H') */

  /* fill: right verge and tarmac ($C5A7) */
  int        A_row;                /* current row index (was A) */
  int        Ldash_row;           /* banked row index (was L') */
  int        Bdash_holds_16;      /* constant 16 (was B') */
  int        Cdash_mask;          /* XOR/extract mask (was C') */
  u8        *HLdash_ptr;          /* x-position table pointer (was HL') */
  int        A_leftval;            /* left x-position value (was A) */
  u8         A_left_stripe_width;  /* left stripe width (was A) */
  int        Edash_left_stripe_width;/* banked left stripe width (was E') */
  int        A_rightval;           /* right x-position value (was A) */
  u8         A_right_stripe_width; /* right stripe width (was A) */
  u8         Ldash_backbuf;       /* rightmost column low addr (was L') */
  int        Hdash_backbuf;       /* high byte of DEdash_backbuf (was H') */
  u16        BCdash_zerofill;     /* zero fill word (was BC') */
  int        n;                   /* memset byte count (Conv) */

  /* left verge, edges and lane markers ($C62E) */
  u8         Bdash;               /* base column offset (was B') */
  u8         Hdash_markingsptr_hi;/* edge_markings page $E4 (was H') */
  u8         H;                   /* high byte of x-position table addr (was H) */
  u8        *HL;                  /* x-position table pointer (was HL) */
  u8         A_xpos;              /* x-position byte / scratch (was A) */
  u8         A_xpos_left;         /* left x-position for left-edge (was A) */
  u8         Hdash_markingsptr_lo;/* low byte of edge_markings addr (was H') */
  const u8  *HLdash_markingsptr;  /* pointer into edge_markings[] (was HL') */
  u8         Edash;               /* column byte offset in row (was E') */
  u8        *DEdash_backbufptr;   /* back-buffer write pointer (was DE') */
  u8         A_initial_stripe_state;/* stripe XOR cycle select (was A) */
  u8         A_edge_graphic_offset;/* edge marking variant (was A) */
  u8         A_stripe_table_offset;/* stripe sub-table (was A) */
  u8         A_edge_thickness;     /* edge marking width scale (was A) */
  u8         A_new_xor_base;       /* updated stripe xor base (was A) */
  u8         C_xor_base;           /* xor base copy (was C) */
  u8         A_prev_height;        /* previous height entry (was A) */
  u8         A_height_diff;        /* height delta (was A) */
  u8         C_lane_byte;          /* lane byte at height-check (was C) */
  u8         B;                   /* dead in the original: LD B,$FF/INC B/DEC B at $C724-$C739 are never stored back (was B) */
  u8         C_in_tunnel;          /* tunnel state (was C) */
  u8         A_in_tunnel;          /* in-tunnel flag (was A) */
  u8         C_height_diff;        /* saved height delta (was C) */
  s8         A_new_diff;           /* new height delta, signed (was A) */

  state->on_dirt_track = 0;

  state->dt.tunnel_visible = 0;
  state->dr.in_tunnel      = 0;

  /* This affects the thickness of the road edges and lane markings with
   * increasing distance. A larger value means lines remain thick into
   * distance. */
  state->dr.edge_thickness = 3;

  IY_heightptr = &state->height_table[1];
  C_counter    = 96 - *IY_heightptr;

  /* Set initial road stripe state */
  IX_lanesptr                    = ROADBUF_FWD2PTR(ROADBUF_LANES_OFFSET);
  B_lanesdataoffset              = IX_lanesptr - &state->roadbuf_start[0];
  state->dr.initial_stripe_state = B_lanesdataoffset & 1;
  carry_stripe                   = (B_lanesdataoffset >> 1) & 1; // test bit 1

  H_table_offset  = 0xD0;
  L_stripe_height = 16;
  A_xor_base      = 0xD0;
  B_fill_pattern  = _X_X_X_X; // chequerboard fill pattern
  if (!carry_stripe)
  {
    H_table_offset  = 0x00;
    L_stripe_height = 48;
    B_fill_pattern  = ________; // empty fill pattern
  }

  state->dr.stripe_xor_base = A_xor_base; // always $D0
  state->dr.stripe_table_offset = H_table_offset; // $D0 or $00
  state->dr.edge_graphic_offset = L_stripe_height; // 16 or 48
  state->dr.right_edge_offset = L_stripe_height + 1; // 17 or 49
  callback_sel = CB_FOUR_LANE;
  L_row = 0xFF; // row -1
  DE_backbuf = 0x0100; /* a wrapped-around ROM address since we draw by PUSHing! */
  state->dr.fill_pattern = B_fill_pattern;

  /* was FALLTHROUGH into dr_read_lanes ($C4AD) */

  /**
 * $C4AD: draw_road — read lanes
 *
 * Reads the current road-buffer lane byte, extracts the left-offset field, and
 * dispatches to the appropriate road-section handler. If the left offset is
 * zero the road is a standard un-modified section and callback_sel selects the
 * handler directly. Otherwise bit 6 of the lane byte (after SLA) selects: clear =
 * normal 2/3/4-lane or lane-change section dispatching to
 * draw_road_lanes_change; set with bit 7 clear = tunnel section dispatching to
 * dr_dispatch; set with bit 7 set = dirt track or forked road.
 *
 * \param[in] B_fill_pattern Road fill pattern for this scanline. (was B)
 * \param[in] C_counter      Horizon scanline counter. (was C)
 * \param[in] DE_backbuf     Back-buffer row address. (was DE)
 * \param[in] L_row          Row index within the x-position table page. (was L)
 * \param[in] IX_lanesptr    Pointer into road_buffer at the current lane byte.
 *                           (was IX)
 * \param[in] IY_heightptr   Pointer into height_table at the current row.
 *                           (was IY)
 */
  for (;;) { /* outer loop: one iteration per road segment ($C4AD..$C797) */
    A_left_offset = *IX_lanesptr & MAP_LANES_LEFT_OFFSET_MASK;
    if (A_left_offset == 0)
    {
      // Conv: was self-modified CALL ($C4B2); callback_sel selects the target.
      if (callback_sel == CB_DISPATCH)
        goto dr_dispatch;
      goto dr_four_lane_highway;
    }

    // EXX - BANK

    Ldash_lanes = *IX_lanesptr; // reload lanes byte
    // convert left hand pos (1+) to table hi byte ($E8+)
    A_left_hand_table_hi         = A_left_offset + 0xE7;
    state->dr.left_markings_page = A_left_hand_table_hi;
    state->dr.left_fill_page     = A_left_hand_table_hi;
    H_left_hand_table_hi         = A_left_hand_table_hi;
    SLA(Ldash_lanes);
    if ((Ldash_lanes & (1 << 7)) == 0)
    {
      /* If bit 6 was clear then it's a normal road (not tunnel, dirt track or forked road). */
      if (carry)
      {
        /* If bit 7 was set then it's a 3-lane, 3-to-4 lane or 4-to-3 lane section. */
        A_left_hand_table_hi += 3; // $E8..$EA becomes $EB..$ED
        Cdash_neg_lane_count  = -3;
      }
      else
      {
        /* If bit 7 was clear then it's a 2-lane, 2-to-3 lane or 3-to-2 lane section. */
        A_left_hand_table_hi += 2; // $E8..$EA becomes $EA..$EC
        Cdash_neg_lane_count  = -2;
      }
      state->dr.right_fill_page = state->dr.right_markings_page = A_left_hand_table_hi;
      state->dr.neg_lane_count = Cdash_neg_lane_count; // Conv: A removed
      /* Conv: draw_road_lanes_change is the separate $C2E7 routine; it does its
       * setup then (was JP into draw_road) returns here, and we enter the
       * dispatch as it did via dr_set_lane_callback(dr_four_lane_highway). */
      draw_road_lanes_change(state,
                             B_fill_pattern,
                             C_counter,
                             DE_backbuf,
                             H_left_hand_table_hi,
                             L_row,
                             &IX_lanesptr,
                             &IY_heightptr);
      callback_sel = CB_FOUR_LANE;
      goto dr_dispatch;
    }
    else
    {
      /* If bit 6 was clear then it's a special road (tunnel, dirt track or forked road). */
      if (carry == 0)
      {
        /* If bit 7 was clear then it's a tunnel section. */
        Cdash_fill_pattern = 0xFF;
        Hdash_in_tunnel    = 1;
        if ((Ldash_lanes & (3 << 3)) != 0)
        {
          /* If bits 2 or 3 are set then it's a tunnel transition section. */
          state->dt.tunnel_distance = IY_heightptr - &state->height_table[0];
          A_tunnel_visible          = 1;
          Cdash_fill_pattern        = 0x00; // was INC C
          if ((Ldash_lanes & (1 << 5)) != 0)
          {
            /* If bit 4 is set then it's a tunnel exit. */
            Cdash_fill_pattern = 0xFF; // was DEC C
            A_tunnel_visible = 2; // was INC A
            Hdash_in_tunnel = 0; // was DEC H
          }
          state->dt.tunnel_visible = A_tunnel_visible;
        }

        state->dr.in_tunnel       = Hdash_in_tunnel;
        state->dr.right_fill_page = state->dr.right_markings_page = 0xEB;
        state->dr.neg_lane_count                                  = -1;
        // Conv: Reg B shuffle removed

        // EXX - UNBANK

        B_fill_pattern = Cdash_fill_pattern; /* tunnel fill override */
        goto dr_dispatch;
      }
      else
      {
        /* If bit 7 was set then it's a dirt track or forked road. */

        // Note: We're still banked here!

        if (Ldash_lanes & (1 << 6))
        {
          /* If bit 5 was set then it's a forked road. */
          draw_forked_road(state, B_fill_pattern, C_counter, DE_backbuf, L_row,
                           IX_lanesptr, IY_heightptr); /* terminal */
          return;
        }
        else
        {
          /* If bit 5 was clear then it's a dirt track section. */
          state->on_dirt_track = ((Ldash_lanes & 0x18) == 0) ? 1 : 0; /* bits 2 or 3 clear => dirt track */
          state->dr.neg_lane_count = -1;
          callback_sel = CB_FOUR_LANE; /* dr_set_lane_callback(dr_four_lane_highway) */
          goto dr_dispatch;
        }
      }
    }

  /**
   * $C534: draw_road — four lane highway
   *
   * Sets the left/right x-position table high bytes to the widest possible road
   * extent ($E8/$EC) and the negative lane count to −4, then falls through to
   * dr_set_lane_callback to store dr_dispatch as the lane callback and begin the
   * fill dispatch.
   *
   * \param[in]     B_fill_pattern Road fill pattern for this scanline. (was B)
   * \param[in]     C_counter      Horizon scanline counter. (was C)
   * \param[in]     DE_backbuf     Back-buffer row address. (was DE)
   * \param[in]     L_row          Row index within the x-position table page.
   *                               (was L)
   * \param[in,out] IX_lanesptr    Pointer into road_buffer lane data. (was IX)
   * \param[in,out] IY_heightptr   Pointer into height_table. (was IY)
   */
dr_four_lane_highway:
    // EXX - BANK (we enter unbanked)

    // Set left/right hand road position to leftmost/rightmost
    state->dr.left_markings_page  = 0xE8;
    state->dr.left_fill_page      = 0xE8;
    state->dr.right_markings_page = 0xEC;
    state->dr.right_fill_page     = 0xEC;
    state->dr.neg_lane_count      = -4;

    callback_sel = CB_DISPATCH;
    /* $C54D dr_set_lane_callback stored the callback then fell through to
     * dr_dispatch.  That store is now the callback_sel assignment done by every
     * caller, so the step folds away and we fall straight into dr_dispatch. */

  /**
   * $C551: draw_road — dispatch to filled or unfilled path
   *
   * Reads [B_fill_pattern]; non-zero dispatches to dr_dispatch_filled (the
   * filled/chequerboard road path), zero sets fill_sel to FILL_UNFILLED and
   * falls through to dr_advance_unfilled (the empty/sky path).
   *
   * \param[in]     B_fill_pattern Non-zero selects the filled road scanline
   *                               path. (was B)
   * \param[in]     C_counter      Horizon scanline counter. (was C)
   * \param[in]     DE_backbuf     Back-buffer row address. (was DE)
   * \param[in]     L_row          Row index within the x-position table page.
   *                               (was L)
   * \param[in,out] IX_lanesptr    Pointer into road_buffer lane data. (was IX)
   * \param[in,out] IY_heightptr   Pointer into height_table. (was IY)
   */
dr_dispatch:
    // ENTERED UNBANKED
    A_fill_pattern = B_fill_pattern;
    if (A_fill_pattern)
      goto dr_dispatch_filled;

    fill_sel = FILL_UNFILLED; // Conv: was self-modified JP NZ target ($C6AD)
    Adash_fill_pattern = A_fill_pattern; // EX AF,AF': A banked into A'
    /* was FALLTHROUGH into dr_advance_unfilled */

  /**
   * $C55F: draw_road — advance backbuffer and rollover check (unfilled path)
   *
   * Decrements the high byte of [DE_backbuf]. When the low nibble of the old high
   * byte is zero (Spectrum screen row boundary), falls through to
   * dr_rollover_unfilled to apply the row-group advance; otherwise falls through
   * to dr_write_scanline_unfilled to write the current row.
   *
   * \param[in]     C_counter          Horizon scanline counter. (was C)
   * \param[in]     DE_backbuf         Back-buffer row address. (was DE)
   * \param[in]     L_row              Row index within the x-position table
   *                                   page. (was L)
   * \param[in]     Adash_fill_pattern Fill pattern banked in A'. (was A')
   * \param[in,out] IX_lanesptr        Pointer into road_buffer lane data.
   *                                   (was IX)
   * \param[in,out] IY_heightptr       Pointer into height_table. (was IY)
   */
dr_advance_unfilled:
    // ENTERED UNBANKED (but AF is banked)
    A_backbuf_hi = DE_backbuf >> 8;
    HI_DEC(DE_backbuf);
    if ((A_backbuf_hi & 0x0F) == 0)
      goto dr_rollover_unfilled;

    /* was FALLTHROUGH into dr_write_scanline_unfilled */

  /**
   * $C565: draw_road — write unfilled (zero) road scanline
   *
   * Clamps [DE_backbuf] to the last valid back-buffer row when it is out of range
   * (the Z80 would silently write to unintended low memory). Stores [DE_backbuf]
   * in dr.unfilled_backbuf, then computes the rightmost byte address of the row and
   * calls dr_fill_left_stripe with a zero fill value and zero jump index (15 zero
   * bytes written per scanline).
   *
   * \param[in]     C_counter          Horizon scanline counter. (was C)
   * \param[in]     DE_backbuf         Back-buffer row address. (was DE)
   * \param[in]     L_row              Row index within the x-position table
   *                                   page. (was L)
   * \param[in]     Adash_fill_pattern Fill pattern banked in A'. (was A')
   * \param[in,out] IX_lanesptr        Pointer into road_buffer lane data.
   *                                   (was IX)
   * \param[in,out] IY_heightptr       Pointer into height_table. (was IY)
   */
dr_write_scanline_unfilled:
    // ENTERED UNBANKED (but AF is banked)

    /* Z80: writes below the backbuffer landing anywhere in $0000-$EFFF don't
     * crash the original -- a no-op in ROM ($0000-$3FFF), a harmless stray
     * write elsewhere in RAM otherwise.
     * C port: redirect any out-of-range DE_backbuf to the last backbuffer row
     * ($FFE0) so all pointer arithmetic (here and in downstream callers,
     * including dr_fill_left_stripe's secondary dr_read_lanes) stays valid. */
    if (DE_backbuf < BACKBUFFER_START_ADDRESS ||
        DE_backbuf > BACKBUFFER_END_ADDRESS)
      DE_backbuf = 0xFFE0;
    state->dr.unfilled_backbuf = (u16)DE_backbuf;
    B_neg_lane_count    = -1;

    // EXX - BANK

    DEdash_backbuf = state->dr.unfilled_backbuf;
    Ldash = (DEdash_backbuf & 0xFF) + 31; // screen address of row's rightmost byte
    Hdash = DEdash_backbuf >> 8;
    SP_output = ADDRTOBACKBUF((Hdash << 8) | Ldash);

    Hdash_fill     = 0; // fill value (zeros for unfilled verge)
    Cdash_zerofill = 0;
    jump_index     = 0; /* 0 causes 15 PUSH HLs */
    goto dr_fill_left_stripe;

  /**
   * $C57C: draw_road — backbuffer row advance with rollover (filled path)
   *
   * Subtracts 32 from the low byte of [DE_backbuf]. When no borrow occurs the
   * Spectrum row group has not rolled over, so adds 16 to the high byte to
   * advance by one row group. Falls through to dr_fill.
   *
   * \param[in]     C_counter          Horizon scanline counter. (was C)
   * \param[in]     DE_backbuf         Back-buffer row address before rollover
   *                                   adjust. (was DE)
   * \param[in]     L_row              Row index within the x-position table
   *                                   page. (was L)
   * \param[in]     Adash_fill_pattern Fill pattern banked in A'. (was A')
   * \param[in,out] IX_lanesptr        Pointer into road_buffer lane data.
   *                                   (was IX)
   * \param[in,out] IY_heightptr       Pointer into height_table. (was IY)
   */
dr_rollover_filled:
    LO_ADD(DE_backbuf, -32);
    if ((DE_backbuf & 0xFF) < 224) // if no carry: D += 16
      HI_ADD(DE_backbuf, 16);
    goto dr_fill;

  /**
   * $C58A: draw_road — backbuffer row advance with rollover (unfilled path)
   *
   * Identical row-group advance logic to dr_rollover_filled but falls through to
   * dr_write_scanline_unfilled instead of dr_fill.
   *
   * \param[in]     C_counter          Horizon scanline counter. (was C)
   * \param[in]     DE_backbuf         Back-buffer row address before rollover
   *                                   adjust. (was DE)
   * \param[in]     L_row              Row index within the x-position table
   *                                   page. (was L)
   * \param[in]     Adash_fill_pattern Fill pattern banked in A'. (was A')
   * \param[in,out] IX_lanesptr        Pointer into road_buffer lane data.
   *                                   (was IX)
   * \param[in,out] IY_heightptr       Pointer into height_table. (was IY)
   */
dr_rollover_unfilled:
    LO_ADD(DE_backbuf, -32);
    if ((DE_backbuf & 0xFF) < 224) // if no carry: D += 16
      HI_ADD(DE_backbuf, 16);
    goto dr_write_scanline_unfilled;

  /**
   * $C598: draw_road — enter filled path
   *
   * Sets fill_sel = FILL_FILLED (the selector that the inner scanline loop uses
   * to pick between the filled and unfilled draw paths), then falls through to
   * dr_advance_filled with [A_fill_pattern] banked in A'.
   *
   * \param[in]     A_fill_pattern Non-zero fill pattern for the road surface.
   *                               (was A)
   * \param[in]     C_counter      Horizon scanline counter. (was C)
   * \param[in]     DE_backbuf     Back-buffer row address. (was DE)
   * \param[in]     L_row          Row index within the x-position table page.
   *                               (was L)
   * \param[in,out] IX_lanesptr    Pointer into road_buffer lane data. (was IX)
   * \param[in,out] IY_heightptr   Pointer into height_table. (was IY)
   */
dr_dispatch_filled:
    // ENTERED UNBANKED
    fill_sel = FILL_FILLED; // Conv: was self-modified JP NZ target ($C6AD)
    Adash_fill_pattern = A_fill_pattern; // EX AF,AF': A banked into A'
    /* was FALLTHROUGH into dr_advance_filled */

  /**
   * $C5A1: draw_road — advance backbuffer and rollover check (filled path)
   *
   * Filled-path equivalent of dr_advance_unfilled. Decrements the high byte of
   * [DE_backbuf]; when the low nibble of the old high byte is zero calls
   * dr_rollover_filled, otherwise falls through to dr_fill.
   *
   * \param[in]     C_counter    Horizon scanline counter. (was C)
   * \param[in]     DE_backbuf   Back-buffer row address. (was DE)
   * \param[in]     L_row        Row index within the x-position table page.
   *                             (was L)
   * \param[in]     Adash_fill   Fill pattern banked in A'. (was A')
   * \param[in,out] IX_lanesptr  Pointer into road_buffer lane data. (was IX)
   * \param[in,out] IY_heightptr Pointer into height_table. (was IY)
   */
dr_advance_filled:
    // ENTERED UNBANKED (but AF is banked)
    A_backbuf_hi = DE_backbuf >> 8;
    HI_DEC(DE_backbuf);
    if ((A_backbuf_hi & 0x0F) == 0)
      goto dr_rollover_filled;

    /* was FALLTHROUGH into dr_fill */

  /**
   * $C5A7: draw_road — setup and draw right verge and centre spans
   *
   * Core road scanline fill function. Reads the current row from the x-position
   * tables (via [L_row]), looks up the right-verge and left-stripe widths, builds
   * the fill word from [Adash_fill_pattern] and a counter-derived XOR, computes
   * the back-buffer write pointer (SP_output) from [DE_backbuf], then calls
   * dr_fill_left_stripe with the assembled parameters to write the right-verge,
   * lane-marking and left-verge bytes to the back buffer.
   *
   * \param[in]     C_counter          Horizon scanline counter. (was C)
   * \param[in]     DE_backbuf         Back-buffer row address. (was DE)
   * \param[in]     L_row              Row index within the x-position table
   *                                   page. (was L)
   * \param[in]     Adash_fill_pattern Road fill pattern banked in A'. (was A')
   * \param[in,out] IX_lanesptr        Pointer into road_buffer lane data.
   *                                   (was IX)
   * \param[in,out] IY_heightptr       Pointer into height_table. (was IY)
   */
dr_fill:
    // ENTERED UNBANKED (but AF is banked)
    carry = 0;

    /* Z80: writes below the backbuffer landing anywhere in $0000-$EFFF don't
     * crash the original -- a no-op in ROM ($0000-$3FFF), a harmless stray
     * write elsewhere in RAM otherwise.
     * C port: redirect any out-of-range DE_backbuf to the last backbuffer row
     * ($FFE0) so all pointer arithmetic (here and in downstream callers,
     * including dr_fill_left_stripe's secondary dr_read_lanes) stays valid. */
    if (DE_backbuf < BACKBUFFER_START_ADDRESS ||
        DE_backbuf > BACKBUFFER_END_ADDRESS)
      DE_backbuf = 0xFFE0;

    state->dr.filled_backbuf = DE_backbuf;
    A_row = L_row; // byte offset within road table page (0xFF = bottom scanline)
    B_neg_lane_count = state->dr.neg_lane_count;
    assert(B_neg_lane_count >= -4 && B_neg_lane_count <= -1);
    assert(state->dr.left_fill_page  >= 0xE8 && state->dr.left_fill_page  <= 0xED);
    assert(state->dr.right_fill_page >= 0xE8 && state->dr.right_fill_page <= 0xED);

    // EXX - BANK

    Ldash_row      = A_row;
    Bdash_holds_16 = 16;
    Cdash_mask     = 0xF8;

    HLdash_ptr = (u8 *)hi_to_xpostab(state, state->dr.left_fill_page) + Ldash_row;
    A_leftval = *HLdash_ptr;
    if (A_leftval)
    {
      A_left_stripe_width = ((s8)A_leftval < 0) ? 0 : 15;
    }
    else
    {
      A_left_stripe_width = (HLdash_ptr[-1] & Cdash_mask) >> 3;
      RR(A_left_stripe_width);
      A_left_stripe_width += carry;
      if (A_left_stripe_width >= Bdash_holds_16)
        A_left_stripe_width--;
    }
    assert(A_left_stripe_width <= 15);

    // $C5D3
    Edash_left_stripe_width = A_left_stripe_width;
    A_left_stripe_width = ~Edash_left_stripe_width + Bdash_holds_16; // (15 - x)
    assert(A_left_stripe_width <= 15);
    state->dr.left_stripe_width = A_left_stripe_width;

    HLdash_ptr = (u8 *)hi_to_xpostab(state, state->dr.right_fill_page) + Ldash_row;
    A_rightval = *HLdash_ptr;
    if (A_rightval)
    {
      A_right_stripe_width = ((s8)A_rightval < 0) ? 0 : 15;
    }
    else
    {
      A_right_stripe_width = (HLdash_ptr[-1] & Cdash_mask) >> 3;
      A_right_stripe_width >>= 1; /* was RR with carry forced to 0 above; carry-out unused */
    }
    assert(A_right_stripe_width <= 15);

    // $C5F0
    state->dr.right_stripe_width = A_right_stripe_width;

    // $C5F3 — road_width = (15 - raw_right) + raw_left; valid range 0..30
    state->dr.road_width = ~A_right_stripe_width + Bdash_holds_16 + Edash_left_stripe_width; // another (15 - x + ...)
    assert(state->dr.right_stripe_width <= 15);
    assert(state->dr.left_stripe_width  <= 15);
    DEdash_backbuf = state->dr.filled_backbuf;
    Ldash_backbuf  = (DEdash_backbuf & 0xFF) + 31;
    Hdash_backbuf  = DEdash_backbuf >> 8;
    SP_output      = ADDRTOBACKBUF((Hdash_backbuf << 8) | Ldash_backbuf);

    // EX AF,AF' - unbank Afill
    RLC(Adash_fill_pattern); // Rotate fill pattern so we checkerboard
    Hdash_fill = Adash_fill_pattern + (Adash_fill_pattern << 8); // Widen stripe fill byte to whole word
    // EX AF,AF' - bank Afill

    BCdash_zerofill = 0x0000; // Set road fill to zero

    /* Fill right hand road stripes - starting from right hand side. */
    // Conv: uses memset
    n = (15 - state->dr.right_stripe_width) * 2;
    assert(n >= 0 && n <= 30);
    assert(VALID_BACKBUF_PTR(SP_output));
    if (n > 0)
      memset(SP_output -= n, Hdash_fill, n);

    /* Fill blank road surface - continuing from the right hand side. */
    // Conv: road_width > 15 is valid during transitions; Z80 jump table overshoots → zero fill.
    n = (15 - state->dr.road_width) * 2;
    assert(VALID_BACKBUF_PTR(SP_output));
    if (n > 0)
      memset(SP_output -= n, BCdash_zerofill, n);

    jump_index     = state->dr.left_stripe_width; /* 0..15 fill-switch entry */
    Cdash_zerofill = BCdash_zerofill & 0xFF;
    /* was FALLTHROUGH into dr_fill_left_stripe */

  /**
   * $C62E: draw_road — left verge fill, road edges and lane markers
   *
   * Innermost road-scanline renderer. Writes the right-verge fill bytes to the
   * back buffer via a fall-through PUSH switch ([jump_index] selects how many
   * bytes). Then reads the left-verge x-position, writes the left-edge marking
   * (AND-OR masked), iterates over interior lane markings (up to
   * |[B_neg_lane_count]| lanes), writes the right-edge marking, and loops back via
   * dr_read_lanes to process the next scanline. After the loop, handles the
   * backdrop/sky fill based on the horizon counter. Recursion models the Z80's JP
   * NZ loop.
   *
   * \param[in]     SP_output          Back-buffer write pointer for this
   *                                   scanline's rightmost byte. (was SP)
   * \param[in]     jump_index         Fall-through index into the fill-byte
   *                                   switch (0 = max fill). (was IX offset)
   * \param[in]     B_neg_lane_count   Negative lane count: number of interior
   *                                   lanes to mark. (was B)
   * \param[in]     C_counter          Horizon scanline counter; loop terminates
   *                                   when it reaches 0. (was C)
   * \param[in]     DE_backbuf         Back-buffer row address. (was DE)
   * \param[in]     L_row              Row index within the x-position table
   *                                   page. (was L)
   * \param[in]     Adash_fill_pattern Road fill pattern banked in A'. (was A')
   * \param[in]     Cdash_zerofill     Zero fill byte for the verge region.
   *                                   (was C')
   * \param[in]     DEdash_backbuf     Banked copy of [DE_backbuf] for
   *                                   x-position lookups. (was DE')
   * \param[in]     Hdash_fill         High byte of fill word (same as
   *                                   [Cdash_zerofill]). (was H')
   * \param[in,out] IX_lanesptr        Pointer into road_buffer lane data.
   *                                   (was IX)
   * \param[in,out] IY_heightptr       Pointer into height_table. (was IY)
   */
dr_fill_left_stripe:
    // BANKED ON ENTRY

    assert(jump_index >= 0 && jump_index <= 15);
    assert(B_neg_lane_count >= -4 && B_neg_lane_count <= -1);
    assert(state->dr.left_markings_page  >= 0xE8 && state->dr.left_markings_page  <= 0xED);
    assert(state->dr.right_markings_page >= 0xE8 && state->dr.right_markings_page <= 0xED);

    // Conv: use memset
    n = (15 - jump_index) * 2;
    assert(n >= 0);
    assert(VALID_BACKBUF_PTR(SP_output));
    if (n)
      memset(SP_output -= n, Hdash_fill & 0xFF, n);

    Bdash = DE_backbuf & 0xFF;
    Cdash_zerofill--; // 0 -> 255
    NOT_USED(Cdash_zerofill);
    Hdash_markingsptr_hi = 0xE4; // edge_markings hi/page

    // EXX - Unbank

    H  = state->dr.left_markings_page;
    HL = (u8 *)hi_to_xpostab(state, H) + L_row;
    if (*HL == 0)
    {
      A_xpos_left = *WRAP(HL, -1, (u8 *)hi_to_xpostab(state, H));

      // EXX - Bank

      /* Build address of road edge marking graphic. */
      Hdash_markingsptr_lo = ((A_xpos_left & 7) << 2) + state->dr.edge_graphic_offset;
      HLdash_markingsptr =
          &edge_markings[((Hdash_markingsptr_hi << 8) | Hdash_markingsptr_lo) -
                         ROAD_MARKINGS_PAGE_ADDR];
      assert(HLdash_markingsptr >= &edge_markings[0]);
      assert(HLdash_markingsptr + 2 < &edge_markings[256]);

      Edash             = ((A_xpos_left >> 3) & 31) + Bdash;
      DEdash_backbufptr = ADDRTOBACKBUF((DEdash_backbuf & 0xFF00) | Edash);

      /* AND-OR masking here. */
      /* Left outer edge ($C643-$C666): AND-OR blend at E, direct copy at E+1.
       * Conv: Z80 "INC E" wraps only the low byte (no carry into D), so the
       * second byte's address must be recomputed with a wrapped low byte
       * rather than a raw pointer increment, which can run past the row
       * boundary (and off the end of backbuffer[]) when Edash is 0xFF. */
      *DEdash_backbufptr = (*DEdash_backbufptr & HLdash_markingsptr[0]) | HLdash_markingsptr[1];
      HLdash_markingsptr += 3;
      *ADDRTOBACKBUF((DEdash_backbuf & 0xFF00) | ((Edash + 1) & 0xFF)) = *HLdash_markingsptr++; // also BC--;

      // EXX - Unbank
    }

    /* $C667 - Draw road lane markings. */
    while (++B_neg_lane_count != 0)
    {
      H++; // next lane
      assert(H >= 0xE8 && H <= 0xED);
      HL = (u8 *)hi_to_xpostab(state, H) + L_row;
      if (*HL)
        continue;

      /* $C66F: DEC L wraps within the page, but it cannot bite here. L_row
       * starts at $FF and every road row takes it down by two, so it is odd at
       * every table read and HL[-1] is the low byte of the same entry. */
      A_xpos = HL[-1];

      // EXX - Bank

      /* Build address of road lane marking graphic. */
      Hdash_markingsptr_lo = ((A_xpos & 7) << 1) + state->dr.stripe_table_offset;
      HLdash_markingsptr =
          &edge_markings[((Hdash_markingsptr_hi << 8) | Hdash_markingsptr_lo) -
                         ROAD_MARKINGS_PAGE_ADDR];
      assert(HLdash_markingsptr >= &edge_markings[0]);
      assert(HLdash_markingsptr + 1 < &edge_markings[256]);
      Edash             = ((A_xpos >> 3) & 31) + Bdash;
      DEdash_backbufptr = ADDRTOBACKBUF((DEdash_backbuf & 0xFF00) | Edash);

      /* Draw - no masking since we're on a plain surface. */
      /* Conv: see left-edge write above; second byte's low address byte wraps
       * rather than a raw pointer increment.
       */
      *DEdash_backbufptr = *HLdash_markingsptr++; // also BC--;
      *ADDRTOBACKBUF((DEdash_backbuf & 0xFF00) | ((Edash + 1) & 0xFF)) = *HLdash_markingsptr;

      // EXX - Unbank
    }

    /* $C68A - Right edge. */
    H      = state->dr.right_markings_page;
    HL     = (u8 *)hi_to_xpostab(state, H) + L_row;
    A_xpos = *HL;
    L_row--;
    if (*HL == 0)
    {
      A_xpos = HL[-1];

      // EXX - Bank

      /* Build address of road edge marking graphic. */
      Hdash_markingsptr_lo = ((A_xpos & 7) << 2) + state->dr.right_edge_offset;
      HLdash_markingsptr =
          &edge_markings[((Hdash_markingsptr_hi << 8) | Hdash_markingsptr_lo) -
                         ROAD_MARKINGS_PAGE_ADDR];
      assert(HLdash_markingsptr >= &edge_markings[0]);
      assert(HLdash_markingsptr + 2 < &edge_markings[256]);
      Edash             = ((A_xpos >> 3) & 31) + Bdash;
      DEdash_backbufptr = ADDRTOBACKBUF((DEdash_backbuf & 0xFF00) | Edash);

      /* AND-OR masking here. */
      /* Conv: see left-edge write above; second byte's low address byte wraps
       * rather than a raw pointer increment.
       */
      *DEdash_backbufptr = *HLdash_markingsptr++; // also BC--;
      DEdash_backbufptr = ADDRTOBACKBUF((DEdash_backbuf & 0xFF00) | ((Edash + 1) & 0xFF));
      *DEdash_backbufptr = (*DEdash_backbufptr & HLdash_markingsptr[0]) | HLdash_markingsptr[1];

      // EXX - Unbank
    }

    /* $C6AB - Loop end */
    L_row = (L_row - 1) & 0xFF;
    /* Conv: This is a loop in the original but since the C conversion splits
     * draw_road into multiple functions this becomes recursion. The height-check
     * block below ($C6B0..$C79A) runs ONCE after the Z80 JP NZ loop exits. So
     * outer recursion levels must return here; only the innermost level (where
     * --C_counter reaches 0 and the call is skipped) falls through to the
     * height-check.
     */
    if (--C_counter > 0)
    {
      // Conv: was self-modified JP NZ ($C6AD); fill_sel selects the target.
      if (fill_sel == FILL_FILLED)
        goto dr_advance_filled;
      goto dr_advance_unfilled;
    }

    // EX AF,AF'
    B_fill_pattern = Adash_fill_pattern;


dr_set_stripes:
    A_initial_stripe_state         = state->dr.initial_stripe_state ^ 1;
    state->dr.initial_stripe_state = A_initial_stripe_state;
    if (A_initial_stripe_state == 0)
    {
      A_fill_pattern                = state->dr.fill_pattern ^ 0x55;
      state->dr.fill_pattern        = A_fill_pattern;
      B_fill_pattern                = A_fill_pattern;
      A_edge_graphic_offset         = state->dr.edge_graphic_offset ^ 0x20;
      state->dr.edge_graphic_offset = A_edge_graphic_offset;
      state->dr.right_edge_offset = A_edge_graphic_offset + 1;
      A_stripe_table_offset = state->dr.stripe_table_offset ^ state->dr.stripe_xor_base;
      state->dr.stripe_table_offset = A_stripe_table_offset;
    }



    A_edge_thickness = state->dr.edge_thickness - 1;
    state->dr.edge_thickness = A_edge_thickness;
    if (A_edge_thickness == 0)
    {
      A_new_xor_base = state->dr.stripe_xor_base + 0x10;
      if (A_new_xor_base > state->dr.stripe_xor_base)
      {
        state->dr.stripe_xor_base = A_new_xor_base;
        C_xor_base                = A_new_xor_base;
        A_stripe_table_offset     = state->dr.stripe_table_offset;
        if (A_stripe_table_offset)
          state->dr.stripe_table_offset = C_xor_base;
        state->dr.edge_graphic_offset += 0x40;
        state->dr.edge_thickness       = 5;
      }
    }


    A_prev_height = *IY_heightptr;
    IY_heightptr++;

    WRAP_INCREMENT_ASSIGN(IX_lanesptr, state->roadbuf_start);
    A_height_diff = A_prev_height - *IY_heightptr;
    if (A_height_diff == 0)
      goto dr_level_road;
    else if ((s8)A_height_diff > 0)
      goto dr_increasing;
    else goto dr_decreasing;

    /* $C715: Level road */
dr_level_road:
    L_row = (L_row - 2) & 0xFF;

    C_lane_byte = *IX_lanesptr;
    if ((C_lane_byte & (1 << 6)) == 0)
      goto dr_set_stripes; /* loop/jump if not special road */
    if ((C_lane_byte & (1 << 7)) != 0)
      goto dr_set_stripes; /* loop/jump if not dirt track */
    /* it's a tunnel */
    B                = 0xFF;
    A_tunnel_visible = 1;
    A_in_tunnel      = 1;
    if ((C_lane_byte & (1 << 2)) != 0)
    {
      state->dt.tunnel_distance = IY_heightptr - &state->height_table[0];
      A_tunnel_visible          = 1;
      B++; // 255->0
      C_in_tunnel = A_tunnel_visible;
      if ((C_lane_byte & (1 << 4)) != 0)
      {
        B--;
        A_tunnel_visible++;
        C_in_tunnel--;
      }
      // $C73C
      state->dt.tunnel_visible = A_tunnel_visible;
      A_in_tunnel              = C_in_tunnel;
    }
    state->dr.in_tunnel = A_in_tunnel;
    goto dr_set_stripes;

    /* $C746: Road height decreasing (diff = -128..-1) */
dr_decreasing:
    C_lane_byte = *IX_lanesptr;
    if ((C_lane_byte & (1 << 6)) == 0)
      goto dr_calc_height_delta; /* loop/jump if not special road */
    if ((C_lane_byte & (1 << 7)) != 0)
      goto dr_calc_height_delta; /* loop/jump if not dirt track */
    /* it's a tunnel */
    /* $C753 EX AF,AF' -- banks A_height_diff, which the block below clobbers
     * at $C758, so that $C774 LD C,A gets the original back. Conv: the C code
     * keeps A_height_diff in its own variable, so no shadow copy is needed.
     */
    B                = 0xFF;
    A_tunnel_visible = 1;
    A_in_tunnel      = 1;
    if ((C_lane_byte & (1 << 2)) != 0)
    {
      state->dt.tunnel_distance = IY_heightptr - &state->height_table[0];
      A_tunnel_visible          = 1;
      B++; // 255->0
      C_in_tunnel = A_tunnel_visible;
      if ((C_lane_byte & (1 << 4)) != 0)
      {
        B--;
        A_tunnel_visible++;
        C_in_tunnel--;
      }
      state->dt.tunnel_visible = A_tunnel_visible;
      A_in_tunnel              = C_in_tunnel;
    }
    NOT_USED(B);
    // $C770
    state->dr.in_tunnel = A_in_tunnel;
    // $C773 EX AF,AF' -- unbanks A_height_diff for $C774 below

dr_calc_height_delta:
    C_height_diff = A_height_diff;
    A_new_diff    = *IY_heightptr;
    IY_heightptr++;
    WRAP_INCREMENT_ASSIGN(IX_lanesptr, state->roadbuf_start);
    A_new_diff -= *IY_heightptr;
    /* Conv: Z80 compares u8 result of SUB; int A_new_diff can be negative so
     * cast to u8 before comparing. Without the cast, negative diffs bypass the
     * $E0/$50 boundaries, skip the backdrop exit, and loop indefinitely. */
    if (A_new_diff >= -32 && A_new_diff <= -1)
      goto dr_small_negative_delta;
    if (A_new_diff >= 80 || A_new_diff <= -1)
      goto dr_backdrop;

dr_small_negative_delta:
    L_row       = (L_row - 2) & 0xFF;
    A_new_diff += C_height_diff;
    if (A_new_diff <= 0)
      goto dr_decreasing;
    C_counter = A_new_diff;
    continue; /* outer segment loop: process next segment ($C791) */

dr_increasing:
    C_counter = A_height_diff;
    if (A_height_diff < 0x50)
      continue; /* outer segment loop: process next segment ($C797) */

dr_backdrop:
    /* $C79A: large rise — the terminal post-horizon backdrop and sky fill. */
    dr_start_backdrop_fill(state, DE_backbuf, L_row);
    return;
  } /* for (;;) — outer segment loop */
}

/**
 * $C69A: Refresh the attract-mode "BEST OFFICERS" rows from the live table
 *
 * Patches the score, stage code, retry digit and name fields of the top 3
 * rows of state->attract_mode_128k.best_officers (initialised from
 * best_officers_template by chq_initialise) from the live high-score table
 * (state->bank3->high_score_table), so a hi-score entered on the name-entry
 * screen shows up in the attract-mode overlay. The 5-char rank suffix
 * ("1ST  " etc) and all header/layout bytes are left untouched.
 *
 * Conv: models titlescr_refresh_name_table ($C69A) -- see
 *       bank3_read_high_score_row's own Conv note for why this port reads the
 *       live table field-by-field rather than replicating the Z80's segmented
 *       byte copy.
 */
static void refresh_best_officers(chqstate_t *state)
{
  static const int row_offset[3] = { 63, 98, 133 };
  int              row;
  u8               row_data[15];
  u8              *officers = state->attract_mode_128k.best_officers;

  for (row = 0; row < 3; row++)
  {
    bank3_read_high_score_row(state, row, row_data);
    memcpy(&officers[row_offset[row] + 5], &row_data[0], 8);   /* score */
    memcpy(&officers[row_offset[row] + 15], &row_data[8], 3);  /* stage code */
    officers[row_offset[row] + 22] = row_data[11];             /* retry digit */
    memcpy(&officers[row_offset[row] + 25], &row_data[12], 3); /* name */
    officers[row_offset[row] + 27] |= EOS;                     /* terminator bit */
  }
}

/**
 * $C79A: Backdrop copy and sky fill
 *
 * Blits dr.sky_rows of backdrop data to the ZX screen above the road, then
 * fills remaining sky rows with 0x00 (clear sky) or 0xFF (tunnel).
 *
 * \param[in] DE_backbuf Back-buffer pointer at call site (D=high byte, E=low
 *                       byte). (was DE)
 * \param[in] L_row      Unused; kept for a consistent call signature across
 *                       draw_road helpers.
 */
static void dr_start_backdrop_fill(chqstate_t *state, int DE_backbuf, int L_row)
{
  // clang-format off
  /**
   * $86F6: backdrop_copy_instrs_template
   *
   * Backdrop blit instruction templates (36 bytes, two 18-byte chunks).
   * Chunk 0 (bytes 0-17):  INC L (0x2C) + NOP (0x00) x 9 -- skip backdrop bytes.
   * Chunk 1 (bytes 18-35): LDI   (0xED, 0xA0) x 9       -- copy backdrop bytes.
   * dr_start_backdrop_fill copies 18 bytes starting at offset dr.backdrop_copy_jump into
   * state->dr.backdrop_copy_instrs, which the blit loop then interprets.
   */
  static const u8 backdrop_copy_instrs_template[36] = {
    0x2C, 0x00, 0x2C, 0x00, 0x2C, 0x00, 0x2C, 0x00, 0x2C, 0x00,
    0x2C, 0x00, 0x2C, 0x00, 0x2C, 0x00, 0x2C, 0x00,
    0xED, 0xA0, 0xED, 0xA0, 0xED, 0xA0, 0xED, 0xA0, 0xED, 0xA0,
    0xED, 0xA0, 0xED, 0xA0, 0xED, 0xA0, 0xED, 0xA0
  };
  // clang-format on

  int       D;                  /* screen address high byte (was D) */
  int       E;                  /* screen address low byte after INC E (was E) */
  int       C;                  /* pixel-row nibble → 24 → sky-row count (was C) */
  int       B;                  /* backdrop bias = ~((E>>1)+C)+0x80 (was B) */
  int       A;                  /* multi-use accumulator (was A) */
  int       L_horz;             /* horizon_level low byte for sky-row clamp (was L) */
  int       carry;              /* carry/borrow flag */
  int       BC_backdrop_offset; /* row byte offset into backdrop = (24-C)*10 (was BC) */
  int       A_scroll;           /* dr.horizon_x_scroll >> 1, selects shift amount (was A) */
  const u8 *HL_backdrop;        /* pointer to first byte of the current backdrop row (was HL) */
  int       A_jump;             /* offset for copying instructions (was A) */
  int       A_col;              /* backdrop source column; reset per LD L,A via A' (was L/A') */
  int       B_loop;             /* scanline countdown = dr.sky_rows (was B in DJNZ) */
  u8       *DE_scr;             /* screen destination pointer for backdrop copy (was DE in LDI) */
  const u8 *HL_src;             /* backdrop source pointer within the current row (was HL in LDI) */
  int       i;                  /* byte index into dr.backdrop_copy_instrs stream */
  u8        DE_fillpattern;     /* sky-fill byte: 0x00 open, 0xFF tunnel (was DE = $0000/$FFFF) */
  u8       *HL_backbuf;         /* screen scanline pointer in sky fill (was HL via SP) */

  NOT_USED(L_row);

  D = (DE_backbuf >> 8) & 0xFF;
  E = (u8)(DE_backbuf + 1);

  /* $C79B-$C7A3: in-tunnel or tunnel-visible check */
  if ((state->dr.in_tunnel | state->dt.tunnel_visible) == 0)
  {
    C = D & 0x0F;
    B = (u8)(~((u8)((u8)(E >> 1) + (u8)C)) + 0x80);

    C = 24;
    A = (state->session.horizon_level >> 8) & 0xFF;
    if ((s8)(u8)A < 0)
      goto dr_blank_sky_fill;
    if (A != 0)
      goto dr_set_sky_rows;

    /* $C7B5-$C7C9: compute sky rows from L vs B */
    L_horz = state->session.horizon_level & 0xFF;
    if ((u8)L_horz >= (u8)B)
      goto dr_set_sky_rows;
    A     = (u8)((u8)L_horz - (u8)B) + C;
    carry = (A > 0xFF);
    A     = (u8)A;
    if (!carry || A == 0)
      goto dr_blank_sky_fill;
    C = A;

dr_set_sky_rows:
    A                  = C;
    state->dr.sky_rows = (u8)A;
    A = (u8)A + (u8)B;
    if ((s8)(u8)A >= 0) goto dr_backdrop_row_offset;
    /* $C7D2-$C7DA: negative sum — clamp sky rows */
    A                  = (u8)((u8)A - 127);
    A                  = (u8)(-(s8)(u8)A);
    A                  = (u8)((u8)A + C);
    state->dr.sky_rows = (u8)A;
    C                  = A;

dr_backdrop_row_offset:

    BC_backdrop_offset = (24 - (u8)C) * 10;
    A_scroll = state->dr.horizon_x_scroll;
    carry = A_scroll & 1; // low bit becomes choice between original and shifted version
    A_scroll >>= 1; // halve the actual shift
    /* $C7E9-$C7EF: carry clear (bit 0 of shift was 0) selects the
     * pre-shifted backdrop ($5B00); carry set selects the regular
     * backdrop ($5C00). */
    HL_backdrop = carry ? &state->stage->backdrop[BC_backdrop_offset] : &state->pre_shifted_backdrop[BC_backdrop_offset];
    A_jump = (u8)(18 - (u8)A_scroll * 2);
    state->dr.backdrop_copy_jump = (u8)A_jump;
    assert(A_jump + 18 <= 36);
    memcpy(&state->dr.backdrop_copy_instrs[0], &backdrop_copy_instrs_template[A_jump], 18);

    /* HL_backdrop already points to the correct row, so A_col starts at 0
     * and advances by 10 per scanline (each backdrop row = 10 bytes). */
    B_loop = state->dr.sky_rows;
    A_col  = 0;
    goto dr_backdrop_row; // jumps into loop

    /* $C813: screen pointer row-block advance */
dr_backdrop_fill_advance:
    A     = (u8)(E - 32);
    carry = (E < 32);
    E     = A;
    if (!carry)
      D = (u8)(D + 16);
    goto dr_copy_row;

    do
    {
      /* EXX ($C821)
       * EX AF,AF' ($C822) — A_col is shuttled through E ($C823 LD E,A) so that
       * $C82C LD L,A can retrieve it after the exchange; E (screen column)
       * is otherwise unaffected, so the C model leaves it untouched here and
       * reads A_col directly at the point of use below.
       */

dr_backdrop_row:
      A = D;
      D = (u8)(D - 1);
      if ((A & 0x0F) == 0)
        goto dr_backdrop_fill_advance; // up

dr_copy_row:
      /* Blit one screen row.
       * Source: HL_backdrop + A_col (restarted after each LD L,A).
       * Dest:   ADDRTOBACKBUF(D:E), advancing right per LDI. */
      DE_scr = ADDRTOBACKBUF(((u8)D << 8) | (u8)E);

      /* $C82D: 18-byte copy stream (scroll-dependent INC L / LDI mix).
       * Each slot is 2 bytes: INC L = {0x2C, 0x00}, LDI = {0xED, 0xA0}.
       * INC L advances the source by 1 (skip); LDI copies one byte. */
      // Fill partial left hand section
      HL_src = HL_backdrop + (u8)A_col;
      for (i = 0; i < 18; i += 2)
        if (state->dr.backdrop_copy_instrs[i] == 0x2C)
          /* INC L + NOP: skip one source byte */
          HL_src++;
        else
          /* 0xED 0xA0 = LDI: copy one byte */
          *DE_scr++ = *HL_src++;
      /* The source pointer is reloaded back to HL_backdrop + A_col before
       * this section and the one below, so each restarts reading from
       * A_col rather than continuing where the previous section left off.
       * This is not a bug: each section of the row is a separately-scrolled
       * strip of the backdrop, so they legitimately share the same source
       * origin. */
      // Fill solid middle section
      *DE_scr++ = *HL_src++;
      /* Conv: 10 consecutive LDIs (byte copy, no mask, no flip table) folded
       * into memcpy — safe because the source run is contiguous and
       * non-wrapping within backdrop row storage. */
      memcpy(DE_scr, HL_backdrop + (u8)A_col, 10); DE_scr += 10;
      // Fill solid right hand section
      /* Conv: same reasoning as the middle section above — 10 plain LDIs
       * from a re-seeded HL_backdrop + A_col, folded into memcpy. */
      memcpy(DE_scr, HL_backdrop + (u8)A_col, 10); DE_scr += 10;
      /* $C86C JR (self-modified): JR target = $C86E + dr.backdrop_copy_jump →
       * copies (18 - dr.backdrop_copy_jump) / 2 LDIs from the 9-slot variable block.
       * dr.backdrop_copy_jump = 18 - scroll*2: scroll=0 → 0 LDIs, scroll=9 → 9 LDIs. */
      // Fill partial right hand section
      /* Conv: variable-length run of plain LDIs (length set by
       * dr.backdrop_copy_jump) folded into memcpy — same non-wrapping,
       * unmasked source guarantee as above. */
      memcpy(DE_scr, HL_backdrop + (u8)A_col, (18 - state->dr.backdrop_copy_jump) / 2);
      A_col = (u8)(A_col + 10);
    }
    while (--B_loop > 0);
  }

  /* Sky fill uses the current screen address (D:E), with the column
   * advanced by 30. */
dr_blank_sky_fill:
  E              = (u8)(E + 30);
  DE_fillpattern = state->dr.in_tunnel ? 0xFF : 0x00;
  /* $C898-$C8AA is prev_buf_row()'s arithmetic with one branch repurposed.
   * prev_buf_row leaves the $F marker nibble uncompensated when the row
   * subtraction borrows; here that borrow means the fill has walked off the top
   * of the back buffer, so it ends the loop instead. That makes it the exit
   * test, which is why this cannot just call prev_buf_row.
   * Conv: the Z80 holds this address in HL from $C88B onwards; D and E below
   * are its high and low halves. */
  for (;;)
  {
    A = D;
    D = (u8)(D - 1);
    if ((A & 0x0F) == 0)
    {
      A     = (u8)(E - 32);
      carry = (E < 32);
      E = A;
      if (carry) return;
      D = (u8)(D + 16);
    }
    HL_backbuf = ADDRTOBACKBUF(((u8)D << 8) | (u8)E);
    memset(HL_backbuf - 30, DE_fillpattern, 30);
  }
}

/**
 * $C8BE: Pre-shift backdrop
 *
 * Copies the stage backdrop bitmap to pre_shifted_backdrop[], then
 * right-rotates it in-place by one nibble (4 bits) per row. The rotation uses
 * the Z80 RRD instruction (modelled as a 4-bit right rotate through each byte
 * with the carry passing the low nibble to the next byte). The result is the
 * pre-shifted backdrop variant used when the horizontal scroll offset is in the
 * range that requires a half-byte shift.
 */
static void pre_shift_backdrop(chqstate_t *state)
{
  int       tmp;        /* temporary used by the RRD() macro (Conv: extracted) */
  const u8 *source;     /* pointer to stage->backdrop[]: copy source (was HL) */
  u8       *preshifted; /* pointer to pre_shifted_backdrop[]: copy and rotate target (was DE) */
  const u8 *endptr;     /* pointer to the last byte of the current row: RRD seed (was DE) */
  u8       *bmptr;      /* pointer walking preshifted[] during the RRD rotation (was HL) */
  int       row;        /* row counter: BACKDROP_HEIGHT down to 1 (was C) */
  int       col;        /* column counter: BACKDROP_WIDTH down to 1 (was B) */
  u8        pix;        /* carry nibble between RRD calls: initial value from endptr (was A) */

  // Copy whole source bitmap to destination
  source     = &state->stage->backdrop[0];
  preshifted = &state->pre_shifted_backdrop[0];
  memcpy(preshifted, source, BACKDROP_LENGTH);

  // Shift it in-place by a nibble
  endptr = &preshifted[BACKDROP_WIDTH -
                       1]; // final scanline nibble rolls around to start
  bmptr  = &preshifted[0];
  row    = BACKDROP_HEIGHT;
  do
  {
    col = BACKDROP_WIDTH;
    pix = *endptr;
    do
    {
      assert(bmptr >= &state->pre_shifted_backdrop[0]);
      assert(bmptr < &state->pre_shifted_backdrop[BACKDROP_LENGTH]);
      RRD(pix, bmptr);
      bmptr++;
    }
    while (--col > 0);
    endptr += BACKDROP_WIDTH; // advance to the last byte of the next row
  }
  while (--row > 0);
}

/**
 * $C8E3: draw_forked_road — render one frame of the forked-road view.
 *
 * Called from draw_road when the road is in a fork. Mirrors the structure of
 * draw_road but drives five screen zones (left verge, left road, middle verge,
 * right road, right verge) instead of three. Zone widths are read from the six
 * xpos tables ($E8xx–$EDxx) at each scanline.
 *
 * On entry the Z80 performs EXX to bank the draw_road shadow context (D, E, B,
 * C, L) into the main registers, then copies ten SM operands from the draw_road
 * SM state into the local SM bytes at $CA9D–$CB65. In C these are modelled as
 * local variables (sm_CA9D etc.) re-initialised from the corresponding state
 * fields on every call.
 *
 * The banked D, E, B, C, L come from draw_road's own register state at the
 * point it dispatches into the fork/dirt-track branch ($C4E2 JR C,$C519 — taken
 * with no intervening register writes), which is the same state dr_dispatch and
 * draw_road_lanes_change receive as [B_fill_pattern], [C_counter], [DE_backbuf]
 * and [L_row]. Conv: rather than re-deriving these via a full EXX
 * shadow-register model in draw_road, they are threaded through as parameters,
 * exactly as they already are for the sibling dispatch calls.
 *
 * The function has two inner loops depending on whether the outer B counter is
 * zero (dfr_plain_loop, zero-fill path) or non-zero (dfr_zoned_loop, 5-zone path). The
 * $CA00–$CA65 scanline fill (five PUSH sequences) is stubbed out and only the
 * road-marking update ($CA68–$CB2E) is implemented.
 *
 * \param[in]     B_fill_pattern Banked initial B: fill pattern byte (was B).
 * \param[in]     C_counter      Banked initial C: horizon scanline counter
 *                               (was C).
 * \param[in]     DE_backbuf     Banked initial DE: back-buffer address
 *                               (was DE).
 * \param[in]     L_row          Banked initial L: row index (was L).
 * \param[in]     IX_lanes       Road-buffer lanes pointer (was IX).
 * \param[in,out] IY_height      Height table pointer; advanced once per block
 *                               (was IY).
 */
static void draw_forked_road(chqstate_t *state,
                             int         B_fill_pattern,
                             int         C_counter,
                             int         DE_backbuf,
                             int         L_row,
                             const u8   *IX_lanes,
                             const u8   *IY_height)
{
  u8  sm_CB65;    /* road edge thickness countdown (was $CB65) */
  u8  sm_CB36;    /* stripe-pair toggle state (was $CB36) */
  u8  sm_CB5D;    /* XOR operand for sm_CA9D update (was $CB5D) */
  u8  sm_CA9D;    /* ADD operand for single-RLCA road-mark path (was $CA9D) */
  u8  sm_CB00;    /* ADD operand for dual-RLCA road-mark path (was $CB00) */
  u8  sm_CA7A;    /* ADD operand base (was $CA7A) */
  u8  sm_CADC;    /* ADD operand base, second copy (was $CADC) */
  u8  sm_CB1C;    /* ADD operand = sm_CA7A + 1 (was $CB1C) */
  u8  sm_CABB;    /* ADD operand = sm_CA7A + 1, second copy (was $CABB) */
  u8  sm_CB40;    /* verge fill pattern (was $CB40) */
  u8  D;          /* screen address high byte (was D) */
  u8  E;          /* screen address low byte (was E) */
  u8  B;          /* inner counter: banked from B_fill_pattern, 16 after dfr_zoned_scanline init (was B) */
  u8  C;          /* per-pass scratch counter: reset every scanline pass, has no effect on loop exit (was C) */
  u8  Cdash;       /* scan-block exit counter: banked from C_counter, decremented once per pass (was C') */
  u8  L;          /* road table byte index; decrements as road nears (was L) */
  u8  Ldash;      /* banked row index for the zone boundary reads; reloaded from L each pass (was L') */
  u8  af_prime;   /* current scanline fill pattern, banked in A' (was A') */
  u8  loop_path;  /* 0 = dfr_plain_loop (zero-fill) path; 1 = dfr_zoned_loop (5-zone) */
  int A_row;      /* scanline row check: (D-1) & 0x0F; drives advance test (was A) */
  int carry;      /* carry/borrow flag for E underflow in scanline advance */
  const u8 *HL_zone;   /* pointer to zone position table for current zone (was HL) */
  int A_zone;     /* zone position byte from xpos table; 0 = interpolate (was A) */
  u8  pos_E8;     /* lefthand verge end: road left boundary ($E8) */
  int A_prev;     /* previous xpos table entry, used for interpolation (was A) */
  u8  pos_EA;     /* lefthand road end: road centre boundary ($EA) */
  u8  pos_EB;     /* median verge end: road centre right boundary ($EB) */
  u8  pos_ED;     /* righthand road end: fork right boundary ($ED) */
  int z_lr;       /* lefthand road width = pos_EA - pos_E8 */
  int z_mv;       /* median verge width = pos_EB - pos_EA */
  int z_rr;       /* righthand road width = pos_ED - pos_EB */
  int z_rv;       /* righthand verge width = 15 - pos_ED */
  u8  A_rot_pat;  /* verge fill byte: af_prime rotated left one bit (was A, via A') */
  int fill_end_addr; /* Z80 address one past the fillable region: (D<<8)|(E+31) (was HL/SP) */
  u8       *SP_fill;   /* backward-fill cursor for the five PUSH-chain zones (was SP) */
  int zone_widths[4]; /* zone pair counts, right to left: rv, rr, mv, lr (Conv) */
  int remaining;      /* pairs left of the 15-pair scanline budget (Conv) */
  int take;           /* pairs taken by the current zone (Conv) */
  int zi;             /* zone index for the budgeted fill loop (Conv) */
  int B_row_lo;   /* screen low byte; base for column calc (was B) */
  int D_row_hi;   /* screen high byte at marking time (was D) */
  int H_xpos_hi;  /* current xpos-table page high byte, $E8→$ED (was H) */
  const u8 *HL_tbl;    /* pointer to xpos-position table row in marking section (was HL) */
  u8       *DE_mark;   /* backbuffer destination for road-marking write (was DE) */
  int DE_addr;     /* candidate Z80 address for DE_mark, checked before conversion (was DE) */
  int E_col;      /* screen column: (xpos >> 3) & 0x1F + B_row_lo (was E) */
  int L_gfx;      /* graphics offset: (xpos & 7) << shift + table offset (was L) */
  u8  A_xpos;     /* road x-position byte from xpos table (was A) */
  u8  A_tog;      /* toggled sm_CB36 value; drives stripe-pair branch (was A) */
  u8  A_newpat;   /* new verge fill pattern after XOR $55 (was A) */
  u8  A_nca9d;    /* new sm_CA9D value after XOR with sm_CB5D (was A) */
  u8  A_newxor;   /* new XOR operand after +$10; carry check determines edge advance (was A) */
  u8  A_old_h;    /* height at previous IY_height entry; base for difference (was A) */
  u8  A_diff;     /* height difference old−new; sign drives re-entry or backdrop (was A) */

  /* $C8E4-$C912: Copy SM operands from draw_road's current SM state.
   * In Z80 these are absolute self-modifying writes to the $CA/$CB region.
   * In C we hold them as locals since they are re-initialised every call. */
  sm_CB65  = state->dr.edge_thickness;
  sm_CB36  = state->dr.initial_stripe_state;
  sm_CB5D  = state->dr.stripe_xor_base;
  sm_CA9D  = state->dr.stripe_table_offset;
  sm_CB00  = state->dr.stripe_table_offset;
  sm_CA7A  = state->dr.edge_graphic_offset;
  sm_CADC  = state->dr.edge_graphic_offset;
  sm_CB1C  = state->dr.edge_graphic_offset + 1;
  sm_CABB  = state->dr.edge_graphic_offset + 1;
  sm_CB40  = state->dr.fill_pattern;

  /* EXX: restore banked register context (draw_road shadow registers).
   * These are draw_road's own D, E, B, C, L at the point it dispatched into
   * this branch, threaded through as parameters (see prologue). */
  D = (u8)(DE_backbuf >> 8);   /* screen high byte */
  E = (u8)(DE_backbuf & 0xFF); /* screen low byte */
  B = (u8)B_fill_pattern;      /* fill pattern byte, banked from draw_road */
  C = (u8)C_counter;           /* horizon scanline counter, banked from draw_road */
  L = (u8)L_row;                /* row index, banked from draw_road */
  /* Conv: the marking section ($CA68-$CB2E) contains 13 EXX instructions
   * (odd), so the loop-exit test at $CB31 actually reads shadow C', not the
   * main C decremented at $CA67/via the six LDIs. Since draw_road's own C
   * (== C_counter) was still live in the main register just before its own
   * EXX into this context, shadow C' == main C == C_counter at entry, so we
   * seed Cdash the same way and decrement it once per pass (see
   * dfr_after_marking) independently of C's per-pass resets below. */
  Cdash = C;

  af_prime = sm_CB40; /* EX AF,AF': current scanline fill pattern */

dfr_choose_fill:
  if (B != 0)
    goto dfr_set_zoned_fill;

  /* $C91A: B == 0 -- set jump target to dfr_plain_loop (zero-fill path) */
  loop_path = 0;
  /* EX AF,AF' */
  af_prime = sm_CB40;

dfr_plain_loop:
  A_row = D;
  D--;
  A_row &= 0x0F;
  if (A_row == 0)
    goto dfr_next_plain_scanline;

dfr_plain_scanline: /* $C929: zero-fill scanline (inner road, pre-fork area) */
  /* $C929-$C93A: LD ($C92F),DE; LD DE,<SM>; HL = DE+$1F; SP = HL; HL = 0.
   * $CA57: 15 x PUSH HL (fills the same 30 bytes as the 5-zone fill below,
   * but uniformly with 0 -- there is no fork yet, so the whole scanline
   * width between the two marking columns is plain road). */
  fill_end_addr = ((int)D << 8) | (u8)(E + 31);
  if (VALID_BACKBUF_ADDR(fill_end_addr) && VALID_BACKBUF_ADDR(((int)D << 8) | E))
  {
    SP_fill = ADDRTOBACKBUF(fill_end_addr);
    memset(SP_fill - 30, ________, 30);
  }
  /* $C937-$C93A: HL' = 0 (the PUSH fill value) and C' = L' = 0 — all on the
   * banked side. Conv: a previous translation zeroed the MAIN row index L
   * here, scrambling every zone and marking read for the rest of the frame;
   * main L must survive untouched. Shadow C' is modelled by C (scratch). */
  C = 0;
  /* $CA57 falls through the 15 PUSHes into the shared $CA66 marking
   * code below -- must not skip straight to dfr_after_marking, or the
   * marking section (and its real C-- accounting) never runs and the
   * scan-block counter never reaches zero. */
  goto dfr_draw_markings;

dfr_next_plain_scanline:
  carry = (E < 0x20);
  E     = E - 0x20;
  if (!carry)
    D = D + 0x10;
  goto dfr_plain_scanline;

dfr_set_zoned_fill: /* $C95A: B != 0 -- set jump target to dfr_zoned_loop (5-zone path) */
  loop_path = 1;
  /* EX AF,AF' */
  af_prime = sm_CB40;

dfr_zoned_loop:
  A_row = D;
  D--;
  A_row &= 0x0F;
  if (A_row == 0)
    goto dfr_next_zoned_scanline;

dfr_zoned_scanline: /* $C969: 5-zone fork scanline render */
  /* B=16 inner counter, C=$F8 scan-block mask */
  B = 16;
  C = 0xF8; /* Conv: this is the banked C used to drive the scan-block loop */
  /* $C96D-$C96F: LD A,L; EXX; LD L,A — the zone boundary reads run on the
   * BANKED L', reloaded from main L every pass. Boundary 4's DEC L ($C9F0)
   * therefore does not persist into the next pass or the marking section,
   * which runs on main L after the $CA6A EXX. */
  Ldash = L;

  /* $C973: H = $E8 → read zone boundaries from road tables $E8/$EA/$EB/$ED.
   * Conv: the Z80 walks H as $E8, INC H ×2 → $EA, INC H → $EB, INC H ×2 →
   * $ED. During a fork the left road spans left..centre ($E8..$EA), the
   * median gap centre..centre-right ($EA..$EB) and the right road
   * centre-right..fork-right ($EB..$ED). A previous translation misread
   * the INC H counts as $E8/$E9/$EA/$EC, garbling every fork scanline. */

  /* ---- Boundary 1: lefthand verge end (table $E800, road left) ---- */
  HL_zone = (const u8 *)state->xpos.left;
  A_zone   = HL_zone[Ldash];
  if (A_zone != 0)
  {
    pos_E8 = (A_zone & 0x80) ? 0 : 15;
  }
  else
  {
    /* dfr_byte_before_1: DEC L; A=HL[-1]; INC L; AND $F8; 3×RRCA; RRA; ADC; CP B; DEC */
    A_prev   = HL_zone[(u8)(Ldash - 1)];
    pos_E8 = (u8)((A_prev >> 4) + ((A_prev >> 3) & 1)); /* 3×RRCA + RRA + ADC */
    if (pos_E8 >= 16)
      pos_E8--;
  }

  /* ---- Boundary 2: lefthand road end (table $EA00, road centre) ---- */
  HL_zone = (const u8 *)state->xpos.centre;
  A_zone   = HL_zone[Ldash];
  if (A_zone != 0)
  {
    pos_EA = (A_zone & 0x80) ? 0 : 15;
  }
  else
  {
    /* dfr_byte_before_2: DEC L; A=HL[-1]; INC L; AND $F8; 3×RRCA; RRA (no ADC) */
    A_prev   = HL_zone[(u8)(Ldash - 1)];
    pos_EA = (u8)((A_prev & 0xF8) >> 4); /* 3×RRCA + RRA, no rounding */
  }

  /* ---- Boundary 3: median verge end (table $EB00, road centre right) ---- */
  HL_zone = (const u8 *)state->xpos.centre_right;
  A_zone   = HL_zone[Ldash];
  if (A_zone != 0)
  {
    pos_EB = (A_zone & 0x80) ? 0 : 15;
  }
  else
  {
    /* dfr_byte_before_3: DEC L; A=HL[-1]; INC L; AND $F8; 3×RRCA; RRA; ADC; CP B; DEC */
    A_prev   = HL_zone[(u8)(Ldash - 1)];
    pos_EB = (u8)((A_prev >> 4) + ((A_prev >> 3) & 1));
    if (pos_EB >= 16)
      pos_EB--;
  }

  /* ---- Boundary 4: righthand road end (table $ED00, fork right) ---- */
  HL_zone = (const u8 *)state->xpos.fork_right;
  A_zone   = HL_zone[Ldash];
  if (A_zone != 0)
  {
    pos_ED = (A_zone & 0x80) ? 0 : 15;
  }
  else
  {
    /* dfr_byte_before_4: DEC L; A=HL[-1] (no INC L -- L' stays decremented, but only
     * on the banked side; main L must not change or every following row's
     * reads flip parity and the road vanishes towards the horizon) */
    Ldash--;
    A_prev   = HL_zone[Ldash]; /* read from new L' (= L'-1) */
    pos_ED = (u8)((A_prev & 0xF8) >> 4); /* 3×RRCA + RRA, no rounding */
  }

  /* Derive zone widths from cumulative positions; the lefthand verge width
   * (pos_E8) is taken as the fill budget remainder below */
  z_lr = pos_EA - pos_E8;               /* lefthand road */
  z_mv = pos_EB - pos_EA;               /* middle verge */
  z_rr = pos_ED - pos_EB;               /* righthand road */
  z_rv = 15    - pos_ED;                /* righthand verge */

  /* $CA00-$CA65: Fill scanline right-to-left using SP as pointer.
   * DE = current scanline address; HL = DE+$1F (truncating low-byte add,
   * no carry into H -- always safe since E is 32-byte row aligned); SP = HL.
   * EX AF,AF': rotate stripe fill pattern ($CA09-$CA0D).
   * BC = 0 (road fill = black); HL = rotated stripe pattern (both bytes).
   * Five jump-table JRs (self-modified) skip into PUSH sequences:
   *   $CA11 JR → 0..15 × PUSH HL  = righthand verge  (z_rv pairs)
   *   $CA22 JR → 0..15 × PUSH BC  = righthand road   (z_rr pairs)
   *   $CA33 JR → 0..15 × PUSH HL  = middle verge     (z_mv pairs)
   *   $CA44 JR → 0..15 × PUSH BC  = lefthand road    (z_lr pairs)
   *   $CA55 JR → 0..15 × PUSH HL  = lefthand verge   (z_lv pairs)
   * Total = 15 pairs = 30 bytes; scanline is 32 bytes -- the leftmost and
   * rightmost bytes are left untouched here for the marking section below.
   * Conv: PUSH decrements SP before writing, so N pushes fill 2N bytes
   * before the pointer, not after it (see translation-pitfalls.md #21). */
  A_rot_pat = (u8)((af_prime << 1) | (af_prime >> 7));
  /* $CA09/$CA0D EX AF,AF' pair: the RLCA result is banked BACK into A', so
   * the pattern rotates once per scanline (0x55 <-> 0xAA), producing the
   * stippled verge. Without this write-back every scanline used the same
   * byte and the verges rendered as solid vertical stripes. */
  af_prime      = A_rot_pat;
  fill_end_addr = ((int)D << 8) | (u8)(E + 31);
  /* Conv: D can drift below BACKBUFFER_START_ADDRESS over enough scanlines
   * (see D-- in dfr_plain_loop/dfr_zoned_loop); skip the write rather than let
   * ADDRTOBACKBUF assert, mirroring the marking-section guard below. */
  /* Conv: the Z80 enters five fixed 15-PUSH chains via self-modified JR
   * displacements, so a scanline always receives exactly 15 pairs; when
   * the zone positions cross (transient rows during dirt/fork
   * transitions) a JR overshoots its own chain and the pairs land in a
   * garbled but bounded pattern. In C the u8 width subtraction wrapped to
   * ~250 and the memsets ran hundreds of bytes backwards out of the
   * backbuffer, scribbling the 0xAA stripe pattern over road_buffer (the
   * draw_scene_objects Aobj=170 assert). Model the structural bound with
   * a 15-pair budget: each zone takes at most its (non-negative) width,
   * right to left, and the lefthand verge takes whatever remains, so the
   * scanline is always fully filled and the cursor can never escape. */
  if (VALID_BACKBUF_ADDR(fill_end_addr) && VALID_BACKBUF_ADDR(((int)D << 8) | E))
  {
    zone_widths[0] = z_rv; /* righthand verge (pattern) */
    zone_widths[1] = z_rr; /* righthand road (black) */
    zone_widths[2] = z_mv; /* middle verge (pattern) */
    zone_widths[3] = z_lr; /* lefthand road (black); z_lv = remainder */
    SP_fill        = ADDRTOBACKBUF(fill_end_addr);
    remaining      = 15;
    for (zi = 0; zi < 4; zi++)
    {
      take = zone_widths[zi];
      if (take < 0)
        take = 0;
      else if (take > remaining)
        take = remaining;
      remaining -= take;
      SP_fill   -= (size_t)take * 2;
      memset(SP_fill, (zi & 1) ? 0 : A_rot_pat, (size_t)take * 2);
    }
    SP_fill -= (size_t)remaining * 2;
    memset(SP_fill, A_rot_pat, (size_t)remaining * 2);
  }

dfr_draw_markings: /* $CA66: B = E (save screen low byte); C-- -- shared by both
           * the zero-fill (dfr_plain_scanline) and 5-zone (dfr_zoned_scanline) fill paths.
           * Conv: this DEC C hits main C, which the loop-exit test never
           * reads (see Cdash above) -- omitted since C has no other use
           * in this port. */
  B = E;

  /* $CA68-$CB2E: Road marking update — six fixed boundaries for the fork.
   * Boundaries step through xpos pages $E8→$ED.  Sections 1 and 4 are
   * left-edge format (AND-OR blend + LDI copy); sections 3 and 6 are
   * right-edge format (LDI copy + AND-OR blend); sections 2 and 5 are
   * lane-marking format (two direct copies).  Section 6 has a permanent
   * DEC L at $CB11 that takes effect only after its own xpos check. */
  {
    B_row_lo  = B;
    D_row_hi  = D;
    H_xpos_hi = 0xE8;

    /* Conv: D_row_hi can drift below BACKBUFFER_START_ADDRESS over enough
     * scanlines (see D-- in dfr_plain_loop/dfr_zoned_loop). On real Z80 hardware that
     * is a harmless write into low ROM or unused RAM; the C port must
     * skip the write rather than let ADDRTOBACKBUF assert, mirroring the
     * DE_backbuf clamp in dr_write_scanline_unfilled. */
#define FRP_LEFT_EDGE(off) \
    HL_tbl = (const u8 *)hi_to_xpostab(state, H_xpos_hi); \
    if (HL_tbl && HL_tbl[L] == 0) { \
      A_xpos = HL_tbl[(L - 1) & 0xFF]; \
      L_gfx = ((A_xpos & 7) << 2) + (off); \
      E_col = ((A_xpos >> 3) & 0x1F) + B_row_lo; \
      DE_addr = (D_row_hi << 8) | (u8)E_col; \
      if (VALID_BACKBUF_ADDR(DE_addr)) { \
        DE_mark = ADDRTOBACKBUF(DE_addr); \
        if (VALID_BACKBUF_PTR(DE_mark) && VALID_BACKBUF_PTR(DE_mark + 1)) { \
          if (L_gfx + 3 < (int)sizeof(edge_markings)) { \
            DE_mark[0] = (DE_mark[0] & edge_markings[L_gfx]) | edge_markings[L_gfx + 1]; \
            DE_mark[1] = edge_markings[L_gfx + 3]; \
          } \
        } \
      } \
    }
#define FRP_LANE_MARK(off) \
    HL_tbl = (const u8 *)hi_to_xpostab(state, H_xpos_hi); \
    if (HL_tbl && HL_tbl[L] == 0) { \
      A_xpos = HL_tbl[(L - 1) & 0xFF]; \
      L_gfx = ((A_xpos & 7) << 1) + (off); \
      E_col = ((A_xpos >> 3) & 0x1F) + B_row_lo; \
      DE_addr = (D_row_hi << 8) | (u8)E_col; \
      if (VALID_BACKBUF_ADDR(DE_addr)) { \
        DE_mark = ADDRTOBACKBUF(DE_addr); \
        if (VALID_BACKBUF_PTR(DE_mark) && VALID_BACKBUF_PTR(DE_mark + 1)) { \
          if (L_gfx + 1 < (int)sizeof(edge_markings)) { \
            DE_mark[0] = edge_markings[L_gfx]; \
            DE_mark[1] = edge_markings[L_gfx + 1]; \
          } \
        } \
      } \
    }
#define FRP_RIGHT_EDGE(off) \
    HL_tbl = (const u8 *)hi_to_xpostab(state, H_xpos_hi); \
    if (HL_tbl && HL_tbl[L] == 0) { \
      A_xpos = HL_tbl[(L - 1) & 0xFF]; \
      L_gfx = ((A_xpos & 7) << 2) + (off); \
      E_col = ((A_xpos >> 3) & 0x1F) + B_row_lo; \
      DE_addr = (D_row_hi << 8) | (u8)E_col; \
      if (VALID_BACKBUF_ADDR(DE_addr)) { \
        DE_mark = ADDRTOBACKBUF(DE_addr); \
        if (VALID_BACKBUF_PTR(DE_mark) && VALID_BACKBUF_PTR(DE_mark + 1)) { \
          if (L_gfx + 2 < (int)sizeof(edge_markings)) { \
            DE_mark[0] = edge_markings[L_gfx]; \
            DE_mark[1] = (DE_mark[1] & edge_markings[L_gfx + 1]) | edge_markings[L_gfx + 2]; \
          } \
        } \
      } \
    }

    /* Conv: each of sections 2-6 begins with INC H ($CA90/$CAAD/$CACE/
     * $CAF2/$CB0F), so the increment must happen BEFORE that section's
     * table read. A previous translation incremented after, shifting every
     * section from 2 on onto the previous section's table: the lane dash
     * drew at the left-edge position, the edges walked inward one boundary
     * and $ED (the right road's right edge) never got a marking. */
    FRP_LEFT_EDGE(sm_CA7A)
    H_xpos_hi++; FRP_LANE_MARK(sm_CA9D)
    H_xpos_hi++; FRP_RIGHT_EDGE(sm_CABB)
    H_xpos_hi++; FRP_LEFT_EDGE(sm_CADC)
    H_xpos_hi++; FRP_LANE_MARK(sm_CB00)
    /* $CB0F-$CB11: test/interpolate use the same L as section 5 left it;
     * the DEC L at $CB11 only takes effect afterwards, permanently. */
    H_xpos_hi++; FRP_RIGHT_EDGE(sm_CB1C)
    L--;                                  /* permanent decrement after section 6 */

#undef FRP_LEFT_EDGE
#undef FRP_LANE_MARK
#undef FRP_RIGHT_EDGE
  }

  L--;
  /* $CB30: DEC C -- this DEC lands on shadow C' due to the marking
   * section's odd EXX count (see Cdash setup above); Cdash is the
   * loop-exit counter, not the main-register C. */
  Cdash--;
  if (Cdash != 0)
  {
    if (loop_path == 0)
      goto dfr_plain_loop;
    else
      goto dfr_zoned_loop;
  }

  /* C == 0: scanline block complete.
   * $CB34: EX AF,AF'  $CB35: B = A (restore fill pattern) */
  B = af_prime;

dfr_loop:
{
    A_tog = sm_CB36 ^ 1;
    sm_CB36 = A_tog;
    if (A_tog != 0)
      goto dfr_edge_countdown;
  }

  /* sm_CB36 == 0: update fill pattern and ADD operands */
  {
    A_newpat = sm_CB40 ^ 0x55;
    sm_CB40  = A_newpat;
    B        = A_newpat;
    sm_CA7A  = sm_CA7A ^ 0x20;
    sm_CADC  = sm_CA7A;
    sm_CB1C  = sm_CA7A + 1;
    sm_CABB  = sm_CB1C;
    {
      A_nca9d = sm_CA9D ^ sm_CB5D;
      sm_CA9D = A_nca9d;
      sm_CB00 = A_nca9d;
    }
  }

dfr_edge_countdown:
  sm_CB65--;
  if (sm_CB65 != 0)
    goto dfr_height_step;

  /* sm_CB65 reached zero: advance XOR operand ($CB6E-$CB8D) */
  {
    A_newxor = sm_CB5D + 0x10;
    if (A_newxor < sm_CB5D)
      goto dfr_height_step;
    sm_CB5D = A_newxor;
    if (sm_CA9D != 0)
      sm_CA9D = A_newxor;
    sm_CA7A = sm_CA7A + 0x40;
    sm_CB65 = 5;                  /* $CB8D: reset thickness countdown */
  }

dfr_height_step:
{
    A_old_h = *IY_height;
    IY_height++;
    WRAP_INCREMENT_ASSIGN(IX_lanes, state->roadbuf_start);
    A_diff = (u8)(A_old_h - *IY_height);
    if (A_diff == 0)
    {
      L -= 2;
      goto dfr_loop;
    }
    if ((s8)A_diff > 0)
    {
      /* $CBC5 LD C,A: the height difference becomes the next scan-block
       * counter — each block draws A_diff scanlines then re-checks the
       * height walk. Omitting this left Cdash free-running (256-scanline
       * blocks) so the function never terminated at the backdrop and
       * repainted the whole buffer with drifted addresses. */
      Cdash = A_diff;
      /* backdrop_fill_dispatch ($CBC5): A < 0x50 → re-enter, A >= 0x50 → backdrop fill */
      if (A_diff >= 0x50)
      {
        /* Conv: D can drift below BACKBUFFER_START_ADDRESS over enough
         * scanlines (see D-- in dfr_plain_loop/dfr_zoned_loop); on real Z80 hardware
         * dr_start_backdrop_fill's INC E doesn't touch D, so this address
         * carries the same drift into its own backbuffer writes. Skip the
         * call rather than let ADDRTOBACKBUF assert, mirroring the
         * marking-section guard above. */
        if (VALID_BACKBUF_ADDR(((int)D << 8) | E))
          dr_start_backdrop_fill(state, ((int)D << 8) | E, (int)L);
        return;
      }
      goto dfr_choose_fill;
    }
    /* A_diff < 0 (negative): fall through */
    L = (u8)(L - 2);
    goto dfr_loop;
  }

dfr_next_zoned_scanline:
  carry = (E < 0x20);
  E     = E - 0x20;
  if (!carry)
    D = D + 0x10;
  goto dfr_zoned_scanline;
}

/* $CBA4
 * dfr_unused_height_step would go here, if we knew what it did
 */

/**
 * $CBD6: Build curve table
 *
 * Fills curvature_table[] with 22 per-row x-position deltas derived from the
 * road buffer and the perspective scale table, then calls
 * build_curve_table_fill twice to convert those deltas into the right-hand and
 * left-hand x-position tables (xpos.right/xpos.left or their [forked]
 * equivalents).
 *
 * The right-hand pass reads persp_x_scale_right and accumulates road_pos
 * forward from the current scene position. The left-hand pass adds
 * persp_x_delta_left offsets to the same curvature_table and starts from
 * road_pos − 295 (the vanishing-point offset for the left edge).
 *
 * \param[in] forked Non-zero if the road is forked; negates curvature bytes and
 *                   targets the fork tables instead of the main tables.
 */
static void build_curve_table(chqstate_t *state, int forked)
{
  // clang-format off
  /**
   * $E500-$E5FF: bend_table
   *
   * One contiguous 128-entry table the Z80 addresses as a single page ($E5xx)
   * via an 8-bit accumulator (IXl) that wraps mod 256 -- there is no bounds
   * check in the original, so a curvature run can walk the accumulator either
   * side of the inward table's start ($E540) and land in the outward table
   * instead. The two halves:
   *
   * outward_bend_table ($E500-$E53F, 32 entries): bends the road horizontally
   * *away* from the centre of the screen as it disappears into the distance;
   * reached only when a forked road's negated curvature run (see `forked`
   * below) walks the accumulator back past the inward table's start.
   *
   * inward_bend_table ($E540-$E5FF, 96 entries): converts a curvature to a road
   * X position for regular (non-forked) bending;
   * v[i] = round(128 * (1 + tan((i - 32) * pi/128))), which reproduces all 96
   * entries exactly.
   */
  static const u16 bend_table[32 + 96] = {
    // outward_bend_table ($E500)
    0x0000,
    0xEC22,
    0xF653,
    0xF9B9,
    0xFB6C,
    0xFC72,
    0xFD21,
    0xFD9E,
    0xFDFD,
    0xFE46,
    0xFE81,
    0xFEB1,
    0xFEDA,
    0xFEFD,
    0xFF1A,
    0xFF34,
    0xFF4B,
    0xFF5F,
    0xFF71,
    0xFF82,
    0xFF91,
    0xFF9E,
    0xFFAA,
    0xFFB6,
    0xFFC0,
    0xFFCA,
    0xFFD3,
    0xFFDC,
    0xFFE4,
    0xFFEC,
    0xFFF3,
    0xFFFA,
    // inward_bend_table ($E540)
    0x0000,
    0x0006,
    0x000C,
    0x0012,
    0x0017,
    0x001C,
    0x0021,
    0x0026,
    0x002A,
    0x002F,
    0x0033,
    0x0037,
    0x003C,
    0x0040,
    0x0043,
    0x0047,
    0x004B,
    0x004F,
    0x0052,
    0x0056,
    0x0059,
    0x005D,
    0x0060,
    0x0063,
    0x0067,
    0x006A,
    0x006D,
    0x0070,
    0x0073,
    0x0077,
    0x007A,
    0x007D,
    0x0080,
    0x0083,
    0x0086,
    0x0089,
    0x008D,
    0x0090,
    0x0093,
    0x0096,
    0x0099,
    0x009D,
    0x00A0,
    0x00A3,
    0x00A7,
    0x00AA,
    0x00AE,
    0x00B1,
    0x00B5,
    0x00B9,
    0x00BD,
    0x00C0,
    0x00C4,
    0x00C9,
    0x00CD,
    0x00D1,
    0x00D6,
    0x00DA,
    0x00DF,
    0x00E4,
    0x00E9,
    0x00EE,
    0x00F4,
    0x00FA,
    0x0100,
    0x0106,
    0x010D,
    0x0114,
    0x011C,
    0x0124,
    0x012D,
    0x0136,
    0x0140,
    0x014A,
    0x0156,
    0x0162,
    0x016F,
    0x017E,
    0x018F,
    0x01A1,
    0x01B5,
    0x01CC,
    0x01E6,
    0x0203,
    0x0226,
    0x024F,
    0x027F,
    0x02BA,
    0x0303,
    0x0362,
    0x03DF,
    0x048E,
    0x0594,
    0x0747,
    0x0AAD,
    0x14DE
  };

  /** $E6B0 - Horizontal perspective multipliers for right road edge curvature */
  static const u8 persp_x_scale_right[8][PERSP_TABLE_COLS] = {
    { 0xEB, 0xC1, 0xAA, 0x8F, 0x8E, 0x6E, 0x5D, 0x66, 0x71, 0x55, 0x2E, 0x61, 0x35, 0x38, 0x3C, 0x40, 0x44, 0x49, 0x4E, 0x55, 0x5D, 0x66 },
    { 0xD5, 0xCA, 0xA7, 0x8C, 0x8B, 0x6B, 0x78, 0x66, 0x4B, 0x51, 0x59, 0x61, 0x35, 0x38, 0x3C, 0x40, 0x44, 0x49, 0x4E, 0x55, 0x5D, 0x66 },
    { 0xB5, 0xCF, 0xB3, 0x89, 0x88, 0x83, 0x78, 0x66, 0x4B, 0x51, 0x59, 0x30, 0x66, 0x38, 0x3C, 0x40, 0x44, 0x49, 0x4E, 0x55, 0x5D, 0x66 },
    { 0xA0, 0xCA, 0xBD, 0x9A, 0x88, 0x69, 0x75, 0x63, 0x6D, 0x51, 0x59, 0x30, 0x66, 0x38, 0x3C, 0x40, 0x44, 0x49, 0x4E, 0x55, 0x5D, 0x66 },
    { 0x80, 0xDB, 0xAA, 0xA7, 0x85, 0x80, 0x75, 0x63, 0x49, 0x76, 0x2C, 0x5D, 0x33, 0x6B, 0x3C, 0x40, 0x44, 0x49, 0x4E, 0x55, 0x5D, 0x66 },
    { 0x60, 0xDF, 0xB5, 0xA4, 0x82, 0x7C, 0x71, 0x60, 0x69, 0x4E, 0x55, 0x5D, 0x33, 0x6B, 0x3C, 0x40, 0x44, 0x49, 0x4E, 0x55, 0x5D, 0x66 },
    { 0x4B, 0xDB, 0xBE, 0xA1, 0x95, 0x7C, 0x71, 0x60, 0x69, 0x4E, 0x55, 0x5D, 0x33, 0x35, 0x71, 0x40, 0x44, 0x49, 0x4E, 0x55, 0x5D, 0x66 },
    { 0x20, 0xE7, 0xB9, 0xAD, 0x92, 0x79, 0x6E, 0x7C, 0x69, 0x4E, 0x55, 0x5D, 0x33, 0x35, 0x38, 0x3C, 0x40, 0x44, 0x49, 0x4E, 0x55, 0x5D }
  };

  /** $E760 - Horizontal position deltas applied to shift left road edge relative to right */
  static const u8 persp_x_delta_left[8][PERSP_TABLE_COLS] = {
    { 0x42, 0x2A, 0x1E, 0x15, 0x12, 0x0C, 0x09, 0x09, 0x09, 0x06, 0x03, 0x06, 0x03, 0x03, 0x03, 0x03, 0x03, 0x03, 0x03, 0x03, 0x03, 0x00 },
    { 0x3D, 0x2D, 0x1F, 0x15, 0x12, 0x0C, 0x0C, 0x09, 0x06, 0x06, 0x06, 0x06, 0x03, 0x03, 0x03, 0x03, 0x03, 0x03, 0x03, 0x03, 0x03, 0x00 },
    { 0x34, 0x30, 0x21, 0x15, 0x12, 0x0F, 0x0C, 0x09, 0x06, 0x06, 0x06, 0x03, 0x06, 0x03, 0x03, 0x03, 0x03, 0x03, 0x03, 0x03, 0x03, 0x00 },
    { 0x2E, 0x30, 0x24, 0x18, 0x12, 0x0C, 0x0C, 0x09, 0x09, 0x06, 0x06, 0x03, 0x06, 0x03, 0x03, 0x03, 0x03, 0x03, 0x03, 0x03, 0x03, 0x00 },
    { 0x25, 0x36, 0x21, 0x1C, 0x12, 0x0F, 0x0C, 0x09, 0x06, 0x09, 0x03, 0x06, 0x03, 0x06, 0x03, 0x03, 0x03, 0x03, 0x03, 0x03, 0x03, 0x00 },
    { 0x1C, 0x3A, 0x24, 0x1B, 0x12, 0x0F, 0x0C, 0x09, 0x09, 0x06, 0x06, 0x06, 0x03, 0x06, 0x03, 0x03, 0x03, 0x03, 0x03, 0x03, 0x03, 0x00 },
    { 0x15, 0x39, 0x27, 0x1B, 0x15, 0x0F, 0x0C, 0x09, 0x09, 0x06, 0x06, 0x06, 0x03, 0x03, 0x06, 0x03, 0x03, 0x03, 0x03, 0x03, 0x03, 0x00 },
    { 0x0A, 0x3F, 0x27, 0x1E, 0x15, 0x0F, 0x0C, 0x0C, 0x09, 0x06, 0x06, 0x06, 0x03, 0x03, 0x03, 0x03, 0x03, 0x03, 0x03, 0x03, 0x03, 0x00 }
  };
  // clang-format on

  s16       *H_righttab_end;     /* right-side xpos output table (was H, SM $CC72) */
  s16       *L_lefttab_end;      /* left-side xpos output table (was L, SM $CCA7) */
  const u8  *HL_roadbufptr;      /* curvature road buffer pointer (was HL) */
  int        C_curvature;        /* curvature byte from road buffer (was C) */
  const u8  *IY_height;          /* perspective x-scale row pointer (was IY) */
  int        A_scratch;          /* multiply scratch (was A) */
  const u16 *IX_lanes;           /* bend table pointer (was IX) */
  u8        *DE_output;          /* curvature_table write pointer (was DE) */
  int        B_iterations;       /* curvature fill loop count (was B) */
  int        DEdash_roadposacc;  /* banked road_pos accumulator (was DE') */
  int        A_curvature;        /* curvature byte for this iteration (was A) */
  int        IX_l;               /* bend table byte offset accumulator (was IXl) */
  int        HLdash_multiplied;  /* banked multiplier result (was HL') */
  int        BCdash;             /* banked bend-table entry minus road_pos (was BC') */
  u8         A_height;           /* height (was A) */
  int        carry;              /* carry from bit-7 test during multiply (carry) */
  int        DE_roadpos;         /* road position for fill calls (was DE) */
  const u8  *HL_rowptr;          /* persp_x_delta_left row pointer (was HL) */
  u8        *DE_curvature;       /* curvature_table delta write pointer (was DE) */
  int        Bdash_iterations;   /* add-loop / second fill count (was B) */
  int        DEdash_roadpos;     /* left hand (was DE') */

  // Set up table pointer to *end* of tables we're building.
  if (forked)
  {
    H_righttab_end = &state->xpos.fork_right[128];   /* was $EE00 */
    L_lefttab_end  = &state->xpos.centre_right[128]; /* was $EC00 */
  }
  else
  {
    H_righttab_end = &state->xpos.right[128]; /* was $ED00 - right table */
    L_lefttab_end  = &state->xpos.left[128];  /* was $E900 - left table */
  }

  HL_roadbufptr = state->roadbufptr;
  C_curvature   = *HL_roadbufptr;

  IY_height = &persp_x_scale_right[FAST_COUNTER_PERSP_ROW(state)][0];

  /* $CC00-$CC04: IYh, the high byte of the row address. persp_x_scale_right
   * sits at $E6B0 with a 22-byte stride, so rows 0..3 are in page $E6 and rows
   * 4..7 in page $E7. */
  A_scratch = 0xE6 + ((IY_height - &persp_x_scale_right[0][0]) >> 8);
  /* $CC06: that page number is the multiply's *multiplier*, and only its top
   * three bits are used -- 111 for both $E6 and $E7. The row therefore has no
   * influence here; the call reduces to round(7 * C_curvature / 8). */
  A_scratch = scale_curvature_or_height(A_scratch, C_curvature);
  /* $CC09-$CC0D: bend_table holds 16-bit entries, so AND $FE forces the index
   * onto a word boundary. Road-buffer curvature bytes are always one of
   * {0, ±2, ±4, ±6} (see the curvature stream decode at $BE7D), which puts this
   * in $7A..$84: $80 dead ahead, below it bending right, above it bending
   * left -- always deep inside the inward half at start-up; only the
   * accumulation below can walk it into the outward half. */
  A_scratch = (128 - A_scratch) & 0xFE; // byte offset from bend_table's $E500 base
  IX_lanes = &bend_table[A_scratch / 2];

  DE_output    = &state->curvature_table[0];
  B_iterations = PERSP_TABLE_COLS;
  /* EXX Bank
   * Conv: (s16) cast: during a fork layout_road temporarily sets road_pos to
   * road_pos ± fork_distance, which can go negative. The Z80 works mod 65536
   * throughout; the u16 field must be re-signed when loaded into a wider int.
   */
  DEdash_roadposacc = (s16)state->scenedata.road_pos;
  /* PUSH DEdash; // save on stack
   * EXX Unbank
   */

  // Calculate curvature_table
  do
  {
    A_curvature = *HL_roadbufptr;
    if (forked)
      A_curvature = (-A_curvature) & 0xFF;
    assert(A_curvature >= 0 && A_curvature <= 255);

    if (++HL_roadbufptr == state->roadbuf_end)
      HL_roadbufptr = state->roadbuf_start;

    // EXX Bank

    /* Z80: ADD A,IXl; LD IXl,A -- IXl accumulates curvature, walking the byte
     * offset from bend_table's $E500 base. Z80 IXl wraps in 8-bit; a forked
     * road's negated curvature run can walk this back past $E540 into
     * outward_bend_table's half of the table, which is why the two halves
     * are modelled as one combined array rather than clamped apart.
     */
    IX_l     = (IX_lanes - &bend_table[0]) * 2;
    IX_l     = (IX_l + A_curvature) & 0xFF;
    IX_lanes = &bend_table[IX_l / 2];

    HLdash_multiplied = 0; // Initialise a multiplier result
    BCdash            = *IX_lanes - DEdash_roadposacc;

    /* $CC36-$CC39: the scale byte for this depth step. fast_counter picked one
     * of the eight rows above; IY_height then walks the 22 bytes across it, one
     * per iteration, so each depth step gets its own perspective weight. */
    A_height = *IY_height++;

#if 1
    NOT_USED(carry); /* only read in the #else reference implementation below */
    HLdash_multiplied = (A_height >> 2) * BCdash;
#else
    // multiplier
    carry    = ((A_height & (1 << 7)) != 0);
    A_height = (A_height << 1) & 0xFF;
    if (carry) HLdash_multiplied = BCdash << 1;
    carry = ((A_height & (1 << 7)) != 0);
    A_height = (A_height << 1) & 0xFF;
    if (carry) HLdash_multiplied += BCdash;
    HLdash_multiplied <<= 1;
    carry = ((A_height & (1 << 7)) != 0);
    A_height = (A_height << 1) & 0xFF;
    if (carry) HLdash_multiplied += BCdash;
    HLdash_multiplied <<= 1;
    carry = ((A_height & (1 << 7)) != 0);
    A_height = (A_height << 1) & 0xFF;
    if (carry) HLdash_multiplied += BCdash;
    HLdash_multiplied <<= 1;
    carry = ((A_height & (1 << 7)) != 0);        /* bct_mult4 */
    A_height = (A_height << 1) & 0xFF;
    if (carry) HLdash_multiplied += BCdash;
    HLdash_multiplied <<= 1;                       /* bct_mult5 */
    carry = ((A_height & (1 << 7)) != 0);
    A_height = (A_height << 1) & 0xFF;
    if (carry) HLdash_multiplied += BCdash;
#endif

    HLdash_multiplied = (HLdash_multiplied >> 8) + ((HLdash_multiplied & (1 << 7)) != 0); // rounding ($CC59)

    A_curvature       = HLdash_multiplied & 0xFF;
    HLdash_multiplied = (s8) A_curvature; /* sign extend */

    DEdash_roadposacc += HLdash_multiplied;

    // EXX Unbank

    *DE_output++ = A_curvature; // write to curvature_table
  }
  while (--B_iterations);

  DE_roadpos = (s16)state->scenedata.road_pos; /* was POP DE; (s16): see above */
  B_iterations = 0; // init counter
  // EXX Bank
  build_curve_table_fill(state,
                         DE_roadpos,
                         H_righttab_end, // table1 is $EE00 or $ED00 (right hand table)
                         B_iterations);

  // repeat of above code - generate left hand table

  HL_rowptr    = &persp_x_delta_left[FAST_COUNTER_PERSP_ROW(state)][0];
  DE_curvature = &state->curvature_table[0];
  for (Bdash_iterations = PERSP_TABLE_COLS; Bdash_iterations > 0; Bdash_iterations--)
    *DE_curvature++ += *HL_rowptr++;

  DEdash_roadpos = (s16)state->scenedata.road_pos - 295; // vanishing point config (for left hand); (s16): see above

  Bdash_iterations = 0; // init counter
  // EXX Unbank
  build_curve_table_fill(state,
                         DEdash_roadpos,
                         L_lefttab_end, // table2 is $EC00 or $E900 (left hand table)
                         Bdash_iterations);
}

/**
 * $CCA8: Convert curvature deltas into a road x-position table
 *
 * Walks the 21-entry height table, accumulating each row's height delta and
 * road position into a running total, and writes the resulting x positions
 * backward into [HL_tableend] (which points just past the end of the
 * destination table). Also updates object_positions[] with the per-row
 * height deltas as a side effect.
 *
 * \param[in] DE_roadpos       Starting road position for this table (right- or
 *                             left-hand pass). (was DE)
 * \param[in] HL_tableend      One-past-the-end pointer into the destination
 *                             xpos table
 *                             (state->xpos.right/left/fork_right/centre_right).
 *                             (was HL, SM $CC72/$CCA7)
 * \param[in] Bdash_alwayszero Shadow B register value; always 0 at call sites.
 *                             (was B')
 */
static void build_curve_table_fill(chqstate_t *state,
                                   int         DE_roadpos,
                                   s16        *HL_tableend,
                                   int         Bdash_alwayszero)
{
  u8  *IY_height_table;
  int  B_iterations;
  s16 *SP_output;
  int  A;
  int  Bdash_iterations;
  int  Cdash;
  int  Ldash;
  int  A_opcode;
  int  A_total;
  u16  HLdash;
  int  overflow;

  assert(Bdash_alwayszero == 0); /* Z80 B' (shadow) is always 0 at call sites */
  assert(HL_tableend == &state->xpos.right[128]        ||
         HL_tableend == &state->xpos.left[128]         ||
         HL_tableend == &state->xpos.fork_right[128]   ||
         HL_tableend == &state->xpos.centre_right[128]);
  assert(DE_roadpos >= INT16_MIN && DE_roadpos <= INT16_MAX);

  IY_height_table = &state->height_table[0];
  B_iterations    = ROAD_SLOT_COUNT;
  // (restore SP on exit, load SP with HL)
  SP_output = HL_tableend;
  do
  {
    // EXX Bank
    A = (Bdash_alwayszero - 2 + IY_height_table[0] - IY_height_table[1]) & 0xFF;
    IY_height_table++;
    if (A >= 128)
      goto bct_endbit_negative;
    A += 2;
    state->object_positions[IY_height_table - 1 - &state->height_table[0]] =
      A; // must write to $E34F+ which is object_positions
    A -= Bdash_alwayszero;
    Bdash_iterations = A;
    Cdash = A;
    Ldash = state->curvature_table[IY_height_table - 1 -
                                   &state->height_table[0]]; // IY[$1F]; // $E320+
    // $CCCD
    if ((Ldash & (1 << 7)) != 0)
    {
      /* $CCD2 NEG is an 8-bit operation on a byte register, so the mask
       * reproduces it exactly: L becomes the magnitude of the curvature byte.
       */
      Ldash    = -Ldash & 0xFF;
      A        = Bdash_iterations;
      A_opcode = Z80_DEC_DE;
      if (A < Ldash)
        goto bct_endbit_A;
    }
    else
    {
      A_opcode = Z80_INC_DE;
      if (A < Ldash) goto bct_endbit_A;
    }
    A = Bdash_iterations >> 1;
    do { // $CCE8
      A += Ldash;
      if (A >= Cdash)
      {
        A          -= Cdash;
        DE_roadpos += (A_opcode == Z80_INC_DE) ? +1 : -1;
      }
      if (SP_output <= HL_tableend - 128)
        goto bct_continue; /* Conv: Z80 overflows into adjacent table; cap at 128 writes */
      SP_output--; *SP_output = DE_roadpos; // PUSH to output table
    }
    while (--Bdash_iterations > 0);
bct_continue:
    ; // EXX Unbank
  }
  while (--B_iterations > 0);
  return;

  /* Register roles on entry, all established at $CCC7-$CCCA:
   *
   *   A  opcode of the self-modified instruction, INC DE or DEC DE, i.e. the
   *      direction the road bends
   *   B  row span of this road slot: the height-table delta plus 2, the same
   *      value just written to object_positions. DJNZ counter, so one output
   *      entry is emitted per screen row the slot covers
   *   C  the same span value, copied at $CCC8. Here it is the amount added to
   *      the accumulator each step
   *   L  magnitude of this slot's curvature byte, negated at $CCD1-$CCD4 when
   *      the byte was negative. Here it is the threshold the accumulator is
   *      measured against
   *   DE running road x position, stepped by the opcode in A and pushed to the
   *      output table once per row
   *
   * C and L swap roles between the two paths. The main loop at $CCE8 adds L
   * and reduces modulo C, moving DE at most once per row; this path is entered
   * from $CCD9/$CCE1 when the span is smaller than the curvature, so DE has to
   * move more than once per row and the roles invert.
   */
bct_endbit_A:
  /* Conv: Z80 $CCF8 LD ($CCFC),A stores the opcode into the self-modifying
   * instruction. A already holds Z80_DEC_DE or Z80_INC_DE (set just before JR C,$CCF8).
   * A_opcode was set to the same value before the goto, so no overwrite here. */
  A_total = 0;
  do
  {
    do
    {
      if (A_opcode == Z80_INC_DE) DE_roadpos++;
      else DE_roadpos--;
      A_total += Cdash;
      overflow = A_total > 0xff;
      A_total &= 0xff;
    }
    while (!overflow && A_total < Ldash);
    A_total -= Ldash;
    A_total &= 0xff; /* Z80 SUB L wraps; without mask A_total goes negative across outer iters */
    if (SP_output > HL_tableend - 128)
    {
      SP_output--; *SP_output = DE_roadpos; // PUSH to output table
    }
  }
  while (--Bdash_iterations);
  goto bct_continue;

bct_endbit_negative:
  state->object_positions[IY_height_table - 1 - &state->height_table[0]] = 1;
  if (++A != 0) A++;
  Bdash_iterations = A;
  A = state->curvature_table[IY_height_table - 1 -
                             &state->height_table[0]]; // IY[$1F]; // $E320+
  /*Ldash = A;
   *carry = (A & (1<<7) != 0;
   *Hdash = -carry; //sign ext
   */
  HLdash = (s8) A;
  HLdash     += DE_roadpos;
  DE_roadpos  = HLdash; /* was EX */
  if (SP_output > HL_tableend - 128)
  {
    SP_output--;
    *SP_output = DE_roadpos;
  } // PUSH to output table
  goto bct_continue;
}

/**
 * $CD3A: Build the per-row screen-height lookup table
 *
 * Called once per frame from the main loop. Uses the current road-buffer height
 * channel and the perspective Y-scale table to produce three outputs:
 *
 * Phase 1 — bht_loop ($CD64, 21 iterations): IY walks the road buffer height
 * channel one step per iteration. For each row, C_min accumulates the incline
 * values seen so far. The perspective scale for the row (from persp_y_scale) is
 * multiplied by |C_min| using the 7-bit shift-and-add routine at $CD84 (negating
 * the multiplier when C_min is negative) and added to the base scale entry. The
 * result is written to height_table[1..21], with 0xA0 as a sentinel at
 * height_table[22].
 *
 * Phase 2 — bht_loop2 ($CDC0, 21 iterations): Copies height_table[1..21] to
 * clamped_heights[0..20], tracking the running minimum (initialised to 96). Any
 * entry below the current minimum replaces it, so the table never rises above
 * the closest road point seen so far.
 *
 * Phase 3 — horizon delta ($CDCB): Rounds C_min down to the nearest multiple of
 * 8, writes it to horizon_attr[0] (overwriting the previous frame's value), and
 * writes the difference to horizon_attr[1]. update_screen reads horizon_attr[2]
 * (the one-frame-lagged delta) to scroll the sky/ground colour boundary.
 *
 * Conv: IY is used in the Z80 for the height-channel road buffer pointer; C
 *       uses ROADBUF_FWD2PTR(ROADBUF_HEIGHT_OFFSET) for the same address.
 *
 * Conv: EXX at $CD63 banks C (C_min) and HL (HL_pvtab) into shadow registers so
 *       the inner loop can use B, DE and HL freely; C locals need no banking.
 *
 * Conv: The 7-bit shift-and-add multiply at $CD84–$CDA9 is replaced by the
 *       equivalent expression ((A_height & 0x7F) * DE_v) >> 7. Each of the 7
 *       bits of A contributes DE × 2^(bit_position); summing and taking the
 *       high byte gives (A & 0x7F) * DE / 128.
 */
static void build_height_table(chqstate_t *state)
{
  u8       *IY_roadbuf;     /* road buffer height-channel pointer (was IY) */
  int       C_heightbyte;  /* height byte read on entry; multiply input (was C) */
  int       A_counter;     /* fast_counter & 0xE0; perspective row selector and multiply arg (was A/B) */
  const u8 *HL_pvtab;      /* pointer into perspective Y-scale table $E6xx (was HL) */
  int       C_min;          /* incline accumulator; becomes running minimum in phase 2 (was C) */
  int       Bdash_iters;   /* bht_loop iteration count, 21 (was B') */
  u8       *DE_phtab;       /* pointer walking height_table[1..21] (was DE') */
  int       DE_v;          /* perspective scale entry × 2; shift-multiply input (was DE) */
  u8        A_height;      /* scaled pixel row height written to height_table (was A) */
  u8       *HL_dst;         /* walks clamped_heights[0..20] then horizon_attr[0..1] (was HL) */
  const u8 *DE_src;         /* source pointer walking height_table in phase 2 (was DE) */
  int       B_iters;       /* bht_loop2 iteration count, 21 (was B) */

  IY_roadbuf    = ROADBUF_FWD2PTR(ROADBUF_HEIGHT_OFFSET);
  C_heightbyte = *IY_roadbuf;

  A_counter = state->fast_counter & 0xE0;
  HL_pvtab   = &persp_y_scale[FAST_COUNTER_PERSP_ROW(state)][1];
  C_min      = -scale_curvature_or_height(A_counter, C_heightbyte);

  /* Conv: EXX at $CD63 — C_min stays in C; HL_pvtab stays in HL (shadow).
   * B' = 21 and DE' = &height_table[1] are loaded into main registers. */
  Bdash_iters = ROAD_SLOT_COUNT;
  DE_phtab     = &state->height_table[1];
  do
  {
    /* $CD69 — unbank: HL (HL_pvtab) and C (C_min) restored from shadow */
    DE_v     = *HL_pvtab * 2;
    C_min     = A_height = C_min + *IY_roadbuf;
    if (C_min != 0)
    {
      if ((s8) C_min < 0)
      {
        DE_v     = -DE_v;               /* $CD7C–$CD80 negate DE */
        A_height = -C_min;
      }
      /* Conv: Z80 shift-and-add multiply ($CD84–$CDA9): result H =
       * (A & 0x7F) * DE / 128.  C uses the equivalent direct expression. */
      A_height = ((A_height & 0x7F) * DE_v) >> 7; /* $CD84 bht_multiplier */
    }
    A_height += *HL_pvtab;
    HL_pvtab++;

    *DE_phtab = A_height;
    DE_phtab++;
    WRAP_INCREMENT_ASSIGN(IY_roadbuf, state->roadbuf_start);
  }
  while (--Bdash_iters > 0);

  *DE_phtab = 0xA0; /* $CDB4–$CDB6 sentinel */

  /* Phase 2 — $CDB7 bht_loop2: copy to clamped_heights, tracking minimum */
  HL_dst   = &state->clamped_heights[0];
  DE_src   = &state->height_table[1];
  B_iters = ROAD_SLOT_COUNT;
  C_min    = 96;
  do
  {
    A_height = *DE_src;
    if (A_height < C_min)
      C_min = A_height;           /* update running minimum */
    *HL_dst = C_min;
    HL_dst++;
    DE_src++;
  }
  while (--B_iters > 0);

  /* Phase 3 — $CDCB: round C_min to multiple of 8 and write horizon delta */
  C_min     = A_height = (C_min + 3) & 0xF8;
  A_height -= *HL_dst;                       /* delta from last frame */
  *HL_dst   = C_min;                         /* horizon_attr[0] */
  HL_dst++;
  *HL_dst   = A_height;                      /* horizon_attr[1] */
}

/**
 * $CDD6: Scale a curvature/height byte by top 3 bits of A, div 8, rounded
 *
 * Three iterations of RL E / conditional ADD A,C / ADD A,A extract bits 7, 6
 * and 5 of the multiplier one at [a] time and accumulate their contribution to
 * the product. After the loop, four arithmetic right shifts (RRA + SRA×3) with
 * rounding via ADC A,$00 reduce the result to [a] single byte.
 *
 * Callers pass multiples of $20 (top three bits of fast_counter, or [a] high
 * byte derived from the road-buffer height channel) as the multiplier, so the
 * loop always operates on exactly those three significant bits.
 *
 * Conv: Z80 RRA shifts through the carry produced by the final ADD A,A. The C
 *       translation treats RRA as [a] plain >>1 (carry ignored), which
 *       introduces [a] rounding difference of at most 1 ULP on the intermediate
 *       value — well within the precision already discarded by the final SRA×3.
 *
 * \param[in] a Multiplier; only bits 7, 6 and 5 are used. (was A)
 * \param[in] c Multiplicand. (was C)
 * \return      Rounded result of (([a] & 0xE0) >> 5) * [c] / 8, as [a] signed
 *              byte.
 */
static int8_t scale_curvature_or_height(int8_t a, int8_t c)
{
  int B_iters; /* iteration count, 3 (was B) */
  int E_copy;  /* destructible copy of multiplier (was E) */
  int carry;   /* carry flag (carry) */

  B_iters = 3;
  E_copy  = (u8) a;
  a       = 0;
  do
  {
    carry    = (E_copy >> 7) & 1; /* RL E — shift MSB into carry */
    E_copy <<= 1;
    if (carry) a += c;
    a = (int8_t) (a * 2);
  }
  while (--B_iters);
  a     >>= 1; /* RRA — undo final doubling */
  a     >>= 2;
  carry   = a & 1;
  a       = (a >> 1) + carry; /* SRA A; ADC A,$00 — round */
  return a;
}

/**
 * $E810: 48K game entry point
 *
 * Initialises the game for 48K mode. Sets the 128K mode flag to zero and calls
 * the common entry path with a relocation count of three.
 *
 * In the Z80 version the mode flag is set via XOR A, B is loaded with 3, then
 * JP $E81D transfers control to entry_common.
 *
 * Conv: Z80 uses JP $E81D; C calls entry_common directly.
 */
static void entry_48k(chqstate_t *state)
{
  entry_common(state, 0, 3);
}

/**
 * $E816: 128K game entry point
 *
 * Initialises the game for 128K mode. Clears the playfield attribute file, sets
 * the 128K mode flag to one and calls the common entry path with a relocation
 * count of five.
 *
 * In the Z80 version the code falls through from $E816 into entry_common at
 * $E81D after storing A (mode flag) and B (relocation count).
 *
 * Conv: Z80 falls through to $E81D; C calls entry_common explicitly.
 */
static void entry_128k(chqstate_t *state)
{
  clear_playfield_attrs(state);
  entry_common(state, 1, 5);
}

/**
 * Show the cassette loading screen and hold it briefly.
 *
 * Conv: port-added; has no Z80 counterpart. On real hardware the tape loader
 * blits this bitmap into screen memory before the BASIC loader hands control
 * to the machine code, so the player sees it before any game logic runs. The
 * port reproduces that ordering here, at the very start of entry_common,
 * instead of leaving it to the host to draw and hold before the game starts.
 */
static void show_loading_screen(chqstate_t *state)
{
  memcpy(ADDRTOSCREEN(SCREEN_START_ADDRESS), loading_screen_bitmap,
         sizeof(loading_screen_bitmap));
  memcpy(ADDRTOATTRS(SCREEN_ATTRIBUTES_START_ADDRESS), loading_screen_attributes,
         sizeof(loading_screen_attributes));
  update_screen(state, SCREEN_START_ADDRESS, SCREEN_WIDTH, SCREEN_HEIGHT);

  state->speccy->stamp(state->speccy);
  state->speccy->sleep(state->speccy, LOADING_SCREEN_TSTATES);
}

/**
 * $E81D: Entry common
 *
 * Shared entry point reached from both entry_48k and entry_128k. Records the
 * hardware mode, copies the marquee bitmap and attribute data to the screen,
 * optionally shows the "STOP THE TAPE" prompt (48K only), performs the Z80
 * table relocations (omitted in the C port), loads stage 1 data, and calls
 * bootstrap to complete initialisation.
 *
 * \param[in] A_mode_128k Non-zero when running on 128K hardware. (was A)
 * \param[in] B_nrelocs   Number of relocation entries to copy. (was B)
 *
 * Conv: The relocation loop copies blocks of the loaded game binary between RAM
 *       pages at fixed Z80 addresses ($8014, $83B5, $EA00, $EB00, $EC00). In
 *       the C port these tables are compiled-in constants, so the relocation
 *       block is omitted. stop_the_tape_48k still runs in full (prompt, key
 *       wait and control menus) although there is no tape to stop.
 */
static void entry_common(chqstate_t *state, int A_mode_128k, int B_nrelocs)
{
  // clang-format off
  /** $F5BE: marquee_initial */
  static const pixel_t marquee_initial[SCREEN_BITMAP_ROWBYTES * MARQUEE_HEIGHT] = {
    ________, ________, ________, ________, ________, ______XX, XXXXXXXX, XXXXXXXX, XXXXXXXX, XXXXXXXX, XXXXXXXX, XXXXXXXX, XXXXXXXX, XXXXXXXX, XXXXXXXX, XXXXXXXX, XXXXXXXX, XXXXXXXX, XXXXXXXX, XXXXXXXX, XXXXXXXX, XXXXXXXX, XXXXXXXX, XXXXXXXX, XXXXXXXX, XXXXXXXX, XX______, ________, ________, ________, ________, ________,
    XXXXXXXX, XXXXXXXX, XXXXXXXX, XXXXXXXX, XXXXXXXX, __XXX_XX, ________, ________, ________, ________, ________, ________, ________, ________, ________, ________, ________, ________, ________, ________, ________, _____XX_, ________, ________, ________, ________, _XX_XX__, XXXXXXXX, XXXXXXXX, XXXXXXXX, XXXXXXXX, XXXXXXXX,
    XXXXXXXX, _____X_X, ________, ________, XXXXXXXX, _XXX_X__, X_XXX_X_, X_XXX_X_, X_XXX_X_, X_XXX_X_, X_XXX_X_, X_XXX_X_, X_XXX_X_, X_XXX_X_, ________, X_XXX_X_, X_XXX_X_, ________, X_XXX_X_, X_XXX_X_, X_XXX_X_, _____XX_, ________, ________, ________, ________, _XX_XXX_, XXXXXXXX, _____X_X, ________, ________, XXXXXXXX,
    XXXXXXXX, ___XXX_X, XX_XXX_X, _____XX_, XXXXXXXX, _XXX_X_X, ________, ________, ________, ________, ________, ________, ________, ________, ________, ________, ________, ________, ________, ________, ________, _____XX_, ________, ________, ________, ________, _XX_XXX_, XXXXXXXX, ___XXX_X, XX_XXX_X, _____XX_, XXXXXXXX,
    XXXXXXX_, _XX_X_X_, X_______, _____XXX, __XXXXXX, _XXX_X_X, ________, ________, ________, ________, ________, ________, ________, ________, ________, ________, ________, ________, ________, ________, ________, _____XX_, ________, ________, ________, ________, _XX_XXX_, XXXXXXX_, _XX_X_X_, X_______, _____XXX, __XXXXXX,
    XXXXX__X, ___X__X_, X_X__X_X, _X__X___, _X_XXXXX, XXX_XX__, ________, ________, ________, ________, ________, ________, ________, ________, ________, ________, ________, X_XXX_X_, X_XXX_X_, X_XXX_X_, X_XXX_X_, _____XX_, ________, ________, ________, ________, _XX__XXX, XXXXX__X, ___X__X_, X_X__X_X, _X__X___, _X_XXXXX,
    XXXXXXXX, XXXXXXXX, XXXXXXXX, XXXXXXXX, XXXXXXXX, XXXXXXXX, XXXXXXXX, XXXXXXXX, XXXXXXXX, XXXXXXXX, XXXXXXXX, XXXXXXXX, XXXXXXXX, XXXXXXXX, XXXXXXXX, XXXXXXXX, XXXXXXXX, XXXXXXXX, XXXXXXXX, XXXXXXXX, XXXXXXXX, XXXXX__X, XXXXXXXX, XXXXXXXX, XXXXXXXX, XXXXXXXX, X__XXXXX, XXXXXXXX, XXXXXXXX, XXXXXXXX, XXXXXXXX, XXXXXXXX,
    ________, ________, ________, ________, ________, ________, ________, ________, ________, ________, ________, ________, ________, ________, ________, ________, ________, ________, ________, ________, ________, ________, ________, ________, ________, ________, ________, ________, ________, ________, ________, ________,
    ________, ________, ________, ________, ________, ____XXXX, XXXXXXXX, XXXXXXXX, XXXXXXXX, XXXXXXXX, XXXXXXXX, XXXXXXXX, XXXXXXXX, XXXXXXXX, XXXXXXXX, XXXXXXXX, XXXXXXXX, XXXXXXXX, XXXXXXXX, XXXXXXXX, XXXXXXXX, XXXXXXXX, XXXXXXXX, XXXXXXXX, XXXXXXXX, XXXXXXXX, XXXX____, ________, ________, ________, ________, ________,
    XXXXXXXX, XXXXXXXX, XXXXXXXX, XXXXXXXX, XXXXXXXX, __XXX_XX, _XXXXX__, _XXXXX__, _XXXXX__, _XXXXX__, _XXXXX__, _XXXXX__, _XXXXX__, _XXXXX__, ________, _XXXXX__, _XXXXX__, ________, _XXXXX__, _XXXXX__, _XXXXX__, _____XX_, ________, ________, ________, ________, _XX_XX__, XXXXXXXX, XXXXXXXX, XXXXXXXX, XXXXXXXX, XXXXXXXX,
    XXXXXXXX, ____X_X_, X_______, ____X___, XXXXXXXX, _XXX_XX_, XX___XX_, XX___XX_, XX___XX_, XX___XX_, XX___XX_, XX___XX_, XX___XX_, XX___XX_, ________, XX___XX_, XX___XX_, ________, XX___XX_, XX___XX_, XX___XX_, _____XX_, ________, ________, ________, ________, _XX_XXX_, XXXXXXXX, ____X_X_, X_______, ____X___, XXXXXXXX,
    XXXXXXX_, __XXXXXX, _XXX_XXX, ____X_X_, _XXXXXXX, _XXX_XX_, ________, ________, ________, ________, ________, ________, ________, ________, ________, ________, ________, ________, ________, ________, ________, _____XX_, ________, ________, ________, ________, _XX_XXX_, XXXXXXX_, __XXXXXX, _XXX_XXX, ____X_X_, _XXXXXXX,
    XXXXXX__, __XX____, ________, ____X_X_, __XXXXXX, _XXX_XX_, ________, ________, ________, ________, ________, ________, ________, ________, ________, ________, ________, _XXXXX__, _XXXXX__, _XXXXX__, _XXXXX__, _____XX_, ________, ________, ________, ________, _XX_XXX_, XXXXXX__, __XX____, ________, ____X_X_, __XXXXXX,
    XXXX__X_, __X__X_X, XX____XX, X_X__X__, __X_XXXX, XXX_X_X_, ________, ________, ________, ________, ________, ________, ________, ________, ________, ________, ________, XX___XX_, XX___XX_, XX___XX_, XX___XX_, _____XX_, ________, ________, ________, ________, _XX__XXX, XXXX__X_, __X__X_X, XX____XX, X_X__X__, __X_XXXX,
    XXX_____, ________, ________, ________, ________, ________, ________, ________, ________, ________, ________, ________, ________, ________, ________, ________, ________, ________, ________, ________, ________, ________, ________, ________, ________, ________, ________, ________, ________, ________, ________, _____XXX,
    ________, ________, ________, ________, ________, ________, ________, ________, ________, ________, ________, ________, ________, ________, ________, ________, ________, ________, ________, ________, ________, ________, ________, ________, ________, ________, ________, ________, ________, ________, ________, ________,
    ________, ________, ________, ________, ________, ___XXXX_, ________, ________, ________, ________, ________, ________, ________, ________, ________, ________, ________, ________, ________, ________, ________, ________, ________, ________, ________, ________, _XXXX___, ________, ________, ________, ________, ________,
    XXXXXXXX, XXX_____, ________, _____XXX, XXXXXXXX, __XXX_X_, X_XXX_X_, X_XXX_X_, X_XXX_X_, X_XXX_X_, X_XXX_X_, X_XXX_X_, X_XXX_X_, X_XXX_X_, ________, X_XXX_X_, X_XXX_X_, ________, X_XXX_X_, X_XXX_X_, X_XXX_X_, _____XX_, ________, ________, ________, ________, _XX_XX__, XXXXXXXX, XXX_____, ________, _____XXX, XXXXXXXX,
    XXXXXXXX, _____XXX, ________, _____X__, XXXXXXXX, _XXX_X__, XX___XX_, XX___XX_, XX___XX_, XX___XX_, XX___XX_, XX___XX_, XX___XX_, XX___XX_, ________, XX___XX_, XX___XX_, ________, XX___XX_, XX___XX_, XX___XX_, _____XX_, ________, ________, ________, ________, _XX_XXX_, XXXXXXXX, _____XXX, ________, _____X__, XXXXXXXX,
    XXXXXXX_, ___XX_X_, X_X_X_X_, _____X__, _XXXXXXX, _XXX_X__, ________, ________, ________, ________, ________, ________, ________, ________, ________, ________, ________, ________, ________, ________, ________, _____XX_, ________, ________, ________, ________, _XX_XXX_, XXXXXXX_, ___XX_X_, X_X_X_X_, _____X__, _XXXXXXX,
    XXXXXX__, _XX_X_X_, X_______, _____X_X, __XXXXXX, _XXX_X__, ________, ________, ________, ________, ________, ________, ________, ________, ________, ________, ________, X_XXX_X_, X_XXX_X_, X_XXX_X_, X_XXX_X_, _____XX_, ________, ________, ________, ________, _XX_XXX_, XXXXXX__, _XX_X_X_, X_______, _____X_X, __XXXXXX,
    XXX__X__, __XX__X_, X_X__X_X, XX__X_X_, _X__XXXX, XXX_XX__, ________, ________, ________, ________, ________, ________, ________, ________, ________, ________, ________, XX___XX_, XX___XX_, XX___XX_, XX___XX_, _____XX_, ________, ________, ________, ________, _XX__XXX, XXX__X__, __XX__X_, X_X__X_X, XX__X_X_, _X__XXXX,
    X_______, ________, ________, ________, ________, ________, ________, ________, ________, ________, ________, ________, ________, ________, ________, ________, ________, ________, ________, ________, ________, ________, ________, ________, ________, ________, ________, ________, ________, ________, ________, _______X,
    ________, ________, ________, ________, ________, ________, ________, ________, ________, ________, ________, ________, ________, ________, ________, ________, ________, ________, ________, ________, ________, ________, ________, ________, ________, ________, ________, ________, ________, ________, ________, ________,
    ________, ________, ________, ________, ________, ___XXX__, XXXXX_XX, _XX_X__X, _____XX_, _XX___XX, __XXX__X, XX____X_, _XX_X_XX, XX_XXX_X, X__X___X, XX_XXX_X, __X_XXX_, _X_XX_X_, __XX_XXX, __XXX_XX, X_XXX___, _X__X_X_, XX_X_X__, X_______, X__X_XX_, XX_XXXXX, __XXX___, ________, ________, ________, ________, ________,
    XXXXXXXX, XX______, ________, ______XX, XXXXXXXX, __XXX_X_, XX___XX_, XX___XX_, XX___XX_, XX___XX_, XX___XX_, XX___XX_, XX___XX_, XX___XX_, ________, XX___XX_, XX___XX_, ________, XX___XX_, XX___XX_, XX___XX_, _____XX_, ________, ________, ________, ________, _XX_XX__, XXXXXXXX, XX______, ________, ______XX, XXXXXXXX,
    XXXXXXXX, ____X_X_, X_X_____, ____X___, XXXXXXXX, _XXX_XX_, XX___XX_, XX___XX_, XX___XX_, XX___XX_, XX___XX_, XX___XX_, XX___XX_, XX___XX_, ________, XX___XX_, XX___XX_, ________, XX___XX_, XX___XX_, XX___XX_, _____XX_, ________, ________, ________, ________, _XX_XXX_, XXXXXXXX, ____X_X_, X_X_____, ____X___, XXXXXXXX,
    XXXXXXX_, __XX_X_X, _X______, ____X_X_, _XXXXXXX, _XXX_XX_, ________, ________, ________, ________, ________, ________, ________, ________, XX__XXX_, _XX__XXX, _______X, XX__X__X, X_XXX__X, X__X__X_, _XX__XX_, _____XX_, ________, ________, ________, ________, _XX_XXX_, XXXXXXX_, __XX_X_X, _X______, ____X_X_, _XXXXXXX,
    XXXXXX__, _X_X____, ________, ____X_X_, __XXXXXX, XXXX_XX_, ________, ________, ________, ________, ________, ________, ________, ________, ________, ________, ________, XX___XX_, XX___XX_, XX___XX_, XX___XX_, _____XX_, ________, ________, ________, ________, _XX_XXXX, XXXXXX__, _X_X____, ________, ____X_X_, __XXXXXX,
    XXX___X_, _X___XXX, XX____X_, X_X___X_, __X__XXX, XXX_X___, ________, ________, ________, ________, ________, ________, ________, ________, ________, ________, ________, XX___XX_, XX___XX_, XX___XX_, XX___XX_, _____XX_, ________, ________, ________, ________, _XX__XXX, XXX___X_, _X___XXX, XX____X_, X_X___X_, __X__XXX,
    X_______, ________, ________, ________, ________, ________, ________, ________, ________, ________, ________, ________, ________, ________, ________, ________, ________, ________, ________, ________, ________, ________, ________, ________, ________, ________, ________, ________, ________, ________, ________, _______X,
    ________, ________, ________, ________, ________, ________, ________, ________, ________, ________, ________, ________, ________, ________, ________, ________, ________, ________, ________, ________, ________, ________, ________, ________, ________, ________, ________, ________, ________, ________, ________, ________,
    ________, ________, ________, ________, ________, __XXXX_X, XX_X_X__, ________, ____X___, X__X_X__, X_X__X_X, ________, ________, ________, ________, X___X__X, XXX_X___, ________, _X___X__, X_X___X_, __X__X__, ________, ________, ________, ________, __X_X_XX, X__XXX__, ________, ________, ________, ________, ________,
    XXXXXXXX, XX______, ________, ______XX, XXXXXXXX, __XXX_X_, XX___XX_, XX___XX_, XX___XX_, XX___XX_, XX___XX_, XX___XX_, XX___XX_, XX___XX_, ________, XX___XX_, XX___XX_, ________, XX___XX_, XX___XX_, XX___XX_, _____XX_, ________, ________, ________, ________, _XX_XX__, XXXXXXXX, XX______, ________, ______XX, XXXXXXXX,
    XXXXXXXX, ___X_XXX, ________, _____X__, XXXXXXXX, _XXX_X__, XX___XX_, XX___XX_, XX___XX_, XX___XX_, XX___XX_, XX___XX_, XX___XX_, XX___XX_, ________, XX___XX_, XX___XX_, ________, XX___XX_, XX___XX_, XX___XX_, _____XX_, ________, ________, ________, ________, _XX_XXX_, XXXXXXXX, ___X_XXX, ________, _____X__, XXXXXXXX,
    XXXXXXX_, __XXX_X_, X_X_____, _____XX_, _XXXXXXX, _XXX_X_X, ________, ________, ________, ________, ________, ________, ________, _______X, ____X___, X__X_X__, X______X, __X_X_X_, ___X__X_, _X_X__X_, X__X_X__, _____XX_, ________, ________, ________, ________, _XX_XXX_, XXXXXXX_, __XXX_X_, X_X_____, _____XX_, _XXXXXXX,
    XXXXXX__, _XX_X_X_, X_______, ___X_XXX, __XXXXXX, XXX_XX__, ________, ________, ________, ________, ________, ________, ________, ________, ________, ________, ________, XX___XX_, XX___XX_, XX___XX_, XX___XX_, _____XX_, ________, ________, ________, ________, _XX__XXX, XXXXXX__, _XX_X_X_, X_______, ___X_XXX, __XXXXXX,
    XX___X__, _XX_X_X_, X______X, XXXX_XX_, ___X_XXX, XXX_XX__, ________, ________, ________, ________, ________, ________, ________, ________, ________, ________, ________, XX___XX_, XX___XX_, XX___XX_, XX___XX_, _____XX_, ________, ________, ________, ________, _XX__XXX, XX___X__, _XX_X_X_, X______X, XXXX_XX_, ___X_XXX,
    ________, ________, ________, ________, ________, ________, ________, ________, ________, ________, ________, ________, ________, ________, ________, ________, ________, ________, ________, ________, ________, ________, ________, ________, ________, ________, ________, ________, ________, ________, ________, ________,
    X_______, ________, ________, ________, ________, ________, ________, ________, ________, ________, ________, ________, ________, ________, ________, ________, ________, ________, ________, ________, ________, ________, ________, ________, ________, ________, ________, ________, ________, ________, ________, _______X,
    ________, ________, ________, ________, ________, __XXX_XX, X_X_____, ________, _____X__, X____X__, X_XXX__X, X_______, ________, ________, ________, X___X__X, __X_XX__, ________, __X__XXX, __XX__XX, __X__X__, ________, ________, ________, ________, ________, ___XXX__, ________, ________, ________, ________, ________,
    XXXXXXXX, X_______, ________, ______XX, XXXXXXXX, __XXX_X_, XX___XX_, XX___XX_, XX___XX_, XX___XX_, XX___XX_, XX___XX_, XX___XX_, XX___XX_, ________, XX___XX_, XX___XX_, ________, XX___XX_, XX___XX_, XX___XX_, _____XX_, ________, ________, ________, ________, _XX_XX__, XXXXXXXX, X_______, ________, _______X, XXXXXXXX,
    XXXXXXXX, ___XX_X_, X_X_____, ____X___, XXXXXXXX, _XXX_XX_, XX___XX_, XX___XX_, XX___XX_, XX___XX_, XX___XX_, XX___XX_, XX___XX_, XX___XX_, ________, XX___XX_, XX___XX_, ________, XX___XX_, XX___XX_, XX___XX_, _____XX_, ________, ________, ________, ________, _XX_XXX_, XXXXXXXX, ___XX_X_, X_X_____, ____X___, XXXXXXXX,
    XXXXXXX_, __XX_X__, ________, ____X_X_, _XXXXXXX, _XXX_XX_, ________, ________, ________, ________, ________, ________, ________, _______X, _X__XX__, XXXX_XXX, _______X, __X_X__X, ___X__XX, XX_XX_X_, X____XX_, _____XX_, ________, ________, ________, ________, _XX_XXX_, XXXXXXX_, __XX_X__, ________, ____X_X_, _XXXXXXX,
    XXXXXX__, __XX____, ________, ____X_X_, __XXXXXX, XXX_X_X_, ________, ________, ________, ________, ________, ________, ________, ________, ________, ________, ________, XX___XX_, XX___XX_, XX___XX_, XX___XX_, _____XX_, ________, ________, ________, ________, _XX__XXX, XXXXXX__, __XX____, ________, ____X_X_, __XXXXXX,
    XX__X_X_, _X___XXX, XX____X_, X_X___X_, __X__XXX, XXX_X_X_, X_______, ________, ________, ________, ________, ________, ________, ________, ________, ________, ________, XX___XX_, XX___XX_, XX___XX_, XX___XX_, _____XX_, ________, ________, ________, ________, _XX__XXX, XX__X_X_, _X___XXX, XX____X_, X_X___X_, __X__XXX,
    ________, ________, ________, ________, ________, ________, ________, ________, ________, ________, ________, ________, ________, ________, ________, ________, ________, ________, ________, ________, ________, ________, ________, ________, ________, ________, ________, ________, ________, ________, ________, ________,
    X_______, ________, ________, ________, ________, ________, ________, ________, ________, ________, ________, ________, ________, ________, ________, ________, ________, ________, ________, ________, ________, ________, ________, ________, ________, ________, ________, ________, ________, ________, ________, _______X,
    ________, ________, ________, ________, ________, __XXX_XX, ________, ________, ______X_, X__X_X__, X_X__X_X, ________, ________, ________, ________, X___X__X, __X_X___, ________, ___X_X__, __X___X_, __X__X__, ______XX, XXXXXXXX, XXXXXXXX, XXXXXXXX, XXXXXXXX, XX_XXX__, ________, ________, ________, ________, ________,
    XXXXXXXX, X_______, ________, _______X, XXXXXXXX, _XXXX_X_, XX___XX_, XX___XX_, XX___XX_, XX___XX_, XX___XX_, XX___XX_, XX___XX_, XX___XX_, ________, XX___XX_, XX___XX_, ________, XX___XX_, XX___XX_, XX___XX_, _____XX_, ________, ________, ________, ________, _XX_XXX_, XXXXXXXX, X_______, ________, _______X, XXXXXXXX,
    XXXXXXXX, ___X_X_X, ________, _____X__, XXXXXXXX, _XXX_X__, X_XXX_X_, X_XXX_X_, X_XXX_X_, X_XXX_X_, X_XXX_X_, X_XXX_X_, X_XXX_X_, X_XXX_X_, ________, X_XXX_X_, X_XXX_X_, ________, X_XXX_X_, X_XXX_X_, X_XXX_X_, _____XX_, ________, ________, ________, ________, _XX_XXX_, XXXXXXXX, ___X_X_X, ________, _____X__, XXXXXXXX,
    XXXXXXX_, _XXXX_X_, X_X_____, _____X__, _XXXXXXX, _XXX_X__, ________, ________, ________, ________, ________, ________, ________, _______X, __X_X___, X__X_X__, X______X, __X_X___, X__X__X_, _X_X_XX_, X__X_X__, _____XX_, ________, ________, ________, ________, _XX_XXX_, XXXXXXX_, _XXXX_X_, X_X_____, _____X__, _XXXXXXX,
    XXXXXX__, _XX_X_X_, X_______, ___X_X_X, __XXXXXX, XXX_XX__, ________, ________, ________, ________, ________, ________, ________, ________, ________, ________, ________, XX___XX_, XX___XX_, XX___XX_, XX___XX_, _____XX_, ________, ________, ________, ________, _XX__XXX, XXXXXX__, _XX_X_X_, X_______, ___X_X_X, __XXXXXX,
    XX___X__, _XX_X_X_, X______X, XXXX_XX_, ___X__XX, XXX_XX_X, __X_____, ________, ________, ________, ________, ________, ________, ________, ________, ________, ________, X_XXX_X_, X_XXX_X_, X_XXX_X_, X_XXX_X_, _____XX_, ________, ________, ________, ________, _XX__XXX, XX___X__, _XX_X_X_, X______X, XXXX_XX_, ___X__XX,
    ________, ________, ________, ________, ________, ________, ________, ________, ________, ________, ________, ________, ________, ________, ________, ________, ________, ________, ________, ________, ________, ________, ________, ________, ________, ________, ________, ________, ________, ________, ________, ________,
    XXX_____, ________, ________, ________, ________, ________, ________, ________, ________, ________, ________, ________, ________, ________, ________, ________, ________, ________, ________, ________, ________, ________, ________, ________, ________, ________, ________, ________, ________, ________, ________, _____XXX,
    ________, ________, ________, ________, ________, __XXX_XX, X_______, ________, ____XX__, _XX___XX, __X__X_X, XX______, ________, ________, ________, X__XXX_X, __X_XXX_, ________, _XX__X__, __XXX_XX, X_XXX___, _____X_X, XXXXXXXX, XXXXXXXX, XXXXXXXX, XXXXXXXX, X_X_XX__, ________, ________, ________, ________, ________,
    XXXXXXXX, X_______, ________, _______X, XXXXXXXX, _XXX_XX_, X_XXX_X_, X_XXX_X_, X_XXX_X_, X_XXX_X_, X_XXX_X_, X_XXX_X_, X_XXX_X_, X_XXX_X_, ________, X_XXX_X_, X_XXX_X_, ________, X_XXX_X_, X_XXX_X_, X_XXX_X_, _____XX_, ________, ________, ________, ________, _XX_XXX_, XXXXXXXX, X_______, ________, _______X, XXXXXXXX,
    XXXXXXXX, ___XXXX_, X_X_____, __X_X_X_, XXXXXXXX, _XXX_XX_, _XXXXX__, _XXXXX__, _XXXXX__, _XXXXX__, _XXXXX__, _XXXXX__, _XXXXX__, _XXXXX__, ________, _XXXXX__, _XXXXX__, ________, _XXXXX__, _XXXXX__, _XXXXX__, _____XX_, ________, ________, ________, ________, _XX_XXX_, XXXXXXXX, ___XXXX_, X_X_____, __X_X_X_, XXXXXXXX,
    XXXXXXX_, _X_X____, ________, ____X_X_, _XXXXXXX, _XXX_XX_, ________, ________, ________, ________, ________, ________, ________, ________, XX__XXX_, X__X_X__, X______X, XX__X_XX, ___X__X_, _X_X__X_, _XX__XX_, _____XX_, ________, ________, ________, ________, _XX_XXX_, XXXXXXX_, _X_X____, ________, ____X_X_, _XXXXXXX,
    XXXXXX__, _X_X____, ________, __X_X_X_, __XXXXXX, XXX_X___, ________, ________, ________, ________, ________, ________, ________, ________, ________, ________, ________, X_XXX_X_, X_XXX_X_, X_XXX_X_, X_XXX_X_, _____XX_, ________, ________, ________, ________, _XX__XXX, XXXXXX__, _X_X____, ________, __X_X_X_, __XXXXXX,
    XX__X_X_, _X___XXX, _X____X_, X_X___X_, __X_X_XX, XXX__XXX, XX_XX_X_, ________, ________, ________, ________, ________, ________, ________, ________, ________, ________, _XXXXX__, _XXXXX__, _XXXXX__, _XXXXX__, _____XX_, ________, ________, ________, ________, _XX__XXX, XX__X_X_, _X___XXX, _X____X_, X_X___X_, __X_X_XX,
    ________, ________, ________, ________, ________, ________, ________, ________, ________, ________, ________, ________, ________, ________, ________, ________, ________, ________, ________, ________, ________, ________, ________, ________, ________, ________, ________, ________, ________, ________, ________, ________,
    XXXXXXXX, XXXXXXXX, XXXXXXXX, XXXXXXXX, XXXXXXXX, XXXXXXXX, XXXXXXXX, XXXXXXXX, XXXXXXXX, XXXXXXXX, XXXXXXXX, XXXXXXXX, XXXXXXXX, XXXXXXXX, XXXXXXXX, XXXXXXXX, XXXXXXXX, XXXXXXXX, XXXXXXXX, XXXXXXXX, XXXXXXXX, XXXXXXXX, XXXXXXXX, XXXXXXXX, XXXXXXXX, XXXXXXXX, XXXXXXXX, XXXXXXXX, XXXXXXXX, XXXXXXXX, XXXXXXXX, XXXXXXXX,
  };

  /** $FDBE: marquee_attrs */
  static const u8 marquee_attrs[SCREEN_ATTRIBUTES_WIDTH * MARQUEE_HEIGHT / 8] = {
    0x47, 0x47, 0x47, 0x47, 0x47, 0x47, 0x47, 0x47,
    0x47, 0x47, 0x47, 0x47, 0x47, 0x47, 0x47, 0x47,
    0x47, 0x47, 0x47, 0x47, 0x47, 0x47, 0x47, 0x47,
    0x47, 0x47, 0x47, 0x47, 0x47, 0x47, 0x47, 0x47,
    0x10, 0x10, 0x10, 0x10, 0x10, 0x47, 0x45, 0x45,
    0x45, 0x45, 0x45, 0x45, 0x45, 0x45, 0x47, 0x46,
    0x46, 0x47, 0x45, 0x45, 0x45, 0x47, 0x06, 0x06,
    0x06, 0x06, 0x47, 0x08, 0x08, 0x08, 0x08, 0x08,
    0x10, 0x17, 0x17, 0x11, 0x10, 0x47, 0x05, 0x05,
    0x05, 0x05, 0x05, 0x05, 0x05, 0x05, 0x07, 0x06,
    0x06, 0x07, 0x05, 0x05, 0x05, 0x47, 0x06, 0x06,
    0x06, 0x06, 0x47, 0x08, 0x0D, 0x0D, 0x08, 0x08,
    0x10, 0x17, 0x17, 0x11, 0x10, 0x47, 0x44, 0x04,
    0x04, 0x04, 0x04, 0x04, 0x04, 0x47, 0x47, 0x47,
    0x47, 0x47, 0x47, 0x47, 0x47, 0x47, 0x06, 0x06,
    0x06, 0x06, 0x47, 0x08, 0x0D, 0x0D, 0x08, 0x08,
    0x10, 0x17, 0x17, 0x11, 0x10, 0x47, 0x44, 0x44,
    0x44, 0x44, 0x44, 0x44, 0x04, 0x47, 0x43, 0x43,
    0x05, 0x04, 0x04, 0x04, 0x04, 0x47, 0x06, 0x06,
    0x06, 0x06, 0x47, 0x08, 0x0D, 0x0D, 0x08, 0x08,
    0x28, 0x6C, 0x3E, 0x6C, 0x28, 0x47, 0x04, 0x44,
    0x44, 0x44, 0x44, 0x44, 0x04, 0x47, 0x03, 0x03,
    0x45, 0x44, 0x44, 0x44, 0x44, 0x47, 0x06, 0x06,
    0x06, 0x06, 0x47, 0x28, 0x6C, 0x3E, 0x6C, 0x28,
    0x78, 0x78, 0x78, 0x78, 0x78, 0x78, 0x78, 0x78,
    0x78, 0x78, 0x78, 0x78, 0x78, 0x78, 0x78, 0x78,
    0x78, 0x78, 0x78, 0x78, 0x78, 0x78, 0x78, 0x78,
    0x78, 0x78, 0x78, 0x78, 0x78, 0x78, 0x78, 0x78,
    0x78, 0x78, 0x78, 0x78, 0x78, 0x78, 0x78, 0x78,
    0x78, 0x78, 0x78, 0x78, 0x78, 0x78, 0x78, 0x78,
    0x78, 0x78, 0x78, 0x78, 0x78, 0x78, 0x78, 0x78,
    0x78, 0x78, 0x78, 0x78, 0x78, 0x78, 0x78, 0x78
  };
  // clang-format on

#if 0
  static const struct Relocations
  {
    const u8 *src;
    ptrdiff_t dst;
    size_t    len;
  } relocations[] = {
    { transitions, offsetof(chqstate_t, transitions_ec00), sizeof(transitions) },
    { square_transition_frames, 0xEB00, sizeof(square_transition_frames) },
    { diamond_transition_frames, 0xEA00, sizeof(diamond_transition_frames) },
    /* { 0xF220, 0x8014, 926 }, // copies load_stage_128k into place
     * { 0xE876, 0x83B5, 24 },  // copies hooks_128k
     */
  };

  const struct Relocations *reloc; /* was HL */
  u8                   iterations; /* was BC */
#endif

  NOT_USED(B_nrelocs);

  state->mode_128k = A_mode_128k;

  show_loading_screen(state);

  memcpy(ADDRTOSCREEN(SCREEN_START_ADDRESS), marquee_initial,
         sizeof(marquee_initial));
  memcpy(ADDRTOATTRS(SCREEN_ATTRIBUTES_START_ADDRESS), marquee_attrs,
         sizeof(marquee_attrs));
  update_screen(state, SCREEN_START_ADDRESS, MARQUEE_WIDTH, MARQUEE_HEIGHT); /* Conv: added */

  if (A_mode_128k == 0)
    stop_the_tape_48k(state);

#if 0
  reloc      = &relocations[0];
  iterations =
    3; // Have to ignore requested nrelocs since 128K copies aren't done here
  do
    memcpy((char *) state + reloc->dst, reloc->src, reloc->len);
  while (--iterations > 0);
#endif

  // Conv: Load stage 1 data before attract mode starts (state->stage must not be NULL).
  state->wanted_stage_number  = 1;
  state->current_stage_number = 0;
  load_stage(state);

  bootstrap(state);
}

/**
 * $E8FE: Display "Stop the tape" and collect the controller choice
 *
 * Initialises interrupts and music, clears the screen and shows the "STOP THE
 * TAPE / PRESS ANY KEY" message to prompt the user to stop the cassette player.
 * After a key press and release, an input selection menu is displayed.
 *
 * The menu offers five choices. "1. SINCLAIR JOYSTICK" and "2.
 * CURSOR JOYSTICK" copy a fixed five-key scheme into temp_keydefs; "3. KEMPSTON
 * JOYSTICK" is accepted only after ten consecutive identical reads of the
 * joystick port (an unstable reading means no interface is fitted, so the menu
 * is redrawn); "4. KEYBOARD" keeps whatever temp_keydefs already holds; "5.
 * DEFINE KEYS" runs redefine_keys_48k and returns to the menu.
 *
 * Whichever is chosen, the scheme is installed into kempston_flag and keydefs[]
 * and the player is warned the choice cannot be changed. Answering N returns to
 * the menu; Y clears the screen and returns.
 *
 * Only reached in 48K mode; entry_128k does not call this function.
 *
 * Conv: the Z80's own "STOP THE TAPE" prompt is retained even though the C host
 *       has no tape to stop -- it is the 48K controller menu's first screen and
 *       the only place 48K players ever choose their controls.
 *
 * Conv: $E904 EI / $E905 HALT and $E99B DI are omitted; SDL owns interrupt
 *       delivery, and play_music_48k already paces each poll to one frame.
 */
void stop_the_tape_48k(chqstate_t *state)
{
  // clang-format off
  /** $E9B4: messages_stop_the_tape */
  static const u8 messages_stop_the_tape[45] = {
    attribute_GREEN_OVER_BLACK,
    ZXSCREEN(0x488A),
    'S', 'T', 'O', 'P', ' ', 'T', 'H', 'E', ' ', 'T', 'A', 'P', 'E' | EOS,
    attribute_CYAN_OVER_BLACK,
    ZXSCREEN(0x5044),
    'P', 'R', 'E', 'S', 'S', ' ', 'A', 'N', 'Y', ' ', 'K', 'E', 'Y', ' ', 'T', 'O', ' ', 'C', 'O', 'N', 'T', 'I', 'N', 'U', 'E' | EOS,
    0 // end marker
  };

  /** $E9E1: messages_input_methods */
  static const u8 messages_input_methods[112] = {
    attribute_GREEN_OVER_BLACK,
    ZXSCREEN(0x484B),
    'C', 'H', 'A', 'S', 'E', ' ', 'H', '.', 'Q', '.' | EOS,
    attribute_CYAN_OVER_BLACK,
    ZXSCREEN(0x48C6),
    '1', '.', ' ', 'S', 'I', 'N', 'C', 'L', 'A', 'I', 'R', ' ', 'J', 'O', 'Y', 'S', 'T', 'I', 'C', 'K' | EOS,
    attribute_CYAN_OVER_BLACK,
    ZXSCREEN(0x5006),
    '2', '.', ' ', 'C', 'U', 'R', 'S', 'O', 'R', ' ', 'J', 'O', 'Y', 'S', 'T', 'I', 'C', 'K' | EOS,
    attribute_CYAN_OVER_BLACK,
    ZXSCREEN(0x5046),
    '3', '.', ' ', 'K', 'E', 'M', 'P', 'S', 'T', 'O', 'N', ' ', 'J', 'O', 'Y', 'S', 'T', 'I', 'C', 'K' | EOS,
    attribute_CYAN_OVER_BLACK,
    ZXSCREEN(0x5086),
    '4', '.', ' ', 'K', 'E', 'Y', 'B', 'O', 'A', 'R', 'D' | EOS,
    attribute_CYAN_OVER_BLACK,
    ZXSCREEN(0x50C6),
    '5', '.', ' ', 'D', 'E', 'F', 'I', 'N', 'E', ' ', 'K', 'E', 'Y', 'S' | EOS,
    0 // end marker
  };

  /** $EB78: messages_cannot_be_remodified */
  static const u8 messages_cannot_be_remodified[127] = {
    attribute_RED_OVER_BLACK,
    ZXSCREEN(0x484B),
    'C', 'H', 'A', 'S', 'E', ' ', ' ', 'H', '.', 'Q', '.' | EOS,
    (SINGLE_HEIGHT | attribute_BRIGHT_YELLOW_OVER_BLACK),
    ZXSCREEN(0x48C2),
    'P', 'L', 'E', 'A', 'S', 'E', ' ', 'N', 'O', 'T', 'E', ' ', 'C', 'O', 'N', 'T', 'R', 'O', 'L', ' ', 'O', 'P', 'T', 'I', 'O', 'N', 'S' | EOS,
    (SINGLE_HEIGHT | attribute_BRIGHT_YELLOW_OVER_BLACK),
    ZXSCREEN(0x48E5),
    'C', 'A', 'N', 'N', 'O', 'T', ' ', 'B', 'E', ' ', 'R', 'E', 'M', 'O', 'D', 'I', 'F', 'I', 'E', 'D', '.' | EOS,
    (SINGLE_HEIGHT | attribute_BRIGHT_CYAN_OVER_BLACK),
    ZXSCREEN(0x5041),
    'A', 'R', 'E', ' ', 'Y', 'O', 'U', ' ', 'H', 'A', 'P', 'P', 'Y', ' ', 'W', 'I', 'T', 'H', ' ', 'Y', 'O', 'U', 'R', ' ', 'C', 'H', 'O', 'I', 'C', 'E', '.' | EOS,
    0x07,
    ZXSCREEN(0x5085),
    'P', 'R', 'E', 'S', 'S', ' ', 'Y', 'E', 'S', '(', 'Y', ')', ' ', 'O', 'R', ' ', 'N', 'O', '(', 'N', ')' | EOS,
    0
  };

  /** $EE2B: cursor_joy_keydefs */
  static const u8 cursor_joy_keydefs[5] = {
    KEYDEF(zxkey_0),
    KEYDEF(zxkey_7),
    KEYDEF(zxkey_6),
    KEYDEF(zxkey_5),
    KEYDEF(zxkey_8)
  };
  // clang-format on

  int       A_keys;      /* active-high key bits from the 1-5 half-row (was A) */
  const u8 *HL_keydefs;  /* fixed joystick scheme to copy into temp_keydefs (was HL) */
  int       A_kempston;  /* Kempston-present flag destined for kempston_flag (was A) */
  int       B_stable;    /* Kempston check: identical reads still required (was B) */
  int       C_joyread;   /* first Kempston reading, compared against the rest (was C) */

  setup_interrupts(state);
  reset_music(state);

  clear_screen(state);
  menu_draw_strings(state, &messages_stop_the_tape[0]);

  /* $E90F stt_wait_for_keypress_loop: wait for any key down */
  do
    play_music_48k(state);
  while ((~state->speccy->in(state->speccy, port_BORDER_EAR_MIC) & 0x1F) == 0);

  /* $E91A stt_debounce_loop: wait for it to be released again */
  do
    play_music_48k(state);
  while (~state->speccy->in(state->speccy, port_BORDER_EAR_MIC) & 0x1F);

stt_clear_screen: /* $E925 */
  clear_screen(state);
  menu_draw_strings(state, &messages_input_methods[0]);

stt_keyscan_choice: /* $E92E */
  do
  {
    play_music_48k(state);
    A_keys = ~state->speccy->in(state->speccy, port_KEYBOARD_12345) & 0x1F;
  }
  while (A_keys == 0);

  if (A_keys & (1 << 0)) { /* $E93A: 1. SINCLAIR JOYSTICK */
    HL_keydefs = &sinclair_joy_keydefs[0];
    goto stt_copy_keydefs;
  }
  if (A_keys & (1 << 1)) { /* $E93D: 2. CURSOR JOYSTICK */
    HL_keydefs = &cursor_joy_keydefs[0];
    goto stt_copy_keydefs;
  }
  if (A_keys & (1 << 2)) /* $E940: 3. KEMPSTON JOYSTICK */
    goto stt_kempston_joystick;
  if (A_keys & (1 << 3)) /* $E943: 4. KEYBOARD */
    goto stt_keyboard;

  /* $E946: 5. DEFINE KEYS -- the unbranched fallthrough */
  redefine_keys_48k(state);
  goto stt_clear_screen;

stt_copy_keydefs: /* $E953 */
  memcpy(&state->temp_keydefs[0], HL_keydefs, 5);

stt_keyboard: /* $E95B */
  A_kempston = 0;

stt_do_define: /* $E95C */
  state->kempston_flag = A_kempston;
  memcpy(&state->keydefs[KEYDEF_QUIT], &state->temp_keydefs[5], 3);
  memcpy(&state->keydefs[KEYDEF_GEAR], &state->temp_keydefs[0], 5);

  /* Warn the player that they cannot return to this screen */
  clear_screen(state);
  menu_draw_strings(state, &messages_cannot_be_remodified[0]);

  /* $E979 stt_debounce_loop2: wait for the selection key to be released */
  do
    play_music_48k(state);
  while (~state->speccy->in(state->speccy, port_BORDER_EAR_MIC) & 0x1F);

  /* $E984 stt_confirm: Y accepts, N returns to the menu */
  for (;;)
  {
    play_music_48k(state);
    if (~state->speccy->in(state->speccy, port_KEYBOARD_POIUY) & (1 << 4))
      break; /* $E98E: Y */
    if (~state->speccy->in(state->speccy, port_KEYBOARD_SPACESYMSHFTMNB) & (1 << 3))
      goto stt_clear_screen; /* $E997: N */
  }

  /* $E99B stt_done */
  clear_screen(state);
  return;

stt_kempston_joystick: /* $E99F */
  B_stable   = 10;
  C_joyread  = state->speccy->in(state->speccy, port_KEMPSTON_JOYSTICK);
  do
  {
    /* An unstable reading means there is no interface fitted: redraw the menu */
    if (state->speccy->in(state->speccy, port_KEMPSTON_JOYSTICK) != C_joyread)
      goto stt_keyscan_choice;
    play_music_48k(state);
  }
  while (--B_stable > 0);

  A_kempston = 1;
  goto stt_do_define;
}

/**
 * $EBF7: Draw a NUL-terminated sequence of menu string records
 *
 * Calls menu_draw_string repeatedly, advancing through the record list, until a
 * zero byte is found at the start of the next record.
 *
 * In the Z80 version this is a tight three-instruction loop: CALL $EBFF; LD
 * A,(HL); AND A; RET Z; JR loop. C uses a do-while to preserve the Z80 "call
 * first, check after" ordering.
 *
 * \param[in] strings Pointer to the first menu string record. (was HL)
 *
 * Conv: Z80 loop uses JR and RET Z; C uses a do-while. Behaviour is identical:
 *       the terminator check follows each draw call.
 *
 * Conv: menu_draw_char writes straight into the screen memory the Z80 shared
 *       with the ULA, so it marks nothing dirty. One update_whole_playfield
 *       here pushes the finished screen to the host; without it the callers'
 *       menus never appear.
 */
void menu_draw_strings(chqstate_t *state, const u8 *strings)
{
  do
    strings = menu_draw_string(state, strings);
  while (*strings != 0);

  update_whole_playfield(state); /* Conv: added */
}

/**
 * $EBFF: menu_draw_string — draw one packed string record from the menu table.
 *
 * Reads a packed record from [HL_string]: one attribute byte (top bit =
 * double-height flag), a two-byte little-endian screen address, then ASCII
 * character bytes with bit 7 set on the last character. The double-height flag
 * is extracted from the attribute byte via RL C / EX AF,AF' / SRL C before the
 * character loop begins.
 *
 * The loop calls menu_draw_char for each character, passing screen and
 * attribute addresses as C pointers; the addresses are re-derived from the
 * updated pointers after each call.
 *
 * \param[in] HL_string Pointer to packed string record: attribute byte, screen
 *                      address lo, screen address hi, then character bytes (bit
 *                      7 set on the last character) (was HL).
 * \return              Pointer to the byte past the terminating character.
 */
const u8 *menu_draw_string(chqstate_t *state, const u8 *HL_string)
{
  u8   C_attribute; /* attribute byte; top bit is double-height flag (was C) */
  int  banked_carry; /* double-height flag saved across EX AF,AF' (was F') */
  u16  DE_scr;       /* ZX Spectrum screen address read from string (was DE) */
  u16  HL_attr;      /* ZX Spectrum attribute address derived from DE_scr (was HL) */
  int  A_ascii;     /* ASCII character code masked from string byte (was A) */
  u8  *DE_scr_ptr;   /* C pointer form of DE_scr for each character draw (was DE') */
  u8  *HL_attr_ptr;  /* C pointer form of HL_attr for each character draw (was HL') */

  C_attribute = *HL_string;
  /* top bit -> banked_carry, then stripped */
  banked_carry  = C_attribute >> 7;
  C_attribute  &= 0x7F;
  HL_string++;
  DE_scr     = wordat(HL_string);
  HL_string += 2;
  // PUSH HL_string

  /* $EC0B: Calculate attribute address from screen address */
  HL_attr = (0x5800 + ((DE_scr >> 3) & 0x0300)) | (DE_scr & 0xFF);
  /* EXX - Bank (shadow HL' = HL_attr, shadow DE' = DE_scr)
   * EX (SP),HL_string
   * PUSH DEdash, BCdash
   */
  do
  {
    A_ascii = *HL_string & 0x7F;
    /* PUSH HL_string
     * Conv: Z80 uses DE'/HL' directly as pointers; C converts between u16 address
     *       and u8* at each character step via ADDRTOSCREEN/ADDRTOATTRS/SCREENTOADDR
     */
    DE_scr_ptr  = ADDRTOSCREEN(DE_scr);
    HL_attr_ptr = ADDRTOATTRS(HL_attr);
    menu_draw_char(A_ascii,
                   banked_carry,
                   C_attribute,
                   DE_scr_ptr,
                   HL_attr_ptr,
                   &DE_scr_ptr,
                   &HL_attr_ptr);
    DE_scr  = SCREENTOADDR(DE_scr_ptr);
    HL_attr = ATTRSTOADDR(HL_attr_ptr);
    // POP HL_string
  }
  while ((*HL_string++ & EOS) == 0);
  /* EXX - Unbank
   * POP BC, DE, HL_string
   * EXX - Bank
   */

  return HL_string;
}

/**
 * $EC2C: Render one character into screen/attribute buffers
 *
 * Maps the ASCII character to a glyph index, then copies the 8×7 font data into
 * the screen buffer. A space advances both pointers by one column without
 * writing pixels. All other characters are routed through a range table to a
 * glyph index covering punctuation, digits and letters.
 *
 * Two rendering modes: double-height (rows duplicated across two attribute
 * rows, BRIGHT set on top row) and single-height (seven scanlines, one
 * attribute row). The mode is selected by [Fdash] (was the carry in F' from the
 * caller's EX AF,AF').
 *
 * The Z80 function operates on the banked shadow register set (F', C', DE',
 * HL') set up by the caller via EXX / EX AF,AF'. In C these are plain
 * parameters; the EXX / PUSH / POP sequences are collapsed to direct
 * assignments.
 *
 * Sister function: print_character ($FDA4, bank 3). The two are near-clones --
 * the same glyph ladder, the same 4-row/-2016/3-row double-height blit and the
 * same seven-row single-height blit. They are kept separate because they are
 * separate routines at separate addresses in separate banks. The differences
 * are plumbing only: print_character loops over a packed record and derives
 * its attribute address from D/E, where this one draws a single character and
 * takes the attribute address as a parameter. Fix bugs in both.
 *
 * \param[in]  A_char     ASCII character to draw (was A).
 * \param[in]  Fdash      Non-zero = single height; zero = double height
 *                        (was carry/F').
 * \param[in]  Cdash      Screen attribute byte (was C').
 * \param[in]  DEdash     Screen pixel address; one column is added on entry
 *                        (was DE').
 * \param[in]  HLdash     Screen attribute address (was HL').
 * \param[out] DEdash_out Updated screen pixel address after drawing (was DE').
 * \param[out] HLdash_out Updated screen attribute address after drawing
 *                        (was HL').
 */
static void menu_draw_char(int  A_char,
                           int  Fdash,
                           int  Cdash,
                           u8  *DEdash,
                           u8  *HLdash,
                           u8 **DEdash_out,
                           u8 **HLdash_out)
{
  int       C_glyphid;    /* glyph index into font array (was C) */
  const u8 *HL_font;      /* pointer to first row of current glyph in font (was HL) */
  u8       *DE_screen;    /* screen pixel write pointer (was DE) */
  int       row;          /* character row index; no Z80 equivalent (Conv: rolled loops) */
  u8       *HLdash_saved; /* attribute pointer saved before double-height row advance (was B') */

  A_char -= ' ';
  if (A_char == 0)
  {
    // Space
    *HLdash_out = HLdash + 1;
    *DEdash_out = DEdash + 1;
    return;
  }

  // Map ASCII to glyph IDs
  C_glyphid = 0x12;
  if (A_char >= ('A' - ' ')) goto mdc_have_ascii;
  C_glyphid = 0x0B;
  if (A_char >= ('0' - ' ')) goto mdc_have_ascii;
  C_glyphid = 0;
  A_char--;
  if (A_char == 0) goto mdc_have_glyph;
  C_glyphid++;
  A_char -= 7;
  if (A_char == 0) goto mdc_have_glyph;
  C_glyphid++;
  A_char--;
  if (A_char == 0) goto mdc_have_glyph;
  C_glyphid++;
  A_char -= 3;
  if (A_char == 0) goto mdc_have_glyph;
  C_glyphid++;
  goto mdc_have_glyph;

mdc_have_ascii:
  C_glyphid = A_char - C_glyphid;

mdc_have_glyph:
  HL_font = &font[C_glyphid * 7]; // add symbol for glyph height
  /* EXX
   * PUSH DEdash
   */
  /* Conv: $EC68-$EC6C EXX/PUSH DE/INC E/EXX/POP DE. The PUSH/POP pair keeps
   * the address as-was for the blit while the INC E advances only the copy the
   * caller sees next time round, so the glyph is drawn at DEdash and DEdash is
   * left one column on. Incrementing before taking DE_screen instead put every
   * glyph one column right of the attribute cell menu_draw_char colours below,
   * which left the last character of every word black on black. */
  DE_screen = DEdash;
  /* EXX
   * POP DE
   */
  DEdash++;
  if (!Fdash) { // checking banked carry here
    // double height
    for (row = 0; row < 4; row++) { // Conv: rolled
      *DE_screen = *HL_font;
      DE_screen += 256;
      *DE_screen = *HL_font++;
      DE_screen += 256;
    }
    /* $EC8B-$EC92: crosses 8-scanline group boundary. Conv: the literal Z80
     * does E += 0x1F, D -= 7 on the *register* DE (D0+7, E0+1 at this
     * point), landing on (D0, E0+32). The rolled loop above instead
     * advances DE_screen by 256 twice per font byte, so it is already 255
     * bytes further along (D0+8, E0) than the literal register state.
     * -2016 is the byte delta that lands this pointer on the same
     * (D0, E0+32) target; 0xF820 (65536-2016) is only equivalent to that
     * under 16-bit modular register arithmetic, not real pointer
     * arithmetic, so it must not be added directly to DE_screen. */
    DE_screen -= 2016;
    for (row = 0; row < 3; row++) { // Conv: rolled
      *DE_screen = *HL_font;
      DE_screen += 256;
      *DE_screen = *HL_font++;
      DE_screen += 256;
    }
    /* $ECA8-$ECA9: the font is seven rows, so a doubled glyph covers scanlines
     * 0..13 of the two character cells and leaves 14 and 15 spare. This clears
     * 14; 15 is left alone. Every glyph writes the same fourteen scanlines, so
     * nothing a previous glyph drew can survive in row 14 -- the write only
     * matters against whatever was on screen before the text was drawn. */
    *DE_screen = 0;
    /* EXX
     * Conv: $ECAB LD B,L saves only L' (column); C saves full pointer for simplicity
     */
    HLdash_saved  = HLdash;
    Cdash        |= ATTR_BRIGHT;
    *HLdash = Cdash; // set with bright set
    HLdash += 32; // move to next attr row
    Cdash        &= ~ATTR_BRIGHT; // set with bright clear
    *HLdash       = Cdash;
    HLdash        = HLdash_saved + 1;
    // EXX
  }
  else
  {
    // single height
    for (row = 0; row < 7; row++) { // Conv: rolled
      *DE_screen = *HL_font++;
      DE_screen += 256;
    }
    // EXX
    *HLdash++ = Cdash; // Set the screen attribute and advance
    // EXX
  }

  *HLdash_out = HLdash;
  *DEdash_out = DEdash;
}

/**
 * $ECDA: Zero the attribute and bitmap bytes of the playfield area
 *
 * Clears the lower two-thirds of the screen: 512 attribute bytes ($5900–$5AFF)
 * and 4096 bitmap bytes ($4800–$57FF). The Z80 primes HL at the start of each
 * block, writes zero via LD (HL),L (the low byte is 0 for both addresses), then
 * fills the rest with LDIR. Functionally identical to clear_playfield ($88E2)
 * but called from the 128K startup and menu paths rather than in-game reset.
 */
static void clear_screen(chqstate_t *state)
{
  memset(ADDRTOATTRS(SCREEN_PLAYFIELD_ATTRS_ADDR), 0,
         SCREEN_ATTRIBUTES_ROWBYTES * PLAYFIELD_HEIGHT / 8);
  memset(ADDRTOSCREEN(SCREEN_PLAYFIELD_BITMAP_ADDR), 0,
         SCREEN_BITMAP_ROWBYTES * PLAYFIELD_HEIGHT);
  update_whole_playfield_full_width(state); /* Conv: added -- full width so
                                            * the edge columns lose any
                                            * loading screen remnants */
}

/**
 * $ECF3: Redefine keys 48K
 *
 * Presents the key-redefinition menu and scans for eight consecutive key
 * presses. After each press, the keydef is recorded in temp_keydefs and its
 * name is drawn on screen at the current screen address. After all eight keys
 * are defined, the sequence is compared against shocked_keydefs; if they match,
 * test_mode is enabled and a confirmation screen is shown.
 */
static void redefine_keys_48k(chqstate_t *state)
{
  // clang-format off
  /** $EA52: messages_redefine_keys */
  static const u8 messages_redefine_keys[138] = {
    attribute_RED_OVER_BLACK,
    ZXSCREEN(0x4849),
    'R', 'E', 'D', 'E', 'F', 'I', 'N', 'E', ' ', ' ', 'K', 'E', 'Y', 'S' | EOS,
    (SINGLE_HEIGHT | attribute_BRIGHT_YELLOW_OVER_BLACK),  // was 0xC6
    ZXSCREEN(0x48C9),
    'G', 'E', 'A', 'R', '.', '.', '.', '.', '.', '.', '.', '.' | EOS,
    (SINGLE_HEIGHT | attribute_BRIGHT_YELLOW_OVER_BLACK),
    ZXSCREEN(0x48E9),
    'A', 'C', 'C', 'E', 'L', 'E', 'R', 'A', 'T', 'E', '.', '.' | EOS,
    (SINGLE_HEIGHT | attribute_BRIGHT_YELLOW_OVER_BLACK),
    ZXSCREEN(0x5009),
    'B', 'R', 'A', 'K', 'E', '.', '.', '.', '.', '.', '.', '.' | EOS,
    (SINGLE_HEIGHT | attribute_BRIGHT_YELLOW_OVER_BLACK),
    ZXSCREEN(0x5029),
    'L', 'E', 'F', 'T', '.', '.', '.', '.', '.', '.', '.', '.' | EOS,
    (SINGLE_HEIGHT | attribute_BRIGHT_YELLOW_OVER_BLACK),
    ZXSCREEN(0x5049),
    'R', 'I', 'G', 'H', 'T', '.', '.', '.', '.', '.', '.', '.' | EOS,
    (SINGLE_HEIGHT | attribute_BRIGHT_GREEN_OVER_BLACK),
    ZXSCREEN(0x5089),
    'Q', 'U', 'I', 'T', '.', '.', '.', '.', '.', '.', '.', '.' | EOS,
    (SINGLE_HEIGHT | attribute_BRIGHT_GREEN_OVER_BLACK),
    ZXSCREEN(0x50A9),
    'P', 'A', 'U', 'S', 'E', '.', '.', '.', '.', '.', '.', '.' | EOS,
    (SINGLE_HEIGHT | attribute_BRIGHT_GREEN_OVER_BLACK),
    ZXSCREEN(0x50C9),
    'T', 'U', 'R', 'B', 'O', '.', '.', '.', '.', '.', '.', '.' | EOS,
    0 // end marker
  };

  /** $EAE1: messages_test_mode */
  static const u8 messages_test_mode[151] = {
    (SINGLE_HEIGHT | attribute_BRIGHT_BLUE_OVER_BLACK),
    ZXSCREEN(SCREEN_START_ADDRESS),
    'T', 'E', 'S', 'T' | EOS,
    attribute_RED_OVER_BLACK,
    ZXSCREEN(0x4824),
    'C', 'H', 'A', 'S', 'E', ' ', 'H', '.', 'Q', '.', ' ', ' ', ' ', ' ', ' ', 'T', 'E', 'S', 'T', ' ', 'M', 'O', 'D', 'E' | EOS,
    (SINGLE_HEIGHT | attribute_BRIGHT_CYAN_OVER_BLACK),
    ZXSCREEN(0x5000),
    'I', 'N', ' ', 'G', 'A', 'M', 'E', '.', '.', '.' | EOS,
    (SINGLE_HEIGHT | attribute_BRIGHT_GREEN_OVER_BLACK),
    ZXSCREEN(0x5041),
    'P', 'R', 'E', 'S', 'S', ' ', '1', '.', '.', '.', '.', '.', '.', '.', ' ', 'R', 'E', 'S', 'T', 'A', 'R', 'T', ' ', 'L', 'E', 'V', 'E', 'L', '.' | EOS,
    (SINGLE_HEIGHT | attribute_BRIGHT_GREEN_OVER_BLACK),
    ZXSCREEN(0x5067),
    '2', '.', '.', '.', '.', '.', '.', '.', ' ', 'N', 'E', 'X', 'T', ' ', 'L', 'E', 'V', 'E', 'L', '.' | EOS,
    (SINGLE_HEIGHT | attribute_BRIGHT_GREEN_OVER_BLACK),
    ZXSCREEN(0x5087),
    '3', '.', '.', '.', '.', '.', '.', '.', ' ', 'E', 'N', 'D', ' ', 'S', 'C', 'R', 'E', 'E', 'N', '.' | EOS,
    (SINGLE_HEIGHT | attribute_BRIGHT_GREEN_OVER_BLACK),
    ZXSCREEN(0x50A7),
    '4', '.', '.', '.', '.', '.', '.', '.', ' ', 'E', 'X', 'T', 'R', 'A', ' ', 'C', 'R', 'E', 'D', 'I', 'T', '.' | EOS,
    0
  };

  /** $EE30: shocked_keydefs */
  static const u8 shocked_keydefs[8] = {
    KEYDEF(zxkey_S),
    KEYDEF(zxkey_H),
    KEYDEF(zxkey_O),
    KEYDEF(zxkey_C),
    KEYDEF(zxkey_K),
    KEYDEF(zxkey_E),
    KEYDEF(zxkey_D),
    KEYDEF(zxkey_ENTER)
  };
  // clang-format on

  u16       DE_scr;       /* current screen address for key-name drawing (was DE) */
  int       B_iterations; /* outer loop: 8 keys to define; inner: 20 music ticks to wait (was B) */
  int       C_index;      /* index into temp_keydefs for the current key being defined (was C) */
  const u8 *DE_shocked;   /* pointer walking shocked_keydefs[] during the cheat check (was DE) */
  const u8 *HL_keydefs;   /* pointer walking state->temp_keydefs[] during the cheat check (was HL) */

  for (;;)
  {
    clear_screen(state);

    menu_draw_strings(state, &messages_redefine_keys[0]);

    DE_scr       = 0x48D6;
    B_iterations = 8;
    C_index      = 1;
    do
    {
      do
      {
        // PUSH HL,DE,BC
        play_music_48k(state);
        // POP BC,DE,HL

        // Wait for the keyboard to clear
      }
      while (~state->speccy->in(state->speccy, port_BORDER_EAR_MIC) & 0x1F);

      DE_scr = define_a_key(state, B_iterations, C_index, DE_scr);
      C_index++;
      // HL++; might be stray code
    }
    while (--B_iterations > 0);

    // All keys are now defined
    B_iterations = 20;
    do
    {
      // PUSH BC
      play_music_48k(state);
      // POP BC
    }
    while (--B_iterations > 0);

    // Test if keys are "SHOCKED<ENTER>"
    B_iterations = 8;
    DE_shocked   = &shocked_keydefs[0];
    HL_keydefs   = &state->temp_keydefs[0];
    do
    {
      if (*DE_shocked++ != *HL_keydefs++)
        return;
    }
    while (--B_iterations > 0);

    // Matched: Show the test mode screen
    state->test_mode = 1;
    clear_screen(state);
    menu_draw_strings(state, &messages_test_mode[0]);

    // Wait for any key
    for (;;)
    {
      play_music_48k(state);
      if (~state->speccy->in(state->speccy, port_BORDER_EAR_MIC) & 0x1F)
        break;
    }
  }
}

/**
 * $ED4D: Scan for a key press during key redefinition
 *
 * Scans all eight keyboard half-rows by iterating through IN port high bytes
 * ($FE, $FD, $FB, $F7, $EF, $DF, $BF, $7F). For each row, inverts the five key
 * bits from the IN result. If exactly one bit is set (unique key press), shifts
 * the bit out to identify the key column, then packs the row and column into
 * [D_keydef_out] in the same kkkkkhhh form as the KEYDEF() macro, so the result
 * can be stored straight into temp_keydefs[] and later fed to keyscan_inner.
 *
 * [D_keydef_out] stays $FF when no single key was identified: either no key was
 * down at all, or two half-rows were active, or two keys in one half-row were.
 * define_a_key distinguishes those cases from a real keydef by testing for $FF.
 *
 * \param[out] D_keydef_out Receives the packed keydef: bits 7..3 = key column
 *                          (0..4), bits 2..0 = keyboard half-row (0..7); $FF if
 *                          no single key was identified. (was D)
 * \return                  Non-zero when the scan was ambiguous -- two
 *                          half-rows active, or two keys in one half-row -- in
 *                          which case [D_keydef_out] is not meaningful. Zero
 *                          when at most one key was identified.
 */
static u8 redefine_keyscan(chqstate_t *state, u8 *D_keydef_out)
{
  int carry;       /* carry from SRL/RLC operations (carry) */
  u8  D_keydef;    /* packed keydef being built; $FF until a half-row goes active (was D) */
  u8  E_keyandrow; /* packed key+row seed; decremented once per half-row (was E) */
  u8  B_port_hi;   /* high byte of keyboard IN port; shifted through all eight row addresses (was B) */
  int C_port_lo;   /* low byte of keyboard IN port: constant $FE (was C) */
  int A_keys;      /* active key bits from IN: inverted and masked to five bits (was A) */
  u8  H_keys;      /* copy of A_keys; shifted right to find the set bit column (was H) */
  u8  A_keydef;    /* candidate keydef: E_keyandrow less 8 per SRL until the set bit falls out (was A) */

  carry = 0;

  D_keydef = 0xFF;
  /* $2F is one step above the highest keydef the scan can produce: key column 5
   * in bits 7..3, half-row 7 in bits 2..0. The scan starts at half-row 7
   * because B = $FE selects it, and the SUB $08 below always runs at least
   * once, so the first key of the first row lands on column 4 -- the highest
   * column keyscan_inner accepts. */
  E_keyandrow = 0x2F;
  B_port_hi   = 0xFE;
  C_port_lo   = 0xFE;

  do
  {
    A_keys = ~state->speccy->in(state->speccy, (B_port_hi << 8) | C_port_lo) & 0x1F;
    if (A_keys)
    {
      /* $ED5A/$ED5B: D is $FF only while no earlier half-row was active, so
       * this rejects a press spanning two half-rows. */
      D_keydef++;
      if (D_keydef)
        goto rk_pressed;

      H_keys   = A_keys;
      A_keydef = E_keyandrow;
      do
      {
        A_keydef -= 8;
        SRL(H_keys);
      }
      while (!carry); // Conv: fixed -- JR NC loops while carry clear
      if (H_keys)
        goto rk_pressed; // Conv: fixed -- RET NZ tests H (bits remaining) after
                         // the shift, not A (the row/column accumulator)

      D_keydef = A_keydef;
    }
    E_keyandrow--;
    RLC(B_port_hi);
  }
  while (carry);

  *D_keydef_out = D_keydef;
  return 0; // No keys were pressed

rk_pressed: /* $ED5B, $ED64 */
  /* Conv: both early RETs leave D as-is; the caller retries while any key is
   * held, so the partial value is never consumed as a keydef. */
  *D_keydef_out = D_keydef;
  return 1;
}

/**
 * $ED6D: Define a single key
 *
 * Waits for an unambiguous key press, checks the keydef has not
 * already been assigned, records it in temp_keydefs[C_index - 1], looks up
 * the key name from key_names[], draws it on screen at [DE_screen] and
 * advances the screen address to the next row. If [B_index] == 4 (the
 * mid-point of the list) an extra row skip is inserted.
 *
 * \param[in] B_index   Position in the eight-key list (1..8); 4 triggers extra
 *                      gap. (was B)
 * \param[in] C_index   1-based index of the key being defined; stored at
 *                      temp_keydefs[C_index - 1]. (was C)
 * \param[in] DE_screen Z80 screen address at which the key name is drawn.
 *                      (was DE)
 * \return              Updated screen address after the drawn key name.
 */
static int define_a_key(chqstate_t *state,
                        int         B_index,
                        int         C_index,
                        int         DE_screen)
{
  // clang-format off
  /** $EDD6: key_names */
  static const u8 key_names[10 * 8] =
    "B N M SYSP"
    "H J K L EN"
    "Y U I O P "
    "6 7 8 9 0 "
    "5 4 3 2 1 "
    "T R E W Q "
    "G F D S A "
    "V C X Z CP";
  // clang-format on

  int       carry;         /* carry from SRL in redefine_keyscan (not used directly here) (carry) */
  u8        D_keydef;      /* keydef byte returned by redefine_keyscan: kkkkkrrr (was D) */
  u8       *HL_tmpkeys;    /* pointer walking temp_keydefs[] to check for duplicate assignments (was HL) */
  const u8 *HL_keynames;   /* pointer into key_names[] for the matched key's display string (was HL) */
  int       B_iterations;  /* duplicate-check loop counter: C_index−1 already-defined slots (was B) */
  int       A_keydef;      /* copy of D_keydef for comparison and storage (was A) */

  // PUSH DE_screen,BC -- index
dak_loop1:
  do
  {
    do
    {
      play_music_48k(state);
      carry = redefine_keyscan(state, &D_keydef);
    }
    while (carry);
    D_keydef++;
  }
  while (D_keydef == 0);
  D_keydef--;
  A_keydef = D_keydef;
  /* POP BC -- get C_index back
   * PUSH BC -- save index in C_index
   */
  HL_tmpkeys   = &state->temp_keydefs[0];
  B_iterations = C_index - 1;
  // Checking for existing uses of that key
  if (B_iterations)
    do
    {
      if (A_keydef == *HL_tmpkeys)
        goto dak_loop1; // Already used - try again
      HL_tmpkeys++;
    }
    while (--B_iterations > 0);
  /* POP BC -- get C_index back
   * PUSH BC -- retrieve index
   */
  // Conv: $ED8D LD HL,$EE37 is one byte before temp_keydefs; ADD HL,BC then
  // makes the store 1-indexed off that base, i.e. temp_keydefs[C_index - 1].
  state->temp_keydefs[C_index - 1] = A_keydef;
  HL_keynames = &key_names[(A_keydef & 7) * 10 + (A_keydef >> 3) * 2]; // row + key
  /* POP BC,DE
   * PUSH BC,DE
   */
  state->messages_key_string[0] = 0xC7; // Conv: $EADC is a fixed $C7 in the original; set here as nothing initialises it
  setwordat(&state->messages_key_string[1], DE_screen);
  state->messages_key_string[3] = *HL_keynames++;
  state->messages_key_string[4] = *HL_keynames | EOS;
  menu_draw_string(state, &state->messages_key_string[0]);
  // POP DE
  DE_screen = dak_move_down(DE_screen);
  // POP BC
  if (B_index == 4)
    DE_screen = dak_move_down(DE_screen);
  return DE_screen;
}

/**
 * $EDCC: DAK move down
 *
 * Advances a Z80 screen address by one character row: adds 32 to the low
 * byte (next column group), then adds 8 to the high byte (next pixel row
 * within the character cell) only if that addition overflowed -- i.e. only
 * once every 8 columns, when the low byte wraps back round. Used by
 * define_a_key to step the screen cursor between key-name slots.
 *
 * \param[in] DE_screen Z80 screen address (D = high byte, E = low byte).
 * \return              Screen address of the next character row.
 *
 * Conv: the D increment is conditional, not automatic -- the Z80's `RET NC`
 *       at $EDD0 only takes that step when the E+=32 addition overflows
 *       (JR NC / RET NC = skip on no-carry, so D increments only on carry).
 */
static u16 dak_move_down(int DE_screen)
{
  int E_sum; /* E + 32 before truncation, to test for overflow (was A) */
  int carry; /* carry out of the E += 32 addition (carry) */
  u8  E;     /* low byte of DE_screen: byte column offset + 32 (was E) */
  u8  D;     /* high byte of DE_screen: pixel row within third (was D) */

  E_sum = (DE_screen & 0xFF) + 32;
  carry = E_sum > 0xFF;
  E     = (u8) E_sum;

  D = (u8) (DE_screen >> 8);
  if (carry)
    D += 8;

  return (u16) ((D << 8) | E);
}

/**
 * $EE40: Configure the Z80 mode-2 interrupt vector table
 *
 * Fills the 257-byte interrupt vector table at $FD00–$FDFF with $FE (so every
 * vector points to $FEFE), then writes a JP $EF19 at $FEFE and sets I=$FD and
 * IM 2. Under mode 2 all interrupts are routed through $EF19, the ISR itself
 * (not modelled in C — see the 128K setup_im2_interrupt_table stub for the
 * equivalent 128K case).
 *
 * Conv: Z80 interrupt wiring has no equivalent in C; SDL delivers events on its
 *       own thread. This function is a no-op in the C port.
 */
static void setup_interrupts(chqstate_t *state)
{
  /* Conv: no equivalent in C — SDL owns interrupt delivery */
  NOT_USED(state);
}

/**
 * $EE5E: Reset music playback to the start of the pattern list
 *
 * Clears the three SM operands that carry music state across frames
 * (drum_active, extra_delay, started), then falls through to the np_start_at_hl
 * entry point of next_pattern_at_addr with HL = $F0FE (the start of the music
 * pattern table).
 *
 * Conv: Z80 writes directly to SM operands at $EF0E, $EF01 and $EEA3; C writes
 *       to the equivalent state fields.
 *
 * Conv: Z80 JP $EE78 is a tail call to np_start_at_hl; C calls
 *       next_pattern_at_addr.
 */
static void reset_music(chqstate_t *state)
{
  state->music.drum_active = 0;
  state->music.extra_delay = 0;
  state->music.started     = 0;
  next_pattern_at_addr(state, &music_patterns[0]);
}

/**
 * $EE6E: Advance the music to the next pattern when the repeat count expires
 *
 * Decrements the SM repeat counter at $EE6F (pattern_repeats) and returns
 * immediately if repeats remain. When the counter reaches zero the function
 * falls through to np_next → np_start_at_hl to load the address of the next
 * pattern and start it.
 *
 * Conv: Z80 SM counter at $EE6F → state->music.pattern_repeats.
 *
 * Conv: Z80 falls through via jp-less control flow; C calls
 *       next_pattern_at_addr.
 */
static void next_pattern(chqstate_t *state)
{
  if (--state->music.pattern_repeats)
    return;
  next_pattern_at_addr(state, state->music.pattern_addr); /* $EE75–$EE78 np_next */
}

/**
 * $EE78: Load the next music pattern header and start it (np_start_at_hl)
 *
 * Reads the repeat-count byte at [HL_pataddr]; if it is $FF (end of the
 * pattern list) restarts from the pattern-list address embedded at that
 * point instead. Otherwise stores the repeat count and pattern pointer,
 * looks up the pattern's music data start via its offset byte, and primes
 * the note-delay fields ready for playback.
 *
 * \param[in] HL_pataddr Pointer into music_patterns[] to read the next pattern
 *                       header from. (was HL)
 */
static void next_pattern_at_addr(chqstate_t *state, const u8 *HL_pataddr)
{
  int       A_n_repeats; /* was A */
  int       C_offset;    /* was C */
  const u8 *HL_data;     /* was HL */

  for (;;)
  {
    A_n_repeats = *HL_pataddr++;
    if (A_n_repeats != 0xFF)
    {
      // not end of pattern(s)
      state->music.pattern_repeats = A_n_repeats;
      C_offset                     = *HL_pataddr++;
      state->music.pattern_addr    = HL_pataddr;

      // Calculate address of music data
      HL_data                        = &music_data[C_offset];
      state->music.note_delay_reload = state->music.note_delay = *HL_data++;
      state->music.pattern_start_ptr                           = HL_data;
      return;
    }
    else
    {
      // Restart
      HL_pataddr = &music_patterns[wordat(HL_pataddr) - 0xF0FE];
    }
  }
}

/**
 * $EE9E: Play music 48K
 *
 * Per-tick music driver for 48K hardware. Either initialises playback on the
 * first call or decrements the note delay counter. When the delay expires,
 * reads the next byte from the pattern stream; a zero byte advances to the
 * next pattern. Bytes with bit 6 set carry a one-tick extra delay flag. The
 * lower three bits select the instrument: 0 = silence, 1 = playdrum_2, 2 =
 * playdrum_1, 3 = noise. After dispatch, handles the extra-delay tick and
 * optionally continues drum playback.
 *
 * Conv: the Z80 ends every path at $EF13 pm_wait_for_interrupt, spinning until
 *       the 50Hz interrupt fires, which is what paces one call to one frame.
 *       The C port has no interrupt to spin on, so the whole function is
 *       bracketed by a stamp/sleep of MUSIC_TICK_48K_TSTATES instead. Without
 *       it a tick that plays no drum costs nothing, and the callers -- which
 *       poll the keyboard around play_music_48k and never sleep themselves --
 *       spin the game thread flat out with no audio and no frames.
 *
 * Conv: a tick that does play a drum has already logged the sample's output
 *       time via playdrum_go, so the sleep below only covers the remainder, if
 *       any.
 */
static void play_music_48k(chqstate_t *state)
{
  int       A_delay;      /* note_delay decremented each tick; zero triggers next note (was A) */
  const u8 *HL;           /* pointer walking the current music pattern byte stream (was HL) */
  int       A;            /* raw pattern byte minus 1; zero means end-of-pattern sentinel (was A) */
  int       D;            /* copy of adjusted pattern byte; upper bits = pitch param, lower = instrument (was D) */
  int       B_instrument; /* instrument index: lower three bits of D (was B) */
  int       A_param;      /* pitch/parameter value: upper five bits of D, passed to instrument handler (was A) */

  /* Conv: every caller is an unbounded 48K menu poll loop (stop_the_tape_48k,
   * redefine_keys_48k, define_a_key) which paces itself solely by calling
   * here. The host quit check therefore lives in the shared tick rather than
   * being repeated at each of those loops. */
  CHECK_HOST_QUIT(state);

  state->speccy->stamp(state->speccy);

  if (state->music.started == 0)
  {
    state->music.started = 1;
    goto pm_reset_pattern;
  }

  // Count down to the next note; anything but zero means keep holding this one.
  A_delay = state->music.note_delay - 1;
  if (A_delay)
  {
    state->music.note_delay = A_delay;
  }
  else
  {
    state->music.note_delay = state->music.note_delay_reload;
    HL                      = state->music.data_ptr;

    /* Fetch a byte of the form 0bdaaaaiii (d is delay bit, aaaa is
     * argument, iii is instrument index)
     */
    for (;;)
    {
      A = *HL - 1;
      if (A)
        break;

      next_pattern(state);

pm_reset_pattern:
      HL                    = state->music.pattern_start_ptr;
      state->music.data_ptr = HL; // not required
    }

    //pm_continue_pattern:
    state->music.data_ptr = ++HL;
    /* Conv: $EED7 BIT 7,A tests the bit, so the byte $80 itself qualifies;
     * "> NOTE_XDELAY_FLAG" excluded it. */
    if (++A & NOTE_XDELAY_FLAG)
    {
      // A byte of the form 0b1aaaaiii (1 is delay bit)
      A &= ~NOTE_XDELAY_FLAG;
      // EX AF,AF' bank
      state->music.note_delay  = 1;
      state->music.extra_delay = 1;
      // EX AF,AF' unbank
    }

    D            = A;
    B_instrument = D & NOTE_INST_MASK;
    if (B_instrument)
    {
      A_param = D >> 3; // general parameter
      /* $EEF4-$EEFD: instruments 1-3 are JPs, not CALLs. Each routine
       * rejoins at pm_wait_for_interrupt ($EF13), so it skips the extra
       * delay and drum resume steps. Instruments 4-7 match no case and fall
       * through to those steps, as pm_zero_or_456 ($EF00) does. */
      switch (B_instrument)
      {
      case NOTE_DRUM2_VAL: playdrum_2(state, A_param); goto pm_wait_for_interrupt;
      case NOTE_DRUM1_VAL: playdrum_1(state, A_param); goto pm_wait_for_interrupt;
      case NOTE_NOISE_VAL: play_noise(state, A_param); goto pm_wait_for_interrupt;
      }
    }
  }

  if (state->music.extra_delay)
  {
    state->music.note_delay--;
    state->music.extra_delay--;
  }

  if (state->music.drum_active == 1)
  {
    /* $EF10: JP Z,$EF38 — resume a drum sample suspended by an interrupt,
     * with position and length still banked in HL'/D'. */
    playdrum_bank_go(state,
                     state->music.drum_resume_length,
                     state->music.drum_resume_ptr);
  }

pm_wait_for_interrupt: /* $EF13 */
  state->speccy->sleep(state->speccy, MUSIC_TICK_48K_TSTATES);
}

/**
 * $EF22: Playdrum 2
 *
 * Starts playback of drum sample 2 (108 bytes). Falls through to
 * playdrum_start.
 *
 * \param[in] A_speed Playback speed: inner loop count per sample byte. (was A)
 */
static void playdrum_2(chqstate_t *state, int A_speed)
{
  playdrum_start(state, A_speed, 108, &state->music.drum2[0]); /* tail call */
}

/**
 * $EF29: Playdrum 1
 *
 * Starts playback of drum sample 1 (252 bytes). Falls through to
 * playdrum_start.
 *
 * \param[in] A_speed Playback speed: inner loop count per sample byte. (was A)
 */
static void playdrum_1(chqstate_t *state, int A_speed)
{
  playdrum_start(state, A_speed, 252, &state->music.drum1[0]); /* was FALLTHROUGH */
}

/**
 * $EF2E: Playdrum start
 *
 * Records the drum speed and marks the drum as active, then falls through to
 * playdrum_bank_go to begin sample output.
 *
 * \param[in] A_speed  Inner loop count per sample byte; controls playback rate.
 *                     (was A)
 * \param[in] D_length Total number of sample bytes to output. (was D)
 * \param[in] HL_data  Pointer to the start of the drum sample data. (was HL)
 */
static void playdrum_start(chqstate_t *state,
                           int         A_speed,
                           int         D_length,
                           u8         *HL_data)
{
  state->music.drum_speed  = A_speed;
  state->music.drum_active = 1;
  playdrum_bank_go(state, D_length, HL_data); /* was FALLTHROUGH */
}

/**
 * $EF38: Playdrum bank go
 *
 * EXX entry point that banks the sample pointer and length into shadow
 * registers before calling playdrum_go. In the Z80, EXX swaps BC/DE/HL with the
 * shadow set; the C port passes the values directly.
 *
 * \param[in] Ddash_length Sample length in bytes, held in D' after EXX.
 *                         (was D')
 * \param[in] HLdash_data  Pointer to sample data, held in HL' after EXX.
 *                         (was HL')
 *
 * Conv: Z80 EXX banks the arguments into shadow registers; C passes them
 *       directly to playdrum_go, which uses the same parameter names.
 */
static void playdrum_bank_go(chqstate_t *state,
                             int         Ddash_length,
                             u8         *HLdash_data)
{
  /* EXX */
  playdrum_go(state, Ddash_length, HLdash_data);
}

/**
 * $EF39: Playdrum go
 *
 * Outputs a PCM drum sample byte-by-byte to the speaker port. For each sample
 * byte, an inner loop runs drum_speed iterations; each iteration writes bit 7
 * of the current sample byte to the EAR bit of port_BORDER_EAR_MIC, then
 * rotates the sample byte left in-place (RLC) so successive iterations output
 * successive bits — 1-bit PCM at drum_speed bits per byte. When all
 * [D_length] bytes have been output, drum_active is cleared.
 *
 * \param[in] D_length Number of sample bytes remaining to output. (was D)
 * \param[in] HL_data  Pointer to the next sample byte in state->music.drum1[]
 *                     or state->music.drum2[]. (was HL)
 *
 * Conv: the Z80 uses RLC (HL) to walk bit 7 through all 8 bit positions across
 *       8 iterations -- the byte doubles as its own iteration counter, no
 *       separate bit-index register needed. This rotation mutates the sample
 *       data in place (only a full 8-bit rotation restores it), so the drum
 *       samples live in state as mutable copies of
 *       drum1_template/drum2_template.
 *
 * Conv: the inter-OUT delay code is modelled as speccy->logtime so the host can
 *       reconstruct the bit timing.
 *
 * Conv: the Z80 polls the interrupt flag after each byte ($EF4E) and returns
 *       when the 50Hz interrupt has fired, leaving HL'/D' for play_music_48k
 *       to resume from on its next tick. Drum 1 at speed 8 takes about 2.3
 *       frames, so this matters: playing it to completion in one call
 *       stretched that tick and every note after it. The C port has no
 *       interrupt, so it yields once it has spent a frame's worth of
 *       T-states, saving position in drum_resume_ptr/drum_resume_length.
 *       ponytail: the budget is the whole frame; the few hundred T-states the
 *       music tick and its caller spend first are not deducted.
 */
static void playdrum_go(chqstate_t *state, int D_length, u8 *HL_data)
{
  int carry;            /* carry flag used by RLC (carry) */
  int frame_tstates;    /* T-states spent so far this call (was N/A) */
  int Bdash_iterations; /* inner loop counter: drum_speed ticks per sample byte (was B') */
  int A;                /* speaker output level: port_MASK_EAR or 0 based on sample bit 7 (was A) */

  carry         = 0;
  frame_tstates = 0;
  for (;;)
  {
    Bdash_iterations = state->music.drum_speed; // aka speed
    do
    {
      A = port_MASK_EAR; // speaker bit
      // NOP
      if ((*HL_data & (1 << 7)) == 0)
        A = 0;
      state->speccy->out(state->speccy, port_BORDER_EAR_MIC, A);
      RLC(*HL_data); /* rotate sample byte in place */
      /* inter-bit cost: 7+4+12+12+15+13 with JR NZ taken (bit set),
       * 7+4+12+7+8+15+13 with RES 4,A (bit clear); out() bills the OUT's
       * own 11 */
      state->speccy->logtime(state->speccy, A ? 63 : 66);
      frame_tstates += (A ? 63 : 66) + 11;
    }
    while (--Bdash_iterations > 0);
    HL_data++;
    /* inter-byte cost 6+4+7+13+4+10+7, less the DJNZ not-taken saving */
    state->speccy->logtime(state->speccy, 46);
    frame_tstates += 46;
    if (--D_length == 0)
      goto pd_end_of_sample;
    if (frame_tstates >= MUSIC_TICK_48K_TSTATES)
      break; /* $EF4E-$EF52: the interrupt flag is set */
  }
  // EXX unbank
  state->music.drum_resume_ptr    = HL_data;
  state->music.drum_resume_length = D_length;
  return;

pd_end_of_sample:
  state->music.drum_active = 0;
}

/**
 * $F0C6: Play a noise burst
 *
 * Generates a noise burst on the speaker by running an LFSR-like update on the
 * two-byte rng_seed, then toggling the EAR/MIC outputs whenever bit 4 of the
 * result is set. The outer loop runs E_duration ticks; each tick iterates an
 * inner loop of 50 noise steps. On each step the seed bytes are updated and
 * rotated, and if bit 4 fires, two timed pulses are written to
 * port_BORDER_EAR_MIC: first high after (24 − E_duration) delay iterations,
 * then low after E_duration iterations.
 *
 * \param[in] A_param Noise duration: outer loop count and pulse timing (was A).
 *
 * Conv: Z80 drives the border port via OUT ($FE); C issues the equivalent write
 *       via speccy->out and models the delay loops as speccy->logtime so the
 *       host can reconstruct the pulse timing.
 */
void play_noise(chqstate_t *state, int A_param)
{
  int carry;      /* carry from RLC/RRC operations on seed bytes (carry) */
  int E_duration; /* outer loop count and pulse high/low timing parameter (was E) */
  int D_inner;    /* inner loop count: 50 noise steps per tick (was D) */
  u8 *seed;       /* pointer into rng_seed[]: walked for each LFSR step (was HL) */
  int B;          /* intermediate seed byte read during LFSR update (was B) */
  u8  A;          /* LFSR result byte; bit 4 gates the speaker pulse (was A) */

  carry = 0;

  E_duration = A_param; // duration counter
  do
  {
    D_inner = 50;
    do
    {
      // Note that this is a different order of operations than in rng().
      seed   = &state->rng_seed[0];
      *seed += 3;
      B      = *seed++;
      A      = *seed - 141;
      *seed  = A;
      A     += B;
      seed++;
      RLC(A);
      RRC(*seed);
      A     += *seed;
      *seed  = A;
      /* $F0C9: LFSR step through rng_seed + AND $10 (127 T-states:
       * 10+7+7+7+6+33+7+6+4+15+7+7+7) */
      state->speccy->logtime(state->speccy, 127);
      if (A & (1 << 4))
      {
        /* $F0DE: JR Z not taken; LD A,$18; SUB E; LD B,A (7+7+4+4) + DJNZ */
        state->speccy->logtime(state->speccy,
                               22 + DJNZ_LOOP_TSTATES(24 - E_duration));
        /* $F0E6: LD A,$18 (7) */
        state->speccy->logtime(state->speccy, 7);
        state->speccy->out(state->speccy,
                           port_BORDER_EAR_MIC,
                           port_MASK_EAR | port_MASK_MIC);
        /* $F0EA: LD B,E; DJNZ; XOR A (4 + loop + 4) */
        state->speccy->logtime(state->speccy,
                               8 + DJNZ_LOOP_TSTATES(E_duration));
        state->speccy->out(state->speccy, port_BORDER_EAR_MIC, 0);

        /* $F0F0-$F0F1: DEC D; JR NZ taken (4+12) */
        state->speccy->logtime(state->speccy, 16);
      }
      else
      {
        /* $F0DE: JR Z taken; DEC D; JR NZ (12+4+12) */
        state->speccy->logtime(state->speccy, 28);
      }
    }
    while (--D_inner > 0);
  }
  while (--E_duration > 0);
}

// $F220 - load_stage_128k - merged into load_stage

/**
 * $F251: Initialise the police siren AY sound effect
 *
 * Presets the AY-3-8912 register soft copies for the alternating police siren
 * tone: channel A fine pitch 140, channel A volume 14, channel B volume 12.
 * Seeds the rotating siren pattern and enables the siren flag.
 *
 * Conv: Z80 writes only the fine (low) byte of channel A pitch to $A213; C
 *       assigns the full ay_chan_a_pitch register. The Z80 stores the siren
 *       pattern to a self-modifying 'LD B,n' operand at $8066 ($F271 before
 *       relocation); C stores to state->siren_pattern.
 */
static void start_siren_128k(chqstate_t *state)
{
  state->ay_regs.chan_a_pitch = 140; /* Conv: full register; Z80 wrote low byte only */
  state->ay_regs.chan_a_vol   = 14;
  state->ay_regs.chan_b_vol   = 12;

  state->siren_pattern = 0xAA;
  state->siren_enabled = 0xAA;
}

/**
 * $F269: Advance the police siren pitch and write AY registers
 *
 * Each frame, rotates the alternating siren pattern left (RLC) to produce a
 * carry that selects the direction: carry clear → decrease pitch by 3; carry
 * set → increase pitch by 3. If the new pitch stays within the 90–139 range the
 * pattern is not updated; if it leaves the range the new pattern is committed
 * and the pitch is clamped. Writes the updated fine pitch to channels A and B
 * (B is 4 below A) and flushes all AY registers.
 *
 * Conv: Z80 stores the updated pattern to a self-modifying 'LD B,n' operand at
 *       $8066; C stores to state->siren_pattern. The EX AF,AF' pair at
 *       $F285/$F28A that preserves the new pitch across the SM write is
 *       unnecessary in C (locals are not affected by the write).
 */
static void play_siren_sfx_128k(chqstate_t *state)
{
  int carry;   /* carry flag; set/cleared by RLC (carry) */
  u8  pitch;   /* channel A fine pitch, adjusted each frame (was A) */
  u8  pattern; /* alternating siren pattern; rotated left each frame (was B) */

  carry = 0;

  if (state->siren_enabled == 0)
    return;

  pitch   = state->ay_regs.chan_a_pitch & 0xFF;
  pattern = state->siren_pattern;
  RLC(pattern);
  if (!carry)
  {
    /* Decreasing */
    pitch -= 3;
    if (pitch >= 90)
      goto set_regs;
  }
  else
  {
    /* Increasing */
    pitch += 3;
    if (pitch < 140)
      goto set_regs;
  }

  /* Arrive here if new fine pitch is outside of 90..139. */
  state->siren_pattern = pattern;

set_regs:
  // Arrive here if new fine pitch is 90..139.
  state->ay_regs.chan_a_pitch = (state->ay_regs.chan_a_pitch & 0xFF00) | pitch;
  state->ay_regs.chan_b_pitch = (state->ay_regs.chan_b_pitch & 0xFF00) | (pitch - 4);
  state->ay_regs.mixer &= AY_MIXER_MASK & ~(AY_MIXER_NO_TONE_A | AY_MIXER_NO_TONE_B); // enable tone A & B
  write_audio_registers_128k(state); /* tail call */
}

/**
 * $F29D: Silence all AY audio channels
 *
 * Sets the AY mixer register to $3F, disabling all noise and tone channels for
 * all three voices, then flushes the AY register soft copies to the hardware.
 *
 * Conv: Z80 falls through into write_audio_registers_128k; C calls it.
 */
static void silence_audio_128k(chqstate_t *state)
{
  state->ay_regs.mixer = AY_MIXER_ALL_OFF; /* disable all noise and tone channels */
  write_audio_registers_128k(state); /* was FALLTHROUGH */
}

/**
 * $F2A2: Flush AY-3-8912 register soft copies to hardware
 *
 * Writes registers 11 down to 0 from the AY register soft-copy block
 * (ay_regs.env_fine..ay_regs.chan_a_pitch's low byte) by selecting each register via port $FFFD
 * then writing its value via port $BFFD. The loop uses OUTD which decrements HL
 * and B after each write; the JP P condition exits when A underflows from 0 to
 * −1 (i.e. once register 0 has been written).
 *
 * Conv: Z80 uses the OUTD instruction (LD B,$FF / OUT (C),A / LD B,$BF / OUTD
 *       in sequence); C issues two separate out() calls per register.
 */
static void write_audio_registers_128k(chqstate_t *state)
{
  zxspectrum_t *speccy; /* ZX Spectrum callbacks (Conv: C-only) */
  const u8     *values; /* pointer walking AY soft copies downward (was HL) */
  int           regno;  /* AY register index, 11 down to 0 (was A) */

  speccy  = state->speccy;
  values  = &state->ay_regs.env_fine;
  regno   = AY_REG_ENVELOPE_FINE_DURATION;
  do
  {
    speccy->out(speccy, port_AY_REGISTER, regno);
    speccy->out(speccy, port_AY_DATA, *values--); /* was OUTD */
  }
  while (--regno >= 0);
}

/**
 * $F2B6: Derive AY engine pitch and volume from current car speed
 *
 * Computes the AY channel C pitch divisor from the car's speed. The speed is
 * halved via right-rotate, complemented and then shifted left twice (×4) to
 * give a pitch inversely proportional to speed. In high gear the divisor is
 * doubled once more to lower the pitch further. A tunnel-dependent constant
 * ($0190 outside a tunnel, $0258 inside) is then added. Sets channel C pitch
 * (12-bit fine+coarse), volume and enables tone C in the mixer.
 *
 * Conv: Z80 computes ~(HL>>1) via RR H / LD A,L / RRA / CPL / LD L,A; C uses
 *       ~(state->speed >> 1) on a u16 directly. The tunnel check is
 *       restructured to an if-else rather than the Z80's
 *       load-default-then-overwrite pattern.
 */
static void engine_sfx_from_speed_128k(chqstate_t *state)
{
  u16 pitch;      /* AY channel C pitch divisor, derived from speed (was HL) */
  u16 base_pitch; /* base pitch divisor: tunnel vs non-tunnel constant (was DE) */
  u8 volume;      /* AY channel C volume (was A) */

  pitch = (~(state->speed >> 1)) & 0xFF;
  if (state->gear)
    pitch <<= 1; /* double divisor in high gear to lower pitch */
  pitch <<= 2;   /* quadruple divisor further */
  // Conv: tunnel check restructured to if-else; Z80 loads non-tunnel defaults then overwrites
  if (state->tunnel_sfx == 0)
  {
    base_pitch = 400; /* non-tunnel base divisor (~277 Hz) */
    volume     = 15;
  }
  else
  {
    base_pitch = 600; /* in-tunnel base divisor (~185 Hz) */
    volume     = 12;
  }
  state->ay_regs.chan_c_pitch  = pitch + base_pitch;
  state->ay_regs.chan_c_vol    = volume;
  state->ay_regs.mixer        &= AY_MIXER_MASK & ~AY_MIXER_NO_TONE_C;
}

/**
 * $F2F1: Initialise the turbo boost sound effect
 *
 * Seeds both the AY noise pitch and the turbo SFX countdown to $3C (60).
 * play_engine_or_turbo_sfx_128k then decrements these each frame to produce a
 * descending noise burst before handing off to the engine sound.
 */
static void setup_turbo_sfx_128k(chqstate_t *state)
{
  state->ay_regs.noise_pitch = 60;
  state->turbo_sfx_pitch     = 60;
}

/**
 * $F2FA: Drive the turbo boost sound effect each frame
 *
 * Decrements the turbo SFX countdown and the AY noise pitch each frame to
 * produce a descending noise burst. When the turbo countdown reaches zero the
 * effect is complete and control falls through to the engine sound. The noise
 * pitch register drives AY channel C; once it reaches zero, tone and noise C
 * are disabled and the engine effect takes over.
 *
 * Conv: Z80 uses JP $80AA (tail call to engine_sfx_from_speed_128k after
 *       relocation); C calls it directly.
 */
static void play_engine_or_turbo_sfx_128k(chqstate_t *state)
{
  if (state->turbo_sfx_pitch == 0)
  {
    engine_sfx_from_speed_128k(state); /* tail call */
    return;
  }

  if (state->turbo_sfx_pitch == 1)
    return;

  if (--state->ay_regs.noise_pitch)
  {
    state->ay_regs.chan_c_pitch = state->ay_regs.noise_pitch + 10;
    state->ay_regs.mixer &= AY_MIXER_MASK & ~(AY_MIXER_NO_TONE_C | AY_MIXER_NO_NOISE_C); // Set mixer to enable Tone C and Noise C
    state->ay_regs.chan_c_vol = 13;
    return;
  }

  state->ay_regs.mixer |= AY_MIXER_NO_TONE_C | AY_MIXER_NO_NOISE_C; // Set mixer to disable Tone C and Noise C
  state->turbo_sfx_pitch = 0;
  engine_sfx_from_speed_128k(state); /* tail call */
}

/**
 * $F342: Play speech 128K
 *
 * Plays one of five digitised speech samples through the AY-3-8912 DAC by
 * writing each nibble as a volume level to AY channels A, B and C in turn.
 * Silences the audio, pages in the sample bank, then iterates over
 * DEdash_length sample bytes. Each byte yields two 4-bit nibbles (high then
 * low); each nibble is written to AY registers 8, 9 and 10 via OUT (C),A
 * through port $FFFD (select) and $BFFD (write). A short delay between nibbles
 * sets the output frequency. After all samples are output, reset_paging_128k
 * restores the default memory map.
 *
 * \param[in] index 1-based speech sample index (1..5). (was A)
 *
 * Conv: The Z80 uses EX AF,AF'/EXX to bank registers across the inner loops; C
 *       passes the values as function parameters and locals instead.
 */
void play_speech_128k(chqstate_t *state, int index)
{
  /* $F32E: speech sample table */
  static const struct
  {
    u16 length;
    u16 data;
  } speech_samples_table[5] = {
    { 0x0A8C, 0xC000 },
    { 0x14E6, 0xCA8C },
    { 0x0A5A, 0xDF72 },
    { 0x0ABE, 0xE9CC },
    { 0x0ADC, 0xF48A }
  };

  zxspectrum_t *speccy;           /* cached speccy pointer (Conv: extracted) */
  int           C_port_lo;        /* low byte of AY port address: $FD (was C) */
  int           H_ff;             /* AY select port high byte: $FF → port $FFFD (was H) */
  int           L_bf;             /* AY write port high byte: $BF → port $BFFD (was L) */
  int           D_eight;          /* AY volume register base: 8 = channel A volume (was D) */
  int           DEdash_length;    /* number of sample bytes remaining; two nibbles each (was DE') */
  const u8     *HLdash_samples;   /* pointer walking sound_samples[] for the selected clip (was HL') */
  int           Cdash_iterations; /* nibble counter: 2 per byte (high then low) (was C') */
  u8            A_sample;         /* current sample byte / nibble being output (was A) */
  int           B_port_hi;        /* AY port high byte: $FF or $BF depending on op (was B) */
  int           A_regno;          /* AY register number: 8, 9, 10 for channels A, B, C (was A) */

  speccy = state->speccy;

  assert(index >= 1 && index < SAMPLE__LIMIT); // 1-indexed, matching Z80 $F32E

  // EX AF,AF' - Bank index
  silence_audio_128k(state);
  speccy->out(speccy, port_128K_PAGING, 4);

  C_port_lo = 0xFD;
  H_ff      = 0xFF;
  L_bf      = 0xBF;
  D_eight   = 8; // Channel A volume register
  /* EXX - Bank
   * EX AF,AF' - Unbank index
   */
  DEdash_length  = speech_samples_table[index - 1].length;
  HLdash_samples = &sound_samples[speech_samples_table[index - 1].data - SOUND_SAMPLES_Z80_BASE];

  // There are two samples per byte so we iterate here.
  do
  {
    Cdash_iterations = 2;
    A_sample         = *HLdash_samples;
    /* RR A x4: bits 0-3 of result = original bits 4-7, independent of carry-in */
    A_sample >>= 4; // Get high nibble
    do
    {
      speccy->stamp(speccy); // stamp at $F36E, start of the per-nibble body

      A_sample &= 0x0F;
      /* EX AF,AF' - Bank A_sample
       * EXX - Unbank
       */

      // Write sample as Channel A volume.

      B_port_hi = H_ff; // Load $FF into B to set high byte of port
      A_regno = D_eight; // Load 8 into A
      speccy->out(speccy, (B_port_hi << 8) | C_port_lo,
                  A_regno); // OUT (C),A -- Write to $FFFD to select register 8: Channel A volume
      B_port_hi = L_bf; // Load $BF into B
      // EX AF,AF' - Unbank sample
      speccy->out(speccy, (B_port_hi << 8) | C_port_lo,
                  A_sample); // OUT (C),A -- Write to $BFFD to write volume register
      // EX AF,AF' - Bank sample again

      // Write sample as Channel B volume.

      A_regno++;        // Increment A from 8 to 9
      B_port_hi = H_ff; // Load $FF into B to set high byte of port
      speccy->out(speccy, (B_port_hi << 8) | C_port_lo,
                  A_regno); // OUT (C),A -- Write to $FFFD to select register 9: Channel B volume
      B_port_hi = L_bf; // Load $BF into B
      // EX AF,AF' - Unbank sample
      speccy->out(speccy, (B_port_hi << 8) | C_port_lo,
                  A_sample); // OUT (C),A -- Write to $BFFD to write volume register
      // EX AF,AF' - Bank sample again

      // Write sample as Channel C volume.

      A_regno++;        // Increment A from 9 to 10
      B_port_hi = H_ff; // Load $FF into B to set high byte of port
      speccy->out(speccy, (B_port_hi << 8) | C_port_lo,
                  A_regno); // OUT (C),A -- Write to $FFFD to select register 10: Channel C volume
      B_port_hi = L_bf; // Load $BF into B
      // EX AF,AF' - Unbank sample
      speccy->out(speccy, (B_port_hi << 8) | C_port_lo,
                  A_sample); // OUT (C),A -- Write to $BFFD to write volume register
      // EXX - Bank

      /* Sleeps out the whole per-nibble body timed from the stamp() above,
       * not just the LD B,$13/DJNZ delay loop (see SPEECH_NIBBLE_TSTATES).
       */
      speccy->sleep(speccy, SPEECH_NIBBLE_TSTATES);

      A_sample = *HLdash_samples; // Load next sample (same byte, but next nibble)
    }
    while (--Cdash_iterations > 0); // Decrement nibble counter
    HLdash_samples++; // Advance to next byte of sample data
  }
  while (--DEdash_length > 0);

  reset_paging_128k(state); /* tail call */
}

/**
 * $F39F: Celebrate the perpetrator being caught (128K mode)
 *
 * Waits until overlay.delay reaches 42, then silences audio, disables the siren
 * flag, resets the turbo SFX countdown to 1 and triggers the success music
 * sequence via bank 3.
 *
 * Conv: Z80 falls through from $F3B3 (LD HL,$C006) into bank3_call; C passes
 *       BANK3_SUCCESS_MUSIC explicitly. The LD ($8E4A),A at $F3B0 self-modifies
 *       overlay.delay; C assigns state->overlay.delay directly. As in the
 *       Z80, BANK3_SUCCESS_MUSIC blocks until the jingle's cue script ends
 *       (see play_success_music), so truncating overlay.delay to 1 here is
 *       safe: the blocking call itself holds the arrest-message overlay for
 *       the jingle's duration.
 */
static void handle_perp_caught_128k(chqstate_t *state)
{
  int A_delay; /* overlay frame delay; return early if < 42 (was A) */

  A_delay = state->overlay.delay;
  if (A_delay < 42)
    return;

  silence_audio_hook(state);

  state->siren_enabled   = 0;
  state->turbo_sfx_pitch = 1;
  state->overlay.delay   = 1;

  bank3_call(state, BANK3_SUCCESS_MUSIC); /* was FALLTHROUGH */
}

/**
 * $F3E2: Swap bank 3 with the top 16K of bank 0
 *
 * Exchanges the contents of $C000..$FFFF in banks 0 and 3, 4 KB at a time
 * through a buffer at $B000. Each window is copied to the buffer, bank 3 is
 * paged in, the buffer and the window are exchanged byte by byte, bank 0 is
 * paged back in and the buffer, now holding bank 3's bytes, is copied into the
 * window. Bank 3 is paged in by calling the relocated reset_paging_128k one
 * instruction in ($8209), skipping its XOR A so the OUT uses A = 3. Running
 * the routine a second time undoes the swap.
 *
 * Conv: Removed. C has no 128K memory banks to swap. Still called from
 *       bank3_call (Bank3.c), matching call_bank_3_128k's CALL $81D6
 *       swap-in/swap-out pair, so the correspondence is visible even though
 *       the body is a no-op.
 */
void swap_bank_3_128k(chqstate_t *state)
{
  // Conv: Removed
  NOT_USED(state);
}

/**
 * $F414: Reset the 128K memory pager to bank 0
 *
 * Writes zero to the 128K paging register at port $7FFD via OUT (C),A,
 * restoring the default memory layout (ROM 0, RAM bank 0, screen 0).
 *
 * Conv: Removed. C has no hardware OUT port for 128K memory paging.
 */
static void reset_paging_128k(chqstate_t *state)
{
  // Conv: Removed
  NOT_USED(state);
}

/**
 * $F41B: Attract mode 128K
 *
 * Top-level attract loop for 128K hardware. Calls the bouncy logo (bank 3),
 * sets up a stage, then spins in a per-frame loop calling drive_attract_demo
 * and update_screen. Each frame shows either "ENTER FOR OPTIONS" or "PRESS
 * GEAR" depending on whether a controller has been selected. ENTER detected via
 * keyboard port switches into the input-selection bank-3 routine. An
 * attract_mode_128k.blink counter produces a 4-on / 4-off text flash. When
 * transition_control reaches zero, the countdown decrements: positive values
 * show credits, zero shows best-officers, negative restarts the loop. FIRE
 * exits attract mode and starts the game.
 *
 * Conv: Z80 uses JP for looping and bank-3 call dispatch; C uses gotos and
 *       bank3_call which dispatches via switch. The RRA for ENTER detection is
 *       replaced by a direct bit-0 mask.
 */
static void attract_mode_128k(chqstate_t *state)
{
  // clang-format off
  /** $F491: press_gear_messages */
  static const u8 press_gear_messages[17] = {
    DRAWCHARSTYLE_SINGLE,
    attribute_BLACK_OVER_BLACK,
    CHQBACKBUF(0xF84B),
    ZXATTRS(0x59AB),
    'P', 'R', 'E', 'S', 'S', ' ', ' ', 'G', 'E', 'A', 'R' | EOS
  };

  /** $F4A2: enter_for_options_messages */
  static const u8 enter_for_options_messages[23] = {
    DRAWCHARSTYLE_SINGLE,
    attribute_BLACK_OVER_BLACK,
    CHQBACKBUF(0xF848),
    ZXATTRS(0x59A8),
    'E', 'N', 'T', 'E', 'R', ' ', 'F', 'O', 'R', ' ', 'O', 'P', 'T', 'I', 'O', 'N', 'S' | EOS
  };

  /** $F4B9: credits_messages_128 */
  static const u8 credits_messages_128[98] = {
    10, // initial reveal delay (state->overlay.delay)
    8, // reveal gap before this block
    DRAWCHARSTYLE_DOUBLE,
    attribute_BLACK_OVER_BLACK,
    CHQBACKBUF(0xF02D),
    ZXATTRS(0x594D),
    'C', 'R', 'E', 'D', 'I', 'T', 'S' | EOS,
    8, // reveal gap before this block
    DRAWCHARSTYLE_SINGLE,
    attribute_RED_OVER_BLACK,
    CHQBACKBUF(0xF086),
    ZXATTRS(0x5A06),
    'P', 'R', 'O', 'G', 'R', 'A', 'M', ' ', ' ', ' ', ' ', ' ', ' ', 'J', 'O', 'B', 'B', 'E', 'E', 'E' | EOS,
    8, // reveal gap before this block
    DRAWCHARSTYLE_SINGLE,
    attribute_RED_OVER_BLACK,
    CHQBACKBUF(0xF0A6),
    ZXATTRS(0x5A46),
    'G', 'R', 'A', 'P', 'H', 'I', 'C', 'S', ' ', ' ', ' ', ' ', ' ', ' ', ' ', ' ', 'B', 'I', 'L', 'L' | EOS,
    0x50, // reveal gap before this block
    DRAWCHARSTYLE_SINGLE,
    attribute_RED_OVER_BLACK,
    CHQBACKBUF(0xF0C6),
    ZXATTRS(0x5A86),
    'M', 'U', 'S', 'I', 'C', ' ', ' ', ' ', ' ', ' ', ' ', ' ', 'J', 'O', 'N', ' ', 'D', 'U', 'N', 'N' | EOS,
    3, // transition_control once done
    0 // DRAWOVERLAY_STOP
  };

  // clang-format on

  int       HL_routine;           /* bank-3 routine address constant to invoke (was HL) */
  int       A_result;             /* return value from bank3_call: 0 = early return (was A) */
  const u8 *DE_messages;          /* messages pointer: enter_for_options or press_gear (was DE) */
  int       enter_pressed;        /* non-zero when Enter key is held (was carry from RRA) */
  const u8 *HL_messages;          /* copy of DE_messages passed to print_message (was HL) */
  int       carry;                /* carry from RRC of attract_mode_128k.blink (carry) */
  int       A_transition_control; /* transition_control state: non-zero while transition is running (was A) */
  int       A_countdown;          /* attract_mode_128k.countdown: 2..negative; triggers scene restart (was A) */

attract_mode_128k_start:
  HL_routine = BANK3_TITLE_SCREEN;
call_bank_3:
  A_result = bank3_call(state, HL_routine);
  if (A_result == 0)
    return;

  set_up_stage(state, &state->stage->attract_data);

  state->attract_mode_128k.countdown = 2; // two runs through
  state->speed                       = INITIAL_ATTRACT_SPEED;
  for (;;)
  {
    CHECK_HOST_QUIT(state);

    drive_attract_demo(state);

    if (state->controls_selected == 0)
    {
      DE_messages = &enter_for_options_messages[0];
    }
    else
    {
      if (keyscan(state) & USERINPUTFLAG_FIRE)
      {
        play_start_noise(state);
        return;
      }
      DE_messages = &press_gear_messages[0];
    }

    enter_pressed = ~state->speccy->in(state->speccy,
                                       port_KEYBOARD_ENTERLKJH) & 1; /* Conv: was IN+RRA */
    HL_routine    = BANK3_INPUT_SELECTION;
    if (enter_pressed)
      goto call_bank_3;

    HL_messages = DE_messages;
    RRC(state->attract_mode_128k.blink); /* rotating 4-on-4-off pattern */
    if (carry)
      print_message(state, *HL_messages, HL_messages);

    A_transition_control = state->transition_control;
    if (A_transition_control == 0)
    {
      A_countdown = state->attract_mode_128k.countdown;
      if (A_countdown < 0)
        goto attract_mode_128k_start;
      state->attract_mode_128k.countdown = --A_countdown;
      if (A_countdown < 0)
        setup_transition(state, TRANSITIONSTRIDE_FORWARD);
      else
      {
        if (A_countdown == 0)
          refresh_best_officers(state);
        setup_overlay_messages(state, (A_countdown > 0) ? &credits_messages_128[0] : &state->attract_mode_128k.best_officers[0]);
      }
    }

    transition(state);
    send_playfield(state);
  }
}

/* ----------------------------------------------------------------------- */

/**
 * Run the game until a quit signal is received.
 *
 * Chooses the 48K or 128K entry point and blocks there, via longjmp, until
 * the host requests a quit.
 *
 * \param[in] mode_128k Non-zero to run the 128K entry point, zero for 48K.
 *
 * Conv: host lifecycle entry point; has no Z80 counterpart. Installs the quit
 *       longjmp target then runs the entry point the host asked for until
 *       chq_stop's longjmp fires. The Z80 chose between the two by probing for
 *       a second memory bank in the secondary loader ($5B22); C leaves the
 *       choice to the host.
 */
CHQ_API void chq_start(chqstate_t *state, int mode_128k)
{
  if (setjmp(state->host_quit_jmp) == 0)
  {
    if (mode_128k)
      entry_128k(state);
    else
      entry_48k(state);
  }
}

/**
 * Signal the running game to quit.
 *
 * Conv: host lifecycle entry point; has no Z80 counterpart. Sets the flag that
 *       the bootstrap loop checks each frame before longjmp'ing out via
 *       host_quit_jmp.
 */
CHQ_API void chq_stop(chqstate_t *state)
{
  state->host_quit = 1;
}

/* ----------------------------------------------------------------------- */

#ifdef CHQ_TESTS

#include "ChaseHQ/Engine/Tests.h"

/** Test hook: expose load_stage for direct invocation. Has no Z80 address. */
void chq_test_load_stage(chqstate_t *state)
{
  load_stage(state);
}

/** Test hook: expose set_up_stage(stage_data) for direct invocation. Has no
 * Z80 address. */
void chq_test_set_up_stage(chqstate_t *state)
{
  set_up_stage(state, &state->stage->stage_data);
}

/** Test hook: expose set_up_stage(attract_data) for direct invocation. Has
 * no Z80 address. */
void chq_test_set_up_stage_attract(chqstate_t *state)
{
  set_up_stage(state, &state->stage->attract_data);
}

/** Test hook: return a pointer to the road buffer's lane-flags slot. Has no
 * Z80 address. */
u8 *chq_test_lanes_slot(chqstate_t *state)
{
  return ROADBUF_FWD2PTR(ROADBUF_LANES_OFFSET);
}

/**
 * Test hook: advance the road buffer offset by a fixed number of frames.
 *
 * Has no Z80 address. Lets a test "warm up" the ring-buffer offset before
 * exercising other road logic, by repeatedly calling
 * rm_cycle_buffer_offset.
 *
 * \param[in] iterations Number of frames to advance.
 */
void chq_test_prime_road(chqstate_t *state, int iterations)
{
  while (iterations-- > 0)
    rm_cycle_buffer_offset(state, &state->fast_counter);
}

/** Test hook: expose build_height_table for direct invocation. Has no Z80
 * address. */
void chq_test_build_height_table(chqstate_t *state)
{
  build_height_table(state);
}

/** Test hook: expose layout_road for direct invocation. Has no Z80
 * address. */
void chq_test_layout_road(chqstate_t *state)
{
  layout_road(state);
}

/** Test hook: expose exit_fork for direct invocation. Has no Z80 address. */
void chq_test_exit_fork(chqstate_t *state)
{
  exit_fork(state);
}

/** Test hook: expose advance_hazards for direct invocation. Has no Z80
 * address. */
void chq_test_advance_hazards(chqstate_t *state)
{
  advance_hazards(state);
}

/**
 * Test hook: run one game-logic frame without input or audio.
 *
 * Has no Z80 address. Mirrors the run_game main-loop frame ($8401), omitting
 * calls that need a live host (keyscan, check_user_input, drive_sfx and the
 * sfx hooks). Ordering matches run_game; keep in sync when the main loop
 * changes. Callers should top up time_bcd and keep hazards[0].used set to
 * HAZARD_USED as run_game's pre-loop setup does.
 */
void chq_test_game_frame(chqstate_t *state)
{
  check_time_up(state);
  read_map(state);
  if (handle_perp_caught(state))
    return;
  move_hero_car(state);
  spawn_cars(state);
  cycle_counters(state);
  build_height_table(state);
  scroll_horizon(state);
  layout_road(state);
  draw_road(state);
  /* Debug aid: snapshot the road-only backbuffer (before sprites) so the
   * test can dump it for visual inspection alongside the final screen. */
  {
    extern u8 chq_test_backbuf_snapshot[];
    memcpy(chq_test_backbuf_snapshot, state->backbuffer, BACKBUFFER_LENGTH);
  }
  layout_objects(state);
  prepare_tunnel(state);
  spawn_hazards(state);
  drive_helicopter(state);
  choose_dirt_and_stones(state);
  advance_hazards(state);
  layout_dirt_and_stones(state);
  move_helicopter(state);
  check_scenery_collisions(state);
  draw_scene_objects(state);
  animate_hero_car(state);
  speed_score(state);
  update_scoreboard(state);
  calc_overtake_bonus(state);
  drive_chatter(state);
  draw_smash_bar(state);
  transition(state);
  send_playfield(state);
  exit_fork(state);
}

/**
 * Test hook: scan the road buffer's side-object slots for the largest id.
 *
 * Has no Z80 address. Replicates the draw_scene_objects right/left object
 * scan so tests can detect corrupt object ids (> 9) without running the
 * full draw.
 *
 * \return Largest object byte seen.
 */
int chq_test_max_side_object(chqstate_t *state)
{
  u8 *HL_roadbuf;   /* pointer into road_buffer, as in draw_scene_objects */
  int max;          /* largest object byte seen */
  int B_iterations; /* loop counter, as in draw_scene_objects */

  HL_roadbuf   = ROADBUF_FWD2PTR(115);
  max          = 0;
  B_iterations = 20;
  do
  {
    if (*HL_roadbuf > max)
      max = *HL_roadbuf;
    WRAP_ASSIGN(HL_roadbuf, 32, state->roadbuf_start);
    if (*HL_roadbuf > max)
      max = *HL_roadbuf;
    WRAP_ASSIGN(HL_roadbuf, -33, state->roadbuf_start);
  }
  while (--B_iterations > 0);
  return max;
}

/* Debug aid: road-only backbuffer snapshot taken by chq_test_game_frame. */
u8 chq_test_backbuf_snapshot[BACKBUFFER_LENGTH];

/** Test hook: expose draw_road for direct invocation. Has no Z80 address. */
void chq_test_draw_road(chqstate_t *state)
{
  draw_road(state);
}

/**
 * Test hook: exercise draw_road_lanes_change with a single lane-flags byte.
 *
 * Has no Z80 address. Writes [lane_flags] at roadbufptr and calls
 * draw_road_lanes_change directly with fixed fill/horizon/backbuf values.
 *
 * Conv: since the dr_* recursion was merged into draw_road,
 *       draw_road_lanes_change is a setup-only helper that returns after
 *       writing the x-position tables (it no longer enters draw_road's fill
 *       loop), so this hook exercises just that Bresenham setup. IX must still
 *       point into road_buffer; placing lane_flags at roadbufptr works because
 *       the following bytes are 0 (calloc) and therefore straight.
 *
 * \param[in] lane_flags    Byte written at roadbufptr before drawing.
 * \param[in] height_offset Offset into state->height_table for the IY argument.
 */
void chq_test_draw_road_lanes_change(chqstate_t *state,
                                     u8          lane_flags,
                                     int         height_offset)
{
  u8       *local_IX;
  const u8 *local_IY;

  *state->roadbufptr = lane_flags;
  local_IX = state->roadbufptr;
  local_IY = &state->height_table[height_offset];
  draw_road_lanes_change(state, 0 /* fill_pattern */, 0 /* horizon */, 0x0100 /* DE_backbuf */,
                         0xEC /* H_left_hand_table_hi */, 0xFF /* L_row */, &local_IX, &local_IY);
}

/**
 * Test hook: reset the 48K music driver to the start of the pattern list.
 *
 * Wraps reset_music ($EE5E).
 */
void chq_test_reset_music(chqstate_t *state)
{
  reset_music(state);
}

/**
 * Test hook: run one tick of the 48K music driver.
 *
 * Wraps play_music_48k ($EE9E).
 */
void chq_test_play_music_48k(chqstate_t *state)
{
  play_music_48k(state);
}

/**
 * Test hook: run the 48K "STOP THE TAPE" prompt and controller menu.
 *
 * Wraps stop_the_tape_48k ($E8FE).
 */
void chq_test_stop_the_tape_48k(chqstate_t *state)
{
  stop_the_tape_48k(state);
}

#endif /* CHQ_TESTS */
