#!/usr/bin/env python3
#
# Unpacks the Amstrad CPC version of Chase H.Q. into raw binaries.
#
# by David Thomas, 2026
#

"""
Usage: extract.py <chasehq.zip> <output directory>

This does in Python what the loader and the game's start-up code do on a real
CPC, writing:

    main.bin             64K image, as it stands at the JP $0300 which starts
                         the game (128K mode, stage 1 loaded, no cheats)
    stage-{1..5}.bin     per-stage data, runs at $59AB
    end-screen.bin       end screen code and data, runs at $59AB
    speech.bin           sampled speech, runs at $4000 (RAM bank 4)
    loading-screen.bin   loading screen, shown at $C000
"""

import hashlib
import os
import sys
import zipfile

DSK_SHA256 = "ef101f330931710c4e7d5375624e7bb238dfc46729b08a76d2e003a109481789"

STAGE_ADDR = 0x59AB
STAGE_SIZE = 0x2000


def word(mem, addr):
    return mem[addr] | mem[addr + 1] << 8


def read_zip(path):
    """Return the files on the disc image in the given zip."""
    with zipfile.ZipFile(path) as z:
        data = z.read("chasehq.dsk")
    if hashlib.sha256(data).hexdigest() != DSK_SHA256:
        raise SystemExit(f"{path}: not the expected disc image")
    return read_dsk(data)


def read_dsk(data):
    """Return {name: contents} for the files on a DSK image of an AMSDOS disc."""
    sectors = {}
    pos = 0x100
    extended = data[:8] == b"EXTENDED"
    for t in range(data[0x30] * data[0x31]):
        size = data[0x34 + t] << 8 if extended else word(data, 0x32)
        if not size:
            continue
        p = pos + 0x100
        for s in range(data[pos + 0x15]):
            info = pos + 0x18 + s * 8
            n = word(data, info + 6) if extended else 128 << data[info + 3]
            sectors[data[pos + 0x10], data[info + 2] & 0x3F] = data[p : p + n]
            p += n
        pos += size
    system = data[0x100 + 0x1A] & 0xC0 == 0x40  # system discs reserve two tracks
    disc = b"".join(sectors[k] for k in sorted(sectors) if k[0] >= 2 * system)
    extents = {}
    for i in range(0, 2048, 32):
        e = disc[i : i + 32]
        if e[0] == 0:
            name = bytes(c & 0x7F for c in e[1:12]).decode("ascii")
            name = f"{name[:8].strip()}.{name[8:].strip()}".rstrip(".")
            body = b"".join(disc[b * 1024 : b * 1024 + 1024] for b in e[16:] if b)
            extents.setdefault(name, {})[e[12]] = body[: e[15] * 128]
    return {n: b"".join(x[k] for k in sorted(x)) for n, x in extents.items()}


def read_amsdos(name, data):
    """Return the load address and contents of an AMSDOS binary file."""
    if len(data) < 128 or sum(data[:67]) & 0xFFFF != word(data, 67):
        raise SystemExit(f"{name}: bad AMSDOS header")
    length = word(data, 24)
    body = data[128 : 128 + length]
    if len(body) != length:
        raise SystemExit(f"{name}: truncated")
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


def load(files, name):
    mem = bytearray(65536)
    addr, body = read_amsdos(name, files[name])
    mem[addr : addr + len(body)] = body
    return mem, addr, len(body)


def extract_stage(files, n):
    mem, addr, length = load(files, f"CHASEHQ{n}.BIN")
    end = STAGE_ADDR + STAGE_SIZE
    if n == 1:
        unpack_crown_cruncher(mem, addr, end)
    else:
        unpack(mem, addr, length, STAGE_ADDR, end)
    return mem[STAGE_ADDR:end]


def extract_main(files, stage1):
    packed, _, _ = load(files, "CHASEHQ")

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


def main(path, outdir):
    files = read_zip(path)
    out = {f"stage-{n}.bin": extract_stage(files, n) for n in range(1, 6)}
    out["end-screen.bin"] = extract_stage(files, 6)
    out["main.bin"] = extract_main(files, out["stage-1.bin"])

    mem, addr, length = load(files, "CHASEHQ7.BIN")
    unpack(mem, addr, length, 0x4000, 0x8000)
    out["speech.bin"] = mem[0x4000:0x8000]

    mem, _, _ = load(files, "CHASEHQ")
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
