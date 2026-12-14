#!/usr/bin/env python3
"""R0589 Gate 3 - AT-5: EVERY FORESEEN FAILURE OF A U CAPTURE INJECTED ON THE PC AND SHOWN DISTINGUISHABLE (his rule of 2026-11-25; ADR-0095 D8; specs/unpaced_capacity.md
revision 2, AT-5, F13). R0588's inject_sitting_r0588.sh shape, in python. Model in force: Opus 5.5.

THE BASE is a REAL capture: R0588's F row on the shipped image, State of the Art paced, no input (fixtures/r0588_f_sota_capture.txt, the NUL-stripped copy of
logs/r0588_f_sota.log, sha256 pinned below). It is turned into the capture an unpaced image WOULD print by changing only what the unpacing changes, each status line kept
otherwise byte for byte (its USB block included):
  the banner   name r0588-f -> r0590-u-sota, " unpaced=on" in its slot (after flip-cut=on, before disk-menu=on)
  ratio        the synthetic capacity R(t): 130, except t=5: 110, t=10: 118 (the boot, outside the headline), t=100: 126, t=105: 125, t=110: 126, t=200: 127
  pmu cyc      the cycles of a 1.80 GHz core over the window's wall time: round(1.8e9 * 500 / R(t))
  lead_min_us  the lead at the window's first field: the sum over the earlier windows u of (5 - 500/R(u)) seconds, in us
THE HAND-COMPUTED ANSWER (G0): over t >= 30 (50 windows) the median ratio is 130, the minimum 125, the worst phase t=100..110 (126, 125, 126: within one point of 125);
the run mean is T_machine / (T_machine - lead) with T_machine = 270 s (the first field of the last window, t=275) and lead = 270 - wall, wall = sum over u=5..270 of 500/R(u)
= 48 x 500/130 + 500/110 + 500/118 + 2 x 500/126 + 500/125 + 500/127 = 184.6154 + 4.5455 + 4.2373 + 7.9365 + 4.0000 + 3.9370 = 209.2716 s,
so 270 / 209.2716 = 1.2902; CLOCK 1.8000 GHz. (A headline over t >= 5 would read minimum 110: the boot windows are why the first 30 s are printed, not headlined.)
Each case then changes one thing and names the verdict the reader must give. A reader that cannot tell two cases apart fails here.

  python3 -I -B inject_k_r0589.py [--reader PATH] [--quiet]        exit 0 iff every case reads as declared
"""
import hashlib, os, re, subprocess, sys, tempfile

HERE = os.path.dirname(os.path.abspath(__file__))
FIX = os.path.join(HERE, "fixtures", "r0588_f_sota_capture.txt")
FIX_SHA = "e88b7bfc68f90020b402ce046033f78f3391305a0eb8453f4277877333dd057a"
RATIO = {5: 110, 10: 118, 100: 126, 105: 125, 110: 126, 200: 127}
CAP = "State of the Art (Spaceballs).adf"


def R(t):
    return RATIO.get(t, 130)


def base_lines():
    raw = open(FIX, "rb").read()
    if hashlib.sha256(raw).hexdigest() != FIX_SHA:
        sys.exit("the fixture's sha256 is not %s" % FIX_SHA)
    return raw.replace(b"\0", b"").replace(b"\r", b"").decode("latin-1").split("\n")


def unpace(lines, ratio=R, ghz=1.8, lead_fn=None):
    out, lead = [], 0.0
    for l in lines:
        if l.startswith("=== Aminds IMAGE: r0588-f ["):
            l = l.replace("=== Aminds IMAGE: r0588-f [", "=== Aminds IMAGE: r0590-u-sota [").replace(" flip-cut=on disk-menu=on", " flip-cut=on unpaced=on disk-menu=on")
        m = re.match(r"^\[R0449 KS\] t=(\d+)s ", l)
        if m:
            t = int(m.group(1))
            r = ratio(t)
            lu = int(round((lead_fn(t) if lead_fn else lead) * 1e6))
            l = re.sub(r" ratio=\d+ ", " ratio=%d " % r, l, count=1)
            l = re.sub(r" cyc=\d+ ", " cyc=%d " % int(round(ghz * 1e9 * 500.0 / r)), l, count=1)
            l = re.sub(r" lead_min_us=\S+ ", " lead_min_us=%d " % lu, l, count=1)
            lead += 5.0 - 500.0 / r
        out.append(l)
    return out


