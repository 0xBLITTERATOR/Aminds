#!/usr/bin/env python3
"""R0589 Gate 3 - THE K READER'S MUTANTS (ADR-0095 D8, AU-5..AU-8, F17). Model in force: Opus 5.5.

Each mutant is ONE textual change to a COPY of read_k_unpaced_r0589.py in a temporary directory (the reader itself is never edited); the mutant is KILLED when its own
--selftest fails OR the injector (inject_k_r0589.py --reader <copy>) reads any case other than declared. Every mutant must be killed; a mutant whose text is not found
in the reader is a FAILURE of this runner (the reader moved; re-aim the mutant), never a silent pass.

  python3 -I -B mutate_k_reader_r0589.py           exit 0 iff every mutant applies exactly once and is killed
"""
import os, subprocess, sys, tempfile

HERE = os.path.dirname(os.path.abspath(__file__))
READER = os.path.join(HERE, "read_k_unpaced_r0589.py")
INJECT = os.path.join(HERE, "inject_k_r0589.py")

MUTANTS = [
    ("M1 the closed world loses usb-pad2=on", '"usb-pad=on usb-pad2=on simd=neon', '"usb-pad=on simd=neon'),
    ("M2 the inverse CLOCK (cyc * 500 / ratio)", 'return w["cyc"] * w["ratio"] / 500.0, e', 'return w["cyc"] * 500.0 / w["ratio"], e'),
    ("M3 R0588's absolute F rule (median cyc >= 8.25e9) instead of CLOCK", "    if ck < CLOCK_MIN_HZ:\n", "    if median([w['cyc'] for w in good]) < F_READER_BOOST_MIN_CYC:\n"),
    ("M4 throttled read on bits 0-3 only", 'thr = [w for w in good if w["thr"] != 0]', 'thr = [w for w in good if w["thr"] & 0xF]'),
    ("M5 kb.edge dropped from the INPUT counters", '"kb.rep", "kb.edge", "kb.fr"', '"kb.rep", "kb.fr"'),
    ("M6 State of the Art's stop at 200", '"State of the Art (Spaceballs).adf", 270)', '"State of the Art (Spaceballs).adf", 200)'),
    ("M7 the stall's wait not named", 'return "FATAL", "FATAL wait=%s (%s)%s" % (m.group(1), fat[0].strip()[:160], extra), []', 'return "FATAL", fat[0].strip()[:160], []'),
    ("M8 re-anchors never detected", '            out.append(w["t"])\n    return out', '            pass\n    return out'),
    ("M9 the name rule loosened (any name)", 'NAME_U = re.compile(r"^r\\d{4}-u-(sota|capricorn|wb13)$")', 'NAME_U = re.compile(r"^.*?(sota|capricorn|wb13)$")'),
    ("M10 the twin forgets color00", 'TWIN_KEYS = ("frame", "pc", "dmacon", "bplcon0", "color00", "max_step_cck", "dsk")', 'TWIN_KEYS = ("frame", "pc", "dmacon", "bplcon0", "max_step_cck", "dsk")'),
    ("M11 run mean T / (T + lead)", 'return T / (T - lead), "exact', 'return T / (T + lead), "exact'),
    ("M12 the worst phase not extended", '    while a > 0 and hw[a - 1]["ratio"] <= m + 1:\n        a -= 1\n', ''),
    ("M13 the headline from t=5 (the first 30 s not excluded)", "HEADLINE_FROM = 30 ", "HEADLINE_FROM = 5 "),
    ("M14 the title in the name not checked", ' or NAME_U.match(name).group(1) != title:', ':'),
    ("M15 a lost window not refused", '            return "DAMAGED", "a window is missing', '            pass  # "DAMAGED", "a window is missing'),
    ("M16 the CLOCK floor at 1.5 GHz", "CLOCK_MIN_HZ = 1.65e9", "CLOCK_MIN_HZ = 1.45e9"),
    ("M17 an idle counter (usb.ev) counted as INPUT: F1's calibration must refuse it", 'INPUT_COUNTERS = ["kb.rep", ', 'INPUT_COUNTERS = ["usb.ev", "kb.rep", '),
]


def run(cmd):
    return subprocess.run(cmd, capture_output=True, text=True)


def main():
    src = open(READER).read()
    for p in (run(["python3", "-I", "-B", READER, "--selftest"]), run(["python3", "-I", "-B", INJECT, "--quiet"])):
        if p.returncode != 0:
            print("the UNMUTATED reader fails its own checks: no mutant can be judged\n" + p.stdout[-2000:])
            return 1
    d = tempfile.mkdtemp(prefix="r0589_mut.", dir=os.environ.get("TMPDIR", "/tmp"))
    killed = bad = 0
    try:
        for name, a, b in MUTANTS:
            n = src.count(a)
            if n != 1:
                print("  [FAIL] %s: the text is found %d times (want 1): re-aim the mutant" % (name, n))
                bad += 1
                continue
            p = os.path.join(d, "read_k_unpaced_r0589.py")
            open(p, "w").write(src.replace(a, b, 1))
            st = run(["python3", "-I", "-B", p, "--selftest"])
            inj = run(["python3", "-I", "-B", INJECT, "--reader", p, "--quiet"])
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
    print("mutate_k_reader_r0589: %d of %d mutants killed" % (killed, len(MUTANTS)))
    return 0 if killed == len(MUTANTS) and bad == 0 else 1


if __name__ == "__main__":
    sys.exit(main())
