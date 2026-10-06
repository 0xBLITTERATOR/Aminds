#!/usr/bin/env python3
"""R0527 T-BLIND (re-homed from docs/gate0_scratch/x4_workbench_control_rerun.py): the Workbench 1.3 all-zero control, with the count recorded.

Usage: x4_workbench_control_rerun.py <blind-manifest> [golden-manifest]    (from the repository root)

Two independent statements, both printed:
 (1) the golden audio of workbench_13 is silent: every distinct audio-hash value in golden/workbench_13/manifest.txt is
     FNV-1a-64 (offset basis 1469598103934665603, prime 0x100000001b3; tools/refexport/refexport.h:74) over N all-zero
     4-byte samples (s16 left, s16 right), N being that value's own sample-count column;
 (2) the blind build's audio-hash column compared with golden's over the F lines: the number of fields that differ.
"""
import sys
FNV_INIT = 1469598103934665603
FNV_PRIME = 0x100000001b3
M = (1 << 64) - 1


def fnv_zero(nsamples):
    h = FNV_INIT
    for _ in range(nsamples * 4):
        h = ((h ^ 0) * FNV_PRIME) & M
    return h


def flines(path):
    out = []
    for ln in open(path):
        p = ln.split()
        if len(p) == 7 and p[0] == "F":
            out.append(p)
    return out


blind = flines(sys.argv[1])
gold = flines(sys.argv[2] if len(sys.argv) > 2 else "golden/workbench_13/manifest.txt")
pairs = {}
for p in gold:
    pairs.setdefault((p[3], int(p[4])), 0)
    pairs[(p[3], int(p[4]))] += 1
print("golden F lines: %d; distinct (audio hash, samples) pairs: %d" % (len(gold), len(pairs)))
ok = True
for (h, n), cnt in sorted(pairs.items(), key=lambda kv: kv[0][1]):
    z = "%016x" % fnv_zero(n)
    print("  audio %s samples %d in %d fields: FNV-1a-64 over %d zero 4-byte samples = %s  %s" % (h, n, cnt, n, z, "EQUAL" if z == h else "DIFFERENT"))
    ok &= (z == h)
print("golden audio silent in every field: %s" % ("YES" if ok else "NO"))
print("blind F lines: %d" % len(blind))
diff = sum(1 for a, b in zip(blind, gold) if a[3] != b[3])
diff_other = sum(1 for a, b in zip(blind, gold) if (a[2], a[4], a[5], a[6]) != (b[2], b[4], b[5], b[6]))
print("workbench_13: audio hash differs from golden in %d of %d fields (control)" % (diff, len(gold)))
print("workbench_13: frame hash, samples, lines, same_as_previous differ from golden in %d of %d fields" % (diff_other, len(gold)))
# the exit status: 0 iff golden's audio is silent in every field AND the all-zero build differs from golden in none (the title carries no control)
sys.exit(0 if (ok and diff == 0 and len(blind) == len(gold)) else 1)
