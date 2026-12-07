#!/usr/bin/env bash
#
# check_flip_log_grammar.sh - R0546 (ADR-0084 D7, RATIFIED by Francesco 2026-10-15, "R0546 A-Q1 sì a tutti i gruppi; A-Q4 b; A-Q5 b; A-Q6 b";
# specs/flip_core.md 7.1, 7.2) - THE FLIP CORE'S CAPTURE GRAMMAR, a new checker beside the old ones (R0535's, R0539's, R0542's and R0543's grammar
# checkers are NOT edited and still read every old capture). It reads a Kickstart capture (the banner line `=== Aminds IMAGE: <name> [<config>] ===`,
# the status lines `[R0449 KS] t=<N>s ...`, the `[R0546]` boot lines, the WARNING lines) and checks:
#   FG1 in an image whose banner holds ` flip-core=on`, every status line holds exactly one ` flip: ...` block and no ` vs:`
#   FG2 in a boot without that token, every status line holds exactly ` vs: off` and no ` flip:`
#   FG3 the block's cumulative counters (fl fp cdrop fdrop frep fskip fmis hfail fsync fancbad fstall late early mix) never decrease across the boot
#   FG4 the field set, its order and the ranges only (SPEC 7.1's grammar: ` flip: refused`, ` flip: torn`, or ` flip: on n=D cut=[01] mode=(O1|O2|unk)
#       phi=S m=D fl=D fp=D cdrop=D fdrop=D frep=D fskip=D fmis=D fage=D/D fph=D/D/D fskew=S/S/S/S frt=D/D/D/D hrt=D/D hfail=D fL=D fanc=D fsync=D
#       fancbad=D fstall=D late=D early=D mix=D hage_ms=D fstkhw=D`; D unsigned, S signed): n in {5, 6}, cut agreeing with the banner's flip-cut=on,
#       phi and m constant across the boot; no relation between counters beyond FG3
#   FG5 the [R0546] boot lines in order: `flip core: grant ok|refused`, then (ok) `flip core: started (...)`, then `flip core: anchored ...` - or a
#       WARNING flip-anchor in its place, and the verdict says so
#   FG6 a `WARNING flip-mbox` line may end a boot; the verdict says so
#   FG7 each of `WARNING flip-stall`, `flip-anchor`, `flip-mbox`, `flip-offset` is printed at most once per boot
#   FG8 a capture that ends inside a status line passes; the verdict says so (the last line is not judged)
#   R0582 (ADR-0084 Amendment A-4, RATIFIED by Francesco 2026-12-07, "a: ratifico (Recommended)"; L1; specs/clean_core2.md CC-11.1, CC-15.12 row 9):
#       AMENDED BY NAME - FG4: in a capture whose banner tag is r0582 or later (`=== Aminds IMAGE: rNNNN-...`, NNNN >= 582) the block carries
#       ` fcl=D fcmax=D` after ` fph=D/D/D` and before ` fskew=` (KEYS_R0582); a capture whose banner predates r0582 is read by the field set above,
#       unchanged (the old captures stay readable, as R0546's grammar kept the old ones); FG3 gains fcl (cumulative) where present; FG7 gains
#       `WARNING flip-span` (once per boot). The selftest gains the r0582 identity capture and its mutants (fcl dropped, fcl/fcmax reordered, fcl
#       decreasing, a repeated WARNING flip-span, an r0582 banner without the keys, a pre-r0582 banner with them).
# Usage:  bash tests/check_flip_log_grammar.sh <capture>...      one verdict per capture; exit 0 iff every capture passes
#         bash tests/check_flip_log_grammar.sh --selftest        the identity synthetic captures pass; each mutant (a missing field, a reordered field,
#                                                                 a decreasing counter, a second block, cut disagreeing with the banner, a vs: token
#                                                                 beside the block, a repeated WARNING, a status line without the block, a grant line
#                                                                 after started, a phi that changes) fails its rule; FG6/FG8 notes. Not in `verify`. [R0546 Gate 5: --selftest registered in `verify` at the freeze.]
set -u
exec python3 -I -B - "$@" <<'PY'
import re, sys
D, S = r"(\d+)", r"(-?\d+)"
KEYS = [("n", D), ("cut", "([01])"), ("mode", "(O1|O2|unk)"), ("phi", S), ("m", D), ("fl", D), ("fp", D), ("cdrop", D), ("fdrop", D), ("frep", D),
        ("fskip", D), ("fmis", D), ("fage", D + "/" + D), ("fph", D + "/" + D + "/" + D), ("fskew", S + "/" + S + "/" + S + "/" + S),
        ("frt", D + "/" + D + "/" + D + "/" + D), ("hrt", D + "/" + D), ("hfail", D), ("fL", D), ("fanc", D), ("fsync", D), ("fancbad", D),
        ("fstall", D), ("late", D), ("early", D), ("mix", D), ("hage_ms", D), ("fstkhw", D)]
