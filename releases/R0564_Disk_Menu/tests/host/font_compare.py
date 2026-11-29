#!/usr/bin/env python3
"""R0564 Gate 3, ADR-0086 D5.3 step (4) - the font provenance comparison.

Extends releases/R0564_Disk_Menu/docs/gate0/font_compare.py from flip_cal.c's
16 glyphs to the 95 coded glyphs (0x20..0x7E) of the menu's drawn font, read
from the generated table src/hal/rpi4/am_menu_font.c (the 96th, the
substitute, has no code point and is not compared).

Compared against EVERY 8x8 PSF font installed on this machine under
/usr/share/consolefonts, by character code (the same code point where the font
has it). For each font: the glyphs pixel-identical; and for each glyph the
least Hamming distance over shifts of -1, 0, +1 columns and -1, 0, +1 rows
(the project glyph shifted, pixels leaving the 8x8 cell lost, zero fill).

It prints DISTANCES, COUNTS AND NAMES ONLY - never a third-party glyph's bits.

Limit (R-DM-FONTCMP): only the fonts installed on this machine; no Topaz, no
ROM. A distance of 0 for a simple glyph is expected convergence with 2-pixel
stems in 8x8; the judgement is Francesco's.

Usage (from the repository root):
  python3 -I releases/R0564_Disk_Menu/tests/host/font_compare.py [table.c] [fontdir]
  python3 -I releases/R0564_Disk_Menu/tests/host/font_compare.py --require-min-distance N [table.c] [fontdir]

--require-min-distance N (R0564, Francesco's "A" of 2026-11-17): the pass/fail
mode. After the report, it exits 1 if any compared glyph has a least distance
below N to any compared font over the nine shifts, and lists those glyphs
(character, least distance, the number of fonts reaching it; no bits). The
space (0x20) is EXEMPT: a blank cell cannot differ from another blank cell, so
it is reported but never fails. Exit 0 when every other glyph reaches N.
"""
# [Amended by R0572 (ADR-0086 Amendment A3.9, RATIFIED by Francesco 2026-11-25; spec 8.3 (4), R-DM-FONTCMP), the one kind of edit an older release's test file may
#  take: the generated table now also holds the SIX LIGHT GLYPHS at the codes 0x01-0x06 (under AM_EXT_DRIVES). They have no counterpart "by character code" (a console
#  font's U+0001 is not an icon), so each is compared with EVERY glyph of every installed 8x8 font, by the same least Hamming distance over the nine shifts, and is
#  subject to the same --require-min-distance rule. The 95 coded glyphs are compared exactly as before; the text above is kept.]
import gzip, os, re, sys

SHIFTS = [(dx, dy) for dy in (-1, 0, 1) for dx in (-1, 0, 1)]

def parse_psf(path):
    data = gzip.open(path, 'rb').read() if path.endswith('.gz') else open(path, 'rb').read()
    if data[:2] == b'\x36\x04':
        mode, h = data[2], data[3]
        w, n, off = 8, (512 if mode & 1 else 256), 4
        glyphs = [data[off + i*h: off + (i+1)*h] for i in range(n)]
        umap = {}
        if mode & 2:
            p, g = off + n*h, 0
            while g < n and p + 1 < len(data):
                v = data[p] | (data[p+1] << 8); p += 2
                if v == 0xFFFF: g += 1
                elif v == 0xFFFE:
                    while p + 1 < len(data) and (data[p] | (data[p+1] << 8)) != 0xFFFF: p += 2
                else: umap.setdefault(v, g)
        else:
            umap = {c: c for c in range(min(n, 256))}
        return w, h, glyphs, umap
    if data[:4] == b'\x72\xb5\x4a\x86':
        hdr = [int.from_bytes(data[4+4*i:8+4*i], 'little') for i in range(7)]
        _, hs, flags, n, cs, h, w = hdr
        glyphs = [data[hs + i*cs: hs + (i+1)*cs] for i in range(n)]
        umap = {}
        if flags & 1:
            p, g = hs + n*cs, 0
            while g < n and p < len(data):
                b = data[p]
                if b == 0xFF: g += 1; p += 1; continue
                if b == 0xFE:
                    while p < len(data) and data[p] != 0xFF: p += 1
                    continue
                ln = 1 if b < 0x80 else 2 if b < 0xE0 else 3 if b < 0xF0 else 4
                try: umap.setdefault(ord(data[p:p+ln].decode('utf-8')), g)
                except Exception: pass
                p += ln
        else:
            umap = {c: c for c in range(min(n, 256))}
        return w, h, glyphs, umap
    return None

