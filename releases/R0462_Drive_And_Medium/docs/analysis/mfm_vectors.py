#!/usr/bin/env python3
"""
R0462 - the INDEPENDENT MFM vector generator (Gate 1 specification Sec
7.1(a); ADR-0061 D7.1(a)).

WHAT THIS IS, and what it deliberately is not. It is a second,
independent implementation of the Amiga sector encoding, written from
prose alone:

  - RKRM: Devices, Appendix C, node015B ("Commodore-Amiga Disk Format")
    for the per-track and per-sector structure, quoted in
    releases/R0462_Drive_And_Medium/docs/sources/
    rkrm_devices_disk_format_and_trackdisk.txt:50-125;
  - RKRM node015C ("MFM Track Encoding") for the odd-bits-then-even-bits
    rule and the 1 -> 01 / 0 -> 10 / 0 -> 00 table, same file :127-148;
  - hypothesis G1 (the two checksums), G3 (the clock bit) and G4 (the ADF
    order and the header fields) AS STATED IN ADR-0061's hypothesis
    table - the statements, not the emulator code they were read from.

It shares NO code with src/machine/am_drive.c and was written without
consulting it. Its output is committed beside it (mfm_sector_vectors.h,
mfm_vectors_output.txt) and the acceptance suite tests/machine/
test_disk_drive.c compares the model's encoder against that output. That
is the whole point: an encoder checked against itself proves nothing.

THE ONE THING THE TWO SIDES SHARE ON PURPOSE is the synthetic medium's
content - the byte formula below - because a vector needs data to encode.
The formula is stated here and in the suite, and is not an algorithm
under test.

RUN: python3 mfm_vectors.py > mfm_vectors_output.txt
     (it also writes mfm_sector_vectors.h beside itself)
"""

import hashlib
import os

# ----------------------------------------------------------------- #
# The geometry (RKRM node00DF, AHRM node0006: 80 cylinders, 2 heads,
# 11 sectors of 512 bytes) and the track layout (G2a).
# ----------------------------------------------------------------- #
SECTORS = 11
SECTOR_BYTES = 512
SECTOR_WORDS = 544                 # 1088 MFM bytes per sector
TRACK_WORDS_PAL = 6334
TRACK_WORDS_NTSC = 6392
GAP_WORDS_PAL = TRACK_WORDS_PAL - SECTORS * SECTOR_WORDS      # 350
GAP_WORDS_NTSC = TRACK_WORDS_NTSC - SECTORS * SECTOR_WORDS    # 408

DATA_MASK32 = 0x55555555
DATA_MASK16 = 0x5555
CLOCK_MASK16 = 0xAAAA

# The vector's own track and sector, and the synthetic medium's formula.
VEC_CYL = 1
VEC_SIDE = 1
VEC_SECTOR = 3


def medium_byte(cyl, side, sector, index):
    """The synthetic medium's content - shared with the suite by
    statement, not by code (see the header note)."""
    return (cyl * 7 + side * 3 + sector * 11 + index * 5 + (index >> 3)) & 0xFF


def sector_data(cyl, side, sector):
    return bytes(medium_byte(cyl, side, sector, i) for i in range(SECTOR_BYTES))


# ----------------------------------------------------------------- #
# node015C: "Make a block of bytes formed from all odd bits of the
# block, encode as MFM.  Make a block of bytes formed from all even
# bits of the block, encode as MFM.  Even bits are shifted left one bit
# position before being encoded."
#
# INTERPRETATION I-DM3, as ADR-0061 states it: the odd half is
# (L >> 1) & $55555555 and the even half is L & $55555555, taken over
# the block. Byte-wise that is (b >> 1) & $55 then b & $55, which is the
# same bytes for any block length.
# ----------------------------------------------------------------- #
def odd_even(block):
    odd = bytes((b >> 1) & 0x55 for b in block)
    even = bytes(b & 0x55 for b in block)
    return odd + even


def xor_longs(block):
    """G1's accumulator: XOR of the big-endian longwords of an already
    odd/even-encoded field."""
    acc = 0
    for i in range(0, len(block), 4):
        acc ^= int.from_bytes(block[i:i + 4], 'big')
    return acc & 0xFFFFFFFF


