#!/usr/bin/env python3
"""R0575 Gate 3: the PNG of the REAL panel (python3 -I render_real_png.py <dumpdir> <outdir>; stdlib only). The panel buffer (136 index rows x 640) is the DRIVER'S OWN render (dump_real_panel.c: the live composer,
the live am_fb_rpi4.c scratch copy, the font); this script only places it, doubling each index row, at (16, 120) of the 672 x 512 presented picture (the wide grant, am_fb_rpi4.c: px0 = (672 - 640) / 2, top row 120) and
scales by 2 (nearest). The palette is am_fb_rpi4.h's (05A FFF 002 F80, x -> x | x << 4). The backdrop is SYNTHETIC (Workbench 1.3's COLOR00 blue 05A with a title bar and two window frames, as in Gate 0's previews; NOT Denise
pixels). It also checks that the index buffer holds exactly the layout of spec 2.1 (the frame rows, the margin, 624 text pixels) before drawing, so a picture is never made from a wrong buffer.
Writes real_panel_s1.png, real_panel_s2.png, real_panel_s3.png (the 672 x 512 picture at 2 x) and real_panel_corner_s1.png (the upper-left corner at 8 x)."""
import os, struct, sys, zlib
PAL = [(0x00, 0x55, 0xAA), (0xFF, 0xFF, 0xFF), (0x00, 0x00, 0x22), (0xFF, 0x88, 0x00)]
SW, SH = 672, 512
def png(path, w, h, rows):
    raw = b''.join(b'\x00' + b''.join(bytes(p) for p in row) for row in rows)
    def chunk(t, d): return struct.pack('>I', len(d)) + t + d + struct.pack('>I', zlib.crc32(t + d) & 0xffffffff)
    open(path, 'wb').write(b'\x89PNG\r\n\x1a\n' + chunk(b'IHDR', struct.pack('>IIBBBBB', w, h, 8, 2, 0, 0, 0)) + chunk(b'IDAT', zlib.compress(raw, 9)) + chunk(b'IEND', b''))
def backdrop():
    b, wh, bk, og = PAL[0], PAL[1], (0, 0, 0), PAL[3]
    px = [[b] * SW for _ in range(SH)]
    def rect(x, y, w, h, c):
        for yy in range(y, y + h):
            for xx in range(x, x + w): px[yy][xx] = c
    def frame(x, y, w, h, c, t=2):
        rect(x, y, w, t, c); rect(x, y + h - t, w, t, c); rect(x, y, t, h, c); rect(x + w - t, y, t, h, c)
    rect(0, 0, SW, 22, wh); rect(10, 6, 150, 10, bk)
    frame(60, 60, 330, 250, wh); rect(60, 60, 330, 20, wh); rect(70, 66, 120, 8, bk)
    frame(430, 300, 200, 190, wh); rect(430, 300, 200, 20, wh); rect(440, 306, 90, 8, bk)
    frame(20, 440, 60, 50, og); rect(30, 450, 40, 30, wh)
    frame(600, 40, 50, 50, og)
    return px
def check_layout(idx):
    bad = 0
    for y in range(136):
        for x in range(640):
            v = idx[y * 640 + x]
            if y == 0 or y == 135 or x < 2 or x >= 638: want_set = (v == 1)
            elif y <= 3 or y >= 132 or x < 8 or x >= 632: want_set = (v == 0)
            else: want_set = True
            if not want_set: bad += 1
    return bad
def scale(px, k):
    out = []
    for row in px:
        r2 = [p for p in row for _ in range(k)]
        for _ in range(k): out.append(r2)
    return out
def main():
    d, o = sys.argv[1], sys.argv[2]
    os.makedirs(o, exist_ok=True)
    for scn in ('s1', 's2', 's3'):
        idx = open('%s/%s.idx' % (d, scn), 'rb').read()
        assert len(idx) == 640 * 136, 'the index buffer is 87,040 bytes'
        bad = check_layout(idx)
        if bad: raise SystemExit('[FAIL] %s: %d bytes of the real buffer break the layout of spec 2.1' % (scn, bad))
        px = backdrop()
        for y in range(136):
            for x in range(640):
                c = PAL[idx[y * 640 + x]]
                for dy in (0, 1): px[120 + 2 * y + dy][16 + x] = c      # one index row on two framebuffer rows
        png('%s/real_panel_%s.png' % (o, scn), SW * 2, SH * 2, scale(px, 2))
        if scn == 's1':
            crop = [row[0:120] for row in px[112:168]]
            png('%s/real_panel_corner_s1.png' % o, 120 * 8, 56 * 8, scale(crop, 8))
        print('[PASS] %s: the real buffer holds the layout of spec 2.1 (frame 1, margin 0, text region); picture written' % scn)
main()
