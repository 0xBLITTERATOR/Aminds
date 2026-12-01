#!/usr/bin/env python3
"""read_s3b.py - R0574's reader of the two S3b logs (specs/usb_mouse_joystick.md MJ-16.3, MJ-12.4, MJ-9.2, MJ-16.6, section 21 N-3; the criteria were written there BEFORE this script).

  python3 -I -B read_s3b.py --f r0574_s3b_f.log --p r0574_s3b_p.log --df0 <Spooky Town diskette name> --wb-disk <Workbench 1.3 diskette name> --game-disk <joystick title diskette name>
                            --a1 si|no ... --a12 si|no (a8 alone may be na, N-5) [--velocita troppo-veloce|giusta|troppo-lenta] [--uart-drain <cycles a line>] [--kbd-drain <cycles a line>]
  python3 -I -B read_s3b.py --selftest

Boot 1 (the F image) is read with his twelve answers (docs/gate3/run_sheet_s3b.txt), boot 2 (the P image, the core-0 probe) without. Either log may be given alone (INCOMPLETE then, never PASS).
His answers, in the sheet's order: a1 "il joystick era collegato prima di accendere", a2 "il puntatore segue la mano in tutte e quattro le direzioni", a3 "il tasto sinistro seleziona
un'icona", a4 "il tasto destro apre la barra dei menu", a5 "il puntatore si ferma quando lascio il mouse", a6 "il joystick muove e spara nel gioco", a7 "staccando il joystick non resta
nessuna direzione", a8 "staccando il mouse con un tasto premuto non resta niente premuto", a9 "demo come sempre", a10 "il gioco del joystick e' partito", a11 "ho mosso il mouse come
chiesto", a12 "ho mosso il joystick come chiesto".

Exit: 0 PASS, 1 FAIL, 2 the log unreadable, 3 INVALID, 4 a usage error, 5 INCOMPLETE (one boot only, valid).
Order of the verdict (one boot): (1) INVALID of the capture itself (not a reading); (2) every FAIL the LOG shows (a defect is a defect whatever the diskette), EXCEPT the rows whose premise his
answers or the log's own cross-check deny (the joystick not cold-plugged: the pad rows and HP2; the mouse not moved: pt_rep; the joystick not moved: pd_chg), which are dropped and make the boot
INVALID; (3) INVALID of the precondition, the diskette or the order (a1, a10, a11, a12, the cold-plug cross-check, the swaps, no reset after a swap); (4) his FAIL answers (a2-a9).
N-5 (2026-11-30, blind_review_n5c finding 3): the capture INVALIDs STATUS-GAP and STATUS-RATIO are the exception to (1): they yield to every FAIL of (2), then stand with the INVALIDs of (3).

Gate 3b's lessons of R0573 (spec section 21 N-1): the guest's reset (Ctrl-Amiga-Amiga) REWINDS machine time and the image prints, once per rewind, "[R0449 KS] MACHINE TIME REWOUND (reset): ..."
(guest.c:1202), the status labels t= restart at 5. The reader FOLLOWS the rewinds: the boot's length is the sum of the segments, every comparison of times is on T (the sum), never on the label;
the two-line comparisons whose margins are the lines' own clock (IP8, IP10b) are made inside one segment and never take the first line of a segment as an endpoint (N-3: the first line of a boot
carries the pre-init stall: pt_defer > 0, held pipes: information). R0573 Gate 3b N-8 (the wire is not read before kbd_input_init) is the reason for the N-3 reserve: a dropped edge group
(pd_drop, pt_drop, kb_drop > 0) is a FAIL by IP4, and the first line's signature (pt_defer > 0, a drop) names it FP35.

The format of every line read here was taken from the SPEC (MJ-12.3's " pt:" and " pd:" tokens) and from the image's sources (usb_boot.c usb0_kb_field and usb0_format_rec, main.c ks_on_status,
ks_disk_swap, am_storage_rpi4.c's load line, core0_probe.c), NOT from a capture: no image of R0574 has run on a board. tests/target/FORMAT_NOTES.txt lists the assumptions the code must match.
"""
import math, os, re, statistics, sys

M32 = 0xFFFFFFFF
STATUS = re.compile(r"^\[R0449 KS\] t=(\d+)s ")
REWOUND = "[R0449 KS] MACHINE TIME REWOUND (reset)"
PERIOD = 5          # the status window, seconds (KS_STATUS_CCK = 5 * CCK_HZ_PAL, guest.c:771): the guest seconds between two status lines inside a segment
BANNER = re.compile(r"^=== Aminds IMAGE: (\S+) \[(.*)\] ===$")
KB = re.compile(r" kb: rep=(\d+) short=(\d+) edge=(\d+) fr=(\d+) drop=(\d+) hold=(\d+) idle=(\d+)/(\d+)/(\d+) prot=(\d+)/(\d+)/(\d+) led=(\d+)/(\d+)/(\d+)/(\d+)/(\d+) "
                r"mnt=(\d+)/(\d+) skip=(\d+) kbwr=(\d+) wr=(\d+) rd=(\d+)(?= |$)")
KBNAMES = ["rep", "short", "edge", "fr", "drop", "hold", "idle_ok", "idle_stall", "idle_fail", "prot_ok", "prot_stall", "prot_fail", "led_sent", "led_ok", "led_stall",
           "led_fail", "led_last", "mount", "unmount", "skip", "kbwr", "wr", "rd"]
PT = re.compile(r" pt: rep=(\d+) short=(\d+) lost=(\d+) fr=(\d+) floor=(\d+) stat=(\d+) defer=(\d+) drop=(\d+) hold=(\d+) prot=(\d+)/(\d+)/(\d+) mnt=(\d+)/(\d+) skip=(\d+) "
                r"park=(\d+)/(\d+)/(\d+)(?= |$)")
PTNAMES = ["rep", "short", "lost", "fr", "floor", "stat", "defer", "drop", "hold", "prot_ok", "prot_stall", "prot_fail", "mount", "unmount", "skip", "park", "unpark", "pdrop"]
PD = re.compile(r" pd: rep=(\d+) chg=(\d+) lost=(\d+) drop=(\d+) hold=(\d+) mnt=(\d+)/(\d+) unsup=(\d+) named=(\d+) other=(\d+) map=(\d+)(?= |$)")
PDNAMES = ["rep", "chg", "lost", "drop", "hold", "mount", "unmount", "unsup", "named", "other", "map"]
USB = re.compile(r" usb: (?:(torn)|st=(start|run|dead|none) dev=(\d+) hub=(\d+) ev=(\d+) cmd=(\d+) err=(\d+) lost=(\d+) late=(\d+) polls=(\d+) ttq=(\d+) stk=(\d+) x=(\S+))(?= |$)")
LOADED = re.compile(r"^\[R0463\] storage: loaded (.+?) bytes=(\d+) clusters=(\d+) sectors=(\d+) stop=(\d+)us sha256=([0-9a-f]{64})$")
REQ = re.compile(r"^\[R0479\] disk change requested: (.+)$")
INSERTED = re.compile(r"^\[R0479\] inserted: (.+?) - DSKCHANGE stays low")
SWAP_REFUSED = re.compile(r"^\[R0479\] (?:eject refused|WARNING: the outgoing diskette|load failed|insert refused)|^\[R0529\] (?:disk change NOT taken|swap interval refused|the drive stays EMPTY)|"
                          r"^\[R0522\] disk change NOT taken|^\[R0571\] disk change NOT taken|^\[R0572\] df\d disk change NOT taken")
