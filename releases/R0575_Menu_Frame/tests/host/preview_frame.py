#!/usr/bin/env python3
"""R0575 Gate 0 - the PC previews of the F12 panel's frame variants (stdlib only; python3 -I preview_frame.py <dumpdir> <outdir>).

WHAT IS REAL AND WHAT IS PROPOSED
  Real (from run_dump.sh / dump_panel.c, which run the project's own code on the host): the text of every row (am_dm_row_text, the shipped composer with
  AM_EXT_DRIVES), the panel's index buffer (am_fb_panel_set_row_span + am_fb_panel_render of src/hal/rpi4/am_fb_rpi4.c) and the font (am_menu_font.c).
  This script first RE-DRAWS every row from the dumped cells, attributes, spans and glyph bytes by the draw rule (fb_panel_draw_row) and requires the
  result to equal the real buffer byte for byte; only then does it lay anything out.
  Proposed (NOT in the code; this release's subject): the frame. It is laid over / around the real buffer here: border pixels, margin pixels, the
  grown rectangle. Variant B's 78-column text is the real composer built with AM_DM_COLS 78 (a scratch copy; src/ untouched).
  Synthetic: the backdrop (a stand-in for the guest's picture: Workbench 1.3's COLOR00 blue 05A with a title bar and two window frames; NOT Denise pixels)
  and the catalogue names. The panel's palette is am_fb_rpi4.h:130 (05A FFF 002 F80), expanded x -> x | (x << 4) (am_fb_rpi4.c expand_12_to_xrgb8888).
GEOMETRY (framebuffer pixels, the 672 x 512 presented rectangle of the wide grant; a pixel is one column and one row, a panel row is stored once and drawn on two rows)
  BASE  640 x 256 at (16, 128)                                  80 x 16 cells
  V1    640 x 272 at (16, 120), border 2 px, margin m px          (80 - k) x 16 cells: m 2 -> 79 columns, m 6 -> 78, m 10 -> 77; text at the old rows, 2 + m pixels from the edge
  V2    (640 + 2 (2 + m)) x 272 at (16 - 2 - m, 120), border 2 px   80 x 16 cells, text exactly where it is today (m 6: 656 wide at x 8)
  V3    640 x 256 at (16, 128), border 2 px over the edge pixels    80 x 16 cells, the edge pixels of the text overwritten
Default m = 6; the V1 margins previewed are 2, 6 and 10.
"""
import os, struct, sys, zlib

PAL12 = [0x05A, 0xFFF, 0x002, 0xF80]
def rgb(v): return (((v >> 8) & 15) * 17, ((v >> 4) & 15) * 17, (v & 15) * 17)
PAL = [rgb(v) for v in PAL12]
BG, FG, RULE, BAR = 0, 1, 2, 3
SW, SH = 672, 512
BORDER = 2          # fb pixels
MARGIN = 6          # fb pixels between the border and the text area (the default; V1 also at 2 and 10)
COLS_OF = {2: 79, 6: 78, 10: 77}   # V1: 640 - 2 (2 + m) = 8 x columns

def png(path, w, h, pix):    # pix: list of rows of (r,g,b) tuples
    raw = b''.join(b'\x00' + b''.join(bytes(p) for p in row) for row in pix)
    def chunk(t, d): return struct.pack('>I', len(d)) + t + d + struct.pack('>I', zlib.crc32(t + d) & 0xffffffff)
    open(path, 'wb').write(b'\x89PNG\r\n\x1a\n' + chunk(b'IHDR', struct.pack('>IIBBBBB', w, h, 8, 2, 0, 0, 0)) + chunk(b'IDAT', zlib.compress(raw, 9)) + chunk(b'IEND', b''))

def load(d, scn, cols):
    L = open('%s/%s_%d.cells' % (d, scn, cols)).read().split('\n')
    cells = [[int(L[r][2 * i:2 * i + 2], 16) for i in range(80)] for r in range(16)]
    meta = [tuple(int(x) for x in L[16 + r].split()) for r in range(16)]
    gl = open('%s/%s_%d.glyph' % (d, scn, cols), 'rb').read()
    glyph = [[list(gl[(r * 80 + c) * 8:(r * 80 + c) * 8 + 8]) for c in range(80)] for r in range(16)]
    idx = open('%s/%s_%d.idx' % (d, scn, cols), 'rb').read()
    return cells, meta, glyph, idx

