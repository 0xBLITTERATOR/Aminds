#!/usr/bin/env bash
#
# mutate_r0562a.sh - R0562 proposal A (ADR-0066 Amendment A2 [the draft's letter], RATIFIED by Francesco 2026-11-15, "R0562 A: ratifico"; adr_0066_a2_digest_draft.md
# revision 3, "Proofs owed - Mutants") - THE MUTANTS OF THE SKIP. Each is a recorded edit (file, anchor -> replacement) of a SCRATCH COPY of the tree (the working tree is never
# edited; tracked and untracked-not-ignored files, golden/ and logs/ left out), configured once (Release), rebuilt incrementally, and read by every instrument:
#   SKIP   test_digest_skip skip            T-SKIP: what the pool records hold with no line, with a line, across an attach, a detach and a reset
#   CHAIN  test_digest_skip chain --golden  T-CHAIN: the line-attached run B's barrier-hash chain against the golden recorded by the unchanged machine
#   DIFFB  test_digest_skip diff -1 12      T-DIFF on the synthetic run B: no line against a line attached (F lines, rows, samples, end state)
#   CORES  test_cores_digest_skip           the cores schedule, no line, on the check library (D4.3, the worker's slot assert)
#   RSTR   tests/check_component_observation.sh     R12's writer list and R15 (f)'s reader set of the two digests
#   DSTR   check_r0562_digest_structure.sh          the skip's shape and the one-owner rule for `closed`
# A mutant is KILLED when at least one instrument does not pass; the instruments that do not pass are printed. The control (a comment) must pass every instrument first.
# A mutant killed by structure alone and by no behavioural instrument is reported as such (behaviourally EQUIVALENT: nothing the machine computes changes).
# Usage: bash mutate_r0562a.sh [scratch-dir] [mutant-id ...]      prints "n/n killed"; exit 0 iff every mutant is killed
set -u
HERE="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
ROOT="$(cd "$HERE/../../../.." && pwd)"
S="${1:-${TMPDIR:-/tmp}/r0562a_mutate}"; shift || true
ONLY="$*"
mkdir -p "$S"
if [ "${R0562_MUT_REUSE:-0}" != 1 ]; then trap 'rm -rf "$S"' EXIT; fi
if [ ! -f "$S/tree/CMakeLists.txt" ] || [ "${R0562_MUT_REUSE:-0}" != 1 ]; then
    rm -rf "$S/tree" "$S/build"; mkdir -p "$S/tree"
    ( cd "$ROOT" && git ls-files -z --cached --others --exclude-standard | grep -zv -e '^golden/' -e '^logs/' | tar --null -T - -c ) | tar -x -C "$S/tree"
fi
if [ ! -f "$S/build/CMakeCache.txt" ]; then
    cmake -S "$S/tree" -B "$S/build" -DCMAKE_BUILD_TYPE=Release > "$S/configure.log" 2>&1 || { echo "[FAIL] configure the scratch tree"; tail -5 "$S/configure.log"; exit 2; }
fi
python3 -u -I -B - "$S" "$ONLY" <<'PY'
import os, subprocess, sys, time
S, ONLY = sys.argv[1], sys.argv[2].split()
T, B = os.path.join(S, "tree"), os.path.join(S, "build")
H = os.path.join(T, "releases/R0562_Core0_HAL/tests/host")
GOLD = os.path.join(H, "r0562_barrier_chain.golden")
M = "src/machine/"
def sh(cmd, limit, cwd=None):
    t = time.time()
    try:
        r = subprocess.run(cmd, cwd=cwd, capture_output=True, text=True, timeout=limit)
        return ("pass" if r.returncode == 0 else "fail"), time.time() - t, (r.stdout + r.stderr)
    except subprocess.TimeoutExpired as e:
        return "hang", time.time() - t, ""
def build():
    """one target at a time: an edit that exists only under AM_CORES (mutant 3's den_cores) cannot build the serial test and must not be 'killed' by that. Returns {target: ok}, last error text."""
    ok, err = {}, ""
    for t in ("test_digest_skip", "test_cores_digest_skip"):
        r = subprocess.run(["cmake", "--build", B, "-j2", "--target", t], capture_output=True, text=True)
        ok[t] = r.returncode == 0
        if not ok[t]: err += "%s: %s\n" % (t, (r.stdout + r.stderr)[-600:])
    return ok, err
