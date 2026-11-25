#!/usr/bin/env python3
"""Generate src/hal/rpi4/am_menu_font.{c,h} from the drawing am_menu_font.txt.

R0564 (ADR-0086 D5.3 (3); spec releases/R0564_Disk_Menu/specs/disk_menu.md
section 7). The drawing is the source; the byte table is generated, never
hand-typed, and this script is committed so it can be regenerated and checked.

It enforces the rules mechanically, exactly as the spec's section 7 lists:
  - exactly 96 glyphs, in order: '@20'..'@7E' then '@sub';
  - each glyph exactly 8 lines of exactly 8 characters, '#' or '.';
  - column 7 empty in every glyph (the horizontal gutter);
  - row 7 empty except for the glyphs g j p q y (the descender row).
Nothing else is mechanical (stroke widths, legibility: his eye at boot 4).

[Amended by R0572 (ADR-0086 Amendment A3.9, RATIFIED by Francesco 2026-11-25; spec 8.6): the drawing holds SIX more glyphs after '@sub', the two-cell
drive light: '@01' .. '@06' (OFF left and right, LIT left and right, WRITE left and right). The rules grow to 102 glyphs in order ('@20'..'@7E', '@sub',
'@01'..'@06'); column 7 is empty in every glyph EXCEPT the left halves 01, 03 and 05 (a declared exception: the two cells are one picture); row 7 is empty
in all six. The generated table carries the six rows, and the header AM_MENU_FONT_COUNT 102, UNDER `#ifdef AM_EXT_DRIVES`: without the option the table
is today's 96 glyphs and the preprocessed output holds no #ifdef text.]

A header is '@XX name' (XX two upper-case hex digits) or '@sub name'; for a
letter the name must be that letter, so a glyph drawn under the
wrong header is caught. Blank lines and ';' lines are allowed between glyphs
and before the first one (the rules and the provenance statement).

Bit 7 of a table byte is the leftmost column (column 0).

Usage (from the repository root):
    python3 -I tools/gen_menu_font.py            write the two files
    python3 -I tools/gen_menu_font.py --check    regenerate to memory; exit 1
                                                 if the committed files differ
"""
import hashlib
import os
import sys

ROOT = os.path.normpath(os.path.join(os.path.dirname(os.path.abspath(__file__)), '..'))
DRAWING = 'src/hal/rpi4/am_menu_font.txt'
OUT_C = 'src/hal/rpi4/am_menu_font.c'
OUT_H = 'src/hal/rpi4/am_menu_font.h'
GEN_LINE = 'python3 -I tools/gen_menu_font.py'

FIRST, LAST = 0x20, 0x7E
COUNT = LAST - FIRST + 2          # 95 printable + the substitute = 96
SUB = COUNT - 1                   # index 95
LIGHT = ['01', '02', '03', '04', '05', '06']   # R0572: the two-cell light, left half of form f = 0x01 + 2f, right half 0x02 + 2f
LIGHT_NAMES = ['light_off_left', 'light_off_right', 'light_lit_left', 'light_lit_right', 'light_write_left', 'light_write_right']
LIGHT_LEFT = {'01', '03', '05'}   # the declared exception: a left half may use column 7
TOTAL = COUNT + len(LIGHT)        # 102
DESCENDERS = set('gjpqy')         # ADR-0086 D5.3 (2): the only users of row 7
W = H = 8
GUTTER_COL = 7
DESCENDER_ROW = 7


class DrawingError(Exception):
    pass


def expected_headers():
    """The 102 header codes, in order: '20'..'7E', then 'sub', then '01'..'06' (R0572)."""
    return ['%02X' % c for c in range(FIRST, LAST + 1)] + ['sub'] + LIGHT


