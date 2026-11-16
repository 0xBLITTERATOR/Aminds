#!/usr/bin/env bash
#
# check_cores_structure.sh - R0541 (specs/denise_core1_host.md 8.1, CS1-CS10; ADR-0080 D3.1, D4.2, D5, D6.1, D8.4, D9, D2.3, RATIFIED by
# Francesco 2026-10-11, "A-Q2: (a); A-Q1: sì a tutti i gruppi.") - THE CORES SCHEDULE'S STRUCTURE.
#
#   CS1  every _Atomic object in src/machine and include/aminds is a word of the cell table (pub; replayed_serial, ring_w, ring_overflow;
#        ring_r; lock) - _Atomic elsewhere only as the lock functions' pointer parameters (am_cores.h, am_cores.c)
#   CS2  a store to a cell word occurs only in its owner's functions (D3.1); the lock word is CASed and stored only in am_cores.c
#   CS3  the worker's units (am_denise.c, am_cores.c) include no am_bus.h and name no am_bus_t member; am_cores_worker_run calls only
#        am_denise_* functions (and the check build's failure function)
#        [Amended by ADR-0081 (R0542), RATIFIED by Francesco 2026-10-12 ("R0542: A-Q1 sì a tutti i gruppi; A-Q2 a; A-Q3 c."), D1 and D16:
#        the worker's one record is am_cores_worker_step and am_cores_worker_run is its loop - so am_cores_worker_run calls only
#        am_cores_worker_step, and am_cores_worker_step calls only am_denise_* functions (and the check build's failure function).]
#   CS4  memory orders: acquire and release, relaxed only at the listed places (own-word loads, init stores, the CAS failure order);
#        no seq_cst, no atomic_thread_fence, no volatile and no __asm__ in src/machine; no implicit atomic access (every cell word is
#        reached through its address: atomic_*_explicit(&..., or the lock functions); compare-exchange only in am_cores.c
#   CS5  no pthread, sched_, system register or WFE text in src/machine
#   CS6  the callers of the spin primitive are exactly the eight waits of D9 (fq bus_den_open, merge am_bus_den_wait, wrap
#        am_bus_cores_step_end, drain-reset am_bus_den_machine_reset_begin, drain-sink am_bus_display_attach and _detach, drain-switch
#        am_bus_cores_drain_switch, quiesce am_bus_cores_quiesce, lock am_bus_cores_lock0); none from am_chipset_tick, bus_pres_* or
#        am_bus_deliver_rows; in enter_one_cck bus_den_open precedes am_chipset_tick; in am_machine_step the step-end (the wrap wait) precedes
#        am_bus_deliver_rows
#        [Amended by ADR-0085 (R0555), RATIFIED by Francesco 2026-11-09 ("R0555: Q1 a, Q2 a, Q3 a, Q4 a, Q5 a, Q6 a"), D3, D4.6 (c), D9.1:
#        the wrap wait removed, so SEVEN waits; merge reached from the CLXDAT read (am_bus_den_wait's one am_bus.c caller is
#        am_bus_clx_read_sync); drain-sink also from bus_audio_change.]
#   CS7  the OFF preprocessed identity (releases/R0541_Denise_Core1/tests/host/off_preprocessed_identity.sh)
#   CS8  the _Static_asserts of the layout exist (am_denise.h, am_machine.h)
#   CS9  every member R0541 added to am_bus_t and am_machine_t is listed in HASH-EXCLUSIONS
#   CS10 the -D sets of the cores libraries (PUBLIC; AM_CORES alone, + AM_CORES_SWITCH, + AM_CORES_CHECK); the check libraries linked by
#        T-LIVE, T-STALL and T-QUEUE (d) only; T-FA, T-SINKS and refexport_cores linked to aminds_machine_cores; the replay wraps only on
#        the cores tests and refexport_cores; no __wrap_ or __real_ in src/machine or include/aminds
#        [Amended by ADR-0085 (R0555), D10.5, D11: a SEVENTH library, aminds_machine_cores_switch_check (AM_CORES AM_CORES_SWITCH
#        AM_CORES_CHECK), linked by T-CLX alone; T-CLXSEQ and T-PFULL on the check library, T-HOLD on the switch library; r0555_rx_test.
#        CS2: pub is also stored by am_machine_cores_set_class at S -> P (D4.2, Amends row 13).]
#        [Amended by ADR-0081 Amendment A1 (R0542), RATIFIED by Francesco 2026-10-12 ("R0542 A1: A1-Q1 sì a tutti i gruppi; A1-Q2 a;
#        A1-Q4 a."), Amends A1-25 (D21.4 (i)): a SIXTH library, aminds_machine_cores_d32, PUBLIC AM_CORES AM_DEN_DEPTH=32u (the W image's
#        working depth), linked by test_den_worker_asm_w32 and by nothing else.]
#
# Comment-blind: the rules read comment-stripped text in the ON view (AM_CORES, AM_CORES_CHECK, AM_CORES_SWITCH defined; other directives
# kept). --selftest applies one planted defect per rule to a scratch copy and requires that rule, and only it, to fail.
# Usage: bash tests/check_cores_structure.sh [--selftest] [repo-root]
set -u
SELF=0; [ "${1:-}" = "--selftest" ] && { SELF=1; shift; }
ROOT="$(cd "${1:-$(dirname "${BASH_SOURCE[0]}")/..}" && pwd)"
run_rules() {   # run_rules <root> [<skip-cs7>]
python3 -I -B - "$1" "${2:-0}" <<'PY'
import os, re, subprocess, sys
ROOT, SKIP7 = sys.argv[1], sys.argv[2] == "1"
res = []
def rule(n, ok, msg):
    res.append((n, ok)); print("  [%s] %s: %s" % ("PASS" if ok else "FAIL", n, msg))
def read(p):
    try: return open(os.path.join(ROOT, p), encoding="utf-8", errors="replace").read()
    except OSError: return ""
def strip(t):
    return re.sub(r'"(?:\\.|[^"\\\n])*"|/\*.*?\*/|//[^\n]*', lambda m: '""' if m.group(0).startswith('"') else ' ', t, flags=re.S)
def view(t, on=True):
    out, st, act = [], [], True
    for l in t.split("\n"):
        m = re.match(r"\s*#\s*(ifdef|ifndef|if)\b", l)
        if m:
            if re.search(r"(?:^|[^A-Za-z0-9_])AM_CORES\w*", l):
                v = (not on) if m.group(1) == "ifndef" else on
                st.append(("c", act, v)); act = act and v; out.append(""); continue
            st.append(("o", act, False)); out.append(l if act else ""); continue
        if re.match(r"\s*#\s*(else|elif)\b", l) and st:
            if st[-1][0] == "c": act = st[-1][1] and not st[-1][2]; out.append(""); continue
            out.append(l if st[-1][1] else ""); continue
        if re.match(r"\s*#\s*endif\b", l) and st:
            k, a, _ = st.pop(); act = a; out.append("" if k == "c" else (l if a else "")); continue
        out.append(l if act else "")
    return "\n".join(out)
def funcs(t):
    """{name: body} of the function definitions at file scope of a stripped, viewed text"""
    fs = {}
    for m in re.finditer(r"^[A-Za-z_][^;{}()\n]*?\b([A-Za-z_]\w*)\s*\(([^;{}]*?)\)\s*\{", t, flags=re.M):
        name, i, d = m.group(1), m.end() - 1, 0
        for j in range(i, len(t)):
            if t[j] == "{": d += 1
            elif t[j] == "}":
                d -= 1
                if d == 0: fs[name] = t[i:j + 1]; break
    return fs
MACH = sorted(f for f in os.listdir(os.path.join(ROOT, "src/machine")) if f.endswith(".c"))
HDRS = sorted(f for f in os.listdir(os.path.join(ROOT, "include/aminds")) if f.endswith(".h"))
SRC = {f: view(strip(read("src/machine/" + f))) for f in MACH}
HDR = {f: view(strip(read("include/aminds/" + f))) for f in HDRS}
CELL = {"pub": "P", "replayed_serial": "D", "ring_w": "D", "ring_overflow": "D", "ring_r": "R", "lock": "A"}
# ---- CS1
bad = []
for f, t in list(SRC.items()) + list(HDR.items()):
    for m in re.finditer(r"_Atomic\s+(?:unsigned\s+)?\w+\s*(\*?)\s*(\w+)\s*([;,)])", t):
        ptr, name, end = m.group(1), m.group(2), m.group(3)
        if ptr and end in ",)" and f in ("am_cores.h", "am_cores.c") and name == "lock": continue
        if end == ";" and not ptr and name in CELL: continue
        bad.append("%s: _Atomic %s%s" % (f, ptr, name))
names = set(re.findall(r"_Atomic\s+\w+\s+(\w+)\s*;", HDR.get("am_denise.h", "") + HDR.get("am_cores.h", "")))
if names != set(CELL): bad.append("the cell words declared are %s, not the table's %s" % (sorted(names), sorted(CELL)))
rule("CS1", not bad, "every _Atomic object is a cell word of D3.1 (pub; replayed_serial, ring_w, ring_overflow; ring_r; lock)" if not bad else "; ".join(bad[:6]))
# ---- CS2
# [R0555 / ADR-0085 D4.2, Amends row 13 (RATIFIED by Francesco 2026-11-09): at S -> P core 0 release-stores pub = den_serial - 1 in
# am_machine_cores_set_class - a third store of pub, core 0's. Amended where it lives. Was: am_bus.c's two.]
OWN = {"pub": {"am_bus.c": {"bus_den_hand_over", "am_bus_cores_start"}, "am_machine.c": {"am_machine_cores_set_class"}},
       "replayed_serial": {"am_denise.c": {"am_denise_replay", "am_denise_process_reset_only", "am_denise_init"}},
       "ring_w": {"am_denise.c": {"am_denise_replay", "am_denise_init"}},
       "ring_overflow": {"am_denise.c": {"am_denise_replay", "am_denise_init"}},
       "ring_r": {"am_denise.c": {"am_denise_ring_release", "am_denise_init"}},
       "lock": {"am_cores.c": {"am_lock_take", "am_lock_try", "am_lock_drop"}}}
bad, seen = [], {w: set() for w in OWN}
for f, t in SRC.items():
    for fn, body in funcs(t).items():
        for m in re.finditer(r"atomic_(store|exchange|compare_exchange_\w+|fetch_\w+)_explicit\s*\(\s*(?:&\s*[\w.>\-]*?\b(\w+)|(lock))\s*,", body):
            w = m.group(2) or m.group(3)
            if w not in OWN: bad.append("%s:%s stores %s, not a cell word" % (f, fn, w)); continue
            seen[w].add((f, fn))
            if fn not in OWN[w].get(f, set()): bad.append("%s:%s stores %s (owners %s)" % (f, fn, w, OWN[w]))
for w in OWN:
    want = {(f, fn) for f, fs in OWN[w].items() for fn in fs}
    if seen[w] != want: bad.append("%s's stores at %s, want %s" % (w, sorted(seen[w]), sorted(want)))
rule("CS2", not bad, "each cell word is stored only by its owner's functions (D3.1); the lock word only by am_cores.c's three" if not bad else "; ".join(bad[:5]))
# ---- CS3
bad = []
for f in ("am_denise.c", "am_cores.c"):
    raw = read("src/machine/" + f)
    if re.search(r'#\s*include\s*"aminds/am_bus\.h"', raw): bad.append("%s includes am_bus.h" % f)
    if re.search(r"\bbus\s*->|\bam_bus_t\b|\bstruct\s+am_bus\b", SRC[f]): bad.append("%s names the bus" % f)
    for mem in ("den_serial", "den_open", "den_recs", "den_cores", "wrap_pending", "pres", "stall", "wait_active", "fields_closed"):
        if re.search(r"->\s*%s\b" % mem, SRC[f]): bad.append("%s names am_bus_t's %s" % (f, mem))
# R0542 (ADR-0081 D1, D16; amended where it lives): am_cores_worker_run is the loop of am_cores_worker_step and calls nothing else; the step
# calls only am_denise_* (and the check build's failure function). Was: am_cores_worker_run calls only am_denise_*.
KW = {"if", "for", "while", "return", "atomic_load_explicit", "sizeof"}
w = funcs(SRC["am_cores.c"]).get("am_cores_worker_run", "")
ws = funcs(SRC["am_cores.c"]).get("am_cores_worker_step", "")
calls_run = set(re.findall(r"\b([A-Za-z_]\w*)\s*\(", w)) - KW
calls = set(re.findall(r"\b([A-Za-z_]\w*)\s*\(", ws)) - KW
extra = sorted(c for c in calls if not c.startswith("am_denise_") and c != "am_cores_check_fail")
if not w: bad.append("am_cores_worker_run not found")
if not ws: bad.append("am_cores_worker_step not found")
if w and calls_run != {"am_cores_worker_step"}: bad.append("am_cores_worker_run calls %s (want only am_cores_worker_step)" % sorted(calls_run))
if extra: bad.append("am_cores_worker_step calls %s" % extra)
rule("CS3", not bad, "am_denise.c and am_cores.c include no am_bus.h and name no am_bus_t member; am_cores_worker_run calls only am_cores_worker_step, which calls only am_denise_* (%s)" % sorted(calls) if not bad else "; ".join(bad))
# ---- CS4
RELAX = {("am_denise.c", "am_denise_init"), ("am_denise.c", "am_denise_replay"), ("am_denise.c", "am_denise_ring_peek"),
         ("am_denise.c", "am_denise_ring_release"), ("am_denise.c", "am_denise_ring_mark"), ("am_cores.c", "am_lock_take"),
         ("am_cores.c", "am_lock_try"), ("am_bus.c", "cores_check"), ("am_bus.c", "cores_stall"), ("am_bus.c", "am_bus_cores_start"),
         ("am_bus.c", "am_bus_cores_quiesce")}
bad = []
for f, t in SRC.items():
    if re.search(r"memory_order_seq_cst|atomic_thread_fence|atomic_signal_fence", t): bad.append("%s: seq_cst or a fence" % f)
    if re.search(r"\bvolatile\b", t): bad.append("%s: volatile" % f)
    if re.search(r"\b__asm__\b|\basm\s*\(", t): bad.append("%s: assembly" % f)
    if re.search(r"\batomic_(load|store|exchange|compare_exchange_strong|compare_exchange_weak|fetch_\w+)\s*\(", t): bad.append("%s: an implicit (seq_cst) atomic call" % f)
    if f != "am_cores.c" and re.search(r"atomic_(compare_)?exchange", t): bad.append("%s: an exchange outside am_cores.c" % f)
    for fn, body in funcs(t).items():
        if "memory_order_relaxed" in body and (f, fn) not in RELAX: bad.append("%s:%s uses relaxed (not listed)" % (f, fn))
        for m in re.finditer(r"(->|\.)\s*(replayed_serial|ring_w|ring_r|ring_overflow|pub|lock)\b", body):
            k = m.start()   # walk back over the postfix expression (identifiers, -> . and [...]) to the character before it
            while k > 0:
                c = body[k - 1]
                if c.isalnum() or c in "_.>-" or c.isspace(): k -= 1; continue
                if c == "]":
                    dd = 0
                    while k > 0:
                        k -= 1
                        if body[k] == "]": dd += 1
                        elif body[k] == "[":
                            dd -= 1
                            if dd == 0: break
                    continue
                break
            expr = body[k:m.end()]
            # only the cell words themselves: Denise's (reached through den/denise) and cell P's pub (through P.); the same names elsewhere -
            # Paula's ring_w and ring_overflow, the stall record's pub and lock - are plain words of other structs
            if m.group(2) == "pub" and not re.search(r"\bP\s*\.\s*pub\b", expr): continue
            if m.group(2) != "pub" and not re.search(r"\bden\b|\bdenise\b", expr): continue
            if k == 0 or body[k - 1] != "&":
                bad.append("%s:%s reaches %s without its address (an implicit atomic access: %s)" % (f, fn, m.group(2), " ".join(expr.split())[:50]))
rule("CS4", not bad, "acquire/release only, relaxed at the %d listed places; no seq_cst, fence, volatile or assembly in src/machine; every cell word reached through its address; exchanges only in am_cores.c" % len(RELAX) if not bad else "; ".join(sorted(set(bad))[:6]))
# ---- CS5
bad = []
for f in MACH:
    raw = strip(read("src/machine/" + f))
    for pat in (r"\bpthread\w*", r"\bsched_\w+", r"\bmrs\b|\bmsr\b", r"\bwfe\b|\bWFE\b|\bsev\b", r"\bcntpct_el0\b|\bcntvct_el0\b"):
        if re.search(pat, raw): bad.append("%s: %s" % (f, pat))
rule("CS5", not bad, "no pthread, sched_, system register or WFE text in src/machine" if not bad else "; ".join(bad))
# ---- CS6
bus = funcs(SRC["am_bus.c"]); mach = funcs(SRC["am_machine.c"])
# [R0555 / ADR-0085 D3, D9.1 (RATIFIED by Francesco 2026-11-09): the wrap wait is removed (wrap retired), so the waits are SEVEN; merge
# is reached only from the CLXDAT read (am_bus_den_wait's caller am_bus_clx_read_sync, and the deferred boundary); drain-sink also on the
# audio sink's change (bus_audio_change). Amended where it lives. Was: eight waits, the wrap wait in am_bus_cores_step_end, drain-sink
# from the display attach and detach only, and "the wrap wait precedes the step's delivery".]
want_spin = {("bus_den_open", "AM_CORES_W_FQ"), ("am_bus_den_wait", "AM_CORES_W_MERGE"),
             ("am_bus_cores_lock0", "AM_CORES_W_LOCK"), ("am_bus_cores_quiesce", "AM_CORES_W_QUIESCE"), ("cores_drain", "name")}
want_drain = {("am_bus_den_machine_reset_begin", "AM_CORES_W_DRAIN_RESET"), ("am_bus_display_attach", "AM_CORES_W_DRAIN_SINK"),
              ("am_bus_display_detach", "AM_CORES_W_DRAIN_SINK"), ("bus_audio_change", "AM_CORES_W_DRAIN_SINK"), ("am_bus_cores_drain_switch", "AM_CORES_W_DRAIN_SWITCH")}
got_spin = {(fn, m.group(1)) for fn, b in bus.items() if fn != "cores_spin" for m in re.finditer(r"\bcores_spin\s*\(\s*bus\s*,\s*(\w+)", b)}
got_drain = {(fn, m.group(1)) for fn, b in bus.items() for m in re.finditer(r"\bcores_drain\s*\(\s*bus\s*,\s*(\w+)", b)}
bad = []
if got_spin != want_spin: bad.append("cores_spin's callers %s, want %s" % (sorted(got_spin), sorted(want_spin)))
if got_drain != want_drain: bad.append("cores_drain's callers %s, want %s" % (sorted(got_drain), sorted(want_drain)))
names8 = {n for _, n in got_spin | got_drain if n != "name"}
if len(names8) != 7: bad.append("%d wait names, not seven: %s" % (len(names8), sorted(names8)))
w_callers = sorted(fn for fn, b in bus.items() if fn not in ("am_bus_den_wait",) and re.search(r"\bam_bus_den_wait\s*\(", b))
if w_callers != ["am_bus_clx_read_sync"]: bad.append("am_bus_den_wait is called in am_bus.c from %s, want am_bus_clx_read_sync alone (the read's merge, ADR-0085 D2.2)" % w_callers)
for f2, t2 in SRC.items():
    if f2 != "am_bus.c" and re.search(r"\bcores_(spin|drain)\s*\(", t2): bad.append("%s calls the spin primitive" % f2)
for fn in [k for k in bus if k.startswith("bus_pres_")] + ["am_bus_deliver_rows", "am_bus_present"]:
    if re.search(r"\bcores_(spin|drain)\s*\(|\bam_bus_den_wait\s*\(|\bam_bus_cores_\w+\s*\(", bus.get(fn, "")): bad.append("%s reaches a wait" % fn)
cs = funcs(SRC["am_chipset.c"]).get("am_chipset_tick", "")
if re.search(r"\bam_bus_\w+\s*\(|\bcores_\w+\s*\(", cs): bad.append("am_chipset_tick calls the bus")
e = bus.get("enter_one_cck", "")
if not (0 <= e.find("bus_den_open(") < e.find("am_chipset_tick(")): bad.append("in enter_one_cck bus_den_open does not precede am_chipset_tick")
s = mach.get("am_machine_step", "")
if not (0 <= s.find("am_bus_cores_step_end(") < s.find("am_bus_deliver_rows(")): bad.append("in am_machine_step the step's end (Denise's latch) does not precede am_bus_deliver_rows")
o = bus.get("bus_den_open", "")
if not (0 <= o.find("cores_spin(") < o.find("bus->den_open = next")): bad.append("in bus_den_open the full-queue wait is not first")
rule("CS6", not bad, "the spin primitive's callers are the seven waits (%s; wrap retired, ADR-0085 D9.1); none from am_chipset_tick, bus_pres_* or the delivery; the full-queue wait precedes the clock's chipset tick" % ", ".join(sorted(names8)) if not bad else "; ".join(bad))
# ---- CS7
if SKIP7: print("  [SKIP] CS7: the selftest's scratch tree (CS7 is the OFF identity script, run on the real tree)")
else:
    r = subprocess.run(["bash", os.path.join(ROOT, "releases/R0541_Denise_Core1/tests/host/off_preprocessed_identity.sh"), ROOT], capture_output=True, text=True)
    rule("CS7", r.returncode == 0, (r.stdout.strip().splitlines() or ["no output"])[-1].strip())
# ---- CS8
dh, mh = read("include/aminds/am_denise.h"), read("include/aminds/am_machine.h")
want8 = [(dh, r"_Static_assert\(AM_DEN_RING >= AM_DEN_POOL \+ 1u"), (dh, r"sizeof\(am_den_record_t\) == 6680u && offsetof\(am_den_record_t, digest\) == 32u"),
         (dh, r"sizeof\(am_den_row_t\) == 3680u"), (dh, r"_Alignof\(am_denise_t\) == 128u"), (dh, r"offsetof\(am_denise_t, replayed_serial\) % 128u == 0u"),
         (dh, r"offsetof\(am_denise_t, lock\) - offsetof\(am_denise_t, ring_r\) == 128u"), (dh, r"offsetof\(am_denise_t, ring\) - offsetof\(am_denise_t, lock\) == 384u"),
         (mh, r"_Alignof\(am_machine_t\) == 128u"), (mh, r"sizeof\(\(\(am_cores_t \*\)0\)->P\) == 128u"), (mh, r"offsetof\(am_machine_t, den_rec\) % 128u == 0u")]
miss = [p for t, p in want8 if not re.search(p, t)]
rule("CS8", not miss, "the %d layout _Static_asserts are present" % len(want8) if not miss else "missing: %s" % miss)
# ---- CS9
raw = read("src/machine/am_machine.c")
tab = raw[raw.find("HASH-EXCLUSIONS (ADR-0069 D2)"):raw.find("HASH-EXCLUSIONS-END")]
need = ["am_bus_t." + m for m in ("den_cores", "cores", "wrap_pending", "wrap_serial", "step_wrapped", "stall", "fqw", "ww", "mw", "fqw_t", "ww_t", "mw_t",
                                    "wait_n", "wait_spun", "spins", "wait_max", "wait_active")] + ["am_machine_t.cores"]
miss = [n for n in need if not re.search(r"\*\s+%s - " % re.escape(n), tab)]
rule("CS9", not miss, "the %d members R0541 added to am_bus_t and am_machine_t are in HASH-EXCLUSIONS by name, each with its reason" % len(need) if not miss else "not listed: %s" % miss)
# ---- CS10
cm = read("CMakeLists.txt"); cmc = re.sub(r"#[^\n]*", "", cm)
bad = []
for lib, want in (("aminds_machine_cores", "AM_CORES"), ("aminds_machine_cores_switch", "AM_CORES AM_CORES_SWITCH"), ("aminds_machine_cores_check", "AM_CORES AM_CORES_CHECK"),
                  ("aminds_machine_cores_check_outline", "AM_CORES AM_CORES_CHECK"), ("aminds_machine_cores_tsan", "AM_CORES"),
                  ("aminds_machine_cores_d32", "AM_CORES AM_DEN_DEPTH=32u"),   # the sixth: ADR-0081 Amendment A1 (R0542), Amends A1-25
                  ("aminds_machine_cores_switch_check", "AM_CORES AM_CORES_SWITCH AM_CORES_CHECK")):   # [the seventh: R0555, ADR-0085 D10.5, D11 (T-CLX)]
    m = re.search(r"target_compile_definitions\(\s*%s\s+PUBLIC\s+([^)]*)\)" % re.escape(lib), cmc)
    if not m or m.group(1).split() != want.split(): bad.append("%s's -D set is %s, want PUBLIC %s" % (lib, m.group(1).split() if m else None, want))
links = {}
for m in re.finditer(r"r05(?:41|55)_rx_test\(\s*(\w+)\s+\S+\s+(\w+)", cmc): links[m.group(1)] = m.group(2)   # [R0555: its tests are r0555_rx_test's]
for m in re.finditer(r"target_link_libraries\(\s*(\w+)\s+PRIVATE\s+(aminds_machine\w*)", cmc): links.setdefault(m.group(1), m.group(2))
for m in re.finditer(r"target_link_libraries\(\s*(\w+)\s+PUBLIC\s+(aminds_machine_cores\w*)", cmc): links.setdefault(m.group(1), m.group(2))
chk = sorted(t for t, l in links.items() if l.startswith("aminds_machine_cores_check"))
# [R0555 / ADR-0085 D10.5, D11: T-CLXSEQ and T-PFULL on the check library, T-CLX on the seventh (switch + check), T-HOLD on the switch
# library. Amended where it lives. Was: T-LIVE (and its outline variant), T-STALL and T-QUEUE (d) only; the switch library by T-SWITCH alone.]
# [R0562 proposal A / ADR-0066 Amendment A2 (RATIFIED by Francesco 2026-11-15, "R0562 A: ratifico"), the draft's "Mutants" 3: the cores schedule with no line, on the check library, is the instrument that
# shows ADR-0080's mutant 14 killed on the changed code - releases/R0562_Core0_HAL/tests/host/test_cores_digest_skip.c, registered through r0541_rx_test (so it carries the replay wraps, as CS10 requires).
# Amended where it lives. Was: the six tests above without it.]
if chk != ["test_cores_clxseq", "test_cores_digest_skip", "test_cores_live", "test_cores_live_outline", "test_cores_pfull", "test_cores_queue_check", "test_cores_stall"]: bad.append("the check libraries are linked by %s" % chk)
sc = sorted(t for t, l in links.items() if l == "aminds_machine_cores_switch_check")
if sc != ["test_cores_clx_read"]: bad.append("the switch+check library is linked by %s" % sc)
for t in ("test_cores_fa", "test_cores_sinks", "refexport_core_cores"):
    if links.get(t) != "aminds_machine_cores": bad.append("%s links %s, not aminds_machine_cores" % (t, links.get(t)))
sw = sorted(t for t, l in links.items() if l == "aminds_machine_cores_switch")
if sw != ["test_cores_hold", "test_cores_switch"]: bad.append("the switch library is linked by %s" % sw)
d32 = sorted(t for t, l in links.items() if l == "aminds_machine_cores_d32")   # ADR-0081 Amendment A1 (R0542), Amends A1-25: the new depth-32 test only
if d32 != ["test_den_worker_asm_w32"]: bad.append("the depth-32 library is linked by %s" % d32)
wrapped = set(m.group(1) for m in re.finditer(r"r05(?:41|55)_rx_test\(\s*(\w+)", cmc)) | set(m.group(1) for m in re.finditer(r"target_link_options\(\s*(\w+)\s+PRIVATE\s+\$\{R0541_WRAP\}", cmc))
wrapped.discard("${name}")
okw = all(t.startswith("test_cores_") or t == "refexport_cores" for t in wrapped)
if not okw or "refexport_cores" not in wrapped: bad.append("the replay wraps are on %s" % sorted(wrapped))
if len(re.findall(r"--wrap=am_denise_replay", cmc)) != 1: bad.append("the replay wrap is spelt more than once (R0541_WRAP only)")
for d in ("src/machine", "include/aminds"):
    for f in os.listdir(os.path.join(ROOT, d)):
        if re.search(r"__wrap_|__real_", read(os.path.join(d, f))): bad.append("%s/%s names __wrap_/__real_" % (d, f))
rule("CS10", not bad, "the seven cores libraries' PUBLIC -D sets (the seventh, aminds_machine_cores_switch_check, linked by R0555's T-CLX alone) (the sixth, aminds_machine_cores_d32, linked by test_den_worker_asm_w32 alone: ADR-0081 A1-25); the check libraries linked by T-LIVE (and its outline variant), T-STALL and T-QUEUE (d) only; T-FA, T-SINKS and refexport_cores on aminds_machine_cores; the switch library by T-SWITCH alone; the replay wraps on %d cores tests and refexport_cores only; no __wrap_/__real_ in src/machine or include/aminds" % (len(wrapped) - 1) if not bad else "; ".join(bad))
nf = sum(1 for _, ok in res if not ok)
print("%d rule(s) checked, %d failed" % (len(res), nf))
sys.exit(1 if nf else 0)
PY
}
echo "=== R0541 check_cores_structure.sh: CS1-CS10 (${ROOT}) ==="
if [ "${SELF}" -eq 0 ]; then run_rules "${ROOT}"; exit $?; fi
# --selftest: one planted defect per rule, in a scratch copy; that rule must fail and the others hold
X="$(mktemp -d "${TMPDIR:-/tmp}/r0541_cs.XXXXXX")"; trap 'rm -rf "${X}"' EXIT
FAILS=0
plant() {   # plant <rule> <file> <python-replacement: old> <new>
    local r="$1" f="$2" old="$3" new="$4" out
    rm -rf "${X}/t"; mkdir -p "${X}/t"
    ( cd "${ROOT}" && tar -c src/machine include/aminds CMakeLists.txt releases/R0541_Denise_Core1/tests/host ) | tar -x -C "${X}/t"
    python3 -I -B -c 'import sys; p,o,n=sys.argv[1:4]; t=open(p).read(); assert o in t, ("anchor", o); open(p,"w").write(t.replace(o,n,1))' "${X}/t/${f}" "${old}" "${new}" || { echo "  [FAIL] selftest ${r}: the anchor is missing"; FAILS=$((FAILS+1)); return; }
    out="$(run_rules "${X}/t" 1 2>&1)"
    if printf '%s\n' "${out}" | grep -q "\[FAIL\] ${r}:" && [ "$(printf '%s\n' "${out}" | grep -c '\[FAIL\]')" -eq 1 ]; then echo "  [PASS] selftest: a planted ${r} defect fails ${r} alone"
    else echo "  [FAIL] selftest: the planted ${r} defect: $(printf '%s\n' "${out}" | grep '\[FAIL\]' | head -2 | tr '\n' ' ')"; FAILS=$((FAILS+1)); fi
}
plant CS1 include/aminds/am_bus.h "    uint8_t  den_cores;" "    _Atomic uint8_t  den_cores;"
# [R0555: the CS2 and CS6 plants' anchor was the wrap wait (removed, ADR-0085 D3); the planted defects are the same, at the step's end]
plant CS2 src/machine/am_bus.c "    if (bus->stall.name != 0u) return AM_ERROR_WORKER_STALLED;
    /* R0555 (ADR-0085 D3.1" "    if (bus->stall.name != 0u) return AM_ERROR_WORKER_STALLED;
    atomic_store_explicit(&bus->cores->P.pub, bus->den_serial, memory_order_release);
    /* R0555 (ADR-0085 D3.1"
plant CS3 src/machine/am_cores.c '#include "aminds/am_denise.h"' '#include "aminds/am_denise.h"
#include "aminds/am_bus.h"'
plant CS4 src/machine/am_denise.c "    atomic_store_explicit(&den->replayed_serial, rec->serial, memory_order_release);
    return AM_OK;" "    atomic_store_explicit(&den->replayed_serial, rec->serial, memory_order_seq_cst);
    return AM_OK;"
plant CS5 src/machine/am_timing.c '#include "aminds/am_timing.h"' '#include "aminds/am_timing.h"
#define R0541_CS5_PLANT sched_yield'
plant CS6 src/machine/am_bus.c "    if (bus->stall.name != 0u) return AM_ERROR_WORKER_STALLED;
    /* R0555 (ADR-0085 D3.1" "    if (bus->stall.name != 0u) return AM_ERROR_WORKER_STALLED;
    (void)cores_spin(bus, AM_CORES_W_FQ, 0u);
    /* R0555 (ADR-0085 D3.1"
plant CS8 include/aminds/am_denise.h "_Static_assert(sizeof(am_den_row_t) == 3680u," "_Static_assert(sizeof(am_den_row_t) >= 3680u,"
plant CS9 src/machine/am_machine.c " *   am_bus_t.wait_active - instrument" " *   am_bus_t.wait_activ - instrument"
plant CS10 CMakeLists.txt "target_compile_definitions(aminds_machine_cores PUBLIC AM_CORES)" "target_compile_definitions(aminds_machine_cores PRIVATE AM_CORES)"
# [Amended by ADR-0081 Amendment A1 (R0542), RATIFIED by Francesco 2026-10-12, Amends A1-25: a second CS10 plant - the depth-32 library linked
# by a second executable (the helper) - so the sixth library's clause is shown to bite; the count below is 10.]
plant CS10 CMakeLists.txt "target_link_libraries(test_den_worker_asm_w32_at256 PRIVATE aminds_machine_cores Threads::Threads)" "target_link_libraries(test_den_worker_asm_w32_at256 PRIVATE aminds_machine_cores_d32 Threads::Threads)"
echo "selftest: $((10 - FAILS)) of 10 planted defects caught by their rule alone (CS7 is the OFF identity script, which carries its own controls)"
[ "${FAILS}" -eq 0 ]
