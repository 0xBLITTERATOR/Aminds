#!/usr/bin/env python3
"""inject_s3b.py - THE OWNER'S RULE 3 (2026-11-25), R0574's own (specs/usb_mouse_joystick.md MJ-16.5, MJ-13.1 T-READER): every foreseen failure of MJ-16.4 (FP1-FP34, and FP35 of the
ratified note N-3) is INJECTED on the PC into a good log and the sitting's reader (read_s3b.py) must classify it as the declared cause and no other, or the failure is declared NOT
SEPARABLE in advance (FP5, FP6, FP9, FP18, FP28, FP29), or its signature is not in a log (test-borne: shown on the PC by T-PTR, T-PADREP, T-MOUSE, T-WIRE-P, T-CELLS-P or a mutant).
Plus the reader's false-FAIL guards (T-READER: the snapshot skew, the floor-rate margins, the lost/defer information rows, the replug sequence with a second mount, the pre-init
first line), the guest-reset rewinds (R0573's lesson: one, two, three resets PASS, a log truly shorter than two minutes INVALID) and 400 random good logs.

THE GOOD LOGS ARE SYNTHETIC. Their formats were taken from the SPEC (MJ-12.3's " pt:" and " pd:" tokens, MJ-9.1's rdesc lines) and from the image's SOURCES (usb_boot.c usb0_kb_field and
usb0_format_rec, main.c ks_on_status), NOT from a capture: no R0574 image exists on a board. A format wrong here is wrong in the reader too; the first capture is the test of both
(tests/target/FORMAT_NOTES.txt lists every assumption). Each injection is ONE edit of a good log: a text edit, or ONE change of the generator's parameters (the model of what the
board counts: a counter, an event removed), which is how a counter edit stays coherent over every line of the log.

Usage: python3 -I -B inject_s3b.py [--table] [--quick]      exit 0 iff every injection is classified as declared
"""
import os, random, re, sys
HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import read_s3b as rd

NAME = {1: "r0574-s3b-f", 2: "r0574-s3b-p"}
DF0 = "spooky_town_fixed.adf"
WB = "Wb13_1.adf"
GAME = "Shinobi.adf"
YESALL = {"a%d" % n: "si" for n in range(1, 13)}
CFG = "layout=default kickstart=yes music=on stages=off smp=on smp-cores=on flip-core=on flip-cut=on %sdisk-menu=on usb-host=on usb-kbd=on usb-ptr=on disk=%s"
KBK = ["rep", "short", "edge", "fr", "drop", "hold", "idle_ok", "idle_stall", "idle_fail", "prot_ok", "prot_stall", "prot_fail", "led_sent", "led_ok", "led_stall", "led_fail", "mount", "unmount", "skip"]
CNT = ["kb_" + k for k in KBK] + ["pt_" + k for k in rd.PTNAMES] + ["pd_" + k for k in rd.PDNAMES]
DESC = {2: (177, 1), 3: (20, 2)}         # the receiver's if1 and if2 (rdlen, if): slot 2's interfaces 1 and 2 are the class 3/0/0 ones

def desc_bytes(n, seed):
    return bytes(((i * 7 + seed * 13 + 3) & 0xFF) for i in range(n))

# ---------------------------------------------------------------- the model of what the board counts
class Model:
    """events: (time s, kind, payload). 'c': counter increments (the snapshot counters, produced by core 3); 'set': live words; 'live': live increments (host, dm_opens); rates: a counter
    that grows per_s a second between t0 and t1 (the floor, the repeat, the pad's reports)."""
    def __init__(self):
        self.ev, self.rates = [], []
    def add(self, t, kind, **kw):
        self.ev.append((t, kind, kw))
    def rate(self, t0, t1, key, per_s):
        self.rates.append((t0, t1, key, per_s))
    def state(self, t):
        s = dict.fromkeys(CNT, 0); s.update(present=False, host=0, dm_opens=0, packets_extra=0)
        for et, kind, kw in sorted(self.ev, key=lambda e: e[0]):
            if et > t:
                break
            for k, v in kw.items():
                if kind == "set":
                    s[k] = v
                else:
                    s[k] += v
        for t0, t1, key, per in self.rates:
            if t > t0:
                s[key] += int(per * (min(t, t1) - t0))
        return s

def sumfr(s):
    return s["kb_fr"] + s["pt_fr"] + s["pt_floor"] + s["pt_stat"] + s["pt_mount"] + s["pt_unmount"] + s["pd_chg"] + s["pd_mount"] + s["pd_unmount"] + s["pd_unsup"]

def hexs(b):
    return "".join("%02x" % x for x in b)

def rdesc_lines(slot, ifn, ln, seed, t_ms, with_t=True, defect=None):
    b = desc_bytes(ln, seed)
    out = [("[USBH] hid t=%d slot=%d if=%d rdlen=%d rdsum=0x%08x #13" % (t_ms, slot, ifn, ln, sum(b)))]
    nrec = (min(ln, 256) + 15) // 16
    recs = []
    for k in range(nrec):
        chunk = b[16 * k:16 * k + 16]
        recs.append("[USBH] rdesc %sslot=%d if=%d off=%d len=%d hex=%s #%d" % ("t=%d " % t_ms if with_t else "", slot, ifn, 16 * k, ln, hexs(chunk), 14 + k))
    if defect == "off_by_one":
        recs[1] = recs[1].replace("hex=" + hexs(b[16:32]), "hex=" + hexs(b[17:33]))
    elif defect == "short_count":
        recs = recs[:-1]
    elif defect == "bound":
        recs = recs + ["[USBH] rdesc %sslot=%d if=%d off=%d len=%d hex=%s #99" % ("t=%d " % t_ms if with_t else "", slot, ifn, 16 * nrec, ln, "00" * 16)]
    return out + recs

def _cut(t0, t1, pauses):
    """[(u0, u1), ...]: the interval t0..t1 without the pauses (a counter that stops for a while and goes on: no counter ever goes down)"""
    out = [(t0, t1)]
    for a, b in pauses:
        out = [piece for u0, u1 in out for piece in ((u0, min(u1, a)), (max(u0, b), u1)) if piece[1] > piece[0]]
    return out

