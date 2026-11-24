#!/usr/bin/env python3
"""read_s2.py - R0568 Gate 3, the reader of sitting S2 (spec revision 5, section 8; ADR-0090 D15; AT-10). Model in force: Opus 5.5.

Usage: python3 -I -B read_s2.py <capture> --demo si|no [--s1 <S1 capture>] [--s1-reader <read_s1.py>] [--cck SAME|DIFFERS]
       python3 -I -B read_s2.py --selftest
Reads the capture (r0568_s2_usbhost.log; CR and NUL stripped) and prints one line per row,
    <row> <PASS|FAIL|CONFIRMED|REFUTED|NOT-REACHED|INFO> <meaning, with the values>
then "S2 VERDICT PASS" (exit 0), "S2 VERDICT FAIL (<rows>)" (1), "S2 VERDICT INVALID (<reason>)" (3) or "S2 VERDICT VOID (...)" (4);
a malformed capture prints "S2 VERDICT INVALID (malformed at line <n>)" and exits 2 (R0567's C-11 form).
The rows, their PASS rules and the V table are spec section 8's, as written; the grammar of every [USBH] line is section 7's.
Readings recorded where the spec leaves a choice: a "device" of T2-T6 is a VID:PID (its slots across replugs summed); "alive at once" is a
moment where three HID devices hold slots; the first status line after the up record is the first status line that FOLLOWS the up
record's line in the capture; rule L is releases/R0558_Spooky_Core0/tests/target/rule_l_reader.py's own reading, imported by path.
V (the stacked case) runs only with --s1: the given reader is run on the --s1 capture; the stacked case did not arise at R0568 (A1.7
I-6), so the S2 run sheet passes no --s1, and V prints nothing.
"""
import os, re, subprocess, sys, tempfile

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.abspath(os.path.join(HERE, "../../../.."))
RULE_L = os.path.join(ROOT, "releases/R0558_Spooky_Core0/tests/target/rule_l_reader.py")
H8 = r"0x[0-9a-f]{8}"
STATUS = re.compile(r"^\[R0449 KS\] t=(\d+)s ")
USB = re.compile(r" usb: (?:(torn)|st=(start|run|dead|none) dev=(\d+) hub=(\d+) ev=(\d+) cmd=(\d+) err=(\d+) lost=(\d+) late=(\d+) polls=(\d+) "
                 r"ttq=(\d+) stk=(\d+) x=(-|\d+:\d+(?:,\d+:\d+)*))(?= |$)")
SPD = r"(?:ls|fs|hs)"
PORT = r"(?:root=\d+|hub=\d+\.\d+)"
REC = {
    "psi": r"psic=(?P<psic>\d+) d=(?P<d>%s(?:,%s)*) past=(?P<past>%s|-) hs=(?P<hs>\d+|-) fs=(?P<fs>\d+|-) ls=(?P<ls>\d+|-) at=(?P<at>10|14|-)" % (H8, H8, H8),
    "up": r"hciver=0x[0-9a-f]{4} slots=\d+ ports=\d+ csz=[01] spb=\d+ ppc=[01] usb2=\d+-\d+ stype=\d+ psic=\d+ iman=(?P<iman>%s) usbsts=(?P<usbsts>%s) w50=(?P<w50>%s)" % (H8, H8, H8),
    "up2": r"dma=%s" % H8,
    "addr": r"slot=(?P<slot>\d+) addr=(?P<addr>\d+) speed=(?P<speed>%s) sctx=(?P<sctx>\d+) port=(?P<port>%s)" % (SPD, PORT),
    "port": r"(?P<port>%s) ev=(?P<ev>connect|disconnect|reset|enable|oc|debounce) speed=(?P<speed>ls|fs|hs|ss|-) st=0x[0-9a-f]{4} ch=0x[0-9a-f]{4}" % PORT,
    "dev": r"slot=(?P<slot>\d+) id=\d+ addr=(?P<addr>\d+) speed=(?P<speed>%s) root=\d+ route=(?P<route>0x[0-9a-f]{5}) parent=(?P<parent>\d+\.\d+|-) "
           r"vid=(?P<vid>0x[0-9a-f]{4}) pid=(?P<pid>0x[0-9a-f]{4}) bcd=0x[0-9a-f]{4} cls=(?P<cls>\d+/\d+/\d+) mps0=\d+ cfg=\d+ len=\d+" % SPD,
    "if": r"slot=(?P<slot>\d+) if=\d+ cls=(?P<cls>\d+/\d+/\d+) ep=0x[0-9a-f]{2} mps=\d+ bint=(?P<bint>\d+) ival=\d+ ring=(?:A|B|-) ce=\d+",
    "hub": r"slot=(?P<slot>\d+) nports=(?P<nports>\d+) chars=(?P<chars>0x[0-9a-f]{4}) ttt=\d+ p2pg_ms=(?P<p2pg>\d+) proto=\d+ ival=\d+ cfg_cc=(?P<cfg>\d+) ce_cc=(?P<ce>\d+)",
    "hid": r"slot=(?P<slot>\d+) if=\d+ (?:rdlen=(?P<rdlen>\d+) rdsum=%s|rd=(?P<rd>dropped|stall|skip))" % H8,
    "gone": r"slot=(?P<slot>\d+) reason=(?P<reason>detach|abandon|parent) xfer=(?P<xfer>\d+)",
    "err": r"slot=(?P<slot>\d+|-) step=(?P<step>E\d+|H\d+|X) cc=(?P<cc>\d+) try=(?P<try>\d+) act=(?P<act>retry|abandon|reset|disarm|stall)",
    "note": r"what=(?P<what>ttq|debounce|late|erf|ss|psic|deep|port16|cfglong|if3|speed|psi14) n=(?P<n>\d+)",
    "dead": r"why=(?P<why>[a-z0-9]+) rs=(?:done|skipped) hch=(?:0|1|unreadable|-)",
}
REC_RE = {k: re.compile(r"^\[USBH\] %s t=(?P<t>\d+) %s #(?P<seq>\d+)$" % (k, v)) for k, v in REC.items()}
BOOT = [  # (rank, regex): spec 7.1's order
    (1, r"boot rc pre swinit=%s t_us=\d+" % H8),
    (2, r"boot rc reset swinit=%s hdbg=(?:%s|none) ok=[01]" % (H8, H8)),
    (3, r"boot rc released rev=%s status=%s hdbg=%s miscctl=%s id=%s class=%s hdr=%s t_us=\d+" % ((H8,) * 7)),
    (4, r"boot rc cfg( \w+=\S+)+"),
    (5, r"boot link=(?:up|down) t_us=\d+ speed=\d+ width=\d+"),
    (6, r"boot rc ssc( \w+=\S+)+"),
    (7, r"boot rc bridge( \w+=\S+)+"),
    (8, r"boot dev id=%s w50pre=%s t_us=\d+" % (H8, H8)),
    (9, r"boot notify form=[AB] code=%s tagw=%s id=(?:%s|none) w50=(?:%s|none) cmd=(?:%s|none) evidence=[01] pre=[01] link=(?:up|down|bounced) rc=(?:same|diff:[a-z0-9,]+)" % ((H8,) * 5)),
    (10, r"boot bar0 cmd0=%s/%s pcie=(?:%s|-) size=(?:%s|-) cmd=(?:%s|-)" % ((H8,) * 5)),
    (11, r"boot FAIL B\d reason=[a-z0-9 ]+ t_us=\d+"),
    (12, r"boot disable cmd=%s why=(?:dead|start2|fault|stalled)" % H8),
    (12, r"boot disable pending why=(?:dead|start2|fault|stalled) link=down"),
    (13, r"boot start=[12]"),
]
BOOT_RE = [(r, re.compile(r"^\[USBH\] %s$" % x)) for r, x in BOOT]
MARK = re.compile(r"^\[USBH\] > \S.*$")
LOST = re.compile(r"^\[USBH\] lost n=(\d+)$")


