# R0540 Gate 0 - the two-class table of section 4.4: scratch searches, run with `python3 -I class_table_search.py`.
# R0536 (ADR-0075 D7.3) used a period-32 table over four classes with two properties: (1) every class falls once on each residue
# modulo 8, (2) every ordered pair of consecutive classes occurs equally often (so a carry-over from the previous field cancels).
# For two classes S and P this program counts, (a) the anti-periodic tables (second half = complement of the first) with balanced
# ordered pairs, periods 8-40; (b) tables with balanced ordered pairs and each class equally often on each residue modulo m.
import itertools
from collections import Counter
PAIRS = [(0, 0), (0, 1), (1, 0), (1, 1)]
def balanced(s):
    n = len(s); c = Counter((s[i], s[(i + 1) % n]) for i in range(n))
    return all(c[p] == n // 4 for p in PAIRS)
print("(a) anti-periodic, balanced pairs")
for n in (8, 16, 24, 32, 40):
    m = n // 2; sols = []
    for h in itertools.product((0, 1), repeat=m):
        if h[0] != 0: continue
        s = list(h) + [1 - b for b in h]
        if balanced(s): sols.append(s)
    print("period %d: %d solutions" % (n, len(sols)))
print("(b) balanced pairs, each class equally often on each residue modulo m")
for n, m in ((16, 4), (16, 8), (20, 4)):
    sols = []
    for s in itertools.product((0, 1), repeat=n):
        if s[0] != 0 or sum(s) != n // 2 or not balanced(s): continue
        if all(sum(s[i] for i in range(r, n, m)) * 2 == n // m for r in range(m)): sols.append(s)
    print("period %d, modulo %d: %d solutions" % (n, m, len(sols)) + ((", e.g. " + "".join("SP"[b] for b in sols[0])) if sols else ""))
