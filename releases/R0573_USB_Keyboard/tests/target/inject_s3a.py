#!/usr/bin/env python3
"""inject_s3a.py - THE OWNER'S RULE 3 (2026-11-25), R0573's own (specs/usb_keyboard.md KB-17.5): every failure mode of KB-17.4 is INJECTED on the PC into a good log and the sitting's
reader (read_s3a.py) must classify it as the declared cause and no other. Plus the reader's false-FAIL guards (T-READER, KB-13.5, KB-17.3).

THE GOOD LOGS ARE SYNTHETIC. Their formats were taken from the image's SOURCES (src/hal/rpi4/usb_boot.c usb0_kb_field and usb0_format_rec, main.c ks_on_status / ks_disk_swap /
ks_swap_boundary / ks_menu_step, am_storage_rpi4.c's load line, core0_probe.c), NOT from a capture: no R0573 image exists on a board. A format wrong here is wrong in the
reader too; the first capture is the test of both. Each injection is ONE edit of a good log: here a text edit, or ONE change of the generator's parameters (the model of what the
board counts: a counter, an event removed), which is how a counter edit stays coherent over every line of the log.

GATE 3b (2026-11-29, spec section 21 N-8): the guest's reset (Ctrl-Amiga-Amiga) REWINDS machine time; the image prints "[R0449 KS] MACHINE TIME REWOUND (reset): ..." and the status
labels t= restart at 5 (S3a's first log: two rewinds in boot 1, his steps c and e). The good logs of boot 1 now carry it as the board does: good(1) has resets=(35, 130) (the nominal
times of the model, a status line's own time; the rewind line follows the status line of that time and the labels after it restart: with_resets, applied AFTER the injection's own edit, so
every edit and every option still speaks in the model's nominal time). resets=() is a log with no reset line at all (F38, no reset after the swap), resets=(35,) one reset.

Usage: python3 -I -B inject_s3a.py [--table] [--quick]      exit 0 iff every injection is classified as declared
"""
import os, random, sys
HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import read_s3a as rd

NAME = {1: "r0573-s3a-f", 2: "r0573-s3a-p"}
DF0 = "spooky_town_fixed.adf"
SHELL = "Wb13_Shell_R0573.adf"
SHELL_SHA = "5" * 8 + "ab" * 28            # a stand-in; the real one is the run sheet's <SHA_DISK>
STOCK_SHA = "921ccb7e662e0c281c3533a0a8e194eaa162abc8a4f35b79abb57249ad6dc4c5"
YESALL = {"a1": "si", "a2": "si", "a3": "si", "a4": "si", "a5": "si", "a6": "si", "a7": "si", "a8": "acceso"}
CFG = "layout=default kickstart=yes music=on stages=off smp=on smp-cores=on flip-core=on flip-cut=on %sdisk-menu=on usb-host=on usb-kbd=on disk=%s"
CNT = ["rep", "short", "edge", "fr", "drop", "hold", "idle_ok", "idle_stall", "idle_fail", "prot_ok", "prot_stall", "prot_fail", "led_sent", "led_ok", "led_stall", "led_fail", "mount",
       "unmount", "skip"]

# ---------------------------------------------------------------- the model of what the board counts
class Model:
    """events: (time s, kind, payload). 'c': counter increments (snapshot counters, produced by core 3); 'set': led_last / present (live); 'live': live-only increments (host,
    dm_opens). state(t) -> cumulative values at time t."""
    def __init__(self):
        self.ev = []
    def add(self, t, kind, **kw):
        self.ev.append((t, kind, kw))
    def state(self, t):
        s = dict.fromkeys(CNT, 0); s.update(led_last=0, present=False, host=0, dm_opens=0, orphan=0, packets_extra=0)
        for et, kind, kw in sorted(self.ev, key=lambda e: e[0]):
            if et > t:
                break
            if kind == "c":
                for k, v in kw.items():
                    s[k] += v
            else:
                for k, v in kw.items():
                    if kind == "set":
                        s[k] = v
                    else:
                        s[k] += v
        return s

def keys(m, t0, n, step=0.9):
    for k in range(n):
        m.add(t0 + k * step, "c", rep=1, edge=1, fr=1)

