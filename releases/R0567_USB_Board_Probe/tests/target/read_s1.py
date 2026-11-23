#!/usr/bin/env python3
# read_s1.py - R0567 Gate 3 (ADR-0089 D8.6, D9; spec 8; T-READ): THE SITTING'S READER. Model in force: Opus 5.5.
#
# Reads the capture of sitting S1 (r0567_s1_usbprobe.log), strips CR, ignores every line that is not the probe's except the boot rows
# below, and prints one line per row - "<row> <PASS|FAIL|CONFIRMED|REFUTED|NOT-REACHED|INFO> <meaning, with the values>" - with the
# meanings fixed in spec 7 before the sitting; then "S1 VERDICT PASS", "S1 VERDICT FAIL (<rows>)" or "S1 VERDICT INVALID (<reason>)".
# Exit codes: 0 PASS, 1 FAIL, 3 INVALID, 2 a malformed capture (printed "S1 VERDICT INVALID (malformed at line <n>)": for the sitting a
# malformed capture IS INVALID, Gate 2 C-11); 4 a usage error. His two observations are arguments (--desktop yes|no --pointer yes|no);
# the reader does not invent them. The hypotheses never enter the verdict (ADR-0089 D8.6).
#
# Revision 5 (ADR-0089 Amendment A1, RATIFIED by Francesco 2026-11-23, A1.11 (a); spec revision 5 section 8; delta B4): the capture of
# sitting S1b (r0567_s1b_usbprobe.log). FORMS: L1 gains isr_a; L2 is SW_INIT_1 alone with its t_us and isr_a; L3 hdbg=<..|none> and
# isr_a; the new L3r (the block after its release); L4 gains isr_a; L11 gains cmd0 (the pre-sizing Command write). SEQ: S0's one marker
# "S0 rd swinit", S1r's seven "S1 rd <name>" markers then L3r; LF -> LD only past "M7 notify A" (DISABLE from the first notify on, A1.11
# (a)). Rows: L2, L3r and CMD0 INFO; H1, H3, H15, H18 as spec 8 revision 5; SE worded "an SError pending by L<k>"; E2 on L9/L10. The
# verdict rules are unchanged. The revision-4 reader, the one that read S1, stays reachable in git at 8b2642d9 (sha256 6ec2d925...);
# this reader reports a revision-4 capture malformed (exit 2), which its selftest pins (B5).
#
# Usage: python3 -I -B read_s1.py <capture> --desktop yes|no --pointer yes|no
#        python3 -I -B read_s1.py --selftest [<golden-dir>]     (default: ../host/golden beside this file)
import os, re, sys

TH = 0x138C0
BANNER = "=== Aminds IMAGE: "


def parse_kv(rest):
    """key=value tokens; the values of reason= and name= may hold spaces (spec 7: 'reason=dma window', 'name=USB ')"""
    d = {}
    m = re.search(r"\bname=(.{4})(?= port=)", rest)
    if m:
        d["name"] = m.group(1)
        rest = rest[:m.start()] + rest[m.end():]
    m = re.search(r"\breason=(.*?)(?= (?:t_us|isr_a|code)=|$)", rest)
    if m:
        d["reason"] = m.group(1)
        rest = rest[:m.start()] + rest[m.end():]
    for k, v in re.findall(r"([a-z0-9_]+)=(\S+)", rest):
        d[k] = v
    return d


H8 = r"0x[0-9a-f]{8}"
H16 = r"0x[0-9a-f]{16}"
WR = H8 + "/" + H8
D = r"[0-9]+"
B = r"[01]"
FORMS = [   # (kind, the line's exact form after "[USBP] ") - spec 7
    ("L0", r"start r0567 rc=0x00000000fd500000 xb=0x0000000600000000 dma=%s dma_len=%s cntfrq=%s isr_a=%s" % (H16, D, D, B)),
    ("L1", r"board fw=%s fw_code=%s fw_tag=%s rev=%s rev_code=%s rev_tag=%s isr_a=%s" % ((H8,) * 6 + (B,))),
    ("M", r"> S([0-9]+) (.+)"),
    ("L2", r"rc pre swinit=%s t_us=%s isr_a=%s" % (H8, D, B)),
    ("L3", r"rc reset swinit=%s hdbg=(%s|none) ok=%s isr_a=%s" % (H8, H8, B, B)),
    ("L3r", r"rc released rev=%s status=%s hdbg=%s miscctl=%s id=%s class=%s hdr=%s t_us=%s isr_a=%s" % ((H8,) * 7 + (D, B))),
    ("L4", r"rc cfg miscctl=%s bar1=%s bar2=%s bar2hi=%s bar3=%s linkcap=%s idval3=%s win0lo=%s win0hi=%s bl=%s bh=%s lh=%s vreg1=%s "
           r"status=%s mode=(rc|ep) diff=\S+ isr_a=%s" % ((WR,) * 13 + (H8, B))),
    ("L5", r"link up=%s t_us=%s status=%s isr_a=%s" % (B, D, H8, B)),
    ("L6", r"ssc set=(1|0|err) ssc=%s pll=%s lnksta=0x[0-9a-f]{4}" % (B, B)),
    ("L7", r"bridge id=%s class=%s hdr=%s bus=%s mem=%s cmd=%s diff=\S+" % (H8, H8, H8, WR, WR, WR)),
    ("L8", r"vl805 pre id=%s t_us=%s class=%s hdr=%s bar0=%s bar1=%s cmd=%s w50=%s w60=%s pre=%s isr_a=%s" % (H8, D, H8, H8, H8, H8, H8, H8, H8, B, B)),
    ("L9", r"notify form=A req=0 code=%s tag=%s val=%s rt_us=%s recognised=%s link=(up|bounced|down) t_down_us=(%s|none) t_up_us=(%s|none) "
           r"status=%s id=(%s|none) cmd=(%s|none) w50=(%s|none) evidence=(%s|none) pre=%s isr_a=%s" % (H8, H8, H8, D, B, D, D, H8, H8, H8, H8, B, B, B)),
    ("L10", r"notify form=B req=4 reason=(unrecognised|no-evidence) code=%s tag=%s val=%s rt_us=%s recognised=%s link=(up|bounced|down) "
            r"t_down_us=(%s|none) t_up_us=(%s|none) status=%s id=(%s|none) cmd=(%s|none) w50=(%s|none) evidence=(%s|none) pre=%s isr_a=%s"
            % (H8, H8, H8, D, B, D, D, H8, H8, H8, H8, B, B, B)),
    ("L9b", r"rc post form=(A|B) bar2=%s bar2hi=%s win0lo=%s win0hi=%s bl=%s bh=%s lh=%s miscctl=%s bus=%s mem=%s cmd=%s diff=\S+" % ((H8,) * 11)),
    ("L11", r"xhci form=(A|B) cmd0=%s bar0_size=%s bar0=%s bar1=%s cmd=%s caplen=0x[0-9a-f]{2} hciver=0x[0-9a-f]{4} cnr_us=(%s|timeout|notpolled) alive=%s"
            % (WR, D, WR, WR, WR, D, B)),
    ("L12", r"caps hcs1=%s hcs2=%s hcs3=%s hcc1=%s dboff=%s rtsoff=%s hcc2=%s slots=%s intrs=%s ports=%s ist=%s erstmax=%s spb=%s spr=%s ac64=%s "
            r"csz=%s ppc=%s xecp=0x[0-9a-f]{4}" % ((H8,) * 7 + (D,) * 6 + (B,) * 4)),
    ("L13", r"op usbcmd=%s usbsts=%s pagesize=%s crcr=%s dcbaap=%s config=%s" % ((H8,) * 6)),
    ("L14end", r"xcap end n=%s slottype_used=%s" % (D, D)),
    ("L14", r"xcap n=%s id=%s off=0x[0-9a-f]{4} d0=%s d1=%s d2=%s d3=%s( major=%s minor=%s name=.{4} port=%s count=%s hso=%s ihi=%s hlc=%s blc=%s "
            r"psic=%s slottype=%s)?" % (D, D, H8, H8, H8, H8, D, D, D, D, B, B, B, B, D, D)),
    ("L15", r"ports pre n=%s( p[0-9]+=%s)*" % (D, H8)),
    ("L16", r"hcrst t_us=%s usbcmd=%s usbsts=%s" % (D, H8, H8)),
    ("L17r", r"mem readback dcbaa0=%s sparr0=%s erst0=%s/%s/%s/%s link=%s/%s/%s/%s diff=\S+" % ((H16, H16) + (H8,) * 8)),
    ("L17", r"mem dcbaa=%s sparr=%s sp=%s cr=%s er=%s erst=%s" % (H16, H16, D, H16, H16, H16)),
    ("L18", r"run t_us=%s usbsts=%s isr_a=%s" % (D, H8, B)),
    ("L19", r"ev idx=%s type=%s d0=%s d1=%s d2=%s d3=%s" % (D, D, H8, H8, H8, H8)),
    ("L20", r"noop code=%s slot=%s ptr=%s t_us=%s" % (D, D, H16, D)),
    ("L21", r"enslot code=%s slot=%s ptr=%s t_us=%s" % (D, D, H16, D)),
    ("L22", r"ports post n=%s( p[0-9]+=%s)*" % (D, H8)),
    ("L23", r"stop t_us=(%s|timeout) usbsts=%s" % (D, H8)),
    ("LD", r"disable rs=(0|skipped) why=(none|link|caplen|cnr|hcrst|unreadable) hch=(1|timeout|unreadable|skipped) cmd=(%s|link-lost) t_us=%s" % (WR, D)),
    ("L24", r"RESULT (PASS|FAIL step=S[0-9]+ reason=.+) isr_a=%s isr_base=%s" % (B, B)),
    ("LF", r"FAIL S[0-9]+ reason=.+ t_us=%s" % D),
    ("END", r"end"),
]
FORMS = [(k, re.compile(r"^" + f + r"$")) for k, f in FORMS]

