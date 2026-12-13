#!/usr/bin/env python3
"""R0587 Gate 3, T-AB4 (ADR-0049 Amendment A1, RATIFIED by Francesco 2026-12-13, "a: ratifico (Recommended)"; specs/spec.md section 4, T-AB4 and AB-5.3). Model in force: Sonnet 5.5.
SELFTEST of the reader flag --expect-boost of releases/R0558_Spooky_Core0/tests/target/rule_l_reader.py: the reader is run as a program (the flag as R0586's Gate 4 invokes it)
on (a) the status lines of the TWO REAL CAPTURES of the research lead-20ms (1.5 GHz, the refused-boost shape; 1.8 GHz, active), committed as fixtures in tests/target/fixtures (README.txt: sources,
sha256, extraction command; the verify depends on no untracked file; AMINDS_LOGS_DIR, if set, additionally checks the fixtures against the source captures) and (b) the INJECTED captures of AB-5.3: cyc 7.5e9; throttled 0x20000;
truncated (three shapes); and the two edges of the threshold. Each must read exactly its own verdict line and no other, so the three failures are distinguishable.
usage: check_expect_boost_r0587.py --selftest     exit 0 iff every case reads as declared
"""
import hashlib, os, subprocess, sys, tempfile

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.abspath(os.path.join(HERE, "../../../.."))
READER = os.environ.get("R0587_READER", os.path.join(ROOT, "releases/R0558_Spooky_Core0/tests/target/rule_l_reader.py"))   # R0587_READER: the fail-first run points it at the base's reader
LOGS = os.environ.get("AMINDS_LOGS_DIR")   # OPTIONAL extra: when set, the untracked source captures are checked against the fixtures too (never required)
FIX = os.path.join(HERE, "../target/fixtures")   # tracked: the status lines of the two real captures (README.txt there: sources, sha256, extraction command)
REAL = {"r0585_f_spooky_status.txt": "8ffe38466588d0e204c6d50da2b9e2f861af73f14c48ed8aeb35752c756c3021",
        "r0585_f_spooky_boost_status.txt": "a433c45abf6a0fc648e6a64238470c7ddeb0a9d62006f9b0aa22bb572890b5ff"}
SOURCE = {"r0585_f_spooky_status.txt": ("r0585_f_spooky.log", "ddcbeaf96f4c2b2879ebd124827d3d1715d328d14c83bf9704bc6789233fa41a"),
          "r0585_f_spooky_boost_status.txt": ("r0585_f_spooky_boost.log", "7fc125b2f7020f07152b6bc6f05e07b96e26da94a7800c05ce42a24cf7823f09")}
VERDICTS = ("BOOST REFUSED", "BOOST THROTTLED", "BOOST TRUNCATED")


def ln(t, cyc=9000000000, thr="0x00000000", temp=40000, pmu=True, tail=True):
    s = "[R0449 KS] t=%ds frame=1 pc=$0 ratio=100 x=1 " % t
    if pmu:
        s += "pmu: inst=10000000000 cyc=%d brmis=1 " % cyc
    s += "aw: fields=250 fill_min=2000 rs_step=1..2 lead_min_us=1000 late=0 kbd=1 throttled=%s" % thr
    if tail:
        s += " temp_mC=%d" % temp
    return s


def run(data, flag=True):
    d = tempfile.mkdtemp(prefix="r0587_eb.")
    p = os.path.join(d, "cap.log")
    try:
        open(p, "wb").write(data)
        r = subprocess.run([sys.executable, "-I", "-B", READER] + (["--expect-boost"] if flag else []) + [p], capture_output=True, text=True)
        return r.returncode, r.stdout + r.stderr
    finally:
        os.remove(p); os.rmdir(d)


def verdicts(out):
    return sorted(v for v in VERDICTS if v in out)


bad = 0
def case(name, rc, out, want_rc, want_verdicts, extra=None):
    global bad
    got = verdicts(out)
    ok = rc == want_rc and got == sorted(want_verdicts) and (extra is None or extra in out)
    if not ok:
        bad += 1
    print("  [%s] %s: rc %d (want %d), verdicts %s (want %s)%s" % ("PASS" if ok else "FAIL", name, rc, want_rc, got or "none", sorted(want_verdicts) or "none",
                                                             "" if ok or not out else "\n      " + out.strip().replace("\n", "\n      ")[-700:]))


def synth(n=6, **kw):
    return "\n".join(ln(5 * (i + 1), **kw) for i in range(n)) + "\n"