SLOTS = ["step", "pres", "draw", "sink", "drain", "bound", "field", "clean", "pace"]
C0P_S = re.compile(r"^\[C0P\] (\d+) S " + " ".join(r"%s=(\d+)/(\d+)/(\d+)" % s for s in SLOTS) + r"$")
C0P_W = re.compile(r"^\[C0P\] (\d+) W cyc=(\d+) lines=(\d+)$")
REC_HUB = re.compile(r"^\[USBH\] hub t=(\d+) slot=(\d+) ")
REC_PORT = re.compile(r"^\[USBH\] port t=(\d+) hub=(\d+)\.(\d+) ev=(\w+) ")
REC_DEV = re.compile(r"^\[USBH\] dev t=(\d+) slot=(\d+) .*? parent=(\S+) vid=0x([0-9a-f]{4}) pid=0x([0-9a-f]{4}) ")
REC_IF = re.compile(r"^\[USBH\] if t=(\d+) slot=(\d+) if=(\d+) cls=(\d+)/(\d+)/(\d+) ")
REC_HID = re.compile(r"^\[USBH\] hid t=(\d+) slot=(\d+) if=(\d+) (?:rdlen=(\d+) rdsum=0x([0-9a-f]+)|rd=(\w+)(?: cc=(\d+))?)")
REC_RDESC = re.compile(r"^\[USBH\] rdesc (?:t=\d+ )?slot=(\d+) if=(\d+) off=(\d+) len=(\d+) hex=([0-9a-f]*)")
REC_NOTE = re.compile(r"^\[USBH\] note t=\d+ what=(\w+) n=(\S+)")
REC_GONE = re.compile(r"^\[USBH\] gone t=(\d+) slot=(\d+) reason=(\w+) ")
YES, NO, NA = "si", "no", "na"
CPRO = ("0079", "181c")
CCK_HZ = 3546895    # AM_TIMING_CCK_HZ_PAL (include/aminds/am_timing.h:58): the Amiga colour clock, the unit of max_step_cck
RISK_PTR_UNPLUG = "R-USB-PTR-UNPLUG-BOARD"
COLD_MS = 2000      # the cold-plug cross-check's convention (MJ-16.3): not a measurement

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

def tok(line, name):
    m = re.search(r" %s=(-?\d+|true|false|0x[0-9A-Fa-f]+)(?= |$)" % re.escape(name), line)
    if not m:
        return None
    v = m.group(1)
    if v in ("true", "false"):
        return v == "true"
    return int(v, 16) if v.startswith("0x") else int(v)

def parse_status(L):
    out = []
    rew = [i for i, l in enumerate(L) if l.startswith(REWOUND)]
    for i, l in enumerate(L):
        m = STATUS.match(l)
        if not m:
            continue
        d = {"i": i, "t": int(m.group(1)), "line": l, "seg": sum(1 for r in rew if r < i)}
        k, p, q = KB.search(l), PT.search(l), PD.search(l)
        d["kb"] = dict(zip(KBNAMES, map(int, k.groups()))) if k else None
        d["pt"] = dict(zip(PTNAMES, map(int, p.groups()))) if p else None
        d["pd"] = dict(zip(PDNAMES, map(int, q.groups()))) if q else None
        d["snap"] = bool(d["kb"] and d["pt"] and d["pd"])
        u = USB.search(l)
        d["usb"] = None
        if u:
            d["usb"] = {"torn": u.group(1) is not None, "st": u.group(2), "stk": int(u.group(12)) if u.group(12) else None, "polls": int(u.group(10)) if u.group(10) else None}
        for n in ("kbd_present", "kbd_bad_sync", "kbd_bad_frame", "kbd_seq_gaps", "kbd_host", "dm_opens", "dm_orphan", "kbd_packets", "wire_rd", "ratio", "max_step_cck", "lead_min_us", "late"):
            d[n] = tok(l, n)
        m2 = re.search(r" lead_min_us=(none|-?\d+)(?= |$)", l)
        d["lead"] = None if (not m2 or m2.group(1) == "none") else int(m2.group(1))
        d["lead_seen"] = m2 is not None
        m3 = re.search(r" throttled=(0x[0-9A-Fa-f]+)", l)
        d["thr"] = int(m3.group(1), 16) if m3 else None
        out.append(d)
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
    firsts = {}
    for d in out:
        o, first = base[d["seg"]]
        d["T"] = d["t"] if d["seg"] == first_seg else o + d["t"] - first + PERIOD
        d["lbl"] = "t=%d" % d["t"] + ("" if d["seg"] == 0 else " (after reset %d)" % d["seg"])
        firsts.setdefault(d["seg"], d["i"])
        d["first_of_seg"] = (firsts[d["seg"]] == d["i"])
    return out

# ---------------------------------------------------------------- the identities (MJ-12.4)
def ip1_sum(s):
    k, p, q = s["kb"], s["pt"], s["pd"]
    return k["fr"] + p["fr"] + p["floor"] + p["stat"] + p["mount"] + p["unmount"] + q["chg"] + q["mount"] + q["unmount"] + q["unsup"]

def status_defects(S):
    """N-5 repeat review condition 1: a CAPTURE defect of the status lines. Inside a segment a step of t= other than PERIOD is a missing (or doubled) line, and a ratio of 0 or none
    on a line that is not the first of its segment is a lying or torn line; the first line after a reset is legitimate (its window starts at the mark of the reset), so it is never judged here."""
    gap, rat = [], []
    segs = {}
    for s in S:
        segs.setdefault(s["seg"], []).append(s)
    for full in segs.values():
        for n in range(1, len(full)):
            k, pv = full[n], full[n - 1]
            if k["t"] - pv["t"] != PERIOD:
                gap.append(k["lbl"])
            elif not k["ratio"] or k["ratio"] <= 0:
                rat.append(k["lbl"])
    return gap, rat