# the G1 state machine (spec 8): the expected sequence, with the optional form-B block and the repeating L14 / L19
S1R = ["M1 rd rev", "M1 rd status", "M1 rd hdbg", "M1 rd miscctl", "M1 rd id", "M1 rd class", "M1 rd hdr"]   # A1.4: one marker per read
SEQ = ["L0", "L1", "M0 rd swinit", "L2", "M1 reset", "L3"] + S1R + ["L3r", "M2 rc cfg", "L4", "M3 perst release", "L5", "M4 ssc", "L6", "M5 bridge", "L7",
       "M6 vl805 id", "L8", "M7 notify A", "L9", "L9b", "M8 bar0", "M8 xhci alive", "L11", "M9 caps", "L12", "L13", "M9 xcap", "L14*",
       "L14end", "M9 ports", "L15", "M10 hcrst", "L16", "M11 mem", "L17", "L17r", "M11 run", "L18", "M12 noop", "L19*", "L20", "M12 enslot",
       "L19*", "L21", "M13 ports", "L19*", "L22", "M13 stop", "L23", "LD", "L24", "END"]
B_BLOCK = ["M7 notify B", "L10", "L9b"]


class Malformed(Exception):
    pass


def classify(text):
    for k, rx in FORMS:
        m = rx.match(text)
        if m:
            if k == "M":
                return "M%s %s" % (m.group(1), m.group(2)), m
            return k, m
    return None, None


def grammar(probe):
    """probe = [(line number, text after '[USBP] ')]; returns the parsed records, the end state ('END' or 'HANG(<marker>)'), or raises"""
    recs, i, state, n14, after_lf = [], 0, 0, 0, None
    seq = list(SEQ)
    for ln, text in probe:
        kind, m = classify(text)
        if kind is None:
            raise Malformed(ln)
        recs.append((kind, text, ln))
        if after_lf is not None:   # LF -> [LD] -> L24(FAIL) -> END
            want = after_lf.pop(0) if after_lf else None
            if kind == "LD" and want == "LD?":
                continue
            if want == "LD?":
                want = after_lf.pop(0) if after_lf else None
            if kind != want or (kind == "L24" and not text.startswith("RESULT FAIL")):
                raise Malformed(ln)
            continue
        if kind == "LF":
            # revision 5 (A1.11 (a)): DISABLE runs on every FAIL once the first notify was sent, so LD follows iff the state is past
            # M(S7 notify A); from L3 (FAIL S1 "bridge reset") and from L0 (FAIL S0 "dma window") no notify was sent: LF -> L24 -> END
            if "M7 notify A" in seq[:state]:
                after_lf = ["LD", "L24", "END"]
            else:
                after_lf = ["L24", "END"]
            continue
        # the normal path
        while state < len(seq):
            want = seq[state]
            if want.endswith("*"):
                if kind == want[:-1]:
                    n14 += kind == "L14"
                    if n14 > 32:
                        raise Malformed(ln)
                    break
                state += 1
                continue
            if want == "M8 bar0" and kind == "M7 notify B" and seq[state - 1] == "L9b" and "M7 notify B" not in seq:
                seq[state:state] = B_BLOCK
                want = seq[state]
            if kind == want:
                state += 1
                break
            raise Malformed(ln)
        else:
            raise Malformed(ln)
    if after_lf:
        last = recs[-1][0] if recs else None
        if last and last.startswith("M"):
            return recs, "HANG(%s)" % last[1:]
        return recs, "CUT"
    if recs and recs[-1][0] == "END":
        return recs, "END"
    if recs and recs[-1][0].startswith("M"):
        return recs, "HANG(%s)" % recs[-1][0][1:]
    return recs, "CUT"


