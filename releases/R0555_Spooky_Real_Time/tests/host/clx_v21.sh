#!/usr/bin/env bash
# R0555 T-CLX against a v2.1 build (specs/denise_behind_by_the_queue.md section 2; ADR-0085 D2.4, D11, RATIFIED by Francesco 2026-11-09).
# The same test source (test_clx_read.c --dump, the serial step driver) is compiled against the base tree (git archive of BASE, the
# v2.1 machine: R0556's final code) and run beside the v2.2 tree's test_clx_dump. Every read must be equal except a set D with
# D subset of C union next(C union D): C = the reads whose step crossed a line end before the read (D2.4's case, from the bus trace),
# next(X) = the read after one in X (the cascade: a crossed read takes and clears lines U+1..L-2 early - even when the value it returns is
# the same OR - so the next read differs; a differing read's successor likewise). D must be non-empty. D is listed.
# [Gate 3 test-authoring fix: the cascade was next(D) alone; a crossed read whose OR coincided was missed (read 208 of the CLX ROM)]
# [R0580 RULE CHANGED (ADR-0037 A3, C-DN13 / C-DN15, RATIFIED by Francesco 2026-12-04; amended BY NAME at R0580's Gate 3, G3-F2, returned to him for
#  confirmation): the window is a flip-flop and the reset window is closed, so the current tree's CLX reads differ from v2.1 also where R0580's rule
#  changes them. A third build, the v2.2 tree just before R0580 (BASE_V22, main at R0579's freeze, whose machine differs from R0580's only in
#  am_denise), measures that set W: the reads where it and the current tree differ. Required now: (1) the R0555 assertion UNCHANGED between v2.1
#  and BASE_V22; (2) between v2.1 and the current tree, D subset of C union next(C union D) union W, with W listed (cause R0580). Measured at
#  R0580's Gate 3: W = 48 reads, each $0001 -> $0000; without W, 44 reads of D were unexplained, every one in W.]
# Usage: bash clx_v21.sh <v2.2 build dir> <work dir>     exit 0 iff it holds
set -u
B="$(cd "${1:?build dir}" && pwd)"; W="${2:?work dir}"; mkdir -p "$W"; W="$(cd "$W" && pwd)"
HERE="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"; ROOT="$(cd "$HERE/../../../.." && pwd)"
BASE=f8cd771b
BASE_V22=3e52f2e1
X="$(mktemp -d "${TMPDIR:-/tmp}/r0555_v21.XXXXXX")"; trap 'rm -rf "${X}"' EXIT
git -C "${R0555_GIT:-$ROOT}" archive "$BASE" -- src/machine include | tar -x -C "$X" || { echo "  [FAIL] cannot extract $BASE"; exit 1; }
gcc -std=c17 -O2 -Wall -Wextra -Werror -DR5_DUMP_ONLY -I "$X/include" -I "$ROOT/releases/R0528_Presentation/tests/host" -I "$ROOT/releases/R0541_Denise_Core1/tests/host" \
    -I "$HERE" "$HERE/test_clx_read.c" "$X"/src/machine/*.c -o "$W/clx_dump_v21" || { echo "  [FAIL] the v2.1 build"; exit 1; }
"$W/clx_dump_v21" --dump > "$W/v21.dump" || { echo "  [FAIL] the v2.1 run"; exit 1; }
Y="$X/v22pre"; mkdir -p "$Y"
git -C "${R0555_GIT:-$ROOT}" archive "$BASE_V22" -- src/machine include | tar -x -C "$Y" || { echo "  [FAIL] cannot extract $BASE_V22"; exit 1; }
gcc -std=c17 -O2 -Wall -Wextra -Werror -DR5_DUMP_ONLY -I "$Y/include" -I "$ROOT/releases/R0528_Presentation/tests/host" -I "$ROOT/releases/R0541_Denise_Core1/tests/host" \
    -I "$HERE" "$HERE/test_clx_read.c" "$Y"/src/machine/*.c -o "$W/clx_dump_v22pre" || { echo "  [FAIL] the pre-R0580 v2.2 build"; exit 1; }
"$W/clx_dump_v22pre" --dump > "$W/v22pre.dump" || { echo "  [FAIL] the pre-R0580 v2.2 run"; exit 1; }
"$B/test_clx_dump" --dump > "$W/v22.dump" || { echo "  [FAIL] the v2.2 run"; exit 1; }
echo "=== R0555 T-CLX against v2.1 ($BASE): $(tail -1 "$W/v21.dump") / $(tail -1 "$W/v22.dump") ==="
python3 -I - "$W/v21.dump" "$W/v22.dump" "$W/differing_reads.txt" "$W/v22pre.dump" <<'PY'
import sys
b=[l.split() for l in open(sys.argv[1]) if l.startswith('R ')]
n=[l.split() for l in open(sys.argv[2]) if l.startswith('R ')]
o=[l.split() for l in open(sys.argv[4]) if l.startswith('R ')]   # R0580: the v2.2 tree before R0580
ok=True
if len(o)!=len(n) or any(o[i][3]!=n[i][3] for i in range(len(n))): print("  [FAIL] R0580: the pre-R0580 tree's reads or crossed flags differ in number or timing"); sys.exit(1)
Wr=set(i for i in range(len(n)) if o[i][2]!=n[i][2])   # R0580: the reads its rule changes
D0=[i for i in range(len(b)) if b[i][2]!=o[i][2]]; D0s=set(D0); C0=set(i for i in range(len(o)) if o[i][3]=='1')
bad0=[i for i in D0 if i not in C0 and (i-1) not in C0 and (i-1) not in D0s]
print("  R0580: v2.1 against the pre-R0580 tree (%s): differing %d, unexplained %d; the reads R0580's rule changes: %d" % ('3e52f2e1', len(D0), len(bad0), len(Wr)))
if bad0 or not D0: print("  [FAIL] R0580: the R0555 assertion does not hold between v2.1 and the pre-R0580 tree: %s" % bad0[:20]); ok=False
if len(b)!=len(n): print("  [FAIL] read counts differ: %d / %d" % (len(b),len(n))); sys.exit(1)
if any(b[i][3]!=n[i][3] for i in range(len(b))): print("  [FAIL] the crossed flags differ (the timing must not)"); ok=False
D=[i for i in range(len(b)) if b[i][2]!=n[i][2]]; Ds=set(D)
C=set(i for i in range(len(n)) if n[i][3]=='1')
bad=[i for i in D if i not in C and (i-1) not in C and (i-1) not in Ds and i not in Wr]   # a crossed read takes lines U+1..L-2 early even when its OR is the same; R0580: W
with open(sys.argv[3],'w') as f:
    f.write("# R0555 T-CLX: the reads that differ between v2.1 and v2.2 (index v21 v22 crossed cause)\n")
    for i in D: f.write("%d %s %s %s %s\n" % (i, b[i][2], n[i][2], n[i][3], "crossed" if i in C else ("cascade" if (i-1) in C or (i-1) in Ds else "R0580")))
print("  reads %d; crossed (the step crossed a line end before the read) %d; differing %d: %d crossed, %d the cascade's; unexplained %d"
      % (len(n), len(C), len(D), len([i for i in D if i in C]), len([i for i in D if i not in C]), len(bad)))
if not D: print("  [FAIL] no read differs: the v2.1 comparison sees nothing"); ok=False
if bad: print("  [FAIL] differing reads outside D2.4's prediction: %s" % bad[:20]); ok=False
print("  [PASS] every read equal but D2.4's predicted set (listed in differing_reads.txt)" if ok else "  [FAIL]")
sys.exit(0 if ok else 1)
PY