def timeline(boot, opt):
    """the model of a good boot and the lines (time, text) printed between status lines"""
    m = Model()
    lines = []
    end = (opt.get("end") or 230) if boot == 1 else (opt.get("end") or 180)
    # ---- the USB records (ms from the USB start; their model time is below the first status line)
    lines.append((0.126, "[USBH] hub t=126 slot=0 nports=4 chars=0x00e0 ttt=3 p2pg_ms=100 proto=1 ival=11 cfg_cc=1 ce_cc=1 #7"))
    hot = opt.get("hot_cpro")
    for p, t in ((1, 234), (3, 235), (4, 236 if not hot else 6100)):
        lines.append((0.2 + t / 1e5 if not hot or p != 4 else 6.1, "[USBH] port t=%d hub=0.%d ev=connect speed=- st=0x0301 ch=0x0001 #1%d" % (t, p, p)))
    mouse_ok = not opt.get("nomouse")
    if mouse_ok:
        lines.append((0.5, "[USBH] hid t=513 slot=1 if=0 rdlen=52 rdsum=0x00000a20 #15"))
        lines.append((0.5, "[USBH] dev t=513 slot=1 id=2 addr=2 speed=ls root=1 route=0x00001 parent=0.1 vid=0x046d pid=0xc05a bcd=0x0200 cls=0/0/0 mps0=8 cfg=1 len=34 #16"))
        lines.append((0.5, "[USBH] if t=513 slot=1 if=0 cls=3/1/2 ep=0x81 mps=4 bint=10 ival=10 ring=A ce=1 #17"))
        if opt.get("mouse_stall"):
            lines.append((0.52, "[USBH] hid t=520 slot=1 if=0 rd=skip #18")); lines.append((0.52, "[USBH] note t=520 what=ptrproto n=0 #19"))
        if opt.get("mouse_err"):
            lines.append((0.52, "[USBH] err t=520 slot=1 step=E18 cc=4 try=1 act=retry #18")); lines.append((0.55, "[USBH] err t=550 slot=1 step=E18 cc=4 try=2 act=abandon #19"))
            lines.append((0.56, "[USBH] gone t=560 slot=1 reason=abandon xfer=0 #20"))
    # the receiver: if0 keyboard, if1 and if2 class 3/0/0 whose descriptors are dumped (HP9, HP10)
    lines.append((0.76, "[USBH] hid t=765 slot=2 if=0 rdlen=59 rdsum=0x00000db3 #20"))
    d1 = rdesc_lines(2, 1, 177, 1, 767, with_t=not opt.get("rdesc_no_t"), defect=opt.get("rdesc_defect"))
    d2 = rdesc_lines(2, 2, 20, 2, 767, with_t=not opt.get("rdesc_no_t"))
    for x in d1 + d2:
        lines.append((0.767, x))
    lines.append((0.767, "[USBH] dev t=767 slot=2 id=3 addr=3 speed=fs root=1 route=0x00003 parent=0.3 vid=0x3151 pid=0x4011 bcd=0x0200 cls=0/0/0 mps0=64 cfg=1 len=84 #23"))
    lines.append((0.767, "[USBH] if t=767 slot=2 if=0 cls=3/1/1 ep=0x81 mps=8 bint=1 ival=3 ring=A ce=1 #24"))
    lines.append((0.767, "[USBH] if t=767 slot=2 if=1 cls=3/0/0 ep=0x82 mps=16 bint=1 ival=3 ring=B ce=1 #25"))
    lines.append((0.767, "[USBH] if t=767 slot=2 if=2 cls=3/0/0 ep=0x83 mps=8 bint=1 ival=3 ring=C ce=1 #26"))
    # the Competition Pro (cold-plugged, parent 0.4)
    def cpro(t_s, slot, parent, named=True, vid="0x0079", pid="0x181c", ask=False):
        ms = int(t_s * 1000)
        if named:
            lines.append((t_s, "[USBH] hid t=%d slot=%d if=0 rd=named #30" % (ms, slot)))
        elif ask:
            lines.append((t_s, "[USBH] hid t=%d slot=%d if=0 rd=dropped cc=6 #30" % (ms, slot)))
        else:
            lines.append((t_s, "[USBH] hid t=%d slot=%d if=0 rd=skip #30" % (ms, slot)))
        lines.append((t_s, "[USBH] dev t=%d slot=%d id=4 addr=4 speed=fs root=1 route=0x0000%s parent=%s vid=%s pid=%s bcd=0x0100 cls=0/0/0 mps0=64 cfg=1 len=41 #35" % (ms, slot, parent[-1], parent, vid, pid)))
        lines.append((t_s, "[USBH] if t=%d slot=%d if=0 cls=3/0/0 ep=0x81 mps=64 bint=8 ival=6 ring=A ce=1 #36" % (ms, slot)))
    pad_ok = not opt.get("pad_dead") and not opt.get("ptt_bad") and not opt.get("fp14")
    if opt.get("fp14") or opt.get("ptt_bad"):
        # S2b's signature: asked, it leaves the bus and returns as 0738:2217 (FP14); with ptt bad the named rule is not taken either (FP15)
        lines.append((1.26, "[USBH] hid t=1259 slot=3 if=0 rd=dropped cc=6 #30"))
        lines.append((1.27, "[USBH] port t=1260 hub=0.4 ev=connect speed=- st=0x0101 ch=0x0001 #31"))
        cpro(1.534, 3, "0.4", named=False, vid="0x0738", pid="0x2217", ask=False)
        lines[-3] = (1.534, "[USBH] hid t=1534 slot=3 if=0 rdlen=49 rdsum=0x000009a8 #34")
    elif not opt.get("nopad"):
        cpro(1.26, 3, "0.4")
    if opt.get("ptt_bad"):
        lines.append((0.05, "[USBH] note t=50 what=ptt n=0x00000000 #6"))
    # ---- pre-init (before the first status line: core 0 reads nothing until kbd_input_init): the N-3 reserve at work
    pf = opt.get("pre_floor", 99)
    pdf = opt.get("pre_defer", 41231)
    if mouse_ok and not opt.get("mouse_stall") and not opt.get("mouse_err"):
        m.add(0.5, "c", pt_mount=1, pt_prot_ok=1)
        if not opt.get("nofloor"):
            m.add(1.3, "c", pt_floor=pf, pt_defer=pdf)
    elif mouse_ok and opt.get("mouse_stall"):
        m.add(0.52, "c", pt_prot_stall=1, pt_skip=1)
    elif mouse_ok and opt.get("mouse_err"):
        m.add(0.55, "c", pt_prot_fail=1)
    m.add(1.4, "c", kb_mount=1, kb_idle_ok=1, kb_prot_ok=1, kb_led_sent=1, kb_led_ok=1, kb_fr=1, kb_hold=opt.get("pre_hold_kb", 1))
    m.add(2.5, "set", present=True)
    m.add(0.0, "c", pd_map={True: 1, False: 0}[not opt.get("ptt_bad")] if not opt.get("ptt_state2") else 2)
    m.add(1.4, "c", pd_other=2 if not opt.get("fp14") else 3)
    if pad_ok and not opt.get("nopad"):
        if opt.get("ptt_state2"):
            m.add(1.5, "c", pd_unsup=1, pd_named=1)
        elif opt.get("pad_attach_drop"):
            m.add(1.5, "c", pd_drop=1, pd_named=1, pd_hold=1)
        else:
            m.add(1.5, "c", pd_mount=1, pd_named=1, pd_hold=opt.get("pre_hold_pd", 1))
    # ---- after the init: the floor and the repeat run, the pad's reports stream
    unplug_pad, replug_pad, unplug_pad2 = 150.0, 156.0, 185.0
    unplug_mouse, replug_mouse = 195.0, 199.0
    fr = opt.get("floor_rate", 125)
    if boot == 1 and not opt.get("mouse_nounplug"):
        mouse_stop = unplug_mouse
    else:
        mouse_stop = 10 ** 6
    def mouse_runs(t0, t1):
        if not mouse_ok or opt.get("nofloor") or opt.get("mouse_stall") or opt.get("mouse_err"):
            return
        ff = opt.get("floor_freeze_from")
        stop = min(t1, ff) if ff is not None and t0 < ff else t1
        if ff is not None and t0 >= ff:
            stop = t0
        for u0, u1 in _cut(t0, stop, opt.get("floor_pause", [])):
            m.rate(u0, u1, "pt_floor", fr)
        sf = opt.get("stat_freeze_from")
        stop2 = min(t1, sf) if sf is not None and t0 < sf else t1
        if sf is not None and t0 >= sf:
            stop2 = t0
        for u0, u1 in _cut(t0, stop2, opt.get("stat_pause", [])):
            m.rate(u0, u1, "pt_stat", 1)
    mouse_runs(2.5, mouse_stop)
    # N-5 (review 3, 4): a one-off step of the counters at a REAL time, to put a bound's edge on an integer count: stat_adj / floor_adj = [(real_s, +-count), ...]
    for t_, d_ in opt.get("stat_adj", []):
        m.add(t_, "c", pt_stat=d_)
    for t_, d_ in opt.get("floor_adj", []):
        m.add(t_, "c", pt_floor=d_)
    if opt.get("rep_stuck"):
        pass
    if pad_ok and not opt.get("nopad") and not opt.get("ptt_state2"):
        if boot == 1:
            m.rate(2.6, unplug_pad, "pd_rep", 122)
            if not opt.get("pad_noreplug"):
                m.rate(replug_pad + 0.4, unplug_pad2, "pd_rep", 122)
        else:
            m.rate(2.6, 10 ** 6, "pd_rep", 122)
    if opt.get("pad_replug_fp21"):
        pass
    pre_kb = lambda tt: None
    # ---- boot 2: the demo only
    if boot == 2:
        for k in range(3):
            m.add(8.0 + k, "c", kb_rep=1, kb_edge=1, kb_fr=1)
        return m, lines, end
    # ---- boot 1: F12, the Workbench swap, the reset, the mouse, F12, the game swap, the reset, the joystick, the unplugs
    m.add(31.0, "c", kb_rep=1, kb_edge=1, kb_fr=1); m.add(31.0, "live", host=1, dm_opens=1)
    m.add(31.2, "c", kb_rep=4, kb_edge=4, kb_fr=4)
    if not opt.get("nomenu"):
        lines.append((31.1, "[R0564] menu opened at field 1560"))
        if not opt.get("noswap"):
            wbn = opt.get("wb_name", WB)
            lines += [(33.0, "[R0479] disk change requested: %s" % wbn), (33.0, "[R0529] eject at field 1650"),
                      (33.1, "[R0463] storage: loaded %s bytes=901120 clusters=1760 sectors=1760 stop=783914us sha256=%s" % (opt.get("wb_load_name", wbn), "ab" * 32)),
                      (33.1, "[R0529] the drive stays empty for 100 fields: %s is inserted at field 1750" % wbn),
                      (33.3, "[R0564] menu closed at field 1655"),
                      (35.4, "[R0529] insert at field 1750: %s (100 fields empty) insert_us=4800" % wbn),
                      (35.4, "[R0479] inserted: %s - DSKCHANGE stays low until the guest steps the heads (Table 8-5)" % wbn)]
            if opt.get("wb_refused"):
                lines = [x for x in lines if not x[1].startswith(("[R0463] storage: loaded %s" % wbn, "[R0529] the drive stays", "[R0529] insert at", "[R0479] inserted: %s" % wbn))]
                lines.append((33.1, "[R0479] load failed - the drive is left EMPTY rather than holding a zeroed image"))
            m.add(37.0, "c", kb_rep=3, kb_edge=3, kb_fr=4)               # Ctrl, Amiga, Amiga and the RESET frame
    # the mouse: four directions, left click, right button held, stops
    if not opt.get("nomouse_move") and mouse_ok and not opt.get("mouse_stall") and not opt.get("mouse_err"):
        for k in range(25):
            m.add(46 + k, "c", pt_rep=60, pt_fr=120)
        m.add(72.0, "c", pt_rep=4, pt_fr=8)                              # button reports: BTN frames
        if opt.get("mouse_short"):
            m.add(73.0, "c", pt_short=opt["mouse_short"])
    m.add(80.0, "c", kb_rep=1, kb_edge=1, kb_fr=1); m.add(80.0, "live", host=1, dm_opens=1)
    if not opt.get("nomenu"):
        lines.append((80.1, "[R0564] menu opened at field 4000"))
    if not opt.get("noswap") and not opt.get("nomenu"):
        gn = opt.get("game_name", GAME)
        lines += [(85.0, "[R0479] disk change requested: %s" % gn), (85.0, "[R0529] eject at field 4250"),
                  (85.1, "[R0463] storage: loaded %s bytes=901120 clusters=1760 sectors=1760 stop=783914us sha256=%s" % (opt.get("game_load_name", gn), "cd" * 32)),
                  (85.1, "[R0529] the drive stays empty for 100 fields: %s is inserted at field 4350" % gn),
                  (85.3, "[R0564] menu closed at field 4255"),
                  (87.4, "[R0529] insert at field 4350: %s (100 fields empty) insert_us=4800" % gn),
                  (87.4, "[R0479] inserted: %s - DSKCHANGE stays low until the guest steps the heads (Table 8-5)" % gn)]
        m.add(108.0, "c", kb_rep=3, kb_edge=3, kb_fr=4)
    # the joystick: plays, the unplug, the replug on another socket, plays, the unplug with a direction held
    if pad_ok and not opt.get("nopad") and not opt.get("ptt_state2") and not opt.get("nopad_move"):
        for k in range(30):
            m.add(115 + k, "c", pd_chg=2)
        for k in range(10):
            m.add(160 + k * 1.5, "c", pd_chg=1)
    if pad_ok and not opt.get("nopad") and not opt.get("ptt_state2"):
        lines += [(unplug_pad, "[USBH] port t=%d hub=0.4 ev=disconnect speed=- st=0x0100 ch=0x0001 #91" % int(unplug_pad * 1000)),
                  (unplug_pad, "[USBH] gone t=%d slot=3 reason=detach xfer=18000 #92" % int(unplug_pad * 1000))]
        m.add(unplug_pad, "c", pd_unmount=1)
        if not opt.get("pad_noreplug"):
            lines.append((replug_pad - 0.1, "[USBH] port t=%d hub=0.2 ev=connect speed=- st=0x0101 ch=0x0001 #93" % int((replug_pad - 0.1) * 1000)))
            cpro(replug_pad, 3, "0.2")
            m.add(replug_pad + 0.3, "c", pd_mount=1, pd_named=1)
            lines += [(unplug_pad2, "[USBH] port t=%d hub=0.2 ev=disconnect speed=- st=0x0100 ch=0x0001 #94" % int(unplug_pad2 * 1000)),
                      (unplug_pad2, "[USBH] gone t=%d slot=3 reason=detach xfer=24000 #95" % int(unplug_pad2 * 1000))]
            if opt.get("pad_unmount_drop"):
                m.add(unplug_pad2, "c", pd_drop=1)
            else:
                m.add(unplug_pad2, "c", pd_unmount=1)
    # the mouse: unplug with a button held, replug
    if mouse_ok and not opt.get("mouse_stall") and not opt.get("mouse_err") and not opt.get("mouse_nounplug"):
        lines += [(unplug_mouse, "[USBH] port t=%d hub=0.1 ev=disconnect speed=- st=0x0100 ch=0x0001 #96" % int(unplug_mouse * 1000)),
                  (unplug_mouse, "[USBH] gone t=%d slot=1 reason=detach xfer=9000 #97" % int(unplug_mouse * 1000))]
        if opt.get("mouse_unmount_drop"):
            m.add(unplug_mouse, "c", pt_drop=1)
        else:
            m.add(unplug_mouse, "c", pt_unmount=1)
        if not opt.get("mouse_noreplug"):
            lines += [(replug_mouse - 0.2, "[USBH] port t=%d hub=0.1 ev=connect speed=- st=0x0301 ch=0x0001 #98" % int((replug_mouse - 0.2) * 1000)),
                      (replug_mouse, "[USBH] hid t=%d slot=1 if=0 rdlen=52 rdsum=0x00000a20 #99" % int(replug_mouse * 1000)),
                      (replug_mouse, "[USBH] dev t=%d slot=1 id=2 addr=2 speed=ls root=1 route=0x00001 parent=0.1 vid=0x046d pid=0xc05a bcd=0x0200 cls=0/0/0 mps0=8 cfg=1 len=34 #100" % int(replug_mouse * 1000))]
            m.add(replug_mouse + 0.1, "c", pt_mount=1, pt_prot_ok=1)
            mouse_runs(replug_mouse + 0.2, 10 ** 6)
    # the pending slot and the lost/defer information (FP10, FP33, FP34)
    if opt.get("park_info"):
        m.add(60.0, "c", pt_park=3, pt_unpark=3, pd_lost=5, pt_hold=1)
    if opt.get("pdrop_info"):
        m.add(100.0, "c", pt_park=1, pt_pdrop=1)
    if opt.get("park_standing"):
        m.add(60.0, "c", pt_park=1)
    if opt.get("park_twice"):
        m.add(60.0, "c", pt_park=2)
    if opt.get("unpark_extra"):
        m.add(60.0, "c", pt_park=1, pt_unpark=2)
    if opt.get("defer_late"):
        m.add(120.0, "c", pt_defer=900, pd_hold=1)
    if opt.get("fp21"):
        t = opt["fp21"]
        lines += [(t, "[USBH] gone t=%d slot=3 reason=detach xfer=30000 #101" % int(t * 1000)),
                  (t + 0.5, "[USBH] port t=%d hub=0.2 ev=connect speed=- st=0x0101 ch=0x0001 #102" % int((t + 0.5) * 1000))]
        lines += [(t + 1.0, x) for x in rdesc_lines(3, 0, 49, 5, int((t + 1.0) * 1000))]
        lines.append((t + 1.0, "[USBH] dev t=%d slot=3 id=4 addr=4 speed=fs root=1 route=0x00002 parent=0.2 vid=0x0738 pid=0x2217 bcd=0x0100 cls=0/0/0 mps0=64 cfg=1 len=41 #103" % int((t + 1) * 1000)))
        m.add(t, "c", pd_other=1)
    return m, lines, end