def read(lines, desktop, pointer):
    """returns (rows, verdict line, exit code)"""
    rows = []
    out = rows.append
    banners = [l for l in lines if l.startswith(BANNER)]
    probe = [(n + 1, l[len("[USBP] "):]) for n, l in enumerate(lines) if l.startswith("[USBP] ")]
    fatal = [l for l in lines if l.startswith("[SMP] FATAL")]
    warn = [l for l in lines if "WARNING flip-mbox" in l]
    # INVALID (ii), (iii), (i): before the grammar
    inv = None
    if len(banners) != 1:
        inv = "%d image banners (want exactly one)" % len(banners)
    elif " usb-probe=on" not in banners[0]:
        inv = "the banner lacks usb-probe=on (the wrong image)"
    elif not probe or not probe[0][1].startswith("start r0567 "):
        inv = "no [USBP] start line"
    if inv:
        return rows, "S1 VERDICT INVALID (%s)" % inv, 3
    try:
        recs, end = grammar(probe)
    except Malformed as e:
        out("G1 FAIL the capture does not follow spec 8's grammar at line %d" % e.args[0])
        return rows, "S1 VERDICT INVALID (malformed at line %d)" % e.args[0], 2
    out("G1 PASS the probe's lines follow spec 8's grammar (%d lines, end state %s)" % (len(recs), end))
    R = {}
    for k, t, ln in recs:
        R.setdefault(k, []).append(parse_kv(t))
    one = lambda k: (R.get(k) or [None])[0]
    endline = None
    for n, l in enumerate(lines):
        if l.startswith("[USBP] end"):
            endline = n
    ks = [l for n, l in enumerate(lines) if endline is not None and n > endline and " fifo_empty_drains=" in l]
    # INVALID (iv), (v)
    if end.startswith("HANG") and desktop == "yes":
        return rows, "S1 VERDICT INVALID (the capture ends in %s while he reports the desktop: the capture lost lines)" % end, 3
    if end == "CUT" and not fatal:
        return rows, "S1 VERDICT INVALID (the capture is cut short: no [USBP] end, no marker last, no FATAL)", 3
    fails = []

    def row(name, status, text):
        out("%s %s %s" % (name, status, text))
        if status == "FAIL":
            fails.append(name)

    def nr(name, what):
        out("%s NOT-REACHED %s" % (name, what))

    l0 = one("L0")
    lf = one("LF")
    row("L0", "FAIL" if lf and lf.get("reason") == "dma window" else "PASS",
        "the probe image booted; dma=%s dma_len=%s; isr_a=%s (the baseline)%s" % (l0["dma"], l0["dma_len"], l0["isr_a"],
        "; FAIL S0 dma window: the block is not below 0xC0000000" if lf and lf.get("reason") == "dma window" else ""))
    l1 = one("L1")
    if l1:
        row("L1", "INFO", "firmware 0x%s, board revision %s, isr_a=%s" % (l1["fw"][2:], l1["rev"], l1["isr_a"]))
    else:
        nr("L1", "board facts")
    l2 = one("L2")
    if l2:
        sw = int(l2["swinit"], 16)
        row("L2", "INFO", "SW_INIT_1 as the firmware left it (an SD-card handover): swinit=%s (bridge reset %d, PERST# %d); the read took %s us; isr_a=%s"
            % (l2["swinit"], (sw >> 1) & 1, sw & 1, l2["t_us"], l2["isr_a"]))
    else:
        nr("L2", "the reset register before it is touched")
    l3r = one("L3r")
    if l3r:
        row("L3r", "INFO", "the block after its release (PERST# asserted, nothing configured): %s; the seven reads took %s us; isr_a=%s"
            % (" ".join("%s=%s" % (k, l3r[k]) for k in ("rev", "status", "hdbg", "miscctl", "id", "class", "hdr")), l3r["t_us"], l3r["isr_a"]))
    else:
        nr("L3r", "the block after its release")
    for k, text in (("L3", "the reset bits read back"), ("L6", "spread spectrum and link status"),
                    ("L7", "the bridge header"), ("L12", "the capability registers"), ("L13", "the operational registers before S10"),
                    ("L15", "the ports before Run"), ("L17", "the addresses given to the controller"), ("L22", "the ports after Run"),
                    ("L23", "Stop")):
        v = one(k)
        if v is None:
            nr(k, text)
        else:
            row(k, "INFO", "%s: %s" % (text, " ".join("%s=%s" % kv for kv in list(v.items())[:12])))
    l4 = one("L4")
    if l4:
        row("L4", "PASS" if l4["mode"] == "rc" else "FAIL", "mode=%s diff=%s" % (l4["mode"], l4["diff"]))
    else:
        nr("L4", "the root complex's configuration")
    l5 = one("L5")
    if l5:
        row("L5", "PASS" if l5["up"] == "1" else "FAIL", "link up=%s after %s us (%s)" % (l5["up"], l5["t_us"],
            "within 200 ms" if int(l5["t_us"]) <= 200000 else "later than 200 ms"))
    else:
        nr("L5", "the link")
    l8 = one("L8")
    if l8:
        row("L8", "PASS" if l8["id"] != "0xffffffff" else "FAIL", "the VL805 id=%s, w50 before the notify %s, pre=%s" % (l8["id"], l8["w50"], l8["pre"]))
    else:
        nr("L8", "the VL805")
    l9, l10 = one("L9"), one("L10")
    if l9:
        row("L9", "FAIL" if l9["link"] == "down" else "INFO", "form A recognised=%s link=%s evidence=%s w50=%s" % (l9["recognised"], l9["link"], l9["evidence"], l9["w50"]))
    else:
        nr("L9", "the notify")
    if l10:
        row("L10", "FAIL" if l10["link"] == "down" else "INFO", "form B sent, reason=%s; recognised=%s evidence=%s w50=%s%s" % (l10["reason"], l10["recognised"],
            l10["evidence"], l10["w50"], "; B sent, need not shown" if l10["reason"] == "no-evidence" and l9 and l9["recognised"] == "1" else ""))
    else:
        row("L10", "INFO", "absent: form B was not sent" if l9 else "not reached")
    posts = R.get("L9b") or []
    row("L9b", "INFO", "; ".join("form %s diff=%s" % (p["form"], p["diff"]) for p in posts) if posts else "not printed")
    l11 = one("L11")
    if l11:
        row("L11", "PASS" if l11["alive"] == "1" else "FAIL", "controller alive=%s hciver=%s caplen=%s cnr_us=%s" % (l11["alive"], l11["hciver"], l11["caplen"], l11["cnr_us"]))
    else:
        nr("L11", "the controller")
    if l11:   # A1.11 (a.2): the pre-sizing Command write's readback, an INFO row, never a verdict term (Gate 2 attempt 3 C-3)
        c0 = int(l11["cmd0"].split("/")[1], 16)
        row("CMD0", "INFO", "the pre-sizing Command write read back 0x%08x, bits 1-2 = %d%d" % (c0, (c0 >> 1) & 1, (c0 >> 2) & 1))
    else:
        nr("CMD0", "the pre-sizing Command write")
    x14 = R.get("L14") or []
    row("L14", "INFO" if one("L14end") else "NOT-REACHED", "%d extended capabilities" % len(x14))
    l16 = one("L16")
    if l16:
        s = int(l16["usbsts"], 16)
        ok = (s & 1) == 1 and (s & 4) == 0 and (s & 0x1000) == 0 and (s & 0x800) == 0
        row("L16", "PASS" if ok else "FAIL", "after HCRST usbsts=%s (HCH=1, HSE=0, HCE=0, CNR=0 wanted)" % l16["usbsts"])
    else:
        nr("L16", "the controller reset")
    l17, l17r = one("L17"), one("L17r")
    if l17r:
        row("L17r", "PASS" if l17r["diff"] == "none" else "FAIL", "the structures read back, diff=%s" % l17r["diff"])
    else:
        nr("L17r", "the structures' readback")
    l18 = one("L18")
    if l18:
        s = int(l18["usbsts"], 16)
        row("L18", "PASS" if (s & 1) == 0 and (s & 4) == 0 and (s & 0x1000) == 0 else "FAIL", "after Run usbsts=%s isr_a=%s" % (l18["usbsts"], l18["isr_a"]))
    else:
        nr("L18", "Run")
    evs = R.get("L19") or []
    row("L19", "INFO", "%d events%s" % (len(evs), "".join("; type 34 port %d code %d" % (int(e["d0"], 16) >> 24, int(e["d2"], 16) >> 24)
                                                        for e in evs if e["type"] == "34")[:300]))
    cr = int(l17["cr"], 16) if l17 else None
    l20, l21 = one("L20"), one("L21")
    if l20:
        ok = l20["code"] == "1" and l20["slot"] == "0" and cr is not None and int(l20["ptr"], 16) == cr
        row("L20", "PASS" if ok else "FAIL", "No Op code=%s slot=%s ptr=%s (want 1, 0, cr)" % (l20["code"], l20["slot"], l20["ptr"]))
    else:
        nr("L20", "the No Op")
    if l21:
        ok = l21["code"] == "1" and l21["slot"] == "1" and cr is not None and int(l21["ptr"], 16) == cr + 16
        row("L21", "PASS" if ok else "FAIL", "Enable Slot code=%s slot=%s ptr=%s (want 1, 1, cr + 16)" % (l21["code"], l21["slot"], l21["ptr"]))
    else:
        nr("L21", "the Enable Slot")
    ld = one("LD")
    if ld:
        okc = ld["cmd"] != "link-lost" and (int(ld["cmd"].split("/")[1], 16) & 6) == 0
        ok = ((ld["rs"] == "0" and ld["hch"] == "1") or ld["rs"] == "skipped") and okc
        row("LD", "PASS" if ok else "FAIL", "disable rs=%s why=%s hch=%s cmd=%s" % (ld["rs"], ld["why"], ld["hch"], ld["cmd"]))
    else:
        nr("LD", "the stop-and-disable")
    l24 = one("L24")
    res = None
    if l24:
        res = recs[[k for k, _, _ in recs].index("L24")][1]
        row("L24", "PASS" if res.startswith("RESULT PASS") else "FAIL", res)
    else:
        nr("L24", "the RESULT (%s)" % end)
    # SError (D8.3; Gate 2 C-6)
    isr = [(k, d["isr_a"]) for k, t, _ in recs for d in [parse_kv(t)] if "isr_a" in d]
    serror_unreadable = l0["isr_a"] == "1"
    if serror_unreadable:
        row("SE", "INFO", "SError UNREADABLE (pending before the probe)")
    else:
        late = [k for k, a in isr[1:] if a == "1"]
        row("SE", "FAIL" if late else "PASS", "every isr_a after L0 is 0" if not late else "an SError pending by %s" % late[0])   # A1.7
    # the hypotheses (they never enter the verdict)
    hyp(out, R, recs, end, fatal, l0)
    # E1, boot rows
    for k in ("L9", "L10"):   # E2 (A1.11): the notify's effect on the device's Command register; INFO, never a verdict term
        v = one(k)
        if v is None:
            continue
        if v["cmd"] == "none":
            out("E2 INFO %s: not applicable (cmd=none: the link down, nothing read on bus 1)" % k)
        else:
            c = int(v["cmd"], 16)
            out("E2 INFO %s: the notify set the device's memory space / bus master (cmd bits 1-2 = %d%d; cmd=%s)" % (k, (c >> 1) & 1, (c >> 2) & 1, v["cmd"]))
    out("E1 %s" % ("INFO evidence pre-existing: the controller was read without a proven load (ADR-0089 D6.2 (4))" if l8 and l8["pre"] == "1"
                   else "INFO pre=0 (no flag)" if l8 else "NOT-REACHED"))
    row("B1", "FAIL" if fatal else "PASS", "no [SMP] FATAL line" if not fatal else fatal[0][:120])
    row("B2", "FAIL" if warn else "PASS", "no WARNING flip-mbox line" if not warn else warn[0][:120])
    row("B3", "PASS" if len(ks) >= 3 else "FAIL", "%d Kickstart status lines after [USBP] end (at least 3 wanted)" % len(ks))
    row("B4", "PASS", "the banner carries usb-probe=on")
    row("D1", "PASS" if desktop == "yes" else "FAIL", "his report: Workbench 1.3 at the desktop: %s" % desktop)
    row("D2", "PASS" if pointer == "yes" else "FAIL", "his report: the pointer moves with the mouse: %s" % pointer)
    # the verdict
    first = None
    if fatal:
        first = "FATAL (%s)" % fatal[0][:80]
    elif end.startswith("HANG"):
        first = end
    elif res and not res.startswith("RESULT PASS"):
        first = res.replace("RESULT ", "RESULT ").split(" isr_a=")[0]
    if first:
        return rows, "S1 VERDICT FAIL (%s)" % ", ".join([first] + [f for f in fails if f not in ("L24",)][:6]), 1
    if fails:
        return rows, "S1 VERDICT FAIL (%s)" % ", ".join(fails), 1
    return rows, "S1 VERDICT PASS", 0