class Malformed(Exception):
    pass


def parse(lines):
    C = {"banners": [], "status": [], "recs": [], "boot": [], "usbh_last": None, "fatal": False, "warn": [], "lost": [], "lines": lines}
    rank, started = 0, False
    for n, l in enumerate(lines, 1):
        if l.startswith("=== Aminds IMAGE"): C["banners"].append(l)
        if "[SMP] FATAL" in l: C["fatal"] = True
        for w in re.findall(r"WARNING (?:flip[-\w]*|smp: core 3)[^\n]{0,40}", l): C["warn"].append(w)
        m = STATUS.match(l)
        if m:
            u = USB.search(l)
            rat = re.search(r" ratio=(\d+) ", l)
            st = {"t": int(m.group(1)), "line": n, "ratio": rat.group(1) if rat else None, "usb": None, "torn": False}
            if u:
                if u.group(1): st["torn"] = True
                else:
                    st["usb"] = {"st": u.group(2), "dev": int(u.group(3)), "polls": int(u.group(10)), "stk": int(u.group(12)),
                                 "x": {} if u.group(13) == "-" else {int(a): int(b) for a, b in (p.split(":") for p in u.group(13).split(","))}}
            C["status"].append(st)
            continue
        if not l.startswith("[USBH] "):
            continue
        C["usbh_last"] = l
        if MARK.match(l): continue
        m = LOST.match(l)
        if m: C["lost"].append((n, int(m.group(1)))); continue
        k = next((r for r, rx in BOOT_RE if rx.match(l)), None)
        if k is not None:
            if not started:
                if k < rank and not (k == 9 and rank == 9) and not (k == 12 and rank >= 11): raise Malformed(n)
                rank = max(rank, k)
                if k == 13: started = True
            elif k != 12: raise Malformed(n)
            C["boot"].append((n, k, l))
            continue
        typ = l.split(" ")[1] if len(l.split(" ")) > 1 else ""
        rx = REC_RE.get(typ)
        mm = rx.match(l) if rx else None
        if not mm or not started: raise Malformed(n)
        d = mm.groupdict(); d["type"] = typ; d["line"] = n; d["t"] = int(d["t"]); d["seq"] = int(d["seq"])
        C["recs"].append(d)
    return C


def g1(C):
    bad = []
    seqs = [r["seq"] for r in C["recs"]]
    lost = max([n for _, n in C["lost"]] or [0])
    gaps = 0
    for a, b in zip(seqs, seqs[1:]):
        if b <= a: bad.append("record seq %d after %d" % (b, a)); break
        gaps += b - a - 1
    if seqs and seqs[0] > 1: gaps += seqs[0] - 1
    if gaps > lost: bad.append("%d records missing, %d explained by lost lines" % (gaps, lost))
    for st in C["status"][1:]:
        if st["usb"] is None and not st["torn"]: bad.append("the status line at t=%d carries no usb: field" % st["t"]); break
    types = [r["type"] for r in C["recs"]]
    if "psi" in types:
        i = types.index("psi")
        after = types[i + 1:]
        if not ("up" in after or any(r["type"] == "dead" and r["why"] == "psic" for r in C["recs"][i + 1:])): bad.append("the psi record precedes neither up nor dead why=psic")
    seen_addr = set()
    for r in C["recs"]:
        if r["type"] == "addr": seen_addr.add(r["slot"])
        if r["type"] == "gone": seen_addr.discard(r["slot"])
        if r["type"] == "dev" and r["slot"] not in seen_addr: bad.append("a dev record for slot %s without its addr record" % r["slot"]); break
    return bad


def devices(C):
    """the device instances, in order: one per dev record, until its slot's gone record"""
    inst, cur = [], {}
    for r in C["recs"]:
        if r["type"] == "dev":
            d = {"slot": r["slot"], "vid": r["vid"], "pid": r["pid"], "id": "%s:%s" % (r["vid"][2:], r["pid"][2:]), "cls": r["cls"],
                 "speed": r["speed"], "parent": r["parent"], "route": int(r["route"], 16), "t0": r["t"], "t1": None, "gone": None,
                 "xfer": None, "ifs": [], "line": r["line"], "hid": None}
            inst.append(d); cur[r["slot"]] = d
        elif r["type"] == "if" and r["slot"] in cur: cur[r["slot"]]["ifs"].append(r["cls"])
        elif r["type"] == "hid":
            for d in reversed(inst):
                if d["slot"] == r["slot"] and d["gone"] is None: d["hid"] = r["rd"] or ("rdlen=%s" % r["rdlen"]); break
            else:
                C.setdefault("hid_orphan", []).append(r)
        elif r["type"] == "gone" and r["slot"] in cur:
            d = cur.pop(r["slot"]); d["gone"] = r["reason"]; d["t1"] = r["t"]; d["xfer"] = int(r["xfer"]); d["gline"] = r["line"]
    return inst


