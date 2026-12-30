#!/usr/bin/env python3
#
# Unpacks the Amstrad CPC version of Chase H.Q. into raw binaries.
#
# by David Thomas, 2026
#

"""
Usage: extract.py <directory of CHASEHQ files> <output directory>

This does in Python what the loader and the game's start-up code do on a real
CPC, writing:

    main.bin             64K image, as it stands at the JP $0300 which starts
                         the game (128K mode, stage 1 loaded, no cheats)
    stage-{1..5}.bin     per-stage data, runs at $59AB
    end-screen.bin       end screen code and data, runs at $59AB
    speech.bin           sampled speech, runs at $4000 (RAM bank 4)
    loading-screen.bin   loading screen, shown at $C000
"""

import os
import sys

STAGE_ADDR = 0x59AB
STAGE_SIZE = 0x2000


def word(mem, addr):
    return mem[addr] | mem[addr + 1] << 8


def read_amsdos(path):
    """Return the load address and contents of an AMSDOS binary file."""
    with open(path, "rb") as f:
        data = f.read()
    if len(data) < 128 or sum(data[:67]) & 0xFFFF != word(data, 67):
        raise SystemExit(f"{path}: bad AMSDOS header")
    length = word(data, 24)
    body = data[128 : 128 + length]
    if len(body) != length:
        raise SystemExit(f"{path}: truncated")
    return word(data, 21), body


def copy(mem, dst, src, n):
    """LDIR, including its behaviour when the regions overlap."""
    for i in range(n):
        mem[dst + i] = mem[src + i]
    return dst + n


def unpack(mem, src, length, dst, expected_end):
    """The main packer. Its code is at $1FEA in CHASEHQ and runs at $0046."""
    end = src + length
    while src < end:
        op = mem[src]
        if op < 0x40:  # three bytes from up to 63 bytes back
            dst = copy(mem, dst, dst - op, 3)
            src += 1
        elif op < 0x80:  # up to 63 bytes from anywhere already unpacked
            dst = copy(mem, dst, dst - word(mem, src + 1), op & 0x3F)
            src += 3
        elif op < 0xA0:  # a run of one byte value
            n = op & 0x1F
            mem[dst] = mem[src + 1]
            dst = copy(mem, dst + 1, dst, n - 1)
            src += 2
        elif op < 0xC0:  # long literal
            n = (op & 0x1F) << 8 | mem[src + 1]
            dst = copy(mem, dst, src + 2, n)
            src += 2 + n
        else:  # short literal
            n = op & 0x3F
            dst = copy(mem, dst, src + 1, n)
            src += 1 + n
    if src != end or dst != expected_end:
        raise SystemExit(f"unpack: ended at ${src:04X}/${dst:04X}")


def unpack_crown_cruncher(mem, src, expected_end):
    """CrownCruncher 1.04, used for CHASEHQ1.BIN only. Its code is at $7A80."""
    dst = word(mem, src)
    src += 0x12
    while True:
        op = mem[src]
        src += 1
        if op == 0xFF:
            break
        if op in (0xFD, 0xFE):  # copy from anywhere already unpacked
            n = mem[src] if op == 0xFD else word(mem, src)
            src += op - 0xFC
            dst = copy(mem, dst, word(mem, src), n)
            src += 2
            continue
        value = None
        if op < 0x50:  # literal
            n = op + 1
        elif op < 0xA0:  # run of zeroes
            n, value = op - 0x4D, 0
        elif op < 0xF0:  # run of one byte value
            n, value = op - 0x9C, mem[src]
            src += 1
        else:  # longer forms of the above, with 8- and 16-bit counts
            kind = op - 0xF0
            if kind > 5:
                raise SystemExit(f"unpack_crown_cruncher: bad opcode ${op:02X}")
            if kind in (2, 3):
                value = 0
            elif kind in (4, 5):
                value = mem[src]
                src += 1
            if kind & 1:
                n = word(mem, src)
                src += 2
            else:
                n = mem[src] + (0x51, 0x53, 0x54)[kind >> 1]
                src += 1
        if value is None:
            dst = copy(mem, dst, src, n)
            src += n
        else:
            mem[dst : dst + n] = bytes([value]) * n
            dst += n
    if dst != expected_end:
        raise SystemExit(f"unpack_crown_cruncher: ended at ${dst:04X}")