def parse(text):
    """Return a list of (code, name, rows) in file order; rows are 8 strings."""
    glyphs = []
    cur = None
    for lineno, raw in enumerate(text.splitlines(), 1):
        line = raw.rstrip('\r')
        if cur is not None and len(cur[2]) < H:
            if len(line) != W or set(line) - set('#.'):
                raise DrawingError('%s:%d: glyph @%s row %d must be 8 characters of "#" and ".", got %r'
                                   % (DRAWING, lineno, cur[0], len(cur[2]), line))
            cur[2].append(line)
            continue
        if line.strip() == '' or line.startswith(';'):
            continue
        if not line.startswith('@'):
            raise DrawingError('%s:%d: expected a header "@XX name", a blank or a ";" line, got %r'
                               % (DRAWING, lineno, line))
        parts = line[1:].split(None, 1)
        if len(parts) != 2:
            raise DrawingError('%s:%d: a header is "@XX name": %r' % (DRAWING, lineno, line))
        cur = (parts[0], parts[1].strip(), [])
        glyphs.append(cur)
    if cur is not None and len(cur[2]) < H:
        raise DrawingError('%s: glyph @%s has %d rows, not 8 (end of file)' % (DRAWING, cur[0], len(cur[2])))
    return glyphs


def check(glyphs):
    """The mechanical rules of spec section 7. Raises DrawingError."""
    want = expected_headers()
    got = [g[0] for g in glyphs]
    if len(glyphs) != TOTAL:
        raise DrawingError('%s: %d glyphs, not %d' % (DRAWING, len(glyphs), TOTAL))
    for i, (code, name, rows) in enumerate(glyphs):
        if code != want[i]:
            raise DrawingError('%s: glyph %d has header @%s, expected @%s (96 glyphs in order)'
                               % (DRAWING, i, code, want[i]))
        if i > SUB and name != LIGHT_NAMES[i - COUNT]:
            raise DrawingError('%s: glyph @%s is named %r, expected %r' % (DRAWING, code, name, LIGHT_NAMES[i - COUNT]))
        ch = chr(FIRST + i) if i < SUB else None
        if ch is not None and ch.isalpha() and name != ch:
            raise DrawingError('%s: glyph @%s is named %r, expected %r' % (DRAWING, code, name, ch))
        for r, row in enumerate(rows):
            if row[GUTTER_COL] != '.' and code not in LIGHT_LEFT:
                raise DrawingError('%s: glyph @%s %s: column 7 (the horizontal gutter) has ink in row %d'
                                   % (DRAWING, code, name, r))
        if '#' in rows[DESCENDER_ROW] and (ch is None or ch not in DESCENDERS):
            raise DrawingError('%s: glyph @%s %s: row 7 (the descender row) has ink; only g j p q y may'
                               % (DRAWING, code, name))
    assert got == want


def to_bytes(rows):
    """Eight bytes, bit 7 = column 0 (the leftmost)."""
    out = []
    for row in rows:
        b = 0
        for col, px in enumerate(row):
            if px == '#':
                b |= 0x80 >> col
        out.append(b)
    return out


def glyph_label(i, name):
    if i == SUB:
        return 'substitute (every byte outside 0x20..0x7E)'
    ch = chr(FIRST + i)
    shown = ch if ch not in '\\/*' else name
    return "0x%02X '%s' %s" % (FIRST + i, shown, name) if ch != ' ' else '0x20 space'


