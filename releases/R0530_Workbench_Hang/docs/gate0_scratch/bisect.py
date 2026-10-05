# R0530 Gate 0 scratch: build the bisect variants of the hang diskette on SCRATCH copies.
# Each variant restores the listed blocks from the original Wb13_1.adf onto a copy of
# card_wbtest_hang.adf. No byte of either image is printed. Usage: python3 bisect.py orig.adf hang.adf outdir
import sys, os
a = open(sys.argv[1], 'rb').read(); b = open(sys.argv[2], 'rb').read(); out = sys.argv[3]
sets = {f's{n}': [n] for n in [880, 885, 1295, 1298, 1299, 1357, 1573, 1584, 1585, 1586, 1587, 1588]}
sets.update(g_util=[1295, 1298, 1299], g_exp=[1357, 1573, 1585], g_stale=[1587],
            g_dirsAB=[880, 885, 1584, 1586],
            g_all_but_util=[880, 885, 1357, 1573, 1584, 1585, 1586, 1587, 1588])
os.makedirs(out, exist_ok=True)
for k, v in sets.items():
    c = bytearray(b)
    for n in v: c[n*512:(n+1)*512] = a[n*512:(n+1)*512]
    open(os.path.join(out, k + '.adf'), 'wb').write(c)
# Then, per variant: refexport --rom ROM --adf V --fields 3500 --title t --out V.m
# HANG iff 'F 3499' carries 47db421e914cfa57 (the AmigaDOS window, never left).