def redraw(cells, meta, glyph):
    """fb_panel_draw_row (AM_EXT_DRIVES form), re-implemented; returns (idx bytes, ink mask bytes), 640 x 128 each."""
    out = bytearray(640 * 128); ink = bytearray(640 * 128)
    for r in range(16):
        attr, c0, c1 = meta[r]
        for ir in range(8):
            o = (r * 8 + ir) * 640
            if attr == 2:
                v = RULE if ir in (3, 4) else BG
                out[o:o + 640] = bytes([v]) * 640
                continue
            for c in range(80):
                code = cells[r][c]
                if attr == 1 or c0 <= c < c1: fg, bg = BG, BAR
                else: fg, bg = (BAR if code in (5, 6) else FG), BG
                bits = glyph[r][c][ir]
                for k in range(8):
                    on = (bits >> (7 - k)) & 1
                    out[o + c * 8 + k] = fg if on else bg
                    ink[o + c * 8 + k] = on
    return bytes(out), bytes(ink)

def doubled(buf, x0, x1, w=640):   # columns [x0, x1) of a 128-row index image -> list of 256 rows of index lists
    rows = []
    for y in range(128):
        row = list(buf[y * w + x0:y * w + x1]); rows.append(row); rows.append(row)
    return rows

def backdrop(kind):
    if kind == 'black': return [[(0, 0, 0)] * SW for _ in range(SH)]
    if kind == 'white': return [[(0xEE, 0xEE, 0xEE)] * SW for _ in range(SH)]
    b = rgb(0x05A); wh = rgb(0xFFF); bk = (0, 0, 0); og = rgb(0xF80)
    px = [[b] * SW for _ in range(SH)]
    def rect(x, y, w, h, c):
        for yy in range(y, y + h):
            for xx in range(x, x + w): px[yy][xx] = c
    def frame(x, y, w, h, c, t=2):
        rect(x, y, w, t, c); rect(x, y + h - t, w, t, c); rect(x, y, t, h, c); rect(x + w - t, y, t, h, c)
    rect(0, 0, SW, 22, wh); rect(10, 6, 150, 10, bk)                  # a title bar and its text block
    frame(60, 60, 330, 250, wh); rect(60, 60, 330, 20, wh); rect(70, 66, 120, 8, bk)   # a window under the panel's top-left
    frame(430, 300, 200, 190, wh); rect(430, 300, 200, 20, wh); rect(440, 306, 90, 8, bk)   # a window under the panel's bottom-right
    frame(20, 440, 60, 50, og); rect(30, 450, 40, 30, wh)             # an icon at the lower left, outside the panel
    frame(600, 40, 50, 50, og)                                        # an icon at the upper right, outside the panel
    return px

FONT = None
def label(px, x, y, text, c):
    """text in the project's font, 8 columns x 16 rows a glyph (one column, two rows a font pixel, as the panel's)."""
    for i, ch in enumerate(text):
        g = FONT[ord(ch)]
        for ir in range(8):
            for k in range(8):
                if (g[ir] >> (7 - k)) & 1:
                    for dy in (0, 1): px[y + 2 * ir + dy][x + 8 * i + k] = c

def panel_image(variant, m, d, scn, edge):
    """Returns (w, h, x, y, rows-of-RGB, lost_ink) for the variant; m = the margin in pixels."""
    cells, meta, glyph, idx80 = load(d, scn, 80)
    if variant == 'base':
        rows = doubled(idx80, 0, 640); return 640, 256, 16, 128, [[PAL[i] for i in r] for r in rows], 0
    if variant == '3':
        rows = [[PAL[i] for i in r] for r in doubled(idx80, 0, 640)]
        _, ink80 = redraw(cells, meta, glyph)
        inkrows = doubled(ink80, 0, 640)
        lost = 0
        for y in range(256):
            for x in range(640):
                if x < BORDER or x >= 640 - BORDER or y < BORDER or y >= 256 - BORDER:
                    if inkrows[y][x]: lost += 1
                    rows[y][x] = edge
        return 640, 256, 16, 128, rows, lost
    pad = BORDER + m
    if variant == '1':
        k = COLS_OF[m]; w, h = 640, 256 + 2 * pad
        _, _, _, idxk = load(d, scn, k)
        txt = doubled(idxk, 0, 8 * k)
        tw, x0 = 8 * k, 16
    elif variant == '2':
        w, h = 640 + 2 * pad, 256 + 2 * pad
        txt = doubled(idx80, 0, 640); tw, x0 = 640, 16 - pad
    else:
        raise SystemExit('variant')
    rows = [[PAL[BG]] * w for _ in range(h)]
    for y in range(256):
        for x in range(tw): rows[pad + y][pad + x] = PAL[txt[y][x]]
    for y in range(h):
        for x in range(w):
            if x < BORDER or x >= w - BORDER or y < BORDER or y >= h - BORDER: rows[y][x] = edge
    return w, h, x0, 120, rows, 0