def load(directory, name):
    mem = bytearray(65536)
    addr, body = read_amsdos(os.path.join(directory, name))
    mem[addr : addr + len(body)] = body
    return mem, addr, len(body)


def extract_stage(directory, n):
    mem, addr, length = load(directory, f"CHASEHQ{n}.BIN")
    end = STAGE_ADDR + STAGE_SIZE
    if n == 1:
        unpack_crown_cruncher(mem, addr, end)
    else:
        unpack(mem, addr, length, STAGE_ADDR, end)
    return mem[STAGE_ADDR:end]


def extract_main(directory, stage1):
    packed, _, _ = load(directory, "CHASEHQ")

    # The loader ($8145..$8316).
    unpack(packed, 0x3A1A, 0x4663, 0x0300, 0x59AB)
    loader = packed[0x9AC5 : 0x9AC5 + 0x13A]
    init = packed[0x98F5 : 0x98F5 + 0x1D0]
    packed[0x98CE : 0x98CE + 0x1472] = packed[0x8483 : 0x8483 + 0x1472]
    unpack(packed, 0x98CE, 0x1472, 0x8000, 0xACC0)

    # Keep only what the game uses: everything else is unpacker residue.
    mem = bytearray(65536)
    mem[0x0300:0x59AB] = packed[0x0300:0x59AB]
    mem[0x0C52 : 0x0C52 + len(loader)] = loader
    mem[0xBA00 : 0xBA00 + len(init)] = init
    mem[0x1646] = 1  # 128K mode
    mem[0x164D] = 1  # stage number
    mem[STAGE_ADDR : STAGE_ADDR + STAGE_SIZE] = stage1

    # Start-up code: draw the scoreboard panel into the screen ($BA90) ...
    src = 0x9CC0
    for column in (0xC000, 0xC010, 0xC020, 0xC030):
        dst = column
        for _ in range(64):
            mem[dst : dst + 16] = packed[src : src + 16]
            src += 16
            dst += 0x800
            if dst > 0xFFFF:
                dst += 0xC040 - 0x10000
    # ... move data into the gaps in the two screen buffers ($BAAB) ...
    src = 0x8000
    for entry in range(0xBB91, 0xBB91 + 15 * 4, 4):
        dst, n = word(mem, entry), word(mem, entry + 2)
        mem[dst : dst + n] = packed[src : src + n]
        src += n
    # ... build the pixel swapping and masking tables ($BAC4) ...
    for i in range(256):
        mem[0x8600 + i] = (i & 0x55) << 1 | (i & 0xAA) >> 1
        mem[0x8700 + i] = (0 if i & 0x55 else 0x55) | (0 if i & 0xAA else 0xAA)
    # ... and copy the panel to the other buffer ($BAEE).
    for block in range(0xC000, 0x10000, 0x800):
        mem[block - 0x4000 : block - 0x3E00] = mem[block : block + 0x200]
    return mem


def main(directory, outdir):
    out = {f"stage-{n}.bin": extract_stage(directory, n) for n in range(1, 6)}
    out["end-screen.bin"] = extract_stage(directory, 6)
    out["main.bin"] = extract_main(directory, out["stage-1.bin"])

    mem, addr, length = load(directory, "CHASEHQ7.BIN")
    unpack(mem, addr, length, 0x4000, 0x8000)
    out["speech.bin"] = mem[0x4000:0x8000]

    mem, _, _ = load(directory, "CHASEHQ")
    unpack(mem, 0x208D, 0x198D, 0xC000, 0x10000)
    out["loading-screen.bin"] = mem[0xC000:]

    os.makedirs(outdir, exist_ok=True)
    for name, data in out.items():
        with open(os.path.join(outdir, name), "wb") as f:
            f.write(data)


if __name__ == "__main__":
    if len(sys.argv) != 3:
        raise SystemExit(__doc__.strip())
    main(*sys.argv[1:])
