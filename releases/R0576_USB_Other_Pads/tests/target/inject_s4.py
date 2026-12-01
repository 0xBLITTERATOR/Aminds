#!/usr/bin/env python3
"""inject_s4.py - THE OWNER'S RULE 3 (2026-11-25), R0576's own (specs/usb_other_pads.md OP-15.1 T-READER, OP-18.4 FPA-FPR; AT-5): every foreseen failure of OP-18.4 that a log can show is
INJECTED on the PC into a good log of the sitting S4 and read_s4.py must classify it as the declared cause and no other; the failures a log cannot show are declared NOT SEPARABLE or TEST-BORNE
in advance, with the host test that shows each. Plus the false-FAIL guards (a STALLed and a skipped 3/0/0 interface, eight pads and a POOLFULL, a descriptor over 256 bytes, torn lines,
R-S3B-READER-TORN's rule at its edges, the receiver's replug) and R0574's own boot-1 injections RE-RUN through the new reader where they apply (R0574's reader cases themselves re-run unchanged
by R0574's own inject_s3b.py, through R0574's reader: the last row).

THE GOOD LOG IS SYNTHETIC: R0574's generator (releases/R0574_USB_Mouse_Joystick/tests/target/inject_s3b.py, loaded by path, not edited) builds boot 1 of S3b, and good4() changes it to R0576's
sheet: the banner (r0576-f, " usb-pad=on"), the receiver's REAL two descriptors (typed in T-RECV) with their PADCLS records after the dump (E15's order, OP-6.2), the Competition Pro unplugged and
replugged ONCE and attached at the end (step e), no mouse unplug, the receiver unplugged and replugged (step f: the keyboard's unmount and mount, two more walks), typing on the receiver while a
direction is held (step d), and the " px:" token on every status line from a model of what core 3 counts (the same lag as the line's snapshot). The formats are the printer's at ba0ae569
(usb_boot.c's PADCLS record and status token; tests/host/check_reader_fmt_pad.py feeds the REAL printer's output to the reader's parsers).

Usage: python3 -I -B inject_s4.py [--table] [--quick]      exit 0 iff every injection is classified as declared
"""
import importlib.util, os, random, re, sys, tempfile

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import read_s4 as R4

ROOT = R4.ROOT


def _load(name, rel):
    sp = importlib.util.spec_from_file_location(name, os.path.join(ROOT, rel))
    m = importlib.util.module_from_spec(sp)
    sys.dont_write_bytecode = True
    sp.loader.exec_module(m)
    return m


I = _load("inject_s3b_for_r0576", "releases/R0574_USB_Mouse_Joystick/tests/target/inject_s3b.py")   # R0574's generator and cases (a private instance)
rd = I.rd                                                                                           # R0574's reader as R0574's generator imported it (unpatched)

DF0, WB, GAME = I.DF0, I.WB, I.GAME
YES9 = {"q%d" % n: "si" for n in range(1, 10)}
HZ = 54000000                    # the fake dt's counter frequency for the synthetic records (the Pi 4's CNTFRQ_EL0 reading); the log states none: the reader reads the record's own us
PXK = R4.PXNAMES


class Skip(Exception):
    pass


