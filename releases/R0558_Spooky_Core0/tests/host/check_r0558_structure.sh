#!/usr/bin/env bash
#
# check_r0558_structure.sh - R0558 (ADR-0085 Amendment A3 S1, RATIFIED by Francesco 2026-11-14, "R0558: L1 c0, L2 5, A3 a"): THE STANDING STRUCTURE RULES OF THE S1 IMAGE.
#   S1 core 0's PMU table differs from the shipped one in counter 1 only and only under AM_CORES_K_PROBE (L2D_CACHE_REFILL against L1I_CACHE_REFILL); counters 0, 2, 3, 4, 5 are the
#      shipped events; the probe of am_pmu_rpi4_begin requires the cycle counter and counters 0, 2 and 4 and does NOT name counter 1 (ADR-0057 D2.4, stated unchanged)
#   S2 BCK_NB_EDGE (board_cores.h) equals B of the reader (tests/target/k_allp_rule_ksw.py): one copy of ADR-0085 D8.3's constant
#   S3 every use of the pace pair (board_cores_k_pace_*, pw_iterations) in main.c sits inside an `#ifdef AM_CORES_K_PROBE` block
#   S4 in guest.c the line watch's step precedes the field-end read that passes watch.fields (the ordinal convention of tmaxf: fields CLOSED, counted from 1)
#   S5 the OFF view (tests/r0542_frozen_view.py's AM_CORES* conditionals resolved OFF) of board_cores.c/.h, main.c, guest.c, am_pmu_rpi4.c/.h holds none of A3's literals
#      (pw_, tmaxf, BCK_NB_EDGE, l2d_refill, pace_begin, L2D_CACHE_REFILL, AM_CORES_K_PROBE) and main.c's OFF view still prints l1i_refill: every HAL edit of A3 is under an AM_CORES* conditional
#   S6 core 1's worker table is unchanged: position 1 is L1D_CACHE_WB (AM_PMU_WEV_*), so the [CK] ... 1 line is not relabelled
#   S7 the declared-layer order: A3's declared patch comes off first, then R0555's (the frozen view's R0558_DECLARED precedes R0555_DECLARED in pre_r0542, and CD1 does the same)
# --selftest: eight mutants, each of which must make its rule fail.
# Usage: bash check_r0558_structure.sh [--selftest]      exit 0 iff every rule holds (selftest: iff every mutant is killed)
set -u
HERE="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
ROOT="$(cd "${HERE}/../../../.." && pwd)"
exec python3 -I -B - "${ROOT}" "${1:-}" <<'PY'
import os, re, sys, shutil, tempfile
ROOT, MODE = sys.argv[1], sys.argv[2]
H = "src/hal/rpi4/"
def rd(root, rel): return open(os.path.join(root, rel), encoding="utf-8").read()
def strip_c(t): return re.sub(r"/\*.*?\*/|//[^\n]*", " ", t, flags=re.S)
def under_probe(lines, pred):
    """True iff every line satisfying pred sits inside an #ifdef AM_CORES_K_PROBE block (innermost conditionals tracked)"""
    st = []
    for l in lines:
        m = re.match(r"^\s*#\s*(ifdef|ifndef|if|elif|else|endif)\b(.*)$", l)
        if m:
            kw = m.group(1)
            if kw in ("if", "ifdef", "ifndef"): st.append((kw, m.group(2).strip()))
            elif kw == "else" and st:
                k, a = st.pop(); st.append(("not " + k, a))
            elif kw == "endif" and st: st.pop()
            continue
        if pred(l) and not any(k == "ifdef" and "AM_CORES_K_PROBE" in a for k, a in st): return False
    return True