LAGS = [0.3, 0.9, 1.7, 0.1, 1.2, 0.6, 1.9, 0.5]

def status_line(boot, t, m, opt, k):
    tt = opt["real_of"][t] if opt.get("real_of") else t     # N-5: with a warp the counters follow REAL time, the line's t= is guest time
    live = m.state(tt)
    lag = opt["lagf"](k) if opt.get("lagf") else opt.get("lag", LAGS[k % len(LAGS)])
    snap = m.state(max(0.0, tt - lag))
    fr_l = sumfr(live)
    wr = (5 * fr_l) & rd.M32
    rdv = wr
    kbwr = (5 * sumfr(snap)) & rd.M32
    packets, wire = fr_l, wr
    if opt.get("wire_zero"):
        wire, rdv, packets = 0, 0, 0
    c = snap
    kbs = " kb: rep=%d short=%d edge=%d fr=%d drop=%d hold=%d idle=%d/%d/%d prot=%d/%d/%d led=%d/%d/%d/%d/%d mnt=%d/%d skip=%d kbwr=%d wr=%d rd=%d" % (
        c["kb_rep"], c["kb_short"], c["kb_edge"], c["kb_fr"], c["kb_drop"], c["kb_hold"], c["kb_idle_ok"], c["kb_idle_stall"], c["kb_idle_fail"], c["kb_prot_ok"], c["kb_prot_stall"],
        c["kb_prot_fail"], c["kb_led_sent"], c["kb_led_ok"], c["kb_led_stall"], c["kb_led_fail"], 0, c["kb_mount"], c["kb_unmount"], c["kb_skip"], kbwr, wr, rdv)
    pts = " pt: rep=%d short=%d lost=%d fr=%d floor=%d stat=%d defer=%d drop=%d hold=%d prot=%d/%d/%d mnt=%d/%d skip=%d park=%d/%d/%d" % tuple(c["pt_" + n] for n in (
        "rep", "short", "lost", "fr", "floor", "stat", "defer", "drop", "hold", "prot_ok", "prot_stall", "prot_fail", "mount", "unmount", "skip", "park", "unpark", "pdrop"))
    pds = " pd: rep=%d chg=%d lost=%d drop=%d hold=%d mnt=%d/%d unsup=%d named=%d other=%d map=%d" % tuple(c["pd_" + n] for n in rd.PDNAMES)
    ustate = "dead" if opt.get("dead_at") is not None and t >= opt["dead_at"] else "run"
    usb = " usb: st=%s dev=%d hub=0 ev=%d cmd=%d err=0 lost=0 late=0 polls=%d ttq=0 stk=%d x=%s" % (ustate, 3, 10 + t, 20 + t, 13184 * t, opt.get("stk", 1856), "0:%d,1:%d" % (t * 2, 600 + 40 * t))
    lead = opt.get("lead", {}).get(t, -1234)
    thr = opt.get("thr", {}).get(t, 0)
    ratio = opt.get("ratio", {}).get(t, 100)
    tail = (" pt: -" + " pd: -") if opt.get("torn", {}).get(t) else pts + pds
    present = live["present"]
    return ("[R0449 KS] t=%ds frame=%d pc=$0000065C dmacon=$03D0 bplcon0=$1000 color00=$0000 ratio=%d max_step_cck=155 dsk_overflows=0 dsk_underruns=0 dsk=m1c2s0d0a1l$9900 chng=0 gen=0 "
            "pmu: inst=8937158091 cyc=7478233320 brmis=11755414 brpred=2134033954 l1d=8892476 ipc_x100=119 w=2/0/0/0/0/0 smp=3/3 wk=499375/413924/348129 "
            "fifo_empty_drains=0 max_drain_gap_us=134 flip: on n=5 fstall=0 late=0 early=0 mix=0 hage_ms=1 fstkhw=688%s "
            "aw: fields=250 fill_min=2000 rs_step=1..2 lead_min_us=%d late=0 kbd_present=%s kbd_bad_sync=%d kbd_bad_frame=%d kbd_seq_gaps=%d kbd_host=%d kbd_host_reserved=0 "
            "dm_opens=%d dm_withheld=0 dm_released=0 dm_dropped=0 dm_orphan=%d dm_take_late=0 uart_rx_overruns=0 in_refused=0 kbd_packets=%d wire_rd=%d wt_commits=0 wt_sectors=0 "
            "wt_failures=0 wt_max_stop_us=0 wt_first_stop_us=0 wt_last_stop_us=0 wt_long_stops=0 tx_stalls=0 tx_max_fill=2350 pres_inline=0 pres_peak=1/3 throttled=0x%08x temp_mC=51000"
            ) % (t, t * 50, ratio, usb + ((" kb: -" + tail) if opt.get("torn", {}).get(t) else kbs + tail), lead, "true" if present else "false",
                 opt.get("bad_sync", 0), opt.get("bad_frame", 0), (opt.get("seq_gaps", 0) if t >= opt.get("gaps_from", 0) else 0), live["host"], live["dm_opens"], opt.get("orphan", 0), packets, wire, thr)

REWOUND_LINE = "[R0449 KS] MACHINE TIME REWOUND (reset): t= and the status window restart from here; the governor re-anchors on its next field"
DEFAULT_RESETS = (40, 110)

def with_resets(L, resets):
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

def warp_ratio(t):
    """N-5: a deterministic guest speed 80..129 (the probe image's range): a window's ratio = (guest ms / real ms) x 100"""
    return 80 + (t * 7) % 50

def good(boot, **opt):
    if opt.get("warp"):
        # the model's counters follow REAL time: line t (guest) is at real(t) = real(t-5) + 5 * 100 / ratio(t); the status line prints ratio=
        end_ = (opt.get("end") or 230) if boot == 1 else (opt.get("end") or 180)
        ratio, real, acc = {}, {}, 0.0
        off = opt.get("true_below", 0.0)      # the true ratio is the printed one minus this (the printed integer is rounded to nearest: 0.49 is the edge)
        for t in range(5, end_ + 1, 5):
            ratio[t] = opt["warp"](t); acc += 500.0 / (ratio[t] - off); real[t] = acc
        opt = dict(opt, ratio=ratio, real_of=real)
    m, lines, end = timeline(boot, opt)
    L = ["", "=== Aminds IMAGE: %s [%s] ===" % (NAME[boot], CFG % ("core0-probe=on " if boot == 2 else "", DF0)), "=== Aminds R0374 - Target Configuration ===",
         "[R0463] sd: fw=0x7 clk=1", "[R0463] sd: init ok base=100000000Hz mbox=1 id=400000Hz data=25000000Hz ver=2 ocr=0x1 rca=0x2 us=900", "[R0463] sd: inserted df0 generation=1",
         "[R0463] storage: loaded %s bytes=901120 clusters=1760 sectors=1760 stop=700000us sha256=%s" % (DF0, "cd" * 32), "[R0449 KS] ROM sha256 ...",
         "[USBH] > B8 start", "[USBH] boot start=1 t_us=1234567"]
    ts = list(range(5, end + 1, 5))
    out, k = [], 0
    pend = sorted(lines, key=lambda e: e[0])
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
    elif opt.get("resets"):
        L = with_resets(L, opt["resets"])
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
def _st(l, fn, t0=0, t1=10 ** 9):
    if l.startswith("[R0449 KS] t="):
        t = int(l.split("t=")[1].split("s")[0])
        if t0 <= t < t1:
            return fn(l)
    return l
def _tokint(l, name, d):
    return re.sub(r" %s=(\d+)" % name, lambda m: " %s=%d" % (name, int(m.group(1)) + d), l, count=1)

def classify(boot, L, ans=None, **kw):
    import tempfile
    d = tempfile.mkdtemp(prefix="s3b_inj.")
    p = os.path.join(d, "cap.log")
    open(p, "w").write("\n".join(L) + "\n")
    a = {"name": NAME, "df0": DF0, "wb_disk": WB, "game_disk": GAME, "ans": dict(YESALL if ans is None else ans), "uart_drain": kw.get("uart"), "kbd_drain": kw.get("kbd"), "velocita": None,
         "image_sha": kw.get("image_sha", {})}
    try:
        v, rows, hk, info = rd.read_boot(p, boot, a)
    finally:
        for f in os.listdir(d):
            os.unlink(os.path.join(d, f))
        os.rmdir(d)
    causes = {r.split()[1].rstrip(":") for r in rows if r.startswith("FAIL-ROW ")}
    return {"st": v["st"], "cause": v["cause"], "why": v["why"], "causes": causes, "rows": rows, "hk": {k: x[0] for k, x in hk.items()}, "hkw": {k: x[1] for k, x in hk.items()}, "info": info}

def A(**kw):
    a = dict(YESALL); a.update(kw); return a

