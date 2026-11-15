#!/usr/bin/env bash
#
# check_r0562_digest_structure.sh - R0562 proposal A (ADR-0066 Amendment A2 [the draft's letter], RATIFIED by Francesco 2026-11-16, "R0562 A: ratifico";
# releases/R0562_Core0_HAL/docs/adr_0066_a2_digest_draft.md revision 3, Decisions 1, 4, 5). THE STANDING STRUCTURE RULES OF THE SKIP. Written before the code
# (Gate 3, tests first): on the unchanged machine every rule below fails, which is the test's first reading. The reader set of the two digests is pinned by R15 (f) in
# tests/check_component_observation.sh (extended by this release); this script pins what that one does not - the shape of the skip itself:
#   D1 am_den_record_seal is declared in include/aminds/am_denise.h once, `void am_den_record_seal(am_den_record_t *rec);`
#   D2 it is defined in src/machine/am_denise.c once, its whole body `rec->closed = 1u;`, beside am_den_record_close (the next function after it or before it)
#   D3 bus_rec_close (src/machine/am_bus.c) is `static void bus_rec_close(am_bus_t *bus, am_den_record_t *rec)` and its whole body, whitespace-normalised, is
#      `if (bus->den_retain) { am_den_record_close(rec); am_pa_record_close(rec); } else { am_den_record_seal(rec); }`: the digests are computed only while a line is attached, the
#      record is sealed otherwise, and nothing else is in the function
#   D4 bus_rec_close is called exactly twice, as `bus_rec_close(bus, rec);`, in bus_den_close and am_bus_den_machine_reset_begin, and nowhere else in src/ or tools/
#   D5 am_den_record_close and am_pa_record_close are called in src/ only by bus_rec_close (once each); am_den_record_seal only by bus_rec_close (once)
#   D6 `closed` is written (an assignment through -> or .) in src/ and tools/ only by am_den_record_open (`= 0u`), am_den_record_close (`= 1u`) and am_den_record_seal (`= 1u`),
#      all three in src/machine/am_denise.c: am_bus.c gains no writer of it (the one-owner-file rule, the draft's Decision 1)
#   D7 the three comments the draft names are reworded: no "digests final" in am_bus.c, no "digests included" in am_cores.c, no "nothing is hashed" in am_bus.h
# --selftest: mutants of the rules, each of which must make its rule fail.
# Usage: bash check_r0562_digest_structure.sh [--selftest] [ROOT]      exit 0 iff every rule holds (selftest: iff every mutant is killed)
set -u
HERE="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
ROOT="$(cd "${HERE}/../../../.." && pwd)"
MODE=""; [ "${1:-}" = "--selftest" ] && { MODE="--selftest"; shift; }
[ -n "${1:-}" ] && ROOT="$(cd "$1" && pwd)"
exec python3 -I -B - "${ROOT}" "${MODE}" <<'PY'
import os, re, sys, shutil, tempfile
ROOT, MODE = sys.argv[1], sys.argv[2]
def rd(root, rel):
    try: return open(os.path.join(root, rel), encoding="utf-8").read()
    except OSError: return None
def strip_c(t): return re.sub(r"/\*.*?\*/|//[^\n]*", " ", t, flags=re.S)
def norm(t): return re.sub(r"\s+", " ", t).strip()
def funcs(code):
    """[(name, params, body)] of the top-level function definitions of comment-stripped, preprocessor-line-blanked C text"""
    code = re.sub(r"(?m)^[ \t]*#[^\n]*$", "", code)
    out = []; i = 0; n = len(code)
    pat = re.compile(r"(?m)^([A-Za-z_][\w \t\*]*?)\b(\w+)\s*\(([^;{}]*)\)\s*\{")
    for m in pat.finditer(code):
        if m.start() < i: continue
        j = m.end(); d = 1
        while j < n and d:
            d += (code[j] == "{") - (code[j] == "}"); j += 1
        out.append((m.group(2), norm(m.group(3)), norm(code[m.end():j - 1]), m.group(1).strip())); i = j
    return out
def src_files(root):
    r = []
    for d in ("src", "tools"):
        for dp, dn, fn in os.walk(os.path.join(root, d)):
            for f in fn:
                if f.endswith(".c"): r.append(os.path.relpath(os.path.join(dp, f), root))
    return sorted(r)