def rules(root):
    res = {}
    # S1
    pmu = rd(root, H + "am_pmu_rpi4.c"); body = pmu[pmu.index("k_pmu_events"):]; ini = body[:body.index("};")]
    exp = [r"AM_PMU_EV_INST_RETIRED,", r"#ifdef AM_CORES_K_PROBE\s*\n\s*AM_PMU_EV_L2D_CACHE_REFILL,[^\n]*\n#else\s*\n\s*AM_PMU_EV_L1I_CACHE_REFILL,\s*\n#endif", r"AM_PMU_EV_L1I_CACHE,", r"AM_PMU_EV_BR_MIS_PRED,", r"AM_PMU_EV_BR_PRED,", r"AM_PMU_EV_L1D_CACHE_REFILL"]
    pos, ok = 0, True
    for e in exp:
        m = re.compile(e).search(ini, pos)
        if not m: ok = False; break
        pos = m.end()
    probe = pmu[pmu.index("int am_pmu_rpi4_begin"):]; probe = probe[:probe.index("g_begun = ok;")]
    req = all(x in probe for x in ("pmu_cycles() <= c0", "pmu_read_ctr(0u) <= before[0]", "pmu_read_ctr(2u) <= before[2]", "pmu_read_ctr(4u) <= before[4]")) and "pmu_read_ctr(1u)" not in probe and "pmu_read_ctr(3u)" not in probe and "pmu_read_ctr(5u)" not in probe
    res["S1"] = (ok and req, "counter 1 only under PROBE, counters 0/2/3/4/5 shipped, the probe's required set (cycles, 0, 2, 4) unchanged and counter 1 not named")
    # S2
    bc = rd(root, H + "board_cores.h"); e = re.search(r"#define BCK_NB_EDGE (\d+)u", bc)
    rdr = rd(root, "releases/R0558_Spooky_Core0/tests/target/k_allp_rule_ksw.py"); b = re.search(r"^B = (\d+)", rdr, flags=re.M)
    res["S2"] = (bool(e and b and e.group(1) == b.group(1)), "BCK_NB_EDGE (%s) equals the reader's B (%s)" % (e.group(1) if e else None, b.group(1) if b else None))
    # S3
    mc = rd(root, H + "main.c").split("\n")
    res["S3"] = (under_probe(mc, lambda l: "board_cores_k_pace_" in l or "pw_iterations" in l), "every use of the pace pair in main.c is under #ifdef AM_CORES_K_PROBE")
    # S4
    g = strip_c(rd(root, H + "guest.c")); i = g.find("am_line_watch_step("); j = g.find("board_cores_k_field_end(&o, watch.fields")
    res["S4"] = (0 <= i < j, "guest.c: the line watch's step (offset %d) precedes the field-end read (offset %d)" % (i, j))
    # S5
    sys.path.insert(0, os.path.join(root, "tests")); import r0542_frozen_view as fv
    lit = re.compile(r"pw_|tmaxf|BCK_NB_EDGE|l2d_refill|pace_begin|pace_end|L2D_CACHE_REFILL|AM_CORES_K_PROBE")
    leaks = []
    for f in ("board_cores.c", "board_cores.h", "main.c", "guest.c", "am_pmu_rpi4.c", "am_pmu_rpi4.h"):
        off = fv.off_view(rd(root, H + f))
        # comments may name the literals; only code lines count
        code = strip_c(off)
        if lit.search(code): leaks.append(f)
    off_main = strip_c(fv.off_view(rd(root, H + "main.c")))
    res["S5"] = (not leaks and "l1i_refill=" in off_main, "A3's literals are absent from the OFF view of the six HAL files (leaks: %s) and main.c's OFF view prints l1i_refill" % (leaks or "none"))
    # S6
    w = pmu[pmu.index("pmuw_program_and_probe"):]
    res["S6"] = ("AM_PMU_WEV_L1D_CACHE_WB;     __asm__ volatile(\"msr pmevtyper1_el0" in w or re.search(r"AM_PMU_WEV_L1D_CACHE_WB;\s*__asm__ volatile\(\"msr pmevtyper1_el0", w) is not None, "core 1's worker table: counter 1 is L1D_CACHE_WB")
    # S7
    fvt = rd(root, "tests/r0542_frozen_view.py"); k = fvt[fvt.index("def pre_r0542"):]
    a, c = k.find("R0558_DECLARED"), k.find("R0555_DECLARED")
    cd = rd(root, "tests/check_cores_default.sh"); a2, c2 = cd.find("pf58 = "), cd.find("pf55 = ")
    res["S7"] = (0 <= a < c and 0 <= a2 < c2, "R0558's declared patch comes off before R0555's in pre_r0542 and in CD1")
    return res
def run(root):
    res = rules(root); bad = [k for k, (ok, _) in res.items() if not ok]
    return res, bad
if MODE != "--selftest":
    res, bad = run(ROOT)
    for k in sorted(res): print("  [%s] %s: %s" % ("PASS" if res[k][0] else "FAIL", k, res[k][1]))
    print("check_r0558_structure: %s" % ("every rule holds" if not bad else "FAILED: " + ", ".join(bad)))
    sys.exit(1 if bad else 0)
