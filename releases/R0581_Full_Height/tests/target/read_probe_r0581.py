#!/usr/bin/env python3
"""read_probe_r0581.py - R0581 Gate 0: THE PROBE BOOT'S READER (releases/R0581_Full_Height/docs/gate0/probe_spec.txt sections 4 and 6).

Written before any capture exists, and tested on the PC against the probe's own C code compiled with a scripted firmware
(tests/host/inject_probe_r0581.py; its mutants: tests/host/mutate_read_probe_r0581.sh). Model in force: Opus 5.5.

Usage:  python3 -I read_probe_r0581.py A_LOG [B_LOG]
        A_LOG is read as probe A (image r0581-probe-a), B_LOG as probe B (image r0581-probe-b, config.txt with max_framebuffer_height=1500).
Prints, per log, the seven requests as a table and ONE line "VERDICT <a|b>: <CLASS> - <reason>", then "NEXT: <what to do>".
With two logs, a line "COMPARE: ..." says whether B moved the cap. Exit code: the class's code of the LAST log read (probe_spec.txt 6):
  FIVE 0, FOUR 10, FEWER 11, REFUSED 12, BAD-GRANT 13, GEOMETRY 14, FIVE-UNHONOURED 15, NO-OUTPUT 20, STOPPED-BEFORE 21, INCOMPLETE 22,
  WRONG-IMAGE 23, MALFORMED 24; 2 = usage.
"""
import re
import sys

CODES = {"FIVE": 0, "FOUR": 10, "FEWER": 11, "REFUSED": 12, "BAD-GRANT": 13, "GEOMETRY": 14, "FIVE-UNHONOURED": 15,
         "NO-OUTPUT": 20, "STOPPED-BEFORE": 21, "INCOMPLETE": 22, "WRONG-IMAGE": 23, "MALFORMED": 24}

# probe_spec.txt 3: label, width, height, virtual rows asked
TABLE = [("r0581", 784, 572, 3432), ("mid572", 672, 572, 3432), ("std572", 640, 572, 3432), ("std572r", 640, 572, 1144),
         ("five572", 784, 572, 2860), ("today", 784, 512, 3072), ("again", 784, 572, 3432)]
H = 572            # R0581's frame height (his 1 a: lines 29..314, 572 rows)
W = 784            # the WIDE width (ADR-0058 A5)
NEED = 5           # buffers the flip core needs (ADR-0084 D4.1)
FOUR = 4
TODAY_CAP = 2560   # every grant on record (research 5.3; 96 captures)
B_VALUE = 1500     # probe B's max_framebuffer_height (probe_spec.txt 5)
B_RULE = 2 * B_VALUE
IMAGE = {"a": "r0581-probe-a", "b": "r0581-probe-b"}

BANNER = re.compile(r"=== Aminds IMAGE: (\S+) \[([^\]]*)\] ===")
BOOT = re.compile(r"^\[BOOT\] (.*)$")
BEGIN = re.compile(r"^\[R0581P\] begin fw=0x([0-9A-Fa-f]{8}) arm_mem=(\d+) vc_mem=(\d+) reqs=(\d+)$")
REQ = re.compile(r"^\[R0581P\] req (\d+) (\S+) ask=(\d+)x(\d+) virt=(\d+) init=(\d+) attempt=(\d+) "
                 r"resp=0x([0-9A-Fa-f]{8})/0x([0-9A-Fa-f]{8})/0x([0-9A-Fa-f]{8}) raw=(\d+)x(\d+) raw_virt_h=(\d+) "
                 r"width=(\d+) height=(\d+) pitch=(\d+) base=0x([0-9A-Fa-f]{8}) bufs=(\d+)$")
ECHO = re.compile(r"^\[R0581P\] echo (\d+)((?: y=\d+:(?:\d+|failed))+)$")
ECHO_ITEM = re.compile(r" y=(\d+):(\d+|failed)")
END = "[R0581P] end"


