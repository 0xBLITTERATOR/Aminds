#!/usr/bin/env bash
# R0555 T-CLX against a v2.1 build (specs/denise_behind_by_the_queue.md section 2; ADR-0085 D2.4, D11, RATIFIED by Francesco 2026-11-09).
# The same test source (test_clx_read.c --dump, the serial step driver) is compiled against the base tree (git archive of BASE, the
# v2.1 machine: R0556's final code) and run beside the v2.2 tree's test_clx_dump. Every read must be equal except a set D with
# D subset of C union next(C union D): C = the reads whose step crossed a line end before the read (D2.4's case, from the bus trace),
# next(X) = the read after one in X (the cascade: a crossed read takes and clears lines U+1..L-2 early - even when the value it returns is
# the same OR - so the next read differs; a differing read's successor likewise). D must be non-empty. D is listed.
# [Gate 3 test-authoring fix: the cascade was next(D) alone; a crossed read whose OR coincided was missed (read 208 of the CLX ROM)]
# Usage: bash clx_v21.sh <v2.2 build dir> <work dir>     exit 0 iff it holds
set -u
B="$(cd "${1:?build dir}" && pwd)"; W="${2:?work dir}"; mkdir -p "$W"; W="$(cd "$W" && pwd)"
HERE="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"; ROOT="$(cd "$HERE/../../../.." && pwd)"
BASE=f8cd771b
X="$(mktemp -d "${TMPDIR:-/tmp}/r0555_v21.XXXXXX")"; trap 'rm -rf "${X}"' EXIT
git -C "${R0555_GIT:-$ROOT}" archive "$BASE" -- src/machine include | tar -x -C "$X" || { echo "  [FAIL] cannot extract $BASE"; exit 1; }
gcc -std=c17 -O2 -Wall -Wextra -Werror -DR5_DUMP_ONLY -I "$X/include" -I "$ROOT/releases/R0528_Presentation/tests/host" -I "$ROOT/releases/R0541_Denise_Core1/tests/host" \
    -I "$HERE" "$HERE/test_clx_read.c" "$X"/src/machine/*.c -o "$W/clx_dump_v21" || { echo "  [FAIL] the v2.1 build"; exit 1; }
"$W/clx_dump_v21" --dump > "$W/v21.dump" || { echo "  [FAIL] the v2.1 run"; exit 1; }
"$B/test_clx_dump" --dump > "$W/v22.dump" || { echo "  [FAIL] the v2.2 run"; exit 1; }
echo "=== R0555 T-CLX against v2.1 ($BASE): $(tail -1 "$W/v21.dump") / $(tail -1 "$W/v22.dump") ==="
python3 -I - "$W/v21.dump" "$W/v22.dump" "$W/differing_reads.txt" <<'PY'
import sys
b=[l.split() for l in open(sys.argv[1]) if l.startswith('R ')]
n=[l.split() for l in open(sys.argv[2]) if l.startswith('R ')]
ok=True
if len(b)!=len(n): print("  [FAIL] read counts differ: %d / %d" % (len(b),len(n))); sys.exit(1)
if any(b[i][3]!=n[i][3] for i in range(len(b))): print("  [FAIL] the crossed flags differ (the timing must not)"); ok=False
D=[i for i in range(len(b)) if b[i][2]!=n[i][2]]; Ds=set(D)
C=set(i for i in range(len(n)) if n[i][3]=='1')
bad=[i for i in D if i not in C and (i-1) not in C and (i-1) not in Ds]   # a crossed read takes lines U+1..L-2 early even when its OR is the same
with open(sys.argv[3],'w') as f:
    f.write("# R0555 T-CLX: the reads that differ between v2.1 and v2.2 (index v21 v22 crossed cause)\n")
    for i in D: f.write("%d %s %s %s %s\n" % (i, b[i][2], n[i][2], n[i][3], "crossed" if i in C else "cascade"))
print("  reads %d; crossed (the step crossed a line end before the read) %d; differing %d: %d crossed, %d the cascade's; unexplained %d"
      % (len(n), len(C), len(D), len([i for i in D if i in C]), len([i for i in D if i not in C]), len(bad)))
if not D: print("  [FAIL] no read differs: the v2.1 comparison sees nothing"); ok=False
if bad: print("  [FAIL] differing reads outside D2.4's prediction: %s" % bad[:20]); ok=False
print("  [PASS] every read equal but D2.4's predicted set (listed in differing_reads.txt)" if ok else "  [FAIL]")
sys.exit(0 if ok else 1)
PY
