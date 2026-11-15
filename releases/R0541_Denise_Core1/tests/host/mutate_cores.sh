#!/usr/bin/env bash
#
# mutate_cores.sh - R0541 (specs/denise_core1_host.md section 4; ADR-0080 D13, RATIFIED by Francesco 2026-10-11, "A-Q2: (a); A-Q1: sì a
# tutti i gruppi.") - THE 25 MUTANTS OF D13, each killed by the test it names. Each mutant is a recorded edit (file, anchor -> replacement;
# the recipe lines below) applied to a SCRATCH COPY of the tree (the working tree is never edited): the scratch tree is extracted once
# (tracked and untracked-not-ignored files, golden/ and logs/ left out), configured once (Release), and for each mutant the edited files
# are written, the named test target rebuilt incrementally and run under a time limit, and the files restored. A mutant is KILLED when the
# test does not pass: it fails, its build fails (the layout's _Static_asserts, mutant 22b), or it hangs to the time limit (the expected mode
# of mutant 21; any other hang is printed as such). A mutant that
# survives is a Gate 3 defect, not a note. The runner's own selftest first applies the identity mutant to each named test and requires it
# to PASS. Mutant 7's two ordering variants are runs of T-WAKE-LAT's variant switch (no source edit); they are reported beside the 25.
# Usage: bash mutate_cores.sh [scratch-dir] [mutant-id ...]      prints "n/n killed"; exit 0 iff every mutant is killed
set -u
HERE="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
ROOT="$(cd "$HERE/../../../.." && pwd)"
S="${1:-${TMPDIR:-/tmp}/r0541_mutate}"; shift || true
ONLY="$*"
mkdir -p "$S"
# R0541 Gate 3: the copy is FRESH on every run (a scratch tree left by an earlier run would be a copy of older sources, and verify would
# judge the mutants against it); R0541_MUT_REUSE=1 keeps the previous copy and its build, for development runs only. A fresh run deletes
# its scratch directory on exit.
if [ "${R0541_MUT_REUSE:-0}" != 1 ]; then trap 'rm -rf "$S"' EXIT; fi
if [ ! -f "$S/tree/CMakeLists.txt" ] || [ "${R0541_MUT_REUSE:-0}" != 1 ]; then
    rm -rf "$S/tree" "$S/build"; mkdir -p "$S/tree"
    ( cd "$ROOT" && git ls-files -z --cached --others --exclude-standard | grep -zv -e '^golden/' -e '^logs/' | tar --null -T - -c ) | tar -x -C "$S/tree"
fi
if [ ! -f "$S/build/CMakeCache.txt" ]; then
    cmake -S "$S/tree" -B "$S/build" -DCMAKE_BUILD_TYPE=Release > "$S/configure.log" 2>&1 || { echo "[FAIL] configure the scratch tree"; tail -5 "$S/configure.log"; exit 2; }
