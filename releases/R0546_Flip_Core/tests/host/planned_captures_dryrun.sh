#!/usr/bin/env bash
#
# planned_captures_dryrun.sh - R0546 Gate 3 part B (specs/flip_core.md 13 "speedup_reading.py usable on the planned captures"; ADR-0084 D12.5, ADR-0083 A4 (b),
# A-Q5 (b)) - A DRY RUN OF THE READINGS OF SITTING (b) on captures of the shape the sitting will produce, made from COMMITTED board captures (no board, no
# sitting): R0543's six benchmark captures (its S and F arms, 2026-10-14/15) are rewritten, in a scratch directory, into the names and the status-line shape
# of R0546's images - S: the image name r0546-bench-s; F: the name r0546-bench-f, the banner tokens ' flip-core=on flip-cut=on', the three [R0546] boot
# lines, the flip block of SPEC 7.1 in the place of ' vs: off' (values of the shape the measurement boot printed), wk's core-2 count 0 (O-9), and State of
# the Art extended from t = 180 to t = 260 by repeating its last status line with t and frame advanced (the sitting's stop; only the picture and F4 read
# past 180). Then it runs, unedited: (1) R0544's speedup_reading.py with R0540's committed R and P captures, --c-name r0546-bench-f --s-name r0546-bench-s
# and R0540's identity proof (the C' arm's reading as flip_sitting_rule.py --speedup runs it); (2) flip_sitting_rule.py and its Perl second reader on the
# six rewritten captures with a synthetic pair of H boots (R0544's own synthetic form) and a synthetic statement, grammars on. NOTHING HERE IS A RESULT:
# the numbers are R0543's image's, renamed; the point is that the scripts accept, parse and read captures of the planned shape end to end.
# Usage: bash planned_captures_dryrun.sh      (exit 0 iff the speedup reading exits 0 or 4 with a READING line and both rule readers agree)
set -u
HERE="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"; ROOT="$(cd "${HERE}/../../../.." && pwd)"
X="$(mktemp -d "${TMPDIR:-/tmp}/r0546_dry.XXXXXX")"; trap 'rm -rf "${X}"' EXIT
T43="${ROOT}/releases/R0543_Cores_Default_Flip/tests/target"; T40="${ROOT}/releases/R0540_Cores_Allocation/tests/target"
python3 -I -B - "${T43}" "${X}" <<'PY'
import os, re, sys
T, X = sys.argv[1], sys.argv[2]
def blk(t):
    return (" flip: on n=5 cut=1 mode=O2 phi=-4907 m=1000 fl=%d fp=%d cdrop=%d fdrop=%d frep=%d fskip=%d fmis=0 fage=9000/19000 fph=1000/9000/18000 fskew=0/0/0/7 "
            "frt=84/85/1176/1520 hrt=14/15 hfail=0 fL=0 fanc=0 fsync=%d fancbad=0 fstall=0 late=0 early=0 mix=0 hage_ms=512 fstkhw=688") % (
            max(0, 47 * t - 40), 50 * t, t, t, 2 * t, t // 40, 1 + t // 25)
for src, role, dst in (("r0543_1_s_sota.log", "S", "s_sota.log"), ("r0543_4_s_capricorn.log", "S", "s_capricorn.log"), ("r0543_5_s_wb13.log", "S", "s_wb13.log"),
                       ("r0543_2_f_sota.log", "F", "f_sota.log"), ("r0543_3_f_capricorn.log", "F", "f_capricorn.log"), ("r0543_6_f_wb13.log", "F", "f_wb13.log")):
    txt = open(os.path.join(T, src), "rb").read().decode("utf-8", errors="replace")
    if role == "S":
        txt = txt.replace("=== Aminds IMAGE: r0543-bench-s [", "=== Aminds IMAGE: r0546-bench-s [", 1)
    else:
        txt = txt.replace("=== Aminds IMAGE: r0543-bench-f [", "=== Aminds IMAGE: r0546-bench-f [", 1).replace(" smp-cores=on disk=", " smp-cores=on flip-core=on flip-cut=on disk=", 1)
        txt = re.sub(r"(\[BOOT\] 8 am_machine_reset -> AM_OK\r?\n)", r"\1[R0546] flip core: grant ok (virt_h=2560)\n[R0546] flip core: started (nbuf=5 cut=1 phi=-4907 m=1000)\n"
                     r"[R0546] flip core: anchored period_us=19999 r12=61673895\n", txt, count=1)
        out, last = [], None
        for l in txt.split("\n"):
            m = re.match(r"^\[R0449 KS\] t=(\d+)s ", l)
            if m:
                t = int(m.group(1))
                l = l.replace(" vs: off", blk(t), 1)
                l = re.sub(r" wk=(\d+)/2/1", r" wk=\1/0/1", l)
                last = (len(out), t, l)
            out.append(l)
        if dst == "f_sota.log" and last:
            i, t0, l0 = last
            ext = []
            for t in range(t0 + 5, 261, 5):
                l = re.sub(r"^\[R0449 KS\] t=\d+s frame=\d+", "[R0449 KS] t=%ds frame=%d" % (t, 50 * t), l0)
                l = l.replace(blk(t0), blk(t))
                w1 = int(re.search(r" wk=(\d+)/0/1", l0).group(1))
                l = re.sub(r" wk=\d+/0/1", " wk=%d/0/1" % (w1 + 30000 * (t - t0) // 5), l)
                ext.append(l)
            out[i + 1:i + 1] = ext
        txt = "\n".join(out)
    open(os.path.join(X, dst), "w", encoding="utf-8").write(txt)
print("rewritten: " + " ".join(sorted(os.listdir(X))))
PY
FAIL=0
echo "=== (1) R0544's speedup_reading.py, unedited, on the planned shape (R and P: R0540's committed captures; C' = r0546-bench-f, S = r0546-bench-s) ==="
python3 -I -B "${ROOT}/releases/R0544_Cores_Acceptance/tests/host/speedup_reading.py" --identity-proof "${T40}/reference_identity.out" --c-name r0546-bench-f --s-name r0546-bench-s \
    --label "DRY RUN on R0543's captures renamed - not a result" \
    "${T40}/01-r-sota.log" "${T40}/02-f-sota.log" "${T40}/03-f-capricorn.log" "${T40}/04-r-capricorn.log" "${T40}/05-r-wb13.log" "${T40}/06-f-wb13.log" \
    "${X}/s_sota.log" "${X}/s_capricorn.log" "${X}/s_wb13.log" "${X}/f_sota.log" "${X}/f_capricorn.log" "${X}/f_wb13.log" > "${X}/speedup.out" 2>&1
SRC=$?; sed 's/^/    /' "${X}/speedup.out" | head -60
if { [ "${SRC}" -eq 0 ] || [ "${SRC}" -eq 4 ]; } && grep -q '^READING:' "${X}/speedup.out"; then echo "  [PASS] speedup_reading.py reads the planned shape: exit ${SRC}, $(grep '^READING:' "${X}/speedup.out" | cut -c1-60)..."
else echo "  [FAIL] speedup_reading.py exit ${SRC} on the planned shape"; FAIL=1; fi
echo "=== (2) flip_sitting_rule.py and flip_sitting_rule_2.sh on the six rewritten captures (grammars on), synthetic H boots and statement ==="
python3 -I -B - "${HERE}" "${X}" <<'PY'
import importlib.util, os, sys
sys.dont_write_bytecode = True
spec = importlib.util.spec_from_file_location("fsr", os.path.join(sys.argv[1], "flip_sitting_rule.py")); m = importlib.util.module_from_spec(spec); spec.loader.exec_module(m)
X = sys.argv[2]
orc = []
for i, (title, disk) in enumerate((("Capricorn One", "Capricorn One (Cydonia).adf"), ("Workbench 1.3", "Wb13_1.adf")), 1):
    orc += list(m.bo.synth(X, "h%d" % i, title, disk))
open(os.path.join(X, "statement.txt"), "w").write(m.statement_text(note="dry run, not his words"))
open(os.path.join(X, "oracle.args"), "w").write("\n".join(orc))
PY
mapfile -t ORC < "${X}/oracle.args"
CAPS=("${X}/s_sota.log" "${X}/f_sota.log" "${X}/s_capricorn.log" "${X}/f_capricorn.log" "${X}/s_wb13.log" "${X}/f_wb13.log")
python3 -I -B "${HERE}/flip_sitting_rule.py" "${CAPS[@]}" --statement "${X}/statement.txt" --oracle "${ORC[@]}" --h-id abc1234 > "${X}/rule1.out" 2>&1; R1=$?
bash "${HERE}/flip_sitting_rule_2.sh" "${CAPS[@]}" --statement "${X}/statement.txt" --oracle "${ORC[@]}" --h-id abc1234 > "${X}/rule2.out" 2>&1; R2=$?
grep -vE '^\s+(F4|    )' "${X}/rule1.out" | sed 's/^/    /' | cut -c1-230
C1=$(grep '^canonical:' "${X}/rule1.out"); C2=$(grep '^canonical:' "${X}/rule2.out")
echo "    second reader: ${C2}"
if [ -n "${C1}" ] && [ "${C1}" = "${C2}" ] && [ "${R1}" = "${R2}" ]; then echo "  [PASS] both rule readers read the planned shape and agree (exit ${R1}): ${C1#canonical: }"
else echo "  [FAIL] the rule readers: exit ${R1}/${R2}, '${C1}' / '${C2}'"; FAIL=1; fi
echo "planned_captures_dryrun: $([ "${FAIL}" -eq 0 ] && echo 'the readings accept the planned shape end to end (NOT a result)' || echo 'FAILURES above')"
exit "${FAIL}"