def parse(path):
    raw = open(path, "rb").read()
    text = raw.decode("latin-1").replace("\0", "").replace("\r", "")
    lines = text.split("\n")
    p = {"bytes": len(raw), "nontext": sum(1 for b in raw if not (32 <= b < 127 or b in (9, 10, 13))), "banner": None,
         "boot": None, "begin": None, "reqs": {}, "echo": {}, "end": False, "malformed": [], "order": []}
    for ln in lines:
        ln = ln.rstrip()
        m = BANNER.search(ln)
        if m and p["banner"] is None:
            p["banner"] = (m.group(1), m.group(2))
            continue
        m = BOOT.match(ln)
        if m:
            p["boot"] = m.group(1)
            continue
        if not ln.startswith("[R0581P]"):
            continue
        if ln == END:
            p["end"] = True
            p["order"].append("end")
            continue
        m = BEGIN.match(ln)
        if m:
            p["begin"] = {"fw": m.group(1).lower(), "arm": int(m.group(2)), "vc": int(m.group(3)), "reqs": int(m.group(4))}
            p["order"].append("begin")
            continue
        m = REQ.match(ln)
        if m:
            g = m.groups()
            r = {"k": int(g[0]), "label": g[1], "w": int(g[2]), "h": int(g[3]), "virt": int(g[4]), "init": int(g[5]), "attempt": int(g[6]),
                 "resp": (g[7], g[8], g[9]), "rw": int(g[10]), "rh": int(g[11]), "rv": int(g[12]), "width": int(g[13]), "height": int(g[14]),
                 "pitch": int(g[15]), "base": g[16], "bufs": int(g[17])}
            p["reqs"][r["k"]] = r
            p["order"].append(("req", r["k"]))
            continue
        m = ECHO.match(ln)
        if m:
            p["echo"][int(m.group(1))] = [(int(y), (None if e == "failed" else int(e))) for y, e in ECHO_ITEM.findall(m.group(2))]
            p["order"].append(("echo", int(m.group(1))))
            continue
        p["malformed"].append(ln)
    return p