# ----------------------------------------------------------------- #
# node015B's per-sector organisation, in order:
#   two bytes of 00 data          (MFM $AAAA each)
#   two bytes of A1*              (MFM $4489 each)
#   format byte $FF, track, sector, sectors-until-end-of-write
#                                 [one longword for encoding]  (G4)
#   16 bytes of OS recovery info  [one block]        (zero, G4)
#   four bytes of header checksum [one longword]     (G1)
#   four bytes of data-area checksum [one longword]  (G1)
#   512 bytes of data             [one block]
#
# The checksums are taken over the ENCODED halves and before any clock
# bit exists - G1 speaks of the odd and even halves of the five header
# longwords and of the 128 data longwords, and a clock bit is in neither
# half.
# ----------------------------------------------------------------- #
def sector_bytes(cyl, side, sector, data):
    b = bytearray()
    b += b'\xAA\xAA\xAA\xAA'                      # 0..3
    b += b'\x44\x89\x44\x89'                      # 4..7
    info = bytes([0xFF, 2 * cyl + side, sector, SECTORS - sector])
    b += odd_even(info)                           # 8..15
    b += odd_even(bytes(16))                      # 16..47  (label, zero)
    header_ck = xor_longs(bytes(b[8:48]))         # G1, the five header longwords
    data_enc = odd_even(data)
    data_ck = xor_longs(data_enc)                 # G1, the 128 data longwords
    b += odd_even(header_ck.to_bytes(4, 'big'))   # 48..55
    b += odd_even(data_ck.to_bytes(4, 'big'))     # 56..63
    b += data_enc                                 # 64..1087
    assert len(b) == SECTOR_WORDS * 2
    return bytes(b)


def to_words(block):
    return [(block[i] << 8) | block[i + 1] for i in range(0, len(block), 2)]


# ----------------------------------------------------------------- #
# G3, applied to the whole stream as the hypothesis states it: "a clock
# bit is 1 only between two 0 data bits", and the rule carries across
# word boundaries, field boundaries, sector boundaries AND THE TRACK
# WRAP (convention C-DM12). The two $4489 sync words are left exactly as
# they are - they are "MFM encoded A1 without a clock pulse" (node015B),
# which is what makes the mark findable - but their own bits still
# decide the clock bit of the word that follows them.
#
# RECORDED DIFFERENCE, because this is a hypothesis and not a fact:
# WinUAE restarts its clock-bit pass at each sector's info field with a
# zero "previous word", so the top clock bit of the word after the sync
# pair differs from the literal reading used here. vAmiga carries the
# real previous byte, as this does. No source decides it; the decoded
# DATA is identical either way, since a decoder masks the clock bits off.
# ----------------------------------------------------------------- #
def apply_clock_bits(words, sync_positions):
    n = len(words)
    data_bits = [w & DATA_MASK16 for w in words]
    out = list(words)
    for i in range(n):
        if i in sync_positions:
            continue
        prev = data_bits[(i - 1) % n]
        v = data_bits[i]
        lv = (prev << 16) | v
        nlv = DATA_MASK32 & ~lv & 0xFFFFFFFF
        clk = ((nlv << 1) & (nlv >> 1)) & CLOCK_MASK16
        out[i] = v | clk
    return out


def build_track(cyl, side, track_words, gap_words):
    words = [0xAAAA] * track_words          # node015B: "Nulls written as a gap"
    syncs = set()
    for s in range(SECTORS):
        base = gap_words + s * SECTOR_WORDS
        sw = to_words(sector_bytes(cyl, side, s, sector_data(cyl, side, s)))
        words[base:base + SECTOR_WORDS] = sw
        syncs.add(base + 2)
        syncs.add(base + 3)
    return apply_clock_bits(words, syncs)


def fnv1a32(words):
    """A 32-bit rolling checksum over a whole track, so the suite can
    compare 6,334 words against this generator without embedding them.
    FNV-1a, stated here and in the suite: h = 2166136261; for each word
    h = ((h ^ word) * 16777619) mod 2**32."""
    h = 2166136261
    for w in words:
        h = ((h ^ w) * 16777619) & 0xFFFFFFFF
    return h