def render(glyphs, digest):
    head = '''/*
 * %%s - GENERATED by tools/gen_menu_font.py from %s. Do not edit.
 *
 * R0564, the disk menu's font (ADR-0086 D5; spec section 7). The drawing is
 * the source; this table is generated from it, never hand-typed. The rules
 * and the provenance statement are at the top of the drawing.
 *
 * drawing sha256: %s
 * generated by:   %s   (from the repository root)
 * checked by:     %s --check
 */
''' % (DRAWING, digest, GEN_LINE, GEN_LINE)

    h = (head % 'am_menu_font.h') + '''#ifndef AMINDS_AM_MENU_FONT_H
#define AMINDS_AM_MENU_FONT_H

#include <stdint.h>

#define AM_MENU_FONT_FIRST  0x%02Xu   /* the first printable code drawn */
#define AM_MENU_FONT_LAST   0x%02Xu   /* the last printable code drawn */
#ifdef AM_EXT_DRIVES
#define AM_MENU_FONT_COUNT  %du      /* 95 printable glyphs + the substitute + the six light glyphs (R0572, ADR-0086 A3.9) */
#else
#define AM_MENU_FONT_COUNT  %du       /* 95 printable glyphs + the substitute */
#endif
#define AM_MENU_FONT_SUB    %du       /* the substitute's index (a hollow box) */
#ifdef AM_EXT_DRIVES
#define AM_MENU_FONT_LIGHT  0x01u      /* R0572: the six light glyphs are the codes 0x01-0x06, table indexes SUB + 1 .. SUB + 6 */
#endif
#define AM_MENU_FONT_H      8u        /* rows of a glyph; row 7 the descender row */

/*
 * One glyph is 8 bytes, row 0 first; bit 7 of a byte is the leftmost column.
 * Index ch - 0x20 for 0x20..0x7E; index 95 is the substitute; with AM_EXT_DRIVES
 * index 95 + ch for the codes 0x01..0x06 (the drive light, R0572).
 */
extern const uint8_t am_menu_font[AM_MENU_FONT_COUNT][AM_MENU_FONT_H];

/* The glyph's eight rows for ch: 0x20..0x7E its own, any other byte the
 * substitute (CP437 bytes at or above 0x80 included; ADR-0086 D5.1). */
const uint8_t *am_menu_font_glyph(uint8_t ch);

#endif /* AMINDS_AM_MENU_FONT_H */
''' % (FIRST, LAST, TOTAL, COUNT, SUB)

    body = []
    for i, (code, name, rows) in enumerate(glyphs):
        bs = to_bytes(rows)
        if i == COUNT:
            body.append('#ifdef AM_EXT_DRIVES\n')   # R0572: the six light glyphs exist only with the option
        if i >= COUNT:
            body.append('    /* 0x%s %s */\n' % (code, name))
        else:
            body.append('    /* %s */\n' % glyph_label(i, name))
        body.append('    { ' + ', '.join('0x%02Xu' % b for b in bs) + ' },\n')
        for row in rows:
            body.append('    /*   %s */\n' % row)
    body.append('#endif /* AM_EXT_DRIVES */\n')

    c = (head % 'am_menu_font.c') + '''#include "am_menu_font.h"

const uint8_t am_menu_font[AM_MENU_FONT_COUNT][AM_MENU_FONT_H] = {
''' + ''.join(body) + '''};

const uint8_t *am_menu_font_glyph(uint8_t ch)
{
    if (ch >= AM_MENU_FONT_FIRST && ch <= AM_MENU_FONT_LAST) {
        return am_menu_font[ch - AM_MENU_FONT_FIRST];
    }
#ifdef AM_EXT_DRIVES
    if (ch >= 0x01u && ch <= 0x06u) {
        return am_menu_font[AM_MENU_FONT_SUB + ch];
    }
#endif
    return am_menu_font[AM_MENU_FONT_SUB];
}
'''
    return c, h


def main(argv):
    if argv not in ([], ['--check']):
        sys.stderr.write('usage: %s [--check]\n' % GEN_LINE)
        return 2
    data = open(os.path.join(ROOT, DRAWING), 'rb').read()
    digest = hashlib.sha256(data).hexdigest()
    try:
        glyphs = parse(data.decode('ascii'))
        check(glyphs)
    except (DrawingError, UnicodeDecodeError) as e:
        sys.stderr.write('gen_menu_font: RULE FAILED: %s\n' % e)
        return 1
    c, h = render(glyphs, digest)
    outs = [(OUT_C, c), (OUT_H, h)]
    if argv == ['--check']:
        bad = 0
        for path, text in outs:
            full = os.path.join(ROOT, path)
            try:
                cur = open(full, 'r', newline='').read()
            except OSError:
                cur = None
            if cur != text:
                sys.stderr.write('gen_menu_font: %s differs from the drawing (regenerate)\n' % path)
                bad = 1
        if not bad:
            print('gen_menu_font: rules PASS (102 glyphs: 96 + the six light glyphs under AM_EXT_DRIVES; 8x8, column 7 empty but for the light\'s left halves 01 03 05, row 7 only g j p q y); '
                  '%s and %s match %s (sha256 %s)' % (OUT_C, OUT_H, DRAWING, digest))
        return bad
    for path, text in outs:
        with open(os.path.join(ROOT, path), 'w', newline='') as f:
            f.write(text)
    print('gen_menu_font: rules PASS; wrote %s and %s from %s (sha256 %s)' % (OUT_C, OUT_H, DRAWING, digest))
    return 0


if __name__ == '__main__':
    sys.exit(main(sys.argv[1:]))
