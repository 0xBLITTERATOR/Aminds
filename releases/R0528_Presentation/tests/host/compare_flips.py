#!/usr/bin/env python3
"""R0528 T-PICT (from Gate 0's x11_compare.py): compare the per-flip row hashes of two wirings, flip by flip and row by row.
usage: compare_flips.py <title> <a.flips> <b.flips>   (each flip = 512 little-endian u64 row hashes; row r = buffer row r of the presented half;
LACE clear: Amiga line vpos -> rows 2*(vpos-44) and +1, so 2 buffer rows = 1 Amiga line)"""
import struct, sys
title, fa, fb = sys.argv[1:4]
R = 512; S = R * 8
a = open(fa, "rb").read(); b = open(fb, "rb").read()
na, nb = len(a) // S, len(b) // S
if len(a) % S or len(b) % S: print("bad size"); sys.exit(2)
n = min(na, nb)
diff_flips = []; rows_total = 0; rows_max = 0; first = None; lo = R; hi = -1; per = []
for i in range(n):
    x = a[i * S:(i + 1) * S]; y = b[i * S:(i + 1) * S]
    if x == y: continue
    xs = struct.unpack("<512Q", x); ys = struct.unpack("<512Q", y)
    d = [r for r in range(R) if xs[r] != ys[r]]
    diff_flips.append(i + 1); rows_total += len(d); rows_max = max(rows_max, len(d)); per.append(len(d))
    lo = min(lo, d[0]); hi = max(hi, d[-1])
    if first is None: first = i + 1
pairs = sum(1 for k in range(1, len(diff_flips)) if diff_flips[k] == diff_flips[k - 1] + 1)
print(f"{title}: flips A={na} B={nb} compared={n} differing_flips={len(diff_flips)} first_differing_flip={first} "
      f"differing_rows_total={rows_total} differing_rows_max_in_one_flip={rows_max} "
      f"mean_rows_per_differing_flip={(rows_total / len(diff_flips)) if diff_flips else 0:.1f} row_index_range={lo if diff_flips else '-'}..{hi if diff_flips else '-'} "
      f"consecutive_differing_pairs={pairs}")