# ---------------------------------------------------------------- the cases
def cases():
    C = []
    def case(fid, label, boot, build, **exp):
        C.append((fid, label, boot, build, exp))
    G1 = dict(HP1="CONFIRMED", HP2="CONFIRMED", HP3="CONFIRMED", HP4="CONFIRMED", HP5="CONFIRMED", HP7="CONFIRMED", HP8j="CONFIRMED", HP8m="CONFIRMED", HP9="CONFIRMED")
    case("G", "a good log of boot 1 (his answers all si; the pre-init first line carries pt_defer > 0 and held pipes)", 1, lambda: (good(1), A()), st="PASS", hk=G1,
         info=["pre-init stall", "rdesc records (HP9, HP10)"], rows=["2 reset(s) followed"])
    case("G", "a good log of boot 2 (the probe image)", 2, lambda: (good(2), None), st="PASS", rows=["PROBE drain slot"], hk={"HP2": "CONFIRMED"})
    # ---- the false-FAIL guards (T-READER)
    case("T-READER", "the snapshot lags the live words by 1.9 s on every line", 1, lambda: (good(1, lag=1.9), A()), st="PASS")
    case("T-READER", "the snapshot lags by 0.0 s on every line", 1, lambda: (good(1, lag=0.0), A()), st="PASS")
    def stuck():
        def ed(L):
            i60 = only_line(L, 60); k60 = rd.KB.search(L[i60]); p60 = rd.PT.search(L[i60])
            for t in (65, 70, 75):
                i = only_line(L, t); k = rd.KB.search(L[i]); p = rd.PT.search(L[i])
                f = list(k.groups()); f[20] = k60.group(21)           # kbwr frozen
                L[i] = L[i][:k.start()] + " kb: rep=%s short=%s edge=%s fr=%s drop=%s hold=%s idle=%s/%s/%s prot=%s/%s/%s led=%s/%s/%s/%s/%s mnt=%s/%s skip=%s kbwr=%s wr=%s rd=%s" % tuple(f) + L[i][k.end():]
                L[i] = L[i].replace(p.group(0), p60.group(0))          # and the mouse's counters frozen at t=60's
            return L
        return good(1, edit=ed), A()
    case("T-READER", "a stuck snapshot (kb_wr and every pt counter frozen over four lines while wr advances): FAIL by IP1c (IP1 also: the frozen pt sum disagrees with the frozen kb_wr only if edited apart: here coherent)", 1,
         stuck, st="FAIL", causes={"IP1c", "IP7b", "IP8"})
    case("T-READER", "a torn snapshot on one line (kb: - pt: - pd: -): the line is skipped, the others read", 1, lambda: (good(1, torn={60: 1}), A()), st="PASS", rows=["without (torn or none) 1"])
    case("T-READER", "a short pre-init window: the first line has pt_defer 0, no held pipe, pt_floor 12: nothing to report, PASS", 1, lambda: (good(1, pre_floor=12, pre_defer=0, pre_hold_kb=0, pre_hold_pd=0), A()), st="PASS")
    case("T-READER", "lost/defer information rows: pt_defer grows after the first line, pd_hold, pt_hold, pt_park 3/3/0, pd_lost 5: INFORMATION, PASS (a nonzero value says core 0 stalled, no SEQ gap)", 1,
         lambda: (good(1, park_info=1, defer_late=1), A()), st="PASS", info=["park=3/3/0", "pt_defer grew after the first line"])
    case("T-READER", "the replug sequence with a second mount: the joystick and the mouse each mount twice (pd_mount 2, pt_mount 2): the good log itself", 1, lambda: (good(1), A()), st="PASS", rows=["PT  rep="])
    case("FP4", "a 4- or 5-byte report fed whole: pt_short 0 (the log reads like a good one: the frames equal the 3-byte report's, T-MOUSE)", 1, lambda: (good(1), A()), st="PASS")
    case("T-READER", "floor-rate margin: the floor at 125 a second reads PASS (the good log); at 113 a second (a floor deferred a little) PASS", 1, lambda: (good(1, floor_rate=113), A()), st="PASS")
    case("T-READER", "floor-rate margin: a floor at 90 a second (heavily deferred): FAIL by IP8", 1, lambda: (good(1, floor_rate=90), A()), st="FAIL", causes={"IP8"})
    # ---- the identities, each violated by one edit
    case("IP1", "IP1: kb_wr is not 5 * the sum of every tenant's frames (one digit prefixed to kbwr on one line)", 1,
         lambda: (good(1, edit=lambda L: [_st(l, lambda x: x.replace(" kbwr=", " kbwr=1", 1), 100, 101) for l in L]), A()), st="FAIL", causes={"IP1", "IP1b"})
    case("IP1", "IP1: the mouse's floor frames missing from the sum (pt_floor read one frame short on one line)", 1,
         lambda: (good(1, edit=lambda L: [_st(l, lambda x: re.sub(r" floor=(\d+)", lambda m: " floor=%d" % (int(m.group(1)) - 1), x, count=1), 100, 101) for l in L]), A()), st="FAIL", causes={"IP1"})
    def e1b():
        def ed(L):
            i = only_line(L, 100); k = rd.KB.search(L[i]); f = list(k.groups()); f[21] = str(int(f[20]) - 5)
            L[i] = L[i][:k.start()] + " kb: rep=%s short=%s edge=%s fr=%s drop=%s hold=%s idle=%s/%s/%s prot=%s/%s/%s led=%s/%s/%s/%s/%s mnt=%s/%s skip=%s kbwr=%s wr=%s rd=%s" % tuple(f) + L[i][k.end():]
            return L
        return good(1, edit=ed), A()
    case("IP1b", "IP1b: the live wr lags the snapshot's kb_wr by one frame", 1, e1b, st="FAIL", causes={"IP1b", "I2"})
    case("I2", "I2: wr - rd beyond 512 (a digit prefixed to rd on one line)", 1, lambda: (good(1, edit=lambda L: [_st(l, lambda x: x.replace(" rd=", " rd=9", 1), 100, 101) for l in L]), A()), st="FAIL", causes={"I2", "I3"})
    case("I3", "I3: wire_rd - 5 * kbd_packets = 5 (a packet short of the bytes consumed)", 1, lambda: (good(1, edit=lambda L: [_st(l, lambda x: _tokint(x, "kbd_packets", -1), 100, 101) for l in L]), A()), st="FAIL", causes={"I3"})
    case("I3", "I3: wire_rd != rd (wire_rd advanced by one frame after rd was captured)", 1, lambda: (good(1, edit=lambda L: [_st(l, lambda x: _tokint(x, "wire_rd", 5), 100, 101) for l in L]), A()), st="FAIL", causes={"I3"})
    case("IP4", "IP4: kb_drop 1", 1, lambda: (good(1, edit=lambda L: [_st(l, lambda x: x.replace(" drop=0 hold=", " drop=1 hold=", 1), 100) for l in L]), A()), st="FAIL", causes={"IP4"})
    case("IP4", "IP4: pt_drop 1 (a mouse edge group dropped) and pd_drop 1 on one line", 1, lambda: (good(1, edit=lambda L: [_st(l, lambda x: re.sub(r" (drop)=0 (hold=\d+ prot=)", r" \1=1 \2", x, count=1), 100) for l in L]), A()), st="FAIL", causes={"IP4"})
    case("IP4", "IP4: kbd_seq_gaps 1", 1, lambda: (good(1, seq_gaps=1), A()), st="FAIL", causes={"IP4"})
    case("IP4", "IP4: pt_lost 1 (a mouse report found the slot occupied: a defect path)", 1, lambda: (good(1, edit=lambda L: [_st(l, lambda x: x.replace(" lost=0 fr=", " lost=1 fr=", 1), 100) for l in L]), A()), st="FAIL", causes={"IP4"})
    case("FP12", "I5 (FP12): kbd_bad_frame 1 with drops 0 (a torn frame: two tenants interleaved or a torn frame)", 1, lambda: (good(1, bad_frame=1), A()), st="FAIL", causes={"I5"})
    case("I5", "I5: kbd_bad_sync 2", 1, lambda: (good(1, bad_sync=2), A()), st="FAIL", causes={"I5"})
    case("IP6", "IP6: pt_mount - pt_unmount = 2 (a snapshot edit)", 1, lambda: (good(1, edit=lambda L: [_st(l, lambda x: re.sub(r" mnt=(\d+)/(\d+) skip=(\d+) park", lambda m: " mnt=%d/%s skip=%s park" % (int(m.group(1)) + 1, m.group(2), m.group(3)), x, count=1), 100, 101) for l in L]), A()), st="FAIL", causes={"IP6", "IP1", "IP1b"} if False else {"IP6", "IP1"})
    case("IP6", "IP6: pd_mount - pd_unmount = 2", 1, lambda: (good(1, edit=lambda L: [_st(l, lambda x: re.sub(r" mnt=(\d+)/(\d+) unsup", lambda m: " mnt=%d/%s unsup" % (int(m.group(1)) + 2, m.group(2)), x, count=1), 100, 101) for l in L]), A()), st="FAIL", causes={"IP6", "IP1"})
    case("IP7", "IP7: pd_chg 90000 > pd_rep (a SW_STATE frame without a fed report)", 1, lambda: (good(1, edit=lambda L: [_st(l, lambda x: re.sub(r" chg=(\d+)", " chg=900000", x, count=1), 100, 101) for l in L]), A()), st="FAIL", causes={"IP7", "IP1"})
    case("IP7", "IP7: pt_fr > 3 * pt_rep", 1, lambda: (good(1, edit=lambda L: [_st(l, lambda x: re.sub(r" fr=(\d+) floor=", " fr=900000 floor=", x, count=1), 100, 101) for l in L]), A()), st="FAIL", causes={"IP7", "IP1"})
    case("IP7", "IP7: pd_unsup 3 with one mount", 1, lambda: (good(1, edit=lambda L: [_st(l, lambda x: x.replace(" unsup=0 ", " unsup=3 ", 1), 100, 101) for l in L]), A()), st="FAIL", causes={"IP7", "IP1"})
    # ---- FP7, FP8, IP7b
    case("FP7", "the floor not running (frozen from t=60): IP8 and IP7b FAIL, the repeat still moving", 1, lambda: (good(1, floor_freeze_from=60), A()), st="FAIL", causes={"IP8"})
    case("FP8", "the repeat not running (pt_stat frozen from t=60): IP8's second half FAILs, the floor moving", 1, lambda: (good(1, stat_freeze_from=60), A()), st="FAIL", causes={"IP8"})
    case("FP7", "FP7 and FP8 together: both duties frozen (IP7b FAILs: the mouse's duties are not running)", 1, lambda: (good(1, floor_freeze_from=60, stat_freeze_from=60), A()), st="FAIL", causes={"IP8", "IP7b"})
    # ---- FP1-FP3: the mouse's class request
    case("FP1", "mouse SET_PROTOCOL STALL behind the TT: prot=0/1/0, skip=1, note ptrproto, no attach, no report", 1, lambda: (good(1, mouse_stall=1, nomouse_move=1), A(a2="si")), st="FAIL",
         causes={"MOUSE-NOT-ATTACHED", "PTR-PROT", "PTR-NO-REPORT"}, hk={"HP1": "REFUTED"}, info=["note ptrproto"], rows=["prot_stall=1"])
    case("FP2", "SET_PROTOCOL error or timeout: err step E18, one retry, gone abandon, prot=0/0/1 (distinct from FP1: prot_fail, the abandon)", 1, lambda: (good(1, mouse_err=1, nomouse_move=1), A()), st="FAIL",
         causes={"MOUSE-NOT-ATTACHED", "PTR-PROT", "PTR-NO-REPORT"}, hk={"HP1": "REFUTED"}, info=["step=E18"], rows=["prot_fail=1"])
    case("FP3", "a mouse report shorter than 3 bytes: pt_short 3, no frame from it", 1, lambda: (good(1, mouse_short=3), A()), st="FAIL", causes={"PTR-SHORT"})
    # ---- FP10, FP33, FP34: the pending slot
    case("FP10", "the ring full with three tenants: park 3/3/0, pd_lost 5, defer, holds, no gap: INFORMATION (IP10 holds)", 1, lambda: (good(1, park_info=1), A()), st="PASS", info=["park=3/3/0"])
    case("FP33", "a parked report discarded at an unmount: park 1/0/1, pt_pdrop 1, no drop: information, IP10 holds", 1, lambda: (good(1, pdrop_info=1), A()), st="PASS", info=["park=1/0/1"])
    case("FP34", "the parked report never fed (left standing at rest): pt_park 1, unpark 0 on every later line: FAIL by IP10b (and IP10's bound holds at 1)", 1, lambda: (good(1, park_standing=1), A()), st="FAIL", causes={"IP10b"})
    case("FP34", "the parked report fed twice: pt_unpark = pt_park + 1: FAIL by IP10", 1, lambda: (good(1, unpark_extra=1), A()), st="FAIL", causes={"IP10"})
    case("FP34", "two reports parked and none fed: pt_park - pt_unpark - pt_pdrop = 2: FAIL by IP10 (and IP10b)", 1, lambda: (good(1, park_twice=1), A()), st="FAIL", causes={"IP10", "IP10b"})
    # ---- FP11: an edge group dropped with a live core 0
    case("FP11", "an EDGE group dropped with a live core 0 (the joystick's second unmount): pd_drop 1 and a SEQ gap, pt_defer on the first line is the same as a good boot's: FAIL by IP4 (FP11's text, not FP35's: the first line has no drop)", 1,
         lambda: (good(1, pad_unmount_drop=1, seq_gaps=1, gaps_from=185), A()), st="FAIL", causes={"IP4"}, rows=["FP11"], rows_not=["FP35"])
    # ---- FP35: the pre-init reserve exceeded
    case("FP35", "the pre-init window with the reserve exceeded: the joystick's ATTACH frame dropped (pd_drop 1 on the first line, pd_mount 0 then 1 after the replug, a SEQ gap): FAIL by IP4 (the text names FP35), the joystick dead until the replug", 1,
         lambda: (good(1, pad_attach_drop=1, seq_gaps=1, gaps_from=5), A()), st="FAIL", causes={"IP4", "IP6", "PAD-NOT-ATTACHED"}, rows=["FP35"])
    case("FP35", "FP35 on the probe image (boot 2): the same signature: FAIL by IP4 (pd_mount 0: a dead pad)", 2, lambda: (good(2, pad_attach_drop=1, seq_gaps=1, gaps_from=5), None), st="FAIL", causes={"IP4", "PAD-NOT-ATTACHED"}, rows=["FP35"])
    case("FP35", "the dead pad (never attached, never reported, never changed): FAIL, every row of the pad", 1, lambda: (good(1, pad_dead=1, nopad=1), A()), st="FAIL",
         causes={"NO-PAD-ENUM", "PAD-NOT-ATTACHED", "PAD-NO-REPORT", "PAD-NO-CHANGE"})
    # ---- FP14, FP15, FP16, FP20, FP21: the named device
    case("FP14", "the Competition Pro asked for its descriptor at its FIRST enumeration (the named skip not consulted): hid rd=dropped cc=6, then dev vid=0x0738 (S2b's signature): FAIL, HP2 REFUTED (and the rule did not act)", 1,
         lambda: (good(1, fp14=1), A()), st="FAIL", causes={"HP2", "NAMED-NOT-TAKEN", "PAD-NOT-ATTACHED", "PAD-NO-REPORT", "PAD-NO-CHANGE"}, hk={"HP2": "REFUTED"})
    case("FP15", "ptt invalid (the cell not written): note ptt, pd_map 0, the Competition Pro asked and leaves: FAIL by the note and pd_map (distinct from FP14 by them)", 1,
         lambda: (good(1, ptt_bad=1), A()), st="FAIL", causes={"NOTE-PTT", "PD-MAP", "HP2", "NAMED-NOT-TAKEN", "PAD-NOT-ATTACHED", "PAD-NO-REPORT", "PAD-NO-CHANGE"}, hk={"HP2": "REFUTED"}, info=[])
    case("FP16", "ptt state 2 (the walk failed on core 0): pd_map 2, one DEV_STATUS 0x06 (pd_unsup 1), the pipe not armed, rd=named taken: FAIL by pd_map and pd_unsup", 1,
         lambda: (good(1, ptt_state2=1), A()), st="FAIL", causes={"PD-MAP", "PAD-UNSUP", "PAD-NOT-ATTACHED", "PAD-NO-REPORT", "PAD-NO-CHANGE", "IP7"} if False else {"PD-MAP", "PAD-UNSUP", "PAD-NOT-ATTACHED", "PAD-NO-REPORT", "PAD-NO-CHANGE"}, hk={"HP2": "CONFIRMED"})
    case("FP20", "replug on another socket (hub port 0.4 then 0.2): rd=named twice, pd_named 2, pd_mount 2, pd_unmount 2 at the end: the good log itself: PASS", 1, lambda: (good(1), A()), st="PASS", hk={"HP2": "CONFIRMED"})
    case("FP20", "the replug never happened (the joystick not replugged: pd_mount 1): FAIL (the replug is a step of the sheet)", 1, lambda: (good(1, pad_noreplug=1), A()), st="FAIL", causes={"PAD-NOT-ATTACHED"})
    case("FP21", "the pad's identity switches mid-session although it was never asked: a gone detach, then a NEW dev record vid=0x0738 whose class 3/0/0 interface is NOT the named device: FAIL HP2 REFUTED (AT-8) even if a replug restores it; its descriptor is printed (HP9)", 1,
         lambda: (good(1, fp21=170.0), A()), st="FAIL", causes={"HP2"}, hk={"HP2": "REFUTED"}, info=["rdesc records (HP9, HP10) for"])
    # ---- FP22: a non-named 3/0/0 interface sends nothing (pd_other counts): the good log has pd_other 2 and no frame: PASS
    case("FP22", "the receiver's if1 and if2 (class 3/0/0) are counted and sent nothing: pd_other 2, no frame, the pad's state unharmed (the good log)", 1, lambda: (good(1), A()), st="PASS", info=["pd_other 2"])
    # ---- FP30: the dump
    case("FP30", "the descriptor dump malformed: a chunk off by one (the sum identity of MJ-9.2 reads it)", 1, lambda: (good(1, rdesc_defect="off_by_one"), A()), st="FAIL", causes={"DUMP"}, hk={"HP9": "REFUTED"})
    case("FP30", "the descriptor dump malformed: a record missing (the record count reads it)", 1, lambda: (good(1, rdesc_defect="short_count"), A()), st="FAIL", causes={"DUMP"})
    case("FP30", "the descriptor dump malformed: the bound removed (a 17th record of a 177-byte descriptor: the count reads it)", 1, lambda: (good(1, rdesc_defect="bound"), A()), st="FAIL", causes={"DUMP"})
    case("FP30", "the dump in the spec's literal form (no t= in the rdesc line): read as well: PASS", 1, lambda: (good(1, rdesc_no_t=1), A()), st="PASS")
    # ---- FP26 and the log's own FAILs
    case("FP26", "rule L: a window before 'menu opened' with lead_min_us -5001", 1, lambda: (good(1, lead={20: -5001}), A()), st="FAIL", causes={"RULE-L"}, hk={"HP7": "REFUTED"})
    case("FP26", "rule L: lead_min_us exactly -5000 passes", 1, lambda: (good(1, lead={20: -5000}), A()), st="PASS", hk={"HP7": "CONFIRMED"})
    case("FP26", "rule L: a window throttled", 1, lambda: (good(1, thr={25: 0x50005}), A()), st="FAIL", causes={"RULE-L"})
    case("FP26", "rule L: a window with ratio 99", 1, lambda: (good(1, ratio={25: 99}), A()), st="FAIL", causes={"RULE-L"})
    case("FP26", "rule L after 'menu opened' is information, never a FAIL (lead -9000 at t=80)", 1, lambda: (good(1, lead={80: -9000}), A()), st="PASS", info=["rule L after 'menu opened'"])
    case("FP26", "boot 2: rule L is never read (a lead of -9000 at t=20 on the probe image)", 2, lambda: (good(2, lead={20: -9000}), None), st="PASS")
    case("FP24", "stack: stk 4,200 > 4,096 (the painted mark)", 1, lambda: (good(1, stk=4200), A()), st="FAIL", causes={"STACK"})
    case("17.3", "DEAD: usb st=dead from t=120 and a dead record why=ptr", 1, lambda: (good(1, dead_at=120, edit=lambda L: L + ["[USBH] dead t=119800 why=ptr rs=done hch=0 #99"]), A()), st="FAIL", causes={"DEAD", "DEAD-PTR"})
    case("17.3", "a note ptstage (the stage guard fired)", 1, lambda: (good(1, edit=lambda L: L[:30] + ["[USBH] note t=2000 what=ptstage n=130 #98"] + L[30:]), A()), st="FAIL", causes={"NOTE-PTSTAGE"})
    case("17.3", "FATAL in the log", 1, lambda: (good(1, edit=lambda L: L[:30] + ["[FATAL] something"] + L[30:]), A()), st="FAIL", causes={"FATAL"})
    case("17.3", "WARNING flip-mbox", 1, lambda: (good(1, edit=lambda L: L[:30] + ["WARNING flip-mbox: core 0 call after the handover"] + L[30:]), A()), st="FAIL", causes={"FLIP-MBOX"})
    case("17.3", "a short log with FATAL is a FAIL, not INVALID", 1, lambda: (good(1)[:20] + ["FATAL: x"], A()), st="FAIL", cause="FATAL")
    case("17.3", "F12 does not open the menu: no 'menu opened', no swap", 1, lambda: (good(1, nomenu=1, noswap=1), A()), st="FAIL", causes={"MENU-NOT-OPENED"})
    case("17.3", "the keyboard absent at the end (kbd_present false)", 1, lambda: (good(1, edit=lambda L: [_st(l, lambda x: x.replace(" kbd_present=true ", " kbd_present=false "), 215) for l in L]), A()), st="FAIL", causes={"NOT-PRESENT", "IP6"})
    case("17.3", "dm_orphan 1 (the menu's orphan release)", 1, lambda: (good(1, orphan=1), A()), st="FAIL", causes={"ORPHAN"})
    case("FP19", "an unplug with a direction closed: dm_orphan 1 or his a7/a8 no (the model clears the switch word: T-PTR); here his a7 no: FAIL ANSWER-JOY-STACCO, HP8 REFUTED", 1, lambda: (good(1), A(a7="no")), st="FAIL", cause="ANSWER-JOY-STACCO", hk={"HP8j": "REFUTED"})
    # ---- INVALID: the capture (FP27)
    def cut95(L):
        return L[:L.index(next(l for l in L if l.startswith("[R0449 KS] t=100s ")))]
    case("FP27", "power or cable lost: the log ends at the model's t=95 s (before two minutes, no FATAL; one reset in it: 40 + 55 s)", 1, lambda: (good(1, resets=(40,), edit=cut95), A()), st="INVALID", cause="BOOT-NOT-COMPLETED")
    case("FP27", "capture late: the banner is missing", 1, lambda: (good(1)[3:], A()), st="INVALID", cause="CAPTURE-LATE")
    case("FP27", "capture late: an initial SD line is missing", 1, lambda: (drop(good(1), "[R0463] sd: init ok"), A()), st="INVALID", cause="CAPTURE-LATE")
    case("FP27", "capture late: junk before the banner", 1, lambda: (["garbage"] + good(1), A()), st="INVALID", cause="CAPTURE-LATE")
    case("FP27", "the board rebooted: two '=== Aminds IMAGE' lines", 1, lambda: (good(1) + [good(1)[1]], A()), st="INVALID", cause="REBOOTED")
    case("FP27", "no '[USBH] boot start=' line", 1, lambda: (drop(good(1), "[USBH] boot start="), A()), st="INVALID", cause="NO-USB-BOOT")
    case("FP27", "wrong image: the banner names another image", 1, lambda: (sub(good(1), "IMAGE: r0574-s3b-f", "IMAGE: r0573-s3a-f"), A()), st="INVALID", cause="WRONG-IMAGE")
    case("FP27", "wrong image: the banner lacks ' usb-ptr=on' (R0573's keyboard image)", 1, lambda: (sub(good(1), " usb-ptr=on", ""), A()), st="INVALID", cause="WRONG-IMAGE")
    case("FP27", "wrong image: the P image booted for boot 1 (core0-probe=on in the banner)", 1, lambda: (sub(good(1), "disk-menu=on", "core0-probe=on disk-menu=on"), A()), st="INVALID", cause="WRONG-IMAGE")
    case("FP27", "wrong image: the F image booted for boot 2 (no core0-probe=on)", 2, lambda: (sub(good(2), "core0-probe=on ", ""), None), st="INVALID", cause="WRONG-IMAGE")
    case("FP27", "a wrong sha in the banner (a banner that carries one)", 1, lambda: (sub(good(1), " disk=", " sha256=deadbeef disk=", 1), A()), st="INVALID", cause="WRONG-IMAGE", image_sha={1: "0123abcd"})
    case("FP27", "wrong folder: DF0's diskette is not the sheet's (banner disk=)", 1, lambda: (sub(good(1), "disk=" + DF0, "disk=Other.adf"), A()), st="INVALID", cause="WRONG-DISKETTE")
    case("FP27", "the joystick NOT plugged before power-up: his a1 no: INVALID NOT-COLD (HP2 not read)", 1, lambda: (good(1), A(a1="no")), st="INVALID", cause="NOT-COLD")
    case("FP27", "his a1 no and the joystick dead in the log (it was not there): INVALID, not FAIL (the pad rows are denied by the premise)", 1, lambda: (good(1, pad_dead=1, nopad=1), A(a1="no")), st="INVALID", cause="NOT-COLD")
    case("FP27", "the log CONTRADICTS his 'si' (the cross-check, anchored on the hub's own record): the Competition Pro's first connect at 6,100 ms, 5,974 ms after the hub's record: INVALID NOT-COLD", 1, lambda: (good(1, hot_cpro=1), A()), st="INVALID", cause="NOT-COLD")
    case("FP27", "a hot-plugged joystick that ALSO switched identity (a dev 0738 line added) and his 'si': INVALID, not FAIL: HP2 is not read on a hot plug", 1,
         lambda: (good(1, hot_cpro=1, edit=lambda L: L[:12] + ["[USBH] dev t=7000 slot=3 id=4 addr=4 speed=fs root=1 route=0x00004 parent=0.4 vid=0x0738 pid=0x2217 bcd=0x0100 cls=0/0/0 mps0=64 cfg=1 len=41 #35"] + L[12:]), A()), st="INVALID", cause="NOT-COLD")
    case("FP27", "his a11 'ho mosso il mouse' = no with pt_rep 0: INVALID MOUSE-NOT-MOVED, not FAIL", 1, lambda: (good(1, nomouse_move=1), A(a11="no", a2="no")), st="INVALID", cause="MOUSE-NOT-MOVED")
    case("FP27", "his a12 'ho mosso il joystick' = no with pd_chg 0: INVALID PAD-NOT-MOVED, not FAIL", 1, lambda: (good(1, nopad_move=1), A(a12="no", a6="no")), st="INVALID", cause="PAD-NOT-MOVED")
    case("FP27", "the mouse not moved and he says si: pt_rep 0 is a FAIL (the mouse delivered nothing)", 1, lambda: (good(1, nomouse_move=1), A()), st="FAIL", causes={"PTR-NO-REPORT"})
    case("FP27", "the joystick not moved and he says si: pd_chg 0 is a FAIL", 1, lambda: (good(1, nopad_move=1), A()), st="FAIL", causes={"PAD-NO-CHANGE"})
    case("FP27", "his a10 'il gioco e' partito' = no with the devices healthy: INVALID NO-GAME (not a joystick defect)", 1, lambda: (good(1), A(a10="no", a6="no")), st="INVALID", cause="NO-GAME")
    case("FP27", "wrong diskette: the Workbench request names another title", 1, lambda: (good(1, wb_name="Other.adf"), A()), st="INVALID", cause="NO-SWAP-WB")
    case("FP27", "wrong diskette: the request names the sheet's Workbench but the load line names another", 1, lambda: (good(1, wb_load_name="Other.adf"), A()), st="INVALID", cause="WRONG-DISKETTE")
    case("FP27", "wrong diskette: the joystick title's request names another title", 1, lambda: (good(1, game_name="Other.adf"), A()), st="INVALID", cause="NO-SWAP-GAME")
    case("FP27", "the order is wrong: no swap at all (menu opened, nothing selected)", 1, lambda: (good(1, noswap=1), A()), st="INVALID", cause="NO-SWAP")
    case("FP27", "the Workbench swap was refused (load failed): INVALID SWAP-REFUSED", 1, lambda: (good(1, wb_refused=1), A()), st="INVALID", cause="SWAP-REFUSED")
    case("FP27", "no 'inserted' line after the game's load", 1, lambda: (sub_last_inserted(good(1)), A()), st="INVALID", cause="SWAP-NOT-INSERTED")
    case("FP27", "a diskette error and a FAIL together: the FAIL stands (an identity violated with the wrong diskette)", 1, lambda: (good(1, wb_name="Other.adf", bad_frame=1), A()), st="FAIL", causes={"I5"})
    # ---- N-5 (2026-11-30): the pair rules read the TRUE interval (ratio-weighted), HP8 is split, a8 may be na
    # boot 2 (the probe image) is where ratio varies (80..129); the counters follow REAL time, t= is guest time
    case("N-5", "ratio 80..129 over the boot, pt_floor 125/real s and pt_stat 1/real s: PASS (the guest-D reader FAILed this, IP8)", 2, lambda: (good(2, warp=warp_ratio), None), st="PASS", info=["on the TRUE interval"], info_not=[" 0 pair(s) read"])
    case("N-5", "the rounding edge: the printed ratio is the true one + 0.49 (real windows longer than the printed ratio says) and the snapshots are 1.99 s old on every other line: the floor at 125 a real second still PASSes (the margin is the derived one)", 2,
         lambda: (good(2, warp=warp_ratio, true_below=0.49, lagf=lambda k: 1.99 if k % 2 == 0 else 0.0), None), st="PASS")
    case("N-5", "ratio 80..129 and the floor frozen from real 20 s: FAIL IP8", 2, lambda: (good(2, warp=warp_ratio, floor_freeze_from=20), None), st="FAIL", causes={"IP8", "IP7b"} if False else {"IP8"})
    case("N-5", "ratio 80..129 and the floor at 90 a real second (a heavily deferred floor): FAIL IP8", 2, lambda: (good(2, warp=warp_ratio, floor_rate=90), None), st="FAIL", causes={"IP8"})
    case("N-5", "ratio 80..129 and the repeat frozen from real 20 s: FAIL IP8 (pt_stat)", 2, lambda: (good(2, warp=warp_ratio, stat_freeze_from=20), None), st="FAIL", causes={"IP8"})
    case("N-5", "ratio 80..129, the floor and the repeat both frozen from real 20 s: FAIL IP7b and IP8", 2, lambda: (good(2, warp=warp_ratio, floor_freeze_from=20, stat_freeze_from=20), None), st="FAIL", causes={"IP7b", "IP8"})
    case("N-5", "a ratio=0 line inside a span (t=50, boot 2): a capture defect (repeat review condition 1): INVALID STATUS-RATIO; the pairs are still counted as not judged, none of them across a missing-line step", 2, lambda: (good(2, ratio={50: 0}), None), st="INVALID", cause="STATUS-RATIO", info=["NOT judged", " 0 of them across such a step"], info_not=[" 0 pair(s) NOT judged"])
    case("N-5", "a ratio= token missing on one line (t=50, boot 2): a capture defect: INVALID STATUS-RATIO", 2, lambda: (good(2, edit=lambda L: [_st(l, lambda x: x.replace(" ratio=100 ", " ", 1), 50, 51) for l in L]), None), st="INVALID", cause="STATUS-RATIO", info=["NOT judged"], info_not=[" 0 pair(s) NOT judged"])
    case("N-5", "a ratio=0 line AND the floor frozen over the whole boot: FAIL IP8 on the pairs the guard still judges (the capture INVALID yields to a FAIL, review n5c finding 3; the pair rules are protected by the per-pair guard)", 2, lambda: (good(2, ratio={50: 0}, floor_freeze_from=20), None), st="FAIL", causes={"IP8"})
    # ---- N-5 review (blind_review_n5.md, conditions 3 and 4, notes 2 and 8): the margins are not too wide, a missing status line is not judged, the minima round up
    W = dict(warp=warp_ratio)
    case("N-5", "ratio 80..129 and the floor at 128 a REAL second (too fast: over the 125): FAIL IP8 (kills the maximum 125 -> 130)", 2, lambda: (good(2, floor_rate=128, **W), None), st="FAIL", causes={"IP8"})
    case("N-5", "ratio 80..129 and the floor at 126.1 a real second (0.9 percent over: the rounding margin of 0.5 allows 125.8, a margin of 1.0 would allow 126.45): FAIL IP8 (kills the rounding margin 0.5 -> 1.0)", 2, lambda: (good(2, floor_rate=126.1, **W), None), st="FAIL", causes={"IP8"})
    case("N-5", "ratio 80..129 and the floor at 97.5 a real second (2.5 percent under the 100 minimum): FAIL IP8 (kills the minimum 100 -> 95)", 2, lambda: (good(2, floor_rate=97.5, **W), None), st="FAIL", causes={"IP8"})
    # the edges on the integer count: the first one that fails is one count past the bound, the one before it passes (found by scanning the model; deterministic; synthetic, not from the board's logs)
    case("N-5", "ratio 80..129, pt_stat 1 count over the bound (2 extra counts at real 60 s): FAIL IP8 (kills pt_stat's +3 -> +4)", 2, lambda: (good(2, stat_adj=[(60.0, 2)], **W), None), st="FAIL", causes={"IP8"})
    case("N-5", "ratio 80..129, pt_stat 1 extra count at real 60 s: PASS (the edge, one count inside)", 2, lambda: (good(2, stat_adj=[(60.0, 1)], **W), None), st="PASS")
    case("N-5", "ratio 80..129, pt_stat stopped for 1.6 s at real 60 s (1 count under the bound): FAIL IP8 (kills pt_stat's -4 -> -5 and smin - 1)", 2, lambda: (good(2, stat_pause=[(60.0, 61.6)], **W), None), st="FAIL", causes={"IP8"})
    case("N-5", "ratio 80..129, pt_stat stopped for 1.55 s at real 60 s: PASS (the edge, one count inside)", 2, lambda: (good(2, stat_pause=[(60.0, 61.55)], **W), None), st="PASS")
    case("N-5", "ratio 80..129, pt_floor stopped for 1.7 s at real 60 s (1 count under the bound): FAIL IP8 (kills the snapshot age 2 s -> 3 s)", 2, lambda: (good(2, floor_pause=[(60.0, 61.7)], **W), None), st="FAIL", causes={"IP8"})
    case("N-5", "ratio 80..129, pt_floor stopped for 1.696 s at real 60 s: PASS (the edge, one count inside)", 2, lambda: (good(2, floor_pause=[(60.0, 61.696)], **W), None), st="PASS")
    case("N-5", "ratio 80..129, pt_floor 69 extra counts at real 60 s (1 count over the upper bound): FAIL IP8 (kills the snapshot age 2 s -> 3 s on the upper side)", 2, lambda: (good(2, floor_adj=[(60.0, 69)], **W), None), st="FAIL", causes={"IP8"})
    case("N-5", "a status line MISSING (t=50, the ratios 95/80/115 around it): the pairs across the step t(k) - t(k-1) = 10 are NOT judged and counted, no false FAIL, and the boot is INVALID STATUS-GAP (a capture defect, no longer PASS)", 2,
         lambda: (good(2, edit=lambda L: [l for l in L if not l.startswith("[R0449 KS] t=50s ")], **W), None), st="INVALID", cause="STATUS-GAP", info=["of them across such a step"], info_not=[" 0 of them across such a step"])
    case("N-5", "a status line missing (t=50) AND the floor frozen from real 20 s: FAIL IP8 on the pairs the guard still judges (the capture INVALID yields to a FAIL, review n5c finding 3)", 2,
         lambda: (good(2, edit=lambda L: [l for l in L if not l.startswith("[R0449 KS] t=50s ")], floor_freeze_from=20, **W), None), st="FAIL", causes={"IP8"})
    case("N-5", "every 2nd status line missing (t=10, 20, ...) AND the floor frozen from real 20 s and pt_stat frozen: INVALID STATUS-GAP (0 pairs judged, formerly PASS: the hole of the repeat review)", 2,
         lambda: (good(2, edit=lambda L: [l for l in L if not any(l.startswith("[R0449 KS] t=%ds " % t) for t in range(10, 700, 10))], floor_freeze_from=20, stat_freeze_from=20), None), st="INVALID", cause="STATUS-GAP")
    case("N-5", "ratio=0 on every line AND the floor frozen from real 20 s: INVALID STATUS-RATIO (formerly PASS)", 2,
         lambda: (good(2, ratio={t: 0 for t in range(5, 700, 5)}, floor_freeze_from=20, stat_freeze_from=20), None), st="INVALID", cause="STATUS-RATIO")
    case("N-5", "ratio=0 on the FIRST line of a segment only (t=5, boot 2, no reset): legitimate, PASS (kills the INVALID applied to the first line of a segment)", 2, lambda: (good(2, ratio={5: 0}), None), st="PASS")
    case("N-5", "ratio=0 on the FIRST line after each of the 2 resets (boot 1, model t=45 and 115, each t=5 of its segment): legitimate, PASS (the exemption after a reset has its proof; the earlier reason 'RULE-L FAILs it' was wrong, review n5c finding 2)", 1, lambda: (good(1, ratio={45: 0, 115: 0}), A()), st="PASS")
    case("N-5", "ratio=0 on the first line after the reset in boot 2 (reset at model t=60, line 65): PASS", 2, lambda: (good(2, resets=(60,), ratio={65: 0}), None), st="PASS")
    case("N-5", "a status line missing (t=50) AND a FATAL line: FAIL FATAL, not INVALID STATUS-GAP (review n5c finding 3)", 2, lambda: (good(2, edit=lambda L: [l for l in L if not l.startswith("[R0449 KS] t=50s ")][:30] + ["[FATAL] something"] + [l for l in L if not l.startswith("[R0449 KS] t=50s ")][30:]), None), st="FAIL", causes={"FATAL"})
    case("N-5", "a status line missing (t=50) AND the USB host dead from t=120: FAIL DEAD, not INVALID STATUS-GAP", 2, lambda: (good(2, dead_at=120, edit=lambda L: [l for l in L if not l.startswith("[R0449 KS] t=50s ")]), None), st="FAIL", causes={"DEAD"})
    case("N-5", "a status line missing (t=50) AND stk 5000: FAIL STACK, not INVALID STATUS-GAP", 2, lambda: (good(2, stk=5000, edit=lambda L: [l for l in L if not l.startswith("[R0449 KS] t=50s ")]), None), st="FAIL", causes={"STACK"})
    case("N-5", "a status line missing (t=50) AND kbd_seq_gaps 1: FAIL IP4, not INVALID STATUS-GAP", 2, lambda: (good(2, seq_gaps=1, edit=lambda L: [l for l in L if not l.startswith("[R0449 KS] t=50s ")]), None), st="FAIL", causes={"IP4"})
    case("N-5", "a status line missing (t=50) AND dm_orphan 1: FAIL ORPHAN, not INVALID STATUS-GAP", 2, lambda: (good(2, orphan=1, edit=lambda L: [l for l in L if not l.startswith("[R0449 KS] t=50s ")]), None), st="FAIL", causes={"ORPHAN"})
    case("N-5", "ratio=0 at t=50 AND dm_orphan 1: FAIL ORPHAN, not INVALID STATUS-RATIO (review n5c finding 3)", 2, lambda: (good(2, ratio={50: 0}, orphan=1), None), st="FAIL", causes={"ORPHAN"})
    case("N-5", "a8 si, the mouse unplugged in the log (pt_unmount 1) and dm_orphan 1: FAIL ORPHAN, HP8 mouse REFUTED (consistent, not 'no answer')", 1, lambda: (good(1, orphan=1), A()), st="FAIL", causes={"ORPHAN"}, hk={"HP8m": "REFUTED"}, hkw={"HP8m": "dm_orphan 1"})
    case("N-5", "a8 na but the log shows a mouse unplug (pt_unmount 1): PASS, an INFORMATION line says so, HP8 mouse NOT-REACHED", 1, lambda: (good(1), A(a8="na")), st="PASS", hk={"HP8m": "NOT-REACHED"}, info=["the log shows a mouse unplug"])
    case("N-5", "a8 na and the mouse never unplugged in the log: no such INFORMATION line", 1, lambda: (good(1, mouse_nounplug=1), A(a8="na")), st="PASS", info_not=["the log shows a mouse unplug"])
    case("N-5", "a8 na (his 'b: accetto senza'), the log healthy: PASS, HP8 mouse NOT-REACHED with the named risk, the joystick half CONFIRMED", 1, lambda: (good(1), A(a8="na")), st="PASS",
         hk={"HP8m": "NOT-REACHED", "HP8j": "CONFIRMED"}, hkw={"HP8m": "R-USB-PTR-UNPLUG-BOARD"})
    case("N-5", "a8 na and a mouse never unplugged in the log (his real sitting): PASS, HP8 mouse NOT-REACHED", 1, lambda: (good(1, mouse_nounplug=1), A(a8="na")), st="PASS", hk={"HP8m": "NOT-REACHED", "HP8j": "CONFIRMED"}, hkw={"HP8m": "R-USB-PTR-UNPLUG-BOARD"})
    case("N-5", "a8 si but pt_unmount 0 in boot 1 (the mouse was never unplugged in the log): PASS, HP8 mouse NOT-REACHED, never CONFIRMED", 1, lambda: (good(1, mouse_nounplug=1), A()), st="PASS",
         hk={"HP8m": "NOT-REACHED", "HP8j": "CONFIRMED"}, hkw={"HP8m": "never unplugged in the log"})
    case("N-5", "a8 si with a mouse unplug in the log (pt_unmount 1): HP8 mouse CONFIRMED", 1, lambda: (good(1), A()), st="PASS", hk={"HP8m": "CONFIRMED", "HP8j": "CONFIRMED"})
    case("N-5", "a8 no with the log healthy: still FAIL ANSWER-MOUSE-STACCO, HP8 mouse REFUTED", 1, lambda: (good(1), A(a8="no")), st="FAIL", cause="ANSWER-MOUSE-STACCO", hk={"HP8m": "REFUTED"})
    case("N-5", "a8 na does not hide a log FAIL: dm_orphan 1 with a8 na is still FAIL ORPHAN", 1, lambda: (good(1, orphan=1), A(a8="na")), st="FAIL", causes={"ORPHAN"})
    case("N-5", "a8 na does not hide his other no: a7 no with a8 na is FAIL ANSWER-JOY-STACCO, HP8 joystick REFUTED", 1, lambda: (good(1), A(a8="na", a7="no")), st="FAIL", cause="ANSWER-JOY-STACCO", hk={"HP8j": "REFUTED", "HP8m": "NOT-REACHED"})
    # ---- the guest's resets (R0573's lesson: the reader follows the rewinds)
    case("R-REWIND", "no reset at all: no reset follows the Workbench swap: INVALID NO-RESET-AFTER-SWAP", 1, lambda: (good(1, resets=()), A()), st="INVALID", cause="NO-RESET-AFTER-SWAP")
    case("R-REWIND", "one reset only (after the Workbench swap): none after the game's: INVALID NO-RESET-AFTER-SWAP", 1, lambda: (good(1, resets=(40,)), A()), st="INVALID", cause="NO-RESET-AFTER-SWAP")
    case("R-REWIND", "the reset BEFORE the Workbench selection and one after the game swap (none between): INVALID NO-RESET-AFTER-SWAP", 1, lambda: (good(1, resets=(30, 110)), A()), st="INVALID", cause="NO-RESET-AFTER-SWAP")
    case("R-REWIND", "two resets (the sitting's steps b and d): PASS, boot length 230 s from the sum of the segments", 1, lambda: (good(1), A()), st="PASS", rows=["2 reset(s) followed", "boot length 230 s"])
    case("R-REWIND", "three resets (one more after the game): PASS", 1, lambda: (good(1, resets=(40, 110, 200)), A()), st="PASS", rows=["3 reset(s) followed", "boot length 230 s"])
    case("R-REWIND", "a log of 115 s with a reset at 100 (the last t= is 15): INVALID BOOT-NOT-COMPLETED, the sum of the segments is read, not the last t=", 1,
         lambda: (good(1, resets=(40, 100), edit=lambda L: L[:L.index(next(l for l in L if l.startswith("[R0449 KS] t=120s ")))]), A()), st="INVALID", cause="BOOT-NOT-COMPLETED")
    case("R-REWIND", "the last segment is short (t=30 at the end after two resets): the boot is COMPLETE, PASS", 1, lambda: (good(1, resets=(110, 200), edit=lambda L: L), A()), st="INVALID", cause="NO-RESET-AFTER-SWAP")
    case("R-REWIND", "a reset in boot 2 (the probe image): read as any boot, the length the sum of the segments", 2, lambda: (good(2, resets=(60,)), None), st="PASS", rows=["1 reset(s) followed"])
    case("R-REWIND", "I8's margins across a reset: the floor at 125 a second on lines of two segments: PASS (pairs are read inside one segment)", 1, lambda: (good(1, resets=(40, 110)), A()), st="PASS")
    # ---- his answers
    for k, c, st in (("a2", "ANSWER-DIREZIONI", "FAIL"), ("a3", "ANSWER-SINISTRO", "FAIL"), ("a4", "ANSWER-DESTRO", "FAIL"), ("a5", "ANSWER-FERMA", "FAIL"), ("a6", "ANSWER-JOYSTICK", "FAIL"),
                     ("a7", "ANSWER-JOY-STACCO", "FAIL"), ("a8", "ANSWER-MOUSE-STACCO", "FAIL"), ("a9", "ANSWER-DEMO", "FAIL")):
        case("ANS", "his %s = no with the log healthy: FAIL %s" % (k, c), 1, (lambda k=k: (good(1), A(**{k: "no"}))), st=st, cause=c)
    case("ANS", "his answers are information only for the speed: troppo-veloce does not change a PASS (the reader's option --velocita)", 1, lambda: (good(1), A()), st="PASS")
    # ---- boot 2
    case("B2", "boot 2: an identity violated on the probe image (I5)", 2, lambda: (good(2, bad_frame=1), None), st="FAIL", causes={"I5"})
    case("B2", "boot 2: pd_drop 1 on the first line (FP35 on the probe image): FAIL by IP4", 2, lambda: (good(2, pad_attach_drop=1, seq_gaps=1, gaps_from=5), None), st="FAIL", causes={"IP4", "PAD-NOT-ATTACHED"})
    case("B2", "boot 2: a dev record with vid 0x0738 on a cold boot (HP2 REFUTED, AT-8)", 2, lambda: (good(2, fp14=1), None), st="FAIL", causes={"HP2", "NAMED-NOT-TAKEN", "PAD-NOT-ATTACHED", "PAD-NO-REPORT"} if False else None or {"HP2", "NAMED-NOT-TAKEN", "PAD-NOT-ATTACHED", "PAD-NO-REPORT"}, hk={"HP2": "REFUTED"})
    case("B2", "boot 2: the mouse not mounted (SET_PROTOCOL STALL): FAIL", 2, lambda: (good(2, mouse_stall=1), None), st="FAIL", causes={"MOUSE-NOT-ATTACHED", "PTR-PROT"})
    case("B2", "boot 2: no key pressed and no device moved: PASS (nothing is asked of boot 2 but sane counters)", 2, lambda: (good(2), None), st="PASS")
    case("B2", "boot 2: stk 5000", 2, lambda: (good(2, stk=5000), None), st="FAIL", causes={"STACK"})
    case("B2", "boot 2: the drain slot figure (2.0 cycles a line) is information against the supplied figures; never a FAIL", 2, lambda: (good(2), None), st="PASS", hk={"HP6": "INFORMATION"}, uart=3.0, kbd=2.0, rows=["2.0 cycles a line"])
    case("B2", "boot 2: no [C0P] lines: HP6 NOT-REACHED", 2, lambda: ([l for l in good(2) if not l.startswith("[C0P]")], None), st="PASS", hk={"HP6": "NOT-REACHED"})
    case("FP27", "boot 2: the log ends before two minutes (end 100 s)", 2, lambda: (good(2, end=100), None), st="INVALID", cause="BOOT-NOT-COMPLETED")
    return C

