#!/usr/bin/env python3 -I
"""Per-stretch series from an .idle file: for each block of `step` windows (1 window = 1 s of Amiga time = 50 fields), the idle share of all clocks for V0-B (strict), V1-B (audio counter closed-form),
V3-B (all countdowns closed-form), V3-A (cut at every 68000 bus cycle), the share of clocks in V3-B runs of >= 4 and >= 8 (minus the first clock of each run), and the share of clocks in which the Blitter,
the bitplane DMA, the Copper changed their state. usage: series_idle.py file step"""
import sys
sys.path.insert(0, __import__('os').path.dirname(__import__('os').path.abspath(__file__)))
from analyse_idle import load, agg, skippable
fn, step = sys.argv[1], int(sys.argv[2])
W = load(fn); n = max(W) + 1
print("t(s)         V0-B   V1-B   V3-B   V3-A | V3-B runs>=4  >=8 | field groups changed: bpl   cop   blt   aud")
for w0 in range(0, n, step):
    tot, V, ot, oi, H, G = agg(W, w0, min(w0 + step, n))
    if not tot: continue
    f = lambda k: V[k][0] / tot * 100
    s = lambda k, L: skippable(V[k][1], V[k][2], L) / tot * 100
    print(f"{w0:4d}-{min(w0+step,n)-1:<4d}        {f(1):5.1f} {f(4):6.1f} {f(10):6.1f} {f(9):6.1f} | {s(10,4):10.1f} {s(10,8):6.1f} | {G[4]/tot*100:20.1f} {G[5]/tot*100:5.1f} {G[12]/tot*100:5.1f} {G[7]/tot*100:5.1f}")