def recv_lines(t_ms, slot, prefix_hid0=True, pad=None):
    """the receiver's enumeration records as the board prints them (logs/r0574_s3b_f.log's order) plus R0576's PADCLS after each dump; pad: {if: replacement PADCLS fields} for injections"""
    out = []
    if prefix_hid0:
        out.append("[USBH] hid t=%d slot=%d if=0 rdlen=59 rdsum=0x00000db3 #20" % (t_ms, slot))
    for ifn in (1, 2):
        b = bytes.fromhex(R4.RECV_HEX[ifn])
        out.append("[USBH] hid t=%d slot=%d if=%d rdlen=%d rdsum=0x%08x #21" % (t_ms + 1, slot, ifn, len(b), sum(b)))
        for k in range(0, len(b), 16):
            out.append("[USBH] rdesc t=%d slot=%d if=%d off=%d len=%d hex=%s #22" % (t_ms + 1, slot, ifn, k, len(b), b[k:k + 16].hex()))
        fields = (pad or {}).get(ifn, R4.RECV_LINE[ifn])
        tick = 162 if ifn == 1 else 54
        f = fields.split(" f=")[1]
        out.append("[USBH] padcls t=%d slot=%d if=%d %s dt=%d/%d f=%s #23" % (t_ms + 1, slot, ifn, fields.split(" f=")[0], tick, tick * 1000000 // HZ, f))
    out.append("[USBH] dev t=%d slot=%d id=3 addr=3 speed=fs root=1 route=0x00003 parent=0.3 vid=0x3151 pid=0x4011 bcd=0x0200 cls=0/0/0 mps0=64 cfg=1 len=84 #37" % (t_ms + 2, slot))
    out.append("[USBH] if t=%d slot=%d if=0 cls=3/1/1 ep=0x81 mps=8 bint=1 ival=3 ring=A ce=1 #38" % (t_ms + 2, slot))
    out.append("[USBH] if t=%d slot=%d if=1 cls=3/0/0 ep=0x82 mps=16 bint=1 ival=3 ring=B ce=1 #39" % (t_ms + 2, slot))
    out.append("[USBH] if t=%d slot=%d if=2 cls=3/0/0 ep=0x83 mps=8 bint=1 ival=3 ring=C ce=1 #40" % (t_ms + 2, slot))
    return out


class PXModel:
    def __init__(self):
        self.ev = []

    def add(self, t, **kw):
        self.ev.append((t, kw))

    def state(self, t):
        s = dict.fromkeys(PXK, 0)
        for et, kw in sorted(self.ev, key=lambda e: e[0]):
            if et > t:
                break
            for k, v in kw.items():
                if k == "dtmax":
                    s[k] = max(s[k], v)
                else:
                    s[k] += v
        return s


RECV_REPLUG = (205.0, 208.0)

# ---------------------------------------------------------------- blind_review_s4 (2026-12-01): core 0's REAL drain, core 3's epst batches, a capture cut mid-line
# core 0 prints core 3's ring records in ONE place, usb0_drain() just after each status line (guest.c:1409 -> usb0_after_status -> usb_boot.c:1515-1538): FIFO, whole records,
# at most USB0_DRAIN_RECS = 16 records and USB0_DRAIN_BYTES = 512 bytes a call (usb_boot.c:673-674; a record's cost is its text plus the '\n', usb0_format_rec's n, usb_boot.c:608-610)
DRAIN_RECS, DRAIN_BYTES = 16, 512
RING = re.compile(r"^\[USBH\] (?:up|up2|psi|addr|port|dev|if|hub|hid|gone|err|note|dead|ifx|epst|rdesc|padcls|unknown) t=\d+ ")    # usb0_format_rec's names (usb_boot.c:292-352)
STATUS = re.compile(r"^\[R0449 KS\] t=\d+s ")


def drain_flow(L):
    """every ring record re-flowed through core 0's drain: a record printed before status line n (produced in its window) is printed after it, at most 16 records and 512 bytes
    after each status line, in order; what is still queued when the log ends is NOT printed (the board was switched off with the drain behind)"""
    out, q = [], []
    for l in L:
        if RING.match(l):
            q.append(l)
            continue
        out.append(l)
        if STATUS.match(l):
            spent = n = 0
            while q and n < DRAIN_RECS and spent + len(q[0]) + 1 <= DRAIN_BYTES:
                spent += len(q[0]) + 1
                n += 1
                out.append(q.pop(0))
    return out


def epst_batch(t_s):
    """one of core 3's epst snapshots (usb_worker.c:254-256: at core 3's 60 s, 120 s, ... 600 s; one record per armed pipe, usb_enum.c:473-490), the form of logs/r0574_s3b_f.log"""
    ms = int(t_s * 1000)
    return [(t_s, "[USBH] epst t=%d slot=%d dci=%d st=1 enq=%d n=%d cc=%d deq=0x%08x #%d" % (ms, s, dci, 20 + k, 19 + k, 1, 0xb68000 + 0x8000 * k, 300 + k))
            for k, (s, dci) in enumerate(((0, 3), (1, 3), (2, 3), (2, 5), (2, 7), (3, 3)))]


def last_rec_status(L, n):
    """the index of the n-th status line (1-based) after the last ring record that is not an epst record"""
    r = max(i for i, l in enumerate(L) if RING.match(l) and not l.startswith("[USBH] epst "))
    return [i for i, l in enumerate(L) if i > r and STATUS.match(l)][n - 1]


def timeline4(opt):
    o = dict(opt)
    if any(k in o for k in ("mouse_unmount_drop", "mouse_noreplug")):
        raise Skip("the mouse unplug is not a step of R0576's sheet")
    if any(k in o for k in ("rdesc_defect", "rdesc_no_t")):
        raise Skip("R0574's dump options act on R0574's SYNTHETIC receiver dump, which R0576's log replaces with the real bytes; R0576's own dump defects are its rows DUMP")
    o["mouse_nounplug"] = True
    m, lines, end = I.timeline(1, o)
    # step e: the Competition Pro unplugged once and replugged; it stays attached (R0574's second unplug at 185 removed with its counter and the end of its report stream)
    lines = [x for x in lines if not (abs(x[0] - 185.0) < 1e-9 and (" hub=0.2 ev=disconnect" in x[1] or "gone t=185000 slot=3" in x[1]))]
    m.ev = [e for e in m.ev if not (e[0] == 185.0 and e[2] == {"pd_unmount": 1}) and not (e[0] == 185.0 and e[2] == {"pd_drop": 1})]
    m.rates = [(a, (10 ** 6 if b == 185.0 else b), k, p) for a, b, k, p in m.rates]
    # the receiver's real bytes and its PADCLS records (in place of R0574's synthetic dumps)
    rec_i = [n for n, x in enumerate(lines) if x[1].startswith(("[USBH] hid t=765 slot=2 ", "[USBH] hid t=767 slot=2 ", "[USBH] rdesc t=767 slot=2 ", "[USBH] rdesc slot=2 ",
                                                                  "[USBH] dev t=767 slot=2 ", "[USBH] if t=767 slot=2 "))]
    at = rec_i[0]
    lines = [x for n, x in enumerate(lines) if n not in rec_i]
    if not opt.get("no_recv"):
        for k, x in enumerate(recv_lines(765, 2, pad=opt.get("recv_pad"))):
            lines.insert(at + k, (0.767, x))
    px = PXModel()
    if not opt.get("no_recv"):
        px.add(0.767, walk=2, notjoy=2, dtmax=162)
    if opt.get("pd_other_extra"):
        m.add(1.4, "c", pd_other=opt["pd_other_extra"])
    if not opt.get("nopad") and not opt.get("pad_dead") and not opt.get("ptt_state2") and not opt.get("fp14") and not opt.get("ptt_bad"):
        px.add(1.5, mount=1)
        px.add(150.0, unmount=1)
        if not opt.get("pad_noreplug"):
            px.add(156.3, mount=1)
    # step d: typing on the receiver's keyboard while a direction is held (keyboard frames)
    m.add(140.0, "c", kb_rep=6, kb_edge=6, kb_fr=6)
    # step f: the receiver unplugged and replugged: the keyboard's unmount and mount, the two interfaces walked again (pd_other 2 more)
    if not opt.get("no_recv_replug") and not opt.get("no_recv"):
        u, r = RECV_REPLUG
        lines += [(u, "[USBH] port t=%d hub=0.3 ev=disconnect speed=- st=0x0100 ch=0x0001 #120" % int(u * 1000)),
                  (u, "[USBH] gone t=%d slot=2 reason=detach xfer=4000 #121" % int(u * 1000)),
                  (r - 0.1, "[USBH] port t=%d hub=0.3 ev=connect speed=- st=0x0101 ch=0x0001 #122" % int((r - 0.1) * 1000))]
        m.add(u, "c", kb_unmount=1, kb_fr=1)
        m.add(u, "set", present=False)
        if opt.get("recv_e18"):
            # blind_review_s4b F2: the receiver STAYS on the bus; its keyboard's SET_PROTOCOL(boot) STALLs at E18 (usb_enum.c:1578-1583: hid if=0 rd=skip and note what=kbdproto,
            # kb prot_stall and skip counted, the keyboard not mounted); if1 and if2 are asked and walked as always
            rs = int(r * 1000)
            rl = recv_lines(rs, 2)
            k = [i for i, x in enumerate(rl) if x.startswith("[USBH] dev ")][0]
            rl = rl[:k] + ["[USBH] hid t=%d slot=2 if=0 rd=skip #130" % (rs + 2), "[USBH] note t=%d what=kbdproto n=0 #131" % (rs + 2)] + rl[k:]
            lines += [(r, x) for x in rl]
            m.add(r + 0.3, "c", kb_prot_stall=1, kb_skip=1, pd_other=2)
            px.add(r, walk=2, notjoy=2, dtmax=162)
        elif opt.get("recv_drop2"):
            # blind_review_s4b F5: the receiver answers if1 (LEN, dump, PADCLS: one walk) and leaves during if2's request (rd=dropped; the enumeration abandoned, "gone"); before it comes
            # back, ANOTHER device (a two-interface vendor-class device, no HID interface) is enumerated into the freed slot 2; the receiver returns into slot 4, unasked (rd=skip)
            rs = int(r * 1000)
            rl = recv_lines(rs, 2)
            lines += [(r, x) for x in rl if x.startswith("[USBH] hid t=%d slot=2 if=0 " % rs) or " if=1 " in x and x.startswith(("[USBH] hid", "[USBH] rdesc", "[USBH] padcls"))]
            lines += [(r, "[USBH] hid t=%d slot=2 if=2 rd=dropped cc=4 #124" % (rs + 2)), (r, "[USBH] port t=%d hub=0.3 ev=disconnect speed=- st=0x0100 ch=0x0001 #125" % (rs + 2)),
                      (r, "[USBH] gone t=%d slot=2 reason=detach xfer=0 #126" % (rs + 3)),
                      (r + 0.5, "[USBH] port t=%d hub=0.4 ev=connect speed=- st=0x0101 ch=0x0001 #140" % (rs + 500)),
                      (r + 0.6, "[USBH] dev t=%d slot=2 id=6 addr=6 speed=hs root=1 route=0x00004 parent=0.4 vid=0x1209 pid=0x0002 bcd=0x0100 cls=0/0/0 mps0=64 cfg=1 len=46 #141" % (rs + 600)),
                      (r + 0.6, "[USBH] if t=%d slot=2 if=0 cls=255/0/0 ep=0x81 mps=512 bint=0 ival=0 ring=A ce=1 #142" % (rs + 600)),
                      (r + 0.6, "[USBH] if t=%d slot=2 if=1 cls=255/0/0 ep=0x82 mps=512 bint=0 ival=0 ring=B ce=1 #143" % (rs + 600)),
                      (r + 1.0, "[USBH] port t=%d hub=0.3 ev=connect speed=- st=0x0101 ch=0x0001 #127" % (rs + 1000))]
            lines += [(r + 1.3, "[USBH] hid t=%d slot=4 if=%d rd=skip #%d" % (rs + 1300, k, 128 + k)) for k in range(3)]
            lines += [(r + 1.3, x.replace("t=%d slot=2 " % (rs + 2), "t=%d slot=4 " % (rs + 1302), 1)) for x in recv_lines(rs, 2)[-4:]]
            m.add(r + 1.6, "c", pd_other=2)
            px.add(r, walk=1, notjoy=1, dtmax=162)
        elif opt.get("recv_drop"):
            # blind_review_s4 MINOR-1: the receiver leaves the bus DURING its if1 descriptor request (rd=dropped, usb_enum.c:1488-1493: the enumeration abandoned, the vid:pid on the
            # learned list), comes back and is enumerated WITHOUT any request: every HID interface rd=skip (usb_enum.c:1098-1101), the keyboard not mounted (:1120); no walk, no PADCLS
            rs = int(r * 1000)
            lines += [(r, "[USBH] hid t=%d slot=2 if=0 rdlen=59 rdsum=0x00000db3 #123" % rs), (r, "[USBH] hid t=%d slot=2 if=1 rd=dropped cc=4 #124" % (rs + 1)),
                      (r, "[USBH] port t=%d hub=0.3 ev=disconnect speed=- st=0x0100 ch=0x0001 #125" % (rs + 1)), (r, "[USBH] gone t=%d slot=2 reason=detach xfer=0 #126" % (rs + 2)),
                      (r + 1, "[USBH] port t=%d hub=0.3 ev=connect speed=- st=0x0101 ch=0x0001 #127" % (rs + 1000))]
            lines += [(r + 1.3, "[USBH] hid t=%d slot=2 if=%d rd=skip #%d" % (rs + 1300, k, 128 + k)) for k in range(3)]
            lines += [(r + 1.3, x.replace("t=%d " % (rs + 2), "t=%d " % (rs + 1302), 1)) for x in recv_lines(rs, 2)[-4:]]
            m.add(r + 1.6, "c", pd_other=2)
        else:
            lines += [(r, x) for x in recv_lines(int(r * 1000), opt.get("recv_slot", 2), pad=opt.get("recv_pad2"))]
            m.add(r + 0.3, "c", kb_mount=1, kb_idle_ok=1, kb_prot_ok=1, kb_led_sent=1, kb_led_ok=1, kb_fr=1, pd_other=2)
            m.add(r + 0.5, "set", present=True)
            px.add(r, walk=2, notjoy=2, dtmax=162)
    for t in opt.get("epst", ()):
        lines += epst_batch(t)
    for t, kw in opt.get("px_adj", []):
        px.add(t, **kw)
    for t, x in opt.get("extra_lines", []):
        lines.append((t, x))
    return m, lines, end, px


def px_token(s):
    return " px: walk=%d drv=%d notjoy=%d struct=%d other=%d full=%d mnt=%d/%d rid=%d or=%d defer=%d flush=%d coll=%d dtmax=%d prj=%d mfull=%d" % tuple(s[k] for k in PXK)


def good4(**opt):
    """a good log of the sitting S4 (one boot); the options of R0574's good() apply, plus R0576's (no_recv, no_recv_replug, recv_pad, recv_pad2, px_adj, extra_lines, px_torn, px_absent)
    and blind_review_s4's (drain: core 0's real drain; epst: core 3's epst batches at these times; recv_slot: the slot of the step-f enumeration; recv_drop: the receiver leaves during its
    descriptor request at step f; post: an edit of the printed log)"""
    if opt.get("warp"):
        end_ = opt.get("end") or 230
        ratio, real, acc = {}, {}, 0.0
        off = opt.get("true_below", 0.0)
        for t in range(5, end_ + 1, 5):
            ratio[t] = opt["warp"](t); acc += 500.0 / (ratio[t] - off); real[t] = acc
        opt = dict(opt, ratio=ratio, real_of=real)
    m, lines, end, px = timeline4(opt)
    L = ["", "=== Aminds IMAGE: %s [%s] ===" % (R4.NAME, (I.CFG % ("", DF0)).replace(" usb-ptr=on", " usb-ptr=on usb-pad=on")), "=== Aminds R0374 - Target Configuration ===",
         "[R0463] sd: fw=0x7 clk=1", "[R0463] sd: init ok base=100000000Hz mbox=1 id=400000Hz data=25000000Hz ver=2 ocr=0x1 rca=0x2 us=900", "[R0463] sd: inserted df0 generation=1",
         "[R0463] storage: loaded %s bytes=901120 clusters=1760 sectors=1760 stop=700000us sha256=%s" % (DF0, "cd" * 32), "[R0449 KS] ROM sha256 ...",
         "[USBH] > B8 start", "[USBH] boot start=1 t_us=1234567"]
    ts = list(range(5, end + 1, 5))
    out, k = [], 0
    pend = sorted(lines, key=lambda e: e[0])
    for n, t in enumerate(ts):
        while k < len(pend) and pend[k][0] <= t:
            out.append(pend[k][1]); k += 1
        line = I.status_line(1, t, m, opt, n)
        tt = opt["real_of"][t] if opt.get("real_of") else t
        lag = opt["lagf"](n) if opt.get("lagf") else opt.get("lag", I.LAGS[n % len(I.LAGS)])
        if opt.get("torn", {}).get(t) or opt.get("px_torn", {}).get(t):
            tok = " px: -"
            if opt.get("px_torn", {}).get(t) and not opt.get("torn", {}).get(t):
                line = rd.KB.sub(" kb: - ", line, count=0) if False else line   # a px-only tear is not a printer form: the whole snapshot tears together (usb0_kbok)
                line = re.sub(r" kb: rep=.*? pd: rep=\S+ chg=\S+ lost=\S+ drop=\S+ hold=\S+ mnt=\S+ unsup=\S+ named=\S+ other=\S+ map=\d+", " kb: - pt: - pd: -", line)
        else:
            tok = px_token(px.state(max(0.0, tt - lag)))
        if opt.get("px_absent"):
            tok = ""
        mm = re.search(r" pd: (?:-|rep=\d+ chg=\d+ lost=\d+ drop=\d+ hold=\d+ mnt=\d+/\d+ unsup=\d+ named=\d+ other=\d+ map=\d+)", line)
        line = line[:mm.end()] + tok + line[mm.end():]
        out.append(line)
    out += [x for _, x in pend[k:]]
    L += out
    if opt.get("edit"):
        L = opt["edit"](L)
    L = I.with_resets(L, opt.get("resets", I.DEFAULT_RESETS))
    if opt.get("drain"):
        L = drain_flow(L)           # blind_review_s4: the records as core 0's drain prints them
    if opt.get("post"):
        L = opt["post"](L)          # an edit of the printed log (after the drain)
    return L


def classify4(L, ans=None, **kw):
    """kw: img, cfg (the files he booted); eol (the line end, the board's capture writes '\\r\\n'); noeol (the LAST line written without its line end: a capture cut mid-line,
    blind_review_s4 BLOCKER-2); tail (bytes written after everything, e.g. a lone '\\r')"""
    d = tempfile.mkdtemp(prefix="s4_inj.", dir=os.environ.get("TMPDIR"))
    p = os.path.join(d, R4.LOGNAME)
    eol = kw.get("eol", "\n")
    body = eol.join(L) + ("" if kw.get("noeol") else eol)
    open(p, "wb").write(body.encode("latin-1") + kw.get("tail", b""))
    a = {"name": R4.NAME, "df0": DF0, "wb_disk": WB, "game_disk": GAME, "ans": {k: R4.norm(v) for k, v in dict(YES9 if ans is None else ans).items()}, "img": kw.get("img"), "cfg": kw.get("cfg")}
    try:
        v, rows, hk, info = R4.read_boot4(p, a)
    finally:
        for f in os.listdir(d):
            os.unlink(os.path.join(d, f))
        os.rmdir(d)
    causes = {r.split()[1].rstrip(":") for r in rows if r.startswith("FAIL-ROW ")}
    return {"st": v["st"], "cause": v["cause"], "why": v["why"], "causes": causes, "rows": rows, "hk": {k: x[0] for k, x in hk.items()}, "info": info}


def Q(**kw):
    a = dict(YES9); a.update(kw); return a


def _st(l, fn, t0=0, t1=10 ** 9):
    return I._st(l, fn, t0, t1)


def pxw(name, delta, t0=0):
    """one px word (by its token name in the px block, which follows ' px:') moved by delta from t0 on"""
    def ed(L):
        def f(x):
            i = x.find(" px: ")
            if i < 0:
                return x
            head, tail = x[:i], x[i:]
            if name == "mnt_m":
                tail = re.sub(r" mnt=(\d+)/", lambda m: " mnt=%d/" % (int(m.group(1)) + delta), tail, count=1)
            elif name == "mnt_u":
                tail = re.sub(r" mnt=(\d+)/(\d+)", lambda m: " mnt=%s/%d" % (m.group(1), int(m.group(2)) + delta), tail, count=1)
            else:
                tail = re.sub(r" %s=(\d+)" % name, lambda m: " %s=%d" % (name, int(m.group(1)) + delta), tail, count=1)
            return head + tail
        return [_st(l, f, t0) for l in L]
    return ed


def seq(*eds):
    def ed(L):
        for e in eds:
            L = e(L)
        return L
    return ed


def padcls_edit(old, new, nth=0):
    def ed(L):
        k = [i for i, l in enumerate(L) if l.startswith("[USBH] padcls ")][nth]
        assert old in L[k], (old, L[k])
        L = list(L); L[k] = L[k].replace(old, new, 1)
        return L
    return ed


# ---------------------------------------------------------------- the cases
def cases():
    C = []

    def case(fid, label, build, **exp):
        C.append((fid, label, build, exp))
    G = dict(HP1="CONFIRMED", HP2="CONFIRMED", HP3="CONFIRMED", HP4="CONFIRMED", HP5="CONFIRMED", HP6="CONFIRMED", HP7="CONFIRMED", HP8="INFORMATION", HP9="NOT-REACHED")
    case("G", "a good log of the sitting (his nine answers si): PASS, every hypothesis as the sheet expects", lambda: (good4(), Q()), st="PASS", hk=G,
         rows=["PADCLS 4 record(s)", "TORN 0 of"])
    # ---- the foreseen failures of OP-18.4 that a log can show
    case("FPB", "px_rid 1 with no interface driven (a report of a foreign ID reached a pad pipe): FAIL PX-RID", lambda: (good4(edit=pxw("rid", 1, 100)), Q()), st="FAIL", causes={"PX-RID"})
    case("FPD", "px_flush above px_defer (a dirty word set without its episode, C-5's broken IPX5): FAIL IPX5", lambda: (good4(edit=pxw("flush", 1, 100)), Q()), st="FAIL", causes={"IPX5"})
    case("FPE", "a SEQ gap (a word sent without room): kbd_seq_gaps 1: FAIL IP4", lambda: (good4(seq_gaps=1), Q()), st="FAIL", causes={"IP4"})
    case("FPH", "a refused interface sending DEV_STATUS 0x06: pd_unsup 1: FAIL PAD-UNSUP (R0574's row)", lambda: (good4(edit=lambda L: [_st(l, lambda x: x.replace(" unsup=0 ", " unsup=1 ", 1), 100) for l in L]), Q()),
         st="FAIL", causes={"PAD-UNSUP", "IP1"})
    case("FPI", "dt off the scale: a PADCLS record of 2,500 us: FAIL PADCLS-DT", lambda: (good4(edit=padcls_edit("dt=162/3 ", "dt=135000/2500 ")), Q()), st="FAIL", causes={"PADCLS-DT"})
    case("FPI", "dt at exactly 2,000 us: PASS (the edge)", lambda: (good4(edit=padcls_edit("dt=162/3 ", "dt=108000/2000 ")), Q()), st="PASS")
    case("FPJ", "the prediction row wrong: the receiver's if2 line reads verdict=struct on the board: FAIL RECV-LINE and PADCLS-PRED", lambda: (good4(edit=padcls_edit("verdict=notjoy app=ffff:2", "verdict=struct app=ffff:2", 1)), Q()),
         st="FAIL", causes={"RECV-LINE", "PADCLS-PRED", "PX-VERDICTS"})
    case("FPJ", "the receiver's if1 line with the wrong app (1:5): FAIL RECV-LINE and PADCLS-PRED", lambda: (good4(edit=padcls_edit("app=c:1", "app=1:5", 0)), Q()), st="FAIL", causes={"RECV-LINE", "PADCLS-PRED"})
    case("FPJ", "the receiver's bytes differ from those typed in T-RECV (one byte of if2's dump changed and its rdsum with it): FAIL RECV-IDENTITY (not a new prediction)",
         lambda: (good4(edit=lambda L: [l.replace("hex=06ffff0902a10109021580257f954075", "hex=06ffff0902a10109021580257f954076").replace("rdlen=20 rdsum=0x000006ba", "rdlen=20 rdsum=0x000006bb") if " slot=2 " in l and "t=766" in l else l for l in L]), Q()),
         st="FAIL", causes={"RECV-IDENTITY"})
    def dump_edit(fn):
        def ed(L):
            idx = [i for i, l in enumerate(L) if l.startswith("[USBH] rdesc t=766 slot=2 if=1 ")]
            return fn(list(L), idx)
        return ed
    case("DUMP", "the receiver's dump: a chunk off by one (record 2 shifted: the sum identity of MJ-9.2, per dump): FAIL DUMP and RECV-IDENTITY",
         lambda: (good4(edit=dump_edit(lambda L, ix: L[:ix[1]] + [L[ix[1]].replace("hex=3c03950175108100c005010980a10185", "hex=03950175108100c005010980a1018502")] + L[ix[1] + 1:])), Q()),
         st="FAIL", causes={"DUMP", "RECV-IDENTITY"})
    case("DUMP", "the receiver's dump: a record missing (11 of 12): FAIL DUMP and RECV-IDENTITY", lambda: (good4(edit=dump_edit(lambda L, ix: L[:ix[5]] + L[ix[5] + 1:])), Q()), st="FAIL", causes={"DUMP", "RECV-IDENTITY"})
    case("DUMP", "the receiver's dump: a 13th record (the bound): FAIL DUMP and RECV-IDENTITY", lambda: (good4(edit=dump_edit(lambda L, ix: L[:ix[-1] + 1] + ["[USBH] rdesc t=766 slot=2 if=1 off=192 len=177 hex=00 #99"] + L[ix[-1] + 1:])), Q()),
         st="FAIL", causes={"DUMP", "RECV-IDENTITY"})
    case("DUMP", "the receiver dumped TWICE (step f) with both dumps whole: R0574's identity read per dump: PASS (the good log)", lambda: (good4(), Q()), st="PASS")
    case("FPK", "the named device asked (rd=named missing, a LEN record of the Competition Pro at its first enumeration; the edit adds no PADCLS record and no px count): FAIL NAMED-NOT-TAKEN "
         "(blind_review_s4 MAJOR-1: the LEN record is the named device's, whose dev record follows it, so it is not an expected walk; at 7b35eb06 it was counted, attributed to no device)",
         lambda: (good4(edit=lambda L: [l.replace("[USBH] hid t=1260 slot=3 if=0 rd=named #30", "[USBH] hid t=1260 slot=3 if=0 rdlen=123 rdsum=0x00001cb7 #30") for l in L]), Q()),
         st="FAIL", causes={"NAMED-NOT-TAKEN"})
    case("FPK", "the named device asked and walked AS THE BOARD WOULD COUNT IT (its LEN record, and px_walk and px_drv one more; blind_review_s4 MAJOR-1: the LEN record is the named "
         "device's, whose dev record follows it, so the expected count stays 4): FAIL NAMED-NOT-TAKEN, PX-WALK and PX-VERDICTS",
         lambda: (good4(px_adj=[(1.3, {"walk": 1, "drv": 1})], edit=lambda L: [l.replace("[USBH] hid t=1260 slot=3 if=0 rd=named #30", "[USBH] hid t=1260 slot=3 if=0 rdlen=123 rdsum=0x00001cb7 #30") for l in L]), Q()),
         st="FAIL", causes={"NAMED-NOT-TAKEN", "PX-WALK", "PX-VERDICTS"})
    case("FPL", "a PADCLS record counted on the wrong verdict (px_drv 1 and px_notjoy 1 for two notjoy records; IPX1 still holds): FAIL PX-VERDICTS",
         lambda: (good4(px_adj=[(0.8, {"drv": 1, "notjoy": -1})]), Q()), st="FAIL", causes={"PX-VERDICTS"})
    case("FPL", "a walk counted without a verdict (px_walk 1 more, no verdict counter): FAIL IPX1, PX-WALK", lambda: (good4(px_adj=[(0.8, {"walk": 1})]), Q()), st="FAIL", causes={"IPX1", "PX-WALK"})
    case("FPM", "px_walk counting the named device (or a STALLed interface): px_walk and px_notjoy one more than the LEN records: FAIL PX-WALK, PX-VERDICTS",
         lambda: (good4(px_adj=[(1.6, {"walk": 1, "notjoy": 1})]), Q()), st="FAIL", causes={"PX-WALK", "PX-VERDICTS"})
    case("FPM", "a PADCLS record missing (the receiver's if2 at the replug): FAIL PADCLS-COUNT and RECV-RECORDS", lambda: (good4(edit=lambda L: [l for l in L if not l.startswith("[USBH] padcls t=208001 slot=2 if=2")]), Q()),
         st="FAIL", causes={"PADCLS-COUNT", "RECV-RECORDS", "PX-VERDICTS"})
    # ---- the other rows of OP-11.4, OP-11.5, OP-18.3
    case("IPX2", "px_mount - px_unmount = 9 (a snapshot edit): FAIL IPX2 (and PX-MOUNT at the end)", lambda: (good4(edit=pxw("mnt_m", 8, 100)), Q()), st="FAIL", causes={"IPX2", "PX-MOUNT"})
    case("IPX3", "pd_chg above pd_rep + px_flush + px_unmount on one line (an edit of pd_chg alone also breaks the wire's byte identity IP1, as it must): FAIL IPX3 and IP1, NOT R0574's IP7 (replaced)",
         lambda: (good4(edit=lambda L: [_st(l, lambda x: re.sub(r" pd: rep=(\d+) chg=(\d+)", lambda m: " pd: rep=%s chg=%d" % (m.group(1), int(m.group(1)) + 9), x, count=1), 120, 125) for l in L]), Q()),
         st="FAIL", causes={"IPX3", "IP1"})
    case("IPX3", "pd_chg = pd_rep + 1 with px_flush 1 and px_defer 1 (a flush frame with no fed report): IPX3 holds and R0574's IP7 does NOT fire; only IP1 of the edit itself",
         lambda: (good4(px_adj=[(100.0, {"flush": 1, "defer": 1})], edit=lambda L: [_st(l, lambda x: re.sub(r" pd: rep=(\d+) chg=(\d+)", lambda m: " pd: rep=%s chg=%d" % (m.group(1), int(m.group(1)) + 1), x, count=1), 120, 125) for l in L]), Q()),
         st="FAIL", causes={"IP1"})
    case("IPX4", "px_or above pd_chg: FAIL IPX4", lambda: (good4(edit=pxw("or", 10 ** 6, 100)), Q()), st="FAIL", causes={"IPX4"})
    case("PX-MOUNT", "the Competition Pro not attached at the end (px_unmount one more: an extra unmount counted): FAIL PX-MOUNT", lambda: (good4(px_adj=[(170.0, {"unmount": 1})]), Q()), st="FAIL", causes={"PX-MOUNT"})
    case("PD-LOST", "pd_lost 1 under the option (a pad report discarded for room): FAIL PD-LOST", lambda: (good4(edit=lambda L: [_st(l, lambda x: re.sub(r" pd: (rep=\d+ chg=\d+) lost=0", r" pd: \1 lost=1", x, count=1), 100) for l in L]), Q()),
         st="FAIL", causes={"PD-LOST"})
    case("NO-PX", "the printer omits ' px:' on every line: FAIL NO-PX (the identities cannot be read)", lambda: (good4(px_absent=1), Q()), st="FAIL", causes={"NO-PX", "TORN-DENSE"})
    case("PADCLS-FORMAT", "a padcls line not in the printer's form (dt without its microseconds): FAIL PADCLS-FORMAT and PADCLS-COUNT", lambda: (good4(edit=padcls_edit("dt=162/3 ", "dt=162 ")), Q()),
         st="FAIL", causes={"PADCLS-FORMAT", "PADCLS-COUNT", "RECV-RECORDS", "PX-VERDICTS"})
    case("PADCLS-NO-DUMP", "a PADCLS record with no dump before it: FAIL PADCLS-NO-DUMP (and the count)", lambda: (good4(extra_lines=[(100.0, "[USBH] padcls t=99000 slot=5 if=0 coll=0/0 verdict=notjoy app=1:2 rid=0 cand=0 extra=0 len=50/0 mps=8 dt=54/1 f=0x00 #77")]), Q()),
         st="FAIL", causes={"PADCLS-NO-DUMP", "PADCLS-COUNT", "PX-VERDICTS"})
    # ---- the false-FAIL guards (T-READER, C-11)
    stall_dev = [(120.0, "[USBH] port t=119900 hub=0.4 ev=connect speed=- st=0x0101 ch=0x0001 #130"),
                 (120.0, "[USBH] hid t=120000 slot=4 if=0 rd=stall cc=6 #131"), (120.0, "[USBH] hid t=120000 slot=4 if=1 rd=skip #132"),
                 (120.0, "[USBH] dev t=120000 slot=4 id=5 addr=5 speed=fs root=1 route=0x00004 parent=0.4 vid=0x1209 pid=0x0576 bcd=0x0100 cls=0/0/0 mps0=64 cfg=1 len=41 #133"),
                 (120.0, "[USBH] if t=120000 slot=4 if=0 cls=3/0/0 ep=0x81 mps=8 bint=8 ival=6 ring=A ce=1 #134"), (120.0, "[USBH] if t=120000 slot=4 if=1 cls=3/0/0 ep=0x82 mps=8 bint=8 ival=6 ring=B ce=1 #135")]
    case("C-11a", "a healthy log with a STALLed and a skipped class 3/0/0 interface (no LEN record, no walk): PASS", lambda: (good4(extra_lines=stall_dev), Q()), st="PASS")
    big = bytes.fromhex("05010905a101") + bytes.fromhex("050609007508950181 02".replace(" ", "")) * 28 + b"\xC0"
    bl = [(130.0, "[USBH] port t=129900 hub=0.4 ev=connect speed=- st=0x0101 ch=0x0001 #140"), (130.0, "[USBH] hid t=130000 slot=4 if=0 rdlen=%d rdsum=0x%08x #141" % (len(big), sum(big)))]
    bl += [(130.0, "[USBH] rdesc t=130000 slot=4 if=0 off=%d len=%d hex=%s #142" % (k, len(big), big[k:k + 16].hex())) for k in range(0, 256, 16)]
    bl += [(130.0, "[USBH] padcls t=130000 slot=4 if=0 coll=0/1 verdict=struct app=1:5 rid=0 cand=1 extra=0 len=%d/0 mps=8 dt=540/10 f=0x00 #143" % len(big)),
           (130.0, "[USBH] dev t=130001 slot=4 id=5 addr=5 speed=fs root=1 route=0x00004 parent=0.4 vid=0x1209 pid=0x0577 bcd=0x0100 cls=0/0/0 mps0=64 cfg=1 len=41 #144"),
           (130.0, "[USBH] if t=130001 slot=4 if=0 cls=3/0/0 ep=0x81 mps=8 bint=8 ival=6 ring=A ce=1 #145")]
    case("C-11d", "a descriptor over 256 bytes (300): its verdict is INFORMATION 'not checkable from the log', the boot PASS", lambda: (good4(extra_lines=bl, px_adj=[(130.0, {"walk": 1, "struct": 1})]), Q()),
         st="PASS", info=["NOT CHECKABLE FROM THE LOG"])
    pads = [(131.0, "[USBH] port t=130900 hub=0.4 ev=connect speed=- st=0x0101 ch=0x0001 #149")]
    for k in range(8):
        pads += [(131.0 + k * 0.01, x) for x in gp_lines(131000 + 10 * k, 4 + k, "driven" if k < 7 else "poolfull")]
    case("N-11", "seven generic pads driven beside the Competition Pro (eight pads: the pool full), an eighth POOLFULL, a further pad refused at mount (px_mfull 1), all unplugged later: IPX1, IPX2 hold, POOLFULL INFORMATION, PASS",
         lambda: (good4(extra_lines=pads, pd_other_extra=0, px_adj=[(131.2, {"walk": 8, "drv": 7, "full": 1, "mount": 7, "mfull": 1}), (170.0, {"unmount": 7})]), Q()), st="PASS", info=["POOLFULL", "DRIVEN"])
    case("TORN", "one torn status line (kb: - pt: - pd: - px: -): read as skipped, PASS; the count printed", lambda: (good4(torn={60: 1}), Q()), st="PASS", rows=["TORN 1 of"])
    case("TORN", "two consecutive torn lines: PASS (the run rule is three)", lambda: (good4(torn={60: 1, 65: 1}), Q()), st="PASS", rows=["TORN 2 of"])
    case("TORN", "three consecutive torn lines: FAIL TORN-DENSE (R-S3B-READER-TORN)", lambda: (good4(torn={60: 1, 65: 1, 70: 1}), Q()), st="FAIL", causes={"TORN-DENSE"})
    case("TORN", "the last status line torn: FAIL TORN-DENSE (the end state would be stale)", lambda: (good4(torn={230: 1}), Q()), st="FAIL", causes={"TORN-DENSE"})
    case("TORN", "every other line torn (more than 10 percent): FAIL TORN-DENSE", lambda: (good4(torn={t: 1 for t in range(10, 226, 10)}), Q()), st="FAIL", causes={"TORN-DENSE"})
    case("TORN", "4 lines torn of 46, spread (8.7 percent, no run): PASS", lambda: (good4(torn={30: 1, 80: 1, 130: 1, 180: 1}), Q()), st="PASS", rows=["TORN 4 of"])
    case("POOLFULL", "a POOLFULL record of a checkable descriptor whose prediction is DRIVEN: INFORMATION, not a FAIL",
         lambda: (good4(extra_lines=[(132.0, "[USBH] port t=131900 hub=0.4 ev=connect speed=- st=0x0101 ch=0x0001 #160")] + [(132.0, x) for x in gp_lines(132000, 6, "poolfull")],
                        px_adj=[(132.0, {"walk": 1, "full": 1})]), Q()), st="PASS", info=["POOLFULL"])
    case("DRIVEN", "a generic pad DRIVEN on the board (not expected by the sheet): its line equals the prediction: INFORMATION; px_mount - px_unmount 2 at the end: FAIL PX-MOUNT (OP-18.3)",
         lambda: (good4(extra_lines=[(132.0, "[USBH] port t=131900 hub=0.4 ev=connect speed=- st=0x0101 ch=0x0001 #160")] + [(132.0, x) for x in gp_lines(132000, 6, "driven")],
                        px_adj=[(132.0, {"walk": 1, "drv": 1, "mount": 1})]), Q()), st="FAIL", causes={"PX-MOUNT"}, info=["DRIVEN"])
    case("HP7", "step f not done (the receiver never replugged): INVALID RECV-NOT-REPLUGGED", lambda: (good4(no_recv_replug=1), Q()), st="INVALID", cause="RECV-NOT-REPLUGGED")
    case("HP6", "step e not done (the Competition Pro never unplugged or replugged; pd_mount 1): FAIL PAD-NOT-ATTACHED (R0574's row: the replug is a step) and PX-MOUNT",
         lambda: (good4(pad_noreplug=1), Q()), st="FAIL", causes={"PAD-NOT-ATTACHED", "PX-MOUNT"})
    case("WRONG-IMAGE", "the banner lacks ' usb-pad=on' (R0574's candidate booted): INVALID WRONG-IMAGE", lambda: (I.sub(good4(), " usb-pad=on", ""), Q()), st="INVALID", cause="WRONG-IMAGE")
    case("WRONG-IMAGE", "the banner names R0574's image: INVALID WRONG-IMAGE", lambda: (I.sub(good4(), "IMAGE: r0576-f", "IMAGE: r0574-s3b-f"), Q()), st="INVALID", cause="WRONG-IMAGE")
    case("WRONG-SHA", "the kernel file he booted is not the delivered one (--img): INVALID WRONG-SHA", lambda: (good4(), Q()), st="INVALID", cause="WRONG-SHA", img=True)
    case("Q1", "his q1 no (the joystick not plugged before power): INVALID NOT-COLD; the Competition Pro's rows denied", lambda: (good4(), Q(q1="no")), st="INVALID", cause="NOT-COLD")
    case("Q5", "his q5 no (the title did not start): INVALID NO-GAME", lambda: (good4(), Q(q5="no")), st="INVALID", cause="NO-GAME")
    case("Q6", "his q6 no with a healthy log: FAIL ANSWER-JOYSTICK, HP3 REFUTED", lambda: (good4(), Q(q6="no")), st="FAIL", cause="ANSWER-JOYSTICK", hk={"HP3": "REFUTED"})
    case("Q7", "his q7 no (the direction changed while typing: a take-over, OP-12.4): FAIL ANSWER-PRESA", lambda: (good4(), Q(q7="no")), st="FAIL", cause="ANSWER-PRESA")
    case("Q8", "his q8 no (a direction stayed pressed after the unplug): FAIL ANSWER-JOY-STACCO, HP6 REFUTED", lambda: (good4(), Q(q8="no")), st="FAIL", cause="ANSWER-JOY-STACCO", hk={"HP6": "REFUTED"})
    case("Q9", "his q9 no (the keyboard dead after the receiver's replug): FAIL ANSWER-RICEVITORE, HP7 REFUTED", lambda: (good4(), Q(q9="no")), st="FAIL", cause="ANSWER-RICEVITORE", hk={"HP7": "REFUTED"})
    case("ORDER", "a FAIL in the log wins over the INVALID of a step not done (FATAL and no receiver replug): FAIL FATAL", lambda: (good4(no_recv_replug=1, edit=lambda L: L[:30] + ["[FATAL] x"] + L[30:]), Q()),
         st="FAIL", causes={"FATAL"})
    case("ORDER", "an INVALID wins over a no of his (no receiver replug and q7 no): INVALID RECV-NOT-REPLUGGED", lambda: (good4(no_recv_replug=1), Q(q7="no")), st="INVALID", cause="RECV-NOT-REPLUGGED")
    case("N-5", "ratio 80..129 over the boot: the pair rules read the TRUE interval (no IP7b/IP8 FAIL); rule L FAILs on a ratio other than 100 before the menu, R0574's rule L as written",
         lambda: (good4(warp=I.warp_ratio, lead={}), Q()), st="FAIL", causes={"RULE-L"})
    case("N-5", "a status line missing (t=50): INVALID STATUS-GAP", lambda: (good4(edit=lambda L: [l for l in L if not l.startswith("[R0449 KS] t=50s ")]), Q()), st="INVALID", cause="STATUS-GAP")
    case("N-5", "a status line missing (t=50) AND px_or above pd_chg: FAIL IPX4, not INVALID", lambda: (good4(edit=seq(pxw("or", 10 ** 6, 100), lambda L: [l for l in L if not l.startswith("[R0449 KS] t=50s ")])), Q()),
         st="FAIL", causes={"IPX4"})
    case("N-5", "ratio=0 at model t=50 (after the first reset, not the first line of its segment): INVALID STATUS-RATIO", lambda: (good4(ratio={50: 0}), Q()), st="INVALID", cause="STATUS-RATIO")
    # ---- blind_review_s4 (2026-12-01). BLOCKER-1: the log behind core 3's counters. Every log below is re-flowed through core 0's REAL drain (drain_flow: 16 records and 512 bytes after
    # each status line); "ends at N" is the last status line's model time (the receiver's step f at 205-208)
    EP = (60, 120, 180, 240, 300, 328)
    case("DRAIN", "the real drain, two minutes after step f, core 3's epst batches at 60..300 s and one at 328 s printed AFTER the last status line (epst is core 3's timer, not the drain's "
         "backlog: never 'the last record'): PASS", lambda: (good4(drain=1, end=330, epst=EP), Q()), st="PASS", rows=["DRAIN idle"])
    case("DRAIN", "the real drain, the log ends at 215 (the receiver's if1 dump half printed): INVALID LOG-NOT-DRAINED, not FAIL DUMP / PADCLS-COUNT / PX-WALK / PX-VERDICTS (each printed NOT-JUDGED)",
         lambda: (good4(drain=1, end=215), Q()), st="INVALID", cause="LOG-NOT-DRAINED", rows=["NOT-JUDGED DUMP", "NOT-JUDGED PADCLS-COUNT", "NOT-JUDGED PX-WALK", "NOT-JUDGED PX-VERDICTS"])
    case("DRAIN", "the real drain, the log ends at 220 (if2's LEN record and dump not printed; px_walk 4 on the snapshot): INVALID LOG-NOT-DRAINED, not FAIL PX-WALK / PX-VERDICTS",
         lambda: (good4(drain=1, end=220), Q()), st="INVALID", cause="LOG-NOT-DRAINED", rows=["NOT-JUDGED PX-WALK"])
    case("DRAIN", "the real drain behind an epst batch at 204 s, the log ends at 220 (if1's PADCLS record not printed): INVALID LOG-NOT-DRAINED, not FAIL PADCLS-COUNT",
         lambda: (good4(drain=1, end=220, epst=(204,)), Q()), st="INVALID", cause="LOG-NOT-DRAINED", rows=["NOT-JUDGED PADCLS-COUNT"])
    case("DRAIN", "the real drain behind an epst batch at 204 s, the log ends at 225 (both PADCLS records printed, the receiver's dev record not): INVALID LOG-NOT-DRAINED, not RECV-NOT-REPLUGGED",
         lambda: (good4(drain=1, end=225, epst=(204,)), Q()), st="INVALID", cause="LOG-NOT-DRAINED")
    case("DRAIN", "the real drain, the log ends at 230 and its last drain printed the step-f records' tail (every record printed, but no EMPTY drain seen: idle not shown): INVALID LOG-NOT-DRAINED",
         lambda: (good4(drain=1, end=230), Q()), st="INVALID", cause="LOG-NOT-DRAINED")
    case("DRAIN", "idle at its edge: the log cut right after the SECOND status line that follows the last record (the drain between them printed nothing): PASS",
         lambda: (good4(drain=1, end=330, post=lambda L: L[:last_rec_status(L, 2) + 1]), Q()), st="PASS", rows=["DRAIN idle"])
    case("DRAIN", "idle at its edge: the log cut right after the FIRST status line that follows the last record (its drain may have been cut by the power-off): INVALID LOG-NOT-DRAINED",
         lambda: (good4(drain=1, end=330, post=lambda L: L[:last_rec_status(L, 1) + 1]), Q()), st="INVALID", cause="LOG-NOT-DRAINED")
    case("DRAIN", "an epst batch printed BETWEEN the only two status lines after the last record (that drain was not empty: idle not shown): INVALID LOG-NOT-DRAINED",
         lambda: (good4(post=lambda L: L[:last_rec_status(L, 1) + 1] + [x for _, x in epst_batch(212)] + [L[last_rec_status(L, 2)]]), Q()), st="INVALID", cause="LOG-NOT-DRAINED")
    case("DRAIN", "the same, one more status line after the epst batch (the drain after it printed nothing: idle): PASS",
         lambda: (good4(post=lambda L: L[:last_rec_status(L, 1) + 1] + [x for _, x in epst_batch(212)] + [L[last_rec_status(L, 2)], L[last_rec_status(L, 3)]]), Q()), st="PASS")
    case("DRAIN", "N-5's order kept: the log not drained (ends at 215) AND px_or above pd_chg: FAIL IPX4 (a FAIL that is not a consequence of the undrained records comes first)",
         lambda: (good4(drain=1, end=215, edit=pxw("or", 10 ** 6, 100)), Q()), st="FAIL", causes={"IPX4"})
    case("DRAIN", "N-5's order kept: the log not drained (ends at 215) AND a FATAL line: FAIL FATAL (R0574's row), the drain's DUMP not judged",
         lambda: (good4(drain=1, end=215, edit=lambda L: L[:30] + ["[FATAL] x"] + L[30:]), Q()), st="FAIL", causes={"FATAL"})
    case("DRAIN", "the log not drained wins over a no of his (ends at 215, q9 no): INVALID LOG-NOT-DRAINED", lambda: (good4(drain=1, end=215), Q(q9="no")), st="INVALID", cause="LOG-NOT-DRAINED")
    # ---- BLOCKER-2: a capture cut mid-line (the last line has no line end): dropped before every rule, printed as INFORMATION
    case("CUT", "the last status line cut after 496 characters (no line end: the power went off mid-line): dropped, INFORMATION, PASS (not FAIL TORN-DENSE)",
         lambda: (good4(post=lambda L: L[:-1] + [L[-1][:496]]), Q()), st="PASS", noeol=True, info=["CUT MID-LINE"])
    case("CUT", "the last status line cut inside its first 60 characters, before ' ratio=': dropped, PASS (not TORN-DENSE nor R0574's STATUS-RATIO)",
         lambda: (good4(post=lambda L: L[:-1] + [L[-1][:60]]), Q()), st="PASS", noeol=True, info=["CUT MID-LINE"])
    case("CUT", "the last status line cut inside its px token: dropped, PASS", lambda: (good4(post=lambda L: L[:-1] + [L[-1][:L[-1].index(" px: ") + 30]]), Q()), st="PASS", noeol=True,
         info=["CUT MID-LINE"])
    case("CUT", "a board capture with CRLF line ends, the last '\\n' lost (the file ends with '\\r'): the last line is unterminated, dropped, PASS", lambda: (good4(), Q()), st="PASS",
         eol="\r\n", noeol=True, tail=b"\r", info=["CUT MID-LINE"])
    case("CUT", "a board capture with CRLF line ends, whole: nothing dropped, PASS", lambda: (good4(), Q()), st="PASS", eol="\r\n", rows=["TORN 0 of 46"])
    case("CUT", "a padcls record cut mid-line at the very end (the capture stopped inside a drain): the fragment is dropped but shows a record printed after the last status line: "
         "INVALID LOG-NOT-DRAINED (not FAIL PADCLS-FORMAT)",
         lambda: (good4(post=lambda L: L + ["[USBH] padcls t=231000 slot=2 if=2 coll=0/0 verdict=notj"]), Q()), st="INVALID", cause="LOG-NOT-DRAINED", noeol=True)
    # ---- MAJOR-1: a LEN record belongs to the device whose dev/if records FOLLOW it in its slot (E15 prints hid, rdesc, padcls; dev and if come after them)
    case("SLOT", "the receiver re-enumerates at step f into slot 3, the Competition Pro's OLD slot (the Competition Pro replugged at step e into slot 4): its two LEN records are the "
         "receiver's, expected px_walk 4: PASS", lambda: (good4(recv_slot=3, edit=lambda L: [l.replace(" t=156000 slot=3 ", " t=156000 slot=4 ") for l in L]), Q()), st="PASS",
         rows=["expected px_walk 4"])
    case("SLOT", "the same with the real drain, two minutes after step f: PASS", lambda: (good4(drain=1, end=330, recv_slot=3, edit=lambda L: [l.replace(" t=156000 slot=3 ", " t=156000 slot=4 ") for l in L]), Q()),
         st="PASS", rows=["expected px_walk 4"])
    # ---- MINOR-1: the receiver leaves the bus during its descriptor request at step f (a plug event: rd=dropped, then rd=skip for the rest of the boot)
    case("RECV-DROPPED", "the receiver dropped during GET_DESCRIPTOR at step f and came back unasked (rd=skip; the keyboard not mounted, his q9 no): INVALID RECV-DROPPED, repeated once "
         "(not FAIL RECV-RECORDS)", lambda: (good4(recv_drop=1), Q(q9="no")), st="INVALID", cause="RECV-DROPPED")
    case("RECV-DROPPED", "the same AND px_or above pd_chg: FAIL IPX4 first (N-5's order)", lambda: (good4(recv_drop=1, edit=pxw("or", 10 ** 6, 100)), Q(q9="no")), st="FAIL", causes={"IPX4"})
    # ---- MINOR-5: UART noise holding a byte str.splitlines() splits on (\x0b \x0c \x1c-\x1e \x85) must not shift the reader's line numbers
    case("NOISE", "a line of UART noise with 40 of \\x0c, \\x1c and \\x85 before the receiver's first dump: PASS (one numbering of the lines)",
         lambda: (good4(edit=lambda L: L[:12] + ["[R0479] x " + "\x0c\x1c\x85" * 40] + L[12:]), Q()), st="PASS", rows=["expected px_walk 4"])
    # ---- blind_review_s4b (2026-12-01). F1: LOG-NOT-DRAINED holds an instance of DUMP, PADCLS-COUNT, PX-WALK or PX-VERDICTS only when its SHAPE fits undrained records; a defect on an
    # undrained log (it ends at 230, step f's tail still queued) is still a FAIL, reported first (N-5)
    def dup_cold_padcls(L):
        k = [i for i, l in enumerate(L) if l.startswith("[USBH] padcls t=766 slot=2 if=2 ")][0]
        return L[:k + 1] + [L[k]] + L[k + 1:]
    cold_sum = sum(bytes.fromhex(R4.RECV_HEX[1]))
    bad_cold_sum = lambda L: [l.replace("[USBH] hid t=766 slot=2 if=1 rdlen=177 rdsum=0x%08x" % cold_sum, "[USBH] hid t=766 slot=2 if=1 rdlen=177 rdsum=0x%08x" % (cold_sum + 1)) for l in L]
    def cold_chunk_missing(L):
        k = [i for i, l in enumerate(L) if l.startswith("[USBH] rdesc t=766 slot=2 if=1 off=80 ")][0]
        return L[:k] + L[k + 1:]
    case("F1", "NOT drained (ends at 230) AND a duplicated cold PADCLS record (more PADCLS records than LEN records: no drain can do that): FAIL PADCLS-COUNT, not held",
         lambda: (good4(drain=1, end=230, epst=EP, edit=dup_cold_padcls), Q()), st="FAIL", causes={"PADCLS-COUNT", "PX-VERDICTS"})
    case("F1", "NOT drained AND the COLD dump's rdsum off by one (a whole dump that later records follow: no drain can do that): FAIL DUMP, not held",
         lambda: (good4(drain=1, end=230, epst=EP, edit=bad_cold_sum), Q()), st="FAIL", causes={"DUMP"})
    case("F1", "NOT drained AND the COLD dump short by one record (later records follow it): FAIL DUMP and RECV-IDENTITY, not held",
         lambda: (good4(drain=1, end=230, epst=EP, edit=cold_chunk_missing), Q()), st="FAIL", causes={"DUMP", "RECV-IDENTITY"})
    case("F1", "NOT drained AND px_walk (and px_notjoy) one BELOW the printed LEN records (the snapshot behind beyond the late window: no drain can do that): FAIL PX-WALK and PX-VERDICTS, not held",
         lambda: (good4(drain=1, end=230, epst=EP, px_adj=[(0.8, {"walk": -1, "notjoy": -1})]), Q()), st="FAIL", causes={"PX-WALK", "PX-VERDICTS"})
    case("F1", "NOT drained AND a walk counted on the wrong verdict (px_drv 1, px_notjoy 1 less: one bucket BELOW its records): FAIL PX-VERDICTS, not held",
         lambda: (good4(drain=1, end=230, epst=EP, px_adj=[(0.8, {"drv": 1, "notjoy": -1})]), Q()), st="FAIL", causes={"PX-VERDICTS"})
    # ---- F2: an rd=skip at E18 (the keyboard's SET_PROTOCOL STALLed, note what=kbdproto) is not a drop: the receiver never left the bus
    case("F2", "step f: the receiver's keyboard SET_PROTOCOL STALLs at E18 (hid if=0 rd=skip, note kbdproto; the keyboard not mounted), his q9 no: FAIL, not INVALID RECV-DROPPED "
         "(R0574's NOT-PRESENT comes first, reported with his answer's row)", lambda: (good4(recv_e18=1), Q(q9="no")), st="FAIL", causes={"NOT-PRESENT"})
    case("F2", "the same as an edit of the good log (the counters as if the keyboard mounted), his q9 no: FAIL ANSWER-RICEVITORE",
         lambda: (good4(edit=lambda L: [x for l in L for x in ((["[USBH] hid t=208002 slot=2 if=0 rd=skip #130", "[USBH] note t=208002 what=kbdproto n=0 #131"] if l.startswith("[USBH] dev t=208002 slot=2 ") else []) + [l])]), Q(q9="no")),
         st="FAIL", cause="ANSWER-RICEVITORE")
    # ---- F5: the forward search for a LEN record's device stops at its slot's next gone record
    case("F5", "the receiver drops at if2 after if1's LEN, dump and PADCLS; another (vendor-class) device takes slot 2 before the receiver returns in slot 4: if1's LEN record stays the "
         "receiver's (expected px_walk 3: two cold, one at step f), INVALID RECV-DROPPED, no PADCLS-COUNT or PX-WALK", lambda: (good4(recv_drop2=1), Q(q9="no")), st="INVALID", cause="RECV-DROPPED",
         rows=["expected px_walk 3"])
    return C


def gp_lines(t_ms, slot, verdict):
    """a generic gamepad (T-SEL's gp, 49 bytes, no ID, mps 8) enumerated at slot `slot`: LEN, dump, PADCLS, dev, if"""
    d = bytes.fromhex("05010905a10105010939150025077504950181427504950181010509190129021500250175019502810275069501810" + "1c0")
    out = ["[USBH] hid t=%d slot=%d if=0 rdlen=%d rdsum=0x%08x #161" % (t_ms, slot, len(d), sum(d))]
    out += ["[USBH] rdesc t=%d slot=%d if=0 off=%d len=%d hex=%s #162" % (t_ms, slot, k, len(d), d[k:k + 16].hex()) for k in range(0, len(d), 16)]
    out.append("[USBH] padcls t=%d slot=%d if=0 coll=0/1 verdict=%s app=1:5 rid=0 cand=1 extra=0 len=49/70 mps=8 dt=270/5 f=0x19 #163" % (t_ms, slot, verdict))
    out.append("[USBH] dev t=%d slot=%d id=6 addr=6 speed=fs root=1 route=0x00004 parent=0.4 vid=0x1209 pid=0x0001 bcd=0x0100 cls=0/0/0 mps0=64 cfg=1 len=41 #164" % (t_ms + 1, slot))
    out.append("[USBH] if t=%d slot=%d if=0 cls=3/0/0 ep=0x81 mps=8 bint=8 ival=6 ring=A ce=1 #165" % (t_ms + 1, slot))
    return out


NOT_SEPARABLE = [
    ("FPA", "the receiver walked into the LIVE slot (the Pico's defect): on the board the pad goes silent (pd_chg stops, his q6 no) exactly as a dead stick or a title that does not read it: "
            "the log cannot name the cause; the host's T-PADGLUE scratch_map shows the map unchanged and kills the mutant that walks into the slot"),
    ("FPF", "the OR replaced by 'last pad': with ONE pad on the board (the Competition Pro) the OR and 'last' give the same word; the host's T-PADGLUE or2_ab/or2_ba/or3 and T-WIRE-PAD wire_or"),
    ("FPG", "a slot leaked at removal: with one pad and replugs below 8 the pool never fills on the board; the host's T-PADGLUE never_mounted, poolfull (eight, a ninth refused, replug reuses the slots)"),
]
TEST_BORNE = [
    ("FPB", "the Report ID unchecked: the Competition Pro has no Report ID, so a board log cannot show it (the log's own row, px_rid with nothing driven, is injected above); T-PADGLUE report_id, multicoll"),
    ("FPC", "the projection not expanding a Pop: T-PROJ W3 (the restored globals) and the model cross-check; no pad of the board has a Pop"),
    ("FPD", "a direction stuck after a deferred release (the dirty flag lost): the deferral is expected absent on the board (HP8); T-PADGLUE defer, defer_return and T-CELLS-PA (the log's own row, IPX5, is injected above)"),
    ("FPN", "a multi-packet report decoded whole (MULTIPKT missing): no such pad on the board; T-SEL len*_mps*, probe_c, T-PADGLUE refused"),
    ("FPO", "a truncated Report Size read (FIELDBIG missing): T-SEL count256/size256, T-PROJ W6"),
    ("FPP", "a continuation of a foreign report dispatched as a pad report: T-SEL probe_c, foreign64/65, unselected_cand_long"),
    ("FPQ", "a stuck fire from a misbound extended usage: T-SEL probe_a and its mirror, ext_*"),
    ("FPR", "a held diagonal from a widened axis range (the W8 repair by the field's size): T-PROJ probe D and C3-1 b1, b2"),
]


def run_case(c):
    fid, label, build, exp = c
    L, ans = build()
    kw = {k: exp[k] for k in ("eol", "noeol", "tail") if k in exp}
    if exp.get("img"):
        d = tempfile.mkdtemp(prefix="s4_img.", dir=os.environ.get("TMPDIR"))
        p = os.path.join(d, "kernel8-r0576-f.img"); open(p, "wb").write(b"not the delivered image")
        kw["img"] = p
    try:
        r = classify4(L, ans, **kw)
    finally:
        if kw.get("img"):
            os.unlink(kw["img"]); os.rmdir(os.path.dirname(kw["img"]))
    ok = r["st"] == exp["st"]
    if ok and "cause" in exp:
        ok = r["cause"] == exp["cause"]
    if ok and "causes" in exp:
        ok = r["causes"] == exp["causes"]
    for k, v in exp.get("hk", {}).items():
        ok = ok and r["hk"].get(k) == v
    for s in exp.get("rows", []):
        ok = ok and any(s in x for x in r["rows"])
    for s in exp.get("info", []):
        ok = ok and any(s in x for x in r["info"])
    return r, ok


def describe(r):
    if r["st"] == "FAIL" and r["causes"]:
        return "FAIL " + ",".join(sorted(r["causes"]))
    return r["st"] + ("" if r["st"] == "PASS" else " " + r["cause"])


def exp_text(e):
    return "FAIL " + ",".join(sorted(e["causes"])) if "causes" in e else e["st"] + ("" if e["st"] == "PASS" else " " + e.get("cause", ""))


# ---------------------------------------------------------------- R0574's boot-1 injections through the new reader
AMAP = {"a1": "q1", "a2": "q2", "a3": "q3", "a4": "q4", "a10": "q5", "a6": "q6", "a7": "q8"}
# rows R0576's reader ADDS for the same injected defect, by R0574's label prefix (each with its reason); any other difference is a WRONG classification
R74_EXTRA = {   # label prefix -> the extra FAIL rows R0576 adds for the same injection, with the reason
    "the dead pad (never attached": ({"PX-MOUNT"}, "the Competition Pro is not attached at the end: OP-18.3's px_mount - px_unmount = 1"),
    "ptt state 2 (the walk failed": ({"PX-MOUNT"}, "the refused named device is never mounted: px_mount - px_unmount 0 at the end"),
    "the replug never happened": ({"PX-MOUNT"}, "R0574's timeline unplugs once and never replugs: not attached at the end"),
    "ptt invalid (the cell not written)": ({"PADCLS-COUNT", "PX-WALK", "PX-MOUNT"}, "pad_off: the Competition Pro is asked and its LEN record counts as a walk, but R0574's synthetic log carries neither its PADCLS record nor its px count (an R0576 image would print and count both), and it is not attached at the end"),
    "the Competition Pro asked for its descriptor at its FIRST": ({"PADCLS-COUNT", "PX-WALK", "PX-MOUNT"}, "the same: asked, its LEN record is a walk the synthetic log neither prints nor counts; not attached at the end"),
    "the pad's identity switches mid-session": ({"PADCLS-COUNT", "PX-WALK"}, "the 0738:2217 device is not the named one: its LEN record, attributed to the dev record that FOLLOWS it "
                                                "(blind_review_s4 MAJOR-1), is a walk an R0576 image would print a PADCLS record for and count; R0574's synthetic log does neither (at 7b35eb06 the "
                                                "record was attributed to the Competition Pro that held the slot before, MAJOR-1's defect)"),
}
R74_OVERRIDE = {   # label prefix -> (state, causes) R0576 declares instead, with the reason (OP-13: the clauses R0576 amends)
    "lost/defer information rows": ("FAIL", {"PD-LOST"}, "OP-7.5 amends MJ-8.5 (b): under the option a pad report is never discarded for room, pd_lost is expected 0 (R0574 read it as information)"),
    "the ring full with three tenants": ("FAIL", {"PD-LOST"}, "the same: pd_lost 5 is a FAIL under the option"),
    "IP7: pd_chg 90000 > pd_rep": ("FAIL", {"IP1", "IPX3"}, "OP-11.4: IPX3 replaces IP7's first inequality under the option"),
}


def r74_rerun():
    """R0574's cases() of boot 1, each built by R0574's lambda with R0574's good() REPLACED by good4 (the same options, R0576's sheet) and his answers mapped (a1..a12 -> q1..q9); a case is
    SKIPPED, with its reason, when it rests on a step or a question R0576's sheet does not have (the mouse unplug, a5, a8, a9, a11, a12, boot 2) or on an edit of R0574's image name.
    -> list of (label, declared, got, ok or 'skip', reason)"""
    orig_good = I.good
    out = []
    I.good = lambda boot, **opt: (good4(**opt) if boot == 1 else (_ for _ in ()).throw(Skip("boot 2 (the probe image) is not in R0576's sheet")))
    try:
        for fid, label, boot, build, exp in I.cases():
            if boot != 1:
                out.append((fid, label, "", "", "skip", "boot 2 (the probe image) is not in R0576's sheet")); continue
            try:
                L, ans = build()
            except Skip as e:
                out.append((fid, label, "", "", "skip", str(e))); continue
            except AssertionError:
                out.append((fid, label, "", "", "skip", "the edit names R0574's image or a line R0576's log does not carry")); continue
            ans = dict(I.YESALL if ans is None else ans)
            if any(ans.get(k) != "si" for k in ("a5", "a8", "a9", "a11", "a12")):
                out.append((fid, label, "", "", "skip", "rests on an answer R0576's sheet does not ask (a5, a8, a9, a11, a12)")); continue
            q = dict(YES9)
            for a_, q_ in AMAP.items():
                q[q_] = ans.get(a_, "si")
            r = classify4(L, q)
            # R0574's declared verdict, through R0576's rows: the same state and cause; the FAIL rows R0574 declares must all be there, and nothing but R0576's declared extras
            ov = next((v for k, v in R74_OVERRIDE.items() if label.startswith(k)), None)
            ex = next((v for k, v in R74_EXTRA.items() if label.startswith(k)), (set(), ""))
            if ov:
                exp = {"st": ov[0], "causes": ov[1]}
            want_st, want_c = exp["st"], exp.get("cause")
            ok = r["st"] == want_st and (want_c is None or r["cause"] == want_c or ("causes" in exp))
            if ok and "causes" in exp:
                extra = r["causes"] - exp["causes"]
                ok = exp["causes"] <= r["causes"] and extra <= ex[0]
            note = ("R0576 declares instead: " + ov[2]) if ov else (("R0576 adds %s: %s" % (",".join(sorted(ex[0])), ex[1])) if ex[0] and "causes" in exp and r["causes"] - exp["causes"] else "")
            out.append((fid, label, exp_text(exp), describe(r), "ok" if ok else "WRONG", note))
    finally:
        I.good = orig_good
    return out


def fuzz(n, seed=576):
    rnd = random.Random(seed)
    bad = []
    for k in range(n):
        opt = {"lag": rnd.uniform(0.0, 1.99), "floor_rate": rnd.choice([113, 118, 125]), "pre_floor": rnd.choice([0, 12, 60, 99]), "pre_defer": rnd.choice([0, 17, 41231, 900000]),
               "pre_hold_kb": rnd.choice([0, 1]), "pre_hold_pd": rnd.choice([0, 1]), "resets": rnd.choice([(40, 110), (40, 110, 200), (45, 115), (40, 120)])}
        r = classify4(good4(**opt))
        if r["st"] != "PASS":
            bad.append((k, r["st"], r["cause"], r["why"][:100]))
    return bad


def main(argv):
    quick = "--quick" in argv
    table, bad = [], 0
    for c in cases():
        r, ok = run_case(c)
        table.append((c[0], c[1], exp_text(c[3]), describe(r), ok, r["why"]))
        bad += not ok
    nfz = 30 if quick else 200
    fz = fuzz(nfz)
    table.append(("T-READER", "%d random good logs (random lags, pre-init stall, floor rate, resets): none may be other than PASS" % nfz, "all PASS", "all PASS" if not fz else "%d not PASS: %s" % (len(fz), fz[:2]), not fz, ""))
    bad += bool(fz)
    ca = [R4.check_answers({k: R4.norm(v) for k, v in Q(q5="na").items()}), R4.check_answers({k: R4.norm(v) for k, v in YES9.items()}), R4.check_answers({k: R4.norm(v) for k, v in Q(q9=None).items()})]
    ok3 = len(ca[0]) == 1 and ca[1] == [] and len(ca[2]) == 1
    table.append(("NA", "check_answers: no question accepts na; a missing answer is a usage error", "na rejected", "ok" if ok3 else "WRONG %r" % ca, ok3, ""))
    bad += not ok3
    # blind_review_s4 MINOR-4: an application collection with no usage (rdesc_check.pad_line allows app (page, None)) must not crash the reader's predicted line
    orig = R4.RC.predict
    try:
        R4.RC.predict = lambda d_, mps_: [dict(orig(d_, mps_)[0], app=(1, None))]
        got = R4.pred_line(bytes.fromhex(R4.RECV_HEX[2]), 8)[0]
        ok4 = " app=1:- " in got
    except Exception as e:                                  # the defect: a TypeError from '%x' % None
        got, ok4 = "%s: %s" % (type(e).__name__, e), False
    finally:
        R4.RC.predict = orig
    table.append(("PRED-NONE", "pred_line on a prediction whose application collection has no usage (app=(1, None)): the line prints app=1:- as rdesc_check.pad_line does", "app=1:-",
                  "ok" if ok4 else "WRONG %s" % got, ok4, got))
    bad += not ok4
    d = tempfile.mkdtemp(prefix="s4_inj.", dir=os.environ.get("TMPDIR"))
    p = os.path.join(d, "empty.log"); open(p, "w").close()
    code = None
    try:
        R4.read_boot4(p, {"name": R4.NAME, "df0": DF0, "wb_disk": WB, "game_disk": GAME, "ans": {}})
    except R4.Unreadable:
        code = 2
    os.unlink(p); os.rmdir(d)
    table.append(("FP27", "the log unreadable (an empty file): exit 2", "UNREADABLE", "UNREADABLE" if code == 2 else "read", code == 2, ""))
    bad += code != 2
    rr = r74_rerun()
    nr = sum(1 for x in rr if x[4] == "ok"); ns_ = sum(1 for x in rr if x[4] == "skip"); nw = sum(1 for x in rr if x[4] == "WRONG")
    bad += nw
    if "--table" in argv:
        print("%-14s %-150s %-52s %-52s %s" % ("ROW", "INJECTION (one edit of a good S4 log)", "DECLARED", "THE READER SAYS", "OK"))
        for fid, label, e, g, ok, why in table:
            print("%-14s %-150s %-52s %-52s %s" % (fid, label[:150], e[:52], g[:52], "ok" if ok else "*** WRONG: " + why[:90]))
        print("\nR0574's boot-1 injections re-run through read_s4.py (R0574's generator, R0576's sheet; skipped where they rest on a step or question R0576 has not):")
        for fid, label, e, g, st, why in rr:
            print("  %-8s %-5s %-120s %s" % (fid, st, label[:120], ("declared %s, read %s%s" % (e, g, ("; " + why) if why else "")) if st != "skip" else why))
        print("\nDECLARED NOT SEPARABLE in advance (not injected):")
        for f, t in NOT_SEPARABLE:
            print("  - %s: %s" % (f, t))
        print("\nTEST-BORNE (no signature of their own in a board log; the host test named shows each):")
        for f, t in TEST_BORNE:
            print("  - %s: %s" % (f, t))
    inj = {t[0] for t in table if re.match(r"^FP[A-R]$", t[0])}
    ns = {f for f, _ in NOT_SEPARABLE}
    tb = {f for f, _ in TEST_BORNE}
    allf = {"FP" + chr(c) for c in range(ord("A"), ord("R") + 1)}
    cover = (inj | ns | tb) == allf and not (ns & tb) and not (inj & ns)
    print("ACCOUNTING of FPA-FPR (OP-18.4): injected in a log (%d): %s" % (len(inj), " ".join(sorted(inj))))
    print("  declared NOT SEPARABLE (%d): %s" % (len(ns), " ".join(sorted(ns))))
    print("  test-borne (%d; FPB and FPD also have their log row injected): %s" % (len(tb), " ".join(sorted(tb))))
    print("  every FP accounted for: %s" % ("yes" if cover else "NO: missing %s" % sorted(allf - (inj | ns | tb))))
    bad += not cover
    print("R0574's boot-1 injections through read_s4.py: %d classified as R0574 declared, %d skipped (a step or question R0576's sheet does not have), %d wrong" % (nr, ns_, nw))
    print("inject_s4: %d injections, %d classified as declared, %d wrong" % (len(table), len(table) - sum(1 for t in table if not t[4]), sum(1 for t in table if not t[4])))
    return 1 if bad else 0


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