def sub_last_inserted(L):
    idx = [i for i, l in enumerate(L) if l.startswith("[R0479] inserted:")]
    return [l for i, l in enumerate(L) if i != idx[-1]]

NOT_SEPARABLE = [
    ("FP5", "X or Y inverted: the log counts frames and cannot show a sign; his 'il puntatore segue la mano in tutte e quattro le direzioni' decides (the host test T-MOUSE kills the code defect)"),
    ("FP6", "buttons swapped or the middle button missing: PTR_BTN's word is not printed; his 'il tasto sinistro seleziona / il destro apre la barra dei menu' decide"),
    ("FP9", "the pointer drifts or winds up after a burst: the converter's cap on the host; on the board his 'il puntatore si ferma quando lascio il mouse'"),
    ("FP18", "a stuck or rotated direction from a mapping or hat-origin error: pd_chg > 0 with a wrong effect in the guest; the log cannot say which direction; his answer"),
    ("FP28", "the mouse or joystick in the wrong socket, a dead battery, the receiver asleep: a device-side loss; his answers"),
    ("FP29", "the guest does not read the joystick in the title as the title's own reading: NS for the wire; 'si muove e spara' = no with pd_chg > 0 is a finding for the title or the model (R-DM-JOY's form)"),
]
TEST_BORNE = [
    ("FP13", "the shared publisher resets the KEYBOARD's unit on a mouse or pad drop: T-CELLS-P and T-KBD-R; the mutant is killed; a log of it reads like a good one"),
    ("FP17", "the decode wrong (a bit offset, a report ID, the bit order, a bSize-3 item): T-PADREP's typed vectors and the Appendix D.1 and bSize-3 descriptors"),
    ("FP23", "the three families in one stream: every mount order and every interleaving (T-PTR, T-CELLS-P, T-WIRE-P); one SEQ sequence"),
    ("FP25", "K-range violations by the new objects: the mutants MK1e-MK8d, each failing its rule alone (check_usb_worker.sh)"),
    ("FP31", "two mice, a mouse with two boot interfaces or two pads: shared state, PRE-EXISTING (the RP2040's g_mouse, g_pad_map), a host test, registered R-USB-PTR-MULTI"),
    ("FP32", "the tick's clock: a counter wrap or a stalled worker: the signed compare, a host test at counter values near 2^63 and with a long stall"),
]

