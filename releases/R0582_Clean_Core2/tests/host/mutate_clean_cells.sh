#!/usr/bin/env bash
# mutate_clean_cells.sh - R0582 Gate 3 (ADR-0084 Amendment A-4, RATIFIED by Francesco 2026-12-07, "a: ratifico (Recommended)"; L1; specs/clean_core2.md revision 3,
# CC-16: the mutants whose killer is a HOST UNIT TEST of the pure helpers, T-LAYOUT / T-RANGE / T-ACCT / T-MARK / T-TAKE (test_clean_cells.c), and M-LAYER (the
# frozen view's pin check, CC-15.12 row 10)). Model in force: Opus 5.5.
# Each mutant is planted in a SCRATCH COPY of src/hal/rpi4 (a "#define MUT_x" prepended to smp_flip_cells.h for the header's own mutant switches; a one-line text
# substitution, asserted to apply exactly once, for the others), and run_clean_cells.sh is run on the copy (R0582_SRC). M0, the unmutated copy, must PASS; every
# mutant must FAIL (a build failure - M-STAT's _Static_assert - is a kill). M-LAYER is checked on tests/r0542_frozen_view.py's undo_r0582 directly: the tree's
# am_fb_rpi4.c with one R0582 line edited, and the patch with its pin moved, must both return None.
# The explorer's mutants (M-POST, M-TAKE, M-IDX, M-OLD, M-REFUSED, MUT_COMMIT_BEFORE_CLEAN) are run_clean_explore.sh's; M-ACQ is run_clean_explore.sh's T-THREADS;
# M-PUB, M-GRAM, M-SPANFMIS (in the source) are check_clean_core2.py --selftest's; B1-B8b are tests/flip_worker_scan.py --selftest's.
# Usage: bash mutate_clean_cells.sh      exit 0 iff M0 passes and every mutant is killed.
set -u
HERE="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"; ROOT="$(cd "${HERE}/../../../.." && pwd)"
export TMPDIR="${TMPDIR:-/tmp}"
X="$(mktemp -d "${TMPDIR}/r0582_mutcells.XXXXXX")"; trap 'rm -rf "${X}"' EXIT
FAIL=0; KILLED=0; N=0
fresh() { rm -rf "${X}/src"; cp -r "${ROOT}/src/hal/rpi4" "${X}/src"; }
define() { { echo "#define $1 1"; cat "${X}/src/smp_flip_cells.h"; } > "${X}/h.tmp" && mv "${X}/h.tmp" "${X}/src/smp_flip_cells.h"; }
subst() {   # file old new: the substitution applies exactly once
    python3 -I -B - "${X}/src/$1" "$2" "$3" <<'PY' || { echo "  [ERROR] the anchor of a mutant is not unique or absent"; exit 2; }
import sys
p, a, b = sys.argv[1], sys.argv[2], sys.argv[3]
t = open(p).read()
if t.count(a) != 1: sys.exit(1)
open(p, "w").write(t.replace(a, b, 1))
PY
}
run() { R0582_SRC="${X}/src" R0582_MUT_CFLAGS="${MUTF:-}" bash "${HERE}/run_clean_cells.sh" > "${X}/out" 2>&1; }
mutant() {   # name description
    N=$((N + 1))
    if run; then echo "  [SURVIVED] $1: $2"; FAIL=1
    else echo "  [KILLED] $1: $2 ($(grep -c '\[FAIL\]' "${X}/out") failing checks$(grep -q 'build failed' "${X}/out" && echo ', the build fails')$(grep -q 'runtime error' "${X}/out" && echo ', UBSan aborts'))"; KILLED=$((KILLED + 1)); fi
}
echo "=== R0582 mutate_clean_cells.sh: the host unit test's mutants (CC-16) ==="
MUTF=""; fresh; if run; then echo "  [PASS] M0: the unmutated copy passes run_clean_cells.sh (with -Werror)"; else echo "  [FAIL] M0: the unmutated copy fails"; FAIL=1; fi
MUTF="-Wno-error"   # every mutant below: killed by a CHECK, UBSan or a _Static_assert, never by a warning the mutation raises (M0 above keeps -Werror)
fresh; define MUT_NO_ALIGN;      mutant M-ALIGN    "the alignment and bound checks removed from fc_ctl_fill_clean"
fresh; define MUT_FCMAX0;        mutant M-FCMAX0   "the window's longest clean never updated"
fresh; define MUT_MARK_BY_INDEX; mutant M-IDX      "the mark keyed by buffer index"
fresh; define MUT_CLN_OLDEST;    mutant M-OLD      "the older slot of a batch cleaned"
fresh; define MUT_REFUSED_MARK;  mutant M-REFUSED  "a refused span marks clean_seq"
fresh; define MUT_REFUSED_POST;  mutant M-REFUSED-POST "a refused span taken as an ordinary index (marked busy, posted)"
fresh; define MUT_CLN_TAKE;      mutant M-TAKE     "fc2_needs_clean always 0: a publication taken uncleaned is posted as cleaned"
fresh; subst smp_flip_cells.h '    *len = c->clean_len;' '    *len = c->clean_len - c->clean_stride;'; mutant M-LEN-1 "the span one line short (clean_len - stride)"
fresh; subst smp_flip_cells.h '    *len = c->clean_len;' '    *len = c->clean_len - c->pitch_bytes;'; mutant M-LEN-ROW "the span one row short"
fresh; subst am_fb_rpi4.h '    return am_fb_rpi4_tall(fb) ? 2u * AM_FB_RPI4_TALL_LINES : fb->height;' '    return fb->height;'; mutant M-LEN-ROW-B "the clean rows height on the tall frame (height x pitch)"
fresh; subst smp_flip_cells.h '    a = c->fb_base + (uint64_t)idx * buf;' '    a = c->fb_base + (uint64_t)(idx + 1u) * buf;'; mutant M-BASE "the wrong buffer (idx off by one)"
fresh; subst smp_flip_cells.h '    c->clean_len = clean_len;' '    c->clean_len = buf;'; mutant M-FILL "the filling writes clean_len = height x pitch"
fresh; subst smp_flip_cells.h '    c->fb_base = base;' '    c->fb_base = base + buf;'; mutant M-FILL-B "the filling writes the wrong fb_base"
fresh; subst smp_flip_cells.h '    FS_NV' '    FS_PAD_MUT,
    FS_NV'; mutant M-STAT "a stat value beyond the span (FS_NV 47)"
