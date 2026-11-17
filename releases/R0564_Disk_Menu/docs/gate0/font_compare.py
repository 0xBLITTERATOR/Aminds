#!/usr/bin/env python3
"""R0564 Gate 0, item 4 - a PROTOTYPE of the font provenance comparison.

What it does: reads the project's own 8x8 glyphs (today the 16 drawn in
src/hal/rpi4/flip_cal.c:39-50, parsed from the source text, not retyped) and
compares each one with the glyph for the same character in every 8x8 PSF
console font installed on this machine (read-only, from /usr/share/consolefonts;
nothing is copied). For each project glyph it prints the smallest Hamming
distance (pixels that differ, 0..64) and how many fonts reach it.

It prints DISTANCES AND FONT NAMES ONLY - never a third-party glyph's bits -
so its output adds no third-party content to the repository.

Reading the result (the rule proposed for the release, not decided here):
a distance of 0 for a single simple glyph is EXPECTED convergence (an 8x8
block letter with 2-pixel strokes has few sensible forms) and is not evidence
of copying; what the record must show is that the SET as a whole is not one
font's set: the number of glyphs identical to any single font, per font.
Usage: python3 -I font_compare.py <path-to-flip_cal.c-or-font-source>
"""
import gzip, os, re, sys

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
    m = re.search(r'k_glyph_digit\[10\]\[8\]\s*=\s*\{(.*?)\};', text, re.S)
    if m:
        rows = re.findall(r'\{([^{}]*)\}', m.group(1))
        for d, r in enumerate(rows):
            out[str(d)] = bytes(int(x, 16) for x in re.findall(r'0x[0-9A-Fa-f]{2}', r))
    for ch, body in re.findall(r'k_glyph_([A-Z])\[8\]\s*=\s*\{([^}]*)\}', text):
        out[ch] = bytes(int(x, 16) for x in re.findall(r'0x[0-9A-Fa-f]{2}', body))
    return out

def ham(a, b):
    return sum(bin(x ^ y).count('1') for x, y in zip(a, b))

def main():
    mine = project_glyphs(sys.argv[1])
    fonts = []
    root = '/usr/share/consolefonts'
    for f in sorted(os.listdir(root)):
        try:
            r = parse_psf(os.path.join(root, f))
        except Exception:
            r = None
        if r and r[0] == 8 and r[1] == 8:
            fonts.append((f, r))
    print('project glyphs read from %s: %d (%s)' % (sys.argv[1], len(mine), ' '.join(sorted(mine))))
    print('8x8 PSF fonts installed under %s: %d' % (root, len(fonts)))
    same_per_font = {}
    for ch in sorted(mine):
        best, who = 65, []
        for name, (w, h, glyphs, umap) in fonts:
            g = umap.get(ord(ch))
            if g is None or g >= len(glyphs): continue
            d = ham(mine[ch], glyphs[g])
            if d == 0: same_per_font.setdefault(name, []).append(ch)
            if d < best: best, who = d, [name]
            elif d == best: who.append(name)
        print('  %s  min distance %2d px of 64, reached by %d font(s)' % (ch, best, len(who)))
    print('glyphs identical to the same character, per font (of %d):' % len(mine))
    for name in sorted(same_per_font, key=lambda k: -len(same_per_font[k]))[:12]:
        print('  %-32s %d  (%s)' % (name, len(same_per_font[name]), ' '.join(same_per_font[name])))
    if not same_per_font: print('  none')

main()