def hyp(out, R, recs, end, fatal, l0):
    one = lambda k: (R.get(k) or [None])[0]
    st = lambda name, status, text: out("%s %s %s" % (name, status, text))
    l1, l2, l3, l4, l5, l6, l7, l8 = (one(k) for k in ("L1", "L2", "L3", "L4", "L5", "L6", "L7", "L8"))
    l3r = one("L3r")
    l9, l10, l11, l12, l13, l20, l21, l22 = (one(k) for k in ("L9", "L10", "L11", "L12", "L13", "L20", "L21", "L22"))
    # H1 (revision 5, A1.4): L2 AND L3r printed; a hang or a FATAL at an "S0 rd ..." or "S1 rd ..." marker REFUTES it, naming the register
    lastm = recs[-1][0] if recs and recs[-1][0].startswith("M") else None
    rdm = re.match(r"M[01] rd (\S+)$", lastm) if lastm else None
    if l2 and l3r:
        st("H1", "CONFIRMED", "the root complex's block at 0xFD50_0000 answered: SW_INIT_1 before the release (L2) and the block after it (L3r)")
    elif rdm and (end.startswith("HANG") or fatal):
        st("H1", "REFUTED", "the read of %s did not answer: %s" % (rdm.group(1), end if end.startswith("HANG") else fatal[0][:80]))
    else:
        st("H1", "NOT-REACHED", "")
    if l4 and l3:
        bad = [n for n in l4["diff"].split(",") if n != "none"]
        st("H2", "CONFIRMED" if l3["ok"] == "1" and not bad else "REFUTED", "ok=%s diff=%s" % (l3["ok"], l4["diff"]))
    else:
        st("H2", "NOT-REACHED", "")
    if l3 and l3["hdbg"] == "none":   # FAIL S1 "bridge reset" (A1.3; Gate 2 N-11)
        st("H3", "REFUTED", "bit 1 written 0 read back 1 (swinit=%s)" % l3["swinit"])
    elif l3 and l5:
        st("H3", "CONFIRMED" if l3["ok"] == "1" and l5["up"] == "1" else "REFUTED", "reset readback ok=%s, link after the release up=%s" % (l3["ok"], l5["up"]))
    else:
        st("H3", "NOT-REACHED", "")
    if l5 and l4:
        st("H4", "CONFIRMED" if l5["up"] == "1" and l4["mode"] == "rc" else "REFUTED", "STATUS=%s mode=%s" % (l5["status"], l4["mode"]))
    else:
        st("H4", "NOT-REACHED", "")
    if l8:
        st("H5", "CONFIRMED" if l8["id"] != "0xffffffff" else "REFUTED", "bus-1 configuration read id=%s" % l8["id"])
        st("H6", "CONFIRMED" if l8["id"] == "0x34831106" else "REFUTED", "id=%s (want 0x34831106)" % l8["id"])
    else:
        st("H5", "NOT-REACHED", ""); st("H6", "NOT-REACHED", "")
    if l7 and l8:
        rp = (int(l7["hdr"], 16) >> 16) & 0xFF == 0x01 and int(l7["class"], 16) >> 8 == 0x060400 and l7["diff"] == "none"
        dv = int(l8["class"], 16) >> 8 == 0x0C0330 and (int(l8["hdr"], 16) >> 16) & 0xFF == 0x00
        st("H7", "CONFIRMED" if rp and dv else "REFUTED", "root port Type 1 %s (hdr=%s class=%s diff=%s); device Type 0 %s (class=%s hdr=%s)"
           % ("as expected" if rp else "NOT as expected", l7["hdr"], l7["class"], l7["diff"], "as expected" if dv else "NOT as expected", l8["class"], l8["hdr"]))
    else:
        st("H7", "NOT-REACHED", "")
    no_ev = any(d.get("reason") == "no firmware evidence" for d in R.get("LF") or [])
    if l11 and l11["alive"] == "1":
        st("H8", "CONFIRMED", "the controller lives after form %s; %s" % (l11["form"], "A suffices" if not l10 else
           ("B sent, need not shown" if l10["reason"] == "no-evidence" and l9 and l9["recognised"] == "1" else "B was sent (A unrecognised)")))
    elif no_ev and l8 and l8["pre"] == "0":
        st("H8", "INFO", "H8/H9b NOT SEPARABLE (no configuration-space evidence after the notify)")
    elif l11:
        st("H8", "REFUTED", "the controller is silent after the notify (alive=0)")
    else:
        st("H8", "NOT-REACHED", "")
    lines9 = [x for x in (l9, l10) if x]
    if not lines9:
        st("H9a", "NOT-REACHED", ""); st("H9b", "NOT-REACHED", "")
    else:
        dec = lines9[-1]
        alive = l11 is not None and l11["alive"] == "1"
        w = dec["w50"]
        if dec["evidence"] == "1" and alive and w != "none" and int(w, 16) >= TH:
            st("H9a", "CONFIRMED", "evidence met, the controller alive, w50=%s >= 0x000138c0" % w)
        else:
            st("H9a", "INFO", "w50 %s -> %s, evidence=%s, alive=%s" % (l8["w50"] if l8 else "?", w, dec["evidence"], "1" if alive else "0"))
        pre0 = l8 is not None and l8["pre"] == "0"
        changed = [x for x in lines9 if x["w50"] not in ("none", "0xffffffff") and l8 and x["w50"] != l8["w50"]]
        if pre0 and changed and alive:
            st("H9b", "CONFIRMED", "w50 %s before, %s after, and the controller lives" % (l8["w50"], changed[0]["w50"]))
        elif pre0 and not changed:
            st("H9b", "INFO", "H8/H9b NOT SEPARABLE (w50 did not change on any notify line)")
        else:
            st("H9b", "NOT-REACHED", "pre=%s" % (l8["pre"] if l8 else "?"))
    if l11:
        st("H10", "CONFIRMED" if l11["hciver"] == "0x0100" else "REFUTED", "HCIVERSION=%s (want 0x0100)" % l11["hciver"])
    else:
        st("H10", "NOT-REACHED", "")
    if l12 and l13:
        bad = [t for t, c in (("ports=5", l12["ports"] == "5"), ("slots>=32", int(l12["slots"]) >= 32), ("csz=0", l12["csz"] == "0"),
                              ("spb>0", int(l12["spb"]) > 0), ("pagesize bit 0", int(l13["pagesize"], 16) & 1 == 1)) if not c]
        st("H11", "CONFIRMED" if not bad else "REFUTED", "ports=%s slots=%s csz=%s spb=%s pagesize=%s%s" % (l12["ports"], l12["slots"], l12["csz"], l12["spb"],
           l13["pagesize"], (" (not as expected: %s)" % ", ".join(bad)) if bad else ""))
    else:
        st("H11", "NOT-REACHED", "")
    if one("L14end"):
        p2 = [d for d in R.get("L14") or [] if d.get("id") == "2"]
        u2 = [d for d in p2 if d["major"] == "2" and d["port"] == "1" and d["count"] == "1" and d["hso"] == "1" and d["ihi"] == "1" and d["hlc"] == "0"]
        u3 = [d for d in p2 if d["major"] == "3" and d["port"] == "2" and d["count"] == "4"]
        st0 = all(d["slottype"] == "0" for d in p2)
        st("H12", "CONFIRMED" if u2 and u3 and st0 else "REFUTED", "%d Supported Protocol capabilities: USB 2 port 1 IHI %s, USB 3 ports 2-5 %s, slot type 0 %s"
           % (len(p2), "found" if u2 else "NOT found", "found" if u3 else "NOT found", "yes" if st0 else "no"))
    else:
        st("H12", "NOT-REACHED", "")
    fl = [d.get("reason") for d in R.get("LF") or []]
    if l20:
        st("H13", "CONFIRMED" if l20["code"] == "1" else "REFUTED", "the No Op completed, code=%s" % l20["code"])
    elif "noop timeout" in fl:
        st("H13", "REFUTED", "no Command Completion Event in 100 ms")
    else:
        st("H13", "NOT-REACHED", "")
    if l20 and l21:
        st("H14", "CONFIRMED" if l20["code"] == "1" and l21["code"] == "1" else "REFUTED", "No Op code=%s, Enable Slot code=%s" % (l20["code"], l21["code"]))
    elif "noop timeout" in fl or "enslot timeout" in fl:
        st("H14", "REFUTED", "a command timed out")
    else:
        st("H14", "NOT-REACHED", "")
    if l22:   # H15 (revision 5, A1.6): connected and Disabled awaiting a port reset; the speed printed, never judged (xHCI p.376)
        p1 = int(l22.get("p1", "0x0"), 16)
        psc1 = any(e["type"] == "34" and int(e["d0"], 16) >> 24 == 1 for e in R.get("L19") or [])
        f = dict(ccs=p1 & 1, ped=(p1 >> 1) & 1, pr=(p1 >> 4) & 1, pls=(p1 >> 5) & 0xF, pp=(p1 >> 9) & 1)
        okp = f == dict(ccs=1, ped=0, pr=0, pls=7, pp=1)
        why = [h for h, bad in (("the port state", not okp), ("the port-1 event", not psc1)) if bad]
        st("H15", "CONFIRMED" if psc1 and okp else "REFUTED", "p1=0x%08x CCS=%d PED=%d PR=%d PLS=%d PP=%d (want 1 0 0 7 1); a port-1 status change %s; speed %d (not judged); DR %d%s"
           % (p1, f["ccs"], f["ped"], f["pr"], f["pls"], f["pp"], "seen" if psc1 else "NOT seen", (p1 >> 10) & 0xF, (p1 >> 30) & 1,
              "" if not why else " (failed: %s)" % ", ".join(why)))
    else:
        st("H15", "NOT-REACHED", "")
    if l1:
        r = int(l1["rev"], 16)
        f = ((r >> 23) & 1, (r >> 20) & 7, (r >> 16) & 0xF, (r >> 12) & 0xF, (r >> 4) & 0xFF, r & 0xF)
        ok = f[0] == 1 and f[1] == 2 and f[3] == 3 and f[4] == 0x11 and f[5] == 5
        st("H16", "CONFIRMED" if ok else "REFUTED", "rev=%s: new-style %d, memory %d (2 = 1 GB), manufacturer %d, processor %d (3 = BCM2711), type 0x%02x (0x11 = 4B), revision %d"
           % (l1["rev"], *f))
    else:
        st("H16", "NOT-REACHED", "")
    if l2:   # H18 (A1.1): the handover state after an SD-card boot; never in the verdict, never steers the probe
        sw = int(l2["swinit"], 16)
        st("H18", "CONFIRMED" if sw & 3 == 3 else "REFUTED", "swinit=%s: bits 1:0 = %d%d (want 11: bridge reset and PERST# asserted)" % (l2["swinit"], (sw >> 1) & 1, sw & 1))
    else:
        st("H18", "NOT-REACHED", "")
    if l6:
        v = int(l6["lnksta"], 16)
        st("H17", "INFO", "lnksta=%s: speed %d, width %d (UNCONFIRMED decode: the masks were not read at the pin)" % (l6["lnksta"], v & 0xF, (v >> 4) & 0x3F))
    else:
        st("H17", "NOT-REACHED", "")