def timeline(boot, opt):
    """the model of a good boot and the lines (time, text) printed between status lines"""
    m = Model()
    lines = []
    kbd = not opt.get("nokbd")
    if kbd:
        m.add(2.5, "c", mount=1, idle_ok=0 if opt.get("idle_stall") else (0 if opt.get("e17_fail") else 1), idle_stall=1 if opt.get("idle_stall") else 0,
              idle_fail=1 if opt.get("e17_fail") else 0, prot_ok=0 if (opt.get("prot_stall") or opt.get("e18_fail")) else 1, prot_stall=1 if opt.get("prot_stall") else 0,
              prot_fail=1 if opt.get("e18_fail") else 0, skip=1 if opt.get("prot_stall") else 0, led_sent=1, led_ok=0 if opt.get("led_fail_mount") else 1, fr=1)
        if opt.get("prot_stall") or opt.get("e18_fail"):
            m.add(2.5, "c", mount=-1)               # the abandoned keyboard never mounted; no frame either
            m.add(2.5, "c", fr=-1, led_sent=-1, led_ok=-1 if not opt.get("led_fail_mount") else 0)
        else:
            m.add(2.5, "set", present=True)
        lines.append((2.0, "[USBH] dev t=2000 slot=1 id=1 addr=1 speed=fs root=1 route=0x00000 parent=- vid=0x046d pid=0xc52b bcd=0x1201 cls=0/0/0 mps0=8 cfg=1 len=34 #11"))
        lines.append((2.1, "[USBH] if t=2100 slot=1 if=0 cls=3/1/1 ep=0x81 mps=8 bint=10 ival=10 ring=A ce=0 #12"))
        lines.append((2.2, "[USBH] hid t=2200 slot=1 if=0 rdlen=63 rdsum=0x0a1b2c3d #13"))
    else:
        lines.append((2.0, "[USBH] dev t=2000 slot=1 id=1 addr=1 speed=fs root=1 route=0x00000 parent=- vid=0x046d pid=0xc52b bcd=0x1201 cls=3/0/0 mps0=8 cfg=1 len=34 #11"))
        lines.append((2.1, "[USBH] ifx t=2100 slot=1 if=0 cls=3/0/0 neps=1 ep=0x81 attr=0x03 mps=8 bint=10 #12"))
    if opt.get("prot_stall"):
        lines.append((2.4, "[USBH] hid t=2400 slot=1 if=0 rd=skip #14")); lines.append((2.4, "[USBH] note t=2400 what=kbdproto n=0 #15"))
    if opt.get("e17_fail"):
        lines.append((2.3, "[USBH] err t=2300 slot=1 step=E17 cc=4 try=1 act=retry #14")); lines.append((2.35, "[USBH] err t=2350 slot=1 step=E17 cc=4 try=2 act=stall #15"))
    if opt.get("e18_fail"):
        lines.append((2.3, "[USBH] err t=2300 slot=1 step=E18 cc=4 try=1 act=retry #14")); lines.append((2.4, "[USBH] err t=2400 slot=1 step=E18 cc=4 try=2 act=abandon #15"))
        lines.append((2.45, "[USBH] gone t=2450 slot=1 reason=abandon xfer=0 #16"))
    if opt.get("note_kbt"):
        lines.append((2.0, "[USBH] note t=2000 what=kbt n=0x00000000 #10"))
    end = 200 if boot == 1 else 390
    if kbd and not (opt.get("prot_stall") or opt.get("e18_fail")) and not opt.get("nokeys"):
        keys(m, 8.0, 6, 1.7)
        if boot == 2:
            return m, lines, end
    if boot == 2:
        return m, lines, end
    if opt.get("rollover"):
        for k in range(6):
            m.add(40 + k, "c", rep=1)
    if not kbd or opt.get("prot_stall") or opt.get("e18_fail"):
        return m, lines, end
    # boot 1: F12, select, the swap, the reset, typing, caps lock twice, the reset combo, unplug and replug
    m.add(31.0, "c", rep=1, edge=1, fr=1); m.add(31.0, "live", host=1, dm_opens=1)
    m.add(31.2, "c", rep=4, edge=4, fr=4)
    if not opt.get("nomenu"):
        lines.append((31.1, "[R0564] menu opened at field 1560"))
        if not opt.get("noswap"):
            req = opt.get("req_name", SHELL)
            lines += [(33.0, ""), (33.0, "[R0479] disk change requested: %s" % req), (33.0, "[R0529] eject at field 1650"),
                      (33.1, "[R0463] storage: loaded %s bytes=901120 clusters=1760 sectors=1760 stop=783914us sha256=%s" % (opt.get("load_name", req), opt.get("load_sha", SHELL_SHA))),
                      (33.1, "[R0529] the drive stays empty for 100 fields: %s is inserted at field 1750" % req),
                      (33.3, "[R0564] menu closed at field 1655"),
                      (35.4, "[R0529] insert at field 1750: %s (100 fields empty) insert_us=4800" % req),
                      (35.4, "[R0479] inserted: %s - DSKCHANGE stays low until the guest steps the heads (Table 8-5)" % req)]
            if opt.get("swap_refused"):
                lines = [x for x in lines if not x[1].startswith(("[R0463] storage: loaded", "[R0529] the drive stays", "[R0529] insert at", "[R0479] inserted:"))]
                lines.append((33.1, "[R0479] load failed - the drive is left EMPTY rather than holding a zeroed image"))
        else:
            lines.append((33.3, "[R0564] menu closed at field 1655"))
    m.add(37.0, "c", rep=3, edge=3, fr=4)                       # Ctrl, Amiga, Amiga and the RESET frame: no log line of its own (the image prints none)
    for k in range(60):
        m.add(46 + k * 0.9, "c", rep=1, edge=1, fr=1)
    m.add(101.0, "c", rep=2, edge=1, fr=1, led_sent=1, led_ok=0 if opt.get("led_stall") or opt.get("led_fail") else 1, led_stall=1 if opt.get("led_stall") else 0,
          led_fail=1 if opt.get("led_fail") else 0); m.add(101.0, "set", led_last=2)
    if opt.get("led_stall") or opt.get("led_fail"):
        lines.append((101.1, "[USBH] note t=101100 what=led n=%d byte=2 if=0 #90" % (4 if opt.get("led_stall") else 5)))
    m.add(105.0, "c", rep=2, edge=1, fr=1, led_sent=1, led_ok=1); m.add(105.0, "set", led_last=0)
    for k in range(10):
        m.add(110 + k * 1.1, "c", rep=1, edge=1, fr=1)
    m.add(130.0, "c", rep=3, edge=3, fr=4)
    if not opt.get("nounplug"):
        m.add(150.0, "c", unmount=1, fr=2); m.add(150.0, "set", present=False)
        lines.append((150.0, "[USBH] gone t=150000 slot=1 reason=detach xfer=1204 #91"))
    if opt.get("led_noout"):
        m.add(149.9, "c", led_sent=1)
    if not opt.get("nounplug") and not opt.get("noreplug"):
        m.add(155.3, "c", mount=1, idle_ok=1, prot_ok=1, led_sent=1, led_ok=1, fr=1); m.add(155.3, "set", present=True)
        lines += [(155.0, "[USBH] dev t=155000 slot=1 id=1 addr=1 speed=fs root=1 route=0x00000 parent=- vid=0x046d pid=0xc52b bcd=0x1201 cls=0/0/0 mps0=8 cfg=1 len=34 #92"),
                  (155.1, "[USBH] if t=155100 slot=1 if=0 cls=3/1/1 ep=0x81 mps=8 bint=10 ival=10 ring=A ce=0 #93"), (155.2, "[USBH] hid t=155200 slot=1 if=0 rdlen=63 rdsum=0x0a1b2c3d #94")]
    for k in range(6):
        m.add(160 + k * 1.2, "c", rep=1, edge=1, fr=1)
    if opt.get("hold"):
        m.add(120.0, "c", hold=opt["hold"])
    return m, lines, end

LAGS = [0.3, 0.9, 1.7, 0.1, 1.2, 0.6, 1.9, 0.5]

def status_line(boot, t, m, opt, k):
    live = m.state(t)
    lag = opt.get("lag", LAGS[k % len(LAGS)])
    snap = m.state(max(0.0, t - lag))
    c = dict(snap)
    fr_l = live["fr"]
    wr = (5 * fr_l) & rd.M32
    rdv = wr
    kbwr = (5 * snap["fr"]) & rd.M32
    packets = fr_l
    wire = wr
    if opt.get("wire_zero"):
        wire, rdv, packets = 0, 0, 0
        wr = min(wr, 512) if False else wr
    ring_full = opt.get("ring_full_at") is not None and t >= opt["ring_full_at"]
    if ring_full:
        stuck = 5 * m.state(opt["ring_full_at"])["fr"]
        rdv = wire = stuck; packets = stuck // 5
        wr = min(5 * fr_l, stuck + 512)
    if opt.get("wire_zero"):
        wr = min(5 * fr_l, 512)
    present = live["present"]
    if opt.get("preinit_loss"):
        present, packets = False, max(0, fr_l - 1)     # S3a's first log: the attach frame read before kbd_input_init and lost: present never true, packets one short of the frames
    kb = " kb: rep=%d short=%d edge=%d fr=%d drop=%d hold=%d idle=%d/%d/%d prot=%d/%d/%d led=%d/%d/%d/%d/%d mnt=%d/%d skip=%d kbwr=%d wr=%d rd=%d" % (
        c["rep"], c["short"], c["edge"], c["fr"], c["drop"], c["hold"], c["idle_ok"], c["idle_stall"], c["idle_fail"], c["prot_ok"], c["prot_stall"], c["prot_fail"],
        c["led_sent"], c["led_ok"], c["led_stall"], c["led_fail"], c["led_last"], c["mount"], c["unmount"], c["skip"], kbwr, wr, rdv)
    ustate = "run"
    dead = opt.get("dead_at") is not None and t >= opt["dead_at"]
    if dead:
        ustate = "dead"
    usb = " usb: st=%s dev=%d hub=0 ev=%d cmd=%d err=0 lost=0 late=0 polls=%d ttq=0 stk=%d x=%s" % (ustate, 1 if present else 0, 10 + t, 20 + t, 13184 * t, opt.get("stk", 1856),
                                                                                                    "0:%d,1:%d" % (t * 2, 600 + 40 * t))
    lead = opt.get("lead", {}).get(t, -1234)
    thr = opt.get("thr", {}).get(t, 0)
    ratio = opt.get("ratio", {}).get(t, 100)
    return ("[R0449 KS] t=%ds frame=%d pc=$0000065C dmacon=$03D0 bplcon0=$1000 color00=$0000 ratio=%d max_step_cck=155 dsk_overflows=0 dsk_underruns=0 dsk=m1c2s0d0a1l$9900 chng=0 gen=0 "
            "pmu: inst=8937158091 cyc=7478233320 brmis=11755414 brpred=2134033954 l1d=8892476 ipc_x100=119 w=2/0/0/0/0/0 smp=3/3 wk=499375/413924/348129 "
            "fifo_empty_drains=0 max_drain_gap_us=134 flip: on n=5 fstall=0 late=0 early=0 mix=0 hage_ms=1 fstkhw=688%s "
            "aw: fields=250 fill_min=2000 rs_step=1..2 lead_min_us=%d late=0 kbd_present=%s kbd_bad_sync=%d kbd_bad_frame=%d kbd_seq_gaps=%d kbd_host=%d kbd_host_reserved=0 "
            "dm_opens=%d dm_withheld=0 dm_released=0 dm_dropped=0 dm_orphan=%d dm_take_late=0 uart_rx_overruns=0 in_refused=0 kbd_packets=%d wire_rd=%d wt_commits=0 wt_sectors=0 "
            "wt_failures=0 wt_max_stop_us=0 wt_first_stop_us=0 wt_last_stop_us=0 wt_long_stops=0 tx_stalls=0 tx_max_fill=2350 pres_inline=0 pres_peak=1/3 throttled=0x%08x temp_mC=51000"
            ) % (t, t * 50, ratio, usb + (kb if not opt.get("torn", {}).get(t) else " kb: -") if not opt.get("nousb") else "", lead, "true" if present else "false",
                 opt.get("bad_sync", 0), opt.get("bad_frame", 0), opt.get("seq_gaps", 0), live["host"], live["dm_opens"], opt.get("orphan", 0), packets, wire, thr)

