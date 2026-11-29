#!/usr/bin/env python3
"""read_s3a.py - R0573's reader of the two S3a logs (specs/usb_keyboard.md KB-17.3, KB-13.5, section 16; the criteria were written there BEFORE this script).

  python3 -I -B read_s3a.py --f r0573_s3a_f.log --p r0573_s3a_p.log --df0 <Spooky Town diskette name> --shell-disk <typing diskette name> [--shell-sha <sha256>]
                            --a1 si|no ... --a7 si|no [--a8 acceso|spento|nd] [--forma ISO|ANSI] [--uart-drain <cycles a line>]
  python3 -I -B read_s3a.py --selftest

Boot 1 (the F image) is read with his answers, boot 2 (the P image, the core-0 probe) without. Either log may be given alone (INCOMPLETE then, never PASS).
His answers, in the sheet's order (docs/gate3/run_sheet_s3a.txt): a1 "tastiera accesa, associata e usata", a2 "la Shell e' comparsa", a3 "il testo va in maiuscolo con il
Caps Lock acceso e in minuscolo spento", a4 "il LED segue", a5 "spia e testo concordano" (si|no|na; read only if a4 = si), a6 "nessun tasto bloccato", a7 "demo come sempre",
a8 "LED dopo il reset" (acceso|spento|nd: information), --forma ISO|ANSI (information).

Exit: 0 PASS, 1 FAIL, 2 the log unreadable, 3 INVALID, 4 a usage error, 5 INCOMPLETE (one boot only, valid).
Order of the verdict (one boot): (1) INVALID of the capture itself (not a reading); (2) every FAIL the LOG shows (a defect is a defect whatever the diskette); (3) his a1 = no
(FAIL); (4) INVALID of the diskette / the order (no swap, wrong name, wrong hash, refused swap, a2 = no) only with the keyboard otherwise healthy; (5) his other FAILs.

GATE 3b (2026-11-29, spec section 21 N-8): a guest reset (Ctrl-Amiga-Amiga) REWINDS machine time and the image prints, once per rewind, "[R0449 KS] MACHINE TIME REWOUND (reset): t= and
the status window restart from here" (guest.c:1202); the status labels t= restart at 5. The reader FOLLOWS the rewinds: the status lines are in segments (a REWOUND line starts the next),
a line's T is its time since the boot's start (the sum of the segments before it plus its own t= within its segment), the boot's length is the T of its last line, and every
comparison of times (the two-minute bound, I1c, I6's two seconds) is on T, never on the label. A reset after the swap is read from the REWOUND line (F38, KB-17.3's INVALID "no reset
follows the swap"). Gate 3's first version read the last t= as the boot's length and called S3a's first boot INVALID.

The format of every line read here was taken from the image's sources (src/hal/rpi4/usb_boot.c usb0_kb_field and usb0_format_rec, main.c ks_on_status, ks_disk_swap,
ks_swap_boundary, am_storage_rpi4.c's load line, core0_probe.c), NOT from a capture: no image of R0573 has run on a board.
"""
import os, re, statistics, sys

M32 = 0xFFFFFFFF
STATUS = re.compile(r"^\[R0449 KS\] t=(\d+)s ")
REWOUND = "[R0449 KS] MACHINE TIME REWOUND (reset)"
PERIOD = 5          # the status window, seconds (KS_STATUS_CCK)
BANNER = re.compile(r"^=== Aminds IMAGE: (\S+) \[(.*)\] ===$")
KB = re.compile(r" kb: rep=(\d+) short=(\d+) edge=(\d+) fr=(\d+) drop=(\d+) hold=(\d+) idle=(\d+)/(\d+)/(\d+) prot=(\d+)/(\d+)/(\d+) led=(\d+)/(\d+)/(\d+)/(\d+)/(\d+) "
                r"mnt=(\d+)/(\d+) skip=(\d+) kbwr=(\d+) wr=(\d+) rd=(\d+)(?= |$)")
KBNAMES = ["rep", "short", "edge", "fr", "drop", "hold", "idle_ok", "idle_stall", "idle_fail", "prot_ok", "prot_stall", "prot_fail", "led_sent", "led_ok", "led_stall",
           "led_fail", "led_last", "mount", "unmount", "skip", "kbwr", "wr", "rd"]
USB = re.compile(r" usb: (?:(torn)|st=(start|run|dead|none) dev=(\d+) hub=(\d+) ev=(\d+) cmd=(\d+) err=(\d+) lost=(\d+) late=(\d+) polls=(\d+) ttq=(\d+) stk=(\d+) x=(\S+))(?= |$)")
LOADED = re.compile(r"^\[R0463\] storage: loaded (.+?) bytes=(\d+) clusters=(\d+) sectors=(\d+) stop=(\d+)us sha256=([0-9a-f]{64})$")
REQ = re.compile(r"^\[R0479\] disk change requested: (.+)$")
INSERTED = re.compile(r"^\[R0479\] inserted: (.+?) - DSKCHANGE stays low")
SWAP_REFUSED = re.compile(r"^\[R0479\] (?:eject refused|WARNING: the outgoing diskette|load failed|insert refused)|^\[R0529\] (?:disk change NOT taken|swap interval refused|the drive stays EMPTY)|"
                          r"^\[R0522\] disk change NOT taken|^\[R0571\] disk change NOT taken|^\[R0572\] df\d disk change NOT taken")