ON = re.compile(r" flip: on " + " ".join("%s=%s" % (k, v) for k, v in KEYS) + r"(?= |$)")
# R0582 (A-4, CC-11.1): the clean's two keys after fph, for banners r0582 and later
_i = [k for k, _ in KEYS].index("fph") + 1
KEYS_R0582 = KEYS[:_i] + [("fcl", D), ("fcmax", D), ] + KEYS[_i:]
ON_R0582 = re.compile(r" flip: on " + " ".join("%s=%s" % (k, v) for k, v in KEYS_R0582) + r"(?= |$)")
TAGNO = re.compile(r"^=== Aminds IMAGE: r(\d{4})-")
CUM = ["fl", "fp", "cdrop", "fdrop", "frep", "fskip", "fmis", "hfail", "fsync", "fancbad", "fstall", "late", "early", "mix", "fcl"]   # R0582: fcl (where present)
STATUS = re.compile(r"^\[R0449 KS\] t=(\d+)s ")
WARN = ("WARNING flip-stall", "WARNING flip-anchor", "WARNING flip-mbox", "WARNING flip-offset", "WARNING flip-span")   # R0582: flip-span

def check(text, name):
    lines = text.replace("\r", "").split("\n")
    ended_nl = text.endswith("\n")
    if ended_nl: lines = lines[:-1]
    v = {k: [] for k in ("FG1", "FG2", "FG3", "FG4", "FG5", "FG6", "FG7", "FG8")}; notes = []
    ban = next((l for l in lines if l.startswith("=== Aminds IMAGE: ")), None)
    if ban is None: return {"FG1": ["no banner line"]}, notes
    cfg = re.search(r"\[([^]]*)\]", ban).group(1) if re.search(r"\[([^]]*)\]", ban) else ""
    flip, cut = " flip-core=on" in " " + cfg, " flip-cut=on" in " " + cfg
    tn = TAGNO.match(ban)
    keys, on = (KEYS_R0582, ON_R0582) if tn and int(tn.group(1)) >= 582 else (KEYS, ON)   # R0582: the field set by the banner's release
    prev, phi_m, last_status = None, None, None
    st_idx = [i for i, l in enumerate(lines) if STATUS.match(l)]
    for i in st_idx:
        l = lines[i]
        if i == len(lines) - 1 and not ended_nl:
            notes.append("FG8: the capture ends inside its last status line (t=%s s), which is not judged" % STATUS.match(l).group(1)); continue
        nflip, nvs = l.count(" flip: "), l.count(" vs:")
        t = STATUS.match(l).group(1)
        if flip:
            if nflip != 1 or nvs: v["FG1"].append("t=%s: %d flip block(s), %d vs: token(s)" % (t, nflip, nvs)); continue
            if " flip: refused" in l or " flip: torn" in l:
                if " flip: refused" in l: notes.append("the flip core was not started (flip: refused) at t=%s" % t)
                continue
            m = on.search(l)
            if not m: v["FG4"].append("t=%s: the block does not match the grammar (field set, order or range)" % t); continue
            vals = dict(zip([k for k, _ in keys], [None] * len(keys)))
            g = list(m.groups()); j = 0
            for k, pat in keys:
                n = pat.count("(")
                vals[k] = g[j:j + n] if n > 1 else g[j]; j += n
            if vals["n"] not in ("5", "6"): v["FG4"].append("t=%s: n=%s not in {5, 6}" % (t, vals["n"]))
            if (vals["cut"] == "1") != cut: v["FG4"].append("t=%s: cut=%s disagrees with the banner (flip-cut=on %s)" % (t, vals["cut"], "present" if cut else "absent"))
            pm = (vals["phi"], vals["m"])
            if phi_m is None: phi_m = pm
            elif pm != phi_m: v["FG4"].append("t=%s: phi/m %s changed from %s" % (t, pm, phi_m))
            cur = {k: int(vals[k]) for k in CUM if vals.get(k) is not None}
            if prev is not None:
                dec = [k for k in CUM if k in cur and k in prev and cur[k] < prev[k]]
                if dec: v["FG3"].append("t=%s: %s decreased" % (t, dec))
            prev = cur
        else:
            if nflip or nvs != 1 or " vs: off" not in l: v["FG2"].append("t=%s: %d flip block(s), %d vs: token(s) (want exactly ' vs: off')" % (t, nflip, nvs))
    # FG5
    evs = [(i, l) for i, l in enumerate(lines) if l.startswith("[R0546] flip core: ")]
    gi = [i for i, l in evs if l.startswith("[R0546] flip core: grant ")]
    si = [i for i, l in evs if l.startswith("[R0546] flip core: started (")]
    ai = [i for i, l in evs if l.startswith("[R0546] flip core: anchored ")]
    wa = [i for i, l in enumerate(lines) if l.startswith("WARNING flip-anchor")]
    if flip and st_idx:
        if len(gi) != 1: v["FG5"].append("%d grant line(s), want 1" % len(gi))
        else:
            ok = lines[gi[0]].startswith("[R0546] flip core: grant ok")
            if ok and len(si) != 1: v["FG5"].append("grant ok and %d started line(s)" % len(si))
            if not ok and (si or ai): v["FG5"].append("grant refused, yet a started or anchored line")
            if si and si[0] < gi[0]: v["FG5"].append("started before the grant")
            if len(ai) > 1: v["FG5"].append("%d anchored lines" % len(ai))
            if ai and si and ai[0] < si[0]: v["FG5"].append("anchored before started")
            if ok and si and not ai:
                if wa: notes.append("FG5: no anchored line; a WARNING flip-anchor stands in its place")
                else: notes.append("FG5: no anchored line in the capture (the anchor takes about 240 ms; a capture cut before the first field after it)")
    elif not flip and (gi or si or ai):
        v["FG5"].append("an image without flip-core=on prints [R0546] flip core lines")
    # FG6, FG7
    mb = [i for i, l in enumerate(lines) if l.startswith("WARNING flip-mbox")]
    if mb: notes.append("FG6: a WARNING flip-mbox line at line %d%s" % (mb[0] + 1, " ends the boot" if mb[-1] >= len(lines) - 2 else ""))
    for w in WARN:
        n = sum(1 for l in lines if l.startswith(w))
        if n > 1: v["FG7"].append("%s printed %d times" % (w, n))
    return v, notes

