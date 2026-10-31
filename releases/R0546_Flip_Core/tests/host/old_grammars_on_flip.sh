#!/usr/bin/env bash
# old_grammars_on_flip.sh - R0546 Gate 3 part A (ADR-0084 D7.1; specs/flip_core.md 7.1, 13.4): THE OLD GRAMMAR CHECKERS, UNEDITED, ON A SYNTHETIC
# CAPTURE WITH THE NEW BLOCK. The synthetic capture is derived from a real committed capture of the shipped image (R0543's
# tests/target/r0543_2_f_sota.log): the banner gains " flip-core=on" (after smp-cores=on's place), the three [R0546] boot lines are inserted before
# the first status line, and every status line's " vs: off" is replaced by a " flip: on ..." block of SPEC 7.1 whose cumulative counters rise with
# t. Then R0535's check_log_grammar.sh, R0539's check_flip_grammar.sh, R0542's tests/check_cores_log_grammar.sh, R0543's grammar (default_flip_rule.py's
# run_grammar: the latter two on the capture with picocom's text removed) and R0546's tests/check_flip_log_grammar.sh are run on the original and on
# the synthetic capture; each must give the same verdict on both (the block sits where " vs: off" sat, after max_drain_gap_us, so a checker that
# reads to fifo_empty_drains= or reads key=value pairs is untouched), and R0546's must PASS both (FG2 on the original, FG1-FG8 on the synthetic).
# Usage: bash old_grammars_on_flip.sh [capture]     exit 0 iff every verdict is as stated
set -u
HERE="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"; ROOT="$(cd "${HERE}/../../../.." && pwd)"
SRC="${1:-${ROOT}/releases/R0543_Cores_Default_Flip/tests/target/r0543_2_f_sota.log}"
X="$(mktemp -d "${TMPDIR:-/tmp}/r0546_oldg.XXXXXX")"; trap 'rm -rf "${X}"' EXIT
python3 -I -B - "${SRC}" "${X}/synthetic.log" <<'PY'
import re, sys
src, out = sys.argv[1:3]
L = open(src, encoding="utf-8", errors="replace").read().split("\n")
res, done_boot = [], False
for l in L:
    if l.startswith("=== Aminds IMAGE: "):
        l = l.replace(" smp-cores=on", " smp-cores=on flip-core=on", 1)
    m = re.match(r"^(\[R0449 KS\] t=(\d+)s .*?) vs: off( .*)?$", l)
    if m:
        if not done_boot:
            res += ["[R0546] flip core: grant ok (virt_h=3072)", "[R0546] flip core: started (nbuf=6 cut=0 phi=0 m=1000)", "[R0546] flip core: anchored period_us=19994 r12=270000000"]
            done_boot = True
        t = int(m.group(2)); fl = 250 * t // 5
        blk = (" flip: on n=6 cut=0 mode=unk phi=0 m=1000 fl=%d fp=%d cdrop=0 fdrop=%d frep=%d fskip=%d fmis=0 fage=1200/2400 fph=500/9900/19400 "
               "fskew=1/2/6/11 frt=140/180/236/251 hrt=310/470 hfail=0 fL=1180 fanc=%d fsync=%d fancbad=0 fstall=0 late=0 early=0 mix=0 hage_ms=%d fstkhw=688") % (
               fl, fl, t // 5, t // 5, t // 120, 3 if t >= 60 else 0, (1 if t >= 2 else 0) + t // 240, (t * 37) % 1000)
        l = m.group(1) + blk + (m.group(3) or "")
    res.append(l)
open(out, "w", encoding="utf-8").write("\n".join(res))
PY
FAIL=0
run() {   # run <label> <capture> -> prints rc
    case "$1" in
        R0535) bash "${ROOT}/releases/R0535_Secondary_Release/tests/host/check_log_grammar.sh" "$2" > "${X}/o" 2>&1;;
        R0539) bash "${ROOT}/releases/R0539_SMP_Flip/tests/host/check_flip_grammar.sh" "$2" > "${X}/o" 2>&1;;
        R0542) bash "${ROOT}/tests/check_cores_log_grammar.sh" "$2" > "${X}/o" 2>&1;;
        R0543) python3 -I -B -c 'import sys, importlib.util; s = importlib.util.spec_from_file_location("dfr", sys.argv[1]); m = importlib.util.module_from_spec(s); s.loader.exec_module(m); r = m.run_grammar(m.load(sys.argv[2])); print("R0543 run_grammar (its load, then the R0542 and R0539 checkers on the body): %s" % (r or "no failure")); sys.exit(0 if r == [] else 1)' "${ROOT}/releases/R0543_Cores_Default_Flip/tests/host/default_flip_rule.py" "$2" > "${X}/o" 2>&1;;
        R0546) bash "${ROOT}/tests/check_flip_log_grammar.sh" "$2" > "${X}/o" 2>&1;;
    esac
    echo $?
}
echo "=== R0546 old_grammars_on_flip.sh: the old grammar checkers on $(basename "${SRC}") and on its synthetic flip-core twin ==="
for c in R0535 R0539 R0542 R0543 R0546; do
    a="$(run "${c}" "${SRC}")"; oa="$(tail -1 "${X}/o" | cut -c1-110)"
    b="$(run "${c}" "${X}/synthetic.log")"; ob="$(tail -1 "${X}/o" | cut -c1-110)"
    if [ "${a}" = "${b}" ] && { [ "${c}" != R0546 ] || [ "${a}" = 0 ]; }; then echo "  [PASS] ${c}'s checker: the same verdict on both (rc ${a}): original '${oa}' / synthetic '${ob}'"
    else echo "  [FAIL] ${c}'s checker: rc ${a} on the original, ${b} on the synthetic ('${oa}' / '${ob}')"; FAIL=1; fi
done
exit "${FAIL}"