SLOTS = ["step", "pres", "draw", "sink", "drain", "bound", "field", "clean", "pace"]
C0P_S = re.compile(r"^\[C0P\] (\d+) S " + " ".join(r"%s=(\d+)/(\d+)/(\d+)" % s for s in SLOTS) + r"$")
C0P_W = re.compile(r"^\[C0P\] (\d+) W cyc=(\d+) lines=(\d+)$")
YES, NO, NA = "si", "no", "na"

class Unreadable(Exception):
    pass

def lines_of(path):
    try:
        raw = open(path, "rb").read()
    except OSError as e:
        raise Unreadable("%s: %s" % (path, e))
    if not raw.strip():
        raise Unreadable("%s: empty" % path)
    L = raw.replace(b"\0", b"").replace(b"\r", b"").decode("latin-1").split("\n")
    if not any(l.strip() for l in L):
        raise Unreadable("%s: no text" % path)
    return L

def sgn32(x):
    x &= M32
    return x - (1 << 32) if x & 0x80000000 else x

def tok(line, name, kind=int):
    m = re.search(r" %s=(-?\d+|true|false|0x[0-9A-Fa-f]+)(?= |$)" % re.escape(name), line)
    if not m:
        return None
    v = m.group(1)
    if v in ("true", "false"):
        return v == "true"
    return int(v, 16) if v.startswith("0x") else int(v)

def parse_status(L):
    """-> list of dict per status line (file order): idx, t, kb (dict or None), usb st/stk, live tokens"""
    out = []
    rew = [i for i, l in enumerate(L) if l.startswith(REWOUND)]
    for i, l in enumerate(L):
        m = STATUS.match(l)
        if not m:
            continue
        d = {"i": i, "t": int(m.group(1)), "line": l, "seg": sum(1 for r in rew if r < i)}
        k = KB.search(l)
        d["kb"] = dict(zip(KBNAMES, map(int, k.groups()))) if k else None
        u = USB.search(l)
        d["usb"] = None
        if u:
            d["usb"] = {"torn": u.group(1) is not None, "st": u.group(2), "stk": int(u.group(12)) if u.group(12) else None, "polls": int(u.group(10)) if u.group(10) else None}
        for n in ("kbd_present", "kbd_bad_sync", "kbd_bad_frame", "kbd_seq_gaps", "kbd_host", "dm_opens", "dm_orphan", "kbd_packets", "wire_rd", "ratio", "lead_min_us", "late"):
            d[n] = tok(l, n)
        m2 = re.search(r" lead_min_us=(none|-?\d+)(?= |$)", l)
        d["lead"] = None if (not m2 or m2.group(1) == "none") else int(m2.group(1))
        d["lead_seen"] = m2 is not None
        m3 = re.search(r" throttled=(0x[0-9A-Fa-f]+)", l)
        d["thr"] = int(m3.group(1), 16) if m3 else None
        out.append(d)
    # Gate 3b (N-8): follow the rewinds. A segment is the status lines between two REWOUND lines; a later segment's first line is the first window after the reset (t=5): its T continues
    # from the end of the segment before (the segment's length: its last t= less its first, plus one window; the first segment's own last t=).
    segs = {}
    for d in out:
        g = segs.setdefault(d["seg"], [d["t"], d["t"]])
        g[1] = d["t"]
    off, base = 0, {}
    for k in sorted(segs):
        first, last = segs[k]
        base[k] = (off, first)
        off += last if k == min(segs) else last - first + PERIOD
    first_seg = min(segs) if segs else 0
    for d in out:
        o, first = base[d["seg"]]
        d["T"] = d["t"] if d["seg"] == first_seg else o + d["t"] - first + PERIOD
        d["lbl"] = "t=%d" % d["t"] + ("" if d["seg"] == 0 else " (after reset %d)" % d["seg"])
    return out