def identities(S, why, pairinfo=None):
    """Appends (name, label, text) to why for each violation. pairinfo (a dict, optional) receives the counts of the pairs IP7b/IP8/IP10b judged and did not judge (N-5)."""
    snap = [s for s in S if s["snap"]]
    first_line_of_boot = S[0]["i"] if S else None
    for s in S:
        k, p, q = s["kb"], s["pt"], s["pd"]
        if s["snap"]:
            if (k["kbwr"] - 5 * ip1_sum(s)) & M32:
                why.append(("IP1", s["lbl"], "kb_wr %d != 5 * (kb_fr + pt_fr + pt_floor + pt_stat + pt_mount + pt_unmount + pd_chg + pd_mount + pd_unmount + pd_unsup) = %d" % (k["kbwr"], 5 * ip1_sum(s))))
            if sgn32(k["wr"] - k["kbwr"]) < 0:
                why.append(("IP1b", s["lbl"], "wr %d lags the snapshot's kb_wr %d" % (k["wr"], k["kbwr"])))
            d = (k["wr"] - k["rd"]) & M32
            if d > 512:
                why.append(("I2", s["lbl"], "wr - rd = %d outside 0..512 (wr %d rd %d)" % (d, k["wr"], k["rd"])))
            drops = []
            if k["drop"]: drops.append("kb_drop %d" % k["drop"])
            if p["drop"]: drops.append("pt_drop %d" % p["drop"])
            if q["drop"]: drops.append("pd_drop %d" % q["drop"])
            if p["lost"]: drops.append("pt_lost %d" % p["lost"])
            if drops:
                fp = "FP35 (the first status line carries the pre-init stall: pt_defer %d, the ring was not read before kbd_input_init and the N-3 reserve was exceeded or absent)" % p["defer"] \
                    if (s["first_of_seg"] and s["seg"] == 0) else \
                    "FP11 (a group dropped after the first status line, while core 0 was reading; pt_defer %d is cumulative and counts the pre-init stall too, so it cannot be read as zero)" % p["defer"]
                why.append(("IP4", s["lbl"], "%s: %s" % (", ".join(drops), fp)))
            if not (0 <= k["mount"] - k["unmount"] <= 1):
                why.append(("IP6", s["lbl"], "kb_mount - kb_unmount = %d outside 0..1" % (k["mount"] - k["unmount"])))
            if not (0 <= p["mount"] - p["unmount"] <= 1):
                why.append(("IP6", s["lbl"], "pt_mount - pt_unmount = %d outside 0..1" % (p["mount"] - p["unmount"])))
            if not (0 <= q["mount"] - q["unmount"] <= 1):
                why.append(("IP6", s["lbl"], "pd_mount - pd_unmount = %d outside 0..1" % (q["mount"] - q["unmount"])))
            if q["chg"] > q["rep"]:
                why.append(("IP7", s["lbl"], "pd_chg %d > pd_rep %d" % (q["chg"], q["rep"])))
            if p["fr"] > 3 * p["rep"]:
                why.append(("IP7", s["lbl"], "pt_fr %d > 3 * pt_rep %d" % (p["fr"], 3 * p["rep"])))
            if q["unsup"] > max(1, q["mount"]):
                why.append(("IP7", s["lbl"], "pd_unsup %d > 1 per mount (mounts %d)" % (q["unsup"], q["mount"])))
            sl = sgn32(p["park"] - p["unpark"] - p["pdrop"])
            if sl not in (0, 1):
                why.append(("IP10", s["lbl"], "pt_park - pt_unpark - pt_pdrop = %d outside 0..1" % sl))
        if s["kbd_seq_gaps"]:
            why.append(("IP4", s["lbl"], "kbd_seq_gaps %d" % s["kbd_seq_gaps"]))
        if s["kbd_bad_frame"] or s["kbd_bad_sync"]:
            why.append(("I5", s["lbl"], "kbd_bad_frame %s kbd_bad_sync %s" % (s["kbd_bad_frame"], s["kbd_bad_sync"])))
        elif s["wire_rd"] is not None and s["kbd_packets"] is not None:
            e = (s["wire_rd"] - 5 * s["kbd_packets"]) & M32
            if e > 4:
                why.append(("I3", s["lbl"], "wire_rd - 5 * kbd_packets = %d outside 0..4 (wire_rd %d packets %d)" % (sgn32(e), s["wire_rd"], s["kbd_packets"])))
            if k is not None and (s["wire_rd"] - k["rd"]) & M32:
                why.append(("I3", s["lbl"], "wire_rd %d != rd %d" % (s["wire_rd"], k["rd"])))
    # IP1c: L and a later L2 at least 2 s after it, the SUM of IP1's counters the same on both: wr(L) == kb_wr(L2) (and == 5 * the sum)
    for a in range(len(snap)):
        for b in range(a + 1, len(snap)):
            L1, L2 = snap[a], snap[b]
            if L2["T"] - L1["T"] >= 2 and ip1_sum(L1) == ip1_sum(L2):
                if (L1["kb"]["wr"] - L2["kb"]["kbwr"]) & M32 or (L1["kb"]["wr"] - 5 * ip1_sum(L2)) & M32:
                    why.append(("IP1c", L1["lbl"], "the sum of IP1's counters %d the same at %s and %s, but wr(%s) = %d, kb_wr(%s) = %d, 5 * sum = %d"
                                % (ip1_sum(L1), L1["lbl"], L2["lbl"], L1["lbl"], L1["kb"]["wr"], L2["lbl"], L2["kb"]["kbwr"], 5 * ip1_sum(L2))))
                    break
    # IP7b, IP8, IP10b: pairs of lines in ONE segment, the first line of a segment never an endpoint. N-5 (2026-11-30): the interval is the TRUE (real) time, NOT t(L2) - t(L1).
    # t= on a status line is GUEST (machine) time; ratio= on each line is (guest ms / real ms) x 100 over the window that ENDS at that line (guest.c: d_cck = cck - mark_cck, d_t = now - mark_t,
    # ratio = (d_cck * hz * 100 + den/2) / den; mark_* are set at the previous status line, at the start and at a rewind), so the real time of the window ending at line k is
    # (t(k) - t(k-1)) * 100 / ratio(k) and the true interval from L1 to L2 is the sum over the lines k after L1 up to and including L2 (the window of L1 itself is before L1 and is not part of it).
    # The margin is derived: (a) ratio is an INTEGER rounded to nearest, so the real ratio is in [r - 0.5, r + 0.5] and a window's real time is in [g*100/(r+0.5), g*100/(r-0.5)] (at most 0.5 percent
    # of the window at ratio 100, 0.6 percent at 80), summed per window; (b) t= prints the threshold next_status, while d_cck is measured when the check fires, up to one loop step later: the
    # overshoot of a line is below its own max_step_cck, so each window's guest time is the label difference +- (max_step_cck(k) + max_step_cck(k-1)) / CCK_HZ (a missing max_step_cck counts 0);
    # (c) the old +-2 s of snapshot age (one publication period plus at most a poll interval, R0573 review_3 M5) is kept as it was. A ratio of 0 or a missing ratio on any line of the span: the
    # pair is not judged (counted, printed as INFORMATION). The overshoot margin in (b) is WIDER than the exact one (the exact bounds of a window are [gd - ms(k-1)/H, gd + ms(k)/H]; this uses
    # +-(ms(k) + ms(k-1))/H), by at most about 1.3 ms a window: accepted, it is far below the 2 s snapshot age and the 0.5 percent rounding margin, and it can only widen a bound.
    # N-5 condition 4: ratio(k) covers the window that ENDS at line k, which is one status period; if t(k) - t(k-1) is not PERIOD inside a segment, a line is missing (or doubled) and
    # ratio(k) would stand for a longer span than it measured: every pair whose span crosses that step is not judged (counted, printed as INFORMATION, like ratio=0).
    # The lower bounds are rounded UP (math.ceil: an integer count below the real bound is below it), the upper bounds DOWN (int on a positive number: a count above the floor of the bound is above it;
    # the "+ 1" of the floor's upper bound is one count deliberately granted).
    judged = skipped = gapskip = 0
    segs = {}
    for s in S:
        segs.setdefault(s["seg"], []).append(s)
    for g, full in segs.items():
        pos = {id(s): n for n, s in enumerate(full)}
        lo_c, hi_c, bad_c, gap_c = [0.0], [0.0], [0], [0]
        for n in range(1, len(full)):
            k, pv = full[n], full[n - 1]
            gd, r = k["t"] - pv["t"], k["ratio"]
            gap_c.append(gap_c[-1] + (1 if gd != PERIOD else 0))
            if not r or r <= 0 or gd != PERIOD:
                lo_c.append(lo_c[-1]); hi_c.append(hi_c[-1]); bad_c.append(bad_c[-1] + 1)
                continue
            ov = ((k.get("max_step_cck") or 0) + (pv.get("max_step_cck") or 0)) / CCK_HZ
            lo_c.append(lo_c[-1] + max(0.0, gd - ov) * 100.0 / (r + 0.5))
            hi_c.append(hi_c[-1] + (gd + ov) * 100.0 / (r - 0.5))
            bad_c.append(bad_c[-1])
        lst = [s for s in full if s["snap"] and not s["first_of_seg"]]
        for a in range(len(lst)):
            for b in range(a + 1, len(lst)):
                L1, L2 = lst[a], lst[b]
                i1, i2 = pos[id(L1)], pos[id(L2)]
                if bad_c[i2] - bad_c[i1]:
                    skipped += 1
                    gapskip += 1 if gap_c[i2] - gap_c[i1] else 0
                    continue
                judged += 1
                D = L2["t"] - L1["t"]                      # the guest's seconds, kept for the printed row
                Tlo, Thi = lo_c[i2] - lo_c[i1], hi_c[i2] - hi_c[i1]    # the true interval's bounds, real seconds
                span = "D = %d s guest, true interval %.1f..%.1f s real" % (D, Tlo, Thi)
                p1, p2 = L1["pt"], L2["pt"]
                if p1["mount"] == p2["mount"] and p1["mount"] - p1["unmount"] == 1 and p2["mount"] - p2["unmount"] == 1 and p1["unmount"] == p2["unmount"]:
                    if Tlo >= 2 and (p2["floor"] + p2["stat"]) <= (p1["floor"] + p1["stat"]):
                        why.append(("IP7b", L1["lbl"], "pt_mount - pt_unmount == 1 on %s and %s (%s) but pt_floor + pt_stat did not grow: the mouse's duties are not running" % (L1["lbl"], L2["lbl"], span)))
                    if Tlo >= 4:
                        df, ds = p2["floor"] - p1["floor"], p2["stat"] - p1["stat"]
                        fmax, fmin = int(125 * (Thi + 2) + 1), math.ceil(100 * (Tlo - 2))
                        if df > fmax or df < fmin:
                            why.append(("IP8", L1["lbl"], "pt_floor grew %d in %s (allowed %d..%d): FP7" % (df, span, fmin, fmax)))
                        smax, smin = int(Thi + 3), math.ceil(Tlo - 4)
                        if ds > smax or ds < smin:
                            why.append(("IP8", L1["lbl"], "pt_stat grew %d in %s (allowed %d..%d): FP8" % (ds, span, smin, smax)))
                if Tlo >= 4 and p1["park"] == p2["park"] and sgn32(p2["park"] - p2["unpark"] - p2["pdrop"]) > 0:
                    why.append(("IP10b", L1["lbl"], "a report parked before %s and still standing at %s with no further park (%s): the feed does not run or core 0 does not drain" % (L1["lbl"], L2["lbl"], span)))
    if pairinfo is not None:
        pairinfo["judged"], pairinfo["skipped"], pairinfo["gap"] = judged, skipped, gapskip
    # R0573's I6 cross-check (guarded as R0573 Gate 3 did) for the keyboard
    last_change_t, prev, ch = None, None, []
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
            why.append(("IP6", s["lbl"], "kb_mount - kb_unmount = %d but kbd_present = %s, stable on the next line too" % (s["kb"]["mount"] - s["kb"]["unmount"], s["kbd_present"])))

