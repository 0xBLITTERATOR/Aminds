#!/usr/bin/env python3 -I
"""Markdown tables for the idle-skip note from the four .idle files. usage: make_tables.py dir"""
import sys, os
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from analyse_idle import load, agg, skippable
d = sys.argv[1]
jobs = [("*Spooky Town* forest t = 30-44", "spooky", 30, 45), ("*Spooky Town* cathedral t = 115-124", "spooky", 115, 125),
        ("*Spooky Town* credits t = 300-349", "spooky", 300, 350), ("*Spooky Town* calm t = 60-94", "spooky", 60, 95),
        ("*Spooky Town* Denise-heavy t = 145-164", "spooky", 145, 165), ("*Spooky Town* quiet end t = 265-279", "spooky", 265, 280),
        ("*Spooky Town* whole run (350 s)", "spooky", 0, 351),
        ("*State of the Art* whole run (240 s)", "sota", 0, 241), ("*Capricorn One* whole run (240 s)", "capri", 0, 241), ("*Workbench 1.3* whole run (120 s)", "wb", 0, 121)]
print("| stretch | clocks (sampled) | origin: elapse / grant-wait / settle | idle V0 strict | idle V1 (audio counter) | idle V3 (audio + CIA + serial counters) | V3 clocks in level-A runs (cut at every 68000 bus cycle) of length >= 2, whole runs / of length 1 | clocks skippable, V3 level B, runs >= 2 / >= 4 / >= 8 / >= 32 (n-1 per run) | clocks in which: bitplane DMA / Copper / Blitter / audio changed state |")
print("|---|---:|---|---:|---:|---:|---:|---|---|")
for name, f, w0, w1 in jobs:
    W = load(os.path.join(d, f + ".idle")); tot, V, ot, oi, H, G = agg(W, w0, w1)
    p = lambda x: f"{x / tot * 100:.1f} %"
    from analyse_idle import bins
    def whole(k, L):
        lo = bins(); return sum(V[k][2][b] for b in range(1, 40) if lo[b][0] >= L) / tot * 100
    sk = lambda k, L: skippable(V[k][1], V[k][2], L) / tot * 100
    print(f"| {name} | {tot/1e6:.1f} M | {ot[0]/tot*100:.0f} / {ot[1]/tot*100:.0f} / {ot[2]/tot*100:.0f} % | {p(V[1][0])} | {p(V[4][0])} | {p(V[10][0])} | {whole(9,2):.1f} % / {whole(9,1)-whole(9,2):.1f} % | {sk(10,2):.1f} / {sk(10,4):.1f} / {sk(10,8):.1f} / {sk(10,32):.1f} % | {G[4]/tot*100:.0f} / {G[5]/tot*100:.0f} / {G[12]/tot*100:.0f} / {G[7]/tot*100:.1f} % |")
