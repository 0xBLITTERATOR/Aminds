#!/usr/bin/env bash
#
# check_d_addendum_equiv.sh - R0565 Gate 4, ADR-0026 A3 addendum D-A3.1 (A3.2) (RATIFIED by Francesco 2026-11-22, "a: ratifico
# (Recommended)"): THE NEW MACHINE's TEXT OF D's CLAUSE IS THE SAME FUNCTION AS THE REFERENCE's, OVER EVERY INPUT.
#
# The new machine writes D's extra-unit test as
#     hires && (uint16_t)(stop + w.unit) <= (uint16_t)(AM_CHIPSET_DDF_MAX + (uint16_t)((clamped_stop == AM_CHIPSET_DDF_MAX) * w.unit))
# where the Frozen Reference keeps the ratified spec's text (specs/spec.md section D)
#     hires && ((uint16_t)(stop + w.unit) <= AM_CHIPSET_DDF_MAX || clamped_stop == AM_CHIPSET_DDF_MAX)
# This check reads bpl_ddf_window and bpl_window_t from BOTH trees as they are (src/machine/am_chipset.c and
# reference/src/machine/am_chipset.c), and AM_CHIPSET_DDF_MIN / AM_CHIPSET_DDF_MAX from the same two files (required equal), builds
# them into one host program beside a two-field am_chipset_t (the function reads chipset->ddfstrt and chipset->ddfstop only; asserted
# below), and compares the two windows (start, end, unit, valid) for every DDFSTRT and DDFSTOP from 0 to 1023 in both modes:
# 1024 x 1024 x 2 = 2,097,152 cases. PASS iff 0 differ.
# The control (so that a harness that cannot see a difference cannot pass): the Reference's function with D's clause removed (its
# test back to the pre-A3 "stop + unit <= $D8", the text of 09482676), which must differ from the Reference on exactly 140,800 cases -
# D's own effect over this range (the investigation's figure, docs/gate4/t10_investigation.md; 8,800 raw pairs of A3.0's 65,536-pair
# sweep, the 10-bit range repeating the 8-bit one 16 times in each register: 8,800 x 16 = 140,800).
# Usage: bash check_d_addendum_equiv.sh [repo-root]      (CC: the host C compiler, default cc; TMPDIR for the scratch program)
set -u
ROOT="$(cd "${1:-$(dirname "${BASH_SOURCE[0]}")/../../../..}" && pwd)"
CC="${CC:-cc}"
X="$(mktemp -d "${TMPDIR:-/tmp}/r0565_dequiv.XXXXXX")"; trap 'rm -rf "${X}"' EXIT
echo "=== R0565 D-A3.1 (A3.2): the new machine's D clause against the Reference's, exhaustively ($("${CC}" --version | head -1)) ==="
python3 -I - "${ROOT}" "${X}/equiv.c" <<'PY' || { echo "  [FAIL] the texts could not be read"; echo "check_d_addendum_equiv: FAIL"; exit 1; }
import re, sys
root, out = sys.argv[1], sys.argv[2]
def rd(p): return open(root + "/" + p, encoding="utf-8").read()
def func(src, name):
    m = re.search(r"^static bpl_window_t " + re.escape(name) + r"\(const am_chipset_t \*chipset, int hires\)\n\{", src, re.M)
    if not m: raise SystemExit(f"{name} not found")
    depth = 0; j = src.index("{", m.start())
    while True:
        if src[j] == "{": depth += 1
        elif src[j] == "}":
            depth -= 1
            if depth == 0: return src[m.start():j + 1]
        j += 1
def typedef(src):
    a = src.index("typedef struct bpl_window {"); b = src.index("} bpl_window_t;", a) + len("} bpl_window_t;")
    return src[a:b]