def rule_l(S, upto_idx):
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

# ---------------------------------------------------------------- the USB records
def usb_records(L):
    """-> dict: enums (each device's enumeration: dev, hids, ifs in file order), hubs {slot: t}, ports [(i, t, slot, port, ev)], rdesc {(slot,if): [(off,len,hex)]}, hidlen {(slot,if): (rdlen,rdsum,i)}, notes, gones"""
    enums, hubs, ports, rdesc, hidlen, notes, gones = [], {}, [], {}, {}, [], []
    pend_hid, pend_if = {}, {}
    for i, l in enumerate(L):
        m = REC_HUB.match(l)
        if m:
            hubs.setdefault(int(m.group(2)), int(m.group(1)))
            continue
        m = REC_PORT.match(l)
        if m:
            ports.append((i, int(m.group(1)), int(m.group(2)), int(m.group(3)), m.group(4)))
            continue
        m = REC_HID.match(l)
        if m:
            slot, ifn = int(m.group(2)), int(m.group(3))
            pend_hid.setdefault(slot, []).append({"if": ifn, "rd": m.group(6), "len": int(m.group(4)) if m.group(4) else None, "sum": int(m.group(5), 16) if m.group(5) else None, "i": i})
            if m.group(4):
                hidlen[(slot, ifn)] = (int(m.group(4)), int(m.group(5), 16), i)
            continue
        m = REC_IF.match(l)
        if m:
            pend_if.setdefault(int(m.group(2)), []).append({"if": int(m.group(3)), "cls": (int(m.group(4)), int(m.group(5)), int(m.group(6))), "i": i})
            continue
        m = REC_DEV.match(l)
        if m:
            slot = int(m.group(2))
            enums.append({"i": i, "t": int(m.group(1)), "slot": slot, "parent": m.group(3), "vid": m.group(4), "pid": m.group(5),
                          "hids": pend_hid.pop(slot, []), "ifs": pend_if.pop(slot, [])})
            continue
        m = REC_RDESC.match(l)
        if m:
            rdesc.setdefault((int(m.group(1)), int(m.group(2))), []).append((int(m.group(3)), int(m.group(4)), m.group(5), i))
            continue
        m = REC_NOTE.match(l)
        if m:
            notes.append((i, m.group(1), m.group(2)))
            continue
        m = REC_GONE.match(l)
        if m:
            gones.append((i, int(m.group(1)), int(m.group(2)), m.group(3)))
    return {"enums": enums, "hubs": hubs, "ports": ports, "rdesc": rdesc, "hidlen": hidlen, "notes": notes, "gones": gones}

def check_dump(rec):
    """MJ-9.2: for every (slot, if) with rdesc records: the record count is ceil(min(len,256)/16), the offsets 0,16,..., each chunk's length 2*min(16, len - off) hex digits, and for len <= 256 the
    sum of the bytes equals the HID LEN record's rdsum (and its rdlen == len). -> list of text for each violation"""
    bad = []
    for (slot, ifn), chunks in rec["rdesc"].items():
        ln = chunks[0][1]
        want = (min(ln, 256) + 15) // 16
        if len(chunks) != want:
            bad.append("slot %d if %d: %d rdesc records, %d expected for len %d" % (slot, ifn, len(chunks), want, ln))
            continue
        total, okc = 0, True
        for k, (off, l2, hx, _) in enumerate(chunks):
            if off != 16 * k or l2 != ln or len(hx) != 2 * min(16, ln - off):
                bad.append("slot %d if %d: record %d has off=%d len=%d and %d hex digits (want off %d, len %d, %d digits)" % (slot, ifn, k, off, l2, len(hx), 16 * k, ln, 2 * min(16, ln - off)))
                okc = False
                break
            total += sum(int(hx[j:j + 2], 16) for j in range(0, len(hx), 2))
        if not okc:
            continue
        hl = rec["hidlen"].get((slot, ifn))
        if hl is None:
            bad.append("slot %d if %d: rdesc records with no HID LEN record" % (slot, ifn))
        elif hl[0] != ln:
            bad.append("slot %d if %d: rdesc len %d, the HID LEN record's rdlen %d" % (slot, ifn, ln, hl[0]))
        elif ln <= 256 and total != hl[1]:
            bad.append("slot %d if %d: the printed bytes sum to 0x%08x, the HID LEN record's rdsum 0x%08x (a chunk off by one, a swapped order)" % (slot, ifn, total, hl[1]))
    return bad

def verdict(st, cause="", why=""):
    return {"st": st, "cause": cause, "why": why}