def read(C, demo, cck, s1=None, s1_reader=None):
    R = []   # (row, status, text)
    def row(k, s, t=""): R.append((k, s, t))
    st = C["status"]; recs = C["recs"]
    last_t = st[-1]["t"] if st else 0
    # B1, B2
    w = [x for x in C["warn"]]
    row("B1", "FAIL" if C["fatal"] or w else "PASS", "[SMP] FATAL" if C["fatal"] else ("; ".join(w[:2]) if w else "no FATAL, no core-3 fault, no flip WARNING"))
    ok2 = bool(st) and last_t >= 120 and all(s["ratio"] for s in st)
    row("B2", "PASS" if ok2 else "FAIL", "status lines through t=%ds, ratio in each: %s" % (last_t, "yes" if all(s["ratio"] for s in st) else "no"))
    # P1
    bl = [l for _, _, l in C["boot"]]
    nt = [l for l in bl if l.startswith("[USBH] boot notify")]
    p1 = (any(l.startswith("[USBH] boot link=up") for l in bl) and any("boot dev id=0x34831106" in l for l in bl)
          and nt and "evidence=1" in nt[-1] and "[USBH] boot start=1" in bl)
    row("P1", "PASS" if p1 else "FAIL", "link=up, id=0x34831106, evidence=1, start=1" if p1 else "the boot lines: %s" % (bl[-1] if bl else "none"))
    # C1, C2, C3
    up = next((r for r in recs if r["type"] == "up"), None)
    dead = [r for r in recs if r["type"] == "dead"]
    after = [s for s in st if up and s["line"] > up["line"]]
    c1 = up is not None and not dead and after and all(s["usb"] and s["usb"]["st"] == "run" for s in after)
    row("C1", "PASS" if c1 else "FAIL", "the up record; st=run to the last line; no dead" if c1 else
        ("dead why=%s" % dead[0]["why"] if dead else ("no up record" if up is None else "st is not run on every status line after up")))
    runs = [s for s in st if s["usb"] and s["usb"]["st"] == "run"]
    c2bad = [(a["t"], b["t"]) for a, b in zip(st, st[1:]) if a["usb"] and b["usb"] and a["usb"]["st"] == "run" and b["usb"]["st"] == "run"
             and b["usb"]["polls"] <= a["usb"]["polls"]]
    pps = (runs[-1]["usb"]["polls"] - runs[0]["usb"]["polls"]) / max(1, runs[-1]["t"] - runs[0]["t"]) if len(runs) > 1 else 0
    row("C2", "PASS" if runs and not c2bad else "FAIL", ("polls grow in every st=run window (%.0f polls per Amiga second, 13,184 expected)" % pps)
        if runs and not c2bad else ("no st=run window" if not runs else "polls did not grow between t=%d and t=%d" % c2bad[0]))
    stk = [s["usb"]["stk"] for s in st if s["usb"]]
    row("C3", "PASS" if stk and stk[-1] <= 4096 else "FAIL", "stk=%s at the last status line (<= 4,096)" % (stk[-1] if stk else "-"))
    # the tree
    inst = devices(C)
    hubs = [d for d in inst if d["cls"].startswith("9/") or any(i.startswith("9/") for i in d["ifs"])]
    hub = next((d for d in hubs if d["parent"] == "-" and d["speed"] == "hs"), None)
    hubrec = next((r for r in recs if r["type"] == "hub" and hub and r["slot"] == hub["slot"]), None)
    row("T1", "PASS" if hub and hubrec and hubrec["ce"] == "1" else "FAIL",
        "the internal hub: slot %s %s:%s, hub record ce_cc=%s" % (hub["slot"], hub["vid"], hub["pid"], hubrec["ce"]) if hub and hubrec else "no HS hub on a root port with its hub record")
    hid = [d for d in inst if any(i.startswith("3/") for i in d["ifs"]) and hub and d["parent"].split(".")[0] == hub["slot"]
           and d["route"] == int(d["parent"].split(".")[1])]
    end_t = 10 ** 12
    best = 0
    for d in hid:
        t = d["t0"]
        alive = {x["id"] for x in hid if x["t0"] <= t and (x["t1"] is None or x["t1"] > t)}
        best = max(best, len(alive))
    ids = []
    for d in hid:
        if d["id"] not in ids: ids.append(d["id"])
    def name(i):
        ii = [d for d in hid if d["id"] == i]
        f = [c for d in ii for c in d["ifs"]]
        if i == "0079:181c": return "joystick"
        if "3/1/1" in f: return "keyboard"
        if "3/1/2" in f: return "mouse"
        return None
    names = {i: name(i) for i in ids}
    rest = [i for i in ids if names[i] is None]
    if "joystick" not in names.values() and rest: names[rest[0]] = "joystick"
    for i in ids:
        if names[i] is None: names[i] = "device %s" % i
    row("T2", "PASS" if best >= 3 else "FAIL", ("three HID devices behind the hub at once: %s" % ", ".join("%s=%s" % (names[i], i) for i in ids[:4]))
        if best >= 3 else "fewer than three HID devices behind the hub at once (%d)" % best)
    lastx = next((s["usb"]["x"] for s in reversed(st) if s["usb"]), {})
    def count(i, since=None):
        n = 0
        for d in hid:
            if d["id"] != i or (since is not None and d["line"] < since): continue
            n += d["xfer"] if d["gone"] is not None else lastx.get(int(d["slot"]), 0)
        return n
    three = [i for i in ids][:3] if len(ids) >= 3 else ids
    zero = [names[i] for i in three if count(i) == 0]
    row("T3", "PASS" if len(three) >= 3 and not zero else "FAIL", ("reports: %s" % ", ".join("%s %d" % (names[i], count(i)) for i in three))
        if len(three) >= 3 and not zero else ("no reports from %s" % ", ".join(zero) if zero else "fewer than three devices"))
    joy = next((i for i in ids if names[i] == "joystick"), None)
    jg = next((d for d in hid if d["id"] == joy and d["gone"] == "detach" and d["t1"] > 20000), None)
    row("T4", "PASS" if jg else "FAIL", ("the joystick (%s) unplugged at t=%d ms" % (joy, jg["t1"])) if jg else "no gone reason=detach for the joystick at t > 20 s")
    re_ = next((d for d in hid if jg and d["id"] == joy and d["line"] > jg["gline"]), None)
    rn = count(joy, since=re_["line"]) if re_ else 0
    row("T5", "PASS" if re_ and rn > 0 else "FAIL", ("replugged: slot %s, %d reports after" % (re_["slot"], rn)) if re_ and rn > 0 else
        ("no new enumeration of the joystick after its unplug" if not re_ else "the replugged joystick sent no report"))
    ab = [names[d["id"]] for d in hid if d["id"] in three and d["gone"] == "abandon"]
    row("T6", "PASS" if not ab else "FAIL", "none of the three abandoned" if not ab else "abandoned: %s" % ", ".join(ab))
    # U7
    jd = [d for d in inst if d["id"] == "0079:181c"]
    hr = [d["hid"] for d in jd if d["hid"]] + [("rd=" + r["rd"]) if r["rd"] else "rdlen=%s" % r["rdlen"] for r in C.get("hid_orphan", [])]
    dropped = any(r["type"] == "hid" and r["rd"] == "dropped" for r in recs)
    if not jd and not dropped: row("U7", "NOT-REACHED", "no Competition Pro (0079:181C) in the capture")
    elif dropped: row("U7", "INFO", "dropped after report descriptor (U7: as on the Pico)")
    else: row("U7", "INFO", "answers its report descriptor on the VL805 (%s)" % (hr[0] if hr else "rdlen=?"))
    # L
    lr = None
    try:
        sys.path.insert(0, os.path.dirname(RULE_L)); import rule_l_reader as RL
        lr = RL.read(C["lines"])
    except Exception as e:
        lr = None
    badl = [(r[0], r[5]) for r in (lr or []) if r[5]]
    if cck == "DIFFERS": row("L", "PASS" if lr and not badl else "FAIL", "rule L (a criterion: --cck DIFFERS): %s" % ("holds in %d windows" % len(lr) if lr and not badl else "fails at t=%s" % (badl[0][0] if badl else "-")))
    else: row("L", "INFO", "rule L (information, R-USB-RULEL-S2): %s" % ("holds in %d windows" % len(lr) if lr and not badl else ("fails at t=%d: %s" % (badl[0][0], badl[0][1][0]) if badl else "no windows")))
    row("D", "PASS" if demo == "si" else "FAIL", "demo come sempre: %s" % demo if demo == "si" else "demo (core 3 disturbed the machine)")
    # INFO rows
    m = re.search(r" cmd=(0x[0-9a-f]{8}|none)", nt[-1]) if nt else None
    if m and m.group(1) != "none": row("CMDN", "INFO", "the notify's cmd=%s, bits 1-2 = %d%d" % (m.group(1), int(m.group(1), 16) >> 1 & 1, int(m.group(1), 16) >> 2 & 1))
    else: row("CMDN", "INFO", "not applicable (cmd=none)")
    b0 = next((l for l in bl if l.startswith("[USBH] boot bar0")), None)
    m = re.search(r"cmd0=0x[0-9a-f]{8}/(0x[0-9a-f]{8})", b0) if b0 else None
    row("CMD0", "INFO", ("the pre-sizing readback %s, bits 1-2 = %d%d" % (m.group(1), int(m.group(1), 16) >> 1 & 1, int(m.group(1), 16) >> 2 & 1)) if m else "no bar0 line")
    psi = next((r for r in recs if r["type"] == "psi"), None)
    row("PSI", "INFO", ("psic=%s d=%s past=%s hs=%s fs=%s ls=%s at=%s" % (psi["psic"], psi["d"], psi["past"], psi["hs"], psi["fs"], psi["ls"], psi["at"])) if psi else "absent (PSIC = 0)")
    # H18-H31 (ADR-0090's register, the S2 check column)
    if hub and hubrec: row("H18", "CONFIRMED" if hubrec["nports"] == "4" and hub["cls"].split("/")[2] in ("1", "2") else "REFUTED",
                           "the hub: cls %s, nports %s, hs on root port 1" % (hub["cls"], hubrec["nports"]))
    else: row("H18", "NOT-REACHED", "")
    row("H19", "INFO", "wHubCharacteristics %s, bPwrOn2PwrGood %s ms" % (hubrec["chars"], hubrec["p2pg"]) if hubrec else "no hub record")
    addrd = [r for r in recs if r["type"] == "addr" and r["port"].startswith("hub=")]
    lsfs = [r for r in recs if r["type"] == "port" and r["ev"] == "reset" and r["port"].startswith("hub=") and r["speed"] in ("ls", "fs")]
    lsfs_addr = [r for r in addrd if r["speed"] in ("ls", "fs")]
    e6 = [r for r in recs if r["type"] == "err" and r["step"] == "E6" and r["try"] == "2" and r["act"] == "abandon"]
    hub_addr = hub is not None and any(r["type"] == "addr" and hub and r["slot"] == hub["slot"] for r in recs)
    sig = lsfs and not lsfs_addr and e6 and any(r["type"] == "gone" and r["reason"] == "abandon" for r in recs) and hub_addr and hubrec
    if sig:
        row("H20", "INFO", "H20/H31 NOT SEPARABLE: the VL805 refusing the convention (H31), not routing by the Route String (H20), the TT path (H23) or the TT parent fields (D10.5): one observation, no separator")
    elif not lsfs and not addrd: row("H20", "NOT-REACHED", "")
    else:
        okd = all(any(d["slot"] == a["slot"] for d in inst) for a in addrd)
        row("H20", "CONFIRMED" if okd and addrd else "REFUTED", "%d devices behind the hub addressed, %d with descriptors read" % (len(addrd), sum(1 for d in inst if d["parent"] != "-")))
    row("H21", ("CONFIRMED" if hubrec["cfg"] == "1" and any(r["type"] == "port" and r["port"].startswith("hub=") for r in recs) else "REFUTED") if hubrec else "NOT-REACHED",
        ("cfg_cc=%s, the status endpoint completed" % hubrec["cfg"]) if hubrec else "")
    plan = {"keyboard": "1", "mouse": "2", "joystick": "3"}
    ports = {names[d["id"]]: d["parent"].split(".")[1] for d in hid if d["line"] <= (jg["line"] if jg else 10 ** 9)}
    rp = re_["parent"].split(".")[1] if re_ else None
    if len(ports) >= 3:
        conf = all(ports.get(k) == v for k, v in plan.items()) and rp == "4"
        row("H22", "CONFIRMED" if conf else "REFUTED", "ports %s; the replug on %s (plan: keyboard 1, mouse 2, joystick 3, replug 4)" % (ports, rp))
    else: row("H22", "NOT-REACHED", "")
    cnt = {names[i]: count(i) for i in three}
    row("H23", ("CONFIRMED" if cnt and all(v > 0 for v in cnt.values()) else "REFUTED") if cnt else "NOT-REACHED", "per-device counts %s" % cnt if cnt else "")
    if jd: row("H24", "CONFIRMED", "the Competition Pro enumerates (%s); %s" % (jd[0]["slot"], "dropped at its report descriptor" if dropped else "answers it"))
    else: row("H24", "NOT-REACHED", "")
    hif = next((r for r in recs if r["type"] == "if" and hub and r["slot"] == hub["slot"]), None)
    row("H25", ("CONFIRMED" if int(hif["bint"]) in range(12, 17) or hif["bint"] == "255" else "REFUTED") if hif else "NOT-REACHED", "bInterval %s" % hif["bint"] if hif else "")
    addrs = [r for r in recs if r["type"] == "addr"]
    row("H26", ("CONFIRMED" if all(int(a["addr"]) != 0 for a in addrs) and inst else "REFUTED") if addrs else "NOT-REACHED", "%d addresses, %d device records" % (len(addrs), len(inst)))
    ttq = [s["usb"] for s in st if s["usb"]]
    row("H27", "INFO", "w50=%s; babble %d, split errors %d; TT-quirk bound reached %s" % (up["w50"] if up else "-", sum(1 for r in recs if r["type"] == "err" and r["cc"] == "3"),
        sum(1 for r in recs if r["type"] == "err" and r["cc"] == "36"), "-" if not ttq else re.search(r"ttq=(\d+)", C["lines"][st[-1]["line"] - 1]).group(1) if re.search(r"ttq=(\d+)", C["lines"][st[-1]["line"] - 1]) else "-"))
    row("H28", ("CONFIRMED" if any(s["usb"] and s["usb"]["st"] == "run" for s in st) else "REFUTED") if up else "NOT-REACHED", "iman=%s usbsts=%s" % (up["iman"], up["usbsts"]) if up else "")
    oc = [r for r in recs if r["type"] == "port" and r["ev"] == "oc"]
    row("H29", ("CONFIRMED" if not oc else "REFUTED") if up else "NOT-REACHED", "no over-current change" if not oc else "%d over-current change(s)" % len(oc))
    if psi:
        d0 = int(psi["d"].split(",")[0], 16)
        sym480 = (d0 >> 6) & 3 == 0 and (d0 >> 16) * 1000 ** ((d0 >> 4) & 3) == 480000000 and d0 & 0xF == 3
        if psi["psic"] == "1" and sym480 and psi["hs"] == "3" and psi["at"] == "10": row("H30", "CONFIRMED", "psic=1, 10h symmetric 480 Mb/s PSIV 3, hs=3")
        elif psi["at"] == "14" and any(r["type"] == "note" and r["what"] == "psi14" for r in recs):
            row("H30", "REFUTED", "REFUTED (at 14h, tolerated by N-9 b): d=%s past=%s hs=%s" % (psi["d"], psi["past"], psi["hs"]))
        elif any(r["type"] == "dead" and r["why"] == "psic" for r in recs): row("H30", "REFUTED", "REFUTED (dead): d=%s past=%s" % (psi["d"], psi["past"]))
        else: row("H30", "REFUTED", "psic=%s d=%s hs=%s at=%s" % (psi["psic"], psi["d"], psi["hs"], psi["at"]))
    else: row("H30", "REFUTED" if up else "NOT-REACHED", "no psi record (PSIC = 0)" if up else "")
    if sig: row("H31", "INFO", "H20/H31 NOT SEPARABLE")
    elif not lsfs: row("H31", "NOT-REACHED", "")
    else:
        # each LS/FS hub-port reset owns the records up to the next reset record (D8.1)
        idx = [i for i, r in enumerate(recs) if r["type"] == "port" and r["ev"] == "reset"]
        res = []
        for k, i in enumerate(idx):
            r = recs[i]
            if not r["port"].startswith("hub=") or r["speed"] not in ("ls", "fs"): continue
            seg = recs[i + 1:idx[k + 1] if k + 1 < len(idx) else len(recs)]
            a = next((x for x in seg if x["type"] == "addr"), None)
            want = "2" if r["speed"] == "ls" else "1"
            if a: res.append("addressed" if a["sctx"] == want else "addressed sctx=%s" % a["sctx"])
            else:
                e = next((x for x in seg if x["type"] == "err" and x["act"] == "abandon"), None)
                res.append("abandoned at %s" % e["step"] if e else "detached")
        row("H31", "CONFIRMED" if res and all(x == "addressed" for x in res) else "INFO", "every LS/FS device addressed with its sctx" if res and all(x == "addressed" for x in res) else "mixed: %s" % res)
    # E (the tree)
    for d in inst:
        row("E", "INFO", "slot %s %s %s parent %s route 0x%05x cls %s ifs %s%s" % (d["slot"], d["id"], d["speed"], d["parent"], d["route"], d["cls"], ",".join(d["ifs"]) or "-",
                                                                         " gone=%s xfer=%s" % (d["gone"], d["xfer"]) if d["gone"] else ""))
    # V
    void = []
    if s1:
        void = stacked(R, s1, s1_reader)
    return R, void