REWOUND_LINE = ("[R0449 KS] MACHINE TIME REWOUND (reset): t= and the status window restart from here; the governor re-anchors on its next field")
DEFAULT_RESETS = (35, 130)

def with_resets(L, resets):
    """the board's log of a guest reset: after the status line of nominal time r the image prints the REWOUND line, and t= (and frame=) restart from 5 on the next status line"""
    import re
    out, off = [], 0
    for l in L:
        m = re.match(r"^\[R0449 KS\] t=(\d+)s frame=(\d+) ", l)
        if not m:
            out.append(l)
            continue
        t = int(m.group(1))
        out.append("[R0449 KS] t=%ds frame=%d " % (t - off, (t - off) * 50) + l[m.end():])
        if t in resets:
            out.append(REWOUND_LINE)
            off = t
    return out

def good(boot, **opt):
    m, lines, end = timeline(boot, opt)
    L = ["", "=== Aminds IMAGE: %s [%s] ===" % (NAME[boot], CFG % ("core0-probe=on " if boot == 2 else "", DF0)), "=== Aminds R0374 - Target Configuration ===",
         "[R0463] sd: fw=0x7 clk=1", "[R0463] sd: init ok base=100000000Hz mbox=1 id=400000Hz data=25000000Hz ver=2 ocr=0x1 rca=0x2 us=900", "[R0463] sd: inserted df0 generation=1",
         "[R0463] storage: loaded %s bytes=901120 clusters=1760 sectors=1760 stop=700000us sha256=%s" % (DF0, "cd" * 32), "[R0449 KS] ROM sha256 ...",
         "[USBH] > B8 start", "[USBH] boot start=1 t_us=1234567"]
    allv = [(t, x) for t, x in lines]
    ts = list(range(5, end + 1, 5))
    out, k = [], 0
    pend = sorted(allv, key=lambda e: e[0])
    for n, t in enumerate(ts):
        while k < len(pend) and pend[k][0] <= t:
            out.append(pend[k][1]); k += 1
        out.append(status_line(boot, t, m, opt, n))
        if boot == 2:
            out.append("[C0P] %d W cyc=%d lines=78125" % (t, 7478233320 // 100))
            out.append("[C0P] %d S step=78125/%d/9000 pres=78125/%d/500 draw=2000/%d/900 sink=78125/%d/800 drain=%d/%d/%d bound=250/%d/9000 field=250/%d/800 clean=250/%d/900 pace=250/%d/300"
                       % ((t, 60000000, 3000000, 1200000, 8000000) + opt.get("drain", (78125, 156250, 400)) + (500000, 100000, 600000, 90000)))
    out += [x for _, x in pend[k:]]
    L += out
    if opt.get("edit"):
        L = opt["edit"](L)
    if boot == 1:
        L = with_resets(L, opt.get("resets", DEFAULT_RESETS))
    return L

# ---------------------------------------------------------------- helpers
def sub(L, old, new, count=0):
    out = [l.replace(old, new) if not count else l.replace(old, new, count) for l in L]
    assert out != L, old
    return out
def drop(L, pre):
    out = [l for l in L if not l.startswith(pre)]
    assert out != L, pre
    return out
def only_line(L, t):
    return next(i for i, l in enumerate(L) if l.startswith("[R0449 KS] t=%ds " % t))

def classify(boot, L, ans=None, **kw):
    import tempfile
    d = tempfile.mkdtemp(prefix="s3a_inj.")
    p = os.path.join(d, "cap.log")
    open(p, "w").write("\n".join(L) + "\n")
    a = {"name": NAME, "df0": DF0, "shell_disk": SHELL, "shell_sha": SHELL_SHA, "ans": dict(YESALL if ans is None else ans), "uart_drain": kw.get("uart"), "forma": None,
         "image_sha": kw.get("image_sha", {})}
    try:
        v, rows, hk, info = rd.read_boot(p, boot, a)
    finally:
        for f in os.listdir(d):
            os.unlink(os.path.join(d, f))
        os.rmdir(d)
    causes = {r.split()[1].rstrip(":") for r in rows if r.startswith("FAIL-ROW ")}
    return {"st": v["st"], "cause": v["cause"], "why": v["why"], "causes": causes, "rows": rows, "hk": {k: x[0] for k, x in hk.items()}, "info": info}

# ---------------------------------------------------------------- the cases
# each: (id, label, boot, build -> (log lines, answers), expected dict: st, cause (primary, optional), causes (exact FAIL-ROW set, optional), hk {HKn: status}, info [substr], rows [substr])
def A(**kw):
    a = dict(YESALL); a.update(kw); return a

def cases():
    C = []
    def case(fid, label, boot, build, **exp):
        C.append((fid, label, boot, build, exp))
    P = dict(st="PASS")
    # ---- the good logs, and the false-FAIL guards (T-READER)
    case("G", "a good log of boot 1 (his answers all si)", 1, lambda: (good(1), A()), st="PASS", hk={"HK1": "CONFIRMED", "HK2": "CONFIRMED", "HK3": "CONFIRMED", "HK4": "CONFIRMED", "HK5": "CONFIRMED", "HK7": "CONFIRMED", "HK8": "CONFIRMED", "HK9": "CONFIRMED", "HK10": "NOT-REACHED"})
    case("G", "a good log of boot 2 (the probe)", 2, lambda: (good(2), None), st="PASS", rows=["PROBE drain slot"])
    case("T-READER", "the snapshot lags the live words by up to one publication period on every line (lags 0.1-1.9 s)", 1, lambda: (good(1), A()), st="PASS")
    def skew():
        return good(1, lag=1.9), A()
    case("T-READER", "the snapshot lags by 1.9 s on every line", 1, skew, st="PASS")
    def two_lines_same_snapshot():
        L = good(1)
        # t=20 and t=25: no frame between the snapshots; a key at 24.5 advances wr(25) only (the case 'snapshot unchanged on two lines, wr advanced between them')
        m, lines, end = timeline(1, {})
        m.add(24.5, "c", rep=1, edge=1, fr=1)
        # rebuild lines with this extra frame and lags that make the snapshot of t=35 predate it
        opt = {"lag": 1.9}
        out = ["", L[1], L[2], L[3], L[4], L[5], L[6], L[7], L[8], L[9]]
        pend = sorted(lines, key=lambda e: e[0]); k = 0
        for n, t in enumerate(range(5, end + 1, 5)):
            while k < len(pend) and pend[k][0] <= t:
                out.append(pend[k][1]); k += 1
            out.append(status_line(1, t, m, opt, n))
        out += [x for _, x in pend[k:]]
        out = with_resets(out, DEFAULT_RESETS)
        s30 = [l for l in out if l.startswith("[R0449 KS] t=20s ")][0]; s35 = [l for l in out if l.startswith("[R0449 KS] t=25s ")][0]
        k30, k35 = rd.KB.search(s30), rd.KB.search(s35)
        assert k30 and k35 and k30.group(4) == k35.group(4) and k30.group(23) != k35.group(23), (k30.group(4), k35.group(4), k30.group(23), k35.group(23))
        return out, A()
    case("T-READER", "snapshot unchanged on two lines (t=20, t=25), wr advanced between them: the deleted equality would FAIL it", 1, two_lines_same_snapshot, st="PASS")
    def stuck_snapshot():
        def ed(L):
            # kb_fr and kb_wr frozen over three lines (t=60,65,70) at t=60's values while the live wr advances
            i60 = only_line(L, 60); k60 = rd.KB.search(L[i60])
            for t in (65, 70, 75):
                i = only_line(L, t); k = rd.KB.search(L[i])
                f = list(k.groups())
                for n in (3, 20): f[n] = k60.group(n + 1)   # fr, kbwr
                L[i] = L[i][:k.start()] + " kb: rep=%s short=%s edge=%s fr=%s drop=%s hold=%s idle=%s/%s/%s prot=%s/%s/%s led=%s/%s/%s/%s/%s mnt=%s/%s skip=%s kbwr=%s wr=%s rd=%s" % tuple(f) + L[i][k.end():]
            return L
        return good(1, edit=ed), A()
    case("T-READER", "a stuck snapshot: kb_fr and kb_wr frozen over four lines while wr advances: FAIL by I1c", 1, stuck_snapshot, st="FAIL", causes={"I1c"})
    case("T-READER", "I6 cross: the line between a detach and the next publication (present false, snapshot still mnt-unmnt = 1): reads PASS (the clause as worded would FAIL a healthy log)", 1,
         lambda: (good(1, lag=1.9), A()), st="PASS")
    case("T-READER", "snapshot torn on the line (kb: -): the line is skipped, the others read", 1, lambda: (good(1, torn={60: 1}), A()), st="PASS", rows=["without (torn or none) 1"])
    case("T-READER", "LED answers: the LED follows and agrees (a4 si, a5 si)", 1, lambda: (good(1), A()), st="PASS", hk={"HK2": "CONFIRMED"})
    case("T-READER", "LED answers: the LED follows and does NOT agree with the text (a4 si, a5 no)", 1, lambda: (good(1), A(a5="no")), st="FAIL", cause="ANSWER-SPIA-TESTO")
    case("T-READER", "LED answers: the LED does not follow, request acknowledged (a4 no, a5 na): PASS, 'acknowledged, dark' (F14's report)", 1, lambda: (good(1), A(a4="no", a5="na")), st="PASS", info=["acknowledged, dark"], hk={"HK2": "NOT-REACHED"})
    case("T-READER", "LED answers: the LED does not follow (a4 no) and the text agrees: no comparison needed even if a5 reads 'no'", 1, lambda: (good(1), A(a4="no", a5="no")), st="PASS")
    # ---- each identity violated by one edit
    def e1():
        return good(1, edit=lambda L: [_st(l, lambda x: x.replace(" kbwr=", " kbwr=1", 1), 100, 101) for l in L]), A()
    case("I1", "I1: kb_wr is not 5 * kb_fr (one digit prefixed to kbwr on one line)", 1, e1, st="FAIL", causes={"I1", "I1b"})
    def e1b():
        def ed(L):
            i = only_line(L, 100); k = rd.KB.search(L[i]); f = list(k.groups()); f[21] = str(int(f[20]) - 5)   # wr < kbwr
            L[i] = L[i][:k.start()] + " kb: rep=%s short=%s edge=%s fr=%s drop=%s hold=%s idle=%s/%s/%s prot=%s/%s/%s led=%s/%s/%s/%s/%s mnt=%s/%s skip=%s kbwr=%s wr=%s rd=%s" % tuple(f) + L[i][k.end():]
            return L
        return good(1, edit=ed), A()
    case("I1b", "I1b: the live wr lags the snapshot's kb_wr by one frame", 1, e1b, st="FAIL", causes={"I1b", "I2"})
    def e2a():
        return good(1, edit=lambda L: [_st(l, lambda x: x.replace(" rd=", " rd=9", 1), 100, 101) for l in L]), A()
    case("I2", "I2: rd ahead of wr / wr - rd beyond 512 (a digit prefixed to rd on one line)", 1, e2a, st="FAIL", causes={"I2", "I3"})
    def e2b():
        def ed(L):
            i = only_line(L, 100); k = rd.KB.search(L[i]); f = list(k.groups()); f[21] = str(int(f[22]) + 515)
            L[i] = L[i][:k.start()] + " kb: rep=%s short=%s edge=%s fr=%s drop=%s hold=%s idle=%s/%s/%s prot=%s/%s/%s led=%s/%s/%s/%s/%s mnt=%s/%s skip=%s kbwr=%s wr=%s rd=%s" % tuple(f) + L[i][k.end():]
            return L
        return good(1, edit=ed), A()
    case("I2", "I2: wr - rd = 515 (more than the ring holds)", 1, e2b, st="FAIL", causes={"I2"})
    case("I3", "I3: wire_rd - 5 * kbd_packets = 5 (a packet short of the bytes consumed)", 1,
         lambda: (good(1, edit=lambda L: [l.replace(" kbd_packets=", " kbd_packets=", 1) for l in L] and [_pk(l, 100, -1) for l in L]), A()), st="FAIL", causes={"I3"})
    case("I3", "I3: wire_rd != rd (wire_rd advanced by one frame after rd was captured)", 1,
         lambda: (good(1, edit=lambda L: [_wr(l, 100, 5) for l in L]), A()), st="FAIL", causes={"I3"})
    case("T-READER", "(M1) the drain inside the line: wire_rd and kbd_packets read after a drain, rd before it: wire_rd - rd and wire_rd - 5 * kbd_packets differ by one frame", 1,
         lambda: (good(1, edit=lambda L: [_wr(l, 100, 5) for l in L]), A()), st="FAIL", causes={"I3"})
    case("I4", "I4: kb_drop 1 with one keyboard (DROP names it, I4 states it)", 1, lambda: (good(1, edit=lambda L: [_st(l, lambda x: x.replace(" drop=0 ", " drop=1 "), 100) for l in L]), A()), st="FAIL", causes={"DROP", "I4"})
    case("I4", "I4: kbd_seq_gaps 1", 1, lambda: (good(1, seq_gaps=1), A()), st="FAIL", causes={"I4"})
    case("I5", "I5: kbd_bad_frame 1 (F8: a torn frame, drop 0)", 1, lambda: (good(1, bad_frame=1), A()), st="FAIL", causes={"I5"})
    case("I5", "I5: kbd_bad_sync 2", 1, lambda: (good(1, bad_sync=2), A()), st="FAIL", causes={"I5"})
    def e6a():
        def ed(L):
            return [_st(l, lambda x: x.replace(" mnt=1/1 ", " mnt=3/1 ").replace(" mnt=2/1 ", " mnt=3/1 ")) for l in L]
        return good(1, edit=ed), A()
    case("I6", "I6: kb_mount - kb_unmount = 2 (a snapshot edit)", 1, e6a, st="FAIL", causes={"I6"})
    def e6b():
        def ed(L):
            return [_st(l, lambda x: x.replace(" mnt=1/0 ", " mnt=1/1 "), 60, 145) for l in L]
        return good(1, edit=ed), A()
    case("I6", "I6 cross: kb_mount - kb_unmount = 0 while kbd_present is true, stable over many lines", 1, e6b, st="FAIL", causes={"I6"})
    def e6c():
        return good(1, edit=lambda L: [_st(l, lambda x: x.replace(" kbd_present=true ", " kbd_present=false "), 60, 90) for l in L]), A()
    case("I6", "I6 cross: kbd_present false while kb_mount - kb_unmount = 1, stable over six lines", 1, e6c, st="FAIL", causes={"I6"})
    return C + cases2()

def _st(l, fn, t0=0, t1=10**9):
    """apply fn to a status line whose t is in [t0, t1)"""
    if l.startswith("[R0449 KS] t="):
        t = int(l.split("t=")[1].split("s")[0])
        if t0 <= t < t1:
            return fn(l)
    return l

def _edit_status(l, t, fn):
    if l.startswith("[R0449 KS] t=%ds " % t):
        return fn(l)
    return l
def _pk(l, t, d):
    import re
    return _edit_status(l, t, lambda x: re.sub(r" kbd_packets=(\d+)", lambda m: " kbd_packets=%d" % (int(m.group(1)) + d), x))
def _wr(l, t, d):
    import re
    return _edit_status(l, t, lambda x: re.sub(r" wire_rd=(\d+)", lambda m: " wire_rd=%d" % (int(m.group(1)) + d), x))

def cases2():
    C = []
    def case(fid, label, boot, build, **exp):
        C.append((fid, label, boot, build, exp))
    # ---- 17.3: INVALID, the capture
    def cut95(L):
        return L[:L.index(next(l for l in L if l.startswith("[R0449 KS] t=100s ")))]
    def trunc():
        return good(1, edit=cut95), A()
    case("F27", "power or cable lost: the log ends at the model's t=95 s (before two minutes, no FATAL; one reset in it: 35 + 60 s)", 1, trunc, st="INVALID", cause="BOOT-NOT-COMPLETED")
    # ---- Gate 3b (N-8): the reader follows the guest's resets (the REWOUND line and the restart of t=)
    case("R-REWIND", "one reset in a good log (REWOUND after the status line t=35): boot length 35 + 165 s, PASS", 1, lambda: (good(1, resets=(35,)), A()), st="PASS", rows=["1 reset(s) followed"])
    case("R-REWIND", "two resets (the sitting's steps c and e): PASS, boot length the sum of the segments", 1, lambda: (good(1), A()), st="PASS", rows=["2 reset(s) followed", "boot length 200 s"])
    case("R-REWIND", "three resets: PASS", 1, lambda: (good(1, resets=(35, 130, 170)), A()), st="PASS", rows=["3 reset(s) followed", "boot length 200 s"])
    case("R-REWIND", "a log truly shorter than two minutes with a rewind (35 + 60 s): INVALID BOOT-NOT-COMPLETED, the sum of the segments is read, not the last t=", 1,
         lambda: (good(1, resets=(35,), edit=cut95), A()), st="INVALID", cause="BOOT-NOT-COMPLETED")
    case("R-REWIND", "a log of 115 s with a reset at 100 (the last t= is 15): INVALID", 1,
         lambda: (good(1, resets=(35, 100), edit=lambda L: L[:L.index(next(l for l in L if l.startswith("[R0449 KS] t=120s ")))]), A()), st="INVALID", cause="BOOT-NOT-COMPLETED")
    case("R-REWIND", "the last segment is short (t=45 at the end after two resets, as S3a's first log): the boot is COMPLETE, PASS", 1,
         lambda: (good(1, resets=(110, 155), edit=lambda L: L[:L.index(next(l for l in L if l.startswith("[R0449 KS] t=200s ")))]), A()), st="PASS", rows=["2 reset(s) followed", "boot length 195 s"])
    case("R-REWIND", "boot 2 (the probe image) with a reset in it: read as any boot, the length the sum of the segments", 2,
         lambda: (with_resets(good(2), (60,)), None), st="PASS")
    case("R-PREINIT", "the pre-init-loss signature of S3a's first log (kbd_present false on every line, wire_rd - 5 * kbd_packets = 5), the two resets of the sitting: COMPLETE boot, FAIL NOT-PRESENT, I3, I6",
         1, lambda: (good(1, preinit_loss=1), A()), st="FAIL", causes={"NOT-PRESENT", "I3", "I6"})
    case("R-PREINIT", "the same signature in boot 2 (the probe image, no reset): FAIL NOT-PRESENT, I3, I6", 2, lambda: (good(2, preinit_loss=1), None), st="FAIL", causes={"NOT-PRESENT", "I3", "I6"})
    case("R-PREINIT", "the signature with the rows read across a rewind: I3 and I6 are reported after the second reset too (label restarted)", 1,
         lambda: (good(1, preinit_loss=1), A()), st="FAIL", causes={"NOT-PRESENT", "I3", "I6"}, rows=["FAIL-ROW I3: t=25 (after reset 2)"])
    # F38 from the log (the rewind lines let the reader see it): 17.3's INVALID 'no reset follows the swap'
    case("F38", "no reset after the swap: the log has the swap and no REWOUND line at all (keyboard healthy, his a2 si): INVALID NO-RESET-AFTER-SWAP", 1, lambda: (good(1, resets=()), A()), st="INVALID", cause="NO-RESET-AFTER-SWAP")
    case("F38", "the reset before the selection (Ctrl-Amiga-Amiga first): the only REWOUND line precedes the swap request: INVALID NO-RESET-AFTER-SWAP", 1, lambda: (good(1, resets=(30,)), A()), st="INVALID", cause="NO-RESET-AFTER-SWAP")
    case("F38", "a reset before the selection and one after the swap: the order holds, PASS", 1, lambda: (good(1, resets=(30, 130)), A()), st="PASS")
    case("F27", "capture late: the banner is missing", 1, lambda: (good(1)[3:], A()), st="INVALID", cause="CAPTURE-LATE")
    case("F27", "capture late: an initial SD line is missing", 1, lambda: (drop(good(1), "[R0463] sd: init ok"), A()), st="INVALID", cause="CAPTURE-LATE")
    case("F27", "capture late: junk before the banner", 1, lambda: (["garbage"] + good(1), A()), st="INVALID", cause="CAPTURE-LATE")
    case("F27", "the board rebooted: two '=== Aminds IMAGE' lines", 1, lambda: (good(1) + [good(1)[1]], A()), st="INVALID", cause="REBOOTED")
    case("F27", "no '[USBH] boot start=' line", 1, lambda: (drop(good(1), "[USBH] boot start="), A()), st="INVALID", cause="NO-USB-BOOT")
    case("F27", "wrong image: the banner names another image", 1, lambda: (sub(good(1), "IMAGE: r0573-s3a-f", "IMAGE: r0572-f"), A()), st="INVALID", cause="WRONG-IMAGE")
    case("F27", "wrong image: the banner lacks ' usb-host=on usb-kbd=on' (R0568's image)", 1, lambda: (sub(good(1), " usb-kbd=on", ""), A()), st="INVALID", cause="WRONG-IMAGE")
    case("F27", "wrong image: the P image booted for boot 1 (core0-probe=on in the banner)", 1, lambda: (sub(good(1), "disk-menu=on", "core0-probe=on disk-menu=on"), A()), st="INVALID", cause="WRONG-IMAGE")
    case("F27", "wrong image: the F image booted for boot 2 (no core0-probe=on)", 2, lambda: (sub(good(2), "core0-probe=on ", ""), None), st="INVALID", cause="WRONG-IMAGE")
    case("F27", "a wrong sha in the banner (a banner that carries one)", 1, lambda: (sub(good(1), " disk=", " sha256=deadbeef disk=", 1), A()), st="INVALID", cause="WRONG-IMAGE", image_sha={1: "0123abcd"})
    case("F27", "wrong folder: DF0's diskette is not the sheet's (banner disk=)", 1, lambda: (sub(good(1), "disk=" + DF0, "disk=Other.adf"), A()), st="INVALID", cause="WRONG-DISKETTE")
    case("F27", "boot 2 unreadable log is exit 2 (checked below, not a verdict)", 2, lambda: (good(2), None), st="PASS")
    # ---- FAIL: the log's own
    case("F10", "DEAD: usb st=dead from t=120 and a dead record (core 3 died mid-typing)", 1,
         lambda: (good(1, dead_at=120, edit=lambda L: L + ["[USBH] dead t=119800 why=guard rs=done hch=0 #99"]), A()), st="FAIL", cause="DEAD")
    case("17.3", "FATAL in the log", 1, lambda: (good(1, edit=lambda L: L[:30] + ["[FATAL] something"] + L[30:]), A()), st="FAIL", cause="FATAL")
    case("17.3", "WARNING flip-mbox", 1, lambda: (good(1, edit=lambda L: L[:30] + ["WARNING flip-mbox: core 0 call after the handover"] + L[30:]), A()), st="FAIL", cause="FLIP-MBOX")
    case("17.3", "a short log with FATAL is a FAIL, not INVALID", 1, lambda: (good(1)[:20] + ["FATAL: x"], A()), st="FAIL", cause="FATAL")
    case("17.3", "the USB host disabled by core 0 (the existing stall trigger: '[USBH] boot disable')", 1, lambda: (good(1, edit=lambda L: L + ["[USBH] boot disable why=stalled #98"]), A()), st="FAIL", cause="DEAD")
    case("F1", "no boot keyboard enumerated (class 3/0/0 only): mnt 0/0, rep 0, idle/prot 0, kbd_present false", 1, lambda: (good(1, nokbd=1, noswap=1, nomenu=1), A()),
         st="FAIL", causes={"NO-REPORT", "PROT", "NOT-PRESENT", "MENU-NOT-OPENED"}, hk={"HK1": "NOT-REACHED"})
    case("F28", "kbt not written: note kbt, kb counters 0, no keyboard (distinct from F1 by the note)", 1, lambda: (good(1, nokbd=1, noswap=1, nomenu=1, note_kbt=1), A()),
         st="FAIL", causes={"NO-REPORT", "PROT", "NOT-PRESENT", "MENU-NOT-OPENED"}, info=["note kbt"])
    case("F2", "SET_IDLE STALL: idle=0/1/0, prot ok, rep > 0: still driven, PASS with the information", 1, lambda: (good(1, idle_stall=1), A()), st="PASS", info=["SET_IDLE STALL"], hk={"HK1": "CONFIRMED"})
    case("F3", "SET_PROTOCOL STALL: prot=0/1/0, skip=1, note kbdproto, rep 0, kbd_present false", 1, lambda: (good(1, prot_stall=1, noswap=1, nomenu=1), A()),
         st="FAIL", causes={"NO-REPORT", "PROT", "NOT-PRESENT", "MENU-NOT-OPENED"}, hk={"HK1": "REFUTED"}, rows=["prot=0/1/0 skip=1"])
    case("F4", "E17 error through the TT: idle fail 1, the keyboard is kept (prot ok, rep > 0): PASS with the err records", 1, lambda: (good(1, e17_fail=1), A()), st="PASS", info=["step=E17"], hk={"HK1": "CONFIRMED"})
    case("F4", "E18 error: abandon, prot fail 1, gone reason abandon, no keyboard", 1, lambda: (good(1, e18_fail=1, noswap=1, nomenu=1), A()),
         st="FAIL", causes={"NO-REPORT", "PROT", "NOT-PRESENT", "MENU-NOT-OPENED"}, hk={"HK1": "REFUTED"}, rows=["prot=0/0/1 skip=0"], info=["step=E18"])
    case("F5", "report of the wrong length: kb_short > 0 (prot ok, rep > 0)", 1, lambda: (good(1, edit=lambda L: [_st(l, lambda x: x.replace(" short=0 ", " short=3 "), 100) for l in L]), A()),
         st="FAIL", causes={"SHORT"}, hk={"HK3": "REFUTED"})
    case("F6", "ErrorRollOver in all six slots: reports without frames: not a failure, PASS", 1, lambda: (good(1, rollover=1), A()), st="PASS")
    def ringfull():
        return good(1, ring_full_at=125, hold=7), A(a3="no")
    case("F7", "ring full: core 0 stops draining at t=125, hold > 0, wr - rd = 512, wire_rd stuck; the text stops (his a3 no): FAIL by his answer, information HOLD", 1, ringfull, st="FAIL", cause="ANSWER-MAIUSCOLO", info=["kb_hold"])
    case("F8", "torn or corrupt frame: kbd_bad_frame > 0 with drop 0", 1, lambda: (good(1, bad_frame=2), A()), st="FAIL", causes={"I5"})
    case("F9", "the drain never ran: wire_rd 0 from the start, fr grows, hold grows, the menu never opens", 1, lambda: (good(1, wire_zero=1, hold=12, noswap=1, nomenu=1), A(a2="no", a3="no")),
         st="FAIL", causes={"MENU-NOT-OPENED"}, info=["wire_rd 0", "kb_hold 12"])
    case("F11", "unplug with a key held: a key stays down after the unplug (his a6 no): FAIL by his answer, HK9 REFUTED", 1, lambda: (good(1), A(a6="no")), st="FAIL", cause="ANSWER-BLOCCATO", hk={"HK9": "REFUTED", "HK4": "REFUTED"})
    case("F11", "unplug with a key held: dm_orphan 1 (the menu's orphan release)", 1, lambda: (good(1, orphan=1), A()), st="FAIL", causes={"ORPHAN"}, hk={"HK9": "REFUTED"})
    case("F11", "the unplug never happened (kb_unmount 0): HK9 NOT-REACHED, PASS", 1, lambda: (good(1, nounplug=1), A()), st="PASS", hk={"HK9": "NOT-REACHED"})
    case("F11", "unplug and no replug: kbd_present false on the last line, mnt 1/1", 1, lambda: (good(1, noreplug=1), A()), st="FAIL", causes={"NOT-PRESENT"}, hk={"HK9": "CONFIRMED"})
    case("F12", "unplug during SET_REPORT: a LED request without outcome (led sent > ok+stall+fail), PASS", 1, lambda: (good(1, led_noout=1), A()), st="PASS", info=["without an outcome"])
    case("F13", "SET_REPORT STALL: led=...stall 1, no retry, note led: PASS, HK2 REFUTED", 1, lambda: (good(1, led_stall=1), A(a4="no", a5="na")), st="PASS", hk={"HK2": "REFUTED"})
    case("F40", "SET_REPORT fails behind the TT: led fail 1 (a timeout): PASS, HK2 REFUTED", 1, lambda: (good(1, led_fail=1), A(a4="no", a5="na")), st="PASS", hk={"HK2": "REFUTED"})
    case("F19", "F12 does not open the menu: no 'menu opened', no swap (kbd_host and dm_opens 0)", 1, lambda: (good(1, nomenu=1, noswap=1), A()), st="FAIL", causes={"MENU-NOT-OPENED"})
    case("F32", "stack: stk 4,200 > 4,096 (HK5)", 1, lambda: (good(1, stk=4200), A()), st="FAIL", causes={"STACK"}, hk={"HK5": "REFUTED"})
    lead = {t: -1234 for t in range(5, 31, 5)}
    case("F34", "rule L: a window before 'menu opened' with lead_min_us -5001", 1, lambda: (good(1, lead={20: -5001}), A()), st="FAIL", causes={"RULE-L"}, hk={"HK7": "REFUTED"})
    case("F34", "rule L: lead_min_us exactly -5000 passes", 1, lambda: (good(1, lead={20: -5000}), A()), st="PASS", hk={"HK7": "CONFIRMED"})
    case("F34", "rule L: a window throttled", 1, lambda: (good(1, thr={25: 0x50005}), A()), st="FAIL", causes={"RULE-L"})
    case("F34", "rule L: a window with ratio 99", 1, lambda: (good(1, ratio={25: 99}), A()), st="FAIL", causes={"RULE-L"})
    case("F34", "rule L after 'menu opened' is information, never a FAIL (lead -9000 at t=80)", 1, lambda: (good(1, lead={80: -9000}), A()), st="PASS", info=["rule L after 'menu opened'"])
    case("F34", "boot 2: rule L is never read (a lead of -9000 at t=20 on the probe image)", 2, lambda: (good(2, lead={20: -9000}), None), st="PASS")
    # ---- the diskette and the order
    case("F36", "the wrong diskette selected: the request line names another title", 1, lambda: (good(1, req_name="Other.adf", load_name="Other.adf"), A()), st="INVALID", cause="WRONG-DISKETTE")
    case("F36", "the request names the sheet's diskette but the load line names another", 1, lambda: (good(1, load_name="Other.adf"), A()), st="INVALID", cause="WRONG-DISKETTE")
    case("F37", "the card's copy is not the prepared one: the load line's sha256 is the stock Workbench 1.3's (the line prints the hash: separable)", 1, lambda: (good(1, load_sha=STOCK_SHA), A(a2="no")), st="INVALID", cause="WRONG-DISKETTE-HASH")
    case("F37", "the card's copy is not the prepared one and the log names the same diskette with the stock hash, his a2 si: still INVALID by the hash", 1, lambda: (good(1, load_sha=STOCK_SHA), A()), st="INVALID", cause="WRONG-DISKETTE-HASH")
    case("F38", "the order is wrong: the typing diskette was never selected (menu opened, no swap)", 1, lambda: (good(1, noswap=1), A(a2="no")), st="INVALID", cause="NO-SWAP")
    case("F38", "the reset happened (the log shows it) but the Shell did not come: the log reads like a good one and his a2 no makes it INVALID", 1, lambda: (good(1), A(a2="no", a3="na" if False else "si")), st="INVALID", cause="NO-SHELL")
    case("F38", "the swap was refused (load failed): INVALID, not a keyboard reading", 1, lambda: (good(1, swap_refused=1), A()), st="INVALID", cause="SWAP-REFUSED")
    case("F38", "no 'inserted' line after the load", 1, lambda: (drop(good(1), "[R0479] inserted:"), A()), st="INVALID", cause="SWAP-NOT-INSERTED")
    case("F36", "a diskette error and a keyboard FAIL together: the FAIL stands (an identity violated with the wrong diskette selected)", 1, lambda: (good(1, req_name="Other.adf", load_name="Other.adf", bad_frame=1), A()), st="FAIL", causes={"I5"})
    # ---- his answers
    case("ANS", "his a1 'tastiera usata' = no", 1, lambda: (good(1), A(a1="no")), st="FAIL", cause="ANSWER-USATA", hk={"HK8": "REFUTED"})
    case("ANS", "his a2 'la Shell e' comparsa' = no with the keyboard healthy", 1, lambda: (good(1), A(a2="no")), st="INVALID", cause="NO-SHELL")
    case("ANS", "his a3 'maiuscolo' = no", 1, lambda: (good(1), A(a3="no")), st="FAIL", cause="ANSWER-MAIUSCOLO")
    case("ANS", "his a6 'nessun tasto bloccato' = no with the identities holding: HK4 REFUTED", 1, lambda: (good(1), A(a6="no")), st="FAIL", cause="ANSWER-BLOCCATO", hk={"HK4": "REFUTED"})
    case("ANS", "his a7 'demo come sempre' = no (the sheet's table; not in KB-17.3)", 1, lambda: (good(1), A(a7="no")), st="FAIL", cause="ANSWER-DEMO")
    case("ANS", "his a8 'LED dopo il reset' and the form factor are information only", 1, lambda: (good(1), A(a8="spento")), st="PASS", info=["LED after the reset: spento"])
    # ---- boot 2
    case("B2", "boot 2: an identity violated on the probe image (I5)", 2, lambda: (good(2, bad_frame=1), None), st="FAIL", causes={"I5"})
    case("B2", "boot 2: the keyboard absent at the end (kbd_present false)", 2, lambda: (good(2, nokbd=1), None), st="FAIL", causes={"PROT", "NOT-PRESENT", "NOT-MOUNTED"})
    case("B2", "boot 2: no key pressed (kb_rep 0): information, not a FAIL", 2, lambda: (good(2, nokeys=1), None), st="PASS", info=["boot 2 saw no report"])
    case("B2", "boot 2: stk 5000", 2, lambda: (good(2, stk=5000), None), st="FAIL", causes={"STACK"})
    case("B2", "boot 2: the probe's drain slot figure is recorded (2.0 cycles a line) and HK6 CONFIRMED against a UART figure of 3.0", 2, lambda: (good(2), None), st="PASS", hk={"HK6": "CONFIRMED"}, uart=3.0, rows=["2.0 cycles a line"])
    case("B2", "boot 2: the drain slot above the UART figure: HK6 REFUTED (information, never a FAIL)", 2, lambda: (good(2), None), st="PASS", hk={"HK6": "REFUTED"}, uart=1.5)
    case("B2", "boot 2: no [C0P] lines: HK6 NOT-REACHED", 2, lambda: ([l for l in good(2) if not l.startswith("[C0P]")], None), st="PASS", hk={"HK6": "NOT-REACHED"})
    return C

NOT_SEPARABLE = [
    ("F14", "SET_REPORT acknowledged and the LED stays dark: the log carries the same counters as a lit LED; his 'il LED segue' decides (reported 'acknowledged, dark', R-USB-KBD-LEDDEV)"),
    ("F33", "the receiver asleep or its radio dropping a key: a loss upstream of the controller; the identities hold; his answer (HK8)"),
    ("F35", "core 3 hung without DEAD: the log shows it only when the existing stall trigger fires ('polls' equal at three lines: then '> D disable', which this reader calls DEAD); keys held stay down (R-USB-KBD-STALL)"),
    ("F39", "the keyboard's form factor (ISO/ANSI): a table fact; his observation of two keys is information, never a FAIL (D5)"),
]
# F37 is NOT in this list: this image's load line prints the diskette's sha256 (am_storage_rpi4.c:1020-1039, on a swap too: main.c:3392 -> am_disk_io_load), so F37 is separable and injected.
NOT_LOG_BORNE = [
    ("F15", "two keyboards: spurious edges of the shared am_hid_report_t, pre-existing (T-KBD shows and registers it); the sitting has one keyboard"),
    ("F16", "first report after a mount holds a key / F12 held at mount (T-KBD)"),
    ("F17", "Caps Lock press/release sequences, the LED re-sent at mount, coalescing (T-KBD; the board reading is his a3-a5)"),
    ("F18", "the reset combo: one RESET frame, re-armed by a release (T-KBD). (Gate 3b, 2026-11-29: the image DOES print an event for the guest's reset, the REWOUND line; the order 'a reset after the swap' is read from it, F38)"),
    ("F20", "report buffer re-armed before the copy: the mutant of KB-14.2 killed; the log of it reads like a good one"),
    ("F21", "stale cache on the report (no civac): R0568's non-coherent fake, mutant killed"),
    ("F22", "the OUT data wrong (IDT, TRT, DIR, byte inverted): T-ENC-K's literals and the fake; the log shows led ok or stall as any LED request"),
    ("F23", "core 0's per-call bound of 16 bytes: T-DRAIN / T-CELLS"),
    ("F24", "the option OFF: every default image identical (T-ID)"),
    ("F25", "reserved: the hash image (P6)"),
    ("F26", "the wire and the UART in one image: impossible by construction, the ELF check KB-12.5"),
    ("F29", "the held pipe resumes: T-KBD (a log of hold then resume reads the same as F7 until his answer)"),
    ("F30", "a drop's resync: T-KBD; with one keyboard kb_drop is 0 by construction"),
    ("F31", "K-range violations: the K1-K4 mutants, each failing its rule alone (check_usb_worker.sh)"),
]

def fuzz(n, seed=573):
    """T-READER's false-FAIL guard: n random good logs (random lags, random typing times, random unplug times) must all read PASS"""
    rnd = random.Random(seed)
    bad = []
    for k in range(n):
        class O(dict): pass
        opt = {"lag": rnd.choice([0.0, 0.05, 0.4, 0.99, 1.0, 1.01, 1.5, 1.99]) if rnd.random() < 0.5 else None}
        if opt["lag"] is None:
            del opt["lag"]
        L = good(1, **opt)
        # shift the unplug/replug and the typing by a random amount inside the run: rebuild the model with jitter
        m, lines, end = timeline(1, {})
        j = rnd.uniform(-9, 9)
        m.ev = [(t + (j if 140 <= t <= 170 else rnd.uniform(-0.4, 0.4) if t > 40 else 0), kd, kw) for t, kd, kw in m.ev]
        lines = [(t + (j if 149 <= t <= 156 else 0), x) for t, x in lines]
        out = L[:10]
        pend = sorted(lines, key=lambda e: e[0]); q = 0
        for n_, t in enumerate(range(5, end + 1, 5)):
            while q < len(pend) and pend[q][0] <= t:
                out.append(pend[q][1]); q += 1
            out.append(status_line(1, t, m, {"lag": rnd.uniform(0.0, 1.99)}, n_))
        out += [x for _, x in pend[q:]]
        r = classify(1, with_resets(out, DEFAULT_RESETS))
        if r["st"] != "PASS":
            bad.append((k, j, r["st"], r["cause"], r["why"]))
    return bad

def literal_i6_fails(L):
    """KB-13.5's I6 cross-check AS WORDED (no guard): on a line at least 2 s after the line on which kb_mount or kb_unmount last changed, kb_mount - kb_unmount == kbd_present.
    Returns the t of the first line it would FAIL, or None. Used to show that the guard of read_s3a.py is needed."""
    S = [s for s in rd.parse_status(L) if s["kb"] is not None]
    last, prev = None, None
    for s_ in S:
        cur = (s_["kb"]["mount"], s_["kb"]["unmount"])
        if prev is None or cur != prev:
            last = s_["t"]
        prev = cur
        if s_["t"] - last >= 2 and s_["kbd_present"] is not None and s_["kb"]["mount"] - s_["kb"]["unmount"] != (1 if s_["kbd_present"] else 0):
            return s_["t"]
    return None

def run_case(c):
    fid, label, boot, build, exp = c
    L, ans = build()
    kw = {k: exp[k] for k in ("uart", "image_sha") if k in exp}
    r = classify(boot, L, ans, **kw)
    ok = r["st"] == exp["st"]
    if ok and "cause" in exp:
        ok = r["cause"] == exp["cause"]
    if ok and "causes" in exp:
        ok = r["causes"] == exp["causes"]
    if ok:
        for k, v in exp.get("hk", {}).items():
            ok = ok and r["hk"].get(k) == v
        for s in exp.get("info", []):
            ok = ok and any(s in i for i in r["info"] + r["rows"])
        for s in exp.get("rows", []):
            ok = ok and any(s in x for x in r["rows"] + [r["why"]])
    return r, ok

def describe(r):
    if r["st"] == "PASS":
        return "PASS"
    if r["st"] == "FAIL" and r["causes"]:
        return "FAIL " + ",".join(sorted(r["causes"]))
    return "%s %s" % (r["st"], r["cause"])

def exp_text(exp):
    if exp["st"] == "PASS":
        s = "PASS"
    elif "causes" in exp:
        s = "FAIL " + ",".join(sorted(exp["causes"]))
    else:
        s = "%s %s" % (exp["st"], exp.get("cause", ""))
    h = ",".join("%s=%s" % kv for kv in sorted(exp.get("hk", {}).items()))
    return s + ((" [" + h + "]") if h else "")

def main(argv):
    quick = "--quick" in argv
    bad, table = 0, []
    for c in cases():
        r, ok = run_case(c)
        table.append((c[0], c[1], c[2], exp_text(c[4]), describe(r) + ((" [" + ",".join("%s=%s" % (k, r["hk"].get(k)) for k in sorted(c[4].get("hk", {}))) + "]") if c[4].get("hk") else ""), ok, r["why"]))
        if not ok:
            bad += 1
    # the exit-2 case and the usage checks
    import tempfile
    d = tempfile.mkdtemp(prefix="s3a_inj.")
    p = os.path.join(d, "empty.log"); open(p, "w").close()
    try:
        rd.run({1: p}, {"name": NAME, "df0": DF0, "shell_disk": SHELL, "shell_sha": SHELL_SHA, "ans": dict(YESALL)}, out=lambda s: None); code = None
    except rd.Unreadable:
        code = 2
    try:
        rd.run({1: os.path.join(d, "none.log")}, {"name": NAME, "df0": DF0, "shell_disk": SHELL, "ans": dict(YESALL)}, out=lambda s: None); code2 = None
    except rd.Unreadable:
        code2 = 2
    os.unlink(p); os.rmdir(d)
    ok2 = code == 2 and code2 == 2
    table.append(("F27", "the log unreadable (an empty file; a missing file): exit 2", 1, "UNREADABLE exit 2", "UNREADABLE exit %s" % code, ok2, ""))
    if not ok2:
        bad += 1
    lit = literal_i6_fails(good(1, lag=1.9))
    table.append(("T-READER", "the literal I6 cross-check (no guard) applied to the log of the case above: it WOULD fail a healthy log (the reason for the reader's guard)", 1,
                  "literal clause fails", "literal clause fails at t=%s" % lit, lit is not None, ""))
    if lit is None:
        bad += 1
    fz = fuzz(60 if quick else 400)
    table.append(("T-READER", "%d random good logs (random lags 0-1.99 s, typing and unplug times jittered): none may FAIL" % (60 if quick else 400), 1, "all PASS",
                  "all PASS" if not fz else "%d not PASS: %s" % (len(fz), fz[:2]), not fz, ""))
    if fz:
        bad += 1
    if "--table" in argv:
        print("%-9s %-118s %-4s %-52s %-52s %s" % ("F-ROW", "INJECTION (one edit of a good log)", "boot", "DECLARED", "THE READER SAYS", "OK"))
        for fid, label, b, e, g, ok, why in table:
            print("%-9s %-118s %-4d %-52s %-52s %s" % (fid, label[:118], b, e[:52], g[:52], "ok" if ok else "*** WRONG: " + why[:80]))
        print("\nDECLARED NOT SEPARABLE in advance (declared, not injected):")
        for f, t in NOT_SEPARABLE:
            print("  - %s: %s" % (f, t))
        print("\nTEST-BORNE ROWS (their signature is not in a log: shown on the PC by the named test or mutant, not by this reader; the log of each reads like a good one):")
        for f, t in NOT_LOG_BORNE:
            print("  - %s: %s" % (f, t))
    inj = {t[0] for t in table if t[0][0] == "F" and t[0][1:].isdigit()}
    ns = {f for f, _ in NOT_SEPARABLE}
    tb = {f for f, _ in NOT_LOG_BORNE}
    allf = {"F%d" % i for i in range(1, 41)}
    if "--table" in argv:
        print("\nACCOUNTING of F1-F40 (17.4: 40 numbers, F25 reserved: 39 foreseen):")
        print("  injected in a log (%d): %s" % (len(inj), " ".join(sorted(inj, key=lambda x: int(x[1:])))))
        print("  declared NOT SEPARABLE, not injected (%d): %s" % (len(ns), " ".join(sorted(ns, key=lambda x: int(x[1:])))))
        print("  test-borne, no log signature (%d, F25 reserved among them): %s" % (len(tb), " ".join(sorted(tb, key=lambda x: int(x[1:])))))
        print("  every F number accounted for exactly once: %s" % ("yes" if (inj | ns | tb) == allf and len(inj) + len(ns) + len(tb) == 40 else "NO: missing %s, twice %s" % (sorted(allf - (inj | ns | tb)), sorted((inj & ns) | (inj & tb) | (ns & tb)))))
    print("inject_s3a: %d injections, %d classified as declared, %d wrong" % (len(table), len(table) - bad, bad))
    return 1 if bad else 0

if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