fi
python3 -I -B - "$S" "$ONLY" <<'PY'
import os, subprocess, sys, time
S, ONLY = sys.argv[1], sys.argv[2].split()
T, B = os.path.join(S, "tree"), os.path.join(S, "build")
TSAN_ENV = dict(os.environ, TSAN_OPTIONS="halt_on_error=1:exitcode=66:suppressions=" + os.path.join(T, "releases/R0541_Denise_Core1/tests/host/tsan.supp"))
# the tests: target, argv, time limit (s)
TESTS = {
    "T-FA": ("test_cores_fa", [], 300), "T-LAYOUT": ("test_cores_layout", [], 120), "T-QUEUE": ("test_cores_queue", [], 300),
    "T-QUEUE-check": ("test_cores_queue_check", [], 300), "T-MARK": ("test_cores_mark", [], 600), "T-MERGE": ("test_cores_merge", [], 300),
    "T-SINKS": ("test_cores_sinks", ["quick"], 600), "T-RESET": ("test_cores_reset", [], 600), "T-LIVE": ("test_cores_live", ["quick"], 600),
    "T-LIVE-TSAN": ("test_cores_live_tsan", ["quick"], 900), "T-STALL": ("test_cores_stall", [], 180), "T-SWITCH": ("test_cores_switch", ["quick"], 900),
    "T-TEARDOWN": ("test_cores_teardown", [], 300), "T-WAKE-LAT": ("test_cores_wake_lat", [], 120),
    # [R0555 / ADR-0085 D2, D11 (RATIFIED by Francesco 2026-11-09, "R0555: Q1 a, ..."): the merge and its lock moved to the CLXDAT read, which
    # only a guest that reads CLXDAT reaches; R0555's T-CLX (the switch + check library: P1 and P2 at every wait) is the killer of 5 and 6]
    "T-CLX": ("test_cores_clx_read", [], 900),
}
M = "src/machine/"
# mutant id, description, killer, [(file, anchor, replacement), ...], expect ("fail" | "hang")
# [R0555 / ADR-0085 D11 (RATIFIED by Francesco 2026-11-09): 9 and 23 retired, 17-18 re-targeted to the read's wait, 5 and 6 re-targeted to
# the read's merge (T-CLX), 11's anchor moved; 23 mutants remain. R0555's own mutants M1-M20 are mutate_r0555.sh's.]
MUT = [
 ("1", "Paula only at the boundary: no Paula through at the cores hand-over (the self-deadlock of ADR-0079 D2.6 (c))", "T-LIVE",
  [(M+"am_bus.c", "        bus_pa_through(bus, rec->serial, 0);\n#ifdef AM_CORES_CHECK\n        /* R0541 (ADR-0080 D4.3, D13 mutant 14", "#ifdef AM_CORES_CHECK\n        /* R0541 (ADR-0080 D4.3, D13 mutant 14")], "fail"),
 ("2", "Paula's end-of-step processing dropped on the cores schedule (gate 2)", "T-SINKS",
  [(M+"am_machine.c", "    if (!machine->bus.den_defer && !machine_paula_idle(machine)) {", "    if (!machine->bus.den_defer && !machine->bus.den_cores && !machine_paula_idle(machine)) {")], "fail"),
 ("3", "the full-queue wait after the chipset tick", "T-QUEUE",
  [(M+"am_bus.c", "        if (cores_spin(bus, AM_CORES_W_FQ, bus->den_serial + 1u - (uint64_t)bus->den_n) != AM_OK) {", "        if (0) {"),
   (M+"am_bus.c", "    status = am_chipset_tick(bus->chipset, bus->timing, storage);\n    AM_ENGINE_PROF_END(CHIP)",
    "    status = am_chipset_tick(bus->chipset, bus->timing, storage);\n    AM_ENGINE_PROF_END(CHIP)\n    if (bus->den_cores && bus->timing->hpos == 0u && bus->den_serial > (uint64_t)bus->den_n) (void)cores_spin(bus, AM_CORES_W_FQ, bus->den_serial - (uint64_t)bus->den_n);")], "fail"),
 ("4", "the hpos-0 delivery removed inside a step (cores)", "T-QUEUE",
  [(M+"am_bus.c", "and on_frame at the beam's wrap. */\n        am_bus_deliver_rows(bus);", "and on_frame at the beam's wrap. */\n        if (!bus->den_cores) am_bus_deliver_rows(bus);")], "fail"),
 # [R0555 / ADR-0085 D2.2: mutants 5 and 6 re-targeted to the read's merge, am_bus_clx_read_sync (the anchors were machine_merge's and
 # the wrap wait's, both removed); the killer is T-CLX. Was: the anchors in am_machine.c, killed by T-LIVE.]
 ("5", "a wait inside the lock's critical section (the lock taken before the read's merge wait)", "T-CLX",
  [(M+"am_bus.c", "    am_bus_den_wait(bus, bound);\n#ifdef AM_CORES\n    if (bus->den_cores) {",
    "    if (bus->den_cores) (void)am_bus_cores_lock0(bus);\n    am_bus_den_wait(bus, bound);\n#ifdef AM_CORES\n    if (bus->den_cores) {"),
   (M+"am_bus.c", "        if (bus->stall.name != 0u || am_bus_cores_lock0(bus) != AM_OK) {", "        if (bus->stall.name != 0u) {")], "fail"),
 ("6", "core 0 holding the lock across a wait (dropped at the step's end)", "T-CLX",
  [(M+"am_bus.c", "        pre = am_denise_take_merge_locked(bus->denise, bound, keys);\n        am_lock_drop(&bus->denise->lock);",
    "        pre = am_denise_take_merge_locked(bus->denise, bound, keys);"),
   (M+"am_machine.c", "            status = am_bus_cores_step_end(&machine->bus);", "            status = am_bus_cores_step_end(&machine->bus);\n            if (atomic_load_explicit(&machine->denise.lock, memory_order_relaxed) == 1u) am_lock_drop(&machine->denise.lock);")], "fail"),
 ("7", "the worker's monitored address different from the stored one", "T-LIVE",
  [("tools/refexport/rx_cores.c", "{ rx_wait_pub(&c->P.pub, r); continue; }", "{ rx_wait_pub((const _Atomic uint64_t *)&c->pool_n, r); continue; }")], "fail"),
 ("8", "a per-step (per-wait) deadline: the progress does not restart it", "T-STALL",
  [(M+"am_bus.c", "                if (cur != last) { last = cur; tl = t; }", "                if (cur != last) { last = cur; }")], "fail"),
 # [R0555 / ADR-0085 D11: mutant 9 (the wrap wait removed) is RETIRED - the wait is removed by the ratified design (D3)]
 ("10", "the reset's drain omitted", "T-RESET",
  [(M+"am_bus.c", "        (void)cores_drain(bus, AM_CORES_W_DRAIN_RESET, rec->serial);", "        (void)rec;")], "fail"),
 ("11", "the display sink's change without its drain", "T-RESET",
  [(M+"am_bus.c", "        am_status_t st = cores_drain(bus, AM_CORES_W_DRAIN_SINK, bus->den_serial - 1u);\n        if (st != AM_OK) {\n            return st;\n        }\n    }\n    /* R0555 (ADR-0085 D4.6 (c)): every group, ignoring the hold, to the outgoing sink",
    "        am_status_t st = AM_OK;\n        if (st != AM_OK) {\n            return st;\n        }\n    }\n    /* R0555 (ADR-0085 D4.6 (c)): every group, ignoring the hold, to the outgoing sink")], "fail"),   # [R0555: the anchor's tail moved with D4.6 (c)]
 # R0542 (ADR-0081 D1.2 and D16, RATIFIED by Francesco 2026-10-12, "R0542: A-Q1 sì a tutti i gruppi; A-Q2 a; A-Q3 c."): mutant 12's anchors
 # amended where they live for the new loop shape - the worker's one record is am_cores_worker_step and am_cores_worker_run is its loop, so
 # the private cursor is a static read in am_cores_worker_step and incremented before its `return 1u` (the mutant itself is unchanged: a
 # cursor kept across calls instead of replayed_serial loaded at every call). Was: three anchors in am_cores_worker_run's for-loop.
 ("12", "the worker keeps a private cursor instead of reading replayed_serial", "T-SWITCH",
  [(M+"am_cores.c", "    uint64_t r = atomic_load_explicit(&den->replayed_serial, memory_order_acquire);\n    uint64_t p =",
    "    static uint64_t cursor;\n    uint64_t r = (cursor != 0u) ? cursor : (cursor = atomic_load_explicit(&den->replayed_serial, memory_order_acquire));\n    uint64_t p ="),
   (M+"am_cores.c", "    }\n    return 1u;\n}", "    }\n    cursor++;\n    return 1u;\n}")], "fail"),
 ("13", "replayed_serial stored before the row (ring_w) is visible", "T-LIVE",
  [(M+"am_denise.c", "    if (atomic_load_explicit(&den->ring_w, memory_order_relaxed) - atomic_load_explicit(&den->ring_r, memory_order_acquire) >= AM_DEN_RING) {",
    "    atomic_store_explicit(&den->replayed_serial, rec->serial, memory_order_release);\n    if (atomic_load_explicit(&den->ring_w, memory_order_relaxed) - atomic_load_explicit(&den->ring_r, memory_order_acquire) >= AM_DEN_RING) {")], "fail"),
 # [Amended by ADR-0066 Amendment A2 (R0562 proposal A, Decision 5 and the draft's list of tests that break), RATIFIED by Francesco 2026-11-16 ("R0562 A: ratifico"): bus_rec_close now takes the bus
 # (it computes the digests only while a line is attached, else seals the record), so both patch strings read `bus_rec_close(bus, rec);` where they read `bus_rec_close(rec);`. The mutant itself is
 # unchanged: pub stored before the close. On the changed code it is killed on a no-line cores run by the D4.3 check (am_bus.c), which fires on every record - shown by R0562's own
 # releases/R0562_Core0_HAL/tests/host/mutate_r0562a.sh (mutant 3) with test_digest_skip_cores.]
 ("14", "pub stored before the digests (killed on every run by the check build's hand-over assert, am_bus.c)", "T-LIVE",
  [(M+"am_bus.c", "    am_den_record_t *rec = &bus->den_recs[bus->den_open];\n    bus_rec_close(bus, rec);\n#ifdef AM_CORES\n    /* R0541 (ADR-0080 D7.1)",
    "    am_den_record_t *rec = &bus->den_recs[bus->den_open];\n    if (bus->den_cores) atomic_store_explicit(&bus->cores->P.pub, rec->serial, memory_order_release);\n    bus_rec_close(bus, rec);\n#ifdef AM_CORES\n    /* R0541 (ADR-0080 D7.1)")], "fail"),
 ("15", "the ring one slot short of N (255, the asserts that forbid it removed)", "T-QUEUE",
  [("include/aminds/am_denise.h", "#define AM_DEN_RING      512u", "#define AM_DEN_RING      255u"),
   ("include/aminds/am_denise.h", "_Static_assert((AM_DEN_RING & (AM_DEN_RING - 1u)) == 0u,", "_Static_assert(1,"),
   ("include/aminds/am_denise.h", "_Static_assert(AM_DEN_RING >= AM_DEN_POOL + 1u,", "_Static_assert(1,")], "fail"),
 ("16", "the log's marker read from the timing again", "T-FA",
  [(M+"am_bus.c", "        int mk = am_denise_ring_mark(bus->denise);",
    "        int mk = (bus->timing->vpos == 0u && bus->timing->hpos == 0u) ? (1 | (bus->timing->lace ? 2 : 0) | (bus->timing->lof ? 4 : 0)) : 0;")], "fail"),
 # [R0555 / ADR-0085 D11: 17 and 18 re-targeted - the merge's wait is the CLXDAT read's, to den_serial - 2 (R0555's M8 and M7 at the wait)]
 ("17", "the read's merge waits for den_serial - 1 (was: the boundary merge for S+k-1)", "T-MERGE",
  [(M+"am_bus.c", "        (void)cores_spin(bus, AM_CORES_W_MERGE, upto);", "        (void)cores_spin(bus, AM_CORES_W_MERGE, upto + 1u);")], "fail"),
 ("18", "the read's merge does not wait (was: the boundary merge)", "T-MERGE",
  [(M+"am_bus.c", "        (void)cores_spin(bus, AM_CORES_W_MERGE, upto);", "        (void)upto;")], "fail"),
 ("19", "the reset's Paula sync omitted on the cores schedule", "T-RESET",
  [(M+"am_machine.c", "     * schedules; then the two capacity flags (the reset appends, the ring).\n     */\n    am_bus_paula_sync(&machine->bus);",
    "     * schedules; then the two capacity flags (the reset appends, the ring).\n     */\n    if (!machine->bus.den_cores) am_bus_paula_sync(&machine->bus);")], "fail"),
 ("20", "the lock released before the fold's last store (the check build's assertion: the fold under the lock)", "T-LIVE",
  [(M+"am_denise.c", "    am_lock_take(&den->lock, den_lock_me(den));\n    den_fold(den, rec->serial);\n    am_lock_drop(&den->lock);",
    "    am_lock_take(&den->lock, den_lock_me(den));\n    am_lock_drop(&den->lock);\n    den_fold(den, rec->serial);")], "fail"),
 ("21", "the deadline removed (a stopped worker hangs)", "T-STALL",
  [(M+"am_bus.c", "                else if (d != 0u && t - tl >= d) {", "                else if (d != 0u && t - tl >= d && t == 0u) {")], "hang"),
 ("22a", "a cell moved onto a neighbour's line: ring_r (core 0's) into cell D (core 1's), the asserts that pin it removed", "T-LAYOUT",
  [("include/aminds/am_denise.h", "        _Atomic uint8_t  ring_overflow;                   /* sticky", "        _Atomic uint8_t  ring_overflow;\n        _Atomic uint32_t ring_r;   /* sticky"),
   ("include/aminds/am_denise.h", "    struct {\n        _Alignas(128) _Atomic uint32_t ring_r;\n    };", "    struct {\n        _Alignas(128) uint32_t cell_r_pad;\n    };"),
   ("include/aminds/am_denise.h", "_Static_assert(offsetof(am_denise_t, replayed_serial) % 128u == 0u && offsetof(am_denise_t, ring_r) - offsetof(am_denise_t, replayed_serial) == 128u,", "_Static_assert(1,"),
   ("include/aminds/am_denise.h", "_Static_assert(offsetof(am_denise_t, lock) - offsetof(am_denise_t, ring_r) == 128u,", "_Static_assert(1,")], "fail"),
 ("22b", "the alignment of cell D lowered to 16 (the asserts kept)", "T-LAYOUT",
  [("include/aminds/am_denise.h", "        _Alignas(128) _Atomic uint64_t replayed_serial;", "        _Alignas(16) _Atomic uint64_t replayed_serial;")], "fail"),
 # [R0555 / ADR-0085 D11: mutant 23 (the wrap wait's target) is RETIRED with the wait (D3)]
 ("24", "the window refusal omitted once cores are attached", "T-RESET",
  [(M+"am_bus.c", "    if (log->draining || log->row_w != log->row_r || bus->cores != NULL) return AM_ERROR_INVALID_ARGUMENT;",
    "    if (log->draining || log->row_w != log->row_r) return AM_ERROR_INVALID_ARGUMENT;")], "fail"),
 ("25a", "am_machine_cores_stop without its quiesce", "T-TEARDOWN",
  [(M+"am_machine.c", "    st = am_bus_cores_quiesce(&machine->bus);   /* the `quiesce` wait: replayed_serial >= pub; not a drain */", "    st = AM_OK;")], "fail"),
 ("25b", "am_machine_shutdown without its refusal on a started machine", "T-TEARDOWN",
  [(M+"am_machine.c", "    if (machine->bus.cores != NULL && machine->bus.cores->started) {\n        return AM_ERROR_INVALID_ARGUMENT;\n    }\n#endif\n\n    /*\n     * R0462 (ADR-0061 D3.2) - THE DRIVE IS FLUSHED FIRST",
    "#endif\n\n    /*\n     * R0462 (ADR-0061 D3.2) - THE DRIVE IS FLUSHED FIRST")], "fail"),
 ("25c", "a step after the stop not refused", "T-TEARDOWN",
  [(M+"am_machine.c", "    if (machine != NULL && machine->bus.cores != NULL && !machine->bus.cores->started) {\n        return AM_ERROR_INVALID_ARGUMENT;\n    }",
    "    if (0) {\n        return AM_ERROR_INVALID_ARGUMENT;\n    }")], "fail"),
]
def build(target):
    r = subprocess.run(["cmake", "--build", B, "-j3", "--target", target], capture_output=True, text=True)
    return r.returncode == 0, (r.stdout + r.stderr)[-600:]