# ---------------------------------------------------------------- the identities (KB-13.5)
def identities(S, why):
    """S: parsed status lines. Appends (name, line t, text) to why for each violation. Returns nothing."""
    snap = [s for s in S if s["kb"] is not None]
    for s in S:
        k = s["kb"]
        if k is not None:
            if (k["kbwr"] - 5 * k["fr"]) & M32:
                why.append(("I1", s["lbl"], "kb_wr %d != 5 * kb_fr %d" % (k["kbwr"], k["fr"])))
            if sgn32(k["wr"] - k["kbwr"]) < 0:
                why.append(("I1b", s["lbl"], "wr %d lags the snapshot's kb_wr %d" % (k["wr"], k["kbwr"])))
            d = (k["wr"] - k["rd"]) & M32
            if d > 512:
                why.append(("I2", s["lbl"], "wr - rd = %d outside 0..512 (wr %d rd %d)" % (d, k["wr"], k["rd"])))
            if k["drop"] != 0:
                why.append(("I4", s["lbl"], "kb_drop %d" % k["drop"]))
            if not (0 <= k["mount"] - k["unmount"] <= 1):
                why.append(("I6", s["lbl"], "kb_mount - kb_unmount = %d outside 0..1" % (k["mount"] - k["unmount"])))
        if s["kbd_seq_gaps"]:
            why.append(("I4", s["lbl"], "kbd_seq_gaps %d" % s["kbd_seq_gaps"]))
        if s["kbd_bad_frame"] or s["kbd_bad_sync"]:
            why.append(("I5", s["lbl"], "kbd_bad_frame %s kbd_bad_sync %s" % (s["kbd_bad_frame"], s["kbd_bad_sync"])))
        elif s["wire_rd"] is not None and s["kbd_packets"] is not None:
            e = (s["wire_rd"] - 5 * s["kbd_packets"]) & M32
            if e > 4:
                why.append(("I3", s["lbl"], "wire_rd - 5 * kbd_packets = %d outside 0..4 (wire_rd %d packets %d)" % (sgn32(e), s["wire_rd"], s["kbd_packets"])))
            if k is not None and (s["wire_rd"] - k["rd"]) & M32:
                why.append(("I3", s["lbl"], "wire_rd %d != rd %d" % (s["wire_rd"], k["rd"])))
    # I1c: L and a later L2 at least 2 s after it, equal kb_fr: wr(L) == kb_wr(L2) and wr(L) == 5 * kb_fr(L2)
    for a in range(len(snap)):
        for b in range(a + 1, len(snap)):
            L1, L2 = snap[a], snap[b]
            if L2["T"] - L1["T"] >= 2 and L1["kb"]["fr"] == L2["kb"]["fr"]:
                if (L1["kb"]["wr"] - L2["kb"]["kbwr"]) & M32 or (L1["kb"]["wr"] - 5 * L2["kb"]["fr"]) & M32:
                    why.append(("I1c", L1["lbl"], "kb_fr %d the same at %s and %s, but wr(%s) = %d, kb_wr(%s) = %d, 5 * kb_fr = %d"
                                % (L1["kb"]["fr"], L1["lbl"], L2["lbl"], L1["lbl"], L1["kb"]["wr"], L2["lbl"], L2["kb"]["kbwr"], 5 * L2["kb"]["fr"])))
                    break          # one report per L
    # I6 cross: kb_mount - kb_unmount == (kbd_present ? 1 : 0) on a line at least 2 s after the line on which mnt/unmnt last changed (KB-13.5), AND (this reader's guard, see the
    # file's header in docs/gate3/s3a_injections.txt: the clause as written fails a healthy log read between a detach and the next publication) judged only when the NEXT snapshot line
    # shows the same mount, unmount and kbd_present, so that a line inside the window 'event happened, snapshot not yet published' is never judged
    last_change_t = None
    prev = None
    ch = []
    for s in snap:
        cur = (s["kb"]["mount"], s["kb"]["unmount"])
        if prev is None or cur != prev:
            last_change_t = s["T"]
        prev = cur
        ch.append(last_change_t)
    for n, s in enumerate(snap):
        if s["kbd_present"] is None or n + 1 >= len(snap):
            continue
        nxt = snap[n + 1]
        if s["T"] - ch[n] < 2:
            continue
        if (nxt["kb"]["mount"], nxt["kb"]["unmount"], nxt["kbd_present"]) != (s["kb"]["mount"], s["kb"]["unmount"], s["kbd_present"]):
            continue
        if s["kb"]["mount"] - s["kb"]["unmount"] != (1 if s["kbd_present"] else 0):
            why.append(("I6", s["lbl"], "kb_mount - kb_unmount = %d but kbd_present = %s, stable on the next line too" % (s["kb"]["mount"] - s["kb"]["unmount"], s["kbd_present"])))

def rule_l(S, upto_idx):
    """windows = status lines BEFORE the 'menu opened' line (file index upto_idx). -> (rows, bad)"""
    rows, bad = [], []
    for s in S:
        if upto_idx is not None and s["i"] > upto_idx:
            break
        if not s["lead_seen"] or s["thr"] is None:
            continue
        why = []
        if s["lead"] is not None and s["lead"] < -5000:
            why.append("lead_min_us %d < -5000" % s["lead"])
        if s["ratio"] is not None and s["ratio"] != 100:
            why.append("ratio %d" % s["ratio"])
        if s["thr"] != 0:
            why.append("throttled 0x%08x" % s["thr"])
        rows.append((s["lbl"], s["lead"], why))
        if why:
            bad.append((s["lbl"], why))
    return rows, bad

# ---------------------------------------------------------------- the reader
def verdict(st, cause="", why=""):
    return {"st": st, "cause": cause, "why": why}