def sub_at(lines, t, a, b):
    """replace a by b in the status line of window t (exactly once)"""
    out, done = [], 0
    for l in lines:
        if l.startswith("[R0449 KS] t=%ds " % t):
            assert a in l, (t, a)
            l = l.replace(a, b, 1)
            done += 1
        out.append(l)
    assert done == 1, (t, a)
    return out


def sub_from(lines, t0, fn):
    out = []
    for l in lines:
        m = re.match(r"^\[R0449 KS\] t=(\d+)s ", l)
        out.append(fn(l, int(m.group(1))) if m and int(m.group(1)) >= t0 else l)
    return out


def tok(l, key, f):
    """apply f to the integer value of the FIRST ' key=N' (a counter of the usb block or the aw tail)"""
    m = re.search(r" %s=(\d+)" % re.escape(key), l)
    assert m, key
    return l[:m.start(1)] + str(f(int(m.group(1)))) + l[m.end(1):]


def blk_tok(l, block, key, f):
    i = l.find(" %s: " % block)
    j = l.find(" %s=" % key, i)
    m = re.match(r" %s=(\d+)" % key, l[j:])
    assert i >= 0 and j >= 0 and m, (block, key)
    return l[:j] + " %s=%d" % (key, f(int(m.group(1)))) + l[j + len(m.group(0)):]


def stop_after(lines, t):
    out = []
    for l in lines:
        m = re.match(r"^\[R0449 KS\] t=(\d+)s ", l)
        if m and int(m.group(1)) > t:
            break
        out.append(l)
    return out