def check(root):
    res = []
    def ok(name, cond, msg): res.append((name, bool(cond), msg))
    den = rd(root, "src/machine/am_denise.c"); bus = rd(root, "src/machine/am_bus.c"); dh = rd(root, "include/aminds/am_denise.h")
    cores = rd(root, "src/machine/am_cores.c"); bh = rd(root, "include/aminds/am_bus.h")
    if None in (den, bus, dh, cores, bh):
        ok("D0", False, "a source file is missing: refusing to pass on missing text"); return res
    dcode, bcode = strip_c(den), strip_c(bus)
    # D1
    n = len(re.findall(r"\bvoid\s+am_den_record_seal\s*\(\s*am_den_record_t\s*\*\s*rec\s*\)\s*;", strip_c(dh)))
    ok("D1", n == 1, "am_den_record_seal declared %d time(s) in am_denise.h as `void am_den_record_seal(am_den_record_t *rec);` (want 1)" % n)
    # D2
    df = funcs(dcode); names = [f[0] for f in df]
    seal = [f for f in df if f[0] == "am_den_record_seal"]
    ok("D2", len(seal) == 1 and seal[0][2] == "rec->closed = 1u;", "am_den_record_seal defined %d time(s) in am_denise.c%s (want 1, whole body `rec->closed = 1u;`)" % (len(seal), "" if not seal else ", body `%s`" % seal[0][2]))
    if seal and "am_den_record_close" in names:
        di = names.index("am_den_record_seal"); ci = names.index("am_den_record_close")
        ok("D2b", abs(di - ci) == 1, "am_den_record_seal and am_den_record_close are adjacent functions in am_denise.c (positions %d and %d; want adjacent)" % (di, ci))
    else: ok("D2b", False, "am_den_record_seal or am_den_record_close not found in am_denise.c")
    # D3
    bf = funcs(bcode); brc = [f for f in bf if f[0] == "bus_rec_close"]
    want = "if (bus->den_retain) { am_den_record_close(rec); am_pa_record_close(rec); } else { am_den_record_seal(rec); }"
    ok("D3", len(brc) == 1 and brc[0][1] == "am_bus_t *bus, am_den_record_t *rec" and brc[0][3].startswith("static void") and brc[0][2] == want,
       "bus_rec_close: %d definition(s)%s; want `static void bus_rec_close(am_bus_t *bus, am_den_record_t *rec)` and body `%s`" % (len(brc), "" if not brc else " (%s %s: `%s`)" % (brc[0][3], brc[0][1], brc[0][2]), want))
    # D4
    calls = []
    for rel in src_files(root):
        t = rd(root, rel)
        if t is None: continue
        c = strip_c(t)
        for f in funcs(c):
            for m in re.finditer(r"\bbus_rec_close\s*\(([^)]*)\)", f[2]): calls.append((rel, f[0], norm(m.group(1))))
    exp = [("src/machine/am_bus.c", "am_bus_den_machine_reset_begin", "bus, rec"), ("src/machine/am_bus.c", "bus_den_close", "bus, rec")]
    ok("D4", sorted(calls) == exp, "bus_rec_close called at %s (want exactly `bus, rec` in bus_den_close and am_bus_den_machine_reset_begin)" % (sorted(calls),))
    # D5
    cnt = {"am_den_record_close": [], "am_pa_record_close": [], "am_den_record_seal": []}
    for rel in src_files(root):
        t = rd(root, rel)
        if t is None: continue
        for f in funcs(strip_c(t)):
            for k in cnt:
                c = len(re.findall(r"\b%s\s*\(" % k, f[2]))
                cnt[k] += [(rel, f[0])] * c
    ok("D5", all(v == [("src/machine/am_bus.c", "bus_rec_close")] for v in cnt.values()), "calls from function bodies in src/ and tools/: %s (want each exactly once, in bus_rec_close)" % (cnt,))
    # D6
    wr = []
    for rel in src_files(root):
        t = rd(root, rel)
        if t is None: continue
        for f in funcs(strip_c(t)):
            for m in re.finditer(r"(?:->|\.)\s*closed\s*=(?!=)\s*([^;]*);", f[2]): wr.append((rel, f[0], norm(m.group(1))))
    expw = [("src/machine/am_denise.c", "am_den_record_close", "1u"), ("src/machine/am_denise.c", "am_den_record_open", "0u"), ("src/machine/am_denise.c", "am_den_record_seal", "1u")]
    ok("D6", sorted(wr) == sorted(expw), "writers of `closed`: %s (want open 0u, close 1u, seal 1u, all in am_denise.c)" % (sorted(wr),))
    # D7
    ok("D7a", "digests final" not in bus, "am_bus.c does not say \"digests final\" (the comment at the hand-over is reworded)")
    ok("D7b", "digests included" not in cores, "am_cores.c does not say \"digests included\" (reworded)")
    ok("D7c", "nothing is hashed" not in bh, "am_bus.h does not say \"nothing is hashed\" (reworded)")
    return res