# ---------------------------------------------------------------- the reader
def read_boot(path, boot, a):
    L = lines_of(path)
    rows, info, hk = [], [], {}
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
    if " usb-host=on usb-kbd=on usb-ptr=on" not in cfg:
        return verdict("INVALID", "WRONG-IMAGE", "the banner lacks ' usb-host=on usb-kbd=on usb-ptr=on' (the wrong image)"), rows, hk, info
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
    fails = []            # (cause, why, premise) premise in {None, "cold", "mouse", "pad"}: the rows his answers or the cold cross-check can deny
    def F(cause, why, premise=None):
        fails.append((cause, why, premise))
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
    snap = [s for s in S if s["snap"]]
    segtxt = []
    for k in sorted({s_["seg"] for s_ in S}):
        ss = [s_["t"] for s_ in S if s_["seg"] == k]
        segtxt.append("%d..%d" % (ss[0], ss[-1]))
    rows.append("STATUS lines %d (t = %s s), with the kb/pt/pd snapshot %d, without (torn or none) %d" % (len(S), ", ".join(segtxt), len(snap), len(S) - len(snap)))
    if rew:
        rows.append("RESETS %d reset(s) followed (REWOUND lines), %d segment(s), boot length %d s" % (len(rew), len({s_["seg"] for s_ in S}), last["T"]))
    rec = usb_records(L)
    kb = snap[-1]["kb"] if snap else None
    pt = snap[-1]["pt"] if snap else None
    pd = snap[-1]["pd"] if snap else None
    if not snap:
        notekbt = [l for l in L if l.startswith("[USBH] note ") and ("what=kbt" in l or "what=ptt" in l)]
        F("NO-SNAPSHOT", "no status line carries the kb, pt and pd snapshot" + (" (a note: %s: a glue was disabled)" % notekbt[0].strip()[:60] if notekbt else ""))
    else:
        rows.append("KB  rep=%d short=%d edge=%d fr=%d drop=%d hold=%d prot=%d/%d/%d mnt=%d/%d skip=%d kbwr=%d wr=%d rd=%d" % tuple(kb[n] for n in ("rep", "short", "edge", "fr", "drop", "hold", "prot_ok", "prot_stall", "prot_fail", "mount", "unmount", "skip", "kbwr", "wr", "rd")))
        rows.append("PT  " + " ".join("%s=%d" % (n, pt[n]) for n in PTNAMES))
        rows.append("PD  " + " ".join("%s=%d" % (n, pd[n]) for n in PDNAMES))
        # the keyboard's rows of R0573 that still apply
        if boot == 1 and kb["rep"] == 0:
            F("NO-REPORT", "kb_rep == 0 (no keyboard report ever arrived: the menu and the resets need the keyboard)")
        if kb["prot_ok"] == 0:
            F("KB-PROT", "kb_prot ok == 0: prot=%d/%d/%d skip=%d" % (kb["prot_ok"], kb["prot_stall"], kb["prot_fail"], kb["skip"]))
        if kb["short"] > 0:
            F("KB-SHORT", "kb_short %d > 0" % kb["short"])
        # the mouse
        if pt["mount"] - pt["unmount"] != 1:
            F("MOUSE-NOT-ATTACHED", "pt_mount - pt_unmount = %d on the last line (the mouse is attached at the end of the sitting)" % (pt["mount"] - pt["unmount"]), "mouse_plug")
        if pt["prot_ok"] == 0:
            F("PTR-PROT", "pt_prot ok == 0 on the mouse that moves (HP1): prot=%d/%d/%d skip=%d" % (pt["prot_ok"], pt["prot_stall"], pt["prot_fail"], pt["skip"]), "mouse_plug")
        if boot == 1 and pt["rep"] == 0:
            F("PTR-NO-REPORT", "pt_rep == 0 (the mouse that he moved delivered no report)", "mouse")
        if pt["short"] > 0:
            F("PTR-SHORT", "pt_short %d > 0 (a boot mouse's report is at least 3 bytes, HID B.2)" % pt["short"])
        # the pad
        need = 2 if boot == 1 else 1
        if pd["mount"] < need:
            F("PAD-NOT-ATTACHED", "pd_mount %d < %d (%s): a dead pad (the attach frame was dropped or never sent)" % (pd["mount"], need, "the cold mount and the replug on another socket" if boot == 1 else "the cold mount"), "cold")
        if pd["map"] != 1:
            F("PD-MAP", "pd_map %d != 1 (the table of core 0 was absent, rejected or the walk failed: FP15, FP16)" % pd["map"])
        if pd["rep"] == 0:
            F("PAD-NO-REPORT", "pd_rep == 0 (the joystick delivered no report)", "cold")
        if boot == 1 and pd["chg"] == 0:
            F("PAD-NO-CHANGE", "pd_chg == 0 (the stick that he moved changed no switch word)", ("pad_moved", "cold"))
        if pd["unsup"] > 0:
            F("PAD-UNSUP", "pd_unsup %d > 0 (the refused pad: ptt state 2, FP16)" % pd["unsup"])
    if last is not None:
        if last["kbd_present"] is False:
            F("NOT-PRESENT", "kbd_present false on the last status line (%s)" % last["lbl"])
        if (last["dm_orphan"] or 0) > 0:
            F("ORPHAN", "dm_orphan %d > 0" % last["dm_orphan"])
    stks = [s["usb"]["stk"] for s in S if s["usb"] and s["usb"]["stk"] is not None]
    stkmax = max(stks) if stks else None
    if stkmax is not None and stkmax > 4096:
        F("STACK", "stk %d > 4,096" % stkmax)
    idw = []
    pairinfo = {}
    identities(S, idw, pairinfo)
    info.append("INFORMATION: IP7b/IP8/IP10b read %d pair(s) of lines on the TRUE interval (N-5: ratio-weighted, not the lines' guest t=); %d pair(s) NOT judged (a ratio of 0 or none on a line of the span, or a step of t= that is not %d s: a missing status line), %d of them across such a step" % (pairinfo.get("judged", 0), pairinfo.get("skipped", 0), PERIOD, pairinfo.get("gap", 0)))
    # the INFORMATION above still says what the pair guard skipped; the boot itself cannot PASS with a skipped span (the counts are never above 0 on a valid boot)
    gapl, ratl = status_defects(S)
    # N-5 repeat review 2 (finding 3): the capture INVALID yields to any FAIL (as BOOT-NOT-COMPLETED does): a missing line does not make a FATAL, a cumulative counter or the stack false;
    # the pair rules are protected by the per-pair guard. It is returned in the final verdict, after the FAIL list, together with the other INVALIDs.
    stat_inv = None
    if gapl:
        stat_inv = ("STATUS-GAP", "a status line is missing inside a segment (t= steps other than %d s before %s%s): a capture defect, not a reading" % (PERIOD, ", ".join(gapl[:4]), " ..." if len(gapl) > 4 else ""))
    elif ratl:
        stat_inv = ("STATUS-RATIO", "ratio= is 0 or missing on %s%s, a line that is not the first of its segment: a capture defect, not a reading" % (", ".join(ratl[:4]), " ..." if len(ratl) > 4 else ""))
    seen = set()
    for n, t, w in idw:
        key = (n, w[:40])
        if key in seen:
            continue
        seen.add(key)
        F(n, "%s: %s" % (t, w))
    if any(n == "IP4" and "FP35" in w for n, _, w in idw):
        rows.append("FP35 the first status line carries the pre-init stall AND a dropped group: the N-3 reserve was exceeded (or absent)")
    # the notes and the records
    for i, what, n in rec["notes"]:
        if what == "ptt":
            F("NOTE-PTT", "note what=ptt n=%s (the pad table is absent or rejected: FP15)" % n)
        elif what == "ptstage":
            F("NOTE-PTSTAGE", "note what=ptstage n=%s (the stage guard fired)" % n)
    if any(l.startswith("[USBH] dead ") and "why=ptr" in l for l in L):
        F("DEAD-PTR", "a DEAD with why=ptr")
    dmp = check_dump(rec)
    for t in dmp:
        F("DUMP", t)
    # the Competition Pro: the named rule, HP2
    cp_enums = [e for e in rec["enums"] if (e["vid"], e["pid"]) in (CPRO, ("0738", "2217"))]   # the same device under either identity (S2b #35)
    sw0738 = [e for e in rec["enums"] if e["vid"] == "0738"]
    cold_bad = None
    if cp_enums:
        e0 = cp_enums[0]
        named = [h for h in e0["hids"] if h["rd"] == "named"]
        if not named:
            F("NAMED-NOT-TAKEN", "no hid record 'rd=named' for 0x0079:0x181c at its FIRST enumeration (slot %d): the named rule did not act (FP14, FP15)" % e0["slot"], "cold")
        if any(k[0] == e0["slot"] and v[0][3] < e0["i"] for k, v in rec["rdesc"].items()):
            F("NAMED-RDESC", "an rdesc record for the Competition Pro's slot: its descriptor was requested", "cold")
        # the cold-plug cross-check (MJ-16.3, anchored on the hub's own record)
        try:
            hs, hp = e0["parent"].split(".")
            hs, hp = int(hs), int(hp)
        except ValueError:
            hs = hp = None
        if hs is not None and hs in rec["hubs"]:
            conn = [p for p in rec["ports"] if p[2] == hs and p[3] == hp and p[4] == "connect"]
            if conn and conn[0][1] - rec["hubs"][hs] > COLD_MS:
                cold_bad = "the Competition Pro's first dev record (slot %d, parent %s) belongs to a port whose first connect record is at t=%d ms, %d ms after the hub's own record (t=%d ms): a hot-plug, not the hub's first port scan (> %d ms)" \
                    % (e0["slot"], e0["parent"], conn[0][1], conn[0][1] - rec["hubs"][hs], rec["hubs"][hs], COLD_MS)
        # a connect on its own hub port with no disconnect since the previous connect (HP2's evidence)
        if hs is not None:
            state, orphans = None, []
            for p in rec["ports"]:
                if p[2] == hs and p[3] == hp:
                    if p[4] == "connect":
                        if state == "connect":
                            orphans.append(p)
                        state = "connect"
                    elif p[4] == "disconnect":
                        state = "disconnect"
            if orphans:
                info.append("INFORMATION: HP2 evidence: %d connect record(s) on the Competition Pro's own hub port %s with no disconnect since the previous connect (the device left and came back by itself: S2b #29 against #47)" % (len(orphans), e0["parent"]))
    else:
        if boot == 1:
            F("NO-PAD-ENUM", "no dev record for 0x0079:0x181c in the whole boot (the joystick never enumerated, or enumerated as another identity)", "cold")
    for e in sw0738:
        F("HP2", "a dev record with vid 0x0738 pid 0x%s (slot %d, t=%d ms): the Competition Pro switched identity although it was never asked (HP2 REFUTED: FP21; a FAIL of P5, AT-8, even if a replug restores it)" % (e["pid"], e["slot"], e["t"]), "cold")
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
    # ---- information: the pre-init stall, the held pipes, the pending slot, the rdesc content
    if snap:
        f0 = snap[0]
        if f0["pt"]["defer"] > 0 or f0["pt"]["hold"] or f0["pd"]["hold"] or f0["kb"]["hold"]:
            info.append("INFORMATION: the first status line carries the pre-init stall (N-3, R0573 N-8): pt_defer %d, pt_hold %d, pd_hold %d, kb_hold %d, pt_floor %d: the floor was deferred and the keyboard and pad pipes held until core 0 began to drain; nothing is judged on it"
                        % (f0["pt"]["defer"], f0["pt"]["hold"], f0["pd"]["hold"], f0["kb"]["hold"], f0["pt"]["floor"]))
        late = [s for s in snap if not s["first_of_seg"] or s["seg"] > 0]
        if late:
            l2 = late[-1]
            if l2["pt"]["defer"] > snap[0]["pt"]["defer"]:
                info.append("INFORMATION: pt_defer grew after the first line (%d -> %d): the ring was full after kbd_input_init too (core 0 stalled)" % (snap[0]["pt"]["defer"], l2["pt"]["defer"]))
        if pt["park"] or pt["pdrop"] or pd["lost"]:
            info.append("INFORMATION: park=%d/%d/%d pd_lost=%d (a report was parked or a pad report discarded un-fed: the ring was full at some time; no SEQ gap by construction, MJ-8.5)" % (pt["park"], pt["unpark"], pt["pdrop"], pd["lost"]))
    if last is not None and snap and kb["fr"] > 0 and last["wire_rd"] == 0:
        info.append("INFORMATION: wire_rd 0 on the last line with kb_fr %d: the drain never ran" % kb["fr"])
    if snap and (kb["wr"] - kb["rd"]) & M32 == 512:
        info.append("INFORMATION: wr - rd = 512 on the last snapshot: the ring is full and core 0 is not draining")
    for what in ("kbt", "kbdproto", "kbstage", "ptrproto"):
        nl = [l for l in L if l.startswith("[USBH] note ") and (" what=%s " % what) in l]
        if nl:
            info.append("INFORMATION: %d note %s record(s), first: %s" % (len(nl), what, nl[0].strip()[:90]))
    errs = [l for l in L if l.startswith("[USBH] err ") and re.search(r"step=E1[789]", l)]
    if errs:
        info.append("INFORMATION: err records at E17-E19: %s" % "; ".join(e.strip()[:80] for e in errs[:3]))
    rd_other = sorted({(k[0], k[1], v[0][1]) for k, v in rec["rdesc"].items()})
    if rd_other:
        info.append("INFORMATION: rdesc records (HP9, HP10) for %s: the descriptors of the class 3/0/0 interfaces other than the named device's are in the log (at most 256 bytes each)"
                    % ", ".join("slot %d if %d len %d" % x for x in rd_other))
    if snap and pd["other"]:
        info.append("INFORMATION: pd_other %d (class 3/0/0 interfaces not driven: the receiver's if1 and if2), pd_named %d" % (pd["other"], pd["named"]))
    # ---- hypotheses
    cp_named = bool(cp_enums and [h for h in cp_enums[0]["hids"] if h["rd"] == "named"])
    if snap:
        hk["HP1"] = ("REFUTED", "pt_prot=%d/%d/%d, pt_skip %d" % (pt["prot_ok"], pt["prot_stall"], pt["prot_fail"], pt["skip"])) if pt["prot_ok"] == 0 and (pt["prot_stall"] or pt["prot_fail"] or pt["skip"]) else \
            ("CONFIRMED", "pt_prot ok %d, pt_rep %d" % (pt["prot_ok"], pt["rep"])) if pt["prot_ok"] >= 1 and pt["rep"] > 0 else ("NOT-REACHED", "no mouse reached E18 or no report arrived")
    else:
        hk["HP1"] = ("NOT-REACHED", "no snapshot")
    hk["HP2"] = ("REFUTED", "a dev record with vid 0x0738 (%d)" % len(sw0738)) if sw0738 else \
        ("CONFIRMED", "rd=named at the first enumeration, no dev with vid 0x0738, no rdesc for it") if cp_named and not any(k[0] == cp_enums[0]["slot"] for k in rec["rdesc"]) and not cold_bad else \
        ("NOT-REACHED", cold_bad or "no Competition Pro enumeration read")
    hk["HP3"] = ("CONFIRMED", "pd_rep %d > 0 (the report length 9 is not in the epst record: see FORMAT_NOTES; read from the guest's behaviour)" % pd["rep"]) if snap and pd["rep"] > 0 else ("NOT-REACHED", "pd_rep 0")
    hk["HP7"] = ("CONFIRMED", "%d windows up to menu opened, lead_min_us >= -5000, throttled 0" % len(rl_rows)) if rl_rows and not rl_bad else \
        ("REFUTED", "%d of %d windows violate rule L" % (len(rl_bad), len(rl_rows))) if rl_bad else ("NOT-REACHED", "no window")
    hk["HP9"] = ("CONFIRMED", "%d rdesc interface(s) printed, the sum identity holds" % len(rec["rdesc"])) if rec["rdesc"] and not dmp else \
        ("REFUTED", "the dump's identity is violated") if dmp else ("NOT-REACHED", "no class 3/0/0 request was made")
    hk["HP10"] = ("NOT-REACHED", "information: read from the printed descriptors after the sitting (a host test walks them)")
    # ---- the drain slot of the probe (boot 2)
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
            probe_fig = {"windows": len(ts), "per_line_median": statistics.median(perline), "per_call_median": statistics.median(percall) if percall else None, "max_call": max(Sd[t]["drain"][2] for t in ts)}
            rows.append("PROBE drain slot, %d windows (t >= 30): median %.1f cycles a line, median %s cycles a call, max call %d cycles"
                        % (len(ts), probe_fig["per_line_median"], "%.1f" % probe_fig["per_call_median"] if probe_fig["per_call_median"] is not None else "-", probe_fig["max_call"]))
            cmp_ = []
            for nm, key in (("R0562's UART figure", "uart_drain"), ("R0573's keyboard-wire figure", "kbd_drain")):
                if a.get(key) is not None:
                    cmp_.append("%s %s" % (nm, a[key]))
            hk["HP6"] = ("INFORMATION", "the drain with the mouse's floor flowing is %.1f cycles a line%s (information, never a FAIL)" % (probe_fig["per_line_median"], "; against " + ", ".join(cmp_) if cmp_ else "; no reference figure supplied"))
        else:
            hk["HP6"] = ("NOT-REACHED", "no [C0P] window at t >= 30 (no probe lines in the log)")
    else:
        hk["HP6"] = ("NOT-REACHED", "boot 2 reads it")
    # ---- boot 2: the counters sane only (+ the log's own FAILs and the HP2 row, AT-8)
    ans = a.get("ans", {})
    def A(k):
        return ans.get(k)
    # the cold-plug and moved premises
    inval = None
    if boot == 1:
        if A("a1") == NO:
            inval = ("NOT-COLD", "his a1: the joystick was NOT plugged before power-up (HP2 not read)")
        elif cold_bad:
            inval = ("NOT-COLD", "the log contradicts his 'si' (the cross-check of MJ-16.3): " + cold_bad)
        elif A("a11") == NO:
            inval = ("MOUSE-NOT-MOVED", "his a11: he did not move the mouse as asked (pt_rep cannot be read)")
        elif A("a12") == NO:
            inval = ("PAD-NOT-MOVED", "his a12: he did not move the joystick as asked (pd_chg cannot be read)")
    else:
        if cold_bad:
            inval = ("NOT-COLD", "the log's cold-plug cross-check: " + cold_bad)
    deny = set()
    if inval:
        if inval[0] == "NOT-COLD":
            deny = {"cold"}
        elif inval[0] == "MOUSE-NOT-MOVED":
            deny = {"mouse"}
        elif inval[0] == "PAD-NOT-MOVED":
            deny = {"pad_moved"}
    if boot == 1 and A("a11") == NO:
        deny.add("mouse")
    if boot == 1 and A("a12") == NO:
        deny.add("pad_moved")
    if inval and inval[0] == "NOT-COLD":
        deny |= {"cold"}
    if boot == 2:
        deny |= {"mouse", "pad_moved"}
        fails = [f for f in fails if f[0] not in ("PTR-NO-REPORT", "PAD-NO-CHANGE")]
    live = [f for f in fails if not (set((f[2],) if isinstance(f[2], str) or f[2] is None else f[2]) & deny)]
    # HP2 (the 0738 switch) and NAMED under a not-cold boot are dropped with the premise
    if boot == 2:
        if snap and kb["mount"] < 1:
            live.append(("NOT-MOUNTED", "kb_mount 0 on the last snapshot", None))
        if live:
            rows.extend("FAIL-ROW %s: %s" % (c, w) for c, w, _ in live)
            return verdict("FAIL", live[0][0], live[0][1]), rows, hk, info
        if stat_inv:
            return verdict("INVALID", stat_inv[0], stat_inv[1]), rows, hk, info
        if inval:
            return verdict("INVALID", inval[0], inval[1]), rows, hk, info
        return verdict("PASS"), rows, hk, info
    # ---- boot 1: the swaps and the order (read now, judged after the log's FAILs)
    reqs = [(i, REQ.match(l).group(1).strip()) for i, l in enumerate(L) if REQ.match(l)]
    loads = [(i, LOADED.match(l)) for i, l in enumerate(L) if LOADED.match(l) and i > kstart]
    ins = [(i, INSERTED.match(l).group(1).strip()) for i, l in enumerate(L) if INSERTED.match(l)]
    wb, game = a.get("wb_disk"), a.get("game_disk")
    inv2 = None
    def swap_ok(req_i, name, upto):
        """-> (cause, why) or None: the request at line req_i for `name`: loaded, inserted, and a REWOUND line after it (and before `upto` when given)"""
        ld = [m_ for i, m_ in loads if i > req_i and (upto is None or i < upto)]
        ii = [(i, n) for i, n in ins if i > req_i and (upto is None or i < upto)]
        ref = [l for i, l in enumerate(L) if i > req_i and (upto is None or i < upto) and SWAP_REFUSED.match(l)]
        if ref and not ii:
            return ("SWAP-REFUSED", "the swap of %s was refused: %s" % (name, ref[0][:100]))
        if not ld:
            return ("SWAP-NOT-LOADED", "the request names %s but no '[R0463] storage: loaded' line follows it" % name)
        if ld[0].group(1) != name:
            return ("WRONG-DISKETTE", "the load line names %r, the sheet's diskette is %r" % (ld[0].group(1), name))
        if not ii or ii[-1][1] != name:
            return ("SWAP-NOT-INSERTED", "no '[R0479] inserted: %s' follows the load" % name)
        if not any(r > req_i and (upto is None or r < upto) for r in rew):
            return ("NO-RESET-AFTER-SWAP", "no 'MACHINE TIME REWOUND (reset)' line follows the request of %s (line %d): the guest was never reset after the swap (Ctrl-Amiga-Amiga)" % (name, req_i + 1))
        return None
    if not reqs:
        inv2 = ("NO-SWAP", "no '[R0479] disk change requested:' line: no diskette was selected (the order or the menu)")
    elif not game or not wb:
        inv2 = ("USAGE", "the reader needs --wb-disk and --game-disk")
    else:
        gi = [i for i, n in reqs if n == game]
        wi = [i for i, n in reqs if n == wb and (not gi or i < gi[-1])]
        if not wi:
            inv2 = ("NO-SWAP-WB", "no request for the Workbench 1.3 diskette %r before the game's (names read: %s)" % (wb, "; ".join(n for _, n in reqs)))
        elif not gi:
            inv2 = ("NO-SWAP-GAME", "no request for the joystick title %r (names read: %s)" % (game, "; ".join(n for _, n in reqs)))
        else:
            inv2 = swap_ok(wi[-1], wb, gi[-1]) or swap_ok(gi[-1], game, None)
            if inv2 is None:
                rows.append("SWAPS %s then %s: requested, loaded, inserted and a guest reset after each, in order (%d request(s) in all)" % (wb, game, len(reqs)))
    info.append("INFORMATION: %d guest reset(s) read from the REWOUND lines (guest.c:1202)" % len(rew))
    # ---- hypotheses that need his answers
    hk["HP4"] = ("CONFIRMED", "his 'il joystick muove e spara si' and pd_chg %d" % pd["chg"]) if snap and A("a6") == YES and pd["chg"] > 0 else \
        ("REFUTED", "his 'il joystick muove e spara no' with the model's counters healthy: a finding for the title or the model") if A("a6") == NO else ("NOT-REACHED", "no answer or pd_chg 0")
    hk["HP5"] = ("CONFIRMED", "his 'il puntatore segue la mano si', the left and right buttons act") if A("a2") == YES and A("a3") == YES and A("a4") == YES else \
        ("REFUTED", "one of his pointer answers is no") if NO in (A("a2"), A("a3"), A("a4"), A("a5")) else ("NOT-REACHED", "no answer")
    # HP8 is split (spec section 21 N-5, 2026-11-30): the joystick half (his a7) and the mouse half (his a8 AND a mouse unplug in the log: pt_unmount >= 1 in this boot)
    hk["HP8j"] = ("CONFIRMED", "his a7 si, dm_orphan 0, pd_unmount %d" % pd["unmount"]) if snap and A("a7") == YES and not (last["dm_orphan"] or 0) else \
        ("REFUTED", "a direction stayed down after the joystick's unplug (his a7 no)") if A("a7") == NO else ("NOT-REACHED", "no answer")
    if snap and A("a8") == NO:
        hk["HP8m"] = ("REFUTED", "a button stayed down after the mouse's unplug (his a8 no)")
    elif A("a8") == NA:
        hk["HP8m"] = ("NOT-REACHED", "his a8 na (he did not do the step): the named risk %s: the mouse unplugged with a button held is proved on the PC only, for the converter part (N-5)" % RISK_PTR_UNPLUG)
    elif snap and A("a8") == YES and pt["unmount"] >= 1 and not (last["dm_orphan"] or 0):
        hk["HP8m"] = ("CONFIRMED", "his a8 si, dm_orphan 0, pt_unmount %d (the mouse was unplugged in the log)" % pt["unmount"])
    elif snap and A("a8") == YES and pt["unmount"] >= 1:
        hk["HP8m"] = ("REFUTED", "his a8 si, but dm_orphan %d after the mouse's unplug (pt_unmount %d): the log shows a button or direction left down, consistent with a FAIL ORPHAN, not with his answer" % (last["dm_orphan"] or 0, pt["unmount"]))
    elif snap and A("a8") == YES and pt["unmount"] < 1:
        hk["HP8m"] = ("NOT-REACHED", "the mouse was never unplugged in the log (pt_unmount %d): his a8 si has nothing to confirm; the named risk %s" % (pt["unmount"], RISK_PTR_UNPLUG))
    else:
        hk["HP8m"] = ("NOT-REACHED", "no answer")
    if A("a8") == NA and pt["unmount"] >= 1:
        info.append("INFORMATION: his a8 is na (he did not unplug the mouse) but the log shows a mouse unplug (pt_unmount %d): the step may have been done without being noted; HP8 mouse stays NOT-REACHED (information, never a condition)" % pt["unmount"])
    if a.get("velocita"):
        info.append("INFORMATION: the pointer's speed: %s (the CPI convention, R-USB-PTR-CPI: information, never a condition)" % a["velocita"])
    if last is not None and mopen is not None:
        after = [s for s in S if s["i"] > mopen and s["lead_seen"]]
        if after:
            info.append("INFORMATION: rule L after 'menu opened' (never judged): %d windows, worst lead_min_us %s" % (len(after), min((s["lead"] for s in after if s["lead"] is not None), default="none")))
    # ---- the verdict
    if live:
        rows.extend("FAIL-ROW %s: %s" % (c, w) for c, w, _ in live)
        return verdict("FAIL", live[0][0], live[0][1]), rows, hk, info
    if stat_inv:
        return verdict("INVALID", stat_inv[0], stat_inv[1]), rows, hk, info
    if inval:
        return verdict("INVALID", inval[0], inval[1]), rows, hk, info
    if inv2:
        return verdict("INVALID", inv2[0], inv2[1]), rows, hk, info
    if A("a10") == NO:
        return verdict("INVALID", "NO-GAME", "his a10: the joystick title did not start (the diskette or the order, not the joystick)"), rows, hk, info
    for k, c, txt in (("a2", "ANSWER-DIREZIONI", "il puntatore segue la mano in tutte e quattro le direzioni"), ("a3", "ANSWER-SINISTRO", "il tasto sinistro seleziona un'icona"),
                      ("a4", "ANSWER-DESTRO", "il tasto destro apre la barra dei menu"), ("a5", "ANSWER-FERMA", "il puntatore si ferma quando lascio il mouse"),
                      ("a6", "ANSWER-JOYSTICK", "il joystick muove e spara nel gioco"), ("a7", "ANSWER-JOY-STACCO", "staccando il joystick non resta nessuna direzione"),
                      ("a8", "ANSWER-MOUSE-STACCO", "staccando il mouse con un tasto premuto non resta niente premuto"), ("a9", "ANSWER-DEMO", "demo come sempre")):
        if A(k) == NO:
            return verdict("FAIL", c, "his %s '%s' = no" % (k, txt)), rows, hk, info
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
        return v
    for k in ["a%d" % n for n in range(1, 13)]:
        ans[k] = norm(getattr(ns, k))
    return ans

