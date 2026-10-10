# R0540 Gate 1 - the class table ADR-0079 D5 fixes: the exhaustive search of docs/sources/class_table_search.py (b) for period 16, modulo 4,
# rerun WITHOUT its s[0] = S pin, reduced to rotation classes, and the selection rule applied. Run with `python3 -I class_table_select.py`.
# Properties (Gate 0 section 4.4, restated for two classes S = 0 and P = 1):
#   B  every ordered pair of cyclically consecutive classes (SS, SP, PS, PP) occurs n/4 = 4 times;
#   R  each class occurs equally often (2 times) on each residue modulo 4 of the field index; 8 S and 8 P in all.
# Selection rule (stated before the search is read): among the rotation classes, (1) the smallest longest cyclic S run (the worker's longest
# idle, so its coldest restart), (2) then the smallest longest cyclic P run, (3) then the lexicographically least rotation that starts at the
# start of an S run (a canonical spelling).
import itertools
from collections import Counter
N, M = 16, 4
PAIRS = [(0, 0), (0, 1), (1, 0), (1, 1)]
def balanced(s):
    c = Counter((s[i], s[(i + 1) % N]) for i in range(N))
    return all(c[p] == N // 4 for p in PAIRS)
def residues(s):
    return all(sum(s[i] for i in range(r, N, M)) * 2 == N // M for r in range(M))
def runs(s, v):
    # longest cyclic run of value v
    best = 0
    for st in range(N):
        if s[st] == v and s[(st - 1) % N] != v:
            k = 0
            while s[(st + k) % N] == v and k < N: k += 1
            best = max(best, k)
    return best
def canon(s):
    return min(tuple(s[(i + k) % N] for i in range(N)) for k in range(N))
sols = [s for s in itertools.product((0, 1), repeat=N) if sum(s) == N // 2 and balanced(s) and residues(s)]
classes = sorted({canon(s) for s in sols})
txt = lambda s: "".join("SP"[b] for b in s)
print("solutions over all 65,536 words, no rotation pin: %d (with every rotation; rotation shifts the residues, so the residue property is rotation-invariant)" % len(sols))
print("rotation classes: %d" % len(classes))
key = lambda s: (runs(s, 0), runs(s, 1), txt(s))
for s in sorted(classes, key=key):
    print("  %s  longest S run %d, longest P run %d" % (txt(s), runs(s, 0), runs(s, 1)))
best = min(classes, key=key)
# the canonical spelling that starts at the start of an S run
cands = [tuple(best[(i + k) % N] for i in range(N)) for k in range(N) if best[k] == 0 and best[(k - 1) % N] == 1]
spell = min(cands)
print("SELECTED (rule above): %s" % txt(spell))
print("check: balanced %s, residues %s, S count %d, longest S run %d, longest P run %d" % (balanced(spell), residues(spell), N - sum(spell), runs(spell, 0), runs(spell, 1)))
print("transitions per period: S->P %d, P->S %d (the worker meets a cold start after each P->S ... S->P run boundary)" % (
    sum(1 for i in range(N) if spell[i] == 0 and spell[(i + 1) % N] == 1), sum(1 for i in range(N) if spell[i] == 1 and spell[(i + 1) % N] == 0)))