def report(res, quiet=False):
    bad = 0
    for name, c, msg in res:
        if not c: bad += 1
        if not quiet or not c: print("  [%s] %s %s" % ("PASS" if c else "FAIL", name, msg[:400]))
    return bad
if MODE != "--selftest":
    print("=== R0562 A check_r0562_digest_structure.sh (ROOT %s) ===" % ROOT)
    bad = report(check(ROOT))
    print("check_r0562_digest_structure: %d rule(s) failed" % bad if bad else "check_r0562_digest_structure: PASS")
    sys.exit(1 if bad else 0)
# ---- selftest: each mutant is an edit of a scratch copy of the files the rules read; the rule it names must fail
FILES = ["src/machine/am_denise.c", "src/machine/am_bus.c", "src/machine/am_cores.c", "include/aminds/am_denise.h", "include/aminds/am_bus.h", "src/machine/am_machine.c"]
MUT = [
 ("D3", "the guard removed (the digests always computed)", "src/machine/am_bus.c", "if (bus->den_retain) {", "if (1) {"),
 ("D3", "the guard inverted", "src/machine/am_bus.c", "if (bus->den_retain) {", "if (!bus->den_retain) {"),
 ("D3", "the seal removed from the skip path", "src/machine/am_bus.c", "am_den_record_seal(rec);\n    }", "}"),
 ("D2", "the seal's body empty", "src/machine/am_denise.c", "void am_den_record_seal(am_den_record_t *rec)\n{\n    rec->closed = 1u;\n", "void am_den_record_seal(am_den_record_t *rec)\n{\n    (void)rec;\n"),
 ("D6", "a second writer of closed in am_bus.c", "src/machine/am_bus.c", "    am_den_record_seal(rec);\n", "    am_den_record_seal(rec); rec->closed = 1u;\n"),
 ("D4", "a third call of bus_rec_close", "src/machine/am_bus.c", "    bus_den_hand_over(bus, rec);   /* the host's schedule", "    bus_rec_close(bus, rec);\n    bus_den_hand_over(bus, rec);   /* the host's schedule"),
 ("D5", "a direct call of am_den_record_close from the hand-over", "src/machine/am_bus.c", "    bus_den_hand_over(bus, rec);   /* the host's schedule", "    am_den_record_close(rec);\n    bus_den_hand_over(bus, rec);   /* the host's schedule"),
]
bad_total = 0
base = check(ROOT)
print("selftest: the unmutated tree - %d rule(s) failing (informational; the mutants below are judged against the rule they name)" % sum(1 for r in base if not r[1]))
killed = 0
for rule, desc, rel, a, b in MUT:
    tmp = tempfile.mkdtemp(prefix="r0562_ds_", dir=os.environ.get("TMPDIR") or None)
    try:
        for f in FILES:
            t = rd(ROOT, f)
            if t is None: continue
            os.makedirs(os.path.dirname(os.path.join(tmp, f)), exist_ok=True); open(os.path.join(tmp, f), "w").write(t)
        # a tools/ and src/hal tree is not copied: the rules' file walk then sees only the copied files
        t = open(os.path.join(tmp, rel)).read()
        if t.count(a) != 1:
            print("  [FAIL] mutant %s (%s): anchor found %d times" % (rule, desc, t.count(a))); bad_total += 1; continue
        open(os.path.join(tmp, rel), "w").write(t.replace(a, b, 1))
        res = check(tmp); failed = [r[0] for r in res if not r[1]]
        if rule in failed or any(f.startswith(rule) for f in failed):
            killed += 1; print("  [KILLED] %-3s %-60s fails: %s" % (rule, desc, ",".join(failed)))
        else:
            bad_total += 1; print("  [SURVIVED] %-3s %s fails: %s" % (rule, desc, ",".join(failed)))
    finally: shutil.rmtree(tmp, ignore_errors=True)
print("selftest: %d/%d mutants killed" % (killed, len(MUT)))
sys.exit(0 if bad_total == 0 else 1)
PY