def read_boot(path, boot, a):
    """a: dict of options. -> (verdict dict, rows list, hk dict, info list)"""
    L = lines_of(path)
    rows, info, hk = [], [], {}
    # ---- (1) INVALID of the capture itself
    bi = [i for i, l in enumerate(L) if l.startswith("=== Aminds IMAGE")]
    if len(bi) > 1:
        return verdict("INVALID", "REBOOTED", "two '=== Aminds IMAGE' lines (the board rebooted): lines %d and %d" % (bi[0] + 1, bi[1] + 1)), rows, hk, info
    if not bi or any(l.strip() for l in L[:bi[0]]):
        return verdict("INVALID", "CAPTURE-LATE", "the log does not start at the image banner"), rows, hk, info
    m = BANNER.match(L[bi[0]].strip())
    if not m:
        return verdict("INVALID", "CAPTURE-LATE", "the banner line is not in the board's form: %r" % L[bi[0]][:80]), rows, hk, info
    iname, cfg = m.group(1), m.group(2)
    S = parse_status(L)
    kstart = S[0]["i"] if S else len(L)
    head = L[bi[0]:kstart]
    for need in ("[R0463] sd: fw=", "[R0463] sd: init ok base="):
        if not any(l.startswith(need) for l in head):
            return verdict("INVALID", "CAPTURE-LATE", "the initial SD line %r is missing" % need), rows, hk, info
    want = a["name"][boot]
    if iname != want:
        return verdict("INVALID", "WRONG-IMAGE", "the banner names %r, the sheet %r" % (iname, want)), rows, hk, info
    if " usb-host=on usb-kbd=on" not in cfg:
        return verdict("INVALID", "WRONG-IMAGE", "the banner lacks ' usb-host=on usb-kbd=on' (the wrong image)"), rows, hk, info
    probe = " core0-probe=on" in " " + cfg + " "
    if probe != (boot == 2):
        return verdict("INVALID", "WRONG-IMAGE", "boot %d wants the %s image (core0-probe=on %s in the banner)" % (boot, "P" if boot == 2 else "F", "present" if probe else "absent")), rows, hk, info
    ms = re.search(r"(?:^| )(?:sha256|sha)=([0-9a-fA-F]{8,64})", cfg)
    if ms and a.get("image_sha", {}).get(boot) and not a["image_sha"][boot].lower().startswith(ms.group(1).lower()[:len(a["image_sha"][boot])]) and \
            not ms.group(1).lower().startswith(a["image_sha"][boot].lower()):
        return verdict("INVALID", "WRONG-IMAGE", "a wrong sha in the banner: %s, the sheet's %s" % (ms.group(1), a["image_sha"][boot])), rows, hk, info
    dm = re.search(r" disk=(\S+)", cfg)
    if a.get("df0") and (not dm or dm.group(1) != a["df0"]):
        return verdict("INVALID", "WRONG-DISKETTE", "the banner's disk=%s, the sheet's %s (the diskette in DF0 at power-on)" % (dm.group(1) if dm else None, a["df0"])), rows, hk, info
    if not any(re.match(r"^\[USBH\] boot start=", l) for l in L):
        return verdict("INVALID", "NO-USB-BOOT", "no '[USBH] boot start=' line (the USB host never reported)"), rows, hk, info
    fatal = [l for l in L if "FATAL" in l]
    # ---- (2) every FAIL the log shows
    fails = []
    def F(cause, why):
        fails.append((cause, why))
    last = S[-1] if S else None
    usbst = [s["usb"]["st"] for s in S if s["usb"] and s["usb"]["st"]]
    if "dead" in usbst or any(l.startswith("[USBH] dead ") for l in L) or any(l.startswith("[USBH] boot disable") or l.startswith("[USBH] > D disable") for l in L):
        w = next((l for l in L if l.startswith("[USBH] dead ")), "")
        F("DEAD", "the USB host died or was disabled" + (": " + w[:90] if w else ""))
    if fatal:
        F("FATAL", fatal[0].strip()[:100])
    if any("WARNING flip-mbox" in l for l in L):
        F("FLIP-MBOX", "WARNING flip-mbox: core 0 called the mailbox after the handover")
    bs = next((l for l in L if l.startswith("[USBH] boot start=")), "")
    if not bs.startswith("[USBH] boot start=1"):
        F("USB-START", bs[:60])
    if not S:
        if fails:
            return verdict("FAIL", fails[0][0], fails[0][1]), rows, hk, info
        return verdict("INVALID", "BOOT-NOT-COMPLETED", "the log ends before the first status line (power, cable, card: the log cannot tell them apart)"), rows, hk, info
    rew = [i for i, l in enumerate(L) if l.startswith(REWOUND)]
    if not fatal and last["T"] < 120 and not fails:
        return verdict("INVALID", "BOOT-NOT-COMPLETED", "the log ends at t=%s s (%s), before two minutes, without FATAL (power, cable, card: the log cannot tell them apart)"
                       % (last["T"], "the boot's length: the sum of %d segment(s) after %d reset(s)" % (last["seg"] + 1, len(rew)) if rew else "no reset in it")), rows, hk, info
    snap = [s for s in S if s["kb"] is not None]
    nsnap, ntorn = len(snap), len(S) - len(snap)
    segtxt = []
    for k in sorted({s_["seg"] for s_ in S}):
        ss = [s_["t"] for s_ in S if s_["seg"] == k]
        segtxt.append("%d..%d" % (ss[0], ss[-1]))
    rows.append("STATUS lines %d (t = %s s), with a kb snapshot %d, without (torn or none) %d" % (len(S), ", ".join(segtxt), nsnap, ntorn))
    if rew:
        rows.append("RESETS %d reset(s) followed (REWOUND lines), %d segment(s), boot length %d s" % (len(rew), len({s_["seg"] for s_ in S}), last["T"]))
    kb = snap[-1]["kb"] if snap else None
    if kb is None:
        notekbt = [l for l in L if l.startswith("[USBH] note ") and "what=kbt" in l]
        F("NO-KB-SNAPSHOT", "no status line carries the kb snapshot" + (" (a note kbt: %s: the glue was disabled, F28)" % notekbt[0].strip()[:60] if notekbt else ""))
    else:
        rows.append("KB  rep=%d short=%d edge=%d fr=%d drop=%d hold=%d idle=%d/%d/%d prot=%d/%d/%d led=%d/%d/%d/%d/%d mnt=%d/%d skip=%d kbwr=%d wr=%d rd=%d"
                    % tuple(kb[n] for n in KBNAMES))
        if boot == 1 and kb["rep"] == 0:
            F("NO-REPORT", "kb_rep == 0 (no report ever arrived)")
        if kb["prot_ok"] == 0:
            F("PROT", "kb_prot ok == 0 (HK1): prot=%d/%d/%d skip=%d" % (kb["prot_ok"], kb["prot_stall"], kb["prot_fail"], kb["skip"]))
        if kb["short"] > 0:
            F("SHORT", "kb_short %d > 0 (HK3: a report of the wrong length)" % kb["short"])
        if kb["drop"] > 0:
            F("DROP", "kb_drop %d > 0 with one keyboard" % kb["drop"])
    if last is not None:
        if last["kbd_present"] is False:
            F("NOT-PRESENT", "kbd_present false on the last status line (%s)" % last["lbl"])
        if (last["dm_orphan"] or 0) > 0:
            F("ORPHAN", "dm_orphan %d > 0" % last["dm_orphan"])
    stks = [s["usb"]["stk"] for s in S if s["usb"] and s["usb"]["stk"] is not None]
    stkmax = max(stks) if stks else None
    if stkmax is not None and stkmax > 4096:
        F("STACK", "stk %d > 4,096 (HK5)" % stkmax)
    idw = []
    identities(S, idw)
    for n, t, w in idw:
        F(n, "%s: %s" % (t, w))
    # rule L (boot 1): the windows before "menu opened"
    mopen = next((i for i, l in enumerate(L) if l.startswith("[R0564] menu opened at field")), None)
    rl_rows, rl_bad = [], []
    if boot == 1:
        rl_rows, rl_bad = rule_l(S, mopen)
        rows.append("RULE-L %d windows up to the menu's opening%s: %d violated" % (len(rl_rows), "" if mopen is not None else " (the menu never opened: all windows)", len(rl_bad)))
        for t, why in rl_bad:
            F("RULE-L", "%s: %s" % (t, "; ".join(why)))
        if mopen is None:
            F("MENU-NOT-OPENED", "no '[R0564] menu opened at field' line (F12 did not open the menu: kbd_host %s dm_opens %s)" % (last["kbd_host"] if last else "-", last["dm_opens"] if last else "-"))
    # ---- hypotheses
    hk["HK1"] = ("REFUTED", "kb_prot ok 0 (stall %d fail %d, skip %d)" % (kb["prot_stall"], kb["prot_fail"], kb["skip"])) if kb and kb["prot_ok"] == 0 and (kb["prot_stall"] or kb["prot_fail"] or kb["skip"]) else \
        ("CONFIRMED", "kb_prot ok %d, rep %d" % (kb["prot_ok"], kb["rep"])) if kb and kb["prot_ok"] >= 1 and kb["rep"] > 0 else \
        ("NOT-REACHED", "no keyboard reached E18 or no report arrived")
    if kb and kb["prot_ok"] >= 1 and kb["prot_stall"]:
        info.append("INFORMATION: a SET_PROTOCOL STALL on an interface that is not the typing one (prot=%d/%d/%d, skip=%d)" % (kb["prot_ok"], kb["prot_stall"], kb["prot_fail"], kb["skip"]))
    for what in ("kbt", "kbdproto", "kbstage", "led"):
        nl = [l for l in L if l.startswith("[USBH] note ") and (" what=%s " % what) in l]
        if nl:
            info.append("INFORMATION: %d note %s record(s), first: %s" % (len(nl), what, nl[0].strip()[:90]) + (" (the glue was disabled: F28)" if what == "kbt" else ""))
    if kb and kb["hold"] > 0:
        info.append("INFORMATION: kb_hold %d: the ring was full at some time (F7, F9, F29: core 0 not draining); 17.3 lists no FAIL for it, his answers decide (see the report)" % kb["hold"])
    if last is not None and kb and kb["fr"] > 0 and last["wire_rd"] == 0:
        info.append("INFORMATION: wire_rd 0 on the last line with kb_fr %d: the drain never ran (F9)" % kb["fr"])
    if kb and (kb["wr"] - kb["rd"]) & M32 == 512:
        info.append("INFORMATION: wr - rd = 512 on the last snapshot: the ring is full and core 0 is not draining (F7)")
    if kb and kb["led_sent"] > kb["led_ok"] + kb["led_stall"] + kb["led_fail"]:
        info.append("INFORMATION: a LED request without an outcome (sent %d, ok+stall+fail %d): in flight at the snapshot, or removed during it (F12)" % (kb["led_sent"], kb["led_ok"] + kb["led_stall"] + kb["led_fail"]))
    if kb and kb["idle_stall"]:
        info.append("INFORMATION: SET_IDLE STALL x%d (F2: the keyboard is still driven)" % kb["idle_stall"])
    if kb and kb["idle_fail"]:
        info.append("INFORMATION: SET_IDLE failed x%d (E17: the keyboard is kept, KB-7.5)" % kb["idle_fail"])
    hk["HK3"] = ("REFUTED", "kb_short %d" % kb["short"]) if kb and kb["short"] else ("CONFIRMED", "kb_rep %d, kb_short 0" % kb["rep"]) if kb and kb["rep"] > 0 else ("NOT-REACHED", "kb_rep 0")
    hk["HK5"] = ("REFUTED", "stk %s" % stkmax) if (stkmax is not None and stkmax > 4096) or "dead" in usbst else ("CONFIRMED", "stk max %s <= 4096, no dead" % stkmax) if stkmax is not None else ("NOT-REACHED", "no stk")
    hk["HK10"] = ("NOT-REACHED", "his D3 a: P6 reads it; shown on the host by T-WIRE")
    led_sent = kb["led_sent"] if kb else 0
    errs = [l for l in L if l.startswith("[USBH] err ") and re.search(r"step=E1[789]", l)]
    if errs:
        info.append("INFORMATION: err records at E17-E19: %s" % "; ".join(e.strip()[:80] for e in errs[:3]))
    # the drain slot of the probe (boot 2)
    probe_fig = None
    if boot == 2:
        Sd, Wd = {}, {}
        for l in L:
            ms_ = C0P_S.match(l)
            if ms_:
                g = list(map(int, ms_.groups()))
                Sd[g[0]] = dict(zip(SLOTS, [(g[1 + 3 * k], g[2 + 3 * k], g[3 + 3 * k]) for k in range(len(SLOTS))]))
            mw = C0P_W.match(l)
            if mw:
                Wd[int(mw.group(1))] = (int(mw.group(2)), int(mw.group(3)))
        ts = sorted(t for t in Sd if t >= 30 and t in Wd and Wd[t][1] > 0)
        if ts:
            perline = [Sd[t]["drain"][1] / Wd[t][1] for t in ts]
            percall = [Sd[t]["drain"][1] / Sd[t]["drain"][0] for t in ts if Sd[t]["drain"][0] > 0]
            probe_fig = {"windows": len(ts), "per_line_median": statistics.median(perline), "per_call_median": statistics.median(percall) if percall else None,
                         "max_call": max(Sd[t]["drain"][2] for t in ts)}
            rows.append("PROBE drain slot, %d windows (t >= 30): median %.1f cycles a line, median %s cycles a call, max call %d cycles"
                        % (len(ts), probe_fig["per_line_median"], "%.1f" % probe_fig["per_call_median"] if probe_fig["per_call_median"] is not None else "-", probe_fig["max_call"]))
            u = a.get("uart_drain")
            if u is not None:
                hk["HK6"] = ("CONFIRMED" if probe_fig["per_line_median"] <= u else "REFUTED", "drain %.1f cycles a line against R0562's UART figure %s (information)" % (probe_fig["per_line_median"], u))
            else:
                hk["HK6"] = ("NOT-REACHED", "the probe's drain slot is %.1f cycles a line; R0562's UART figure was not supplied (--uart-drain), so not compared" % probe_fig["per_line_median"])
        else:
            hk["HK6"] = ("NOT-REACHED", "no [C0P] window at t >= 30 (no probe lines in the log)")
    else:
        hk["HK6"] = ("NOT-REACHED", "boot 2 reads it")
    # ---- boot 2: the counters sane only
    if boot == 2:
        if kb is not None and kb["rep"] == 0:
            info.append("INFORMATION: boot 2 saw no report (kb_rep 0): no key was pressed? the keyboard's enumeration is read from prot/mnt only")
        if kb is not None and kb["mount"] < 1:
            F("NOT-MOUNTED", "kb_mount 0 on the last snapshot")
        if fails:
            c, w = fails[0]
            rows.extend("FAIL-ROW %s: %s" % x for x in fails)
            return verdict("FAIL", c, w), rows, hk, info
        return verdict("PASS"), rows, hk, info
    # ---- boot 1: the swap and the order (read now, judged after the log's FAILs)
    reqs = [(i, REQ.match(l).group(1).strip()) for i, l in enumerate(L) if REQ.match(l)]
    loads = [(i, LOADED.match(l)) for i, l in enumerate(L) if LOADED.match(l) and i > kstart]
    ins = [(i, INSERTED.match(l).group(1).strip()) for i, l in enumerate(L) if INSERTED.match(l)]
    refused = [l for i, l in enumerate(L) if i > kstart and SWAP_REFUSED.match(l)]
    inv = None
    shell, sha = a.get("shell_disk"), (a.get("shell_sha") or "").lower()
    if not reqs:
        inv = ("NO-SWAP", "no '[R0479] disk change requested:' line: the typing diskette was never selected (F36/F38: the order or the menu)")
    else:
        lastreq = reqs[-1]
        ld = [m_ for i, m_ in loads if i > lastreq[0]]
        ii = [(i, n) for i, n in ins if i > lastreq[0]]
        if lastreq[1] != shell:
            inv = ("WRONG-DISKETTE", "F36: the swap's request line names %r, the sheet's diskette is %r" % (lastreq[1], shell))
        elif refused and any(i > lastreq[0] for i, l in enumerate(L) if SWAP_REFUSED.match(l)) and not ii:
            inv = ("SWAP-REFUSED", "the swap was refused: %s" % next(l for i, l in enumerate(L) if i > lastreq[0] and SWAP_REFUSED.match(l))[:100])
        elif not ld:
            inv = ("SWAP-NOT-LOADED", "the request names the right diskette but no '[R0463] storage: loaded' line follows it")
        elif ld[0].group(1) != shell:
            inv = ("WRONG-DISKETTE", "F36: the load line names %r, the sheet's diskette is %r" % (ld[0].group(1), shell))
        elif sha and ld[0].group(6) != sha:
            inv = ("WRONG-DISKETTE-HASH", "F37: the load line's sha256 %s... is not the prepared copy's %s... (the stock Workbench 1.3 or a stale copy)" % (ld[0].group(6)[:16], sha[:16]))
        elif not ii or ii[-1][1] != shell:
            inv = ("SWAP-NOT-INSERTED", "no '[R0479] inserted: %s' follows the load" % shell)
        elif not any(r > lastreq[0] for r in rew):
            inv = ("NO-RESET-AFTER-SWAP", "F38: no 'MACHINE TIME REWOUND (reset)' line follows the request of %s (line %d): %s (the guest was never reset after the swap: Ctrl-Amiga-Amiga before the selection, or not at all)"
                   % (shell, lastreq[0] + 1, "no reset in the log" if not rew else "%d reset(s), all before it" % len(rew)))
        else:
            rows.append("SWAP request, load (sha256 %s...) and insert of %s: in order, %d request(s) in all" % (ld[0].group(6)[:16], shell, len(reqs)))
            if len(reqs) > 1:
                info.append("INFORMATION: %d swap requests; the last one is read: %s" % (len(reqs), "; ".join(n for _, n in reqs)))
    info.append("INFORMATION: %d guest reset(s) read from the REWOUND lines (the image prints one per reset, guest.c:1202); the order 'a reset follows the swap' is read from them (F38); his a2 says the Shell came" % len(rew))
    # his answers
    ans = a.get("ans", {})
    def A(k):
        return ans.get(k)
    # ---- hypotheses of boot 1 that need his answers
    led_ok = kb["led_ok"] if kb else 0
    if kb is None or kb["led_sent"] == 0:
        hk["HK2"] = ("NOT-REACHED", "no LED request was sent")
    elif kb["led_stall"] or kb["led_fail"]:
        hk["HK2"] = ("REFUTED", "led=%d/%d/%d/%d: a stall or a failure on the typing interface" % (kb["led_sent"], kb["led_ok"], kb["led_stall"], kb["led_fail"]))
    elif led_ok >= 1 and A("a4") == YES:
        hk["HK2"] = ("CONFIRMED", "kb_led_ok %d and his 'il LED segue si'" % led_ok)
    elif led_ok >= 1 and A("a4") == NO:
        hk["HK2"] = ("NOT-REACHED", "acknowledged, dark (F14: kb_led_ok %d and his 'il LED segue no': the device's property, R-USB-KBD-LEDDEV)" % led_ok)
    else:
        hk["HK2"] = ("NOT-REACHED", "no answer to 'il LED segue' or no acknowledged request")
    hk["HK4"] = ("CONFIRMED", "his 'nessun tasto bloccato si' and I1-I5 hold") if A("a6") == YES and not idw else \
        ("REFUTED", "his 'nessun tasto bloccato no' with I1-I5 holding: a lost report (KB-7.4)") if A("a6") == NO and not any(n in ("I1", "I1b", "I1c", "I2", "I3", "I4", "I5") for n, _, _ in idw) else \
        ("NOT-REACHED", "no answer, or the identities failed first")
    hk["HK7"] = ("CONFIRMED", "%d windows up to menu opened, lead_min_us >= -5000, throttled 0" % len(rl_rows)) if rl_rows and not rl_bad else \
        ("REFUTED", "%d of %d windows violate rule L" % (len(rl_bad), len(rl_rows))) if rl_bad else ("NOT-REACHED", "no window")
    hk["HK8"] = ("CONFIRMED", "his 'usata si' and 'nessun tasto bloccato si'") if A("a1") == YES and A("a6") == YES else \
        ("REFUTED", "his 'tastiera usata no'") if A("a1") == NO else ("NOT-REACHED", "no statement (the sheet has no row on a lost press: spec KB-16 HK8)")
    unm = kb["unmount"] if kb else 0
    gone = [l for l in L if l.startswith("[USBH] gone ") and "reason=detach" in l]
    hk["HK9"] = ("REFUTED", "dm_orphan %d" % last["dm_orphan"]) if last and (last["dm_orphan"] or 0) > 0 else \
        ("CONFIRMED", "kb_unmount %d, %d gone detach record(s), dm_orphan 0, his 'nessun tasto bloccato si'" % (unm, len(gone))) if unm >= 1 and A("a6") == YES else \
        ("REFUTED", "a key stayed down after the unplug (his 'nessun tasto bloccato no')") if unm >= 1 and A("a6") == NO else \
        ("NOT-REACHED", "no unplug seen (kb_unmount 0)")
    # information of the answers
    if A("a4") == NO and led_ok >= 1:
        info.append("INFORMATION: acknowledged, dark (F14, KB-8.7): the LED request completed (kb_led_ok %d) and the LED does not follow" % led_ok)
    if A("a8"):
        info.append("INFORMATION: LED after the reset: %s (R-USB-KBD-LOCKRESET)" % A("a8"))
    if a.get("forma"):
        info.append("INFORMATION: the keyboard's form factor: %s (D5, F39: the log cannot show it)" % a["forma"])
    if last is not None and mopen is not None:
        after = [s for s in S if s["i"] > mopen and s["lead_seen"]]
        if after:
            info.append("INFORMATION: rule L after 'menu opened' (never judged): %d windows, worst lead_min_us %s" % (len(after), min((s["lead"] for s in after if s["lead"] is not None), default="none")))
    # ---- the verdict
    if fails:
        rows.extend("FAIL-ROW %s: %s" % x for x in fails)
        return verdict("FAIL", fails[0][0], fails[0][1]), rows, hk, info
    if A("a1") == NO:
        return verdict("FAIL", "ANSWER-USATA", "his 'tastiera accesa, associata e usata' = no"), rows, hk, info
    if inv:
        return verdict("INVALID", inv[0], inv[1]), rows, hk, info
    if A("a2") == NO:
        return verdict("INVALID", "NO-SHELL", "his 'la Shell e' comparsa' = no with the keyboard otherwise healthy (the diskette or the order, F37/F38; the typed-text and Caps Lock rows are not a reading)"), rows, hk, info
    if A("a3") == NO:
        return verdict("FAIL", "ANSWER-MAIUSCOLO", "his 'il testo va in maiuscolo con il Caps Lock acceso e in minuscolo spento' = no"), rows, hk, info
    if A("a6") == NO:
        return verdict("FAIL", "ANSWER-BLOCCATO", "his 'nessun tasto bloccato' = no"), rows, hk, info
    if A("a4") == YES and A("a5") == NO:
        return verdict("FAIL", "ANSWER-SPIA-TESTO", "his 'il LED segue' = si and 'la spia e il testo concordano' = no"), rows, hk, info
    if A("a7") == NO:
        return verdict("FAIL", "ANSWER-DEMO", "his 'demo come sempre' = no (docs/gate1/sitting_plan.md; KB-17.3 does not list it: see the report)"), rows, hk, info
    return verdict("PASS"), rows, hk, info