def project_glyphs(src):
    text = open(src, encoding='utf-8', errors='replace').read()
    out = {}
    for code, body in re.findall(r'/\* 0x([0-9A-Fa-f]{2}) [^\n]*\*/\s*\{([^}]*)\}', text):
        rows = bytes(int(x, 16) for x in re.findall(r'0x[0-9A-Fa-f]{2}', body))
        if len(rows) == 8:
            out[int(code, 16)] = rows
    return out

def shift(g, dx, dy):
    # bit 7 = leftmost column. dx>0 moves ink right, dy>0 moves ink down.
    rows = []
    for r in g:
        r = (r >> dx) if dx > 0 else ((r << -dx) & 0xFF) if dx < 0 else r
        rows.append(r)
    if dy > 0: rows = [0]*dy + rows[:8-dy]
    elif dy < 0: rows = rows[-dy:] + [0]*(-dy)
    return bytes(rows)

def ham(a, b):
    return sum(bin(x ^ y).count('1') for x, y in zip(a, b))

def label(c):
    return {0x20: 'space'}.get(c, chr(c))

EXEMPT = {0x20: 'a blank cell cannot differ'}

def main():
    args = sys.argv[1:]
    need = None
    if args[:1] == ['--require-min-distance']:
        if len(args) < 2 or not args[1].isdigit():
            sys.stderr.write('usage: font_compare.py [--require-min-distance N] [table.c] [fontdir]\n')
            return 2
        need = int(args[1]); args = args[2:]
    src = args[0] if len(args) > 0 else 'src/hal/rpi4/am_menu_font.c'
    root = args[1] if len(args) > 1 else '/usr/share/consolefonts'
    mine = project_glyphs(src)
    fonts = []
    for f in sorted(os.listdir(root)):
        try: r = parse_psf(os.path.join(root, f))
        except Exception: r = None
        if r and r[0] == 8 and r[1] == 8:
            fonts.append((f, r))
    light = [c for c in sorted(mine) if 0x01 <= c <= 0x06]
    codes = sorted(c for c in mine if c not in light)
    # res[font][code] = (d0, dmin, shift of dmin, or None if no glyph)
    res = {}
    for name, (w, h, glyphs, umap) in fonts:
        res[name] = {}
        for c in codes:
            g = umap.get(c)
            if g is None or g >= len(glyphs):
                res[name][c] = None; continue
            fg = glyphs[g]
            d0 = ham(mine[c], fg)
            best = min((ham(shift(mine[c], dx, dy), fg), abs(dx) + abs(dy), (dx, dy)) for dx, dy in SHIFTS)
            best = (best[0], best[2])  # ties: the smallest shift wins (unshifted first)
            res[name][c] = (d0, best[0], best[1])
    L = []
    P = L.append
    P('R0564 font provenance comparison (ADR-0086 D5.3 (4); spec section 7)')
    P('table read: %s ; glyphs compared: %d coded (0x20..0x7E); the substitute has no code and is not compared' % (src, len(codes)))
    P('LIMIT (R-DM-FONTCMP): only the 8x8 fonts installed on this machine (%s); no Topaz, no ROM, no other source.' % root)
    P('Rule: pixel-identical by character code; and the least Hamming distance (pixels of 64) over shifts of -1,0,+1 column and row.')
    P('Distances, counts and names only; no third-party glyph bitmaps. Judgement is Francesco\'s.')
    P('')
    P('8x8 font files compared (%d):' % len(fonts))
    for name, _ in fonts: P('  ' + name)
    P('')
    P('SUMMARY per font: identical (distance 0, unshifted) / distance 0 after a shift only / distance 1 (shifted or not)')
    for name, _ in fonts:
        ident = [c for c in codes if res[name][c] and res[name][c][0] == 0]
        shz = [c for c in codes if res[name][c] and res[name][c][0] != 0 and res[name][c][1] == 0]
        one = [c for c in codes if res[name][c] and res[name][c][1] == 1]
        P('  %-30s identical %2d: %s' % (name, len(ident), ' '.join(label(c) for c in ident) or '-'))
        P('  %-30s   0 after shift only %2d: %s' % ('', len(shz), ' '.join('%s%s' % (label(c), res[name][c][2]) for c in shz) or '-'))
        P('  %-30s   distance 1 %2d: %s' % ('', len(one), ' '.join('%s%s' % (label(c), res[name][c][2]) for c in one) or '-'))
    P('')
    anyid = {}
    for name, _ in fonts:
        for c in codes:
            if res[name][c] and res[name][c][0] == 0: anyid.setdefault(c, []).append(name)
    P('Glyphs identical to the same code in at least one font: %d of %d' % (len(anyid), len(codes)))
    P('  ' + ' '.join('%s(%d)' % (label(c), len(anyid[c])) for c in sorted(anyid)))
    P('Maximum identical glyphs in any single font: %d' % max(len([1 for c in codes if res[n][c] and res[n][c][0] == 0]) for n, _ in fonts))
    # R0572: the light glyphs against every glyph of every font (distances, counts and names only)
    lres = {}
    for c in light:
        lres[c] = {}
        for name, (w, h, glyphs, umap) in fonts:
            lres[c][name] = min((ham(shift(mine[c], dx, dy), fg), abs(dx) + abs(dy), (dx, dy), gi) for gi, fg in enumerate(glyphs) for dx, dy in SHIFTS)[:3] if glyphs else None
    if light:
        P('')
        P('THE LIGHT GLYPHS (R0572, the codes 0x01-0x06, compared with EVERY glyph of every font above: least Hamming distance over the nine shifts; the glyph\'s position is not printed)')
        for c in light:
            vals = [(lres[c][n][0], n) for n, _ in fonts if lres[c][n]]
            least = min(v for v, _ in vals)
            P('glyph 0x%02X: least over all fonts, all glyphs and shifts: %d (reached by %d font(s))' % (c, least, sum(1 for v, _ in vals if v == least)))
            for n, _ in fonts:
                P('  %-30s %2d' % (n, lres[c][n][0] if lres[c][n] else -1))
    P('')
    P('PER GLYPH: least distance over shifts, per font; "(dx,dy)" is the shift of the project glyph that reaches it, shown when not (0,0);')
    P('"d0" the unshifted distance, shown when it differs from the least. "-" = the font has no glyph for the code.')
    for c in codes:
        P('')
        P('glyph 0x%02X %s' % (c, label(c)))
        best_all = min((res[n][c][1] for n, _ in fonts if res[n][c]), default=-1)
        P('  least over all fonts and shifts: %d (reached by %d font(s))' % (best_all, sum(1 for n, _ in fonts if res[n][c] and res[n][c][1] == best_all)))
        for name, _ in fonts:
            r = res[name][c]
            if r is None: P('  %-30s -' % name); continue
            d0, dm, sh = r
            extra = ''
            if sh != (0, 0): extra += ' shift (%d,%d)' % sh
            if d0 != dm: extra += ' d0=%d' % d0
            P('  %-30s %2d%s' % (name, dm, extra))
    if need is not None:
        P('')
        P('PASS/FAIL (--require-min-distance %d): a glyph fails if its least distance to any font, any shift, is below %d.' % (need, need))
        P('  exempt: ' + ', '.join('0x%02X %s (%s)' % (c, label(c), why) for c, why in sorted(EXEMPT.items())))
        fails = []
        for c in codes:
            if c in EXEMPT: continue
            vals = [res[n][c][1] for n, _ in fonts if res[n][c]]
            if not vals: continue
            least = min(vals)
            if least < need:
                fails.append('%s(%d,%d)' % (label(c), least, sum(1 for v in vals if v == least)))
        for c in light:
            vals = [lres[c][n][0] for n, _ in fonts if lres[c][n]]
            if vals and min(vals) < need:
                fails.append('0x%02X(%d,%d)' % (c, min(vals), sum(1 for v in vals if v == min(vals))))
        P('  failing %d: %s' % (len(fails), ' '.join(fails) or '-'))
        P('  "x(d,k)": glyph x, least distance d, reached by k font(s)')
        P('  RESULT: %s' % ('PASS' if not fails else 'FAIL'))
        print('\n'.join(L))
        return 1 if fails else 0
    print('\n'.join(L))
    return 0

sys.exit(main())