def cases(B, F):
    G = unpace(B)
    stat = [i for i, l in enumerate(G) if l.startswith("[R0449 KS] t=")]
    C = []
    add = lambda name, lines, title, rc, *must, twin=None: C.append((name, lines, title, rc, must, twin))
    add("G0 the synthetic unpaced capture: VALID, the hand-computed headline", G, "sota", 0,
        "CAPACITY (sota): median ratio 130 (1.30 x real time), minimum 125 (1.25 x), worst phase t=100..110 (3 window(s), ratio 125..126)",
        "RUN MEAN: 1.2902 x real time, exact from the lead", "CLOCK: median 1.8000 GHz", "K READING: VALID, RECORDED (no bar)",
        "  at 1.80 GHz (+-0.8 %)", "capacity of this binary (c0ffee", "this image cannot attribute it to core 0 or core 1", "  no bar (ADR-0083 D1.8)",
        "ratio is an integer percent: +-0.5 point at every ratio")
    add("G0 idle counters grow (as in the real capture): not input", G, "sota", 0, "K READING: VALID")
    add("NO-BANNER", [l for l in G if "=== Aminds IMAGE:" not in l], "sota", 3, "INVALID NO-BANNER")
    add("WRONG-IMAGE the paced F capture itself", F, "sota", 3, "INVALID WRONG-IMAGE")
    add("WRONG-IMAGE the F name with unpaced=on", [l.replace("r0590-u-sota [", "r0590-f [") for l in G], "sota", 3, "INVALID WRONG-IMAGE", "banner name r0590-f")
    add("WRONG-IMAGE a banner missing one shipped token (usb-pad2=on)", [l.replace(" usb-pad2=on", "") if l.startswith("=== Aminds IMAGE:") else l for l in G], "sota", 3,
        "INVALID WRONG-IMAGE", "missing ['usb-pad2=on']")
    add("WRONG-IMAGE the hash image's token", [l.replace(" smp-cores=on", " smp-cores=on board-hash=on") if l.startswith("=== Aminds IMAGE:") else l for l in G], "sota", 3,
        "INVALID WRONG-IMAGE", "extra ['board-hash=on']")
    add("WRONG-IMAGE another title's diskette", [l.replace(CAP, "Capricorn One (Cydonia).adf") if l.startswith("=== Aminds IMAGE:") else l for l in G], "sota", 3, "INVALID WRONG-IMAGE")
    add("WRONG-IMAGE a name outside the rule (r0590-x-sota)", [l.replace("r0590-u-sota [", "r0590-x-sota [") for l in G], "sota", 3, "INVALID WRONG-IMAGE", "banner name r0590-x-sota")
    add("WRONG-IMAGE another title's name (r0590-u-wb13) on this diskette", [l.replace("r0590-u-sota [", "r0590-u-wb13 [") for l in G], "sota", 3, "INVALID WRONG-IMAGE", "banner name r0590-u-wb13")
    add("WRONG-IMAGE a shipped-looking name", [l.replace("r0590-u-sota [", "r0590-u-sota-shipped [") for l in G], "sota", 3, "INVALID WRONG-IMAGE")
    fq = G[:stat[30]] + ["FATAL cores-stall wait=fq awaited=12 replayed=11 pub=9 bus=1 paula=1 pending=256 elapsed=5400001 site=step"]
    add("FATAL wait=fq (R-FQ-BOARD fires)", fq, "sota", 3, "INVALID FATAL: FATAL wait=fq", "R-FQ-BOARD FIRES")
    mg = G[:stat[30]] + ["FATAL cores-stall wait=merge awaited=12 replayed=11 pub=9 bus=1 paula=1 pending=3 elapsed=5400001 site=step"]
    add("FATAL wait=merge", mg, "sota", 3, "INVALID FATAL: FATAL wait=merge")
    add("WEDGE: the lines stop at t=150 with no FATAL", stop_after(G, 150), "sota", 3, "INVALID SHORT: no line after t=150", "the WEDGE case")
    add("SHORT: the capture ends at t=265", stop_after(G, 265), "sota", 3, "INVALID SHORT: no line after t=265")
    add("DAMAGED a cut status line at t=120", [l[:400] if l.startswith("[R0449 KS] t=120s ") else l for l in G], "sota", 3, "INVALID DAMAGED: status line cut or unreadable at t=120")
    add("DAMAGED a lost window (t=100)", [l for l in G if not l.startswith("[R0449 KS] t=100s ")], "sota", 3, "INVALID DAMAGED: a window is missing between t=95 and t=105")
    add("DAMAGED t going back", G[:stat[11] + 1] + [G[stat[5]]] + G[stat[11] + 1:], "sota", 3, "INVALID DAMAGED: t falls")
    lead2 = lambda t: sum(5.0 - 500.0 / R(u) for u in range(150, t - 4, 5) if u < t) if t >= 150 else sum(5.0 - 500.0 / R(u) for u in range(5, t, 5))
    add("RE-ANCHOR: the lead reset at t=150 (a card stop): VALID, named", unpace(B, lead_fn=lead2), "sota", 0, "re-anchored at t=150", "since the re-anchor at t=150: approximate")
    add("the inverse CLOCK: a 1.5 GHz board at ratio 130 (cyc*500/ratio would read 22 GHz)", unpace(B, ghz=1.5), "sota", 3, "INVALID BOOST-REFUSED: median CLOCK 1.500 GHz")
    add("BOOST-REFUSED at 1.5 GHz with the ratio the boost would give", unpace(B, ghz=1.5, ratio=lambda t: 108), "sota", 3, "INVALID BOOST-REFUSED")
    add("THROTTLED current (bit 2 at t=100 only, later windows clean)", sub_at(G, 100, "throttled=0x00000000", "throttled=0x00000004"), "sota", 3,
        "INVALID THROTTLED: throttled=0x00000004 at t=100, current", "R-FLIP-POWER")
    add("THROTTLED sticky (bit 18 from t=150, as the firmware keeps it)", sub_from(G, 150, lambda l, t: l.replace("throttled=0x00000000", "throttled=0x00040000")), "sota", 3,
        "INVALID THROTTLED: throttled=0x00040000 at t=150, sticky since boot")
    add("THROTTLED a sticky bit in one window, later windows clean", sub_at(G, 200, "throttled=0x00000000", "throttled=0x00020000"), "sota", 3, "INVALID THROTTLED: throttled=0x00020000 at t=200")
    add("INPUT a key pressed at t=100 (kb edge)", sub_from(G, 100, lambda l, t: blk_tok(l, "kb", "edge", lambda v: v + 2)), "sota", 3, "INVALID INPUT", "kb.edge 0 -> 2")
    add("INPUT the mouse moved at t=60 (pt rep)", sub_from(G, 60, lambda l, t: blk_tok(l, "pt", "rep", lambda v: v + 5)), "sota", 3, "INVALID INPUT", "pt.rep 0 -> 5")
    add("INPUT the joystick moved at t=80 (pd chg)", sub_from(G, 80, lambda l, t: blk_tok(l, "pd", "chg", lambda v: v + 1)), "sota", 3, "INVALID INPUT", "pd.chg 0 -> 1")
    add("INPUT the menu opened at t=200 (dm_opens)", sub_from(G, 200, lambda l, t: tok(l, "dm_opens", lambda v: v + 1)), "sota", 3, "INVALID INPUT", "aw.dm_opens 0 -> 1")
    add("INPUT a keyboard plugged in at t=120 (kb mnt)", sub_from(G, 120, lambda l, t: l.replace(" mnt=1/0 skip=0 kbwr=", " mnt=2/1 skip=0 kbwr=", 1)), "sota", 3, "INVALID INPUT", "kb.mnt 1/0 -> 2/1")
    add("NO-FLIP", sub_at(G, 50, " flip: on ", " flip: refused "), "sota", 3, "INVALID NO-FLIP")
    add("a WARNING flip-stall line: counted, VALID", G[:stat[20]] + ["WARNING flip-stall pending=1 fields=50"] + G[stat[20]:], "sota", 0, "WARNING flip-stall lines: 1", "K READING: VALID")
    add("TWIN against the paced F capture: equal", G, "sota", 0, "TWIN (AU-8): 55 common windows compared", "all equal", twin=FIXP)
    add("TWIN a machine token differs (color00 at t=50)", sub_at(G, 50, " color00=$", " color00=$F"), "sota", 1, "1 DIFFER: t=50: color00", twin=FIXP)
    cap = [l.replace("r0590-u-sota [", "r0590-u-capricorn [").replace(CAP, "Capricorn One (Cydonia).adf") for l in stop_after(G, 205)]
    add("Capricorn One stops at t=205: VALID", cap, "capricorn", 0, "K READING: VALID", "CAPACITY (capricorn)")
    wb = [l.replace("r0590-u-sota [", "r0590-u-wb13 [").replace(CAP, "Wb13_1.adf") for l in stop_after(G, 200)]
    add("Workbench 1.3 stops at t=200: VALID", wb, "wb13", 0, "K READING: VALID", "CAPACITY (wb13)")
    add("Workbench 1.3 short of t=200: SHORT", stop_after(wb, 195), "wb13", 3, "INVALID SHORT: no line after t=195")
    return C