PARTS = {"P1": ["RESULT"], "C1": ["H11.MaxSlots>=8", "H11.spb<=128", "H11.PAGESIZE-4K", "H12.USB2-protocol-present", "H12.PSIC=0", "H14"],
         "C2": ["C1"], "T1": ["C1", "H12.USB2-protocol-present", "H15"], "T2": ["T1", "H14", "H15", "H9a.w50-is-version"],
         "T3": ["T1", "H14", "H15", "H9a.w50-is-version"], "T5": ["T1", "H14", "H15", "H9a.w50-is-version"], "T4": ["T1", "H14", "H15"], "T6": ["T1", "H14", "H15"]}


def stacked(R, s1, reader):
    """V (spec 8, the stacked case; ADR-0090 D15.4-D15.5): the given read_s1.py on the --s1 capture; a FAILING row is VOID only if a part it
    uses does not stand (the closure rule: C1's parts for every controller row, T1's for every hub row)"""
    out = subprocess.run([sys.executable, "-I", "-B", reader, s1, "--desktop", "yes", "--pointer", "yes"], capture_output=True, text=True).stdout
    rows = {}
    for l in out.split("\n"):
        m = re.match(r"^\s*(H\d+[ab]?|L24)\s+(CONFIRMED|REFUTED|NOT-REACHED|INFO|PASS|FAIL)\s*(.*)$", l)
        if m: rows[m.group(1)] = (m.group(2), m.group(3))
    res = next((l.strip() for l in out.split("\n") if "RESULT" in l and ("RESULT PASS" in l or "RESULT FAIL" in l)), "")
    def val(h, key):
        t = rows.get(h, ("", ""))[1]
        m = re.search(r"\b%s=(\w+)" % key, t)
        return m.group(1) if m else None
    def stands(p):
        if p == "RESULT": return res.find("RESULT PASS") >= 0
        h, _, cond = p.partition(".")
        s, t = rows.get(h, ("NOT-REACHED", ""))
        if s == "NOT-REACHED": return False
        if not cond: return s == "CONFIRMED" or (s == "INFO")
        if cond == "MaxSlots>=8": v = val("H11", "slots"); return v is not None and int(v) >= 8
        if cond == "spb<=128": v = val("H11", "spb"); return v is not None and int(v) <= 128
        if cond == "PAGESIZE-4K": v = val("H11", "pagesize"); return v is not None and v in ("1", "0x1", "4K", "0x00000001")
        if cond == "USB2-protocol-present": return "USB 2" in t and s in ("CONFIRMED", "INFO") or s == "CONFIRMED"
        if cond == "PSIC=0": return s == "CONFIRMED"
        if cond == "w50-is-version": return s == "CONFIRMED"
        return s == "CONFIRMED"
    def parts(k):
        ps = []
        for p in PARTS.get(k, []):
            ps += parts(p) if p in PARTS else [p]
        return ps
    void = []
    for k, s, t in R:
        if s != "FAIL" or k not in PARTS: continue
        down = [p for p in parts(k) if not stands(p)]
        if down: void.append((k, t, down[0], rows.get(down[0].split(".")[0], ("NOT-REACHED", ""))[0]))
    return void


