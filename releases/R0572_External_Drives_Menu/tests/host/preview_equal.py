#!/usr/bin/env python3
"""R0572 T-XD-FONT (e) / spec 14.6 (e): THE PREVIEW IS THE CODE'S. The tab row the C panel rendered (test_xd_panel's dump) equals, pixel for pixel,
the PNG renderer's (docs/gate1/render_preview.py.txt: draw_rows and tab_row, loaded by path) for the same rows: every selected tab, five light patterns.
usage: python3 -I preview_equal.py <dump> <render_preview.py.txt>        exit 0 iff every variant is equal"""
import importlib.util
import importlib.machinery
import sys

sys.dont_write_bytecode = True   # the renderer is loaded by path: leave no __pycache__ beside it
dump, rp = sys.argv[1], sys.argv[2]
loader = importlib.machinery.SourceFileLoader('render_preview', rp)
spec = importlib.util.spec_from_loader('render_preview', loader)
rpm = importlib.util.module_from_spec(spec)
loader.exec_module(rpm)
lines = open(dump, encoding='ascii').read().split('\n')
n = bad = 0
i = 0
while i + 8 < len(lines) and lines[i].startswith('tab '):
    _, t, _, a, b, c = lines[i].split()
    t, lights = int(t), [int(a), int(b), int(c), None]
    got = [bytes(int(ch) for ch in lines[i + 1 + r]) for r in range(8)]
    s, attr, span = rpm.tab_row(lights, t, count=(12 if t < 3 else None), pos=5)   # an unconnected selected tab shows no position (spec 2.1)
    img = rpm.draw_rows([(s, attr, span)])
    want = [img[2 * r][:352] for r in range(8)]   # R0575 (ADR-0086 A5): the tab row's cells 0..43 only (was the whole 640-pixel row); the count moved with the width
    n += 1
    if got != want:
        bad += 1
        print('  [FAIL] tab %d lights %s: the C render differs from the preview renderer' % (t, lights))
    i += 9
print('preview_equal: %d variants, %d differ' % (n, bad))
if n != 20:
    print('  [FAIL] expected 20 variants')
    bad += 1
sys.exit(1 if bad else 0)