def compose(variant, d, scn, back, edge, m=MARGIN):
    w, h, x, y, rows, lost = panel_image(variant, m, d, scn, edge)
    px = backdrop(back)
    for yy in range(h):
        px[y + yy][x:x + w] = rows[yy]
    return px, (w, h, x, y), lost

def scale(px, k):
    out = []
    for row in px:
        r2 = [p for p in row for _ in range(k)]
        for _ in range(k): out.append(r2)
    return out

def crop(px, x, y, w, h): return [row[x:x + w] for row in px[y:y + h]]

def main():
    global FONT
    d, outd = sys.argv[1], sys.argv[2]
    os.makedirs(outd, exist_ok=True)
    fb = open(d + '/font.bin', 'rb').read(); FONT = [list(fb[8 * c:8 * c + 8]) for c in range(256)]
    # 1. the re-draw must equal the real renderer's buffers (80 and 78 columns, every scenario)
    for scn in ('s1', 's2', 's3'):
        for cols in (80, 79, 78, 77):
            cells, meta, glyph, idx = load(d, scn, cols)
            if redraw(cells, meta, glyph)[0] != idx: raise SystemExit('[FAIL] the re-draw of %s_%d differs from the real buffer' % (scn, cols))
    print('[PASS] the re-draw equals the real panel buffer for s1, s2, s3 at 80, 79, 78 and 77 columns')
    # 2. the font facts: which glyph pixels lie on the edge cells' outer 2 px / 1 px
    used = [c for c in list(range(1, 7)) + list(range(0x20, 0x7F)) + [0x7F]]
    def cnt(f): return [c for c in used if f(FONT[c])]
    left2 = cnt(lambda g: any(r & 0xC0 for r in g)); right2 = cnt(lambda g: any(r & 0x03 for r in g))
    top1 = cnt(lambda g: g[0] != 0); bot1 = cnt(lambda g: g[7] != 0)
    left1 = cnt(lambda g: any(r & 0x80 for r in g)); right1 = cnt(lambda g: any(r & 0x01 for r in g))
    print('font (%d glyphs: 0x01-0x06, 0x20-0x7E, the substitute 0x7F): ink in the 2 leftmost pixel columns %d, 1 leftmost %d; 2 rightmost %d, 1 rightmost %d; glyph row 0 %d; glyph row 7 %d'
          % (len(used), len(left2), len(left1), len(right2), len(right1), len(top1), len(bot1)))
    print('  glyphs with ink in the 2 leftmost columns:', ''.join(chr(c) if 0x20 <= c < 0x7F else '<%02x>' % c for c in left2))
    print('  glyphs with ink in the 2 rightmost columns:', ''.join(chr(c) if 0x20 <= c < 0x7F else '<%02x>' % c for c in right2))
    print('  glyphs with ink in glyph row 7 (descender row):', ''.join(chr(c) if 0x20 <= c < 0x7F else '<%02x>' % c for c in bot1))
    # 2b. what variant 3's 2 px border overwrites, by edge, per scenario (ink pixels on the doubled 640 x 256 panel; a panel row stored once = 2 pixels)
    for scn in ('s1', 's2', 's3'):
        cells, meta, glyph, idx = load(d, scn, 80)
        _, ink = redraw(cells, meta, glyph)
        e = {'left': 0, 'right': 0, 'top': 0, 'bottom': 0}; rowsl = {}
        for y in range(128):
            for x in range(640):
                if ink[y * 640 + x]:
                    for name, hit in (('left', x < 2), ('right', x >= 638), ('top', y < 1), ('bottom', y >= 127)):
                        if hit: e[name] += 2; rowsl.setdefault((name, y // 8), 0); rowsl[(name, y // 8)] += 2
        print('V3 overwrites in %s (ink pixels, doubled rows): %s; by text row: %s' % (scn, e, sorted(rowsl.items())))
    # 3. the images
    W = PAL[FG]
    for scn in ('s1', 's2', 's3'):
        for v in ('base', '1', '2', '3'):
            px, g, lost = compose(v, d, scn, 'wb', W)
            if v == '3': print('variant 3, scenario %s: %d glyph-ink pixels overwritten by the border (framebuffer pixels)' % (scn, lost))
            png('%s/%s_%s.png' % (outd, 'baseline' if v == 'base' else 'var%s' % v, scn), SW * 2, SH * 2, scale(px, 2))
    # the overview: today and the three variants, scenario s1, 1 x (a 1344 x 1024 sheet)
    tiles = []
    for v, name in (('base', 'TODAY'), ('1', 'V1 BORDER + MARGIN, 78 COLS'), ('2', 'V2 GROWN PANEL, 80 COLS'), ('3', 'V3 BORDER ONLY, 80 COLS')):
        px, g, lost = compose(v, d, 's1', 'wb', W)
        label(px, 170, 3, name, PAL[BG]); tiles.append(px)
    sheet = [tiles[0][y] + tiles[1][y] for y in range(SH)] + [tiles[2][y] + tiles[3][y] for y in range(SH)]
    png(outd + '/overview_s1.png', SW * 2, SH * 2, sheet)
    # the corners, 6 x: the panel's upper left corner of today, V1, V2, V3 (scenario s1: the selected tab F1 and its lights, the drive row)
    def sheet4(parts, gapc=(0x20, 0x20, 0x20), gp=6):
        rows = []
        for a, b in ((parts[0], parts[1]), (parts[2], parts[3])):
            for ya, yb in zip(a, b): rows.append(ya + [gapc] * gp + yb)
            rows.extend([[gapc] * len(rows[-1])] * gp)
        return rows
    parts = [scale(crop(compose(v, d, 's1', 'wb', W)[0], 0, 112, 120, 56), 6) for v in ('base', '1', '2', '3')]
    rows = sheet4(parts); png(outd + '/corners_upperleft_s1.png', len(rows[0]), len(rows), rows)
    parts = [scale(crop(compose(v, d, 's1', 'wb', W)[0], 0, 360, 190, 48), 4) for v in ('base', '1', '2', '3')]
    rows = sheet4(parts); png(outd + '/corners_lowerleft_s1.png', len(rows[0]), len(rows), rows)
    # the worst case s2 for today, V1 and V2: the names that V1 cuts (77 and 67 characters), side by side, the text rows 4..9 only
    parts = [scale(crop(compose(v, d, 's2', 'wb', W)[0], 0, 160, 672, 160), 2) for v in ('base', '1', '2', '3')]
    rows = []
    for p in parts: rows.extend(p)
    png(outd + '/names_s2.png', len(rows[0]), len(rows), rows)
    # V1's three margins (2, 6, 10 px = 79, 78, 77 columns) beside today
    tiles = []
    for m, name in ((None, 'TODAY'), (2, 'V1 MARGIN 2 PX, 79 COLS'), (6, 'V1 MARGIN 6 PX, 78 COLS'), (10, 'V1 MARGIN 10 PX, 77 COLS')):
        px, g, lost = compose('base' if m is None else '1', d, 's1', 'wb', W, m or MARGIN)
        label(px, 170, 3, name, PAL[BG]); tiles.append(px)
    sheet = [tiles[0][y] + tiles[1][y] for y in range(SH)] + [tiles[2][y] + tiles[3][y] for y in range(SH)]
    png(outd + '/margins_V1_s1.png', SW * 2, SH * 2, sheet)
    # colours (V1, margin 6, s1): white, orange and the panel's dark blue (index 2) on the Workbench blue; white, orange and dark on black; white and dark on a light backdrop
    tiles = []
    for nm, ec, back in (('WHITE ON WB BLUE', PAL[FG], 'wb'), ('ORANGE ON WB BLUE', PAL[BAR], 'wb'), ('DARK ON WB BLUE', PAL[RULE], 'wb'), ('WHITE ON BLACK', PAL[FG], 'black'), ('ORANGE ON BLACK', PAL[BAR], 'black'), ('DARK ON BLACK', PAL[RULE], 'black'), ('WHITE ON LIGHT', PAL[FG], 'white'), ('DARK ON LIGHT', PAL[RULE], 'white')):
        px, g, lost = compose('1', d, 's1', back, ec)
        label(px, 170, 3, 'V1 ' + nm, (0xFF, 0xFF, 0xFF) if back == 'black' else (PAL[BG] if back == 'wb' else (0, 0, 0))); tiles.append(px)
    sheet = []
    for a, b in ((0, 1), (2, 3), (4, 5), (6, 7)):
        for y in range(SH): sheet.append(tiles[a][y] + tiles[b][y])
    png(outd + '/colours_V1_s1.png', SW * 2, SH * 4, sheet)

main()