def verdict(C, R, void):
    fails = [k for k, s, _ in R if s == "FAIL"]
    if not fails: return 0, "S2 VERDICT PASS"
    if void and len(void) == len([f for f in fails if f in PARTS]) and all(f in PARTS for f in fails):
        return 4, "S2 VERDICT VOID (%s)" % "; ".join("%s: %s | rests on %s %s at boot 1" % (k, t, p, s) for k, t, p, s in void)
    return 1, "S2 VERDICT FAIL (%s)" % ", ".join(fails)


def invalid(C):
    if not any(l.startswith("[USBH] boot start=") for _, _, l in C["boot"]): return "no [USBH] boot start= line"
    if len(C["banners"]) > 1: return "two '=== Aminds IMAGE' lines (a reboot)"
    if not C["banners"] or " usb-host=on" not in C["banners"][0] or " flip-core=on" not in C["banners"][0]: return "the banner lacks usb-host=on or flip-core=on"
    last_t = C["status"][-1]["t"] if C["status"] else 0
    if last_t < 120 and not C["fatal"] and not (C["usbh_last"] and MARK.match(C["usbh_last"])): return "the capture ends at t=%ds, before 120 s, with no FATAL and no marker last" % last_t
    return None


def run(lines, demo, cck=None, s1=None, s1_reader=None, quiet=False):
    out = []
    try:
        C = parse(lines)
    except Malformed as e:
        out.append("S2 VERDICT INVALID (malformed at line %s)" % e.args[0])
        return 2, out
    bad = g1(C)
    if bad:
        out.append("G1 FAIL %s" % "; ".join(bad[:2]))
        out.append("S2 VERDICT INVALID (G1 malformed: %s)" % bad[0])
        return 2 if "missing" in bad[0] or "seq" in bad[0] else 3, out
    out.append("G1 PASS the boot lines in 7.1's order, %d records in sequence, every status line with usb:" % len(C["recs"]))
    inv = invalid(C)
    if inv:
        out.append("S2 VERDICT INVALID (%s)" % inv)
        return 3, out
    R, void = read(C, demo, cck, s1, s1_reader)
    for k, s, t in R: out.append("%s %s %s" % (k, s, t))
    if s1 and not void: out.append("V INFO the stacked reading: no failing row rests on a part refuted at boot 1")
    code, v = verdict(C, R, void)
    out.append(v)
    return code, out