# ---- selftest: mutants on a scratch copy of the files the rules read
FILES = [H + f for f in ("am_pmu_rpi4.c", "am_pmu_rpi4.h", "board_cores.c", "board_cores.h", "main.c", "guest.c")] + ["tests/r0542_frozen_view.py", "tests/check_cores_default.sh", "releases/R0558_Spooky_Core0/tests/target/k_allp_rule_ksw.py"]
def scratch():
    d = tempfile.mkdtemp(prefix="r0558_struct.")
    for f in FILES:
        os.makedirs(os.path.dirname(os.path.join(d, f)), exist_ok=True); shutil.copy(os.path.join(ROOT, f), os.path.join(d, f))
    return d
def mut(rel, old, new):
    d = scratch(); p = os.path.join(d, rel); t = open(p, encoding="utf-8").read()
    assert old in t, (rel, old[:50]); open(p, "w", encoding="utf-8").write(t.replace(old, new, 1)); return d
res0, bad0 = run(ROOT)
cases = [
  ("counter 2 changed to L2D in the PROBE table", "S1", H + "am_pmu_rpi4.c", "    AM_PMU_EV_L1I_CACHE,\n", "    AM_PMU_EV_L2D_CACHE_REFILL,\n"),
  ("the probe names counter 1", "S1", H + "am_pmu_rpi4.c", "    if (pmu_read_ctr(4u) <= before[4]) {   /* BR_PRED */", "    if (pmu_read_ctr(1u) <= before[1]) { ok = 0; }\n    if (pmu_read_ctr(4u) <= before[4]) {   /* BR_PRED */"),
  ("BCK_NB_EDGE differs from the reader's B", "S2", H + "board_cores.h", "#define BCK_NB_EDGE 96450u", "#define BCK_NB_EDGE 96000u"),
  ("a pace call moved out of the PROBE conditional", "S3", H + "main.c", "#ifdef AM_CORES_K_PROBE\n    board_cores_k_pace_begin();", "#if 1\n    board_cores_k_pace_begin();"),
  ("the field-end read before the line watch's step", "S4", H + "guest.c", "board_cores_k_field_end(&o, watch.fields", "board_cores_k_field_end(&o, watch.fields"),
  ("an A3 literal outside any AM_CORES conditional", "S5", H + "main.c", "#ifdef AM_CORES_K_PROBE\n    uart0_puts(\") l2d_refill=\");", "#if 1\n    uart0_puts(\") l2d_refill=\");"),
  ("core 1's table relabelled", "S6", H + "am_pmu_rpi4.c", "AM_PMU_WEV_L1D_CACHE_WB;     __asm__", "AM_PMU_WEV_L2D_CACHE_REFILL;     __asm__"),
  ("R0555's layer before R0558's in the frozen view", "S7", "tests/r0542_frozen_view.py", "    if rel in R0558_DECLARED:", "    if rel in R0555_DECLARED_FIRST_X:"),
]
killed = 0
for name, rule, rel, old, new in cases:
    if rule == "S4":
        d = scratch(); p = os.path.join(d, rel); t = open(p, encoding="utf-8").read()
        i = t.find("am_line_watch_step("); j = t.find("board_cores_k_field_end(&o, watch.fields")
        # move the step's statement after the field-end call: crude but exact for the rule - drop the first step call's name
        t = t[:i] + "am_line_watch_step_X(" + t[i + len("am_line_watch_step("):]; t = t + "\n/* am_line_watch_step( */\n"; open(p, "w", encoding="utf-8").write(t)
    else:
        try: d = mut(rel, old, new)
        except AssertionError as e: print("  [FAIL] mutant '%s': anchor missing %s" % (name, e)); continue
    r, bad = run(d); shutil.rmtree(d)
    if rule in bad: killed += 1; print("  [KILLED] %s -> %s fails (failing: %s)" % (name, rule, ",".join(bad)))
    else: print("  [SURVIVED] %s: failing rules %s (want [%s])" % (name, bad, rule))
ok = (not bad0) and killed == len(cases)
print("selftest: identity %s; %d of %d mutants killed, each by its own rule" % ("holds" if not bad0 else "FAILS: " + ",".join(bad0), killed, len(cases)))
sys.exit(0 if ok else 1)
PY