def run(test):
    target, argv, lim = TESTS[test]
    env = TSAN_ENV if "TSAN" in test else os.environ
    t0 = time.time()
    try:
        r = subprocess.run([os.path.join(B, target)] + argv, capture_output=True, text=True, timeout=lim, cwd=T, env=env)
        return ("pass" if r.returncode == 0 else "fail"), time.time() - t0, (r.stdout + r.stderr)
    except subprocess.TimeoutExpired as e:
        return "hang", time.time() - t0, ""
def apply(edits):
    saved = {}
    for f, a, b in edits:
        p = os.path.join(T, f)
        if p not in saved: saved[p] = open(p).read()
        cur = open(p).read()
        if cur.count(a) != 1: return saved, "anchor found %d times in %s: %r" % (cur.count(a), f, a[:70])
        open(p, "w").write(cur.replace(a, b, 1))
    return saved, None
def restore(saved):
    for p, txt in saved.items(): open(p, "w").write(txt)
print("=== R0541 mutate_cores.sh: the mutants of D13 (scratch %s) ===" % S)
need = sorted(set(m[2] for m in MUT if not ONLY or m[0] in ONLY))
print("selftest (the identity mutant): every named test passes on the unmutated scratch tree")
ok_self = True
for test in need:
    okb, out = build(TESTS[test][0])
    st, dt, log = run(test) if okb else ("build-fail", 0, out)
    print("  [%s] identity: %s %s (%.0f s)" % ("PASS" if st == "pass" else "FAIL", test, st, dt))
    if st != "pass": ok_self = False; print(log[-1500:])