def main():
    here = os.path.dirname(os.path.abspath(__file__))
    pal = build_track(VEC_CYL, VEC_SIDE, TRACK_WORDS_PAL, GAP_WORDS_PAL)
    ntsc = build_track(VEC_CYL, VEC_SIDE, TRACK_WORDS_NTSC, GAP_WORDS_NTSC)

    base = GAP_WORDS_PAL + VEC_SECTOR * SECTOR_WORDS
    vector = pal[base:base + SECTOR_WORDS]

    lines = []
    lines.append('/*')
    lines.append(' * mfm_sector_vectors.h - GENERATED, do not edit.')
    lines.append(' *')
    lines.append(' * Produced by mfm_vectors.py beside it (R0462, Gate 1 specification')
    lines.append(' * Sec 7.1(a)), which is an INDEPENDENT implementation of the Amiga')
    lines.append(' * sector encoding written from RKRM node015B/node015C and the')
    lines.append(' * statements of G1, G3 and G4 alone. It shares no code with')
    lines.append(' * src/machine/am_drive.c. tests/machine/test_disk_drive.c includes')
    lines.append(' * this file and checks the model against it.')
    lines.append(' *')
    lines.append(' * The vector is cylinder %d, side %d, sector %d of a PAL track whose'
                 % (VEC_CYL, VEC_SIDE, VEC_SECTOR))
    lines.append(' * medium bytes are (cyl*7 + side*3 + sector*11 + i*5 + (i>>3)) & $FF.')
    lines.append(' */')
    lines.append('#ifndef AMINDS_R0462_MFM_SECTOR_VECTORS_H')
    lines.append('#define AMINDS_R0462_MFM_SECTOR_VECTORS_H')
    lines.append('')
    lines.append('#define AM_VEC_CYL     %du' % VEC_CYL)
    lines.append('#define AM_VEC_SIDE    %du' % VEC_SIDE)
    lines.append('#define AM_VEC_SECTOR  %du' % VEC_SECTOR)
    lines.append('#define AM_VEC_SECTOR_WORDS %du' % SECTOR_WORDS)
    lines.append('/* The word index of this sector\'s first $AAAA word on a PAL track. */')
    lines.append('#define AM_VEC_SECTOR_BASE_PAL %du' % base)
    lines.append('')
    lines.append('/* FNV-1a over every word of the whole synthesised track. */')
    lines.append('#define AM_VEC_TRACK_FNV_PAL  0x%08Xu' % fnv1a32(pal))
    lines.append('#define AM_VEC_TRACK_FNV_NTSC 0x%08Xu' % fnv1a32(ntsc))
    lines.append('')
    lines.append('/* The words at the PAL track\'s wrap (C-DM12): the last word of')
    lines.append(' * sector 10 and the gap word that follows it round the wrap. */')
    lines.append('#define AM_VEC_PAL_WORD_LAST  0x%04Xu' % pal[TRACK_WORDS_PAL - 1])
    lines.append('#define AM_VEC_PAL_WORD_FIRST 0x%04Xu' % pal[0])
    lines.append('#define AM_VEC_PAL_WORD_GAP1  0x%04Xu' % pal[1])
    lines.append('')
    lines.append('static const unsigned short am_vec_sector_words[AM_VEC_SECTOR_WORDS] = {')
    for i in range(0, SECTOR_WORDS, 8):
        row = ', '.join('0x%04Xu' % w for w in vector[i:i + 8])
        lines.append('    %s,' % row)
    lines.append('};')
    lines.append('')
    lines.append('#endif /* AMINDS_R0462_MFM_SECTOR_VECTORS_H */')
    text = '\n'.join(lines) + '\n'

    with open(os.path.join(here, 'mfm_sector_vectors.h'), 'w') as f:
        f.write(text)

    print('R0462 - independent MFM vectors (Gate 1 Sec 7.1(a))')
    print('===================================================')
    print('generator sha256   %s' % hashlib.sha256(
        open(os.path.abspath(__file__), 'rb').read()).hexdigest())
    print('header sha256      %s' % hashlib.sha256(text.encode()).hexdigest())
    print('')
    print('vector track       cylinder %d, side %d, sector %d (PAL)'
          % (VEC_CYL, VEC_SIDE, VEC_SECTOR))
    print('sector base word   %d' % base)
    print('PAL  track words   %d (gap %d)' % (TRACK_WORDS_PAL, GAP_WORDS_PAL))
    print('NTSC track words   %d (gap %d)' % (TRACK_WORDS_NTSC, GAP_WORDS_NTSC))
    print('PAL  track FNV-1a  0x%08X' % fnv1a32(pal))
    print('NTSC track FNV-1a  0x%08X' % fnv1a32(ntsc))
    print('wrap: last word    0x%04X   first word 0x%04X   gap word 1 0x%04X'
          % (pal[TRACK_WORDS_PAL - 1], pal[0], pal[1]))
    print('')
    print('the vector sector, 544 words, 8 per line:')
    for i in range(0, SECTOR_WORDS, 8):
        print('  %4d: %s' % (i, ' '.join('%04X' % w for w in vector[i:i + 8])))
    print('')
    info = bytes([0xFF, 2 * VEC_CYL + VEC_SIDE, VEC_SECTOR, SECTORS - VEC_SECTOR])
    sb = sector_bytes(VEC_CYL, VEC_SIDE, VEC_SECTOR,
                      sector_data(VEC_CYL, VEC_SIDE, VEC_SECTOR))
    print('info longword      %s' % info.hex().upper())
    print('header checksum    0x%08X' % xor_longs(sb[8:48]))
    print('data checksum      0x%08X' % xor_longs(sb[64:]))


if __name__ == '__main__':
    main()