FIXP = None


def main(a):
    global FIXP
    reader = os.path.join(HERE, "read_k_unpaced_r0589.py")
    quiet = "--quiet" in a
    if "--reader" in a:
        reader = a[a.index("--reader") + 1]
    B = base_lines()
    FIXP = FIX
    d = tempfile.mkdtemp(prefix="r0589_inj.", dir=os.environ.get("TMPDIR", "/tmp"))
    ok = n = 0
    try:
        for name, lines, title, rc, must, twin in cases(B, B):
            p = os.path.join(d, "cap.log")
            open(p, "w", encoding="latin-1").write("\n".join(lines))
            cmd = ["python3", "-I", "-B", reader, "--title", title, "--commit", "c0ffee"] + (["--twin", twin] if twin else []) + [p]
            r = subprocess.run(cmd, capture_output=True, text=True)
            miss = [m for m in must if m not in r.stdout]
            g = r.returncode == rc and not miss
            ok += g; n += 1
            if not quiet or not g:
                print("  [%s] %s: rc %d (want %d)%s" % ("PASS" if g else "FAIL", name, r.returncode, rc, "" if not miss else "; missing %s" % miss))
            if not g and not quiet:
                print("\n".join("      | " + x for x in r.stdout.split("\n")[-14:]))
    finally:
        for f in os.listdir(d):
            os.unlink(os.path.join(d, f))
        os.rmdir(d)
    print("inject_k_r0589: %d of %d cases read as declared" % (ok, n))
    return 0 if ok == n else 1


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