if not ok_self:
    print("SELFTEST FAILED: a named test does not pass unmutated; no mutant is judged"); sys.exit(2)
killed, total, surv = 0, 0, []
for mid, desc, test, edits, expect in MUT:
    if ONLY and mid not in ONLY: continue
    total += 1
    saved, err = apply(edits)
    if err:
        restore(saved); print("  [FAIL] mutant %s: %s" % (mid, err)); surv.append(mid); continue
    okb, out = build(TESTS[test][0])
    if not okb: st, dt = "build-fail", 0.0
    else: st, dt, log = run(test)
    restore(saved)
    # killed: the test does not pass - it fails, its build fails (the layout's _Static_asserts), or it hangs to its time limit (the expected
    # mode of mutant 21; for any other mutant a hang is recorded as such: the test did not pass)
    k = st in ("fail", "build-fail", "hang")
    if k: killed += 1
    else: surv.append(mid)
    print("  [%s] mutant %-3s %-88s %s by %s (%.0f s)" % ("KILLED" if k else "SURVIVED", mid, desc[:88], st, test, dt))
# mutant 7's ordering variants (no source edit): T-WAKE-LAT run on the variant must FAIL
vsurv = []
if not ONLY or "7" in ONLY:
    b, _ = build("test_cores_wake_lat")
    for v in ("ldar", "other"):
        r = subprocess.run([os.path.join(B, "test_cores_wake_lat"), v], capture_output=True, text=True, timeout=120) if b else None
        if r is None or r.returncode == 0: vsurv.append(v)   # a surviving ordering variant fails the run as a surviving mutant does
        print("  [%s] mutant 7 ordering variant %-24s T-WAKE-LAT %s" % ("KILLED" if r is not None and r.returncode != 0 else "SURVIVED", v, (r.stdout.strip().splitlines() or [""])[-1] if r else "build failed"))
# leave the scratch tree's build current with the unmutated sources
for test in need: build(TESTS[test][0])
print("%d/%d killed%s" % (killed, total, "" if not surv else "; SURVIVED: " + " ".join(surv)))
if vsurv: print("mutant 7's ordering variants SURVIVED: " + " ".join(vsurv))
sys.exit(0 if killed == total and not vsurv else 1)
PY