print("=== R0587 T-AB4 check_expect_boost_r0587 --selftest: the reader flag --expect-boost ===")
# the two real captures
for name, want in REAL.items():
    p = os.path.join(FIX, name)
    if not os.path.exists(p):
        bad += 1; print("  [FAIL] fixture %s is not at %s" % (name, FIX)); continue
    raw = open(p, "rb").read()
    h = hashlib.sha256(raw).hexdigest()
    if h != want:
        bad += 1; print("  [FAIL] %s sha256 %s is not the pinned %s" % (name, h[:12], want[:12])); continue
    print("  [PASS] fixture %s: sha256 %s..., %d bytes" % (name, h[:12], len(raw)))
    if LOGS:   # optional extra, never required
        sp = os.path.join(LOGS, SOURCE[name][0])
        if os.path.exists(sp):
            sh = hashlib.sha256(open(sp, "rb").read()).hexdigest(); lines = [l for l in open(sp, "rb").read().replace(b"\0", b"").split(b"\n") if l.startswith(b"[R0449 KS] t=")]
            good = sh == SOURCE[name][1] and b"\n".join(lines) + b"\n" == raw
            print("  [%s] optional: %s sha256 %s... and its status lines equal the fixture" % ("PASS" if good else "FAIL", SOURCE[name][0], sh[:12])); bad += 0 if good else 1
    if name.endswith("_boost_status.txt"):
        rc, out = run(raw); case("REAL boost capture (cyc 8.96-9.01e9), --expect-boost", rc, out, 0, [], "boost active: median pmu cyc 9002728599")
        rc0, out0 = run(raw, flag=False); case("REAL boost capture without the flag (the reader as it was)", rc0, out0, 0, [])
        half = raw[: len(raw) // 2]
        rc, out = run(half); case("REAL boost capture cut at half its bytes (truncated mid-line)", rc, out, 1, ["BOOST TRUNCATED"])
    else:
        rc, out = run(raw); case("REAL 1.5 GHz capture (cyc about 7.5e9, the refused-boost shape), --expect-boost", rc, out, 1, ["BOOST REFUSED"], "median pmu cyc 7502326989")
        rc0, out0 = run(raw, flag=False); case("REAL 1.5 GHz capture without the flag (rule L holds; the flag is what refuses it)", rc0, out0, 0, [])
# the injected captures (AB-5.3)
rc, out = run(synth().encode()); case("INJECTED M0: boosted, cyc 9.0e9, throttled 0", rc, out, 0, [])
rc, out = run(synth(cyc=7500000000).encode()); case("INJECTED 1: cyc 7.5e9 (a refused boost)", rc, out, 1, ["BOOST REFUSED"])
rc, out = run(synth(thr="0x00020000").encode()); case("INJECTED 2: throttled 0x20000 with cyc 9.0e9", rc, out, 1, ["BOOST THROTTLED"])
rc, out = run(synth(cyc=8000000000, thr="0x00020000").encode()); case("INJECTED 2b: throttled 0x20000 and cyc 8.0e9 (a throttled board that still boosts, between the two)", rc, out, 1, ["BOOST REFUSED", "BOOST THROTTLED"])
rc, out = run((synth() + ln(35, tail=False)[:-1]).encode()); case("INJECTED 3a: truncated, the last status line cut before temp_mC", rc, out, 1, ["BOOST TRUNCATED"])
rc, out = run((synth() + ln(35)[:60]).encode()); case("INJECTED 3b: truncated, the last status line cut early (no pmu field)", rc, out, 1, ["BOOST TRUNCATED"])
rc, out = run(b"junk\nnothing here\n"); case("INJECTED 3c: truncated, no status line at all", rc, out, 1, ["BOOST TRUNCATED"])
rc, out = run((synth(3) + ln(20, pmu=False) + "\n").encode()); case("INJECTED 3d: a status line in the middle without its pmu field", rc, out, 1, ["BOOST TRUNCATED"])
# the threshold edges (median, odd count)
rc, out = run(synth(5, cyc=8250000000).encode()); case("EDGE: median exactly 8.25e9 passes", rc, out, 0, [])
rc, out = run(synth(5, cyc=8249999999).encode()); case("EDGE: median 8.249999999e9 fails", rc, out, 1, ["BOOST REFUSED"])
# the median, not the mean: one low window among boosted ones does not refuse; one high among unboosted does not pass
mix = "\n".join([ln(5, cyc=1000000000), ln(10), ln(15), ln(20), ln(25)]) + "\n"
rc, out = run(mix.encode()); case("MEDIAN: one low window (boot) among boosted ones passes", rc, out, 0, [])
mix = "\n".join([ln(5, cyc=9500000000), ln(10, cyc=7500000000), ln(15, cyc=7500000000), ln(20, cyc=7500000000), ln(25, cyc=7500000000)]) + "\n"
rc, out = run(mix.encode()); case("MEDIAN: one high window among unboosted ones fails", rc, out, 1, ["BOOST REFUSED"])
# CR and NUL bytes, as the real captures carry them
rc, out = run(synth().replace("\n", "\r\n").encode().replace(b"t=", b"\0t=")); case("CR LF line ends and NUL bytes in the capture", rc, out, 0, [])
print("check_expect_boost_r0587 --selftest: %s" % ("PASS" if not bad else "FAIL (%d)" % bad))
sys.exit(0 if not bad else 1)