INSTR = [   # (name, needs-target, run)
 ("SKIP", "test_digest_skip", lambda: sh([os.path.join(B, "test_digest_skip"), "skip"], 600)),
 ("CHAIN", "test_digest_skip", lambda: sh([os.path.join(B, "test_digest_skip"), "chain", "--golden", GOLD], 600)),
 ("DIFFB", "test_digest_skip", lambda: sh([os.path.join(B, "test_digest_skip"), "diff", "-1", "12"], 600)),
 ("CORES", "test_cores_digest_skip", lambda: sh([os.path.join(B, "test_cores_digest_skip")], 600)),
 ("RSTR", None, lambda: sh(["bash", os.path.join(T, "tests/check_component_observation.sh")], 600)),
 ("DSTR", None, lambda: sh(["bash", os.path.join(H, "check_r0562_digest_structure.sh"), T], 120)),
]
BEHAV = ("SKIP", "CHAIN", "DIFFB", "CORES")
RET = "    if (bus->den_retain) {\n        am_den_record_close(rec);\n        am_pa_record_close(rec);\n    } else {\n        am_den_record_seal(rec);\n    }\n"
CALL = "    bus_den_hand_over(bus, rec);   /* the host's schedule"
# (id, description, [(file, anchor, replacement)])
MUT = [
 ("0", "control: a comment on the skip (must pass every instrument)", [(M+"am_bus.c", "    } else {\n        am_den_record_seal(rec);\n", "    } else {   /* control mutant */\n        am_den_record_seal(rec);\n")]),
 ("1", "the skip applied while den_retain = 1 (the digests never computed: the condition made false)", [(M+"am_bus.c", "    if (bus->den_retain) {\n        am_den_record_close(rec);", "    if (bus->den_retain & 0u) {\n        am_den_record_close(rec);")]),
 ("2", "closed NOT set on the skip path (the seal does nothing)", [(M+"am_denise.c", "void am_den_record_seal(am_den_record_t *rec)\n{\n    rec->closed = 1u;\n", "void am_den_record_seal(am_den_record_t *rec)\n{\n    (void)rec;\n")]),
 ("3", "ADR-0080 mutant 14 on the changed code: pub stored before bus_rec_close (the restated patch), on a no-line cores run",
  [(M+"am_bus.c", "    am_den_record_t *rec = &bus->den_recs[bus->den_open];\n    bus_rec_close(bus, rec);\n#ifdef AM_CORES\n    /* R0541 (ADR-0080 D7.1)",
    "    am_den_record_t *rec = &bus->den_recs[bus->den_open];\n    if (bus->den_cores) atomic_store_explicit(&bus->cores->P.pub, rec->serial, memory_order_release);\n    bus_rec_close(bus, rec);\n#ifdef AM_CORES\n    /* R0541 (ADR-0080 D7.1)")]),
 ("4", "a digest read added in the no-line path (the R15 (f) extension)", [(M+"am_bus.c", "    } else {\n        am_den_record_seal(rec);\n    }\n", "    } else {\n        am_den_record_seal(rec);\n        if (rec->digest != 0u) { rec->closed = rec->closed; }\n    }\n")]),
 ("5", "the condition inverted (digests computed with no line, skipped with one)", [(M+"am_bus.c", "    if (bus->den_retain) {\n        am_den_record_close(rec);", "    if (!bus->den_retain) {\n        am_den_record_close(rec);")]),
 ("6", "Paula's digest dropped from the attached path", [(M+"am_bus.c", "        am_den_record_close(rec);\n        am_pa_record_close(rec);\n    } else {", "        am_den_record_close(rec);\n    } else {")]),
 ("7", "Denise's digest dropped from the attached path", [(M+"am_bus.c", "        am_den_record_close(rec);\n        am_pa_record_close(rec);\n    } else {", "        am_pa_record_close(rec);\n    } else {")]),
 ("8", "the machine reset's close skips the digests whatever the line", [(M+"am_bus.c", "    rec->reset_only = 1u;\n    bus_rec_close(bus, rec);", "    rec->reset_only = 1u;\n    am_den_record_seal(rec);")]),
 ("9", "a second writer of closed in am_bus.c (the seal's body inlined)", [(M+"am_bus.c", "    } else {\n        am_den_record_seal(rec);\n", "    } else {\n        rec->closed = 1u;\n")]),
 ("10", "the digests zeroed explicitly on the skip path (behaviourally equivalent: open already zeroed them)", [(M+"am_bus.c", "    } else {\n        am_den_record_seal(rec);\n", "    } else {\n        rec->digest = 0u;\n        am_den_record_seal(rec);\n")]),
 ("11", "the seal sets closed twice and clears nothing else - a record's serial perturbed by the seal", [(M+"am_denise.c", "void am_den_record_seal(am_den_record_t *rec)\n{\n    rec->closed = 1u;\n", "void am_den_record_seal(am_den_record_t *rec)\n{\n    rec->closed = 1u;\n    rec->first_hpos = (uint8_t)(rec->first_hpos + 1u);\n")]),
]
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
print("=== R0562 A mutate_r0562a.sh: the mutants of the skip (scratch %s) ===" % S)
killed, total, surv, rows = 0, 0, [], []
for mid, desc, edits in MUT:
    if ONLY and mid not in ONLY and mid != "0": continue
    saved, err = apply(edits)
    if err:
        restore(saved); print("  [FAIL] mutant %s: %s" % (mid, err)); surv.append(mid); total += 1; continue
    okb, out = build()
    res = []
    for name, need, fn in INSTR:
        if need is not None and not okb[need]:
            print("      (%s not run: %s did not build)" % (name, need)); continue
        st, dt, log = fn()
        res.append((name, st))
        if st != "pass" and name == "CORES":
            for ln in log.splitlines():
                if "D4" in ln or "check" in ln.lower() and "fail" in ln.lower(): print("      CORES: %s" % ln.strip()[:200]); break
    if not all(okb.values()): print("      build errors: %s" % out.strip()[-700:].replace("\n", " | "))
    restore(saved)
    failing = [n for n, st in res if st != "pass"]
    if mid == "0":
        print("  [%s] control (mutant 0): every instrument passes: %s" % ("PASS" if not failing else "FAIL", ", ".join("%s %s" % r for r in res)))
        if failing: print("CONTROL FAILED: the instruments do not pass on the unmutated scratch tree; no mutant is judged"); sys.exit(2)
        continue
    total += 1
    k = bool(failing)
    behav = [n for n in failing if n in BEHAV]
    if k: killed += 1
    else: surv.append(mid)
    print("  [%s] mutant %-3s %-100s failing: %s%s" % ("KILLED" if k else "SURVIVED", mid, desc[:100], ",".join(failing) or "-", "" if behav or not k else "  (structure only: behaviourally equivalent)"))
build()
print("%d/%d killed%s" % (killed, total, "" if not surv else "; SURVIVED: " + " ".join(surv)))
sys.exit(0 if killed == total else 1)
PY