def check_answers(ans):
    """N-5: only a8 (the mouse unplugged with a button held) may be na (he did not do the step, his "b: accetto senza"); every other answer is si or no"""
    return ["--%s must be si or no%s" % (k, " or na" if k == "a8" else "") for k in ["a%d" % n for n in range(1, 13)] if ans.get(k) not in ((YES, NO, NA) if k == "a8" else (YES, NO))]

TABLE = """THE VERDICT TABLE (decided before the sitting; docs/gate3/run_sheet_s3b.txt):
  boot 1 PASS (his answers 1-12 included; the speed is information) and boot 2 valid ......... PASSES: the release goes on (P6)
  boot 1 FAIL in a rule (named) ...................................................... DOES NOT PASS: the rule named, a corrective release
  HP2 REFUTED (a dev record with vid 0x0738), whether or not a replug restores it ........ DOES NOT PASS (FAIL HP2): the next release decides
  FP14 or FP15 (the named rule did not act: no rd=named, or a note ptt) ................. DOES NOT PASS (FAIL): a defect of the code
  INVALID (no boot line, two banners, wrong banner or sha, late capture, a status line missing or a ratio of 0 on a line that is not the first of its segment (N-5 repeat review), joystick not plugged before power-up (his a1 or the log), mouse or joystick not moved (a11, a12), wrong diskette, no reset after a swap, a10 no) ... NOT a reading: repeated ONCE; the second time he is told
  a no of his (a2-a9) with a healthy log ............................................... FAIL for 2-9 (a10 is INVALID)
  N-5 (2026-11-30, spec section 21; his "a: correggo il lettore (Recommended)" and "b: accetto senza"): (1) IP7b, IP8 and IP10b read the TRUE interval between two lines (the sum of the windows'
  guest seconds x 100 / ratio=), not the lines' guest t=; (2) HP8 is split: the joystick half (his a7) and the mouse half, CONFIRMED only with his a8 si AND pt_unmount >= 1 in boot 1;
  (3) his a8 may be na: the mouse half is NOT-REACHED (never a FAIL, never an INVALID), the named risk R-USB-PTR-UNPLUG-BOARD; a8 si with the mouse never unplugged in the log is NOT-REACHED too;
  (4) repeat review condition 1: a status line missing inside a segment (STATUS-GAP) or a ratio of 0 / none on a line that is not the first of its segment (STATUS-RATIO) is a capture defect: that boot is INVALID, repeated ONCE (the INVALID row above); a FAIL in the log is reported first (blind_review_n5c finding 3)"""