def check_grammar(p):
    """the spec's table and arithmetic; a line out of it is MALFORMED (a wrong image or a corrupted capture)"""
    why = []
    if p["begin"] is not None and p["begin"]["reqs"] != len(TABLE):
        why.append("begin says reqs=%d, the spec has %d" % (p["begin"]["reqs"], len(TABLE)))
    for k, r in sorted(p["reqs"].items()):
        if not 1 <= k <= len(TABLE):
            why.append("req %d is not a row of the spec" % k)
            continue
        lab, w, h, v = TABLE[k - 1]
        if (r["label"], r["w"], r["h"], r["virt"]) != (lab, w, h, v):
            why.append("req %d is %s %dx%d virt=%d, the spec's row is %s %dx%d virt=%d" % (k, r["label"], r["w"], r["h"], r["virt"], lab, w, h, v))
        if r["bufs"] != (r["rv"] // r["rh"] if r["rh"] else 0):
            why.append("req %d: bufs=%d is not raw_virt_h / raw height" % (k, r["bufs"]))
        if r["init"] not in (0, 2, 3, 4):
            why.append("req %d: init=%d is not a code am_fb_rpi4_init returns" % (k, r["init"]))
        if r["init"] == 0 and r["rh"] != 0 and k not in p["echo"] and (p["end"] or (k + 1) in p["reqs"]):
            why.append("req %d: taken, but its echo line is missing" % k)
        if k in p["echo"]:
            ys = [y for y, _ in p["echo"][k]]
            last = min(r["bufs"], 6)
            if r["init"] != 0 or ys != [j * r["rh"] for j in range(last + 1)]:
                why.append("req %d: the echo line's offsets are not 0..%d x %d" % (k, last, r["rh"]))
    seen = [x[1] for x in p["order"] if isinstance(x, tuple) and x[0] == "req"]
    if seen != sorted(seen) or len(seen) != len(set(seen)) or seen != list(range(1, len(seen) + 1)):
        why.append("the requests are not printed in order 1..n once each: %s" % seen)
    if p["end"] and len(p["reqs"]) != len(TABLE):
        why.append("end printed after %d of %d requests" % (len(p["reqs"]), len(TABLE)))
    for ln in p["malformed"]:
        why.append("unparsed line: %r" % ln[:120])
    return why


def classify_p1(p):
    r = p["reqs"].get(1)
    if r is None:
        return None, "no request line"
    if r["init"] == 2:
        return "REFUSED", "784 x 572 with 3,432 rows refused in both shapes (resp %s)" % "/".join("0x" + x for x in r["resp"])
    if r["init"] in (3, 4):
        return "BAD-GRANT", "init=%d (%s)" % (r["init"], "an implausible answer: base or pitch 0" if r["init"] == 3 else "a base outside the uncached alias")
    if (r["rw"], r["rh"]) != (W, H):
        return "GEOMETRY", "granted %d x %d for 784 x 572 (raw_virt_h=%d)" % (r["rw"], r["rh"], r["rv"])
    n = r["bufs"]
    if n >= NEED:
        e = dict(p["echo"].get(1, []))
        bad = [(j * H, e.get(j * H)) for j in range(NEED) if e.get(j * H) != j * H]
        if bad:
            return "FIVE-UNHONOURED", "virt_h=%d (%d buffers) but offset(s) %s echoed %s" % (
                r["rv"], n, ",".join(str(y) for y, _ in bad), ",".join("failed" if x is None else str(x) for _, x in bad))
        return "FIVE", "virt_h=%d for 784 x 572: %d buffers, offsets 0..%d echoed exactly" % (r["rv"], n, (NEED - 1) * H)
    if n == FOUR:
        return "FOUR", "virt_h=%d for 784 x 572: 4 buffers" % r["rv"]
    return "FEWER", "virt_h=%d for 784 x 572: %d buffers%s" % (r["rv"], n, " (a readback of 0)" if r["rv"] == 0 else "")


def read(path, which):
    p = parse(path)
    out = []
    if p["banner"] is None and p["begin"] is None and not p["reqs"]:
        share = (100.0 * p["nontext"] / p["bytes"]) if p["bytes"] else 0.0
        return p, "NO-OUTPUT", "%d bytes, %.0f %% not text%s" % (p["bytes"], share, " (noise: the baud rate or the wiring)" if p["nontext"] else ""), out
    if p["banner"] is None:
        return p, "WRONG-IMAGE", "probe lines but no banner: the capture cannot be attributed to an image (R0460's rule)", out
    name, cfg = p["banner"]
    if name != IMAGE[which] or "fb-probe=on" not in cfg.split():
        return p, "WRONG-IMAGE", "banner %s [%s], expected %s with fb-probe=on" % (name, cfg, IMAGE[which]), out
    why = check_grammar(p)
    if why:
        return p, "MALFORMED", "; ".join(why[:3]), out
    if p["begin"] is None:
        return p, "STOPPED-BEFORE", "the banner, no probe line; the last marker: [BOOT] %s" % (p["boot"] or "(none)"), out
    for k in sorted(p["reqs"]):
        r = p["reqs"][k]
        e = p["echo"].get(k)
        out.append("  P%d %-8s ask %3dx%3d virt %4d | init %d att %d | granted %3dx%3d virt_h %4d pitch %4d bufs %d | echo %s" % (
            k, r["label"], r["w"], r["h"], r["virt"], r["init"], r["attempt"], r["rw"], r["rh"], r["rv"], r["pitch"], r["bufs"],
            "-" if e is None else " ".join("%d:%s" % (y, "failed" if x is None else x) for y, x in e)))
    c1, why1 = classify_p1(p)
    if not p["end"]:
        last = max(p["reqs"]) if p["reqs"] else 0
        tail = "the last request printed: P%d" % last if last else "no request printed"
        return p, "INCOMPLETE", "begin, no end; %s; P1 %s" % (tail, ("reads %s (%s)" % (c1, why1)) if c1 else "not printed"), out
    return p, c1, why1, out


def info(p, which, cls):
    s = []
    r6 = p["reqs"].get(6)
    if r6 is not None and r6["init"] == 0:
        s.append("P6 (today's request, 784 x 512, 3,072 asked): virt_h=%d - %s" % (
            r6["rv"], "as the 96 captures (2,560)" if r6["rv"] == TODAY_CAP else "NOT the 96 captures' 2,560"))
    r1, r7 = p["reqs"].get(1), p["reqs"].get(7)
    if r1 is not None and r7 is not None and (r1["init"], r1["rv"]) != (r7["init"], r7["rv"]):
        s.append("P7 (P1 repeated) differs from P1: init %d/%d, virt_h %d/%d - the grant depends on the order" % (r1["init"], r7["init"], r1["rv"], r7["rv"]))
    if which == "b" and r1 is not None and r1["init"] == 0:
        s.append("B: P1 virt_h=%d - %s" % (r1["rv"], "the rule's fingerprint, 2 x max_framebuffer_height = %d" % B_RULE if r1["rv"] == B_RULE
                                            else "not 2 x 1500 = %d" % B_RULE))
    return s


NEXT_A = {"FIVE": "B is not needed: five buffers at 572 rows; R0581 goes on to Gate 1 (his 1 a, 572 rows)",
          "FOUR": "boot B (max_framebuffer_height=1500), the run sheet's row 2",
          "FEWER": "boot B (max_framebuffer_height=1500), the run sheet's row 2"}


def main(argv):
    if len(argv) not in (2, 3):
        sys.stderr.write(__doc__)
        return 2
    results = {}
    code = 2
    for which, path in zip("ab", argv[1:]):
        p, cls, why, table = read(path, which)
        print("=== probe %s: %s" % (which.upper(), path))
        for ln in table:
            print(ln)
        for ln in info(p, which, cls):
            print("  INFO " + ln)
        print("VERDICT %s: %s - %s" % (which, cls, why))
        results[which] = (p, cls)
        code = CODES[cls]
    ca = results["a"][1]
    if "b" not in results:
        print("NEXT: " + NEXT_A.get(ca, "send the capture (and the board's state: TV, cable, card); B is not booted"))
    else:
        pa, pb = results["a"][0], results["b"][0]
        cb = results["b"][1]
        ra, rb = pa["reqs"].get(1), pb["reqs"].get(1)
        if ra is None or rb is None or ra["init"] != 0 or rb["init"] != 0:
            print("COMPARE: no comparison - P1 not taken in %s" % ("A" if (ra is None or ra["init"] != 0) else "B"))
        elif rb["rv"] > ra["rv"]:
            print("COMPARE: B moved the cap: P1 virt_h %d (A) -> %d (B)%s" % (ra["rv"], rb["rv"], "; the 2 x max_framebuffer_height rule" if rb["rv"] == B_RULE else ""))
        elif rb["rv"] == ra["rv"]:
            print("COMPARE: B did not move the cap: P1 virt_h %d in both" % ra["rv"])
        else:
            print("COMPARE: B LOWERED the cap: P1 virt_h %d (A) -> %d (B)" % (ra["rv"], rb["rv"]))
        if ca == "FIVE":
            print("NEXT: A read FIVE: B was not needed (both read; A decides)")
        elif cb == "FIVE":
            print("NEXT: with the line max_framebuffer_height=1500 the frame has five buffers: whether R0581 ships the line is his question")
        elif cb in ("FOUR", "FEWER"):
            print("NEXT: his 3 a - the picture stays at 256 lines and the question goes back to him")
        else:
            print("NEXT: B read %s: never ship the line; A's reading stands; send both captures" % cb)
    return code


if __name__ == "__main__":
    sys.exit(main(sys.argv))
