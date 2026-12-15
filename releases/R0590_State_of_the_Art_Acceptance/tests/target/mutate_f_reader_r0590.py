#!/usr/bin/env python3
"""R0590 Gate 3 - AT-4: THE F READER'S MUTANTS (R0562's P1-P9 shape, as R0589's mutate_k_reader_r0589.py). Each mutant is ONE textual change to a COPY of read_f_sota_r0590.py in a
scratch directory (the reader itself is never edited); it is KILLED when its own --selftest fails OR the F cases of the injector (inject_sitting_r0590.sh --f-only, with the copy as
the reader) read any case other than declared. Every mutant must be killed; a mutant whose text is not found exactly once in the reader is a FAILURE of this runner (re-aim it).

  python3 -I -B mutate_f_reader_r0590.py           exit 0 iff every mutant applies exactly once and is killed
"""
import os, subprocess, sys, tempfile

HERE = os.path.dirname(os.path.abspath(__file__))
READER = os.path.join(HERE, "read_f_sota_r0590.py")
INJECT = os.path.join(HERE, "inject_sitting_r0590.sh")
KREADER = os.path.join(HERE, "..", "..", "..", "R0589_Unpaced_Capacity", "tests", "target", "read_k_unpaced_r0589.py")

MUTANTS = [
    ("M1 T4/T5 comparison >= instead of > (exactly 80.0 would fail)", "    return 1000 * n > LIMIT * fields", "    return 1000 * n >= LIMIT * fields"),
    ("M2 the limit 81 instead of 80 (80.1 would pass)", "LIMIT = 80 ", "LIMIT = 81 "),
    ("M3 the limit 79 instead of 80 (80.0 would fail)", "LIMIT = 80 ", "LIMIT = 79 "),
    ("M4 a rounded float instead of the integer comparison (80.01 would pass)", "    return 1000 * n > LIMIT * fields", "    return round(1000.0 * n / fields, 1) > LIMIT"),
    ("M5 the span starts at t=25", "COUNT_FROM = 30 ", "COUNT_FROM = 25 "),
    ("M6 the span starts at t=35 (the t=30 window not counted)", "COUNT_FROM = 30 ", "COUNT_FROM = 35 "),
    ("M7 the span ends at t=265 (the t=270 window not counted)", "STOP_T = 270 ", "STOP_T = 265 "),
    ("M8 the span ends at t=275 (a window after 270 counted)", "STOP_T = 270 ", "STOP_T = 275 "),
    ("M9 T1 is ratio <= 100", 'below = [w["t"] for w in good if w["t"] >= ratio_from and w["ratio"] < 100]', 'below = [w["t"] for w in good if w["t"] >= ratio_from and w["ratio"] <= 100]'),
    ("M10 T1 is ratio < 99", 'below = [w["t"] for w in good if w["t"] >= ratio_from and w["ratio"] < 100]', 'below = [w["t"] for w in good if w["t"] >= ratio_from and w["ratio"] < 99]'),
    ("M11 the ratio is read from t=30 by default (R0588's)", "    ratio_from, args, i = FIRST_T, [], 0", "    ratio_from, args, i = 30, [], 0"),
    ("M12 T3 at -5000 inclusive fails", 'w["lead"] < LEAD_MIN]', 'w["lead"] <= LEAD_MIN]'),
    ("M13 T3 limit -6000", "LEAD_MIN = -5000 ", "LEAD_MIN = -6000 "),
    ("M14 T3 not read in the first window (from t=30)", 'w["t"] >= FIRST_T and w["lead"] is not None', 'w["t"] >= COUNT_FROM and w["lead"] is not None'),
    ("M15 T2 read on the current bits only", 'thr = [w["t"] for w in good if w["thr"] != 0]', 'thr = [w["t"] for w in good if w["thr"] & 0xF]'),
    ("M16 frep not counted for T5", 'nrep = sum(d["frep"] for _, d in cw)', 'nrep = 0'),
    ("M17 fdrop not counted in the never-shown sum", 'nshown = sum(d["cdrop"] + d["fdrop"] for _, d in cw)', 'nshown = sum(d["cdrop"] for _, d in cw)'),
    ("M18 cdrop not counted in the never-shown sum", 'nshown = sum(d["cdrop"] + d["fdrop"] for _, d in cw)', 'nshown = sum(d["fdrop"] for _, d in cw)'),
    ("M19 the denominator counts every window's fields", 'fields = sum(w["aw_fields"] for w, _ in cw)', 'fields = sum(w["aw_fields"] for w in good)'),
    ("M20 SHORT no longer requires t >= 270", '    if last["t"] < STOP_T:', '    if False:'),
    ("M21 SHORT no longer requires the frame", '    if last["frame"] < MIN_LAST_FRAME:', '    if False:'),
    ("M22 SHORT frame threshold 13,019", "MIN_LAST_FRAME = END_FIELD + 250", "MIN_LAST_FRAME = END_FIELD + 249"),
    ("M23 the name rule accepts R0588's banner", 'NAME = "r0590-f"', 'NAME = "r0588-f"'),
    ("M24 the configuration is not compared (closed world lost)", "    if name != NAME or cfg != want:", "    if name != NAME:"),
    ("M25 the input term is not called", "    inc, _ = K.input_check(good)\n", "    inc = []\n"),
    ("M26 an unreadable input (all torn) is accepted", '    if not full:\n        return "INPUT"', '    if False:\n        return "INPUT"'),
    ("M27 NO-FIELDS not judged", "    if sum(w[\"aw_fields\"] for w in good if counted(w)) == 0:", "    if False:"),
    ("M28 a falling counter not refused", '                if w[k] < prev[k]:', '                if False:'),
    ("M29 the first window not required to be t=5", '    if good[0]["t"] != FIRST_T:', '    if False:'),
    ("M30 the boost floor lowered to 1.5 GHz", "BOOST_MIN_CYC = 8250000000 ", "BOOST_MIN_CYC = 7000000000 "),
    ("M31 a lost window not refused", '        if prev is not None and w["t"] != prev["t"] + 5:', '        if False:'),
    ("M32 an aw block unparsed is not a cut line", '    if not (e1 and e2 and f3 and hf):\n        return {"t": w["t"], "cut": True}', '    if False:\n        return {"t": w["t"], "cut": True}'),
]