def run(paths, a, out=print):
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
    for k in ["HP1", "HP2", "HP3", "HP4", "HP5", "HP6", "HP7", "HP8j", "HP8m", "HP9", "HP10"]:
        got = [(b, res[b][2][k]) for b in sorted(res) if k in res[b][2] and (k != "HP6" or b == 2)]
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
    out("S3B VERDICT %s" % overall)
    return overall, code, res

def main(argv):
    if argv[:1] == ["--selftest"]:
        sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
        import inject_s3b
        return inject_s3b.main(["--quick"])
    import argparse
    class P(argparse.ArgumentParser):
        def error(self, m):
            sys.stderr.write("usage error: %s\n" % m)
            sys.exit(4)
    ap = P()
    ap.add_argument("--f"); ap.add_argument("--p")
    ap.add_argument("--name-f", default="r0574-s3b-f"); ap.add_argument("--name-p", default="r0574-s3b-p")
    ap.add_argument("--df0", required=True, help="the diskette in DF0 at power-on (the banner's disk=)")
    ap.add_argument("--wb-disk"); ap.add_argument("--game-disk")
    ap.add_argument("--uart-drain", type=float, help="R0562's recorded UART drain figure, cycles a line (HP6, information)")
    ap.add_argument("--kbd-drain", type=float, help="R0573's recorded keyboard-wire drain figure, cycles a line (HP6, information)")
    ap.add_argument("--velocita")
    for n in range(1, 13):
        ap.add_argument("--a%d" % n)
    ns = ap.parse_args(argv)
    if not ns.f and not ns.p:
        ap.error("give --f and/or --p")
    paths = {}
    if ns.f: paths[1] = ns.f
    if ns.p: paths[2] = ns.p
    ans = parse_answers(ns)
    if ns.f:
        if not ns.wb_disk or not ns.game_disk:
            ap.error("--wb-disk and --game-disk are required with --f")
        e = check_answers(ans)
        if e:
            ap.error("; ".join(e))
    a = {"name": {1: ns.name_f, 2: ns.name_p}, "df0": ns.df0, "wb_disk": ns.wb_disk, "game_disk": ns.game_disk, "ans": ans, "uart_drain": ns.uart_drain, "kbd_drain": ns.kbd_drain, "velocita": ns.velocita}
    try:
        overall, code, _ = run(paths, a)
    except Unreadable as e:
        print("UNREADABLE: %s" % e)
        return 2
    print(TABLE)
    return code

if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