def parse_answers(ns):
    ans = {}
    def norm(v):
        if v is None:
            return None
        v = v.strip().lower().replace("ì", "i").replace("í", "i")
        if v in ("si", "s", "yes", "y", "1"):
            return YES
        if v in ("no", "n", "0"):
            return NO
        if v in ("na", "non applicabile", "n/a"):
            return NA
        return v
    for k in ("a1", "a2", "a3", "a4", "a5", "a6", "a7"):
        ans[k] = norm(getattr(ns, k))
    ans["a8"] = ns.a8
    return ans

def check_answers(ans):
    """a usage check: boot 1's answers must be complete and consistent (a5 only with a4)"""
    errs = []
    for k in ("a1", "a2", "a3", "a4", "a6", "a7"):
        if ans.get(k) not in (YES, NO):
            errs.append("--%s must be si or no" % k)
    if ans.get("a4") == YES and ans.get("a5") not in (YES, NO):
        errs.append("--a5 must be si or no when --a4 is si")
    if ans.get("a4") == NO and ans.get("a5") not in (NA, None, NO, YES):
        errs.append("--a5 must be na when --a4 is no")
    return errs

def run(paths, a, out=print):
    """paths: {1: log, 2: log}. -> (overall, code, results). Prints the report through out."""
    res = {}
    for b in (1, 2):
        if b not in paths:
            continue
        v, rows, hk, info = read_boot(paths[b], b, a)
        res[b] = (v, rows, hk, info)
        for r in rows:
            out("  " + r)
        for i in info:
            out("  " + i)
        out("BOOT %d %s%s" % (b, v["st"], "" if v["st"] == "PASS" else " (%s: %s)" % (v["cause"], v["why"])))
    out("HYPOTHESES")
    keys = ["HK%d" % n for n in range(1, 11)]
    for k in keys:
        got = [(b, res[b][2][k]) for b in sorted(res) if k in res[b][2] and (k != "HK6" or b == 2)]
        best = None
        for b, (s, w) in got:
            if best is None or (best[1] == "NOT-REACHED" and s != "NOT-REACHED"):
                best = (b, s, w)
        out("  %s %-11s %s" % (k, best[1] if best else "NOT-REACHED", ("(boot %d) %s" % (best[0], best[2])) if best else "no boot read"))
    sts = [res[b][0]["st"] for b in res]
    if any(s == "FAIL" for s in sts):
        overall, code = "FAIL", 1
    elif any(s == "INVALID" for s in sts):
        overall, code = "INVALID", 3
    elif len(res) < 2:
        overall, code = "INCOMPLETE", 5
    else:
        overall, code = "PASS", 0
    out("S3A VERDICT %s" % overall)
    return overall, code, res

