#!/usr/bin/env bash
#
# mutate_r0555.sh - R0555 (specs/denise_behind_by_the_queue.md section 3; ADR-0085 D11, RATIFIED by Francesco 2026-11-09, "R0555: Q1 a,
# Q2 a, Q3 a, Q4 a, Q5 a, Q6 a") - THE MUTANTS M1-M21 OF D11 (M21: ADR-0085 Amendment A1.4), each killed by the test it names. R0541's mutate_cores.sh's form (read, not
# copied): each mutant is a recorded edit applied to a SCRATCH COPY of the tree (the working tree is never edited), configured once, the named
# test target rebuilt incrementally and run under a time limit, the files restored. A mutant is KILLED when its test does not pass: it fails,
# its build fails (M11 (a): the _Static_assert), or it aborts (M12, M19: the check build's assertions). The runner first runs every named
# test on the unmutated scratch tree and requires it to PASS (the identity mutant). A survivor is a Gate 3 defect, not a note.
# Tests: T-CLX test_cores_clx_read; T-CLX-V21 clx_v21.sh (the v2.1 comparison); T-MARKS, T-HOLD, T-PFULL; T-STRUCT check_r0555_structure.sh
# (on the mutated scratch tree); T-KBRST the exporter-level /KBRST case (Workbench 1.3, 120 fields, R0522's t7b_script.txt: refexport_new
# against refexport_cores - the F, S and END lines equal and the serial run's E lines a prefix of the cores run's; oracle_r0555.sh (c));
# T-BARPIN R0526's pinned barrier hashes (run_reentry.sh) - M9's kill, which the first run (17/21) showed T-CLX does not reach;
# T-PFULL64 T-PFULL in the 64-row build (pfull64.sh's) - M13's and M21's kill (ADR-0085 Amendment A1.4, RATIFIED 2026-11-10; before A1
# the 64-row build failed unmutated, finding G3-F2).
# Usage: bash mutate_r0555.sh [scratch-dir] [mutant-id ...]      prints "n/n killed"; exit 0 iff every mutant is killed
set -u
HERE="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
ROOT="$(cd "$HERE/../../../.." && pwd)"
S="${1:-${TMPDIR:-/tmp}/r0555_mutate}"; shift || true
ONLY="$*"
mkdir -p "$S"; S="$(cd "$S" && pwd)"
trap 'rm -rf "$S/tree" "$S/build" "$S/build64" "$S/work"' EXIT
rm -rf "$S/tree" "$S/build" "$S/build64" "$S/work"; mkdir -p "$S/tree" "$S/work"
( cd "$ROOT" && git ls-files -z --cached --others --exclude-standard | grep -zv -e '^golden/' -e '^logs/' | tar --null -T - -c ) | tar -x -C "$S/tree"
cmake -S "$S/tree" -B "$S/build" -DCMAKE_BUILD_TYPE=Release > "$S/configure.log" 2>&1 || { echo "[FAIL] configure the scratch tree"; tail -5 "$S/configure.log"; exit 2; }
# [ADR-0085 A1.4, RATIFIED 2026-11-10] the 64-row build of the scratch tree (R0528's test-only -DAM_PRES_ROWS=64u): T-PFULL64, M13's and M21's killer
cmake -S "$S/tree" -B "$S/build64" -DCMAKE_BUILD_TYPE=Release -DCMAKE_C_FLAGS=-DAM_PRES_ROWS=64u > "$S/configure64.log" 2>&1 || { echo "[FAIL] configure the 64-row scratch build"; exit 2; }
export R0555_GIT="$ROOT"   # clx_v21.sh's git archive: the scratch tree is not a repository
python3 -I -B - "$S" "$ONLY" <<'PY'
import os, subprocess, sys, time
S, ONLY = sys.argv[1], sys.argv[2].split()
T, B, W, B64 = os.path.join(S, "tree"), os.path.join(S, "build"), os.path.join(S, "work"), os.path.join(S, "build64")
H = os.path.join(T, "releases/R0555_Spooky_Real_Time/tests/host")
ROM = "/home/francesco/Amiga_ROM/Kickstart_v1.3_Rev_34.005_A500.rom"
WB = "/home/francesco/Amiga_Floppy/Wb13_1.adf"
SCRIPT = os.path.join(T, "releases/R0522_Board_Hash/tests/host/t7b_script.txt")
def sh(cmd, lim):
    try:
        r = subprocess.run(cmd, capture_output=True, text=True, timeout=lim, cwd=T, env=dict(os.environ, TMPDIR=W))
        return ("pass" if r.returncode == 0 else "fail"), r.stdout + r.stderr
    except subprocess.TimeoutExpired:
        return "hang", ""
