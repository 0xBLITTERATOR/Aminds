#!/usr/bin/env python3
"""read_s2.py - R0568 Gate 3, the reader of sitting S2 (spec revision 5, section 8; ADR-0090 D15; AT-10). Model in force: Opus 5.5.
Revision 6 (ADR-0090 A2, RATIFIED 2026-11-25; spec A14): --kbd si|no REQUIRED beside --demo (his statement "tastiera accesa, associata e
usata"; a capture read without it is exit 2, "usage: --kbd required"); the row KBD; U7 prints rd=dropped's cc; H22 INFO, H23 as T3;
H32-H35 by A2.7's checks; E prints the ifx and epst records; G1 parses ifx, epst, hid's cc, the notes ifmax, mpsmax, cconn and rings
C, D; T3 unchanged (his Q3 "c: T3 sempre sui tre (Recommended)"). Readings recorded where A2.7 leaves a choice: the report request's
time is not logged, so H32's "within 1 s of its request" and both 10 s windows are read from the device's addr record (E9-E14, a few
ms, precede the request); W1's "correct enumeration" is any enumeration of the joystick ending in its dev record (rd=skip, rd=stall
kept, or a rdlen), present for 10 s after it; a snapshot is the epst records sharing one t=.

Usage: python3 -I -B read_s2.py <capture> --demo si|no --kbd si|no [--s1 <S1 capture>] [--s1-reader <read_s1.py>] [--cck SAME|DIFFERS]
       python3 -I -B read_s2.py --selftest
Reads the capture (r0568_s2_usbhost.log; CR and NUL stripped) and prints one line per row,
    <row> <PASS|FAIL|CONFIRMED|REFUTED|NOT-REACHED|INFO> <meaning, with the values>
then "S2 VERDICT PASS" (exit 0), "S2 VERDICT FAIL (<rows>)" (1), "S2 VERDICT INVALID (<reason>)" (3) or "S2 VERDICT VOID (...)" (4);
a malformed capture prints "S2 VERDICT INVALID (malformed at line <n>)" and exits 2 (R0567's C-11 form).
The rows, their PASS rules and the V table are spec section 8's, as written; the grammar of every [USBH] line is section 7's.
Readings recorded where the spec leaves a choice: a "device" of T2-T6 is a lineage (revision 7; revision 6: a VID:PID), its slots across replugs summed; "alive at once" is a
moment where three HID devices hold slots; the first status line after the up record is the first status line that FOLLOWS the up
record's line in the capture; rule L is releases/R0558_Spooky_Core0/tests/target/rule_l_reader.py's own reading, imported by path.
Revision 7 (spec revision 7, RATIFIED 2026-11-25; specs/usb_host_rev7_delta.txt R7.2-R7.6): the devices of T2-T6 are LINEAGES of enumerations,
joined by records alone (the same VID:PID; a fold on one port; a skip tied to the single candidate drop), no longer VID:PIDs; the joystick is
named by its lineage; T4 needs a disconnect record; H32, H33 and H34's W1 read the joystick lineage; the output's first line names the revision.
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
    "port": r"(?P<port>%s) ev=(?P<ev>connect|disconnect|reset|enable|oc|debounce) speed=(?P<speed>ls|fs|hs|ss|-) st=(?P<st>0x[0-9a-f]{4}) ch=(?P<ch>0x[0-9a-f]{4})" % PORT,
    "dev": r"slot=(?P<slot>\d+) id=\d+ addr=(?P<addr>\d+) speed=(?P<speed>%s) root=\d+ route=(?P<route>0x[0-9a-f]{5}) parent=(?P<parent>\d+\.\d+|-) "
           r"vid=(?P<vid>0x[0-9a-f]{4}) pid=(?P<pid>0x[0-9a-f]{4}) bcd=0x[0-9a-f]{4} cls=(?P<cls>\d+/\d+/\d+) mps0=\d+ cfg=\d+ len=\d+" % SPD,
    "if": r"slot=(?P<slot>\d+) if=(?P<ifn>\d+) cls=(?P<cls>\d+/\d+/\d+) ep=(?P<ep>0x[0-9a-f]{2}) mps=\d+ bint=(?P<bint>\d+) ival=\d+ ring=(?P<ring>A|B|C|D|-) ce=\d+",
    "hub": r"slot=(?P<slot>\d+) nports=(?P<nports>\d+) chars=(?P<chars>0x[0-9a-f]{4}) ttt=\d+ p2pg_ms=(?P<p2pg>\d+) proto=\d+ ival=\d+ cfg_cc=(?P<cfg>\d+) ce_cc=(?P<ce>\d+)",
    "hid": r"slot=(?P<slot>\d+) if=\d+ (?:rdlen=(?P<rdlen>\d+) rdsum=%s|rd=(?P<rd>dropped|stall|skip)(?: cc=(?P<rdcc>\d+))?)" % H8,
    "gone": r"slot=(?P<slot>\d+) reason=(?P<reason>detach|abandon|parent) xfer=(?P<xfer>\d+)",
    "err": r"slot=(?P<slot>\d+|-) step=(?P<step>E\d+|H\d+|X) cc=(?P<cc>\d+) try=(?P<try>\d+) act=(?P<act>retry|abandon|reset|disarm|stall)",
    "note": r"what=(?P<what>ttq|debounce|late|erf|ss|psic|deep|port16|cfglong|if3|speed|psi14|ifmax|mpsmax|cconn) n=(?P<n>\d+)",
    "ifx": r"slot=(?P<slot>\d+) if=(?P<ifn>\d+) cls=(?P<cls>\d+/\d+/\d+) neps=(?P<neps>\d+) ep=(?P<ep>0x[0-9a-f]{2}|-) attr=(?:0x[0-9a-f]{2}|-) "
           r"mps=(?P<mps>\d+|-) bint=(?:\d+|-)",
    "epst": r"slot=(?P<slot>\d+) dci=(?P<dci>\d+) st=(?P<st>[0-7]) enq=(?P<enq>\d+) n=(?P<n>\d+) cc=(?P<cc>\d+) deq=(?P<deq>%s)" % H8,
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
                    st["usb"] = {"st": u.group(2), "dev": int(u.group(3)), "lost": int(u.group(8)), "polls": int(u.group(10)), "stk": int(u.group(12)),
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


def enumerations(recs):
    """one per addr record: its slot's hid, dev and gone records up to its gone record (a hid record precedes its device's dev record)"""
    enums = []
    for i, a in enumerate(recs):
        if a["type"] != "addr": continue
        e = {"addr": a, "slot": a["slot"], "port": a["port"], "t0": a["t"], "hid": [], "gone": None, "dev": None, "line": a["line"]}
        for r in recs[i + 1:]:
            if r.get("slot") != a["slot"]: continue
            if r["type"] == "addr": break
            if r["type"] == "hid": e["hid"].append(r)
            if r["type"] == "dev" and e["dev"] is None: e["dev"] = r
            if r["type"] == "gone": e["gone"] = r; break
        enums.append(e)
    return enums


def folded(r):                                           # a port record H33 reads as folded: connected, not enabled, C_PORT_CONNECTION
    v, c = int(r["st"], 16), int(r["ch"], 16)
    return r["ev"] == "connect" and v & 1 and not v & 2 and c & 1


def lineages(C, inst):
    """revision 7 (R7.2): the enumerations behind the hub and their lineages, the closure of links (a) the same VID:PID, (b) a fold on one port,
    (c) a skip tied to the single candidate drop. Returns (enums, groups: root -> enumeration indexes in capture order, links: root -> set of letters)"""
    recs = C["recs"]
    enums = enumerations(recs)
    en = [i for i, e in enumerate(enums) if e["port"].startswith("hub=")]
    parent = {i: i for i in en}
    links = {i: set() for i in en}
    def find(x):
        while parent[x] != x: parent[x] = parent[parent[x]]; x = parent[x]
        return x
    def union(a, b, k):
        ra, rb = find(a), find(b)
        if ra != rb:
            parent[rb] = ra
            links[ra] |= links[rb]
        links[ra].add(k)
    byline = {d["line"]: d for d in inst}
    for i in en:
        e = enums[i]
        e["inst"] = byline.get(e["dev"]["line"]) if e["dev"] else None
        nx = next((r for r in recs if r["type"] == "addr" and r["slot"] == e["slot"] and r["line"] > e["line"]), None)   # an enumeration ends at its gone record or the next addr of its slot
        e["end_line"] = min(e["gone"]["line"] if e["gone"] else 10 ** 9, nx["line"] if nx else 10 ** 9)
    for n, i in enumerate(en):                                                   # (a)
        for j in en[:n]:
            if enums[i]["inst"] and enums[j]["inst"] and enums[i]["inst"]["id"] == enums[j]["inst"]["id"]: union(j, i, "a")
    for r in recs:                                                               # (b)
        if r["type"] != "port" or not folded(r): continue
        P = r["port"]
        for i in en:
            A = enums[i]
            if A["port"] != P or not (A["line"] < r["line"] and (A["gone"] is None or A["gone"]["line"] > r["line"])): continue
            if A["gone"] is None or A["gone"]["reason"] != "detach": continue
            Bn = next((j for j in en if enums[j]["port"] == P and enums[j]["line"] > A["gone"]["line"]), None)
            if Bn is None: continue
            if any(x["type"] == "port" and x["port"] == P and x["ev"] in ("connect", "disconnect") and r["line"] < x["line"] < enums[Bn]["line"] for x in recs): continue
            union(i, Bn, "b")
    def cand(e):                                                                 # a candidate drop: no dev record, rd=dropped or rd=stall, ended with a gone detach
        return e["dev"] is None and any(h["rd"] in ("dropped", "stall") for h in e["hid"]) and e["gone"] is not None and e["gone"]["reason"] == "detach"
    consumed = set()
    for Bn in en:                                                                # (c)
        B = enums[Bn]
        if not B["inst"] or not any(h["rd"] == "skip" for h in B["hid"]): continue
        if any(enums[j]["inst"] and enums[j]["inst"]["id"] == B["inst"]["id"] for j in en if enums[j]["line"] < B["line"]): continue   # (a) decides
        if any(s["usb"] and s["usb"]["lost"] > 0 and s["line"] < B["line"] for s in C["status"]) or any(n < B["line"] for n, _ in C["lost"]): continue   # the lost corner
        cs = [j for j in en if enums[j]["line"] < B["line"] and cand(enums[j]) and j not in consumed]                # the consumption corner
        if len(cs) == 1:
            union(cs[0], Bn, "c"); consumed.add(cs[0])
    groups = {}
    for i in en: groups.setdefault(find(i), []).append(i)
    return enums, groups, {g: links[g] for g in groups}


def a2_rows(C, inst, hid, names, count, kbd, row):
    """H32-H35 (ADR-0090 A2.7, the S2b check column; spec A14), from the records only"""
    recs = C["recs"]
    st = C["status"]
    end_ms = (st[-1]["t"] if st else 0) * 1000
    hubport = lambda d: "hub=%s" % d["parent"] if d["parent"] != "-" else None
    def ports_after(P, t0, t1):                          # port records on P with t in (t0, t1]
        return [r for r in recs if r["type"] == "port" and r["port"] == P and t0 < r["t"] <= t1 and r["ev"] in ("connect", "disconnect")]
    enums = enumerations(recs)
    joy = C["jinst"]                                     # revision 7 (R7.5): the joystick lineage's instances, no longer the 0079:181c ones alone
    # H32
    if not C["jl"]: row("H32", "NOT-REACHED", "no joystick lineage in the capture")         # revision 7 (R7.5): the lineage's first enumeration
    else:
        first = C["jl"][0]
        P = first["port"]
        h = first["hid"][0] if first["hid"] else None
        if h is None: row("H32", "INFO", "no report-descriptor record at the joystick's first enumeration on %s" % P)
        elif h["rd"] in ("dropped", "stall") and h["rdcc"] is None: row("H32", "INFO", "revision 5 capture: no cc field, branch not decided (rd=%s)" % h["rd"])
        elif h["rd"] == "dropped" and h["rdcc"] != "6": row("H32", "INFO", "drop not as STALL (rd=dropped cc=%s)" % h["rdcc"])
        elif h["rd"] == "dropped" and first["gone"] is None: row("H32", "INFO", "the joystick's first enumeration did not end")   # revision 7 (R7.5)
        elif h["rd"] == "dropped":
            nxt = next((e for e in enums if e["port"] == P and e["line"] > first["gone"]["line"]), None)     # revision 7 (R7.5): after that enumeration's gone record
            rst = nxt is not None and any(r["type"] == "port" and r["port"] == P and r["ev"] == "reset" and first["line"] < r["line"] < nxt["line"] for r in recs)
            ok = (h["t"] - first["t0"] <= 1000 and first["gone"] is not None and first["gone"]["reason"] == "detach" and rst
                  and any(x["rd"] == "skip" for x in nxt["hid"]))
            nh = nxt["hid"][0] if nxt is not None and nxt["hid"] else None
            if ok: row("H32", "CONFIRMED", "rd=dropped cc=6 %d ms after the joystick's addr record, gone reason=detach, a reset of %s, re-enumerated with rd=skip" % (h["t"] - first["t0"], P))
            elif nh is not None and nh["rdlen"] is not None:      # revision 7 (R7.5)
                row("H32", "INFO", "rd=dropped cc=6, then re-enumerated as %s with its descriptor asked (rdlen=%s): neither CONFIRMED nor REFUTED" % (
                    (nxt["dev"]["vid"][2:] + ":" + nxt["dev"]["pid"][2:]) if nxt["dev"] else "?", nh["rdlen"]))
            else: row("H32", "INFO", "rd=dropped cc=6 without the rest of the signature")
        elif h["rd"] == "stall":
            if h["rdcc"] != "6": row("H32", "INFO", "rd=stall cc=%s" % h["rdcc"])
            else:
                ch = ports_after(P, h["t"] - 1, first["t0"] + 10000)
                ch = [r for r in ch if r["line"] > h["line"]]
                r1 = next((r for r in ch if folded(r)), None)
                if r1 is not None: row("H32", "REFUTED", "late drop: rd=stall cc=6, then a rule-1 detach on %s at t=%d (within 10 s of the request)" % (P, r1["t"]))
                elif not ch: row("H32", "REFUTED", "genuine STALL: rd=stall cc=6 and no connection change on %s within 10 s (the device kept)" % P)
                else: row("H32", "INFO", "rd=stall cc=6, then a connection change on %s within 10 s that is not rule 1's" % P)
        else: row("H32", "INFO", "the joystick answers its report descriptor (%s)" % ("rd=skip" if h["rd"] == "skip" else "rdlen=%s" % h["rdlen"]))
    # H33
    cconn = [r for r in recs if r["type"] == "note" and r["what"] == "cconn"]
    fl = []
    for i, r in enumerate(recs):
        if r["type"] != "port" or not folded(r): continue
        live = [e for e in enums if e["port"] == r["port"] and e["line"] < r["line"] and (e["gone"] is None or e["gone"]["line"] > r["line"])]
        if live: fl.append((r, live[-1]))
    if not fl:
        row("H33", "INFO", "not seen" + ("; enabled, kept: %d note(s) cconn" % len(cconn) if cconn else ""))
    else:
        res = []
        for r, e in fl:
            P = r["port"]
            nextp = next((x for x in recs if x["type"] == "port" and x["port"] == P and x["line"] > r["line"] and x["ev"] in ("connect", "disconnect")), None)
            g = e["gone"]
            if g is None or g["reason"] != "detach" or (nextp is not None and g["line"] > nextp["line"]):
                res.append(("INFO", "a folded change not acted on (#%d)" % r["seq"])); continue
            after = [x for x in recs if x["line"] > g["line"] and (nextp is None or x["line"] < nextp["line"])]
            rst = next((x for x in after if x["type"] == "port" and x["port"] == P and x["ev"] == "reset"), None)
            ad = next((x for x in after if x["type"] == "addr" and x["port"] == P), None)
            err = next((x for x in after if x["type"] == "err" and re.match(r"^(H8|E[3-7])$", x["step"]) and ad is None), None)
            want = e["dev"]["vid"] + ":" + e["dev"]["pid"] if e["dev"] else None
            dv = next((x for x in after if x["type"] == "dev" and ad and x["slot"] == ad["slot"] and x["line"] > ad["line"]), None)
            same = dv is not None and want is not None and dv["vid"] + ":" + dv["pid"] == want                  # revision 7 (R7.5): a missing earlier dev record is no "same"
            if rst and ad and dv is not None and want is None:
                res.append(("INFO", "#%d on %s: re-enumerated as %s:%s; the identity before the change not recorded" % (r["seq"], P, dv["vid"][2:], dv["pid"][2:]))); continue
            if rst and ad and same: res.append(("CONFIRMED", "#%d on %s: gone reason=detach, a reset, a new addr and dev record" % (r["seq"], P)))
            else: res.append(("REFUTED", "#%d on %s: after the detach %s" % (r["seq"], P, "an err record at %s" % err["step"] if err else
                              ("no reset" if not rst else ("no addr record" if not ad else "no dev record with the same VID:PID")))))
        k = "REFUTED" if any(a == "REFUTED" for a, _ in res) else ("CONFIRMED" if all(a == "CONFIRMED" for a, _ in res) else "INFO")
        row("H33", k, "; ".join(t for _, t in res) + ("; enabled, kept: %d note(s) cconn" % len(cconn) if cconn else ""))
    # the epst snapshots
    ep = [r for r in recs if r["type"] == "epst"]
    snaps = sorted({r["t"] for r in ep})
    def ifdci(slot):                                    # the DCIs of a slot's if records, and its boot-keyboard if0's
        ii = [r for r in recs if r["type"] == "if" and r["slot"] == slot]
        return [2 * (int(r["ep"], 16) & 0xF) + 1 for r in ii], [2 * (int(r["ep"], 16) & 0xF) + 1 for r in ii if r["cls"] == "3/1/1"]
    kb = next((d for d in reversed(hid) if names.get(d["id"]) == "keyboard"), None)
    mouse = next((i for i in names if names[i] == "mouse"), None)
    mouse_ok = mouse is not None and count(mouse) > 0
    def slot_snap(slot, t): return {int(r["dci"]): r for r in ep if r["slot"] == slot and r["t"] == t}
    # H34
    fsd = [d for d in hid if d["speed"] == "fs"]
    def cc36(d): return [r for r in recs if r["type"] == "err" and r["slot"] == d["slot"] and r["cc"] == "36" and r["line"] > d["line"]
                         and (d["gone"] is None or r["line"] < d["gline"])]
    def dcount(d): return d["xfer"] if d["gone"] is not None else C["lastx"].get(int(d["slot"]), 0)
    conf = [d for d in fsd if dcount(d) > 0 and not cc36(d)]
    w1 = [d for d in joy if hubport(d) and d["t0"] + 10000 <= end_ms and not ports_after(hubport(d), d["t0"], d["t0"] + 10000)]
    w2 = None
    if kb is not None and kb["speed"] == "fs":
        _, if0 = ifdci(kb["slot"])
        rs = [t for t in snaps if if0 and if0[0] in slot_snap(kb["slot"], t)]
        if if0 and len(rs) >= 2:
            a, b = slot_snap(kb["slot"], rs[-2])[if0[0]], slot_snap(kb["slot"], rs[-1])[if0[0]]
            w2 = "zero" if all(x["st"] == "1" and x["n"] == "0" for x in (a, b)) else ("halted" if any(int(x["st"]) >= 2 for x in (a, b)) else "other")
    if conf:
        row("H34", "CONFIRMED", "FS periodic delivery through the TT: %s counts %d with no cc 36" % (names.get(conf[0]["id"], conf[0]["id"]), dcount(conf[0])))
    else:
        w1cc = []
        for d in w1:
            cs = cc36(d)
            if len(cs) >= 2 and all(not ports_after(hubport(d), r["t"], r["t"] + 1000) for r in cs): w1cc.append(d)
        if w1cc and w2 == "zero" and mouse_ok:
            row("H34", "REFUTED", "(c) not excluded: the joystick's pipe gave cc 36 %d times with no port change, the receiver's if0 at EP State 1 n=0 in two "
                "snapshots, the mouse delivering (both at zero point to (c): an inference)" % len(cc36(w1cc[0])))
        else:
            why = []
            if not ep: why.append("revision 5 capture")
            if not w1: why.append("W1 not reached (no correct joystick enumeration present 10 s)")
            elif not w1cc: why.append("W1 at zero with no cc 36 (an unmoved joystick sends nothing, HID 1.11 7.2.4)")
            if w2 is None: why.append("W2 not reached (no two epst snapshots of the receiver's if0)")
            elif w2 == "halted": why.append("W2 at EP State 2 or above")
            row("H34", "INFO", "NOT SEPARABLE: %s; read with H32 and H35" % "; ".join(why or ["no branch applies"]))
    # H35
    if kb is None: row("H35", "NOT-REACHED", "no boot-keyboard (3/1/1) device: no receiver")
    else:
        dcis, _ = ifdci(kb["slot"])
        last = slot_snap(kb["slot"], snaps[-1]) if snaps else {}
        live = [k for k, r in last.items() if r["n"] != "0"]
        kc = sum(dcount(d) for d in hid if d["id"] == kb["id"])
        halted = [r for r in ep if r["slot"] == kb["slot"] and int(r["st"]) >= 2 and r["line"] > kb["line"]]
        late = [t for t in snaps if t >= 120000 and slot_snap(kb["slot"], t)]
        if kc > 0 or live:
            row("H35", "CONFIRMED", "the receiver delivers: %d reports%s" % (kc, ("; n > 0 on DCI %s" % ", ".join(str(k) for k in sorted(live))) if live else ""))
        elif halted: row("H35", "REFUTED", "halted: DCI %s at EP State %s" % (halted[0]["dci"], halted[0]["st"]))
        elif not ep: row("H35", "NOT-REACHED", "capture short (no epst records: a revision 5 capture)")
        elif len(late) < 2: row("H35", "NOT-REACHED", "capture short (%d epst snapshot(s) at t >= 120 s)" % len(late))
        else:
            a, b = slot_snap(kb["slot"], late[-2]), slot_snap(kb["slot"], late[-1])
            errs = [r for r in recs if r["type"] == "err" and r["slot"] == kb["slot"] and r["line"] > kb["line"]]
            notd = dcis and all(k in a and k in b and all(x[k]["st"] == "1" and x[k]["n"] == "0" and x[k]["enq"] == "1" for x in (a, b)) for k in dcis) and not errs
            if notd:
                causes = ["a class request it waits for", "a receiver not conforming to F.3"] + (["a keyboard off or unpaired (--kbd no)"] if kbd == "no" else []) + \
                         ["a TD never scheduled, candidate (c) (read with H34)"]
                row("H35", "REFUTED", "no TD completed: DCI %s at EP State 1, n=0, enq=1 in the last two snapshots, no err record; NOT SEPARABLE among: %s; deq printed, "
                    "not used (%s)" % (", ".join(str(k) for k in dcis), "; ".join(causes), ", ".join(b[k]["deq"] for k in dcis)))
            else: row("H35", "INFO", "the receiver silent, its pipes not all at EP State 1 n=0 enq=1 without errors")


def read(C, demo, kbd, cck, s1=None, s1_reader=None):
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
    # revision 7 (R7.2-R7.4): T2-T6 over LINEAGES of enumerations (the same VID:PID; a fold on one port; a skip tied to the single candidate drop)
    enums, groups, lnk = lineages(C, inst)
    hidlines = {d["line"] for d in hid}
    hg = sorted([g for g in groups if any(enums[i]["inst"] and enums[i]["inst"]["line"] in hidlines for i in groups[g])],
                key=lambda g: min(enums[i]["line"] for i in groups[g]))
    def gifs(g): return [c for i in groups[g] if enums[i]["inst"] for c in enums[i]["inst"]["ifs"]]
    def gids(g):
        o = []
        for i in groups[g]:
            x = enums[i]["inst"]
            if x and x["id"] not in o: o.append(x["id"])
        return o
    best, twice = 0, None                               # T2: three lineages alive at once; no lineage with two instances alive at once
    for L in sorted({enums[i]["line"] for g in hg for i in groups[g] if enums[i]["inst"]}):
        alive = {}
        for g in hg:
            n = [i for i in groups[g] if enums[i]["inst"] and enums[i]["line"] <= L < enums[i]["end_line"]]
            if n: alive[g] = n
            if len(n) > 1 and twice is None: twice = (g, [enums[i]["inst"]["id"] for i in n])
        best = max(best, len(alive))
    def unplug(g):                                      # THE UNPLUG CONDITION: a gone detach at t > 20 s, a disconnect on its port between its addr record and its gone record
        for i in groups[g]:
            e = enums[i]; x = e["inst"]
            if x and x["gone"] == "detach" and x["t1"] > 20000:
                d = next((r for r in recs if r["type"] == "port" and r["ev"] == "disconnect" and r["port"] == e["port"] and e["line"] < r["line"] < e["gone"]["line"]), None)
                if d: return x, d
        return None
    gname = {}
    kbg = next((g for g in hg if "3/1/1" in gifs(g)), None)
    for g in hg:
        if g == kbg: gname[g] = "keyboard"
        elif "3/1/2" in gifs(g): gname[g] = "mouse"
    jg_ = next((g for g in hg if g not in gname and "0079:181c" in gids(g)), None)
    if jg_ is None: jg_ = next((g for g in hg if g not in gname and unplug(g)), None)
    if jg_ is None: jg_ = next((g for g in hg if g not in gname), None)
    if jg_ is not None: gname[jg_] = "joystick"
    for g in hg:
        if g not in gname: gname[g] = "device %s" % "/".join(gids(g))
    names = {i: gname[g] for g in hg for i in gids(g)}
    C["jl"] = [enums[i] for i in groups[jg_]] if jg_ is not None else None
    C["jinst"] = [enums[i]["inst"] for i in groups[jg_] if enums[i]["inst"]] if jg_ is not None else []
    lin = "; ".join("%s={%s} links %s" % (gname[g], ",".join(gids(g)), "".join(sorted(lnk[g])) or "-") for g in hg)
    ok2 = best >= 3 and twice is None
    row("T2", "PASS" if ok2 else "FAIL", ("three HID lineages alive at once: %s" % lin) if ok2 else
        ("%s: two instances alive at once (%s)" % (gname[twice[0]], ",".join(twice[1])) if twice else "fewer than three HID devices behind the hub at once (%d)" % best))
    lastx = next((s["usb"]["x"] for s in reversed(st) if s["usb"]), {})
    C["lastx"] = lastx
    def icount(x): return x["xfer"] if x["gone"] is not None else lastx.get(int(x["slot"]), 0)       # the per-slot rule
    def gcount(g): return sum(icount(enums[i]["inst"]) for i in groups[g] if enums[i]["inst"])       # summed over the lineage's slots
    id2g = {i: g for g in hg for i in gids(g)}
    def count(i): return gcount(id2g[i])
    three = hg[:3]                                      # R7.3: the first three HID lineages by their first addr record
    zero = [gname[g] for g in three if gcount(g) == 0]
    row("T3", "PASS" if len(three) >= 3 and not zero else "FAIL", ("reports: %s" % ", ".join("%s %d" % (gname[g], gcount(g)) for g in three))
        if len(three) >= 3 and not zero else ("no reports from %s" % ", ".join(zero) if zero else "fewer than three devices"))
    u4 = unplug(jg_) if jg_ is not None else None
    jg = u4[0] if u4 else None
    row("T4", "PASS" if jg else "FAIL", ("the joystick unplugged at t=%d ms (disconnect #%d)" % (jg["t1"], u4[1]["seq"])) if jg else
        "no gone reason=detach with a disconnect record for the joystick at t > 20 s")
    re_ = next((enums[i]["inst"] for i in groups[jg_] if jg and enums[i]["inst"] and enums[i]["line"] > jg["gline"]), None) if jg_ is not None else None
    rn = icount(re_) if re_ else 0
    row("T5", "PASS" if re_ and rn > 0 else "FAIL", ("replugged: slot %s, %d reports after" % (re_["slot"], rn)) if re_ and rn > 0 else
        ("no new enumeration of the joystick after its unplug" if not re_ else "the replugged joystick sent no report"))
    ab = [gname[g] for g in three for i in groups[g] if enums[i]["inst"] and enums[i]["inst"]["gone"] == "abandon"]
    row("T6", "PASS" if not ab else "FAIL", "none of the three abandoned" if not ab else "abandoned: %s" % ", ".join(ab))
    # U7
    jd = [d for d in inst if d["id"] == "0079:181c"]
    # Gate 3 on A2 fix (a test-authoring bug of revision 5, recorded): hr took every orphan hid record - a hid record always precedes its
    # device's dev record - so at S2 it printed the mouse's rdlen=52 as the joystick's; the joystick's own records are now read from its
    # enumerations on its port (the same reading as H32)
    jp = ["hub=%s" % d["parent"] for d in jd if d["parent"] != "-"]
    hr = [("rd=" + r["rd"] + (" cc=" + r["rdcc"] if r["rdcc"] else "")) if r["rd"] else "rdlen=%s" % r["rdlen"]
          for e in enumerations(recs) if jp and e["port"] == jp[0] for r in e["hid"]][:1]
    dropped = any(r["type"] == "hid" and r["rd"] == "dropped" for r in recs)
    dcc = next((r["rdcc"] for r in recs if r["type"] == "hid" and r["rd"] == "dropped"), None)
    if not jd and not dropped: row("U7", "NOT-REACHED", "no Competition Pro (0079:181C) in the capture")
    elif dropped: row("U7", "INFO", "dropped after report descriptor (U7: as on the Pico)%s" % (" rd=dropped cc=%s" % dcc if dcc else ""))
    elif hr and hr[0].startswith("rd=stall"): row("U7", "INFO", "STALLs its report descriptor on the VL805 (%s)" % hr[0])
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
    row("KBD", "INFO", "tastiera accesa, associata e usata: %s (his statement; it decides no row, A2-v (c))" % kbd)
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
    ports = {names[d["id"]]: d["parent"].split(".")[1] for d in hid if d["line"] <= (jg["line"] if jg else 10 ** 9)}
    rp = re_["parent"].split(".")[1] if re_ else None
    # H22 CHANGED (A2.7): information only, the ports beside the sheet's sockets and his replug answer
    row("H22", "INFO", "ports %s; the replug on %s (the sheet: keyboard upper black, mouse upper blue, joystick lower black, replug lower blue; "
        "his replug socket: his after-sitting answer)" % (ports, rp))
    cnt = {gname[g]: gcount(g) for g in three}                                  # revision 7 (R7.3): the lineages' counts
    # H23 CHANGED (A2.7): as T3, the three devices
    row("H23", ("CONFIRMED" if len(cnt) >= 3 and all(v > 0 for v in cnt.values()) else "REFUTED") if cnt else "NOT-REACHED", "per-device counts %s" % cnt if cnt else "")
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
    a2_rows(C, inst, hid, names, count, kbd, row)
    # E (the tree)
    for r in recs:
        if r["type"] == "ifx": row("E", "INFO", "ifx slot %s if %s cls %s neps %s ep %s mps %s" % (r["slot"], r["ifn"], r["cls"], r["neps"], r["ep"], r["mps"]))
        if r["type"] == "epst": row("E", "INFO", "epst t=%d slot %s dci %s st %s enq %s n %s cc %s deq %s" % (r["t"], r["slot"], r["dci"], r["st"], r["enq"], r["n"], r["cc"], r["deq"]))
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


def run(lines, demo, kbd="si", cck=None, s1=None, s1_reader=None, quiet=False):
    out = ["read_s2.py revision 7 (lineages)"]                                   # revision 7 (R7.6)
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
    R, void = read(C, demo, kbd, cck, s1, s1_reader)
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
    def case(name, lines, demo, want_code, want_rows, cck=None, s1=None, s1r=None, kbd="si", forbid=()):
        nonlocal bad
        code, out = run(lines, demo, kbd, cck, s1, s1r)
        txt = "\n".join(out)
        miss = [w for w in want_rows if w not in txt] + ["(forbidden) " + w for w in forbid if w in txt]
        ok = (want_code is None or code == want_code) and not miss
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
    case("(b) a replug on the same port", wrap(samep, xs=xs3), "si", 0, ["T5 PASS", "H22 INFO", "S2 VERDICT PASS"])   # revision 6: H22 INFO (A2.7)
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
    case("(c) H rows", nominal, "si", 0, ["H18 CONFIRMED", "H20 CONFIRMED", "H21 CONFIRMED", "H22 INFO", "H23 CONFIRMED", "H24 CONFIRMED", "H25 CONFIRMED",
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
    # ---- revision 6 (ADR-0090 A2; spec A15, B7): (m)-(s), (o2), (p2), (p3) ----
    x4 = lambda t: "0:%d,1:%d,2:%d,3:%d" % (t, t, t, t)
    n36 = gold("N36")
    # (m) N36: T3 PASS for the joystick, H32 CONFIRMED (cc=6), H33 CONFIRMED; and its variant without the re-enumeration's reset, addr
    # and dev records after the gone record -> H33 REFUTED (K89: read CONFIRMED without them)
    # revision 7 (R7.5, as a ratified rule changed): the enumeration before the fold has no dev record, so H33 is INFO, no longer CONFIRMED
    case("(m) N36", wrap(n36, xs=x4), "si", None, ["T3 PASS", "H32 CONFIRMED rd=dropped cc=6", "H33 INFO #27 on hub=0.4: re-enumerated as 0079:181c; the identity before the change not recorded"],
         forbid=["H33 CONFIRMED"])
    cut = int(next(re.search(r"#(\d+)$", l).group(1) for l in n36 if " gone " in l))
    n36c = [l for l in n36 if int(re.search(r"#(\d+)$", l).group(1)) <= cut]
    case("(m) N36 without the re-enumeration after the gone record", wrap(n36c, xs=lambda t: "0:%d,1:%d,2:%d" % (t, t, t)), "si", None, ["H33 REFUTED"])
    # (n) N38 (keys on if2), --kbd si: H35 CONFIRMED naming DCI 7, H34 CONFIRMED
    n38 = gold("N38")
    case("(n) N38", wrap(n38, xs=x4), "si", None, ["H35 CONFIRMED", "DCI 3, 7", "H34 CONFIRMED"])
    # (o) N38u (every IN NAKed): H35 "no TD completed", T3 FAIL; with --kbd no the keyboard's state among the causes; truncated to one
    # snapshot at t >= 120 s -> NOT-REACHED capture short (K90: one snapshot read as two)
    n38u = gold("N38u")
    xu = lambda t: "0:%d,1:0,2:%d,3:%d" % (t, t, t)
    case("(o) N38u, --kbd si", wrap(n38u, end=200, xs=xu), "si", 1, ["H35 REFUTED no TD completed", "T3 FAIL", "KBD INFO tastiera accesa, associata e usata: si"],
         forbid=["keyboard off or unpaired"])
    case("(o) N38u, --kbd no", wrap(n38u, end=200, xs=xu), "si", 1, ["H35 REFUTED no TD completed", "a keyboard off or unpaired (--kbd no)", "T3 FAIL"], kbd="no")
    n38u150 = [l for l in n38u if int(re.search(r" t=(\d+) ", l).group(1)) <= 150000]
    case("(o) N38u to 150 s: one snapshot at t >= 120 s", wrap(n38u150, end=150, xs=xu), "si", 1, ["H35 NOT-REACHED capture short (1 epst snapshot"])
    # (o2) every epst deq edited to differ between snapshots -> H35 unchanged (deq never used: K98)
    k = [0]
    def ndeq(l):
        if " epst " not in l: return l
        k[0] += 1
        return re.sub(r"deq=0x[0-9a-f]{8}", "deq=0x%08x" % (0x00b7f000 + 16 * k[0]), l)
    case("(o2) N38u, every deq moved", wrap([ndeq(l) for l in n38u], end=200, xs=xu), "si", 1, ["H35 REFUTED no TD completed"])
    # (p) hand-made from N38u (not F5's): the joystick's pipe at zero with cc 36 recurring and no port change, the receiver at n=0, the mouse
    # delivering -> H34 REFUTED "(c) not excluded"; (p2) the same with the receiver's if0 counting -> H34 CONFIRMED (K99)
    js = next(re.search(r"slot=(\d+)", l).group(1) for l in n38u if " dev " in l and "vid=0x0079" in l)
    def hand(lines, recv_count):
        out, seq = [], 0
        for l in lines:
            if " epst " in l and " slot=%s " % js in l: l = re.sub(r"enq=\d+ n=\d+ cc=\d+", "enq=1 n=0 cc=36", l)
            if " epst " in l and " slot=1 dci=3 " in l and recv_count: l = l.replace("n=0 cc=0", "n=500 cc=1")
            out.append(l)
        seqs = [int(re.search(r"#(\d+)$", l).group(1)) for l in out]
        base = max(seqs)
        extra = ["[USBH] err t=%d slot=%s step=X cc=36 try=1 act=reset #%d" % (5000 + 2000 * i, js, base + 1 + i) for i in range(3)]
        return sorted(out + extra, key=lambda l: (int(re.search(r" t=(\d+) ", l).group(1)), int(re.search(r"#(\d+)$", l).group(1))))
    def resq(lines):
        return [re.sub(r"#\d+$", "#%d" % (i + 1), l) for i, l in enumerate(lines)]
    xp = lambda t: "0:%d,1:0,2:%d,3:0" % (t, t)
    case("(p) cc 36 recurring on the joystick, the receiver at zero", wrap(resq(hand(n38u, False)), end=200, xs=xp), "si", 1, ["H34 REFUTED (c) not excluded"])
    xp2 = lambda t: "0:%d,1:%d,2:%d,3:0" % (t, t, t)
    case("(p2) the same, the receiver's if0 counting", wrap(resq(hand(n38u, True)), end=200, xs=xp2), "si", 1, ["H34 CONFIRMED"])
    # (p3) F5's transcript (B9's F5, never a golden: golden_read/F5p3.txt, pinned): both FS witnesses at EP State 1 n=0, no cc 36, the mouse
    # delivering -> H34 NOT SEPARABLE, H35 "no TD completed"
    GR = os.path.join(HERE, "../host/golden_read")
    pins = dict(l.split()[::-1] for l in open(os.path.join(GR, "SHA256SUMS")).read().split("\n") if l)
    import hashlib
    f5raw = open(os.path.join(GR, "F5p3.txt"), "rb").read()
    okpin = hashlib.sha256(f5raw).hexdigest() == pins.get("F5p3.txt")
    print("  [%s] selftest (p3) golden_read/F5p3.txt equals its pin" % ("PASS" if okpin else "FAIL")); bad += not okpin
    f5 = [l for l in f5raw.decode().split("\n") if l]
    case("(p3) F5", wrap(f5, xs=lambda t: "0:%d,1:%d,2:0,3:0" % (t, t)), "si", 1, ["H34 INFO NOT SEPARABLE", "W1 at zero with no cc 36", "H35 REFUTED no TD completed"])
    # (q) S2's own [USBH] records wrapped, --kbd no: T3, T5 FAIL; H32 INFO revision 5; H33 INFO a folded change not acted on (#35); H34 NOT
    # SEPARABLE, revision 5 capture; H35 NOT-REACHED
    s2 = [l for l in open(os.path.join(HERE, "../../docs/gate4/s2_usbh_records.txt")).read().split("\n") if l]
    case("(q) S2's records", wrap(s2, end=545, xs=lambda t: "0:%d,1:%d,2:0,3:0" % (t, min(t * 5, 2444))), "si", 1,
         ["T3 FAIL", "T5 FAIL", "U7 INFO STALLs its report descriptor on the VL805 (rd=stall)", "H32 INFO revision 5 capture: no cc field, branch not decided", "H33 INFO a folded change not acted on (#35)",
          "H34 INFO NOT SEPARABLE: revision 5 capture", "H35 NOT-REACHED capture short (no epst records"], kbd="no")
    # (r) N36 with the hid record's cc edited to 4 -> H32 INFO drop not as STALL (K97)
    case("(r) N36, rd=dropped cc=4", wrap([l.replace("rd=dropped cc=6", "rd=dropped cc=4") for l in n36], xs=x4), "si", None, ["H32 INFO drop not as STALL"])
    # (s) a capture read without --kbd -> exit 2 (K88)
    cap = os.path.join(td, "s.log")
    open(cap, "w").write("\n".join(nominal) + "\n")
    import io, contextlib
    buf = io.StringIO()
    with contextlib.redirect_stdout(buf):
        rc = main([cap, "--demo", "si"])
    ok_s = rc == 2 and "usage: --kbd required" in buf.getvalue()
    print("  [%s] selftest (s) a capture without --kbd: exit %d" % ("PASS" if ok_s else "FAIL", rc)); bad += not ok_s
    # ---- revision 7 (spec R7.7): the cases (t1)-(t14); every one required. THE S2b CAPTURE: the " #<seq>" lines of docs/gate4/s2b_usbh_records.txt from "psi" on ----
    raw = [l for l in open(os.path.join(HERE, "../../docs/gate4/s2b_usbh_records.txt")).read().split("\n") if re.search(r" #\d+$", l)]
    S2B = raw[next(k for k, l in enumerate(raw) if l.startswith("[USBH] psi")):]
    sq = lambda l: int(re.search(r"#(\d+)$", l).group(1))
    tt = lambda l: int(re.search(r" t=(\d+) ", l).group(1))
    def reseq(L): return [re.sub(r"#\d+$", "#%d" % (k + 1), l) for k, l in enumerate(L)]       # G1: the sequence kept whole
    def tsort(L): return sorted(L, key=tt)                                                       # stable: records in capture order by t
    def xsb(n=43447, cut=140): return lambda t: "0:9,1:802,2:138,3:%d" % (n if t >= cut else 0)   # the real capture's last values
    def sb(L, end=495, xs=None, **kw): return wrap(reseq(L), end=end, xs=xs or xsb(), **kw)
    def blk(slot, port, addr_t, vid, pid, ifcls="3/0/0", rdlen=49, rd=None, speed="fs"):         # reset, addr, hid, dev, if of one enumeration on hub port <port>
        h = ("rd=%s" % rd) if rd else "rdlen=%d rdsum=0x00000001" % rdlen
        return ["[USBH] port t=%d hub=0.%d ev=reset speed=%s st=0x0103 ch=0x0010 #0" % (addr_t - 12, port, speed),
                "[USBH] addr t=%d slot=%d addr=%d speed=%s sctx=1 port=hub=0.%d #0" % (addr_t, slot, slot + 1, speed, port),
                "[USBH] hid t=%d slot=%d if=0 %s #0" % (addr_t + 6, slot, h),
                "[USBH] dev t=%d slot=%d id=4 addr=%d speed=%s root=1 route=0x%05x parent=0.%d vid=0x%04x pid=0x%04x bcd=0x0100 cls=0/0/0 mps0=64 cfg=1 len=41 #0" % (
                    addr_t + 6, slot, slot + 1, speed, port, port, vid, pid),
                "[USBH] if t=%d slot=%d if=0 cls=%s ep=0x81 mps=8 bint=8 ival=6 ring=A ce=1 #0" % (addr_t + 6, slot, ifcls)]
    def after_seq(L, n, new):
        o = []
        for l in L:
            o.append(l)
            if sq(l) == n: o += new
        return o
    TL = lambda out: "\n".join(out)
    # (t1) THE S2b CAPTURE, --demo si --kbd si
    case("(t1) the S2b capture", sb(S2B), "si", 0, [
        "read_s2.py revision 7 (lineages)", "T2 PASS three HID lineages alive at once: mouse={046d:c05a} links -; keyboard={3151:4011} links -; joystick={0738:2217,0079:181c} links bc",
        "T3 PASS reports: mouse 802, keyboard 138, joystick 57801", "T4 PASS the joystick unplugged at t=119293 ms (disconnect #47)", "T5 PASS replugged: slot 3, 43447 reports after",
        "T6 PASS", "H22 INFO", "the replug on 2 (", "H32 INFO rd=dropped cc=6, then re-enumerated as 0738:2217 with its descriptor asked (rdlen=49)",
        "H33 INFO #29 on hub=0.4: re-enumerated as 0738:2217; the identity before the change not recorded", "S2 VERDICT PASS"])
    # (t2) (t1) with xs's 3:<n> at 0 throughout -> T5 FAIL, the replugged joystick sent no report
    case("(t2) the replug sends no report", sb(S2B, xs=xsb(0)), "si", 1, ["T5 FAIL the replugged joystick sent no report"])
    # (t3) (t1) cut after #46, end=120, xs's 3:<n> = 14354 from t=115 (the slot still held by 0738:2217) -> T3 PASS, T4 FAIL, T5 FAIL, VERDICT FAIL (T4, T5)
    case("(t3) cut after #46, end=120", sb([l for l in S2B if sq(l) <= 46], end=120, xs=lambda t: "0:9,1:802,2:138,3:%d" % (14354 if t >= 115 else 0)), "si", 1,
         ["T3 PASS reports: mouse 802, keyboard 138, joystick 14354", "T4 FAIL", "T5 FAIL", "S2 VERDICT FAIL (T4, T5)"])
    # (t4) a second candidate: after #14 the mouse's own drop, its gone and its re-enumeration keeping rdlen=52 -> (c) ties nothing
    mouse2 = lambda tn: ["[USBH] hid t=%d slot=1 if=0 rd=dropped cc=6 #0" % tt(tn), "[USBH] gone t=%d slot=1 reason=detach xfer=0 #0" % tt(tn),
                         "[USBH] addr t=%d slot=1 addr=2 speed=ls sctx=2 port=hub=0.1 #0" % (tt(tn) + 5)]
    L4 = []
    for l in S2B:
        L4.append(l)
        if sq(l) == 14: L4 += mouse2(l)
    case("(t4) two candidates: (c) ties nothing", sb(L4), "si", 1, ["T2 PASS", "device 0738:2217={0738:2217} links b", "joystick={0079:181c} links -", "T3 PASS reports: mouse 802, keyboard 138, device 0738:2217 14354",
         "T4 FAIL", "T5 FAIL"])
    # (t5) the nominal capture, the MOUSE unplugged and replugged at t > 20 s, the joystick never unplugged -> T4 FAIL, T5 FAIL
    base5 = [l for l in n3 if sq(l) <= 29]
    mouse5 = ["[USBH] port t=30000 hub=0.2 ev=disconnect speed=- st=0x0100 ch=0x0001 #0", "[USBH] gone t=30000 slot=2 reason=detach xfer=100 #0",
              "[USBH] port t=35000 hub=0.2 ev=connect speed=- st=0x0101 ch=0x0001 #0",
              "[USBH] port t=35100 hub=0.2 ev=reset speed=ls st=0x0303 ch=0x0010 #0", "[USBH] addr t=35112 slot=2 addr=3 speed=ls sctx=2 port=hub=0.2 #0",
              "[USBH] hid t=35113 slot=2 if=0 rdlen=52 rdsum=0x00001542 #0",
              "[USBH] dev t=35113 slot=2 id=3 addr=3 speed=ls root=1 route=0x00002 parent=0.2 vid=0x1209 pid=0x0002 bcd=0x0110 cls=0/0/0 mps0=8 cfg=1 len=34 #0",
              "[USBH] if t=35113 slot=2 if=0 cls=3/1/2 ep=0x81 mps=4 bint=10 ival=6 ring=A ce=1 #0"]
    case("(t5) the mouse unplugged and replugged, the joystick never", wrap(reseq(base5 + mouse5), end=150, xs=x4), "si", 1, ["T4 FAIL", "T5 FAIL"])
    # (t6) the non-boot mouse with (t1)'s joystick records (the S2b capture, its mouse not a boot mouse): T2-T5 PASS, three lineages, VERDICT PASS
    case("(t6) a non-boot mouse beside (t1)'s joystick", sb([l.replace("cls=3/1/2", "cls=3/0/0") for l in S2B]), "si", 0,
         ["T2 PASS", "keyboard={3151:4011} links -", "joystick={0738:2217,0079:181c} links bc", "device 046d:c05a={046d:c05a} links -", "T3 PASS", "T4 PASS", "T5 PASS", "S2 VERDICT PASS"])
    # (t7) (t1) with the replug's slot ending in gone reason=abandon after its reports -> T6 FAIL naming the joystick
    case("(t7) the replug abandoned", sb(after_seq(S2B, 77, ["[USBH] gone t=300000 slot=3 reason=abandon xfer=43447 #0"])), "si", 1, ["T6 FAIL abandoned: joystick"])
    # (t8) a fold at t > 20 s with its re-enumeration, no disconnect record -> T4 FAIL: a fold is not an unplug
    fold8 = ["[USBH] port t=30000 hub=0.3 ev=connect speed=- st=0x0101 ch=0x0001 #0", "[USBH] gone t=30000 slot=3 reason=detach xfer=131 #0"] + blk(3, 3, 30300, 0x79, 0x181c, rdlen=107)
    case("(t8) a fold at 30 s, no disconnect", wrap(reseq(tsort(base5 + fold8)), end=150, xs=x4), "si", 1, ["T4 FAIL", "S2 VERDICT FAIL (T4, T5)"])
    # (t9) a fold whose next enumeration has no addr record -> H33 REFUTED "no addr record"
    n36gone = [l for l in n36 if sq(l) <= 29] + ["[USBH] port t=838 hub=0.4 ev=reset speed=fs st=0x0103 ch=0x0010 #30"]
    case("(t9) a fold, no addr record after it", wrap(n36gone, xs=lambda t: "0:%d,1:%d,2:%d" % (t, t, t)), "si", None, ["H33 REFUTED #27 on hub=0.4: after the detach no addr record"])
    # (t10) two identical devices: a second 0738:2217 on a free port, alive at the same time as the first -> T2 FAIL
    two = blk(4, 2, 5000, 0x0738, 0x2217) + ["[USBH] port t=100000 hub=0.2 ev=disconnect speed=- st=0x0100 ch=0x0001 #0", "[USBH] gone t=100000 slot=4 reason=detach xfer=500 #0"]
    case("(t10) two identical devices", sb(tsort(S2B + two)), "si", 1, ["T2 FAIL joystick: two instances alive at once (0738:2217,0738:2217)"])
    # (t11) a stranger after a real unplug (review 3's t11b): #32-#36 and #47-#48 removed; after #31 a disconnect, a connect, a new 3/0/0 device (abcd:0001) on slot 4
    L11 = [l for l in S2B if not (32 <= sq(l) <= 36 or sq(l) in (47, 48))]
    new11 = ["[USBH] port t=1300 hub=0.4 ev=disconnect speed=- st=0x0100 ch=0x0001 #0", "[USBH] port t=1400 hub=0.4 ev=connect speed=- st=0x0101 ch=0x0001 #0"] + blk(4, 4, 1500, 0xabcd, 0x0001, rdlen=40)
    L11 = after_seq(L11, 31, new11)
    case("(t11) a stranger after a real unplug", sb(L11, xs=lambda t: "0:9,1:802,2:138,3:%d,4:%d" % (43447 if t >= 140 else 0, 1000 if t >= 5 else 0)), "si", None,
         ["T2 PASS", "device abcd:0001={abcd:0001} links -", "joystick={0079:181c} links c"])
    # (t12) a late-dropped device with its own dev record (N45's signature) on port 2, between 20 s and 119 s: Y is its own lineage "ab", the joystick lineage stays "bc"
    Y = (blk(4, 2, 30300, 0x1234, 0x5678, rd="stall") + ["[USBH] port t=31000 hub=0.2 ev=connect speed=- st=0x0101 ch=0x0001 #0", "[USBH] gone t=31000 slot=4 reason=detach xfer=0 #0"]
         + blk(4, 2, 32300, 0x1234, 0x5678, rd="skip") + ["[USBH] port t=100000 hub=0.2 ev=disconnect speed=- st=0x0100 ch=0x0001 #0", "[USBH] gone t=100000 slot=4 reason=detach xfer=77 #0"])
    case("(t12) a late-dropped device with its own dev record", sb(tsort(S2B + Y)), "si", 0, ["device 1234:5678={1234:5678} links ab", "joystick={0738:2217,0079:181c} links bc",
         "T2 PASS", "T3 PASS", "T4 PASS", "T5 PASS", "T6 PASS", "S2 VERDICT PASS"])
    # (t13) (t4) with the mouse's re-enumeration logging rd=skip: it ties at its own drop and consumes that candidate, so #57 finds one candidate and ties
    L13 = [l.replace("rdlen=52 rdsum=0x00000a20", "rd=skip") if " hid " in l and "rdlen=52" in l else l for l in L4]
    case("(t13) the consumed candidate", sb(L13), "si", 0, ["mouse={046d:c05a} links c", "joystick={0738:2217,0079:181c} links bc", "T2 PASS", "T3 PASS", "T4 PASS", "T5 PASS", "T6 PASS", "S2 VERDICT PASS"])
    # (t14) (t1) with a status line at t=130 reporting lost=1 (before #57) -> (c) ties nothing: the replug is its own lineage, T4 and T5 FAIL
    L14 = sb(S2B)
    L14 = [l.replace(" lost=0 ", " lost=1 ") if STATUS.match(l) and int(STATUS.match(l).group(1)) == 130 else l for l in L14]
    case("(t14) a lost record before the skip", L14, "si", 1, ["joystick={0079:181c} links -", "T4 FAIL", "T5 FAIL"])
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
        print("usage: read_s2.py <capture> --demo si|no --kbd si|no [--s1 <capture>] [--s1-reader <read_s1.py>] [--cck SAME|DIFFERS]"); return 2
    kbd = opt("--kbd")
    if kbd not in ("si", "no"):
        print("usage: --kbd required (read_s2.py <capture> --demo si|no --kbd si|no ...)"); return 2
    code, out = run(load(cap), demo, kbd, opt("--cck"), opt("--s1"), opt("--s1-reader"))
    print("\n".join(out))
    return code


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