def main(argv):
    if argv[:1] == ["--selftest"]:
        sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
        import inject_s3a
        return inject_s3a.main(["--quick"])
    import argparse
    class P(argparse.ArgumentParser):
        def error(self, m):
            sys.stderr.write("usage error: %s\n" % m)
            sys.exit(4)
    ap = P()
    ap.add_argument("--f"); ap.add_argument("--p")
    ap.add_argument("--name-f", default="r0573-s3a-f"); ap.add_argument("--name-p", default="r0573-s3a-p")
    ap.add_argument("--df0", required=True, help="the diskette in DF0 at power-on (the banner's disk=)")
    ap.add_argument("--shell-disk"); ap.add_argument("--shell-sha")
    ap.add_argument("--uart-drain", type=float, help="R0562's recorded UART drain figure, cycles a line (HK6)")
    for k in ("a1", "a2", "a3", "a4", "a5", "a6", "a7"):
        ap.add_argument("--" + k)
    ap.add_argument("--a8"); ap.add_argument("--forma")
    ns = ap.parse_args(argv)
    if not ns.f and not ns.p:
        ap.error("give --f and/or --p")
    paths = {}
    if ns.f: paths[1] = ns.f
    if ns.p: paths[2] = ns.p
    ans = parse_answers(ns)
    if ns.f:
        if not ns.shell_disk:
            ap.error("--shell-disk is required with --f")
        e = check_answers(ans)
        if e:
            ap.error("; ".join(e))
    a = {"name": {1: ns.name_f, 2: ns.name_p}, "df0": ns.df0, "shell_disk": ns.shell_disk, "shell_sha": ns.shell_sha, "ans": ans, "uart_drain": ns.uart_drain, "forma": ns.forma}
    try:
        overall, code, _ = run(paths, a)
    except Unreadable as e:
        print("UNREADABLE: %s" % e)
        return 2
    return code

if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