def kbrst():
    outs = {}
    for x, tag, extra in (("refexport_new", "ser", []), ("refexport_cores", "cor", ["--cores-delay-seed", "3"])):
        m = os.path.join(W, tag + ".manifest")
        st, log = sh([os.path.join(B, x), "--rom", ROM, "--adf", WB, "--fields", "120", "--script", SCRIPT, "--title", "kbrst", "--commit", "scratch", "--out", m] + extra, 600)
        if st != "pass": return st, log
        outs[tag] = open(m).read().splitlines()
    fse = lambda L: [l for l in L if l.startswith(("F ", "S ", "END "))]
    ev = lambda L: [l for l in L if l.startswith("E ")]
    ok = fse(outs["ser"]) == fse(outs["cor"]) and ev(outs["cor"])[:len(ev(outs["ser"]))] == ev(outs["ser"]) and len(ev(outs["ser"])) > 0
    return ("pass" if ok else "fail"), ""
# test -> (targets to build, runner)
TESTS = {
    "T-CLX": (["test_cores_clx_read"], lambda: sh([os.path.join(B, "test_cores_clx_read")], 900)),
    "T-CLX-V21": (["test_clx_dump"], lambda: sh(["bash", os.path.join(H, "clx_v21.sh"), B, os.path.join(W, "v21")], 900)),
    "T-MARKS": (["test_cores_marks"], lambda: sh([os.path.join(B, "test_cores_marks")], 600)),
    "T-HOLD": (["test_cores_hold"], lambda: sh([os.path.join(B, "test_cores_hold")], 120)),   # the identity takes 2-3 s; a hang is a kill
    "T-PFULL": (["test_cores_pfull"], lambda: sh([os.path.join(B, "test_cores_pfull")], 900)),
    "T-STRUCT": ([], lambda: sh(["bash", os.path.join(H, "check_r0555_structure.sh"), T], 300)),
    # the pinned barrier hashes of a programme that reads no CLXDAT (R0526's T-REENTRY, re-pinned at R0555 Gate 3): a merge outside a read
    # changes clx_merged at the barriers (M9)
    "T-BARPIN": (["r0526_reentry"], lambda: sh(["bash", os.path.join(T, "releases/R0526_Denise_Record/tests/host/run_reentry.sh"), os.path.join(B, "r0526_reentry")], 300)),
    "T-KBRST": (["refexport_new", "refexport_cores"], kbrst),
    "T-PFULL64": (["@64:test_cores_pfull"], lambda: sh([os.path.join(B64, "test_cores_pfull")], 900)),
}
M = "src/machine/"
MUT = [
 ("M1", "the hold removed", "T-HOLD",
  [(M+"am_bus.c", "            if (eof && !inl) { log->hold_at = log->entry_epoch; break; }", "            (void)eof;")]),
 ("M2", "entry_epoch not advanced at the reset's entry", "T-HOLD",
  [(M+"am_machine.c", "    am_bus_pres_entry(&machine->bus);   /* R0555 (ADR-0085 D4.5, D4.6 (b))", "    /* M2 */   /* R0555 (ADR-0085 D4.5, D4.6 (b))")]),
 ("M3", "the hold per field end instead of per step-group", "T-HOLD",
  [(M+"am_bus.c", "                    bus->display->on_frame(bus->display->ctx);\n                    eof = 1;\n                }",
    "                    bus->display->on_frame(bus->display->ctx);\n                    eof = 1;\n                    if (!inl) { log->row_r++; log->hold_at = log->entry_epoch; log->draining = 0u; return; }\n                }")]),
 ("M4", "samples-only marks not coalesced", "T-MARKS",
  [(M+"am_bus.c", "    if (log->mk_r != log->mk_w && close == log->mk_last && log->mk_so) {", "    if (0) {")]),
 ("M5", "the push after am_bus_present", "T-HOLD",
  [(M+"am_machine.c", "    am_bus_present_mark(&machine->bus);   /* R0555 (ADR-0085 D4.3): the step's group mark, immediately before the drain */\n#endif\n    am_bus_present(&machine->bus);",
    "#endif\n    am_bus_present(&machine->bus);\n#ifdef AM_CORES\n    am_bus_present_mark(&machine->bus);\n#endif")]),
 ("M6", "the read's sync omitted", "T-CLX",
  [(M+"am_memory.c", "            am_bus_clx_read_sync(memory->bus);", "            (void)0;")]),
 ("M7", "the read's wait omitted on cores", "T-CLX",
  [(M+"am_bus.c", "    bound = bus->den_serial - 2u;\n    am_bus_den_wait(bus, bound);", "    bound = bus->den_serial - 2u;\n    if (!bus->den_cores) am_bus_den_wait(bus, bound);")]),
 ("M8", "the read's bound den_serial - 1 (the take; the wait unchanged)", "T-CLX",
  [(M+"am_bus.c", "        pre = am_denise_take_merge_locked(bus->denise, bound, keys);", "        pre = am_denise_take_merge_locked(bus->denise, bound + 1u, keys);"),
   (M+"am_bus.c", "    } else {\n        pre = am_denise_take_merge(bus->denise, bound, keys);\n    }", "    } else {\n        pre = am_denise_take_merge(bus->denise, bound + 1u, keys);\n    }")]),
 ("M9", "the boundary merge kept as well", "T-BARPIN",
  [(M+"am_machine.c", "        if (machine->bus.step_close_any) {\n            am_bus_deliver_rows(&machine->bus);",
    "        if (machine->bus.step_close_k > 0u) am_bus_clx_read_sync(&machine->bus);\n        if (machine->bus.step_close_any) {\n            am_bus_deliver_rows(&machine->bus);")]),
 ("M10", "the filter's key read stale (0: every bit admitted, the resets' too)", "T-CLX-V21",
  [(M+"am_bus.c", "        if ((pre & (1u << b)) && keys[b] > bus->den_last_reset_key) mask = (uint16_t)(mask | (1u << b));",
    "        if ((pre & (1u << b)) && keys[b] > 0u) mask = (uint16_t)(mask | (1u << b));")]),
 ("M11a", "the mark ring below the bound (1,024)", "T-MARKS",
  [("include/aminds/am_present.h", "#define AM_PRES_MARKS          2048u", "#define AM_PRES_MARKS          1024u")]),
 ("M11b", "the push calling the drain", "T-STRUCT",
  [(M+"am_bus.c", "    log->mk_last = close;\n    log->mk_w++;", "    log->mk_last = close;\n    log->mk_w++;\n    am_bus_present(bus);")]),
 ("M12", "the inline drain calling am_bus_deliver_rows", "T-PFULL",
  [(M+"am_bus.c", "            am_bus_deliver_rows(bus);                                              /* (i') */\n        }",
    "        }\n        am_bus_deliver_rows(bus);")]),
 ("M13", "the inline drain stopping at an unreplayed close without delivering that group's log rows", "T-PFULL64",
  [(M+"am_bus.c", "                else if (inl) row_to = UINT64_MAX;                                 /* D4.7: the oldest remaining group, then every log row */",
    "                else if (inl) break;")]),
 ("M21", "pulled stored at the start of am_bus_deliver_rows again (ADR-0085 A1.2's defect, G3-F2)", "T-PFULL64",
  [(M+"am_bus.c", "    uint64_t pulling = atomic_load_explicit(&bus->denise->replayed_serial, memory_order_acquire);",
    "    uint64_t pulling = atomic_load_explicit(&bus->denise->replayed_serial, memory_order_acquire);\n    if (bus->pres != NULL) bus->pres->pulled = pulling;")]),
 ("M14", "audio attach/detach without drain-sink", "T-HOLD",
  [(M+"am_bus.c", "    if (bus->den_cores) {   /* R0555 (ADR-0085 D4.6 (c), D9.1): drain-sink on the audio sink's change too - every closed record replayed first */\n        am_status_t st = cores_drain(bus, AM_CORES_W_DRAIN_SINK, bus->den_serial - 1u);",
    "    if (bus->den_cores) {\n        am_status_t st = AM_OK;")]),
 ("M15", "ev_field reverted", "T-KBRST",
  [("tools/refexport/refexport.c", "#define RX_EVF(s) ((s)->ev_field)", "#define RX_EVF(s) ((s)->field)")]),
 ("M16", "rx_read_field removed", "T-KBRST",
  [("tools/refexport/refexport.c", "        if (s->field_done) goto rx_read_field;\n#endif", "        if (0) goto rx_read_field;\n#endif")]),
 ("M17", "the ks_boundary publication removed", "T-STRUCT",
  [("src/hal/rpi4/main.c", "    if (g_fc_active) {\n        am_fb_rpi4_fc_publish_closing(&g_fb, &g_flip_shared.pub);\n    }\n#endif\n    (void)am_input_port_boundary",
    "#endif\n    (void)am_input_port_boundary")]),
 ("M18", "the sample comparison not wrap-safe", "T-HOLD",
  [(M+"am_bus.c", "            while ((int32_t)(smp_to - log->smp_r) > 0) {", "            while (log->smp_r < smp_to) {")]),
 ("M19", "no pub store at S -> P", "T-CLX",
  [(M+"am_machine.c", "        atomic_store_explicit(&machine->cores.P.pub, machine->bus.den_serial - 1u, memory_order_release);\n", "")]),
 ("M20", "the cores drain inactive in S fields", "T-HOLD",
  [(M+"am_bus.c", "    if (bus->cores != NULL && bus->cores->started) {\n        /*\n         * R0555 (ADR-0085 D4.2-D4.7",
    "    if (bus->cores != NULL && bus->cores->started && bus->den_cores) {\n        /*\n         * R0555 (ADR-0085 D4.2-D4.7")]),
]
def build(targets):
    for t in targets:
        bd = B64 if t.startswith("@64:") else B
        r = subprocess.run(["cmake", "--build", bd, "-j3", "--target", t.replace("@64:", "")], capture_output=True, text=True)
        if r.returncode != 0: return False, (r.stdout + r.stderr)[-800:]
    return True, ""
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
print("=== R0555 mutate_r0555.sh: the mutants of ADR-0085 D11 (scratch %s) ===" % S)
need = sorted(set(m[2] for m in MUT if not ONLY or m[0] in ONLY))
ok_self = True
for test in need:
    okb, out = build(TESTS[test][0])
    t0 = time.time(); st, log = TESTS[test][1]() if okb else ("build-fail", out)
    print("  [%s] identity: %s %s (%.0f s)" % ("PASS" if st == "pass" else "FAIL", test, st, time.time() - t0))
    if st != "pass": ok_self = False; print(log[-2000:])
if not ok_self:
    print("SELFTEST FAILED: a named test does not pass unmutated; no mutant is judged"); sys.exit(2)
killed, total, surv = 0, 0, []
for mid, desc, test, edits in MUT:
    if ONLY and mid not in ONLY: continue
    total += 1
    saved, err = apply(edits)
    if err:
        restore(saved); print("  [FAIL] mutant %s: %s" % (mid, err)); surv.append(mid); continue
    t0 = time.time()
    okb, out = build(TESTS[test][0])
    st = "build-fail" if not okb else TESTS[test][1]()[0]
    restore(saved)
    k = st in ("fail", "build-fail", "hang")
    if k: killed += 1
    else: surv.append(mid)
    print("  [%s] mutant %-4s %-84s %s by %s (%.0f s)" % ("KILLED" if k else "SURVIVED", mid, desc[:84], st, test, time.time() - t0))
for test in need: build(TESTS[test][0])
print("%d/%d killed%s" % (killed, total, "" if not surv else "; SURVIVED: " + " ".join(surv)))
sys.exit(0 if killed == total else 1)
PY