def run(cmd, env=None):
    return subprocess.run(cmd, capture_output=True, text=True, env=env)


def main():
    src = open(READER).read()
    base = run(["python3", "-I", "-B", READER, "--selftest"])
    if base.returncode != 0:
        print("the UNMUTATED reader fails its own selftest: no mutant can be judged\n" + base.stdout[-1500:])
        return 1
    d = tempfile.mkdtemp(prefix="r0590_mut.", dir=os.environ.get("TMPDIR", "/tmp"))
    killed = bad = 0
    try:
        for name, a, b in MUTANTS:
            n = src.count(a)
            if n != 1:
                print("  [FAIL] %s: the text is found %d times (want 1): re-aim the mutant" % (name, n))
                bad += 1
                continue
            p = os.path.join(d, "read_f_sota_r0590.py")
            open(p, "w").write(src.replace(a, b, 1))
            env = dict(os.environ, AMINDS_K_READER_PATH=os.path.abspath(KREADER), R0590_F_READER=p)
            st = run(["python3", "-I", "-B", p, "--selftest"], env)
            inj = run(["bash", INJECT, "--f-only"], env)
            by = [x for x, r in (("selftest", st), ("injector", inj)) if r.returncode != 0]
            if by:
                killed += 1
                print("  [KILLED] %s (by %s)" % (name, " and ".join(by)))
            else:
                bad += 1
                print("  [SURVIVED] %s" % name)
            os.unlink(p)
    finally:
        os.rmdir(d)
    print("mutate_f_reader_r0590: %d of %d mutants killed" % (killed, len(MUTANTS)))
    return 0 if killed == len(MUTANTS) and bad == 0 else 1


if __name__ == "__main__":
    sys.exit(main())