LORDER = ["G1", "L0", "L1", "L2", "L3", "L3r", "L4", "L5", "L6", "L7", "L8", "L9", "L9b", "L10", "L11", "CMD0", "L12", "L13", "L14", "L15", "L16", "L17", "L17r",
          "L18", "L19", "L20", "L21", "L22", "L23", "LD", "L24", "SE"]


def ordered(rows):
    """the L rows in spec 7's order, then the rest as printed"""
    key = lambda r: (LORDER.index(r.split(" ", 1)[0]) if r.split(" ", 1)[0] in LORDER else len(LORDER))
    return sorted(rows, key=key)   # a stable sort: the H, E, B and D rows keep their order


def main_read(path, desktop, pointer):
    try:
        lines = [l.rstrip("\r\n").replace("\r", "") for l in open(path, encoding="utf-8", errors="replace")]
    except OSError as e:
        print("read_s1: cannot read %s: %s" % (path, e))
        return 4
    rows, verdict, code = read(lines, desktop, pointer)
    for r in ordered(rows):
        print(r)
    print(verdict)
    return code


# ------------------------------------------------------------------------------------------------------------------------ selftest
PRE = ["=== Aminds IMAGE: r0567-s1b-usbprobe [layout=default kickstart=yes music=on stages=off smp=on smp-cores=on flip-core=on flip-cut=on "
       "disk-menu=on usb-probe=on disk=Wb13_1.adf] ===",
       "[BOOT] 1-2 entry reached, .bss cleared; firmware entry EL=2, running at EL1",
       "[BOOT] 3 building translation tables, enabling MMU + D-cache + I-cache",
       "[BOOT] 4 MMU and caches ENABLED - this line came through the new mapping"]
