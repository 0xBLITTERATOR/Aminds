#!/usr/bin/env python3
"""
p4_reading_null.py - R0546 Gate 1 revision 3, PROTOTYPE P4 (non-normative): the accidental-agreement probabilities of the reading rules of ADR-0084 rev 3 D9
(Gate 2 attempt 2, B1 asked for the probability to be computed and stated).  Plain Monte Carlo with the standard library (no numpy on this machine), fixed seed.

Phase B (the seam test, 4 steps, n single-tap photographs per step): the null hypothesis is "no seam is made by the display": every seam in a photograph is made by
the camera/panel scan, at a row uniform on [0, 512), independent between photographs (hand taps at irregular times).  A photograph carries s such seams
(worst case taken: s = 2 always; the nominal case is s = 1).  A step has a CLUSTER iff at least K distinct photographs each have a seam in one window whose rows have
a range (max - min) of at most W = 2 rho = 32 rows.  O3 needs clusters at >= C of the 4 steps whose windows overlap (centres within W).
Power: the display makes a seam at one row in each photograph with probability v (the visibility); the rest as the null.
"""
import random, sys

ROWS = 512


def cluster(photos, K, W):
    """photos: list of lists of rows.  Return the centre of a window of range <= W holding rows of >= K distinct photos, else None."""
    pts = sorted((r, i) for i, rs in enumerate(photos) for r in rs)
    n = len(pts)
    lo = 0
    from collections import Counter
    cnt = Counter()
    best = None
    for hi in range(n):
        cnt[pts[hi][1]] += 1
        while pts[hi][0] - pts[lo][0] > W:
            cnt[pts[lo][1]] -= 1
            if cnt[pts[lo][1]] == 0:
                del cnt[pts[lo][1]]
            lo += 1
        if len(cnt) >= K:
            return (pts[lo][0] + pts[hi][0]) / 2.0
    return None


def trial_step(n, s, K, W, rng, v=0.0, row=None):
    photos = []
    for _ in range(n):
        rs = [rng.random() * ROWS for _ in range(s)]
        if v and rng.random() < v:
            rs.append(row + rng.gauss(0, 4))
        photos.append(rs)
    return cluster(photos, K, W)


def p_step(n, s, K, W, T, seed):
    rng = random.Random(seed)
    return sum(1 for _ in range(T) if trial_step(n, s, K, W, rng) is not None) / T


def p_o3_null(n, s, K, W, C, T, seed):
    rng = random.Random(seed)
    hit = 0
    for _ in range(T):
        cs = [trial_step(n, s, K, W, rng) for _ in range(4)]
        cs = [c for c in cs if c is not None]
        ok = False
        for c in cs:
            if sum(1 for d in cs if abs(d - c) <= W) >= C:
                ok = True
                break
        hit += ok
    return hit / T


def power(n, K, W, C, v, T, seed):
    rng = random.Random(seed)
    stepok = 0
    o3 = 0
    for _ in range(T):
        row = rng.uniform(40, ROWS - 40)
        cs = [trial_step(n, 1, K, W, rng, v=v, row=row) for _ in range(4)]
        stepok += sum(1 for c in cs if c is not None)
        cc = [c for c in cs if c is not None]
        o3 += 1 if sum(1 for d in cc if abs(d - row) <= W) >= C else 0
    return stepok / (4 * T), o3 / T


if __name__ == "__main__":
    from math import comb, ceil
    T = int(sys.argv[1]) if len(sys.argv) > 1 else 200000
    W = 32
    print("== P4. Phase B's accidental agreement (uniform camera seams, window range <= %d rows of %d), %d trials per cell, seed 11" % (W, ROWS, T))
    print("   P(a step shows a false cluster): n photographs, s camera seams each, K photographs required")
    for n in (8, 10, 12):
        for s in (1, 2):
            cells = []
            for K in (5, 6, 7):
                cells.append("K=%d: %.4f" % (K, p_step(n, s, K, W, T, 11)))
            print("   n=%2d s=%d  %s" % (n, s, "  ".join(cells)))
    print("   the rule of ADR-0084 rev 3 D9.7: n = 10, K = 6, W = 32; O3 needs a cluster at >= C = 3 of the 4 steps with windows within %d rows of each other;" % W)
    print("   O2 needs NO cluster at any of the 4 steps (anything between is ambiguous and goes to the one repeat)")
    for s in (1, 2):
        p = p_step(10, s, 6, W, T, 11)
        print("   s=%d : P(a step shows a false cluster) = %.5f ; P(false-ambiguous: >= 1 false cluster among 4 steps) = %.4f" % (s, p, 1 - (1 - p) ** 4))
    print("   P(O3 read from nothing), n = 10, K = 6:")
    for s in (1, 2):
        for C in (2, 3):
            print("   s=%d C=%d : %.6f" % (s, C, p_o3_null(10, s, 6, W, C, T, 13)))
    print("== Power: the display makes a seam at one row in a photograph with probability v (a fixed row, jitter 4 rows); the camera adds s = 1 uniform seam; n = 10, K = 6")
    for v in (0.3, 0.5, 0.7, 0.9, 1.0):
        ps, p3 = power(10, 6, W, 3, v, 40000, 17)
        pnone = (1 - ps) ** 4
        print("   v=%.1f : P(a step shows its cluster) %.3f ; P(O3 read, C=3 of 4) %.3f ; P(read as O2 although the tear exists, 0 clusters) ~ %.4f" % (v, ps, p3, pnone))
    print("== Phase A's accidental line: m visible edge readings, a candidate line explains an edge with probability <= 2 rho / 512 = 1/16 by chance (rho = 16 rows);")
    print("   the rule needs at least 90 percent of the m edges within rho of ONE line (sigma in [25.6, 60] rows/ms step 0.05: 689 values, phi_w step 10 us: 2000 values: 1,378,000 candidates)")
    cand = 689 * 2000
    for m in (20, 24, 30, 38):
        k = ceil(0.9 * m)
        tail = sum(comb(m, j) * (1 / 16) ** j * (15 / 16) ** (m - j) for j in range(k, m + 1))
        print("   m=%2d edges, k=%2d : P(one line) = %.3e ; over all candidates (union bound) <= %.3e" % (m, k, tail, min(1.0, tail * cand)))