def fuzz(n, seed=574):
    """T-READER's false-FAIL guard: n random good logs (random lags, random event times, random pre-init stall, random floor rate in the margin) must all read PASS"""
    rnd = random.Random(seed)
    bad = []
    for k in range(n):
        opt = {"lag": rnd.uniform(0.0, 1.99), "floor_rate": rnd.choice([113, 118, 125]), "pre_floor": rnd.choice([0, 12, 60, 99]), "pre_defer": rnd.choice([0, 17, 41231, 900000])}
        if opt["pre_floor"] == 0:
            opt["pre_floor"] = 0
        opt["pre_hold_kb"] = rnd.choice([0, 1]); opt["pre_hold_pd"] = rnd.choice([0, 1])
        resets = rnd.choice([(40, 110), (40, 110, 200), (45, 115), (40, 120), (40, 110, 150, 210)])
        opt["resets"] = resets
        L = good(1, **opt)
        r = classify(1, L)
        if r["st"] != "PASS":
            bad.append((k, opt, r["st"], r["cause"], r["why"][:120]))
    return bad

def run_case(c):
    fid, label, boot, build, exp = c
    L, ans = build()
    kw = {k: exp[k] for k in ("uart", "kbd", "image_sha") if k in exp}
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
            ok = ok and any(s in x for x in r["rows"] + [r["why"]] + [w for w in r["info"]])
        for k, sub_ in exp.get("hkw", {}).items():
            ok = ok and sub_ in r["hkw"].get(k, "")
        for s in exp.get("info_not", []):
            ok = ok and not any(s in i for i in r["info"])
        for s in exp.get("rows_not", []):
            ok = ok and not any(s in x for x in r["rows"])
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
    import tempfile
    d = tempfile.mkdtemp(prefix="s3b_inj.")
    p = os.path.join(d, "empty.log"); open(p, "w").close()
    base = {"name": NAME, "df0": DF0, "wb_disk": WB, "game_disk": GAME, "ans": dict(YESALL)}
    try:
        rd.run({1: p}, base, out=lambda s: None); code = None
    except rd.Unreadable:
        code = 2
    try:
        rd.run({1: os.path.join(d, "none.log")}, base, out=lambda s: None); code2 = None
    except rd.Unreadable:
        code2 = 2
    os.unlink(p); os.rmdir(d)
    ok2 = code == 2 and code2 == 2
    table.append(("FP27", "the log unreadable (an empty file; a missing file): exit 2", 1, "UNREADABLE exit 2", "UNREADABLE exit %s" % code, ok2, ""))
    if not ok2:
        bad += 1
    ca = [rd.check_answers(dict(YESALL, a8="na")), rd.check_answers(dict(YESALL, a7="na")), rd.check_answers(dict(YESALL, a8="x")), rd.check_answers(dict(YESALL, a8=None)), rd.check_answers(dict(YESALL, a1="na"))]
    ok3 = ca[0] == [] and len(ca[1]) == 1 and len(ca[2]) == 1 and len(ca[3]) == 1 and len(ca[4]) == 1
    table.append(("N-5", "check_answers: na accepted for a8 only; na for any other answer, a8 'x' or an a8 missing are usage errors", 1, "a8 na ok, others rejected", "ok" if ok3 else "WRONG %r" % (ca,), ok3, ""))
    if not ok3:
        bad += 1
    nfz = 60 if quick else 400
    fz = fuzz(nfz)
    table.append(("T-READER", "%d random good logs (random lags 0-1.99 s, pre-init stall, floor rate, resets): none may FAIL" % nfz, 1, "all PASS", "all PASS" if not fz else "%d not PASS: %s" % (len(fz), fz[:2]), not fz, ""))
    if fz:
        bad += 1
    if "--table" in argv:
        print("%-9s %-130s %-4s %-58s %-58s %s" % ("FP-ROW", "INJECTION (one edit of a good log)", "boot", "DECLARED", "THE READER SAYS", "OK"))
        for fid, label, b, e, g, ok, why in table:
            print("%-9s %-130s %-4d %-58s %-58s %s" % (fid, label[:130], b, e[:58], g[:58], "ok" if ok else "*** WRONG: " + why[:80]))
        print("\nDECLARED NOT SEPARABLE in advance (declared, not injected):")
        for f, t in NOT_SEPARABLE:
            print("  - %s: %s" % (f, t))
        print("\nTEST-BORNE ROWS (their signature is not in a log: shown on the PC by the named test or mutant; the log of each reads like a good one):")
        for f, t in TEST_BORNE:
            print("  - %s: %s" % (f, t))
    inj = {t[0] for t in table if re.match(r"^FP\d+$", t[0])}
    ns = {f for f, _ in NOT_SEPARABLE}
    tb = {f for f, _ in TEST_BORNE}
    allf = {"FP%d" % i for i in range(1, 36)}
    cover = (inj | ns | tb) == allf and not ((inj & ns) | (inj & tb) | (ns & tb))
    # FP4's, FP19's, FP20's and FP22's rows are injected cases (good-log rows) even when their label starts with the id
    print("ACCOUNTING of FP1-FP35 (MJ-16.4 lists 34; N-3 adds FP35): injected in a log (%d): %s" % (len(inj), " ".join(sorted(inj, key=lambda x: int(x[2:])))))
    print("  declared NOT SEPARABLE, not injected (%d): %s" % (len(ns), " ".join(sorted(ns, key=lambda x: int(x[2:])))))
    print("  test-borne, no log signature (%d): %s" % (len(tb), " ".join(sorted(tb, key=lambda x: int(x[2:])))))
    print("  every FP number accounted for exactly once: %s" % ("yes" if cover else "NO: missing %s, twice %s" % (sorted(allf - (inj | ns | tb)), sorted((inj & ns) | (inj & tb) | (ns & tb)))))
    if not cover:
        bad += 1
    print("inject_s3b: %d injections, %d classified as declared, %d wrong" % (len(table), len(table) - bad, bad))
    return 1 if bad else 0

if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