POST = ["[BOOT] 5 C environment live, machine model linked", "[BOOT] 6 am_machine_init -> AM_OK"] + \
       ["[R0449 KS] t=%ds frame=%d pc=$00FC0F94 ratio=100 fifo_empty_drains=0 max_drain_gap_us=29" % (5 * k, 250 * k) for k in (1, 2, 3)]


def boot(probe_text, pre=PRE, post=POST):
    return pre + [l for l in probe_text.split("\n") if l] + post


def selftest(gdir):
    bad = 0
    G = {}
    for f in sorted(os.listdir(gdir)):
        if f.endswith(".txt"):
            G[f[:-4]] = open(os.path.join(gdir, f), encoding="utf-8").read()
    if "nominal" not in G:
        print("  [FAIL] selftest: no golden transcripts in %s" % gdir)
        return 1
    # the T-SEQ transcripts with boot lines appended: (scenario, expected exit code, rows that must appear)
    pass_rows = ["G1 PASS", "L24 PASS", "LD PASS", "SE PASS", "B1 PASS", "B2 PASS", "B3 PASS"]
    EXP = {
        "nominal": (0, pass_rows + ["H8 CONFIRMED", "H9a CONFIRMED", "H9b CONFIRMED", "H6 CONFIRMED", "E1 INFO pre=0", "H1 CONFIRMED", "H7 CONFIRMED",
                                    "H15 CONFIRMED", "H18 CONFIRMED", "L2 INFO", "L3r INFO", "E2 INFO L9: the notify set the device's memory space / bus master (cmd bits 1-2 = 11; cmd=0x00100146)",
                                    "CMD0 INFO the pre-sizing Command write read back 0x00100000, bits 1-2 = 00"]),
        "handover_swinit0": (0, ["H18 REFUTED swinit=0x00000000", "L24 PASS", "S1 VERDICT PASS"]),
        "bridge_reset_stuck": (1, ["G1 PASS", "H3 REFUTED bit 1 written 0 read back 1", "H1 NOT-REACHED", "LD NOT-REACHED",
                                   "S1 VERDICT FAIL (RESULT FAIL step=S1 reason=bridge reset"]),
        "serror_at_mailbox": (1, ["SE FAIL an SError pending by L1", "S1 VERDICT FAIL (RESULT FAIL step=S0 reason=serror"]),
        "serror_at_swinit": (1, ["SE FAIL an SError pending by L2", "S1 VERDICT FAIL (RESULT FAIL step=S0 reason=serror"]),
        "link_lost_after_notify": (1, ["G1 PASS", "LD FAIL disable rs=skipped why=link hch=skipped cmd=link-lost", "E2 INFO L9: not applicable"]),
        "bar_128mb": (1, ["G1 PASS", "LD PASS disable rs=skipped why=caplen", "CMD0 NOT-REACHED"]),
        "serror_at_l0": (0, ["SE INFO SError UNREADABLE (pending before the probe)", "L24 PASS"]),
        "serror_at_s11": (1, ["SE FAIL an SError pending by L18", "S1 VERDICT FAIL (RESULT FAIL step=S11 reason=serror"]),
        "evidence_pre_existing": (0, ["E1 INFO evidence pre-existing", "H9b NOT-REACHED pre=1"]),
        "a_no_evidence": (0, ["L10 INFO form B sent, reason=no-evidence", "B sent, need not shown", "H8 CONFIRMED"]),
        "a_unrecognised": (0, ["L10 INFO form B sent, reason=unrecognised", "H8 CONFIRMED the controller lives after form B; B was sent (A unrecognised)"]),
        "no_evidence_after_b": (1, ["G1 PASS", "LD PASS disable rs=skipped why=caplen hch=skipped cmd=0x00000000/0x00100000", "H8 INFO H8/H9b NOT SEPARABLE", "H9b INFO H8/H9b NOT SEPARABLE", "S1 VERDICT FAIL (RESULT FAIL step=S7 reason=no firmware evidence"]),
        "stop_timeout": (1, ["LD FAIL disable rs=0 why=none hch=timeout", "L24 PASS", "S1 VERDICT FAIL (LD)"]),
        "disable_usbsts_unreadable": (1, ["LD FAIL disable rs=0 why=none hch=unreadable"]),
        "link_lost_after_s8": (1, ["LD FAIL", "S1 VERDICT FAIL (RESULT FAIL step=S8 reason=link lost"]),
        "rc_readback_differs": (0, ["H2 REFUTED ok=1 diff=linkcap", "L24 PASS"]),
        "dma_window": (1, ["L0 FAIL", "S1 VERDICT FAIL (RESULT FAIL step=S0 reason=dma window"]),
        "mem_readback_differs": (1, ["L17r FAIL the structures read back, diff=erst0"]),
        "noop_timeout": (1, ["H13 REFUTED no Command Completion Event in 100 ms"]),
        "event_ring_wrap": (0, pass_rows),
        "torn_event": (0, pass_rows),
        "xecp_33": (0, ["L14 INFO 32 extended capabilities"]),
    }
    for name, tx in sorted(G.items()):
        want_code, want_rows = EXP.get(name, (0 if "[USBP] RESULT PASS" in tx else 1, []))
        rows, verdict, code = read(boot(tx), "yes", "yes")
        allr = "\n".join(rows + [verdict])
        miss = [r for r in want_rows if r not in allr]
        ok = code == want_code and not miss
        print("  [%s] selftest T-SEQ %s: %s (exit %d)%s" % ("PASS" if ok else "FAIL", name, verdict, code, "" if not miss else " missing rows: %s" % miss))
        bad += not ok
    nom = G["nominal"]
    nl = [l for l in nom.split("\n") if l]
    cut = lambda k: "\n".join(nl[:k])
    i0 = next(i for i, l in enumerate(nl) if l == "[USBP] > S0 rd swinit")
    iid = next(i for i, l in enumerate(nl) if l == "[USBP] > S1 rd id")
    i3r = next(i for i, l in enumerate(nl) if l.startswith("[USBP] rc released "))
    nl3r = list(nl); nl3r[i3r] = nl3r[i3r].replace(" isr_a=0", " isr_a=1")
    noev = [l for l in G["no_evidence_after_b"].split("\n") if l and not l.startswith("[USBP] disable ")]
    rev4 = [nl[0], nl[1].replace(" isr_a=0", ""), "[USBP] > S0 rc read", "[USBP] rc pre rev=0x00000000 status=0x00000000 swinit=0x00000003 "
            "hdbg=0x00000000 miscctl=0x00000000 id=0x00000000 class=0x00000000 hdr=0x00000000"]   # S1's grammar (its L1 and L2, s1_record.txt)
    i6 = next(i for i, l in enumerate(nl) if l == "[USBP] > S6 vl805 id")
    HAND = [   # (name, lines, desktop, pointer, expected exit, rows that must appear)
        ("a hang after the S0 rd swinit marker, no desktop", PRE + nl[:i0 + 1], "no", "no", 1, ["S1 VERDICT FAIL (HANG(0 rd swinit)", "H1 REFUTED the read of swinit"]),
        ("a hang after the S0 rd swinit marker, the desktop reported", PRE + nl[:i0 + 1], "yes", "yes", 3, ["S1 VERDICT INVALID (the capture ends in HANG(0 rd swinit)"]),
        ("a hang after the S1 rd id marker", PRE + nl[:iid + 1], "no", "no", 1, ["S1 VERDICT FAIL (HANG(1 rd id)", "H1 REFUTED the read of id did not answer"]),
        ("FAIL S1 bridge reset (no LD)", boot(G["bridge_reset_stuck"]), "yes", "yes", 1, ["G1 PASS", "H3 REFUTED", "H1 NOT-REACHED", "LD NOT-REACHED"]),
        ("isr_a=1 first on L1", boot(G["serror_at_mailbox"]), "yes", "yes", 1, ["SE FAIL an SError pending by L1"]),
        ("isr_a=1 first on L3r", boot("\n".join(nl3r)), "yes", "yes", 1, ["SE FAIL an SError pending by L3r", "S1 VERDICT FAIL (SE)"]),
        ("L7 cmd 0x00000006/0x00100006 diff=none", boot(nom), "yes", "yes", 0, ["H7 CONFIRMED root port Type 1 as expected", "cmd=0x00000006/0x00100006"]),
        ("L9 cmd 0x00100146 (E2 11)", boot(nom), "yes", "yes", 0, ["E2 INFO L9: the notify set the device's memory space / bus master (cmd bits 1-2 = 11"]),
        ("FAIL S7 no firmware evidence followed by LD why=caplen", boot(G["no_evidence_after_b"]), "yes", "yes", 1, ["G1 PASS", "LD PASS disable rs=skipped why=caplen"]),
        ("FAIL S7 no firmware evidence without LD", boot("\n".join(noev)), "yes", "yes", 2, ["G1 FAIL", "S1 VERDICT INVALID (malformed at line"]),
        ("FAIL S7 link lost followed by LD why=link cmd=link-lost", boot(G["link_lost_after_notify"]), "yes", "yes", 1, ["G1 PASS", "LD FAIL disable rs=skipped why=link hch=skipped cmd=link-lost"]),
        ("L11 cmd0 bits 1-2 clear", boot(nom), "yes", "yes", 0, ["CMD0 INFO the pre-sizing Command write read back 0x00100000, bits 1-2 = 00", "S1 VERDICT PASS"]),
        ("L11 cmd0 bits 1-2 set (INFO only)", boot(nom.replace("cmd0=0x00000000/0x00100000", "cmd0=0x00000000/0x00100006")), "yes", "yes", 0,
         ["CMD0 INFO the pre-sizing Command write read back 0x00100006, bits 1-2 = 11", "S1 VERDICT PASS"]),
        ("FAIL S8 bar size before L11, LD why=caplen, no cmd0", boot(G["bar_128mb"]), "yes", "yes", 1, ["G1 PASS", "LD PASS disable rs=skipped why=caplen", "CMD0 NOT-REACHED"]),
        ("a revision-4 capture (S1's grammar) is malformed", PRE + rev4, "yes", "yes", 2, ["S1 VERDICT INVALID (malformed at line"]),
        ("a FATAL after the S6 marker", PRE + nl[:i6 + 1] + ["[SMP] FATAL core 0 el=1 vec=4 esr=0x96000010 elr=0x00110a20 far=0x00000000fd508000 halted"],
         "no", "no", 1, ["B1 FAIL", "S1 VERDICT FAIL (FATAL"]),
        ("isr_a=1 on L18", boot(G["serror_at_s11"]), "yes", "yes", 1, ["SE FAIL"]),
        ("isr_a=1 on L0", boot(G["serror_at_l0"]), "yes", "yes", 0, ["SE INFO SError UNREADABLE"]),
        ("a missing status line", boot(nom, post=POST[:-1]), "yes", "yes", 1, ["B3 FAIL 2 Kickstart status lines", "S1 VERDICT FAIL (B3)"]),
        ("a WARNING flip-mbox", boot(nom, post=POST + ["WARNING flip-mbox: core 0 call after the handover"]), "yes", "yes", 1, ["B2 FAIL", "S1 VERDICT FAIL (B2)"]),
        ("a grammar error (an unknown probe line)", boot(nom.replace("[USBP] notify form=A", "[USBP] notifyX form=A")), "yes", "yes", 2,
         ["S1 VERDICT INVALID (malformed at line"]),
        ("two lines swapped (L13 before L12)", boot(nom.replace("[USBP] caps ", "[USBP] TMP ").replace("[USBP] op ", "[USBP] caps ").replace("[USBP] TMP ", "[USBP] op ")), "yes", "yes", 2,
         ["S1 VERDICT INVALID (malformed at line"]),
        ("no L0", [l for l in boot(nom) if not l.startswith("[USBP] start")], "yes", "yes", 3, ["S1 VERDICT INVALID (no [USBP] start line)"]),
        ("two banners", [PRE[0]] + boot(nom), "yes", "yes", 3, ["S1 VERDICT INVALID (2 image banners"]),
        ("no usb-probe=on", boot(nom, pre=[PRE[0].replace(" usb-probe=on", "")] + PRE[1:]), "yes", "yes", 3, ["S1 VERDICT INVALID (the banner lacks usb-probe=on"]),
        ("a capture cut short (ends on L8: no marker last, no end, no FATAL)", PRE + nl[:i6 + 2], "no", "no", 3, ["S1 VERDICT INVALID (the capture is cut short"]),
        ("FAIL S7 no firmware evidence", boot(G["no_evidence_after_b"]), "yes", "yes", 1, ["S1 VERDICT FAIL (RESULT FAIL step=S7 reason=no firmware evidence", "NOT SEPARABLE"]),
        ("B sent with reason=no-evidence and the controller alive", boot(G["a_no_evidence"]), "yes", "yes", 0, ["B sent, need not shown", "S1 VERDICT PASS"]),
        ("the nominal capture with CR line ends and his report", [l + "\r" for l in boot(nom)], "yes", "yes", 0, ["S1 VERDICT PASS"]),
        ("the nominal capture, no desktop", boot(nom), "no", "yes", 1, ["D1 FAIL", "S1 VERDICT FAIL (D1)"]),
        ("the nominal capture, no pointer", boot(nom), "yes", "no", 1, ["D2 FAIL", "S1 VERDICT FAIL (D2)"]),
        ("RESULT FAIL with the desktop (K17)", boot(G["noop_timeout"]), "yes", "yes", 1, ["S1 VERDICT FAIL (RESULT FAIL step=S12 reason=noop timeout"]),
    ]
    for name, lines, dk, pt, want, want_rows in HAND:
        rows, verdict, code = read([l.replace("\r", "") for l in lines], dk, pt)
        allr = "\n".join(rows + [verdict])
        miss = [r for r in want_rows if r not in allr]
        ok = code == want and not miss
        print("  [%s] selftest %s: %s (exit %d)%s" % ("PASS" if ok else "FAIL", name, verdict, code, "" if not miss else " missing rows: %s" % miss))
        bad += not ok
    print("read_s1 selftest: %s" % ("every case as expected" if not bad else "%d FAILURES" % bad))
    return 1 if bad else 0


if __name__ == "__main__":
    a = sys.argv[1:]
    if a and a[0] == "--selftest":
        here = os.path.dirname(os.path.abspath(__file__))
        sys.exit(selftest(a[1] if len(a) > 1 else os.path.join(here, "..", "host", "golden")))
    if len(a) != 5 or a[1] != "--desktop" or a[3] != "--pointer" or a[2] not in ("yes", "no") or a[4] not in ("yes", "no"):
        print("usage: read_s1.py <capture> --desktop yes|no --pointer yes|no   |   read_s1.py --selftest [<golden-dir>]")
        sys.exit(4)
    sys.exit(main_read(a[0], a[2], a[4]))