def load(path):
    raw = open(path, "rb").read().replace(b"\0", b"").replace(b"\r", b"").decode("latin-1")
    return raw.split("\n")


# ---------------------------------------------------------------------------------------------------------------- the self-test
def selftest():
    G = os.path.join(HERE, "../host/golden")
    gold = lambda n: [l for l in open(os.path.join(G, n + ".txt")).read().split("\n") if l]
    BANNER = "=== Aminds IMAGE: r0568-s2-usbhost [layout=default kickstart=yes music=on stages=off smp=on smp-cores=on flip-core=on flip-cut=on disk-menu=on usb-host=on disk=spooky_town_fixed.adf] ==="
    BOOTL = ["[USBH] > B1 rd swinit", "[USBH] boot rc pre swinit=0x00000003 t_us=1", "[USBH] boot rc reset swinit=0x00000001 hdbg=0x00200002 ok=1",
             "[USBH] boot rc released rev=0x00000304 status=0x00000080 hdbg=0x00200002 miscctl=0x00000000 id=0x271114e4 class=0x06040010 hdr=0x00010000 t_us=7",
             "[USBH] boot rc cfg miscctl=0x88003480/0x88003480 status=0x000000b0 mode=rc diff=none", "[USBH] boot link=up t_us=100003 speed=2 width=1",
             "[USBH] boot rc ssc set=1 ssc=1 pll=1 lnksta=0x0012", "[USBH] boot rc bridge id=0x271114e4 class=0x06040010 hdr=0x00010000 diff=none",
             "[USBH] boot dev id=0x34831106 w50pre=0x00000000 t_us=1",
             "[USBH] boot notify form=A code=0x80000000 tagw=0x80000004 id=0x34831106 w50=0x000138c3 cmd=0x00100146 evidence=1 pre=0 link=up rc=same",
             "[USBH] boot bar0 cmd0=0x00000000/0x00100000 pcie=0xf8000000 size=0x00010000 cmd=0x00100006", "[USBH] > B8 start", "[USBH] boot start=1"]
    def sline(t, usb, lead="-1234", warn=""):
        return ("[R0449 KS] t=%ds frame=1 pc=$0 ratio=100 max_step_cck=98 fifo_empty_drains=0 flip: on n=5 fstall=0 late=0 early=0 mix=0 hage_ms=1 fstkhw=688%s%s "
                "aw: fields=250 fill_min=2000 rs_step=1..2 lead_min_us=%s late=0 kbd_present=false throttled=0x00000000 temp_mC=46701" % (t, usb, warn, lead))
    def ufield(st="run", polls=0, x="-", stk=1024):
        return " usb: st=%s dev=3 hub=1 ev=10 cmd=20 err=0 lost=0 late=0 polls=%d ttq=0 stk=%d x=%s" % (st, polls, stk, x)
    def wrap(recs, end=150, xs=None, st="run", boot=BOOTL, banner=BANNER, extra=None, lead=None, stk=1024):
        """a synthetic capture: the banner, the boot lines, status lines every 5 s with the record lines drained after each, by t"""
        L = [banner, "[SMP] cores 1-3 arrived 3/3"] + list(boot)
        recs = list(recs); k = 0
        for t in range(5, end + 1, 5):
            stv = st(t) if callable(st) else st
            x = xs(t) if xs else "-"
            L.append(sline(t, ufield(stv, polls=t * 13184 if stv == "run" else 0, x=x, stk=stk), lead=(lead(t) if lead else "-1234")))
            while k < len(recs) and int(re.search(r" t=(\d+) ", recs[k]).group(1)) <= t * 1000:
                L.append(recs[k]); k += 1
            if extra and t in extra: L += extra[t]
        L += recs[k:]
        return L
    # the nominal capture: N3's transcript (the hot-plug: out at 40 s, in again on port 4 at 50 s), counts from the slots' gone records
    n3 = gold("N3")
    def xs3(t): return "0:%d,1:%d,2:%d,3:%d" % (t * 2, t * 2, t * 4, t * 3 if t < 40 or t >= 55 else 0)
    nominal = wrap(n3, xs=xs3)
    bad = 0
    def case(name, lines, demo, want_code, want_rows, cck=None, s1=None, s1r=None):
        nonlocal bad
        code, out = run(lines, demo, cck, s1, s1r)
        txt = "\n".join(out)
        miss = [w for w in want_rows if w not in txt]
        ok = code == want_code and not miss
        print("  [%s] selftest %s: %s (exit %d)%s" % ("PASS" if ok else "FAIL", name, out[-1][:150], code, "" if not miss else " missing: %s" % miss))
        bad += not ok
    # (a)
    case("(a) nominal, demo si", nominal, "si", 0, ["S2 VERDICT PASS", "P1 PASS", "C1 PASS", "T2 PASS", "T4 PASS", "T5 PASS", "CMDN INFO the notify's cmd=0x00100146, bits 1-2 = 11",
                                                 "CMD0 INFO the pre-sizing readback 0x00100000, bits 1-2 = 00", "H30 CONFIRMED", "H31 CONFIRMED"])
    case("(a) nominal, demo no", nominal, "no", 1, ["S2 VERDICT FAIL (D)"])
    # (b)
    def xs_nojoy(t): return "0:%d,1:%d,2:%d,3:0" % (t, t, t)
    nj = [l.replace("xfer=131", "xfer=0") if "gone" in l else l for l in n3]
    case("(b) the joystick never reporting", wrap(nj, xs=xs_nojoy), "si", 1, ["T3 FAIL", "S2 VERDICT FAIL"])
    n3_noreplug = [l for l in n3 if int(re.search(r"#(\d+)$", l).group(1)) < 33]
    case("(b) no replug", wrap(n3_noreplug, xs=lambda t: "0:%d,1:%d,2:%d" % (t, t, t)), "si", 1, ["T5 FAIL"])
    case("(b) a replug with zero reports after it", wrap(n3, xs=lambda t: "0:%d,1:%d,2:%d,3:%d" % (t, t, t, t if t < 40 else 0)), "si", 1, ["T5 FAIL"])
    samep = [l.replace("parent=0.4", "parent=0.3").replace("route=0x00004", "route=0x00003").replace("hub=0.4", "hub=0.3") for l in n3]
    case("(b) a replug on the same port", wrap(samep, xs=xs3), "si", 0, ["T5 PASS", "H22 REFUTED", "S2 VERDICT PASS"])
    notboot = [l.replace("cls=3/1/2", "cls=3/0/0") for l in n3]
    case("(b) a mouse that is not a boot mouse", wrap(notboot, xs=xs3), "si", 0, ["T2 PASS", "S2 VERDICT PASS"])
    dead = n3[:3] + ["[USBH] dead t=3 why=hse rs=done hch=1 #4"]
    case("(b) a dead record", wrap(dead, st=lambda t: "dead"), "si", 1, ["C1 FAIL dead why=hse"])
    fatal = nominal + ["[SMP] FATAL core 3 vec=4"]
    case("(b) [SMP] FATAL", fatal, "si", 1, ["B1 FAIL"])
    warnf = nominal[:20] + [sline(77, ufield("run", 77 * 13184), warn=" WARNING flip-mbox: a mailbox call while the flip core owns it")] + nominal[20:]
    case("(b) WARNING flip-mbox", warnf, "si", 1, ["B1 FAIL"])
    case("(b) two banners", [BANNER] + nominal, "si", 3, ["S2 VERDICT INVALID (two"])
    case("(b) no usb-host=on", [nominal[0].replace(" usb-host=on", "")] + nominal[1:], "si", 3, ["S2 VERDICT INVALID (the banner lacks"])
    trunc = [l for l in nominal if not (STATUS.match(l) and int(STATUS.match(l).group(1)) > 60)]
    trunc = [l for l in trunc if not (l.startswith("[USBH] ") and " t=" in l and re.search(r" t=(\d+) ", l) and int(re.search(r" t=(\d+) ", l).group(1)) > 60000)]
    case("(b) a capture truncated at 60 s", trunc, "si", 3, ["S2 VERDICT INVALID (the capture ends at t=60s"])
    gap = [l for l in nominal if not l.endswith(" #10")]
    case("(b) a record seq gap with no lost line", gap, "si", 2, ["S2 VERDICT INVALID (G1 malformed"])
    n2 = gold("N2")
    case("(b) rd=dropped (U7 INFO)", wrap(n2 + [l for l in n3 if int(re.search(r"#(\d+)$", l).group(1)) >= 31 and "gone" not in l][:0], xs=lambda t: "0:%d,1:%d,2:%d,3:%d" % (t, t, t, t)),
         "si", 1, ["U7 INFO dropped after report descriptor"])
    case("(b) --cck DIFFERS with a window at -6,000 us", wrap(n3, xs=xs3, lead=lambda t: "-6000" if t == 50 else "-1234"), "si", 1, ["L FAIL"], cck="DIFFERS")
    case("(b) the same window without --cck", wrap(n3, xs=xs3, lead=lambda t: "-6000" if t == 50 else "-1234"), "si", 0, ["L INFO rule L (information", "S2 VERDICT PASS"])
    # (c) H rows on the nominal capture
    case("(c) H rows", nominal, "si", 0, ["H18 CONFIRMED", "H20 CONFIRMED", "H21 CONFIRMED", "H22 CONFIRMED", "H23 CONFIRMED", "H24 CONFIRMED", "H25 CONFIRMED",
                                         "H26 CONFIRMED", "H28 CONFIRMED", "H29 CONFIRMED"])
    # (d) rule_l_reader.py and every key=value reader read a status line carrying the usb field unchanged
    sys.path.insert(0, os.path.dirname(RULE_L)); import rule_l_reader as RL
    base = sline(10, "")
    with_usb = sline(10, ufield("run", 131840, "0:20,1:21"))
    kv = lambda s: dict(re.findall(r"(\w+)=(\S+)", s))
    first = lambda s, k: (re.search(r" %s=(\S+)" % k, s) or [None, None])[1]
    ok_d = RL.read([base]) == RL.read([with_usb]) and all(kv(with_usb)[k] == v for k, v in kv(base).items()) and all(first(with_usb, k) == first(base, k) for k in kv(base))
    print("  [%s] selftest (d) rule_l_reader.py, a last-wins key=value reader and a first-match reader read a status line carrying usb: unchanged" % ("PASS" if ok_d else "FAIL"))
    bad += not ok_d
    # (e) the stacked case: a stub read_s1 output (the --s1 capture IS its output; the reader echoes it)
    td = tempfile.mkdtemp(prefix="r0568_rs2.")
    stub = os.path.join(td, "stub_read_s1.py")
    open(stub, "w").write("import sys\nsys.stdout.write(open(sys.argv[1]).read())\n")
    def s1cap(h11):
        p = os.path.join(td, "s1_%d.txt" % abs(hash(h11)))
        open(p, "w").write("L24 PASS RESULT PASS isr_a=0 isr_base=0\nH9a CONFIRMED evidence met\n%s\nH12 CONFIRMED 3 Supported Protocol capabilities: USB 2 port 1 IHI 0, USB 3 ports 2-5\nH14 CONFIRMED No Op code=1\nH15 CONFIRMED p1\n" % h11)
        return p
    n23 = gold("N23slots")
    dead4 = wrap(n23, st=lambda t: "dead")
    case("(e) stacked: H11 REFUTED by MaxSlots = 4, boot 2 = N23 slots -> VOID", dead4, "si", 4, ["S2 VERDICT VOID (C1: dead why=slots", "rests on H11.MaxSlots>=8"],
         s1=s1cap("H11 REFUTED ports=5 slots=4 csz=0 spb=4 pagesize=1"), s1r=stub)
    case("(e) stacked: H11 REFUTED by MaxPorts only, boot 2 failing C1 -> FAIL", dead4, "si", 1, ["S2 VERDICT FAIL (C1"], s1=s1cap("H11 REFUTED ports=4 slots=32 csz=0 spb=4 pagesize=1"), s1r=stub)
    case("(e) no --s1 -> never VOID", dead4, "si", 1, ["S2 VERDICT FAIL"])
    # (f) N35's transcript: the convention refused -> T2 FAIL, NOT SEPARABLE on both rows
    case("(f) N35, the signature", wrap(gold("N35")), "si", 1, ["H20 INFO H20/H31 NOT SEPARABLE", "H31 INFO H20/H31 NOT SEPARABLE", "T2 FAIL"])
    # (g) N33 (c) is the at=14 transcript under his N-9 b; (g)'s DEAD-psic capture is N33 (k)'s (neither reading)
    case("(g) N33 (k): C1 FAIL, H30 REFUTED (dead)", wrap(gold("N33k"), st=lambda t: "dead"), "si", 1, ["C1 FAIL", "H30 REFUTED REFUTED (dead)", "PSI INFO psic=1 d=0x00000000"])
    # (h) one LS device abandoned at E6, the others enumerated (N13 twice) -> T2 FAIL, H31 mixed
    case("(h) one LS device abandoned at E6", wrap(gold("N13twice")), "si", 1, ["T2 FAIL", "H31 INFO mixed"])
    # (i) a start=2 capture after a B6 FAIL with its disable
    b6 = BOOTL[:9] + ["[USBH] boot notify form=A code=0x80000000 tagw=0x80000004 id=0x34831106 w50=0x00000000 cmd=0x00100146 evidence=0 pre=0 link=up rc=same",
                      "[USBH] boot notify form=B code=0x80000000 tagw=0x80000004 id=0x34831106 w50=0x00000000 cmd=0x00100146 evidence=0 pre=0 link=up rc=same",
                      "[USBH] boot FAIL B6 reason=no firmware evidence t_us=1161", "[USBH] > D disable", "[USBH] boot disable cmd=0x00000000 why=start2", "[USBH] boot start=2"]
    case("(i) start=2 after a B6 FAIL", wrap([], st="none", boot=b6), "si", 1, ["G1 PASS", "C1 FAIL"])
    # (j) N2: the Competition Pro addressed, dropped after its report-descriptor request, re-enumerated -> H31 CONFIRMED
    case("(j) N2: H31 keyed on addr records", wrap(n2, xs=lambda t: "0:%d,1:%d,2:%d,3:%d" % (t, t, t, t)), "si", 1, ["H31 CONFIRMED"])
    # (k) a bar-size start=2 capture with the bar0 line's "-" values
    bs = BOOTL[:10] + ["[USBH] boot bar0 cmd0=0x00000000/0x00100000 pcie=- size=0x08000000 cmd=-", "[USBH] boot FAIL B7 reason=bar size t_us=1",
                       "[USBH] > D disable", "[USBH] boot disable cmd=0x00000000 why=start2", "[USBH] boot start=2"]
    case("(k) bar size, the bar0 line's '-' values", wrap([], st="none", boot=bs), "si", 1, ["G1 PASS"])
    # (l) N33 (c): at=14, note psi14 -> H30 'REFUTED (at 14h, tolerated by N-9 b)', C1 PASS
    n33c = gold("N33c")
    case("(l) N33 (c): tolerated at 14h", wrap(n33c, xs=lambda t: "0:%d,1:%d,2:%d,3:%d" % (t, t, t, t)), "si", 1, ["H30 REFUTED REFUTED (at 14h, tolerated by N-9 b)", "C1 PASS"])
    subprocess.run(["rm", "-r", td])
    print("read_s2 selftest: %s" % ("every case as expected" if not bad else "%d FAILURES" % bad))
    return 1 if bad else 0


def main(argv):
    if argv[:1] == ["--selftest"]:
        return selftest()
    if not argv or argv[0].startswith("-"):
        print(__doc__); return 2
    cap = argv[0]; a = argv[1:]
    def opt(k, d=None):
        return a[a.index(k) + 1] if k in a and a.index(k) + 1 < len(a) else d
    demo = opt("--demo")
    if demo not in ("si", "no"):
        print("usage: read_s2.py <capture> --demo si|no [--s1 <capture>] [--s1-reader <read_s1.py>] [--cck SAME|DIFFERS]"); return 2
    code, out = run(load(cap), demo, opt("--cck"), opt("--s1"), opt("--s1-reader"))
    print("\n".join(out))
    return code


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