N=$((N + 1))
if python3 -I -B - "${ROOT}" <<'PY'
import os, sys, hashlib, tempfile, shutil
root = sys.argv[1]
sys.path.insert(0, os.path.join(root, "tests"))
import r0542_frozen_view as v
rel = "src/hal/rpi4/am_fb_rpi4.c"
cur = open(os.path.join(root, rel), "rb").read()
ok = v.undo_r0582(root, rel, cur) is not None
a = b'__asm__ volatile("dsb sy" ::: "memory");   /* R0582 (A-4.D1)'
edited = cur.replace(a, b'__asm__ volatile("dsb ish" ::: "memory");   /* R0582 (A-4.D1)', 1)
k1 = edited != cur and v.undo_r0582(root, rel, edited) is None
d = tempfile.mkdtemp();
try:
    pd = os.path.join(d, "releases/R0582_Clean_Core2/tests/host/declared"); os.makedirs(pd)
    src = os.path.join(root, "releases/R0582_Clean_Core2/tests/host/declared/src__hal__rpi4__am_fb_rpi4.c.patch")
    t = open(src, "rb").read() + b"\n"
    open(os.path.join(pd, "src__hal__rpi4__am_fb_rpi4.c.patch"), "wb").write(t)
    k2 = v.undo_r0582(d, rel, cur) is None
finally:
    shutil.rmtree(d)
print("  M-LAYER: the tree's file undoes %s; an R0582 line edited without a re-cut -> %s; the patch moved off its pin -> %s"
      % ("to B" if ok else "NOT", "None" if k1 else "accepted", "None" if k2 else "accepted"))
sys.exit(0 if ok and k1 and k2 else 1)
PY
then echo "  [KILLED] M-LAYER: an R0582 hunk edited without a re-cut, and the pin moved (undo_r0582 refuses both)"; KILLED=$((KILLED + 1))
else echo "  [SURVIVED] M-LAYER"; FAIL=1; fi
echo "mutants: ${KILLED} killed of ${N}"
echo "=== $([ "${FAIL}" = 0 ] && echo 'mutate_clean_cells: PASS' || echo 'mutate_clean_cells: FAIL') ==="
exit "${FAIL}"
