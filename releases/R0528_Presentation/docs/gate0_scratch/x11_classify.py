#!/usr/bin/env python3
"""R0528 revision 2 (B1): for each presented frame where HEAD's wiring (H) differs from the one-field-per-frame wiring (D8/Form C), say which kind of difference it is.
usage: x11_classify.py <title> <H.flips> <D8.flips>
HEAD's mechanism [inferred from the code path, main.c:1249-1253]: a step that spans a wrap draws the new field's top rows into the buffer about to be flipped (presented frame w:
the new field's rows over the old field's) and the buffer presented next keeps, in those rows, what it showed two flips earlier (frame w+1: stale rows). The test is on the data:
a differing row of flip i is STALE if it equals the same row of flip i-2 (the same half, two flips earlier); a flip whose differing rows are all stale is a 'stale' frame; the others
carry the new field's rows over the old ('mixed'). Rows that are equal between consecutive fields cannot show either effect, so the counts are content-dependent."""
import struct, sys
title, fa, fb = sys.argv[1:4]
S = 512 * 8
a = open(fa, "rb").read(); b = open(fb, "rb").read()
n = min(len(a), len(b)) // S
def rows(buf, i): return struct.unpack("<512Q", buf[(i - 1) * S:i * S])
diff = stale_only = mixed = 0
for i in range(1, n + 1):
    h = rows(a, i); d = rows(b, i)
    dr = [r for r in range(512) if h[r] != d[r]]
    if not dr: continue
    diff += 1
    h2 = rows(a, i - 2) if i > 2 else None
    if h2 is not None and all(h[r] == h2[r] for r in dr): stale_only += 1
    else: mixed += 1
print(f"{title}: differing_flips={diff} all_differing_rows_stale_two_flips_earlier={stale_only} new_field_rows_over_old={mixed}")