def verdict(text, name, quiet=False):
    v, notes = check(text, name)
    bad = [k for k in sorted(v) if v[k]]
    if not quiet:
        print("== %s: %s" % (name, "PASS" if not bad else "FAIL"))
        for k in sorted(v): print("  [%s] %s%s" % ("FAIL" if v[k] else "PASS", k, (": " + "; ".join(v[k][:3])) if v[k] else ""))
        for n in notes: print("  [NOTE] " + n)
    return bad

if len(sys.argv) > 1 and sys.argv[1] == "--selftest":
    def status(t, fl, extra=" flip: on n=6 cut=0 mode=unk phi=0 m=1000 fl=%d fp=%d cdrop=0 fdrop=3 frep=4 fskip=0 fmis=0 fage=900/1800 fph=100/9800/19500 fskew=1/2/5/9 frt=150/180/240/260 hrt=300/450 hfail=0 fL=19000 fanc=3 fsync=1 fancbad=0 fstall=0 late=0 early=0 mix=0 hage_ms=400 fstkhw=688"):
        b = extra % (fl, fl) if "%d" in extra else extra
        return "[R0449 KS] t=%ds frame=%d ratio=100 smp=3/3 fifo_empty_drains=0 max_drain_gap_us=9894%s aw: fields=250 tx_stalls=0 throttled=0x00000000 temp_mC=40000" % (t, t * 50, b)
    BAN_F = "=== Aminds IMAGE: r0546-bench-m [layout=default kickstart=yes music=on stages=off smp=on smp-cores=on flip-core=on disk=State of the Art (Spaceballs).adf] ==="
    BOOT = ["[R0546] flip core: grant ok (virt_h=3072)", "[R0546] flip core: started (nbuf=6 cut=0 phi=0 m=1000)", "[R0546] flip core: anchored period_us=19994 r12=12345"]
    ident = "\n".join([BAN_F] + BOOT + [status(5, 240), status(10, 490), status(15, 740)]) + "\n"
    off = "\n".join(["=== Aminds IMAGE: r0543-bench-s [layout=default kickstart=yes music=on stages=off smp=on disk=Wb13_1.adf] ===",
                     status(5, 0, " vs: off"), status(10, 0, " vs: off")]) + "\n"
    bad = 0
    def expect(name, text, rule):
        global bad
        got = verdict(text, name, quiet=True)
        ok = (got == []) if rule is None else (rule in got)
        print("  [%s] selftest: %s %s%s" % ("PASS" if ok else "FAIL", name, "passes" if rule is None else "fails " + rule, "" if ok else " (got %s)" % got)); bad += not ok
    expect("the synthetic flip capture", ident, None)
    expect("the synthetic flip-off capture", off, None)
    expect("a capture ending inside a status line (FG8)", ident[:-40], None)
    expect("a WARNING flip-mbox ending the boot (FG6)", ident + "WARNING flip-mbox: core 0 call after the handover\n", None)
    expect("a refused grant (flip: refused)", "\n".join([BAN_F, "[R0546] flip core: grant refused (virt_h=2048)", status(5, 0, " flip: refused")]) + "\n", None)
    M = [("a missing field (hfail)", ident.replace(" hfail=0", "", 1), "FG4"), ("a reordered field (fdrop before cdrop)", ident.replace("cdrop=0 fdrop=3", "fdrop=3 cdrop=0", 1), "FG4"),
         ("a decreasing counter (fl)", ident.replace("fl=490 fp=490", "fl=100 fp=490", 1), "FG3"), ("a second block", ident.replace(" aw: fields", " flip: refused aw: fields", 1), "FG1"),
         ("cut disagreeing with the banner", ident.replace("cut=0 mode", "cut=1 mode", 1), "FG4"), ("a vs: token beside the block", ident.replace(" aw: fields", " vs: off aw: fields", 1), "FG1"),
         ("a repeated WARNING flip-offset", ident + "WARNING flip-offset: x\nWARNING flip-offset: x\n", "FG7"), ("a status line without the block", ident.replace(" flip: on n=6", " zz: on n=6", 1), "FG1"),
         ("a grant line after started", ident.replace(BOOT[0] + "\n" + BOOT[1], BOOT[1] + "\n" + BOOT[0], 1), "FG5"), ("phi changing", ident.replace("phi=0 m=1000 fl=740", "phi=500 m=1000 fl=740", 1), "FG4"),
         ("n outside {5, 6}", ident.replace("n=6 cut", "n=4 cut", 1), "FG4"), ("a flip block in a flip-off image", off.replace(" vs: off", " flip: refused", 1), "FG2")]
    for name, text, rule in M: expect("mutant '%s'" % name, text, rule)
    # R0582 (A-4, CC-11.1, CC-15.12 row 9): the clean's keys in an r0582 capture
    BAN_82 = BAN_F.replace("r0546-bench-m", "r0582-f", 1)
    K82 = " flip: on n=5 cut=1 mode=unk phi=-6112 m=1000 fl=%d fp=%d cdrop=0 fdrop=3 frep=4 fskip=0 fmis=0 fage=900/1800 fph=100/9800/19500 fcl=%d fcmax=%d fskew=1/2/5/9 frt=150/180/240/260 hrt=300/450 hfail=0 fL=19000 fanc=3 fsync=1 fancbad=0 fstall=0 late=0 early=0 mix=0 hage_ms=400 fstkhw=688"
    BAN_82 = BAN_82.replace("flip-core=on", "flip-core=on flip-cut=on", 1)
    i82 = "\n".join([BAN_82] + [b.replace("nbuf=6 cut=0", "nbuf=5 cut=1") for b in BOOT] + ["[R0582] picture clean: core 2, rule L1, base=0x3e876000, len=1781248, stride=64",
                     status(5, 240, K82 % (240, 240, 2, 600)), status(10, 490, K82 % (490, 490, 9, 610)), status(15, 740, K82 % (740, 740, 12, 580))]) + "\n"
    expect("the synthetic r0582 capture (fcl, fcmax)", i82, None)
    expect("the r0582 capture with one WARNING flip-span", i82 + "WARNING flip-span: a published buffer index outside the grant, no clean run, nothing posted\n", None)
    M82 = [("r0582: fcl dropped", i82.replace(" fcl=9", "", 1), "FG4"), ("r0582: fcl and fcmax reordered", i82.replace("fcl=9 fcmax=610", "fcmax=610 fcl=9", 1), "FG4"),
           ("r0582: fcmax dropped", i82.replace(" fcmax=580", "", 1), "FG4"), ("r0582: fcl decreasing", i82.replace("fcl=12 ", "fcl=1 ", 1), "FG3"),
           ("r0582: a repeated WARNING flip-span", i82 + "WARNING flip-span: x\nWARNING flip-span: x\n", "FG7"),
           ("an r0582 banner without the keys (the old field set)", ident.replace(BAN_F, BAN_F.replace("r0546-bench-m", "r0582-f", 1), 1), "FG4"),
           ("a pre-r0582 banner with the keys", i82.replace("r0582-f", "r0581-f2", 1).replace("flip-cut=on", "", 1).replace(" cut=1", " cut=0"), "FG4")]
    for name, text, rule in M82: expect("mutant '%s'" % name, text, rule)
    print("check_flip_log_grammar selftest: %s" % ("every case as declared" if not bad else "FAILURES"))
    sys.exit(1 if bad else 0)
if len(sys.argv) < 2:
    print("usage: check_flip_log_grammar.sh <capture>... | --selftest"); sys.exit(2)
bad = 0
for p in sys.argv[1:]:
    bad += bool(verdict(open(p, encoding="utf-8", errors="replace").read(), p))
sys.exit(1 if bad else 0)
PY