NEW_CLAUSE = "if (hires && (uint16_t)(stop + w.unit) <= (uint16_t)(AM_CHIPSET_DDF_MAX + (uint16_t)((clamped_stop == AM_CHIPSET_DDF_MAX) * w.unit))) {"
REF_CLAUSE = "if (hires && ((uint16_t)(stop + w.unit) <= AM_CHIPSET_DDF_MAX || clamped_stop == AM_CHIPSET_DDF_MAX)) {"
BASE_CLAUSE = "if (hires && (uint16_t)(stop + w.unit) <= AM_CHIPSET_DDF_MAX) {"
n_src, r_src = rd("src/machine/am_chipset.c"), rd("reference/src/machine/am_chipset.c")
fn_new, fn_ref = func(n_src, "bpl_ddf_window"), func(r_src, "bpl_ddf_window")
if fn_new.count(NEW_CLAUSE) != 1: raise SystemExit("the new machine's clause is not the addendum's text (found %d)" % fn_new.count(NEW_CLAUSE))
if fn_ref.count(REF_CLAUSE) != 1: raise SystemExit("the Reference's clause is not the spec's text (found %d)" % fn_ref.count(REF_CLAUSE))
print("  [PASS] the texts: the new machine's bpl_ddf_window holds the addendum's clause once, the Reference's the spec's clause once")
ty_new, ty_ref = typedef(n_src), typedef(r_src)
if ty_new != ty_ref: raise SystemExit("bpl_window_t differs between the trees")
macros = []
for h in (n_src, r_src):
    macros.append(tuple(re.search(r"^#define " + m + r"\s+(\S+)", h, re.M).group(1) for m in ("AM_CHIPSET_DDF_MIN", "AM_CHIPSET_DDF_MAX")))
if macros[0] != macros[1]: raise SystemExit("AM_CHIPSET_DDF_MIN/MAX differ between the trees: %r" % (macros,))
for f, tag in ((fn_new, "new"), (fn_ref, "Reference")):
    used = set(re.findall(r"chipset->(\w+)", f))
    if used != {"ddfstrt", "ddfstop"}: raise SystemExit("the %s function reads %r, not only ddfstrt and ddfstop" % (tag, sorted(used)))
print("  [PASS] bpl_window_t equal in both trees; AM_CHIPSET_DDF_MIN %s, AM_CHIPSET_DDF_MAX %s in both; the function reads ddfstrt and ddfstop only" % macros[0])
fn_base = fn_ref.replace(REF_CLAUSE, "(void)clamped_stop;\n    " + BASE_CLAUSE)
c = ["#include <stdio.h>", "#include <stdint.h>",
     "typedef struct { uint16_t ddfstrt, ddfstop; } am_chipset_t;",
     "#define AM_CHIPSET_DDF_MIN " + macros[0][0], "#define AM_CHIPSET_DDF_MAX " + macros[0][1], ty_new,
     fn_new.replace("bpl_ddf_window(", "win_new(", 1), fn_ref.replace("bpl_ddf_window(", "win_ref(", 1),
     fn_base.replace("bpl_ddf_window(", "win_ctl(", 1), r'''
static int diff(bpl_window_t a, bpl_window_t b) { return a.start != b.start || a.end != b.end || a.unit != b.unit || a.valid != b.valid; }
int main(void)
{
    unsigned long n = 0, bad = 0, ctl = 0; am_chipset_t c; int h;
    for (unsigned s = 0; s < 1024u; s++)
        for (unsigned e = 0; e < 1024u; e++)
            for (h = 0; h < 2; h++) {
                bpl_window_t a, b, z;
                c.ddfstrt = (uint16_t)s; c.ddfstop = (uint16_t)e;
                a = win_ref(&c, h); b = win_new(&c, h); z = win_ctl(&c, h); n++;
                if (diff(a, b)) { if (bad < 5) printf("  MISMATCH DDFSTRT=$%03X DDFSTOP=$%03X hires=%d: ref %X-%X/%u/%d new %X-%X/%u/%d\n",
                                                      s, e, h, a.start, a.end, a.unit, a.valid, b.start, b.end, b.unit, b.valid); bad++; }
                if (diff(a, z)) ctl++;
            }
    printf("cases %lu; the new machine against the Reference: %lu differ; the control (D removed) against the Reference: %lu differ\n", n, bad, ctl);
    return (n == 2097152ul && bad == 0ul && ctl == 140800ul) ? 0 : 1;
}''']
open(out, "w").write("\n\n".join(c) + "\n")
PY
"${CC}" -std=c17 -O2 -Wall -Wextra -o "${X}/equiv" "${X}/equiv.c" 2> "${X}/cc.log" || { echo "  [FAIL] the program does not compile: $(head -3 "${X}/cc.log")"; echo "check_d_addendum_equiv: FAIL"; exit 1; }
OUT="$("${X}/equiv")"; RC=$?
echo "  ${OUT}"
if [ "${RC}" -eq 0 ]; then
    echo "  [PASS] 2,097,152 cases (DDFSTRT and DDFSTOP 0-1023, both modes): 0 differ between the trees; the control differs on 140,800 (D's own effect)"
    echo "check_d_addendum_equiv: PASS"
else
    echo "  [FAIL] the expected figures are 2097152 cases, 0 differing, the control 140800"
    echo "check_d_addendum_equiv: FAIL"
fi
exit "${RC}"
