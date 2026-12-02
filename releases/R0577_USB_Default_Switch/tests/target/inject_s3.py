#!/usr/bin/env python3
"""inject_s3.py - THE OWNER'S RULE 3 (2026-11-25), R0577's own (specs/usb_default_switch.md DS-8.8 T-READ3, DS-11.4 (a)-(f), DS-8.9 MD-R1..MD-R3, DS-11.5; AT-5): every foreseen failure
of the sitting S3 that a log can show is INJECTED on the PC into a good synthetic log of its boot and read_s3.py must classify it as the declared cause and no other.

THE GOOD LOGS ARE SYNTHETIC AND DRAIN-FAITHFUL (DS-11.4 (c); R0576 blind_review_s4 BLOCKER-1): every [USBH] ring record is re-flowed through core 0's drain (16 records, 512 bytes after each
status line: R0576's inject_s4.drain_flow), never printed at event time.
  BOOT 1 (the pair, r0577-f): R0576's generator (inject_s4.py, loaded by path as a private instance, not edited; it loads R0574's inject_s3b.py) with R0577's sheet: the banner of the pair
    (' usb-pad=on ext-drives=on disk=Wb13_1.adf'), the card's drives.txt and DF1's power-on lines in R0572's form (read from main.c and R0572's c3b capture's grammar), the receiver
    enumerated ONCE (no step f), step b (F12, the Shell diskette, Ctrl-Amiga-Amiga), step c (typing, Caps Lock: two LED requests acknowledged), step d (F12, F2, the swap into DF1 with
    R0572's df1 lines), step e (R0574's Workbench swap and the mouse), step f (R0574's game swap and the joystick), step g (R0576's Competition Pro unplug and replug in another socket),
    step h (two untouched minutes: the log ends at 330 s, drained). The status line carries ' xd: twosel=0 pbon_sel3=0' (the drives' field).
  BOOT 2 (H+U, r0577-h): R0574's model of what core 3 counts (inject_s3b.timeline, boot 2: the mouse's floor and repeat, the pad's continuous reports) with the receiver's real bytes and PADCLS
    records (R0576's), and THE RECORD: the three mount lines (the mouse's `pad status 1` at field 80, `key status 1` at 82, `pad status 3` at 85), the floor `mouse btn 0` two or three a field
    from field 81, the repeat `pad status 1` every 50 fields from 131, the first user-kind line (a `key make`) at field 3,085 (3,000 after the latest mount line's first occurrence, field 85:
    the quiet length is 3,000 BY CONSTRUCTION, the number (f1) checks), phase T (30 keys, Caps Lock), phase M (24 moves, a left and a right click), phase J (four directions, three fires),
    then the two untouched minutes; [BH] and [BF] lines for every field. The STATUS LINE is the REAL H form (R0572's c2b capture's grammar: ' xd: twosel=0 pbon_sel3=0' after gen=,
    ' vs: off' where the flip block is, ' bh_waits= bh_max= bh_drops=' before throttled=, ' cores: kind=h ...' at the end; tx_stalls=3583 tx_max_fill=4096) with the ' usb:' field spliced
    after ' vs: off' and before ' aw:', where the one call of DS-5.9 prints it (main.c's #else branch: vs_status(); usb0_status_field()). Synthetic values only: no board datum is copied.
  The Oracle's outputs are fixture .cmp.out files in tools/board_compare.sh's grammar (its header: PASS over n fields, FAIL at field k, DAMAGED at field k, REFUSED, BF:, EXIT n).

Usage: python3 -I -B inject_s3.py [--table] [--quick]      exit 0 iff every injection is classified as declared
"""
import os, random, re, sys, tempfile

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import read_s3 as R3

ROOT = R3.ROOT
J = R3._load("inject_s4_for_r0577", "releases/R0576_USB_Other_Pads/tests/target/inject_s4.py")      # R0576's generator and cases, a PRIVATE instance (not edited)
I = J.I                                                                                              # ITS private R0574 inject_s3b.py
R = R3.R

DF0F, SHELL, WB, GAME, DF1, SWAP = "Wb13_1.adf", "Wb13_Shell_R0573.adf", "Wb13_Francesco.adf", "Bubble Bobble.adf", "ARKANOID.ADF", "prova_r0572.adf"
FNV1 = "5d9dca402ad328ee"           # R0572 gate4_record.txt: the oracle fnv of ARKANOID.ADF (its [BM] df1 medium_id)
YESQ = dict({"q%d" % n: "si" for n in R3.QUESTIONS_F}, **{"h%d" % n: "si" for n in R3.QUESTIONS_H})
RESETS1 = (25, 40, 110)
MENU_B_AT = 20.5    # step b's F12 (s): after the t=20 status line, so rule L reads four windows before the first `menu opened` (read_s3.RULEL_MIN; was 18.0: three windows)
BANNER1 = "=== Aminds IMAGE: r0577-f [layout=default kickstart=yes music=on stages=off smp=on smp-cores=on flip-core=on flip-cut=on disk-menu=on usb-host=on usb-kbd=on usb-ptr=on usb-pad=on ext-drives=on disk=%s] ===" % DF0F
BANNER2 = "=== Aminds IMAGE: r0577-h [layout=default kickstart=yes music=on stages=off smp=on smp-cores=on disk-menu=on usb-host=on usb-kbd=on usb-ptr=on usb-pad=on ext-drives=on disk=%s board-hash=on id=%s] ===" % (SHELL, "7" * 40)
XD_HEAD = ["[XD] drives.txt: external=1 profile=a500_pal_df1", "[XD] boot stop=23315us",
           "[XD] df1 power-on: %s[R0463] storage: loaded %s bytes=901120 clusters=1760 sectors=1760 stop=784712us sha256=%s" % (DF1, DF1, "f5" * 32), " inserted",
           "[R0463] sd: inserted df1 generation=0"]


class Skip(Exception):
    pass


# ---------------------------------------------------------------- boot 1
_orig_timeline = I.timeline
ORIG_GOOD4 = J.good4
ORIG_GOOD = I.good


def _timeline(boot, opt):
    """R0574's timeline (unchanged) and, when R0577's keys are in opt, R0577's model events for steps b, c and d (the keyboard's frames; two LED requests acknowledged)"""
    m, lines, end = _orig_timeline(boot, opt)
    g = opt.get("pad_g")
    if boot == 1 and g in ("notrace", "nounplug"):
        # G3-3 (the coordinator's decision, 2026-12-02): step g's UNPLUG removed from the log (R0574's unplug at 150 s: its two records, its pd_unmount, and the end of the report
        # stream). "notrace" (with pad_noreplug): the Competition Pro enumerated once, pd mnt 1/0, reporting to the end; "nounplug": the re-plug's enumeration and mount with no unmount
        lines = [x for x in lines if not (abs(x[0] - 150.0) < 1e-9 and (" hub=0.4 ev=disconnect" in x[1] or "gone t=150000 slot=3" in x[1]))]
        m.ev = [e for e in m.ev if not (e[0] == 150.0 and e[2] == {"pd_unmount": 1})]
        if g == "notrace":
            m.rates = [(a_, (10 ** 6 if b_ == 150.0 else b_), k_, p_) for a_, b_, k_, p_ in m.rates]
    if opt.get("r0577") == 1:
        if not opt.get("no_shell"):
            tb = opt.get("menu_b_at", MENU_B_AT) - 18.0          # step b's F12 at 20.5 s: four rule-L windows (t = 5..20) before it (MAJOR-1's minimum, RULEL_MIN)
            m.add(18.0 + tb, "c", kb_rep=1, kb_edge=1, kb_fr=1); m.add(18.0 + tb, "live", host=1, dm_opens=1)
            m.add(19.0 + tb, "c", kb_rep=4, kb_edge=4, kb_fr=4)
            m.add(min(23.0 + tb, 24.6), "c", kb_rep=3, kb_edge=3, kb_fr=4)
        led = opt.get("led", 2)
        m.add(26.0, "c", kb_rep=20, kb_edge=20, kb_fr=20)
        for k in range(led):
            m.add(26.5 + k * 0.4, "c", kb_rep=2, kb_edge=1, kb_fr=1, kb_led_sent=1, kb_led_ok=0 if opt.get("led_fail") else 1, kb_led_fail=1 if opt.get("led_fail") else 0)
        if not opt.get("no_df1swap"):
            m.add(28.0, "c", kb_rep=2, kb_edge=2, kb_fr=2); m.add(28.0, "live", host=1, dm_opens=1)
    return m, lines, end


I.timeline = _timeline


def b1_lines(o):
    out = []
    if not o.get("no_shell"):
        sn = o.get("shell_name", SHELL)
        tb = o.get("menu_b_at", MENU_B_AT) - 18.0
        if not o.get("nomenu"):
            out.append((18.0 + tb, "[R0564] menu opened at field 900"))
        if not o.get("no_shell_req"):
            out.append((20.0 + tb, "[R0479] disk change requested: %s" % sn))
        out += [(20.0 + tb, "[R0529] eject at field 1000"),
                (20.1 + tb, "[R0463] storage: loaded %s bytes=901120 clusters=1760 sectors=1760 stop=783914us sha256=%s" % (sn, "ff2ad815" + "c3" * 28)),
                (20.1 + tb, "[R0529] the drive stays empty for 100 fields: %s is inserted at field 1100" % sn), (20.3 + tb, "[R0564] menu closed at field 1005"),
                (22.4 + tb, "[R0529] insert at field 1100: %s (100 fields empty) insert_us=4800" % sn),
                (22.4 + tb, "[R0479] inserted: %s - DSKCHANGE stays low until the guest steps the heads (Table 8-5)" % sn)]
    if not o.get("no_df1swap"):
        if not o.get("nomenu"):
            out.append((28.0, "[R0564] menu opened at field 1400"))
        if not o.get("no_df1_req"):
            out.append((29.0, "[R0479] df1 disk change requested: %s" % o.get("swap_name", SWAP)))
        if o.get("df1_refused"):
            out += [(29.1, "[R0572] df1 disk change NOT taken: the drive is not connected"), (29.2, "[R0564] menu closed at field 1455")]
        else:
            out += [(29.0, "[R0529] df1 eject at field 1450"),
                    (29.1, "[R0463] storage: loaded %s bytes=901120 clusters=1760 sectors=1760 stop=694894us sha256=%s" % (SWAP, "7c" * 32)),
                    (29.1, "[R0529] df1 the drive stays empty for 100 fields: %s is inserted at field 1550" % SWAP), (29.2, "[R0564] menu closed at field 1455"),
                    (30.5, "[R0529] df1 insert at field 1550: %s (100 fields empty) insert_us=3909" % SWAP),
                    (30.5, "[R0479] df1 inserted: %s - DSKCHANGE stays low until the guest steps the heads (Table 8-5)" % SWAP)]
    return out


def fix1(L, o):
    """the pair's banner and head (R0572's drives lines), the DF0 diskette's name, the drives' status field"""
    out = []
    for l in L:
        if l.startswith("=== Aminds IMAGE: "):
            out.append(BANNER1); continue
        if l.startswith("[R0463] storage: loaded %s " % I.DF0):
            out.append(l.replace(I.DF0, DF0F)); out += XD_HEAD if not o.get("xd_head") else o["xd_head"]; continue
        if l.startswith("[R0449 KS] t="):
            l = l.replace(" gen=0 pmu:", " gen=0 xd: twosel=0 pbon_sel3=0 pmu:", 1)
        out.append(l)
    return out


def good1(**opt):
    """a good log of boot 1 (the pair); R0576's and R0574's options apply, plus R0577's: no_shell, no_shell_req, shell_name, no_df1swap, no_df1_req, swap_name, df1_refused, led, led_fail,
    xd_head (the head's drives lines), post (an edit of the printed log, after R0577's own fix)"""
    o = dict(opt)
    o["r0577"] = 1
    o.setdefault("no_recv_replug", 1)
    o.setdefault("wb_name", WB); o.setdefault("game_name", GAME)
    o.setdefault("end", 330)
    o.setdefault("drain", 1)
    o.setdefault("resets", RESETS1)
    o["extra_lines"] = list(o.get("extra_lines", [])) + b1_lines(o)
    upost = o.pop("post", None)
    o["post"] = (lambda L: upost(fix1(L, o))) if upost else (lambda L: fix1(L, o))
    return ORIG_GOOD4(**o)


# ---------------------------------------------------------------- boot 2
FU = 3085           # the first user-kind field: 3,000 after the latest mount line (85)
QUIET_GOOD = 3000   # (f1): the quiet length of the good log, derived by hand: 3085 - max(80, 82, 85) = 3000
KEYS = [0x20, 0x35, 0x12, 0x33, 0x28, 0x44, 0x10, 0x11, 0x12, 0x13, 0x44, 0x62, 0x20, 0x35, 0x12, 0x44, 0x62, 0x21, 0x22, 0x44, 0x23, 0x24, 0x25, 0x44, 0x26, 0x27, 0x44, 0x28, 0x29, 0x44]


def record2(o):
    """-> [(field, text)] the [BI] record of a good boot 2 (and the injections' changes); see the docstring"""
    end_f = o.get("end", 330) * 50
    fu = o.get("fu", FU)
    ev = []
    if not o.get("no_mount_mouse"):
        ev.append((80, "pad status 1"))
    if not o.get("no_mount_kbd"):
        ev.append((82, "key status 1"))
    if not o.get("no_mount_pad"):
        ev.append((85, "pad status 3"))
    floor_from = o.get("floor_from", 81)
    for f in range(floor_from, end_f):
        for _ in range(3 if f % 2 else 2):
            ev.append((f, "mouse btn 0"))
    for f in range(131, end_f, 50):
        ev.append((f, "pad status 1"))
    if o.get("no_user"):
        return sorted(ev, key=lambda e: e[0])
    for j, k in enumerate(KEYS[:o.get("nkeys", len(KEYS))]):
        ev.append((fu + 50 * j, "key make %02x" % k)); ev.append((fu + 50 * j + 10, "key break %02x" % k))
    mf = fu + 2000
    for j in range(o.get("nptr", 24)):
        ev.append((mf + 10 * j, "mouse dx 5" if j % 2 == 0 else "mouse dy -3"))
    if o.get("nptr", 24):
        ev += [(mf + 300, "mouse btn 1"), (mf + 310, "mouse btn 0"), (mf + 400, "mouse btn 2"), (mf + 410, "mouse btn 0")]
    jf = fu + 3000
    for j, sw in enumerate(([1, 0, 2, 0, 4, 0, 8, 0, 16, 0, 16, 0, 16, 0])[:o.get("njoy", 14)]):
        ev.append((jf + 20 * j, "joy sw %d" % sw))
    for f, t in o.get("extra_bi", []):
        ev.append((f, t))
    return sorted(ev, key=lambda e: e[0])


def h_line(fline, o, t):
    """the REAL H status-line form with the usb field spliced after ' vs: off' (main.c's #else branch, DS-5.9): from R0574's F-form line of the same model state"""
    l = fline.replace(" gen=0 pmu:", " gen=0 xd: twosel=0 pbon_sel3=0 pmu:", 1)
    m = re.search(r" flip: on .*? fstkhw=\d+", l)
    l = l[:m.start()] + " vs: off" + l[m.end():]
    l = l.replace(" tx_stalls=0 tx_max_fill=2350", " tx_stalls=3583 tx_max_fill=4096").replace(" throttled=", " bh_waits=0 bh_max=0 bh_drops=0 throttled=", 1)
    return l + " cores: kind=h fqw=0 ww=0 wws=0 mw=0 fqt=0 wwt=0 mwt=0 pend=0 stkhw=240"


def good2(**opt):
    """a good log of boot 2 (H+U); options: end, lead, ratio, torn, lag, edit (pre-drain), post (after the drain), drain (default on), epst, the record's (no_mount_*, floor_from,
    fu, nkeys, nptr, njoy, no_user, extra_bi), nohub, nomouse (R0574's), seq_gaps, kb_extra (model events)"""
    o = dict(opt)
    o.setdefault("end", 330)
    o["mouse_nounplug"] = True
    m, lines, end = _orig_timeline(2, o)
    m.ev = [e for e in m.ev if not (e[0] in (8.0, 9.0, 10.0) and e[2] == {"kb_rep": 1, "kb_edge": 1, "kb_fr": 1})]   # R0574's boot-2 demo keys: not R0577's sheet
    rec_i = [n for n, x in enumerate(lines) if x[1].startswith(("[USBH] hid t=765 slot=2 ", "[USBH] hid t=767 slot=2 ", "[USBH] rdesc t=767 slot=2 ", "[USBH] rdesc slot=2 ",
                                                                  "[USBH] dev t=767 slot=2 ", "[USBH] if t=767 slot=2 "))]
    at = rec_i[0]
    lines = [x for n, x in enumerate(lines) if n not in rec_i]
    for k, x in enumerate(J.recv_lines(765, 2)):
        lines.insert(at + k, (0.767, x))
    if opt.get("nohub"):
        lines = [x for x in lines if not x[1].startswith("[USBH] hub ")]
    px = J.PXModel()
    px.add(0.767, walk=2, notjoy=2, dtmax=162)
    if not o.get("nopad") and not o.get("pad_attach_drop"):
        px.add(1.5, mount=1)
    for t_, kw in o.get("px_adj", []):
        px.add(t_, **kw)
    fu = o.get("fu", FU)
    if not o.get("no_user"):
        for j in range(o.get("nkeys", len(KEYS))):
            m.add((fu + 50 * j) / 50.0, "c", kb_rep=2, kb_edge=2, kb_fr=2)
        m.add((fu + 50 * 11) / 50.0, "c", kb_led_sent=1, kb_led_ok=1); m.add((fu + 50 * 16) / 50.0, "c", kb_led_sent=1, kb_led_ok=1)
        for j in range(o.get("nptr", 24)):
            m.add((fu + 2000 + 10 * j) / 50.0, "c", pt_rep=1, pt_fr=1)
        if o.get("nptr", 24):
            m.add((fu + 2300) / 50.0, "c", pt_rep=4, pt_fr=4)
        if o.get("njoy", 14):
            m.add((fu + 3000) / 50.0, "c", pd_chg=o.get("njoy", 14))
    for t_, kw in o.get("kb_extra", []):
        m.add(t_, "c", **kw)
    for t in o.get("epst", ()):
        lines += J.epst_batch(t)
    for t, x in o.get("extra_lines", []):
        lines.append((t, x))
    for f, t in record2(o):
        lines.append((f / 50.0 + 1e-6, "[BI] %d:%d %s" % (f, (f * 7) % 313, t)))
    for f in range(0, end * 50, 1):
        lines.append((f / 50.0 + 2e-6, "[BH] %d %d %d 312 0 %016x 0 0 %016x %016x" % (f, f, 2 + 312 * f, (f * 0x9E3779B97F4A7C15) & (2 ** 64 - 1), f * 77, f * 91)))
        lines.append((f / 50.0 + 3e-6, "[BF] %d %016x 312 %016x" % (f, (f * 0xBF58476D1CE4E5B9) & (2 ** 64 - 1), f * 13)))
    for f in o.get("bk", ()):
        lines.append((f / 50.0 + 4e-6, "[BK] %d:0" % f))
    L = ["", BANNER2, "=== Aminds R0374 - Target Configuration ===",
         "[R0463] sd: fw=0x7 clk=1", "[R0463] sd: init ok base=100000000Hz mbox=1 id=400000Hz data=25000000Hz ver=2 ocr=0x1 rca=0x2 us=900",
         "[R0463] storage: loaded %s bytes=901120 clusters=1760 sectors=1760 stop=700000us sha256=%s" % (SHELL, "ff2ad815" + "c3" * 28), "[R0463] sd: inserted df0 generation=0"] + \
        (o["xd_head"] if o.get("xd_head") else XD_HEAD) + \
        ["[BM] medium_id=1234567890abcdef insert_us=3901", "[BM] df1 medium_id=%s insert_us=3905" % o.get("df1_fnv_in_log", FNV1), "[R0449 KS] ROM sha256 ...",
         "[USBH] > B8 start", "[USBH] boot start=1 t_us=1234567"]
    ts = list(range(5, end + 1, 5))
    out, k = [], 0
    pend = sorted(lines, key=lambda e: e[0])
    for n, t in enumerate(ts):
        while k < len(pend) and pend[k][0] <= t:
            out.append(pend[k][1]); k += 1
        line = I.status_line(1, t, m, o, n)
        lag = o.get("lag", I.LAGS[n % len(I.LAGS)])
        if o.get("torn", {}).get(t):
            tok = " px: -"
        else:
            tok = J.px_token(px.state(max(0.0, t - lag)))
        mm = re.search(r" pd: (?:-|rep=\d+ chg=\d+ lost=\d+ drop=\d+ hold=\d+ mnt=\d+/\d+ unsup=\d+ named=\d+ other=\d+ map=\d+)", line)
        line = line[:mm.end()] + tok + line[mm.end():]
        out.append(h_line(line, o, t))
    out += [x for _, x in pend[k:]]
    L += out
    if o.get("edit"):
        L = o["edit"](L)
    if o.get("drain", 1):
        L = J.drain_flow(L)
    if o.get("post"):
        L = o["post"](L)
    return L


# ---------------------------------------------------------------- the Oracle's fixture outputs (tools/board_compare.sh's grammar, board_compare_exit.sh's EXIT line)
N_GOOD = 16400


def cmp_pass(n=N_GOOD, bk=None, bf=True):
    return (["BF: %d lines equal, 1 not compared" % (n - 1)] if bf else []) + ["PASS over %d fields%s (script 41000 events, host %d fields)" % (n, (", comparison stopped at [BK] at field %d" % bk) if bk else "", n + 2), "EXIT 0"]


def cmp_fail(k, bf=False):
    return ["FAIL at %s: frame %d differs (board 0x1111, host 0x2222)" % (("[BF] %d" % k) if bf else ("field %d" % k), k), "EXIT 1"]


def cmp_damaged(k):
    return ["DAMAGED at field %d: the [BH] line's check is not its text's" % k, "BF: %d lines equal, 0 not compared" % (k - 1), "PASS over %d fields (script 30000 events, host %d fields)" % (k, k + 2), "EXIT 3"]


CMP_REFUSED = ["REFUSED: the capture's build id 7777777777777777777777777777777777777777 is not refexport_xd --version's", "EXIT 2"]


# ---------------------------------------------------------------- the classifier
def classify(boot, L, ans=None, cmp=None, skip="", **kw):
    """boot 1 or 2 alone, through read_s3.read_boot -> dict"""
    d = tempfile.mkdtemp(prefix="s3_inj.", dir=os.environ.get("TMPDIR"))
    p = os.path.join(d, R3.LOGNAME[boot]); pc = os.path.join(d, "r0577_s3_h.cmp.out")
    eol = kw.get("eol", "\n")
    open(p, "wb").write((eol.join(L) + ("" if kw.get("noeol") else eol)).encode("latin-1") + kw.get("tail", b""))
    open(pc, "w").write("\n".join(cmp_pass() if cmp is None else cmp) + "\n")
    files = {}
    if kw.get("img"):
        q = os.path.join(d, "kernel.img"); open(q, "wb").write(kw["img"]); files = {boot: {"img": q}}
    a = {"df0_f": DF0F, "shell": SHELL, "wb": WB, "game": GAME, "df1": DF1, "swap": SWAP, "df1_fnv": kw.get("fnv", FNV1), "hcmp": pc,
         "ans": {k: R3.norm(v) for k, v in dict(YESQ if ans is None else ans).items()}, "skip": {boot: set(skip)}, "files": files}
    pin_saved = dict(R3.PIN[boot])
    if kw.get("pin_ok") and kw.get("img"):
        R3.PIN[boot]["img"] = R3.sha_of(os.path.join(d, "kernel.img"))
    try:
        v, rows, hk, info, facts = R3.read_boot(p, boot, a)
    finally:
        R3.PIN[boot] = pin_saved
        for f in os.listdir(d):
            os.unlink(os.path.join(d, f))
        os.rmdir(d)
    causes = {r.split()[1].rstrip(":") for r in rows if r.startswith("FAIL-ROW ")}
    held = {r.split()[1] for r in rows if r.startswith("NOT-JUDGED ")}
    hyp = R3.hypotheses({boot: (v, rows, hk, info, facts)}, a["ans"]) if kw.get("hyp") else {}         # HP1-HP8 over this boot alone, only for a case that declares them
    return {"st": v["st"], "cause": v["cause"], "why": v["why"], "causes": causes, "held": held, "rows": rows, "info": info, "facts": facts, "hyp": hyp}


def Q(**kw):
    a = dict(YESQ); a.update(kw); return a


def sub(L, old, new):
    out = [l.replace(old, new) for l in L]
    assert out != L, old
    return out


def drop(L, pred):
    out = [l for l in L if not pred(l)]
    assert len(out) != len(L)
    return out


def st_edit(fn, t0=0, t1=10 ** 9):
    return lambda L: [I._st(l, fn, t0, t1) for l in L]


def last_status_edit(fn):
    def ed(L):
        k = max(i for i, l in enumerate(L) if l.startswith("[R0449 KS] t="))
        L = list(L); L[k] = fn(L[k]); return L
    return ed


def recv_cold_drop(L):
    """the receiver leaves the bus during its COLD if1 descriptor request (rd=dropped; the board's own order: the hub's port connects, then the port's reset, then the requests), comes back
    and is enumerated unasked (rd=skip; its keyboard not mounted, no walk)"""
    out = []
    for l in L:
        if l.startswith(("[USBH] hid t=766 slot=2 if=1 ", "[USBH] hid t=766 slot=2 if=2 ", "[USBH] rdesc t=766 slot=2 ", "[USBH] padcls t=766 slot=2 ", "[USBH] dev t=767 slot=2 ", "[USBH] if t=767 slot=2 ")):
            continue
        if l.startswith("[USBH] hid t=765 slot=2 if=0 "):
            out += ["[USBH] port t=747 hub=0.3 ev=reset speed=fs st=0x0103 ch=0x0010 #18", l, "[USBH] hid t=766 slot=2 if=1 rd=dropped cc=4 #124",
                    "[USBH] port t=766 hub=0.3 ev=disconnect speed=- st=0x0100 ch=0x0001 #125", "[USBH] gone t=767 slot=2 reason=detach xfer=0 #126",
                    "[USBH] port t=1766 hub=0.3 ev=connect speed=- st=0x0101 ch=0x0001 #127"] + ["[USBH] hid t=2066 slot=2 if=%d rd=skip #%d" % (k, 128 + k) for k in range(3)] + \
                   ["[USBH] dev t=2068 slot=2 id=3 addr=3 speed=fs root=1 route=0x00003 parent=0.3 vid=0x3151 pid=0x4011 bcd=0x0200 cls=0/0/0 mps0=64 cfg=1 len=84 #37",
                    "[USBH] if t=2068 slot=2 if=0 cls=3/1/1 ep=0x81 mps=8 bint=1 ival=3 ring=A ce=1 #38", "[USBH] if t=2068 slot=2 if=1 cls=3/0/0 ep=0x82 mps=16 bint=1 ival=3 ring=B ce=1 #39",
                    "[USBH] if t=2068 slot=2 if=2 cls=3/0/0 ep=0x83 mps=8 bint=1 ival=3 ring=C ce=1 #40"]
            continue
        out.append(l)
    return out


# ---------------------------------------------------------------- the cases
def cases():
    C = []

    def case(fid, label, boot, build, **exp):
        C.append((fid, label, boot, build, exp))
    # ---- the healthy logs (MD-R1; DS-11.4 (a), (d), (f1))
    case("G1", "a good boot 1 (the pair; drain-faithful; his q1-q16 si)", 1, lambda: (good1(), Q(), None), st="PASS",
         rows=["MENU opened 4 time(s)", "REQUESTS DF0 3", "DF1 swap of prova_r0572.adf: eject yes, load yes, insert yes", "LED led=3/3/0/0", "DRAIN idle", "TORN 0 of", "expected px_walk 2"])
    case("MD-R1", "a good boot 2 (H+U): the mount, floor and repeat lines in Q, the drain-faithful [USBH] records with [BH]/[BI]/[BF] between every pair of status lines (DS-11.4 (a), (b)): PASS",
         2, lambda: (good2(), Q(), None), st="PASS", rows=["ORACLE PASS", "DRAIN idle", "expected px_walk 2", "REMOVED RULE-L"])
    case("F1", "(f1, 2a C2-1) the good boot 2, whose repeat `pad status 1` lines run up to the first user-kind line: the quiet length is %d fields (hand-derived: 3085 - max(80, 82, 85)), "
         "measured from the FIRST `pad status 1`: PASS" % QUIET_GOOD, 2, lambda: (good2(), Q(), None), st="PASS", rows=["the quiet length %d fields" % QUIET_GOOD])
    case("D", "(d, C-7) an H status line with lead_min_us=-189886 (R0572 c2b's form) reads no RULE-L row in boot 2: PASS, RULE-L removed by name", 2,
         lambda: (good2(lead={15: -189886}), Q(), None), st="PASS", rows=["REMOVED RULE-L"], absent_rows=["FAIL-ROW RULE-L"])
    case("D", "(d) the same line with ratio=96 on two lines and the floor running: the pair rules read the true interval, PASS", 2, lambda: (good2(lead={15: -189886}, ratio={15: 96, 20: 96}), Q(), None),
         st="PASS")
    # ---- the Oracle's outcomes (DS-5.13; MD-R2, MD-R3; DS-11.4 (a))
    case("MD-R2", "the first `key make` moved to 2,000 fields after the latest mount line's first occurrence: INVALID ORACLE-COVERAGE (the quiet length 2000)", 2,
         lambda: (good2(extra_bi=[(85 + 2000, "key make 20"), (85 + 2010, "key break 20")]), Q(), None), st="INVALID", cause="ORACLE-COVERAGE", why=["quiet length is 2000"])
    case("MD-R3", "a .cmp.out FAIL at field 1500 (below the first user line 3085, the floor lines around it): FAIL PERTURBED, never AFTER-INPUT", 2, lambda: (good2(), Q(), cmp_fail(1500)),
         st="FAIL", causes={"PERTURBED"})
    case("ORACLE", "FAIL at field 3084 (the field just below the first user line): FAIL PERTURBED", 2, lambda: (good2(), Q(), cmp_fail(3084)), st="FAIL", causes={"PERTURBED"})
    case("ORACLE", "FAIL at field 3085 (the first user line's own field): FAIL AFTER-INPUT, phase T", 2, lambda: (good2(), Q(), cmp_fail(3085)), st="FAIL", causes={"AFTER-INPUT"}, why=["phase T"])
    case("ORACLE", "FAIL at field 5200 (after the first mouse move): FAIL AFTER-INPUT, phase M", 2, lambda: (good2(), Q(), cmp_fail(5200)), st="FAIL", causes={"AFTER-INPUT"}, why=["phase M"])
    case("ORACLE", "FAIL at [BF] 6200 (the frame hash in phase J): FAIL AFTER-INPUT, phase J", 2, lambda: (good2(), Q(), cmp_fail(6200, bf=True)), st="FAIL", causes={"AFTER-INPUT"}, why=["phase J"])
    case("ORACLE", "DAMAGED at field 16000 with the compared part covering every user line: the part compared PASSES (not INVALID)", 2, lambda: (good2(), Q(), cmp_damaged(16000)), st="PASS",
         rows=["ORACLE PASS"])
    case("ORACLE", "DAMAGED at field 4000 (the mouse and joystick lines not compared): INVALID ORACLE-DAMAGED", 2, lambda: (good2(), Q(), cmp_damaged(4000)), st="INVALID", cause="ORACLE-DAMAGED")
    case("ORACLE", "REFUSED (EXIT 2: the build id): INVALID ORACLE-REFUSED", 2, lambda: (good2(), Q(), CMP_REFUSED), st="INVALID", cause="ORACLE-REFUSED")
    case("ORACLE", "a .cmp.out with no EXIT line (R0542's rule): FAIL ORACLE-NO-EXIT", 2, lambda: (good2(), Q(), cmp_pass()[:-1]), st="FAIL", causes={"ORACLE-NO-EXIT"})
    case("ORACLE", "EXIT 1 with no field named: FAIL ORACLE-FAIL-NOFIELD (decision D6: never guessed)", 2, lambda: (good2(), Q(), ["FAIL: something", "EXIT 1"]), st="FAIL",
         causes={"ORACLE-FAIL-NOFIELD"})
    case("ORACLE", "PASS stopped at a [BK] at field 16001, after the last user line: PASS", 2, lambda: (good2(bk=(16001,)), Q(), cmp_pass(16000, bk=16001)), st="PASS")
    case("ORACLE", "a [BK] at field 4000, before the last user line (a reset in the boot): INVALID ORACLE-COVERAGE (iv)", 2, lambda: (good2(bk=(4000,)), Q(), cmp_pass(3999, bk=4000)),
         st="INVALID", cause="ORACLE-COVERAGE", why=["(iv)", "(i)"])
    case("ORACLE", "PASS over 6000 fields (the joystick lines not compared): INVALID ORACLE-COVERAGE (i)", 2, lambda: (good2(), Q(), cmp_pass(6000)), st="INVALID", cause="ORACLE-COVERAGE", why=["(i)"])
    case("ORACLE", "PASS with 19 key make/break lines only: INVALID ORACLE-COVERAGE (iii)", 2, lambda: (good2(nkeys=9), Q(), None), st="INVALID", cause="ORACLE-COVERAGE", why=["18 key make/break"])
    case("ORACLE", "PASS with 9 user-kind pointing lines (the floor's `mouse btn 0` does not count): INVALID ORACLE-COVERAGE (iii)", 2, lambda: (good2(nptr=7), Q(), None), st="INVALID",
         cause="ORACLE-COVERAGE", why=["pointing lines"])
    case("ORACLE", "PASS with one `joy sw` != 0 line: INVALID ORACLE-COVERAGE (iii)", 2, lambda: (good2(njoy=2), Q(), None), st="INVALID", cause="ORACLE-COVERAGE", why=["joy sw"])
    case("ORACLE", "PASS without the 'BF:' line: INVALID ORACLE-COVERAGE (vi)", 2, lambda: (good2(), Q(), cmp_pass(bf=False)), st="INVALID", cause="ORACLE-COVERAGE", why=["(vi)"])
    case("C3-6", "a bumped desk: an optical drift's `mouse dx 1` at field 2700 (quiet 2615 >= 2500): nothing changes, PASS", 2, lambda: (good2(extra_bi=[(2700, "mouse dx 1")]), Q(), None), st="PASS")
    case("C3-6", "a bumped desk at field 2000 (quiet 1915 < 2500): INVALID ORACLE-COVERAGE", 2, lambda: (good2(extra_bi=[(2000, "mouse dx 1")]), Q(), None), st="INVALID", cause="ORACLE-COVERAGE")
    # ---- MOUNT-RECORD (B-1; 2a C2-1, (f2); 2b N3-1)
    case("F2", "(f2) the first `pad status 1` removed (the repeats kept) while the counters show the mouse mounted: FAIL MOUNT-RECORD", 2, lambda: (good2(no_mount_mouse=1), Q(), None),
         st="FAIL", causes={"MOUNT-RECORD"})
    case("MOUNT", "the keyboard's `key status 1` absent, kb_mount 1: FAIL MOUNT-RECORD", 2, lambda: (good2(no_mount_kbd=1), Q(), None), st="FAIL", causes={"MOUNT-RECORD"})
    case("MOUNT", "the Competition Pro's `pad status 3` absent, pd_mount 1: FAIL MOUNT-RECORD", 2, lambda: (good2(no_mount_pad=1), Q(), None), st="FAIL", causes={"MOUNT-RECORD"})
    case("N3-1", "a `mouse btn 0` before the mouse's mount line by the bridge's gap rule (kbd_seq_gaps 1): FAIL IP4 and MOUNT-RECORD, its text printing kbd_seq_gaps and in_refused", 2,
         lambda: (good2(floor_from=79, seq_gaps=1), Q(), None), st="FAIL", causes={"IP4", "MOUNT-RECORD"}, why=["kbd_seq_gaps 1"])
    case("MOUNT", "a second `key status 1` (a re-enumeration): INFORMATION, PASS", 2, lambda: (good2(extra_bi=[(1000, "key status 1")]), Q(), None), st="PASS", info=["more than one `key status 1`"])
    # ---- U-IDLE
    case("U-IDLE", "core 3 not shown live: no hub record (the enumeration's records lost): INVALID U-IDLE", 2, lambda: (good2(nohub=1), Q(), None), st="INVALID", cause="U-IDLE")
    case("U-IDLE", "a U-IDLE with a FAIL: the mouse not enumerated (R0574's MOUSE-NOT-ATTACHED first)", 2, lambda: (good2(nomouse=1, no_mount_mouse=1, floor_from=10 ** 6, nptr=0), Q(), None), st="FAIL",
         causes={"MOUSE-NOT-ATTACHED", "PTR-PROT", "PTR-NO-REPORT"})
    # ---- the drain (C-6; DS-11.2 (2), (3))
    case("C-6", "a DRAINED H+U log with [BH]/[BI]/[BF] between every pair of status lines reads idle: PASS (the good boot 2)", 2, lambda: (good2(), Q(), None), st="PASS", rows=["DRAIN idle"])
    case("C-6", "the same with one `[USBH] dev` record after the last status line: INVALID LOG-NOT-DRAINED", 2,
         lambda: (good2(post=lambda L: L + ["[USBH] dev t=330100 slot=5 id=6 addr=6 speed=fs root=1 route=0x00004 parent=0.4 vid=0x1209 pid=0x0001 bcd=0x0100 cls=0/0/0 mps0=64 cfg=1 len=41 #300"]), Q(), None),
         st="INVALID", cause="LOG-NOT-DRAINED")
    case("C-6", "boot 1: the log ends 10 s after step g (the replug's records still queued): INVALID LOG-NOT-DRAINED", 1, lambda: (good1(end=160), Q(), None), st="INVALID", cause="LOG-NOT-DRAINED")
    case("C-6", "boot 1 with core 3's epst batches at 60..300 s (one printed after the last status line): PASS", 1, lambda: (good1(epst=(60, 120, 180, 240, 300)), Q(), None), st="PASS")
    case("CUT", "boot 1: the last status line cut mid-line: dropped, INFORMATION, PASS", 1, lambda: (good1(post=lambda L: L[:-1] + [L[-1][:300]]), Q(), None), st="PASS", noeol=True,
         info=["CUT MID-LINE"])
    case("CUT", "boot 2: a `[USBH] padcls` record cut at the very end: INVALID LOG-NOT-DRAINED", 2, lambda: (good2(post=lambda L: L + ["[USBH] padcls t=331000 slot=2 if=2 coll=0/0 verdict=notj"]), Q(), None),
         st="INVALID", cause="LOG-NOT-DRAINED", noeol=True)
    case("CUT", "boot 2: a `[BI]` line cut at the very end (not a ring record): dropped, PASS", 2, lambda: (good2(post=lambda L: L + ["[BI] 16499:12 mouse b"]), Q(), None), st="PASS", noeol=True)
    case("ORDER", "boot 1: not drained AND a FATAL: FAIL FATAL first", 1, lambda: (good1(end=160, edit=lambda L: L[:30] + ["[FATAL] x"] + L[30:]), Q(), None), st="FAIL", causes={"FATAL"})
    # ---- TORN-DENSE (R-S3B-READER-TORN; DS-11.2 (4))
    case("TORN", "boot 1: three consecutive torn lines: FAIL TORN-DENSE", 1, lambda: (good1(torn={60: 1, 65: 1, 70: 1}), Q(), None), st="FAIL", causes={"TORN-DENSE"})
    case("TORN", "boot 2: three consecutive torn lines (the usb field of the H line): FAIL TORN-DENSE", 2, lambda: (good2(torn={60: 1, 65: 1, 70: 1}), Q(), None), st="FAIL", causes={"TORN-DENSE"})
    case("TORN", "boot 2: one torn line: PASS, counted", 2, lambda: (good2(torn={60: 1}), Q(), None), st="PASS", rows=["TORN 1 of"])
    case("TORN", "boot 2: the last status line torn: FAIL TORN-DENSE", 2, lambda: (good2(torn={330: 1}), Q(), None), st="FAIL", causes={"TORN-DENSE"})
    # ---- the capture (DS-10.8)
    case("CAPTURE", "boot 1: a late capture (a line before the banner): INVALID CAPTURE-LATE", 1, lambda: (["[R0449 KS] t=385s frame=1"] + good1()[1:], Q(), None), st="INVALID", cause="CAPTURE-LATE")
    case("CAPTURE", "boot 2: a late capture (the banner missing): INVALID CAPTURE-LATE", 2, lambda: (drop(good2(), lambda l: l.startswith("=== Aminds IMAGE")), Q(), None), st="INVALID", cause="CAPTURE-LATE")
    case("CAPTURE", "boot 1: two banners (the board rebooted): INVALID REBOOTED", 1, lambda: (good1()[:200] + [BANNER1] + good1()[200:], Q(), None), st="INVALID", cause="REBOOTED")
    case("IMAGE", "boot 2: the banner without board-hash=on (the missing hash tag): INVALID WRONG-IMAGE", 2, lambda: (sub(good2(), " board-hash=on id=" + "7" * 40, ""), Q(), None), st="INVALID", cause="WRONG-IMAGE")
    case("IMAGE", "boot 2: the banner with flip-core=on: INVALID WRONG-IMAGE", 2, lambda: (sub(good2(), " smp-cores=on disk-menu=on", " smp-cores=on flip-core=on disk-menu=on"), Q(), None), st="INVALID",
         cause="WRONG-IMAGE")
    case("IMAGE", "boot 1: the banner without ext-drives=on (R0576's image): INVALID WRONG-IMAGE", 1, lambda: (sub(good1(), " ext-drives=on", ""), Q(), None), st="INVALID", cause="WRONG-IMAGE")
    case("IMAGE", "boot 1: the banner without usb-pad=on: INVALID WRONG-IMAGE", 1, lambda: (sub(good1(), " usb-pad=on", ""), Q(), None), st="INVALID", cause="WRONG-IMAGE")
    case("IMAGE", "boot 1: the banner names r0575-f (the RP2040 image): INVALID WRONG-IMAGE", 1, lambda: (sub(good1(), "IMAGE: r0577-f", "IMAGE: r0575-f"), Q(), None), st="INVALID", cause="WRONG-IMAGE")
    case("IMAGE", "boot 2: the H image of boot 1's name: INVALID WRONG-IMAGE", 2, lambda: (sub(good2(), "IMAGE: r0577-h", "IMAGE: r0577-f"), Q(), None), st="INVALID", cause="WRONG-IMAGE")
    case("SHA", "boot 1: the kernel file he booted is not the delivered one (--img-f): INVALID WRONG-SHA", 1, lambda: (good1(), Q(), None), st="INVALID", cause="WRONG-SHA", img=b"not the image")
    case("SHA", "boot 1: the kernel file equal to the pin: PASS", 1, lambda: (good1(), Q(), None), st="PASS", img=b"the delivered image", pin_ok=True)
    case("USB", "boot 2: no '[USBH] boot start=' line: INVALID NO-USB-BOOT", 2, lambda: (drop(good2(), lambda l: l.startswith("[USBH] boot start=")), Q(), None), st="INVALID", cause="NO-USB-BOOT")
    case("USB", "boot 2: '[USBH] boot start=0' (core 3's bring-up failed): FAIL USB-START (kept, before U-IDLE)", 2, lambda: (sub(good2(), "[USBH] boot start=1", "[USBH] boot start=0"), Q(), None),
         st="FAIL", causes={"USB-START"})
    # ---- the card and the diskettes (R0572's rows; WRONG-DISKETTE kept in its power-on forms, 2b C3-4)
    case("CARD", "boot 1: drives.txt refused (absent - profile a500_pal): INVALID WRONG-CARD", 1,
         lambda: (good1(xd_head=["[XD] drives.txt: absent - profile a500_pal", "[XD] boot stop=23315us"]), Q(), None), st="INVALID", cause="WRONG-CARD")
    case("CARD", "boot 2: drives.txt not boot 2's: INVALID WRONG-CARD", 2, lambda: (good2(xd_head=["[XD] drives.txt: absent - profile a500_pal", "[XD] boot stop=23315us"]), Q(), None),
         st="INVALID", cause="WRONG-CARD")
    case("DISK", "boot 1: DF1's power-on diskette is another (TOKI.ADF): INVALID WRONG-DISKETTE (R0572's :85)", 1, lambda: (sub(good1(), "[XD] df1 power-on: ARKANOID.ADF[R0463] storage: loaded ARKANOID.ADF",
                                                                                                                          "[XD] df1 power-on: TOKI.ADF[R0463] storage: loaded TOKI.ADF"), Q(), None), st="INVALID", cause="WRONG-DISKETTE")
    case("DISK", "boot 2: the banner's disk= is not the Shell diskette (R0574's power-on form, read_s3b.py:426, kept): INVALID WRONG-DISKETTE", 2,
         lambda: (sub(good2(), "disk=Wb13_Shell_R0573.adf board-hash", "disk=Wb13_1.adf board-hash"), Q(), None), st="INVALID", cause="WRONG-DISKETTE")
    case("DISK", "boot 2: DF1's [BM] medium_id is not ARKANOID.ADF's (R0572's :96, kept): INVALID WRONG-DISKETTE", 2, lambda: (good2(df1_fnv_in_log="0123456789abcdef"), Q(), None), st="INVALID",
         cause="WRONG-DISKETTE")
    case("SD", "boot 1: an SD line refused before the machine ran: INVALID SD-ERROR", 1, lambda: (sub(good1(), "[R0463] sd: inserted df1 generation=0", "[R0463] sd: read refused cmd=17"), Q(), None),
         st="INVALID", cause="SD-ERROR")
    # ---- boot 1's menu by the USB keyboard (C-8; DS-10.9; 2a N2-7; 2b C3-5)
    case("MENU", "boot 1: no 'menu opened' line at all: FAIL MENU-NOT-OPENED (R0574's row, inherited)", 1, lambda: (drop(good1(), lambda l: l.startswith(R3.MENU_OPEN)), Q(), None), st="FAIL",
         causes={"MENU-NOT-OPENED"})
    case("MENU", "boot 1: the menu opened and NO request (every choice missing): FAIL MENU-NO-CHOICE", 1,
         lambda: (drop(good1(), lambda l: bool(R3.REQ0.match(l) or R3.REQ1.match(l))), Q(), None), st="FAIL", causes={"MENU-NO-CHOICE"})
    case("MENU", "boot 1: two DF0 requests in all (step b's missing): FAIL MENU-NO-CHOICE (count-based)", 1, lambda: (good1(no_shell_req=1), Q(), None), st="FAIL", causes={"MENU-NO-CHOICE"})
    case("MENU", "boot 1: DF1's request missing (step d's choice not made): FAIL MENU-NO-CHOICE", 1, lambda: (good1(no_df1_req=1), Q(), None), st="FAIL", causes={"MENU-NO-CHOICE"})
    case("MENU", "boot 1: step b's DF0 request names his Workbench instead of the Shell diskette (three DF0 requests in all): INVALID WRONG-DISKETTE, not FAIL (2b, C3-5)", 1,
         lambda: (good1(shell_name=WB), Q(), None), st="INVALID", cause="WRONG-DISKETTE")
    case("MENU", "boot 1: step d's DF1 request names another diskette (TOKI.ADF): INVALID WRONG-DISKETTE", 1, lambda: (good1(swap_name="TOKI.ADF"), Q(), None), st="INVALID", cause="WRONG-DISKETTE")
    case("MENU", "boot 1: an extra F12 with no choice (a fifth 'menu opened' line): nothing changes, PASS (anchored by request lines, 2a N2-7)", 1,
         lambda: (good1(extra_lines=[(60.0, "[R0564] menu opened at field 3000"), (60.5, "[R0564] menu closed at field 3010")]), Q(), None), st="PASS")
    case("MENU", "boot 1: his q3 no (F12 did not open the menu): FAIL MENU-KEYS", 1, lambda: (good1(), Q(q3="no"), None), st="FAIL", cause="MENU-KEYS")
    case("RESET", "boot 1: a request and no reset after it (step b) with q5 no: FAIL RESET-KEYS", 1, lambda: (good1(resets=(40, 110)), Q(q5="no"), None), st="FAIL", causes={"RESET-KEYS"})
    case("RESET", "boot 1: the same with q5 si: INVALID ORDER (a reset before the request; was NO-RESET-AFTER-SWAP)", 1, lambda: (good1(resets=(40, 110)), Q(), None), st="INVALID", cause="ORDER")
    case("RESET", "boot 1: every reset in the log and q5 no: FAIL RESET-KEYS (his answer, (4))", 1, lambda: (good1(), Q(q5="no"), None), st="FAIL", cause="RESET-KEYS")
    case("SWAP", "boot 1: the menu refused DF1's request ('[R0572] df1 disk change NOT taken'): FAIL MENU-REFUSED (R0572's row)", 1, lambda: (good1(df1_refused=1), Q(), None), st="FAIL",
         causes={"MENU-REFUSED"})
    case("SWAP", "boot 1: R0572's KEPT warning on the DF1 swap: FAIL KEPT-WARNING", 1,
         lambda: (good1(extra_lines=[(29.15, "[R0479] df1 WARNING: the outgoing diskette has sectors that did NOT reach the card - the swap is REFUSED so they are not lost; the diskette goes back in")]), Q(), None),
         st="FAIL", causes={"KEPT-WARNING"})
    case("SWAP", "boot 1: the Shell's swap not loaded (its load line missing): FAIL MENU-REFUSED (MINOR-4: was INVALID SWAP-NOT-LOADED; DS-10.8 does not list it)", 1,
         lambda: (drop(good1(), lambda l: l.startswith("[R0463] storage: loaded %s bytes" % SHELL)), Q(), None), st="FAIL", causes={"MENU-REFUSED"})
    # ---- the keyboard, the LED, the ring (decisions D1, D2)
    case("LED", "boot 1: the Caps Lock LED requests NOT acknowledged (led_fail): FAIL LED-NOT-ACK", 1, lambda: (good1(led_fail=1), Q(), None), st="FAIL", causes={"LED-NOT-ACK"})
    case("LED", "boot 1: his q8 no with the requests acknowledged: INFORMATION, PASS (R-USB-KBD-LEDDEV)", 1, lambda: (good1(), Q(q8="no"), None), st="PASS", info=["R-USB-KBD-LEDDEV"])
    case("LED", "boot 1: no Caps Lock request after the mount (led_ok 1): FAIL LED-NOT-ACK", 1, lambda: (good1(led=0), Q(), None), st="FAIL", causes={"LED-NOT-ACK"})
    case("LED", "boot 1: step c declared skipped with no LED request: LED-NOT-ACK held, INVALID SKIPPED-STEP", 1, lambda: (good1(led=0), Q(), None, "c"), st="INVALID", cause="SKIPPED-STEP",
         held={"LED-NOT-ACK"})
    case("RING", "boot 1: wr - rd = 10 on the last status line (two frames in flight): PASS (decision D1)", 1,
         lambda: (good1(post=last_status_edit(lambda x: re.sub(r" wr=(\d+)", lambda m: " wr=%d" % (int(m.group(1)) + 10), x, count=1))), Q(), None), st="PASS")
    case("RING", "boot 2: wr - rd = 15 on the last status line (wr ahead of rd and wire_rd by three frames): FAIL KB-RING-END", 2,
         lambda: (good2(post=last_status_edit(lambda x: re.sub(r" wr=(\d+)", lambda m: " wr=%d" % (int(m.group(1)) + 15), x, count=1))), Q(), None), st="FAIL", causes={"KB-RING-END"})
    # ---- the Competition Pro and step g (G3-3, the coordinator's decision 2026-12-02, replacing D4: DS-10.9's row "the joystick unplug | INVALID (step g not in the log)")
    notrace = lambda **k: good1(pad_noreplug=1, pad_g="notrace", px_adj=[(150.0, {"unmount": -1})], **k)
    case("G3-3", "boot 1: step g not done, not declared, NO trace in the log (enumerated once, pd mnt 1/0, px mnt 1/0, dm_orphan 0): PAD-NOT-ATTACHED held, INVALID CPRO-NOT-REPLUGGED, HP6 NOT-REACHED",
         1, lambda: (notrace(), Q(), None), st="INVALID", cause="CPRO-NOT-REPLUGGED", held={"PAD-NOT-ATTACHED"}, hk={"HP6": "NOT-REACHED"},
         rows=["NOT-JUDGED PAD-NOT-ATTACHED (step g not in the log (G3-3))"], absent_rows=["FAIL-ROW "])
    case("G3-3", "boot 1: no trace of step g and his q15 no (the Pi may not have seen an unplug): FAIL ANSWER-JOY-STACCO (his answer is not held), PAD-NOT-ATTACHED held", 1,
         lambda: (notrace(), Q(q15="no"), None), st="FAIL", causes={"ANSWER-JOY-STACCO"}, held={"PAD-NOT-ATTACHED"}, hk={"HP6": "NOT-REACHED"})
    case("G3-3", "boot 1: no trace of step g and his q16 no: FAIL ANSWER-JOY-RICOLLEGO (his answer is not held), PAD-NOT-ATTACHED held", 1,
         lambda: (notrace(), Q(q16="no"), None), st="FAIL", causes={"ANSWER-JOY-RICOLLEGO"}, held={"PAD-NOT-ATTACHED"})
    case("G3-3", "boot 1: no trace of step g and his q14 no (not a question of step g): INVALID CPRO-NOT-REPLUGGED first ((3) before (4), as for every INVALID)", 1,
         lambda: (notrace(), Q(q14="no"), None), st="INVALID", cause="CPRO-NOT-REPLUGGED", held={"PAD-NOT-ATTACHED"})
    case("G3-3", "boot 1: step g's unplug in the log without the re-plug's mount (pd mnt 1/1, px 1/1; undeclared): an incomplete trace, FAIL PAD-NOT-ATTACHED and PX-MOUNT, nothing held", 1,
         lambda: (good1(pad_noreplug=1), Q(), None), st="FAIL", causes={"PAD-NOT-ATTACHED", "PX-MOUNT"}, absent_rows=["NOT-JUDGED PAD-NOT-ATTACHED"])
    case("G3-3", "boot 1: the re-plug's enumeration and mount with no unmount (pd mnt 2/0, px 2/0): an incomplete trace, FAIL (IP6, PX-MOUNT), nothing held", 1,
         lambda: (good1(pad_g="nounplug", px_adj=[(150.0, {"unmount": -1})]), Q(), None), st="FAIL", has={"PX-MOUNT"}, absent_rows=["NOT-JUDGED "])
    case("G3-3", "boot 1: no trace of step g but dm_orphan 1 on the last line (a direction left down): an incomplete trace, FAIL ORPHAN and PAD-NOT-ATTACHED, nothing held", 1,
         lambda: (notrace(post=last_status_edit(lambda x: x.replace(" dm_orphan=0", " dm_orphan=1", 1))), Q(), None), st="FAIL", causes={"ORPHAN", "PAD-NOT-ATTACHED"},
         absent_rows=["NOT-JUDGED PAD-NOT-ATTACHED"])
    case("G3-3", "boot 1: step g declared skipped (the unplug-without-re-plug log): held by his word (D3), INVALID SKIPPED-STEP (unchanged)", 1, lambda: (good1(pad_noreplug=1), Q(), None, "g"),
         st="INVALID", cause="SKIPPED-STEP", held={"PAD-NOT-ATTACHED", "PX-MOUNT"}, rows=["NOT-JUDGED PAD-NOT-ATTACHED (SKIPPED-STEP g)"])
    case("G3-3", "boot 1: step g declared skipped with NO trace in the log: held by his word (D3, not G3-3), INVALID SKIPPED-STEP (unchanged)", 1, lambda: (notrace(), Q(), None, "g"),
         st="INVALID", cause="SKIPPED-STEP", held={"PAD-NOT-ATTACHED"}, rows=["NOT-JUDGED PAD-NOT-ATTACHED (SKIPPED-STEP g)"], absent_rows=["(G3-3)"])
    # ---- blind_review_s3.md (2026-12-02), each finding with its reviewer's input (scratch s3r/adv2.py..adv6.py) as a failing row first
    def menu_first(L):          # F12 pressed before the first status line: rule L reads 0 windows (adv2 A1)
        k = next(i for i, l in enumerate(L) if l.startswith("[R0449 KS] t="))
        return L[:k] + ["[R0564] menu opened at field 50", "[R0564] menu closed at field 60"] + L[k:]

    def cut_before(L, prefix, back=0):
        return L[:next(i for i, l in enumerate(L) if l.startswith(prefix)) - back]

    # MAJOR-1: rule L's minimum (RULE-L-SHORT, INVALID: step a was not long enough)
    case("MAJOR-1", "boot 1: F12 before the first status line (rule L reads 0 windows): INVALID RULE-L-SHORT, never PASS (adv2 A1)", 1, lambda: (menu_first(good1()), Q(), None),
         st="INVALID", cause="RULE-L-SHORT", hk={"HP1": "NOT-REACHED"})
    case("MAJOR-1", "boot 1: 0 windows and lead_min_us -60000 at t=10, after that menu (not rule L's): INVALID RULE-L-SHORT (adv2 A1b)", 1,
         lambda: (menu_first(good1(lead={10: -60000})), Q(), None), st="INVALID", cause="RULE-L-SHORT")
    case("MAJOR-1", "boot 1: step b's F12 at 18 s (three windows, t = 5..15, one under the minimum of four): INVALID RULE-L-SHORT, HP1 NOT-REACHED", 1,
         lambda: (good1(menu_b_at=18.0), Q(), None), st="INVALID", cause="RULE-L-SHORT", rows=["RULE-L 3 windows"], hk={"HP1": "NOT-REACHED"})
    case("MAJOR-1", "boot 1: three windows and a violated one (lead_min_us -6000 at t=10): FAIL RULE-L (a FAIL first)", 1, lambda: (good1(menu_b_at=18.0, lead={10: -6000}), Q(), None),
         st="FAIL", causes={"RULE-L"})
    case("MAJOR-1", "boot 1: four windows (the good log, step b at 20.5 s): PASS, HP1 CONFIRMED", 1, lambda: (good1(), Q(), None), st="PASS", rows=["RULE-L 4 windows"],
         hk={"HP1": "CONFIRMED"})
    # MAJOR-2: DF1's swap lines judged (DS-10.9's row "DF1's tab and the swap into DF1": FAIL MENU-REFUSED, the swap NOT taken)
    case("MAJOR-2", "boot 1: DF1's request with no eject, load or insert (no refusal line), q9 si: FAIL MENU-REFUSED, the swap NOT taken (adv2 A2)", 1,
         lambda: (drop(good1(), lambda l: bool(re.match(r"^\[R0529\] df1 |^\[R0479\] df1 inserted|^\[R0463\] storage: loaded %s" % SWAP, l))), Q(), None), st="FAIL", causes={"MENU-REFUSED"})
    case("MAJOR-2", "boot 1: DF1's request, eject and load, but no '[R0479] df1 inserted: prova_r0572.adf': FAIL MENU-REFUSED", 1,
         lambda: (drop(good1(), lambda l: l.startswith(("[R0479] df1 inserted", "[R0529] df1 insert at"))), Q(), None), st="FAIL", causes={"MENU-REFUSED"})
    case("MAJOR-2", "boot 1: DF1's request with no eject line: FAIL MENU-REFUSED", 1, lambda: (drop(good1(), lambda l: l.startswith("[R0529] df1 eject")), Q(), None), st="FAIL",
         causes={"MENU-REFUSED"})
    case("MAJOR-2", "boot 1: step d declared skipped and no DF1 request: no swap judged, INVALID SKIPPED-STEP", 1, lambda: (good1(no_df1_req=1), Q(), None, "d"), st="INVALID",
         cause="SKIPPED-STEP", absent_rows=["FAIL-ROW MENU-REFUSED"])
    # MAJOR-3: a capture under two minutes (DS-10.8) on a healthy board: INVALID BOOT-NOT-COMPLETED, the truncation-shaped FAILs held; RULE-L never left uncomputed
    case("MAJOR-3", "boot 1: the capture ends before step f's request (under two minutes, the board healthy): INVALID BOOT-NOT-COMPLETED, MENU-NO-CHOICE held (adv2 A3)", 1,
         lambda: (cut_before(good1(), "[R0479] disk change requested: %s" % GAME, 2), Q(), None), st="INVALID", cause="BOOT-NOT-COMPLETED", held={"MENU-NO-CHOICE"})
    case("MAJOR-3", "boot 1: the capture ends before step e's request (the drain-faithful log: its cold records still queued): INVALID LOG-NOT-DRAINED, MENU-NO-CHOICE held (adv2 A3c)", 1,
         lambda: (cut_before(good1(), "[R0479] disk change requested: %s" % WB), Q(), None), st="INVALID", cause="LOG-NOT-DRAINED", held={"MENU-NO-CHOICE"})
    case("MAJOR-3", "boot 1: the capture ends before step e's request, the log drained (drain=0): INVALID BOOT-NOT-COMPLETED, MENU-NO-CHOICE held", 1,
         lambda: (cut_before(good1(drain=0), "[R0479] disk change requested: %s" % WB), Q(), None), st="INVALID", cause="BOOT-NOT-COMPLETED", held={"MENU-NO-CHOICE"})
    case("MAJOR-3", "boot 1: the same with lead_min_us -60000 at t=10 (four windows before the menu): rule L computed on the short log, FAIL RULE-L first (s3b MAJOR-1, note 19.5 (3); "
         "was INVALID, rule L not computed) (adv2 A3b)", 1,
         lambda: (cut_before(good1(lead={10: -60000}, drain=0), "[R0479] disk change requested: %s" % WB), Q(), None), st="FAIL", has={"RULE-L"}, absent_rows=["RULE-L NOT COMPUTED"])
    case("MAJOR-3", "boot 1: the capture ends before step d's request and step c's Caps Lock requests are not in it (led 1/1/0/0): INVALID BOOT-NOT-COMPLETED, MENU-NO-CHOICE and "
         "LED-NOT-ACK held", 1, lambda: (cut_before(good1(led=0, drain=0), "[R0479] df1 disk change requested"), Q(), None), st="INVALID", cause="BOOT-NOT-COMPLETED",
         held={"MENU-NO-CHOICE", "LED-NOT-ACK"})
    case("MAJOR-3", "boot 1: the full log (330 s) with step c's Caps Lock requests absent: FAIL LED-NOT-ACK stands (the log runs past step c)", 1, lambda: (good1(led=0), Q(), None), st="FAIL",
         causes={"LED-NOT-ACK"})
    case("MAJOR-3", "boot 1: under two minutes but step e's request MISSING while step f's is there (not the shape a cut makes): FAIL MENU-NO-CHOICE stands", 1,
         lambda: (cut_before(drop(good1(), lambda l: l.startswith("[R0479] disk change requested: %s" % WB)), "[R0479] inserted: %s" % GAME), Q(), None), st="FAIL",
         causes={"MENU-NO-CHOICE"})
    # blind_review_s3b (2026-12-02; note 19.5 (3)): under two minutes R0574's own FAIL rows are computed and reported first; only the FAILs the early end creates are held, by shape
    def st_all(L, fn):
        return [fn(l) if l.startswith("[R0449 KS] t=") else l for l in L]
    short_e = lambda **k: cut_before(good1(drain=0, **k), "[R0479] disk change requested: %s" % WB)          # T = 30 s, drained, before step e's request (s3r2/p1.py's base)
    short_d = lambda **k: cut_before(good1(drain=0, **k), "[R0564] menu opened at field 1400")                 # T = 25 s, before step d's F12 (s3r2/p2.py's base)
    case("S3B-MAJOR-1", "boot 1 under two minutes, stk=5000 on its status lines: FAIL STACK first (R0574's row computed on the short log; was INVALID BOOT-NOT-COMPLETED) (p1 S1stk)", 1,
         lambda: (st_all(short_e(), lambda l: l.replace(" stk=1856", " stk=5000")), Q(), None), st="FAIL", has={"STACK"})
    case("S3B-MAJOR-1", "boot 1 under two minutes, kb drop=3: FAIL IP4 first (p1 S2drop)", 1,
         lambda: (st_all(short_e(), lambda l: l.replace(" kb: rep=0 short=0 edge=0 fr=1 drop=0", " kb: rep=0 short=0 edge=0 fr=1 drop=3")), Q(), None), st="FAIL", has={"IP4"})
    case("S3B-MAJOR-1", "boot 1 under two minutes, kbd_seq_gaps=4: FAIL IP4 first (p1 S3gaps)", 1,
         lambda: (st_all(short_e(), lambda l: l.replace("kbd_seq_gaps=0", "kbd_seq_gaps=4")), Q(), None), st="FAIL", has={"IP4"})
    case("S3B-MAJOR-1", "boot 1 under two minutes, dm_orphan=2: FAIL ORPHAN first (p1 S4orph)", 1,
         lambda: (st_all(short_e(), lambda l: l.replace("dm_orphan=0", "dm_orphan=2")), Q(), None), st="FAIL", has={"ORPHAN"})
    case("S3B-MAJOR-1", "boot 1 under two minutes, healthy, before step e: INVALID BOOT-NOT-COMPLETED; R0574's rows of the steps not reached (the mouse at e, the pad at f) held with "
         "MENU-NO-CHOICE (p1 S0)", 1, lambda: (short_e(), Q(), None), st="INVALID", cause="BOOT-NOT-COMPLETED", held={"MENU-NO-CHOICE", "PTR-NO-REPORT", "PAD-NO-CHANGE"},
         absent_rows=["RULE-L NOT COMPUTED"])
    case("S3B-MAJOR-1", "boot 1 under two minutes, healthy, ending before step b's F12 (four windows): INVALID BOOT-NOT-COMPLETED; MENU-NOT-OPENED and NO-REPORT (the keyboard not yet used) held", 1,
         lambda: (cut_before(good1(drain=0), "[R0564] menu opened at field 900"), Q(), None), st="INVALID", cause="BOOT-NOT-COMPLETED", held={"MENU-NOT-OPENED", "NO-REPORT"})
    # s3b MINOR-1: the short-log LED hold by shape (the step-c skip predicate: led_ok 1, no stall, no failure)
    case("S3B-MINOR-1", "boot 1 under two minutes before step d, a FAILED LED request (led=2/1/0/1): FAIL LED-NOT-ACK, not held (p2 ledfail)", 1,
         lambda: (st_all(short_d(), lambda l: re.sub(r" led=\d+/\d+/\d+/\d+/\d+", " led=2/1/0/1/0", l)), Q(), None), st="FAIL", has={"LED-NOT-ACK"}, absent_rows=["NOT-JUDGED LED-NOT-ACK"])
    case("S3B-MINOR-1", "boot 1 under two minutes before step d, the mount's own request never acknowledged (led=1/0/0/0): FAIL LED-NOT-ACK (p2 led0)", 1,
         lambda: (st_all(short_d(), lambda l: re.sub(r" led=\d+/\d+/\d+/\d+/\d+", " led=1/0/0/0/0", l)), Q(), None), st="FAIL", has={"LED-NOT-ACK"}, absent_rows=["NOT-JUDGED LED-NOT-ACK"])
    case("S3B-MINOR-1", "boot 1 under two minutes before step d, a stalled LED request (led=2/1/1/0): FAIL LED-NOT-ACK (p2 ledstall)", 1,
         lambda: (st_all(short_d(), lambda l: re.sub(r" led=\d+/\d+/\d+/\d+/\d+", " led=2/1/1/0/0", l)), Q(), None), st="FAIL", has={"LED-NOT-ACK"}, absent_rows=["NOT-JUDGED LED-NOT-ACK"])
    case("S3B-MINOR-1", "boot 1 under two minutes before step d, the Caps Lock requests never reached (led=1/1/0/0): LED-NOT-ACK held, INVALID BOOT-NOT-COMPLETED (p2 led1ok)", 1,
         lambda: (st_all(short_d(), lambda l: re.sub(r" led=\d+/\d+/\d+/\d+/\d+", " led=1/1/0/0/0", l)), Q(), None), st="INVALID", cause="BOOT-NOT-COMPLETED", held={"LED-NOT-ACK"})
    # s3b NIT-2: the menu holds only when the log ends before or within the step
    case("S3B-NIT-2", "boot 1 under two minutes: step d's F12 with no DF1 choice, then step e's F12, the log ends (it ran past step d): FAIL MENU-NO-CHOICE, not held (p4 M1)", 1,
         lambda: (cut_before(good1(drain=0, no_df1_req=1), "[R0479] disk change requested: %s" % WB), Q(), None), st="FAIL", has={"MENU-NO-CHOICE"}, absent_rows=["NOT-JUDGED MENU-NO-CHOICE"])
    case("S3B-NIT-2", "boot 1 under two minutes: DF1's request with no swap lines, then step e's F12 (the log ran past step d): FAIL MENU-REFUSED, not held (p4 M2)", 1,
         lambda: (cut_before(drop(good1(drain=0), lambda l: bool(re.match(r"^\[R0529\] df1 |^\[R0479\] df1 inserted|^\[R0463\] storage: loaded %s" % SWAP, l))),
                             "[R0479] disk change requested: %s" % WB), Q(), None), st="FAIL", has={"MENU-REFUSED"}, absent_rows=["NOT-JUDGED MENU-REFUSED"])
    # s3b NIT-3 (a): "the host run skipped a script event as late" is not a shortfall of the host run (refexport.c:576: the host machine passed the event's frame): placed by field, as before
    case("S3B-NIT-3", "boot 2: 'FAIL at field 900: the host run skipped a script event as late' (the event's frame passed on the host: a placement, not a shortfall): FAIL PERTURBED (unchanged)", 2,
         lambda: (good2(), Q(), ["FAIL at field 900: the host run skipped a script event as late", "EXIT 1"]), st="FAIL", causes={"PERTURBED"})
    # MINOR-1: a declared skip holds per instance, not by row name
    case("MINOR-1", "boot 1: step d declared skipped (true) and step f's choice never made, f not declared: FAIL MENU-NO-CHOICE, not held (adv6 C1)", 1,
         lambda: (drop(good1(no_df1_req=1), lambda l: "Bubble Bobble" in l or l.startswith("[R0529] eject at field 4250")), Q(), None, "d"), st="FAIL", causes={"MENU-NO-CHOICE"},
         absent_rows=["NOT-JUDGED MENU-NO-CHOICE"])
    case("MINOR-1", "boot 1: step g declared skipped and px_mount - px_unmount = -1 (not the shape a missing re-plug makes): PX-MOUNT stands (adv5 C2)", 1,
         lambda: (good1(pad_noreplug=1, px_adj=[(200.0, {"unmount": 1})]), Q(), None, "g"), st="FAIL", has={"PX-MOUNT"}, absent_rows=["NOT-JUDGED PX-MOUNT"])
    case("MINOR-1", "boot 1: step c declared skipped but a Caps Lock request FAILED (led_fail: not the shape a skipped step c makes): FAIL LED-NOT-ACK stands", 1,
         lambda: (good1(led=1, led_fail=1), Q(), None, "c"), st="FAIL", causes={"LED-NOT-ACK"}, absent_rows=["NOT-JUDGED LED-NOT-ACK"])
    # MINOR-4: a DF0 menu swap refused or not taken is FAIL like DF1's (DS-10.8 does not list it as INVALID)
    case("MINOR-4", "boot 1: step e's DF0 swap refused ('[R0529] disk change NOT taken', no insert): FAIL MENU-REFUSED (adv2 A4)", 1,
         lambda: (sub(drop(good1(), lambda l: l.startswith("[R0529] insert at field 1750")), "[R0479] inserted: %s - DSKCHANGE stays low until the guest steps the heads (Table 8-5)" % WB,
                      "[R0529] disk change NOT taken: x"), Q(), None), st="FAIL", causes={"MENU-REFUSED"})
    case("MINOR-4", "boot 1: step b's insert missing with q6 no: FAIL MENU-REFUSED (adv2 A5)", 1,
         lambda: (drop(good1(), lambda l: l.startswith(("[R0479] inserted: %s" % SHELL, "[R0529] insert at field 1100"))), Q(q6="no"), None), st="FAIL", causes={"MENU-REFUSED"})
    # MINOR-2: HP5 NOT-REACHED for a boot 2 not read
    case("MINOR-2", "boot 2: two banners (INVALID REBOOTED, boot 2 not read): HP5 NOT-REACHED (adv5 C3)", 2, lambda: ((lambda g: g[:300] + [BANNER2] + g[300:])(good2()), Q(), None), st="INVALID",
         cause="REBOOTED", hk={"HP5": "NOT-REACHED"})
    case("MINOR-2", "boot 2: the banner names another image (WRONG-IMAGE): HP5 NOT-REACHED", 2, lambda: (sub(good2(), "IMAGE: r0577-h", "IMAGE: r0572-h"), Q(), None), st="INVALID",
         cause="WRONG-IMAGE", hk={"HP5": "NOT-REACHED"})
    # MINOR-3: a [BF] transport damage after the last user-kind line (DS-5.13 DAMAGED: the part compared PASSES when it meets the coverage)
    case("MINOR-3", "boot 2: 'DAMAGED at [BF] 16000 ... 15999 compared equal', PASS over 16400, EXIT 3, every user line below 6400: PASS (adv4 B1)", 2,
         lambda: (good2(), Q(), ["DAMAGED at [BF] 16000: its check 0000000000000000 is not the text's 1111111111111111 - [BF] 0..15999 valid, 15999 compared equal",
                                  "PASS over 16400 fields (script 41000 events, host 16402 fields)", "EXIT 3"]), st="PASS", rows=["DAMAGED at [BF] 16000"])
    case("MINOR-3", "boot 2: 'DAMAGED at [BF] 5000' (below the last user-kind line, field 6325): INVALID ORACLE-DAMAGED", 2,
         lambda: (good2(), Q(), ["DAMAGED at [BF] 5000: its check 0000000000000000 is not the text's 1111111111111111 - [BF] 0..4999 valid, 4999 compared equal",
                                  "PASS over 16400 fields (script 41000 events, host 16402 fields)", "EXIT 3"]), st="INVALID", cause="ORACLE-DAMAGED")
    # MINOR-6: the host-side shortfalls of board_compare.sh: their own cause, never placed by field, never blamed on core 3
    case("MINOR-6", "boot 2: 'FAIL at [BF] 16380: the host run has only 16380 F lines': FAIL ORACLE-HOST-SHORT, no phase, HP3 NOT-REACHED (adv4 B3)", 2,
         lambda: (good2(), Q(), ["FAIL at [BF] 16380: the host run has only 16380 F lines", "EXIT 1"]), st="FAIL", causes={"ORACLE-HOST-SHORT"}, hk={"HP3": "NOT-REACHED"})
    case("MINOR-6", "boot 2: 'FAIL at field 900: the host run closed only 900 complete field partitions ...': FAIL ORACLE-HOST-SHORT, never PERTURBED", 2,
         lambda: (good2(), Q(), ["FAIL at field 900: the host run closed only 900 complete field partitions in 16402 fields, the board 16400", "EXIT 1"]), st="FAIL",
         causes={"ORACLE-HOST-SHORT"}, hk={"HP3": "NOT-REACHED"})
    # N1, N2: the dirty build; the .cmp.out's capture
    case("N1", "boot 2: 'PASS over n fields ... - NOT ADMISSIBLE (dirty build)': INVALID ORACLE-NOT-ADMISSIBLE, never PASS (adv4 B2)", 2,
         lambda: (good2(), Q(), ["note: dirty build 7777777777777777777777777777777777777777-dirty accepted (AMINDS_BOARD_COMPARE_ALLOW_DIRTY=1)", "BF: 16399 lines equal, 1 not compared",
                                  "PASS over 16400 fields (script 41000 events, host 16402 fields) - NOT ADMISSIBLE (dirty build)", "EXIT 0"]), st="INVALID", cause="ORACLE-NOT-ADMISSIBLE")
    case("N2", "boot 2: the .cmp.out names no capture (path or hash): INFORMATION saying so, with the capture's [BH] count against n", 2, lambda: (good2(), Q(), None), st="PASS",
         info=["names no capture"])
    case("HP2", "boot 2: a dev record with vid 0x0738 (the Competition Pro switched identity): FAIL HP2 (kept)", 2,
         lambda: (good2(extra_lines=[(200.0, "[USBH] dev t=200000 slot=5 id=6 addr=6 speed=fs root=1 route=0x00002 parent=0.2 vid=0x0738 pid=0x2217 bcd=0x0100 cls=0/0/0 mps0=64 cfg=1 len=41 #301")]), Q(), None),
         st="FAIL", causes={"HP2"})
    case("PAD", "boot 2: the Competition Pro's pad attached once (pd_mount 1): need 1 in boot 2, PASS (R0574's need-2 row removed by name)", 2, lambda: (good2(), Q(), None), st="PASS",
         rows=["REMOVED PAD-NOT-ATTACHED need 2"])
    case("PAD", "boot 2: h7 si and pd_chg 0 (the joystick moved no switch word): FAIL PAD-NO-CHANGE", 2, lambda: (good2(njoy=0), Q(), None), st="FAIL", causes={"PAD-NO-CHANGE"})
    case("N3-4", "boot 2: h7 no (the joystick step not done: pd_chg 0, no joystick line): INVALID (ORACLE-COVERAGE first in (3)), never FAIL PAD-NO-CHANGE (a12 denies its premise)", 2,
         lambda: (good2(njoy=0), Q(h7="no"), None), st="INVALID", cause="ORACLE-COVERAGE", absent_rows=["FAIL-ROW PAD-NO-CHANGE"])
    case("N3-4", "boot 2: h7 no with a healthy log: INVALID PAD-NOT-MOVED (his word; only h7 feeds a12)", 2, lambda: (good2(), Q(h7="no"), None), st="INVALID", cause="PAD-NOT-MOVED")
    case("N3-4", "boot 2: h8 no (the wait not done) with a healthy log: INVALID WAIT-NOT-DONE (h8 never fed to a12)", 2, lambda: (good2(), Q(h8="no"), None), st="INVALID", cause="WAIT-NOT-DONE")
    case("N3-3", "boot 2: h6 no with a healthy log: FAIL ANSWER-DIREZIONI (h6 never fed to a11)", 2, lambda: (good2(), Q(h6="no"), None), st="FAIL", cause="ANSWER-DIREZIONI")
    case("N3-3", "boot 2: h6 no and the mouse dead (pt_rep 0): FAIL PTR-NO-REPORT from the log, never INVALID", 2, lambda: (good2(nptr=0), Q(h6="no"), None), st="FAIL", causes={"PTR-NO-REPORT"})
    case("N3-3", "boot 2: step c declared skipped (pt_rep 0, no pointing line): INVALID (ORACLE-COVERAGE first in (3)), never FAIL PTR-NO-REPORT (a11 no by his word)", 2,
         lambda: (good2(nptr=0), Q(), None, "c"), st="INVALID", cause="ORACLE-COVERAGE", absent_rows=["FAIL-ROW PTR-NO-REPORT"])
    case("N3-3", "boot 2: step c declared skipped with a healthy log: INVALID MOUSE-NOT-MOVED", 2, lambda: (good2(), Q(), None, "c"), st="INVALID", cause="MOUSE-NOT-MOVED")
    # ---- the receiver (RECV-DROPPED narrow; DS-11.2 (7); decision D8)
    case("RECV", "boot 1: the receiver drops during its COLD descriptor request and comes back unasked (rd=skip): INVALID RECV-DROPPED, RECV-RECORDS and NOT-PRESENT NOT-JUDGED", 1,
         lambda: (good1(edit=recv_cold_drop, px_adj=[(0.8, {"walk": -2, "notjoy": -2})]), Q(), None), st="INVALID", cause="RECV-DROPPED")
    case("RECV", "boot 1: the receiver's keyboard SET_PROTOCOL STALL at E18 (rd=skip, note kbdproto, the receiver on the bus): never RECV-DROPPED", 1,
         lambda: (good1(edit=lambda L: [x for l in L for x in ((["[USBH] hid t=767 slot=2 if=0 rd=skip #130", "[USBH] note t=767 what=kbdproto n=0 #131"] if l.startswith("[USBH] dev t=767 slot=2 ") else []) + [l])]), Q(), None),
         st="PASS")
    case("RECV", "boot 2: the receiver's if2 line reads verdict=struct: FAIL RECV-LINE and PADCLS-PRED", 2,
         lambda: (good2(post=lambda L: [l.replace("verdict=notjoy app=ffff:2", "verdict=struct app=ffff:2") for l in L]), Q(), None), st="FAIL", causes={"RECV-LINE", "PADCLS-PRED", "PX-VERDICTS"})
    case("R0576", "boot 1: R0576's step f (the receiver's replug) present: px_walk 4 (RECV-NOT-REPLUGGED removed: an extra re-enumeration is information), PASS", 1,
         lambda: (good1(no_recv_replug=0), Q(), None), st="PASS", info=["the receiver enumerated 2 times"])
    # ---- the answers (DS-10.4, DS-10.6; precedence (5))
    case("Q1", "boot 1: q1 no: INVALID NOT-COLD", 1, lambda: (good1(), Q(q1="no"), None), st="INVALID", cause="NOT-COLD")
    case("H1", "boot 2: h1 no: INVALID NOT-COLD", 2, lambda: (good2(), Q(h1="no"), None), st="INVALID", cause="NOT-COLD")
    case("H2", "boot 2: h2 no: INVALID QUIET-NOT-WAITED", 2, lambda: (good2(), Q(h2="no"), None), st="INVALID", cause="QUIET-NOT-WAITED")
    case("H3", "boot 2: h3 no: INVALID NO-SHELL", 2, lambda: (good2(), Q(h3="no"), None), st="INVALID", cause="NO-SHELL")
    case("H4", "boot 2: h4 no: FAIL ANSWER-RIGHE", 2, lambda: (good2(), Q(h4="no"), None), st="FAIL", cause="ANSWER-RIGHE")
    case("H5", "boot 2: h5 no: FAIL ANSWER-MAIUSCOLO", 2, lambda: (good2(), Q(h5="no"), None), st="FAIL", cause="ANSWER-MAIUSCOLO")
    case("Q6", "boot 1: q6 no with q3, q5 si and the Shell's choice and reset in order: INVALID NO-SHELL", 1, lambda: (good1(), Q(q6="no"), None), st="INVALID", cause="NO-SHELL")
    case("Q6", "boot 1: q6 no with q3 no: FAIL MENU-KEYS (the condition fails; the FAIL decides)", 1, lambda: (good1(), Q(q6="no", q3="no"), None), st="FAIL", cause="MENU-KEYS")
    case("Q13", "boot 1: q13 no at the condition: INVALID NO-GAME", 1, lambda: (good1(), Q(q13="no"), None), st="INVALID", cause="NO-GAME")
    for q, c in ((2, "ANSWER-DEMO"), (4, "ANSWER-DF1-TAB"), (7, "ANSWER-MAIUSCOLO"), (9, "ANSWER-DIR-DF1"), (10, "ANSWER-DIREZIONI"), (11, "ANSWER-SINISTRO"), (12, "ANSWER-DESTRO"),
                 (14, "ANSWER-JOYSTICK"), (15, "ANSWER-JOY-STACCO"), (16, "ANSWER-JOY-RICOLLEGO")):
        case("Q%d" % q, "boot 1: q%d no with a healthy log: FAIL %s" % (q, c), 1, (lambda q=q: (good1(), Q(**{"q%d" % q: "no"}), None)), st="FAIL", cause=c)
    case("ORDER", "boot 1: an INVALID wins over a no of his (step b declared skipped, q10 no): INVALID SKIPPED-STEP", 1, lambda: (good1(), Q(q10="no"), None, "b"), st="INVALID", cause="SKIPPED-STEP")
    case("ORDER", "boot 2: the Oracle FAIL PERTURBED wins over U-IDLE (no hub record): FAIL PERTURBED", 2, lambda: (good2(nohub=1), Q(), cmp_fail(1000)), st="FAIL", causes={"PERTURBED"})
    case("ORDER", "boot 2: U-IDLE wins over ORACLE-REFUSED: INVALID U-IDLE", 2, lambda: (good2(nohub=1), Q(), CMP_REFUSED), st="INVALID", cause="U-IDLE")
    # ---- rates from ratio= (N-5), rule L
    case("N-5", "boot 1: ratio 80..129 over the boot: the pair rules read the TRUE interval (no IP7b/IP8); rule L FAILs on a ratio other than 100 before the menu", 1,
         lambda: (good1(warp=I.warp_ratio, lead={}), Q(), None), st="FAIL", causes={"RULE-L"})
    case("RULE-L", "boot 1: lead_min_us -6000 at t=10 (before the menu): FAIL RULE-L", 1, lambda: (good1(lead={10: -6000}), Q(), None), st="FAIL", causes={"RULE-L"})
    case("RULE-L", "boot 1: lead_min_us -6000 at t=200 (after the menu opened): information, PASS", 1, lambda: (good1(lead={200: -6000}), Q(), None), st="PASS")
    case("N-5", "boot 2: a status line missing (t=50): INVALID STATUS-GAP", 2, lambda: (drop(good2(), lambda l: l.startswith("[R0449 KS] t=50s ")), Q(), None), st="INVALID", cause="STATUS-GAP")
    case("N-5", "boot 1: a status line missing AND a FATAL: FAIL FATAL", 1, lambda: (good1(edit=lambda L: [l for l in L if not l.startswith("[R0449 KS] t=50s ")][:30] + ["[FATAL] x"] + [l for l in L if not l.startswith("[R0449 KS] t=50s ")][30:]), Q(), None),
         st="FAIL", causes={"FATAL"})
    case("SHORT", "boot 2: the log ends at 100 s (before two minutes, no FATAL): INVALID BOOT-NOT-COMPLETED", 2, lambda: (good2(end=100), Q(), None), st="INVALID", cause="BOOT-NOT-COMPLETED")
    return C



# ---------------------------------------------------------------- DS-11.5 BY NAME: a row per REMOVED name (an H+U log that would trip it reads no such row) and per KEPT name (its injection fires on boot 2)
def kbtok(name, val, t0=0):
    return st_edit(lambda x: re.sub(r"( kb: (?:\S+=\S+ )*?)%s=\S+" % name, lambda m: m.group(1) + "%s=%s" % (name, val), x, count=1), t0)


def pttok(name, val, t0=0):
    return st_edit(lambda x: re.sub(r"( pt: (?:\S+=\S+ )*?)%s=\S+" % name, lambda m: m.group(1) + "%s=%s" % (name, val), x, count=1), t0)


def pdtok(name, val, t0=0):
    return st_edit(lambda x: re.sub(r"( pd: (?:\S+=\S+ )*?)%s=\S+" % name, lambda m: m.group(1) + "%s=%s" % (name, val), x, count=1), t0)


def ins_after(prefix, new):
    def ed(L):
        k = next(i for i, l in enumerate(L) if l.startswith(prefix))
        return L[:k + 1] + list(new) + L[k + 1:]
    return ed


def names_cases():
    C = []

    def case(fid, label, build, **exp):
        C.append((fid, label, 2, build, exp))
    # ---- REMOVED on boot 2 (each printed when removed; the boot reads no such row)
    case("REMOVED:RULE-L", "an H line with lead_min_us=-189886 (would trip RULE-L): no RULE-L row, PASS", lambda: (good2(lead={15: -189886}), Q(), None), st="PASS", rows=["REMOVED RULE-L"],
         absent_rows=["FAIL-ROW RULE-L"])
    case("REMOVED:MENU-NOT-OPENED", "the good H+U log has no 'menu opened' line (would trip R0574's MENU-NOT-OPENED): removed, PASS", lambda: (good2(), Q(), None), st="PASS",
         rows=["REMOVED MENU-NOT-OPENED"])
    swap = [(100.0, "[R0564] menu opened at field 5000"), (100.1, "[R0479] disk change requested: X.adf"),
            (100.2, "[R0463] storage: loaded Y.adf bytes=901120 clusters=1760 sectors=1760 stop=700000us sha256=%s" % ("ab" * 32))]
    for nm in ("NO-SWAP", "NO-SWAP-WB", "NO-SWAP-GAME", "SWAP-NOT-LOADED", "SWAP-NOT-INSERTED", "SWAP-REFUSED", "NO-RESET-AFTER-SWAP", "WRONG-DISKETTE (menu-load form, read_s3b.py:730)",
               "NO-GAME", "USAGE (the swap block's)"):
        case("REMOVED:" + nm, "an H+U log with a menu line and a request naming X loaded as Y, no reset (would trip R0574's swap block): no swap row, PASS",
             lambda: (good2(extra_lines=swap), Q(), None), st="PASS", rows=["REMOVED (by name, DS-11.5"], absent_rows=["FAIL-ROW SWAP", "FAIL-ROW NO-", "FAIL-ROW WRONG", "FAIL-ROW USAGE"])
    case("REMOVED:FLIP-MBOX", "an H+U log with 'WARNING flip-mbox' (would trip R0574's FLIP-MBOX): removed, PASS", lambda: (good2(extra_lines=[(50.0, "[R0546] WARNING flip-mbox: x")]), Q(), None),
         st="PASS", rows=["REMOVED FLIP-MBOX"])
    for nm in ("KEPT-WARNING", "COPY-CARD-ERROR", "MENU-REFUSED"):
        case("REMOVED:" + nm, "an H+U log with R0572's swap lines (KEPT warning, a df1 load failure, a df1 change NOT taken): R0572's boot-4 form reads none of them, PASS",
             lambda: (good2(extra_lines=[(60.0, "[R0479] df1 WARNING: the outgoing diskette has sectors that did NOT reach the card - the swap is REFUSED so they are not lost; the diskette goes back in"),
                                         (60.1, "[R0479] df1 load failed - the drive is left EMPTY"), (60.2, "[R0572] df1 disk change NOT taken: x")]), Q(), None), st="PASS",
             absent_rows=["FAIL-ROW KEPT", "FAIL-ROW MENU-REFUSED", "FAIL-ROW COPY-CARD"])
    case("REMOVED:COMPARE-FAIL", "a .cmp.out FAIL (R0572's COMPARE-FAIL would decide): removed and printed; DS-5.13's row decides (PERTURBED)", lambda: (good2(), Q(), cmp_fail(1000)), st="FAIL",
         causes={"PERTURBED"}, rows=["REMOVED COMPARE-FAIL"])
    case("REMOVED:COMPARE-REFUSED", "a .cmp.out REFUSED: R0572's COMPARE-REFUSED removed; ORACLE-REFUSED decides", lambda: (good2(), Q(), CMP_REFUSED), st="INVALID", cause="ORACLE-REFUSED",
         rows=["REMOVED COMPARE-REFUSED"])
    case("REMOVED:CAPTURE-DAMAGED", "a .cmp.out DAMAGED with coverage: R0572's CAPTURE-DAMAGED removed; the part compared PASSES", lambda: (good2(), Q(), cmp_damaged(16000)), st="PASS",
         rows=["REMOVED CAPTURE-DAMAGED"])
    case("REMOVED:CPRO-NOT-REPLUGGED", "the Competition Pro enumerated once in boot 2: no CPRO-NOT-REPLUGGED, PASS", lambda: (good2(), Q(), None), st="PASS", absent_rows=["FAIL-ROW CPRO-NOT-REPLUGGED"])
    case("REMOVED:the two enumerations of the joystick (PAD-NOT-ATTACHED need 2)", "pd_mount 1 in boot 2: need 1, PASS", lambda: (good2(), Q(), None), st="PASS",
         rows=["REMOVED PAD-NOT-ATTACHED need 2"])
    case("REMOVED:RECV-NOT-REPLUGGED", "the receiver enumerated once in boot 2: no RECV-NOT-REPLUGGED, PASS", lambda: (good2(), Q(), None), st="PASS", absent_rows=["FAIL-ROW RECV-NOT-REPLUGGED"])
    case("REMOVED:ANSWER-* of R0574 and R0576", "boot 2 with every h si and R0574's/R0576's answers absent: no ANSWER row, PASS", lambda: (good2(), Q(), None), st="PASS", absent_rows=["FAIL-ROW ANSWER-"])
    # ---- KEPT on boot 2 (each fires on an H+U log)
    K = []

    def kept(nm, label, build, **exp):
        exp.setdefault("st", "FAIL")
        C.append(("KEPT:" + nm, label, 2, build, exp))
    kept("REBOOTED", "two banners", lambda: (good2()[:300] + [BANNER2] + good2()[300:], Q(), None), st="INVALID", cause="REBOOTED")
    kept("CAPTURE-LATE", "the banner missing", lambda: (drop(good2(), lambda l: l.startswith("=== Aminds IMAGE")), Q(), None), st="INVALID", cause="CAPTURE-LATE")
    kept("WRONG-IMAGE", "the hash tag missing", lambda: (sub(good2(), " board-hash=on id=" + "7" * 40, ""), Q(), None), st="INVALID", cause="WRONG-IMAGE")
    kept("WRONG-SHA", "the kernel file not the pin", lambda: (good2(), Q(), None), st="INVALID", cause="WRONG-SHA", img=b"x")
    kept("NO-USB-BOOT", "no boot start line", lambda: (drop(good2(), lambda l: l.startswith("[USBH] boot start=")), Q(), None), st="INVALID", cause="NO-USB-BOOT")
    kept("BOOT-NOT-COMPLETED", "100 s", lambda: (good2(end=100), Q(), None), st="INVALID", cause="BOOT-NOT-COMPLETED")
    kept("STATUS-GAP", "a status line missing", lambda: (drop(good2(), lambda l: l.startswith("[R0449 KS] t=50s ")), Q(), None), st="INVALID", cause="STATUS-GAP")
    kept("STATUS-RATIO", "ratio=0 on a line", lambda: (good2(ratio={50: 0}), Q(), None), st="INVALID", cause="STATUS-RATIO")
    kept("NO-SNAPSHOT", "every line torn", lambda: (good2(torn={t: 1 for t in range(5, 331, 5)}), Q(), None), has={"NO-SNAPSHOT", "TORN-DENSE"})
    kept("NOT-PRESENT", "kbd_present false on the last line", lambda: (good2(post=last_status_edit(lambda x: x.replace("kbd_present=true", "kbd_present=false"))), Q(), None), has={"NOT-PRESENT"})
    kept("KB-PROT", "kb prot ok 0", lambda: (good2(edit=st_edit(lambda x: re.sub(r"( kb: .*? prot=)1/", r"\g<1>0/", x, count=1))), Q(), None), has={"KB-PROT"})
    kept("KB-SHORT", "kb_short 1", lambda: (good2(edit=kbtok("short", 1, 100)), Q(), None), has={"KB-SHORT"})
    kept("MOUSE-NOT-ATTACHED", "the mouse not enumerated", lambda: (good2(nomouse=1, no_mount_mouse=1, floor_from=10 ** 6, nptr=0), Q(), None), has={"MOUSE-NOT-ATTACHED"})
    kept("MOUSE-NOT-MOVED", "step c declared skipped", lambda: (good2(), Q(), None, "c"), st="INVALID", cause="MOUSE-NOT-MOVED")
    kept("PTR-NO-REPORT", "pt_rep 0 (h6 si)", lambda: (good2(nptr=0), Q(), None), has={"PTR-NO-REPORT"})
    kept("PTR-PROT", "the mouse's SET_PROTOCOL stalled", lambda: (good2(mouse_stall=1, nptr=0, no_mount_mouse=1, floor_from=10 ** 6), Q(), None), has={"PTR-PROT"})
    kept("PTR-SHORT", "pt_short 1", lambda: (good2(edit=pttok("short", 1, 100)), Q(), None), has={"PTR-SHORT"})
    kept("DEAD-PTR", "a DEAD why=ptr", lambda: (good2(extra_lines=[(200.0, "[USBH] dead t=200000 why=ptr n=1 #400")]), Q(), None), has={"DEAD-PTR", "DEAD"})
    kept("NAMED-NOT-TAKEN", "the Competition Pro asked (no rd=named)", lambda: (sub(good2(), "[USBH] hid t=1260 slot=3 if=0 rd=named #30", "[USBH] hid t=1260 slot=3 if=0 rdlen=123 rdsum=0x00001cb7 #30"), Q(), None),
         has={"NAMED-NOT-TAKEN"})
    kept("NAMED-RDESC", "an rdesc record for the Competition Pro's slot before its dev record", lambda: (good2(edit=ins_after("[USBH] hid t=1260 slot=3 if=0 rd=named", ["[USBH] rdesc t=1260 slot=3 if=0 off=0 len=4 hex=05010904 #31"])), Q(), None),
         has={"NAMED-RDESC"})
    kept("PAD-NOT-ATTACHED(need", "no pad mount (the attach frame dropped: pd_mount 0, pd_drop 1): need 1 read", lambda: (good2(pad_attach_drop=1), Q(), None), has={"PAD-NOT-ATTACHED", "IP4"})
    kept("PAD-NOT-MOVED", "h7 no", lambda: (good2(), Q(h7="no"), None), st="INVALID", cause="PAD-NOT-MOVED")
    kept("PAD-NO-REPORT", "pd_rep 0", lambda: (good2(edit=pdtok("rep", 0)), Q(), None), has={"PAD-NO-REPORT"})
    kept("PAD-NO-CHANGE", "pd_chg 0 with h7 si", lambda: (good2(njoy=0), Q(), None), has={"PAD-NO-CHANGE"})
    kept("PAD-UNSUP", "pd_unsup 1", lambda: (good2(edit=pdtok("unsup", 1, 100)), Q(), None), has={"PAD-UNSUP"})
    kept("PD-MAP", "pd_map 0 (the table absent)", lambda: (good2(edit=pdtok("map", 0)), Q(), None), has={"PD-MAP"})
    kept("NO-PAD-ENUM", "no Competition Pro dev record", lambda: (good2(nopad=1, no_mount_pad=1, njoy=0), Q(), None), has={"NO-PAD-ENUM"})
    kept("PD-LOST", "pd_lost 1", lambda: (good2(edit=pdtok("lost", 1, 100)), Q(), None), has={"PD-LOST"})
    kept("STACK", "stk 5000", lambda: (good2(stk=5000), Q(), None), has={"STACK"})
    kept("DEAD", "the host dead at t=200", lambda: (good2(dead_at=200), Q(), None), has={"DEAD"})
    kept("FATAL", "a FATAL line", lambda: (good2(extra_lines=[(100.0, "[FATAL] x")]), Q(), None), has={"FATAL"})
    kept("ORPHAN", "dm_orphan 1", lambda: (good2(orphan=1), Q(), None), has={"ORPHAN"})
    kept("DUMP", "the receiver's dump short by one record", lambda: (good2(post=lambda L: drop(L, lambda l: l.startswith("[USBH] rdesc t=766 slot=2 if=1 off=80 "))), Q(), None), has={"DUMP"})
    kept("I2", "wr - rd > 512 on one line", lambda: (good2(edit=st_edit(lambda x: re.sub(r" rd=(\d+) ", lambda m: " rd=%d " % (int(m.group(1)) - 600), x, count=1), 100, 101)), Q(), None), has={"I2"})
    kept("I3", "wire_rd != rd on one line", lambda: (good2(edit=st_edit(lambda x: re.sub(r" wire_rd=(\d+)", lambda m: " wire_rd=%d" % (int(m.group(1)) + 1), x, count=1), 100, 101)), Q(), None), has={"I3"})
    kept("I5", "kbd_bad_frame 1", lambda: (good2(bad_frame=1), Q(), None), has={"I5"})
    kept("IP1-IP10b(IPX3", "IP1 (kb_wr off on one line), IP4 (a SEQ gap), IP8 (the floor slow)", lambda: (good2(seq_gaps=1, floor_rate=60, edit=kbtok("kbwr", 7, 100)), Q(), None), has={"IP1", "IP4", "IP8"})
    kept("IPX1-IPX5", "IPX4 (px_or above pd_chg) and IPX5 (px_flush above px_defer)", lambda: (good2(edit=J.seq(J.pxw("or", 10 ** 6, 100), J.pxw("flush", 1, 100))), Q(), None), has={"IPX4", "IPX5"})
    kept("RECV-LINE", "if2 verdict struct", lambda: (good2(post=lambda L: [l.replace("verdict=notjoy app=ffff:2", "verdict=struct app=ffff:2") for l in L]), Q(), None), has={"RECV-LINE"})
    kept("RECV-IDENTITY", "one byte of if2's dump changed (and its rdsum)", lambda: (good2(post=lambda L: [l.replace("hex=06ffff0902a10109021580257f954075", "hex=06ffff0902a10109021580257f954076").replace(
        "rdlen=20 rdsum=0x000006ba", "rdlen=20 rdsum=0x000006bb") for l in L]), Q(), None), has={"RECV-IDENTITY"})
    kept("RECV-RECORDS", "the receiver's if2 PADCLS record missing", lambda: (good2(post=lambda L: drop(L, lambda l: l.startswith("[USBH] padcls t=766 slot=2 if=2"))), Q(), None), has={"RECV-RECORDS"})
    kept("RECV-DROPPED", "the receiver drops at its cold request (rd=dropped)", lambda: (good2(edit=recv_cold_drop, px_adj=[(0.8, {"walk": -2, "notjoy": -2})]), Q(), None), st="INVALID", cause="RECV-DROPPED")
    kept("PADCLS-COUNT", "a PADCLS record missing", lambda: (good2(post=lambda L: drop(L, lambda l: l.startswith("[USBH] padcls t=766 slot=2 if=2"))), Q(), None), has={"PADCLS-COUNT"})
    kept("PADCLS-DT", "a PADCLS of 2,500 us", lambda: (good2(post=lambda L: [l.replace("dt=162/3 ", "dt=135000/2500 ") for l in L]), Q(), None), has={"PADCLS-DT"})
    kept("PADCLS-FORMAT", "a padcls line not in the printer's form", lambda: (good2(post=lambda L: [l.replace("dt=162/3 ", "dt=162 ") for l in L]), Q(), None), has={"PADCLS-FORMAT"})
    kept("PADCLS-NO-DUMP", "a PADCLS record with no dump", lambda: (good2(extra_lines=[(100.0, "[USBH] padcls t=99000 slot=5 if=0 coll=0/0 verdict=notjoy app=1:2 rid=0 cand=0 extra=0 len=50/0 mps=8 dt=54/1 f=0x00 #77")]), Q(), None),
         has={"PADCLS-NO-DUMP"})
    kept("PADCLS-PRED", "the receiver's if1 with app 1:5", lambda: (good2(post=lambda L: [l.replace("app=c:1", "app=1:5") for l in L]), Q(), None), has={"PADCLS-PRED"})
    kept("PX-WALK", "px_walk one above the LEN records", lambda: (good2(post=J.pxw("walk", 1, 100)), Q(), None), has={"PX-WALK"})
    kept("PX-VERDICTS", "px_drv 1 for a notjoy record", lambda: (good2(post=J.seq(J.pxw("drv", 1, 0), J.pxw("notjoy", -1, 0))), Q(), None), has={"PX-VERDICTS"})
    kept("PX-MOUNT", "an extra px unmount", lambda: (good2(post=J.pxw("mnt_u", 1, 200)), Q(), None), has={"PX-MOUNT"})
    kept("PX-RID", "px_rid 1, nothing driven", lambda: (good2(post=J.pxw("rid", 1, 100)), Q(), None), has={"PX-RID"})
    kept("NO-PX", "no ' px:' token", lambda: (good2(post=lambda L: [re.sub(r" px: \S+(?: \S+=\S+)*?(?= aw:)", "", l) if l.startswith("[R0449 KS] t=") else l for l in L]), Q(), None), has={"NO-PX"})
    kept("TORN-DENSE", "three torn in a row", lambda: (good2(torn={60: 1, 65: 1, 70: 1}), Q(), None), has={"TORN-DENSE"})
    kept("LOG-NOT-DRAINED", "a dev record after the last status line", lambda: (good2(post=lambda L: L + ["[USBH] dev t=330100 slot=5 id=6 addr=6 speed=fs root=1 route=0x00004 parent=0.4 vid=0x1209 pid=0x0001 bcd=0x0100 cls=0/0/0 mps0=64 cfg=1 len=41 #300"]), Q(), None),
         st="INVALID", cause="LOG-NOT-DRAINED")
    kept("NOT-COLD", "h1 no", lambda: (good2(), Q(h1="no"), None), st="INVALID", cause="NOT-COLD")
    kept("USB-START", "boot start=0", lambda: (sub(good2(), "[USBH] boot start=1", "[USBH] boot start=0"), Q(), None), has={"USB-START"})
    kept("NO-REPORT", "kb_rep 0 (no typing: the record has no key line either)", lambda: (good2(nkeys=0, edit=kbtok("rep", 0)), Q(), None), has={"NO-REPORT"})
    kept("NOTE-PTT", "note what=ptt", lambda: (good2(extra_lines=[(0.05, "[USBH] note t=50 what=ptt n=0x00000000 #6")]), Q(), None), has={"NOTE-PTT"})
    kept("NOTE-PTSTAGE", "note what=ptstage", lambda: (good2(extra_lines=[(100.0, "[USBH] note t=100000 what=ptstage n=1 #301")]), Q(), None), has={"NOTE-PTSTAGE"})
    kept("HP2", "a dev record with vid 0x0738", lambda: (good2(extra_lines=[(200.0, "[USBH] dev t=200000 slot=5 id=6 addr=6 speed=fs root=1 route=0x00002 parent=0.2 vid=0x0738 pid=0x2217 bcd=0x0100 cls=0/0/0 mps0=64 cfg=1 len=41 #301")]), Q(), None),
         has={"HP2"})
    kept("SD-ERROR", "an SD line refused before the machine ran", lambda: (sub(good2(), "[R0463] sd: inserted df1 generation=0", "[R0463] sd: read refused cmd=17"), Q(), None), st="INVALID", cause="SD-ERROR")
    kept("WRONG-CARD", "drives.txt not boot 2's", lambda: (good2(xd_head=["[XD] drives.txt: absent - profile a500_pal", "[XD] boot stop=23315us"]), Q(), None), st="INVALID", cause="WRONG-CARD")
    kept("WRONG-DISKETTE(power-on", "the banner's disk= not the Shell diskette (R0574's :426, one instance printed)", lambda: (sub(good2(), "disk=Wb13_Shell_R0573.adf board-hash", "disk=Wb13_1.adf board-hash"), Q(), None),
         st="INVALID", cause="WRONG-DISKETTE")
    kept("KB-RING-END", "wr - rd = 15 at the end", lambda: (good2(post=last_status_edit(lambda x: re.sub(r" wr=(\d+)", lambda m: " wr=%d" % (int(m.group(1)) + 15), x, count=1))), Q(), None), has={"KB-RING-END"})
    return C


def names_accounting(C):
    """every REMOVED name and every KEPT name of DS-11.5 has its row here"""
    fids = {c[0] for c in C}
    miss = ["REMOVED:" + x[0] for x in R3.REMOVED_B2 if "REMOVED:" + x[0] not in fids]
    for nm in R3.KEPT_B2:
        if not any(f.startswith("KEPT:") and nm.startswith(f[len("KEPT:"):]) for f in fids):
            miss.append("KEPT:" + nm)
    return miss


def run_case(c):
    fid, label, boot, build, exp = c
    b = build()
    L, ans, cmp = b[0], b[1], b[2]
    skip = b[3] if len(b) > 3 else ""
    kw = {k: exp[k] for k in ("eol", "noeol", "tail", "img", "pin_ok") if k in exp}
    kw["hyp"] = "hk" in exp
    r = classify(boot, L, ans, cmp, skip, **kw)
    ok = r["st"] == exp["st"]
    if ok and "cause" in exp:
        ok = r["cause"] == exp["cause"]
    if ok and "causes" in exp:
        ok = r["causes"] == exp["causes"]
    if ok and "has" in exp:
        ok = exp["has"] <= r["causes"]
    if ok and "held" in exp:
        ok = exp["held"] <= r["held"]
    for k, st in exp.get("hk", {}).items():
        ok = ok and r["hyp"].get(k, ("-",))[0] == st
    for s in exp.get("rows", []):
        ok = ok and any(s in x for x in r["rows"])
    for s in exp.get("absent_rows", []):
        ok = ok and not any(s in x for x in r["rows"])
    for s in exp.get("info", []):
        ok = ok and any(s in x for x in r["info"])
    for s in exp.get("why", []):
        ok = ok and (s in r["why"])
    return r, ok


def describe(r):
    if r["st"] == "FAIL" and r["causes"]:
        return "FAIL " + ",".join(sorted(r["causes"]))
    return r["st"] + ("" if r["st"] == "PASS" else " " + r["cause"])


def exp_text(e):
    if "causes" in e:
        return "FAIL " + ",".join(sorted(e["causes"]))
    if "has" in e:
        return "FAIL with " + ",".join(sorted(e["has"]))
    return e["st"] + ("" if e["st"] == "PASS" else " " + e.get("cause", ""))



# ---------------------------------------------------------------- R0576's and R0574's boot-1 injections re-run through read_s3.py (DS-11.4: "the injections of read_s4.py's own selftest that still apply")
A76 = {"q1": "q1", "q2": "q10", "q3": "q11", "q4": "q12", "q5": "q13", "q6": "q14", "q8": "q15"}       # R0576's sheet -> R0577's boot 1 (q7 and q9: R0576's steps d and f, not R0577's)
A74 = {"a1": "q1", "a2": "q10", "a3": "q11", "a4": "q12", "a6": "q14", "a7": "q15", "a9": "q2", "a10": "q13"}
CAUSE_MAP = {"ANSWER-DEMO": "ANSWER-DEMO", "NO-GAME": "NO-GAME", "MOUSE-NOT-MOVED": "SKIPPED-STEP", "PAD-NOT-MOVED": "SKIPPED-STEP",
             "NO-RESET-AFTER-SWAP": "ORDER"}    # R0574's INVALID NO-RESET-AFTER-SWAP RECLASSIFIED (C-8): with q5 si, INVALID ORDER
RERUN_SKIP = [   # label prefix (or a word in it) -> the reason the case does not apply to R0577's sheet
    ("RECV-NOT-REPLUGGED", "R0576's step f (the receiver's replug) is not a step of R0577's sheet (DS-11.2 (7))"),
    ("step f not done", "R0576's step f is not in R0577's sheet"),
    ("the receiver re-enumerates at step f", "R0576's step f"), ("the same with the real drain, two minutes after step f", "R0576's step f"),
    ("the receiver dropped during GET_DESCRIPTOR at step f", "R0576's step f; R0577's cold drop is its own injection (RECV)"), ("the same AND px_or above pd_chg", "R0576's step f"),
    ("step f: the receiver's keyboard SET_PROTOCOL", "R0576's step f; R0577's E18 shape is its own injection (RECV)"), ("the same as an edit of the good log", "R0576's q9"),
    ("the receiver drops at if2", "R0576's step f"), ("a PADCLS record missing (the receiver's if2 at the replug)", "R0576's step f's records"),
    ("the receiver dumped TWICE", "R0576's step f"), ("his q7", "R0576's q7 (step d) is not R0577's"), ("his q9", "R0576's q9 (step f) is not R0577's"),
    ("the real drain, the log ends at 2", "R0576's step-f timing (the records at 205-208 s); R0577's undrained logs are its own injections (C-6)"),
    ("the real drain behind an epst batch at 204", "R0576's step-f timing"), ("idle at its edge", "R0576's step-f timing"),
    ("an epst batch printed BETWEEN", "R0576's step-f timing"), ("the same, one more status line after the epst batch", "R0576's step-f timing"),
    ("N-5's order kept: the log not drained", "R0576's step-f timing"), ("the log not drained wins over a no of his", "R0576's q9"),
    ("NOT drained", "R0576's step-f timing"), ("the real drain, two minutes after step f", "R0576's step-f timing; R0577's drained log is the good one"),
    ("a padcls record cut mid-line at the very end", "R0576's last record; R0577's is its own injection (CUT)"),
    ("the banner lacks ' usb-pad=on'", "an edit of R0576's banner; R0577's is its own (IMAGE)"), ("the banner names R0574's image", "an edit of R0576's banner"),
    ("the kernel file he booted", "R0576's pin; R0577's is its own (SHA)"), ("a line of UART noise", "R0576's row text 'expected px_walk 4' (step f); the one numbering is read_s4.py's own, unchanged"),
    ("the last status line cut inside its px token", "R0576's 46-line log; R0577's cut is its own (CUT)"), ("a board capture with CRLF line ends, whole", "R0576's row text 'TORN 0 of 46'"),
    ("an INVALID wins over a no of his", "R0576's q7"), ("a FAIL in the log wins over the INVALID of a step not done", "R0576's step f"),
    ("a good log of the sitting", "R0576's rows text (PADCLS 4, HP lines of R0576); R0577's good log is G1"),
]


def _skip_reason(label):
    return next((r for k, r in RERUN_SKIP if label.startswith(k) or k in label), None)


def rerun76():
    """R0576's cases() through read_s3.py's boot 1: R0576's good4 REPLACED by good1 (the same options plus R0577's sheet); his answers mapped; the expected state and FAIL causes compared"""
    out = []
    J.good4 = lambda **o: good1(**o)
    try:
        for fid, label, build, exp in J.cases():
            rs = _skip_reason(label)
            if rs:
                out.append((fid, label, "", "", "skip", rs)); continue
            try:
                L, ans = build()
            except (J.Skip, AssertionError, IndexError, StopIteration) as e:
                out.append((fid, label, "", "", "skip", "the edit names R0576's own text or a line R0577's log does not carry (%s)" % type(e).__name__)); continue
            ans = dict(J.YES9 if ans is None else ans)
            if ans.get("q7", "si") != "si" or ans.get("q9", "si") != "si":
                out.append((fid, label, "", "", "skip", "rests on R0576's q7 or q9")); continue
            q = dict(YESQ)
            for k, v in A76.items():
                q[v] = ans.get(k, "si")
            kw = {k: exp[k] for k in ("eol", "noeol", "tail") if k in exp}
            r = classify(1, L, q, None, "", **kw)
            out.append(_compare(fid, label, exp, r))
    finally:
        J.good4 = ORIG_GOOD4
    return out


def rerun74():
    """R0574's boot-1 cases() through read_s3.py's boot 1, R0574's good() replaced by good1; a11/a12 no -> his declared skip of e / f (D3)"""
    out = []
    I.good = lambda boot, **opt: (good1(**dict(opt, resets=tuple(sorted(set(opt.get("resets", I.DEFAULT_RESETS)) | {25})))) if boot == 1 else
                                  (_ for _ in ()).throw(J.Skip("boot 2 of S3b (the probe image) is not R0577's")))     # step b's reset (25 s) added to R0574's
    try:
        for fid, label, boot, build, exp in I.cases():
            if boot != 1:
                out.append((fid, label, "", "", "skip", "boot 2 of S3b (the core-0-probe image) is not in R0577's sheet")); continue
            rs = _skip_reason(label)
            if rs:
                out.append((fid, label, "", "", "skip", rs)); continue
            try:
                L, ans = build()
            except J.Skip as e:
                out.append((fid, label, "", "", "skip", str(e))); continue
            except (AssertionError, IndexError, StopIteration) as e:
                out.append((fid, label, "", "", "skip", "the edit names R0574's image or a line R0577's log does not carry (%s)" % type(e).__name__)); continue
            ans = dict(I.YESALL if ans is None else ans)
            if ans.get("a5", "si") != "si" or ans.get("a8", "si") != "si":
                out.append((fid, label, "", "", "skip", "rests on R0574's a5 or a8 (no such question in R0577's sheet; the mouse unplug: his D3 b)")); continue
            q = dict(YESQ)
            for k, v in A74.items():
                q[v] = ans.get(k, "si")
            skip = ("e" if ans.get("a11") == "no" else "") + ("f" if ans.get("a12") == "no" else "")
            r = classify(1, L, q, None, skip)
            out.append(_compare(fid, label, exp, r, J.R74_EXTRA))
    finally:
        I.good = ORIG_GOOD
    return out


RERUN_OVERRIDE = {   # label prefix -> (state, causes or cause, reason): R0577 declares otherwise, by its own rows (R0576's own overrides of R0574's cases, J.R74_OVERRIDE, are added below)
    # (MAJOR-1, 2026-12-02: step b's F12 moved from 18 s to 20.5 s, so R0574's window at t=20 now lies BEFORE the first 'menu opened': its own declaration, FAIL RULE-L, applies again)
    "rule L: a window throttled": ("PASS", None, "the window (t=25) lies after R0577's first 'menu opened' (step b's, 20.5 s): information, DS-9.2"),
    "rule L: a window with ratio 99": ("PASS", None, "the same: the window lies after R0577's first 'menu opened' (20.5 s)"),
    "F12 does not open the menu: no 'menu opened', no swap": ("FAIL", {"MENU-NOT-OPENED", "MENU-NO-CHOICE"}, "R0577's count-based MENU-NO-CHOICE fires with it (C-8): two of the three DF0 choices are absent"),
    "wrong diskette: the Workbench request names another title": ("INVALID", "WRONG-DISKETTE", "read per step (2a N2-7): the count is met, step e's name absent: INVALID WRONG-DISKETTE (2b C3-5)"),
    "wrong diskette: the joystick title's request names another title": ("INVALID", "WRONG-DISKETTE", "the same for step f"),
    "the order is wrong: no swap at all (menu opened, nothing selected)": ("FAIL", {"MENU-NO-CHOICE"}, "R0574's INVALID NO-SWAP RECLASSIFIED (revision 2, C-8): FAIL MENU-NO-CHOICE"),
    "the Workbench swap was refused (load failed)": ("FAIL", {"MENU-REFUSED"}, "R0577's decision D10 (blind_review_s3 MINOR-4): a DF0 swap refused is FAIL MENU-REFUSED, DS-10.8 does not list it as INVALID"),
    "no 'inserted' line after the game's load": ("FAIL", {"MENU-REFUSED"}, "R0577's decision D10: a DF0 swap not inserted is the swap NOT taken, FAIL MENU-REFUSED"),
}
RERUN_SKIP += [
    ("the last status line torn: FAIL TORN-DENSE", "R0576's last line is at 230 s; R0577's log ends at 330 s (its last-line TORN case is its own)"),
    ("DEAD: usb st=dead from t=120 and a dead record", "the record is appended after the last status line, which the drain-faithful generator never prints (R0577's DEAD-PTR is its own KEPT row)"),
    ("a wrong sha in the banner", "R0574's banner-sha row reads a sha the banner carries; R0577's images carry none, its sha rows are the files' (--img-f, --cfg-f: WRONG-SHA, its own rows)"),
]
for _k, _v in J.R74_OVERRIDE.items():
    RERUN_OVERRIDE.setdefault(_k, (_v[0], _v[1], "R0576's declaration, kept: " + _v[2]))


def _compare(fid, label, exp, r, extras=None):
    ov = next((v for k, v in RERUN_OVERRIDE.items() if label.startswith(k)), None)
    if ov:
        exp = dict(st=ov[0], **({"causes": ov[1]} if isinstance(ov[1], set) else {"cause": ov[1]} if ov[1] else {}))
    ex = next((v for k, v in (extras or {}).items() if label.startswith(k)), (set(), ""))
    want_st = exp["st"]
    want_c = CAUSE_MAP.get(exp.get("cause"), exp.get("cause"))
    ok = r["st"] == want_st
    if ok and "causes" in exp:
        ok = exp["causes"] <= r["causes"] and not (r["causes"] - exp["causes"] - ex[0])
    elif ok and want_c and want_st != "PASS":
        ok = r["cause"] == want_c or (want_st == "FAIL" and want_c in r["causes"])
    note = ov[2] if ov else (("R0576 adds %s (its declaration, kept): %s" % (",".join(sorted(ex[0])), ex[1])) if ex[0] and r["causes"] - exp.get("causes", set()) else "")
    return (fid, label, exp_text(exp), describe(r), "ok" if ok else "WRONG", note)




# ---------------------------------------------------------------- the other T-READ3 rows: S3 over both boots, the answers, T-QTEXT, the command line
def extra_rows():
    rows = []
    d = tempfile.mkdtemp(prefix="s3_cli.", dir=os.environ.get("TMPDIR"))
    try:
        pf, ph, pc = os.path.join(d, "r0577_s3_f.log"), os.path.join(d, "r0577_s3_h.log"), os.path.join(d, "r0577_s3_h.cmp.out")
        open(pf, "w").write("\n".join(good1()) + "\n"); open(ph, "w").write("\n".join(good2()) + "\n"); open(pc, "w").write("\n".join(cmp_pass()) + "\n")
        base = ["--f", pf, "--h", ph, "--hcmp", pc, "--df0-f", DF0F, "--shell-disk", SHELL, "--wb-disk", WB, "--game-disk", GAME, "--df1-disk", DF1, "--swap-disk", SWAP, "--df1-fnv", FNV1]
        yes = sum((["--q%d" % n, "si"] for n in R3.QUESTIONS_F), []) + sum((["--h%d" % n, "si"] for n in R3.QUESTIONS_H), [])
        import io, contextlib
        def cli(args):
            buf = io.StringIO()
            try:
                with contextlib.redirect_stdout(buf), contextlib.redirect_stderr(io.StringIO()):
                    code = R3.main(args)
            except SystemExit as e:
                code = e.code
            except Exception as e:                                  # a crash after read_boot (blind_review_s3 / the crash in hypotheses()) is a row, never the end of the run
                code = "CRASH %s: %s" % (type(e).__name__, str(e)[:80])
            return code, buf.getvalue()
        c, o = cli(base + yes)
        rows.append(("CLI", "the run sheet's command on the two good synthetic logs: S3 VERDICT PASS, exit 0", "exit 0, S3 VERDICT PASS", "exit %s" % c, c == 0 and "S3 VERDICT PASS" in o, ""))
        c, o = cli(base + [x if x != "si" else "si" for x in yes[:-1]] + ["na"])
        rows.append(("NA", "h8 'na': a usage error (no question accepts na), exit 4", "exit 4", "exit %s" % c, c == 4, ""))
        c, o = cli(base + yes[:-2])
        rows.append(("NA", "h8 missing: a usage error, exit 4", "exit 4", "exit %s" % c, c == 4, ""))
        c, o = cli(base + yes + ["--skipped-f", "z"])
        rows.append(("SKIP", "--skipped-f names a step the sheet does not have: a usage error, exit 4", "exit 4", "exit %s" % c, c == 4, ""))
        open(pc, "w").write("\n".join(cmp_fail(1500)) + "\n")
        c, o = cli(base + yes)
        rows.append(("S3", "boot 1 PASS, boot 2 FAIL PERTURBED: S3 VERDICT FAIL, exit 1", "exit 1, S3 VERDICT FAIL", "exit %s" % c, c == 1 and "S3 VERDICT FAIL" in o and "HP3 REFUTED" in o, ""))
        open(pc, "w").write("\n".join(CMP_REFUSED) + "\n")
        c, o = cli(base + yes)
        rows.append(("S3", "boot 1 PASS, boot 2 INVALID ORACLE-REFUSED: S3 VERDICT INVALID, exit 3", "exit 3", "exit %s" % c, c == 3 and "S3 VERDICT INVALID" in o, ""))
        open(pc, "w").write("\n".join(cmp_pass()) + "\n")
        c, o = cli(base[:2] + [os.path.join(d, "absent.log")] + base[2:] + yes)
        c, o = cli(["--f", os.path.join(d, "absent.log")] + base[2:] + yes)
        rows.append(("FP27", "a log unreadable (absent): exit 2", "exit 2", "exit %s" % c, c == 2, ""))
        open(os.path.join(d, "empty.log"), "w").close()
        c, o = cli(["--f", os.path.join(d, "empty.log")] + base[2:] + yes)
        rows.append(("FP27", "a log unreadable (empty): exit 2", "exit 2", "exit %s" % c, c == 2, ""))
        c, o = cli(base[:4] + ["--hcmp", os.path.join(d, "absent.cmp.out")] + base[6:] + yes)
        rows.append(("FP27", "the .cmp.out absent: exit 2", "exit 2", "exit %s" % c, c == 2, ""))
        # the FULL reading path (R3.main: read_boot, hypotheses, the table, the verdict) per verdict class and per boot-1 FAIL that HP2 reads (the crash in hypotheses(), 2026-12-02)
        def e2e(fid, label, L1, ans, want_code, want):
            open(pf, "w").write("\n".join(L1) + "\n")
            args = base + sum((["--%s" % k, v] for k, v in ans.items()), [])
            c, o = cli(args)
            ok = c == want_code and all(w in o for w in want) and "HYPOTHESES (SPEC 13)" in o and "S3 VERDICT" in o
            rows.append((fid, label, "exit %s, %s" % (want_code, "; ".join(want))[:40], "exit %s" % c, ok, "" if ok else ("exit %s; %s" % (c, o[-160:].replace("\n", " | ")))))
        e2e("E2E", "the full reading: boot 1 q3 no: BOOT 1 FAIL MENU-KEYS, HP2 REFUTED, S3 VERDICT FAIL, exit 1", good1(), Q(q3="no"), 1, ["BOOT 1 FAIL (MENU-KEYS", "HP2 REFUTED", "S3 VERDICT FAIL"])
        e2e("E2E", "the full reading: boot 1 q5 no: BOOT 1 FAIL RESET-KEYS, HP2 REFUTED, exit 1", good1(), Q(q5="no"), 1, ["BOOT 1 FAIL (RESET-KEYS", "HP2 REFUTED", "S3 VERDICT FAIL"])
        e2e("E2E", "the full reading: boot 1 with no 'menu opened' line: FAIL MENU-NOT-OPENED, HP2 REFUTED, exit 1", good1(nomenu=1), Q(), 1,
            ["FAIL-ROW MENU-NOT-OPENED", "HP2 REFUTED", "S3 VERDICT FAIL"])
        e2e("E2E", "the full reading: boot 1 step b's request missing: FAIL MENU-NO-CHOICE, HP2 REFUTED, exit 1", good1(no_shell_req=1), Q(), 1,
            ["BOOT 1 FAIL (MENU-NO-CHOICE", "HP2 REFUTED", "S3 VERDICT FAIL"])
        e2e("E2E", "the full reading: boot 1 no reset after step b and q5 no: FAIL RESET-KEYS from the log, HP2 REFUTED, exit 1", good1(resets=(40, 110)), Q(q5="no"), 1,
            ["FAIL-ROW RESET-KEYS", "HP2 REFUTED", "S3 VERDICT FAIL"])
        e2e("E2E", "the full reading, PASS: two good boots, every HP line printed, exit 0", good1(), Q(), 0, ["BOOT 1 PASS", "BOOT 2 PASS", "HP2 CONFIRMED", "S3 VERDICT PASS"])
        e2e("E2E", "the full reading, INVALID from boot 1: q1 no (NOT-COLD), exit 3", good1(), Q(q1="no"), 3, ["BOOT 1 INVALID (NOT-COLD", "S3 VERDICT INVALID"])
        e2e("E2E", "the full reading, FAIL from boot 1's log: LED not acknowledged, exit 1", good1(led_fail=1), Q(), 1, ["BOOT 1 FAIL (LED-NOT-ACK", "S3 VERDICT FAIL"])
        e2e("E2E", "the full reading, INVALID from boot 1's log: no trace of step g (G3-3), HP6 NOT-REACHED, exit 3",
            good1(pad_noreplug=1, pad_g="notrace", px_adj=[(150.0, {"unmount": -1})]), Q(), 3, ["BOOT 1 INVALID (CPRO-NOT-REPLUGGED", "HP6 NOT-REACHED", "S3 VERDICT INVALID"])
        open(pf, "w").write("\n".join(good1()) + "\n")
        # the run sheet (blind_review_s3: MAJOR-1's step a, MINOR-5's block, N3, N4; the D4 / G3-3 texts)
        rel = os.path.join(ROOT, "releases/R0577_USB_Default_Switch/docs")
        sheet_txt = open(os.path.join(rel, "gate3/run_sheet.txt"), encoding="utf-8").read()
        rows.append(("SHEET", "step a of boot 1 says 'ASPETTA ALMENO TRENTA SECONDI (guarda l'orologio)' (MAJOR-1)", "present", "present" if "ASPETTA ALMENO TRENTA SECONDI (guarda l'orologio)" in sheet_txt else "absent",
                     "ASPETTA ALMENO TRENTA SECONDI (guarda l'orologio)" in sheet_txt, ""))
        blk = re.search(r"^-+ INIZIO DEL BLOCCO DA INCOLLARE IN BASH -+\n(.*?)^-+ FINE DEL BLOCCO -+$", sheet_txt, re.M | re.S)
        bt = blk.group(1) if blk else ""
        import subprocess
        syn = subprocess.run(["bash", "-n"], input=bt, capture_output=True, text=True) if blk else None
        bad = [] if blk else ["no block between the markers"]
        if syn is not None and syn.returncode != 0:
            bad.append("bash -n: " + syn.stderr.strip()[:80])
        if re.search(r"^\s*SHELL=", bt, re.M):
            bad.append("SHELL= overwrites the login shell's variable")
        if blk and "python3 -I -B /home/francesco/aminds-build/r0577-gate0-wt/releases/R0577_USB_Default_Switch/tests/target/read_s3.py" not in bt:
            bad.append("the reader is not called by its absolute path")
        if blk and (re.search(r"(?<![/\w])logs/", bt) or "/home/francesco/projects/Aminds/logs/r0577_s3_f.log" not in bt):
            bad.append("the logs are not named by their absolute paths")
        if blk and re.search(r"(?<![/\w])tools/", bt):
            bad.append("tools/ by a relative path")
        rows.append(("SHEET", "the 'COME LEGGO I LOG' block: bash -n clean, no SHELL=, the reader and the logs by absolute path (MINOR-5)", "no defect", "; ".join(bad)[:40] or "no defect", not bad, "; ".join(bad)))
        rows.append(("SHEET", "N3: the note on the receiver's drop says the trigger is rd=dropped only (the reset only names the port)", "rd=dropped",
                     "ok" if "solo una riga \"rd=dropped\"" in sheet_txt else "absent", "solo una riga \"rd=dropped\"" in sheet_txt, ""))
        rows.append(("SHEET", "N4: no 'ESATTAMENTE questi sei dischetti' (it read as 'remove every other diskette')", "absent", "present" if "ESATTAMENTE questi sei dischetti" in sheet_txt else "absent",
                     "ESATTAMENTE questi sei dischetti" not in sheet_txt, ""))
        g_row = next((l for l in sheet_txt.split("\n") if l.startswith("  stacco e ricollegamento del Competition Pro (passo g)")), "")
        exc = next((l for l in sheet_txt.split("\n") if "ECCEZION" in l and "NOT-JUDGED" in sheet_txt), "")
        need = ["LOG-NOT-DRAINED", "RECV-DROPPED", "due minuti", "passo g", "saltato"]
        blkx = sheet_txt[sheet_txt.find(exc):sheet_txt.find(exc) + 900] if exc else ""
        okx = "UNICA ECCEZIONE" not in sheet_txt and exc != "" and all(n_ in blkx for n_ in need)
        rows.append(("SHEET", "s3b NIT-1: the sheet's exceptions to 'every FAIL first' list every hold (LOG-NOT-DRAINED, RECV-DROPPED, under two minutes, step g with no trace, a declared skip)",
                     "all five", "ok" if okx else "UNICA / missing", okx, exc[:80]))
        rows.append(("SHEET", "D4 (G3-3): the verdict table's step-g row says what the reader does (no trace: NON VALE; a partial trace or q15/q16 no: FAIL)", "G3-3 in the row",
                     "ok" if "G3-3" in g_row and "FAIL" in g_row else "the old row", "G3-3" in g_row and "FAIL" in g_row, g_row[-80:]))
        # T-QTEXT: the reader, the plan and the run sheet; a negative-form sentence fails it
        rel = os.path.join(ROOT, "releases/R0577_USB_Default_Switch/docs")
        plan, sheet = os.path.join(rel, "gate1/sitting_plan.txt"), os.path.join(rel, "gate3/run_sheet.txt")
        b = R3.qtext_check(plan, sheet)
        rows.append(("T-QTEXT", "the 24 sentences are equal in the reader, the plan and the run sheet, each once, in the positive form", "no defect", "; ".join(b)[:80] or "no defect", not b, "; ".join(b)))
        neg = os.path.join(d, "plan_neg.txt")
        open(neg, "w").write(open(plan, encoding="utf-8").read().replace('"dopo lo stacco del Competition Pro il personaggio si e\' fermato"', '"dopo lo stacco del Competition Pro il personaggio non si e\' mosso"'))
        b = R3.qtext_check(neg, sheet)
        rows.append(("T-QTEXT", "a negative-form q15 in the plan ('non si e' mosso'): T-QTEXT fails", "a defect", "%d defect(s)" % len(b), any("q15" in x for x in b), ""))
        drift = os.path.join(d, "sheet_drift.txt")
        open(drift, "w").write(open(sheet, encoding="utf-8").read().replace('"il gioco del joystick e\' partito"', '"il gioco e\' partito"'))
        b = R3.qtext_check(plan, drift)
        rows.append(("T-QTEXT", "q13's sentence drifted in the run sheet: T-QTEXT fails", "a defect", "%d defect(s)" % len(b), any("q13" in x for x in b), ""))
        saved = R3.QUESTIONS_H[8]
        R3.QUESTIONS_H[8] = "non hai toccato niente dopo il joystick"
        b = R3.qtext_check(plan, sheet)
        R3.QUESTIONS_H[8] = saved
        rows.append(("T-QTEXT", "a negative-form h8 in the reader: T-QTEXT fails", "a defect", "%d defect(s)" % len(b), any("h8 in the reader" in x for x in b), ""))
        rows.append(("NA", "check_answers: every answer si or no", "na rejected", "ok", len(R3.check_answers(dict(YESQ, q4="na"))) == 1 and not R3.check_answers({k: R3.norm(v) for k, v in YESQ.items()}), ""))
    finally:
        for f in os.listdir(d):
            os.unlink(os.path.join(d, f))
        os.rmdir(d)
    return rows


def fuzz(n, seed=577):
    rnd = random.Random(seed)
    bad = []
    for k in range(n):
        o1 = {"lag": rnd.uniform(0.0, 1.99), "floor_rate": rnd.choice([113, 118, 125]), "pre_floor": rnd.choice([0, 12, 60, 99]), "pre_defer": rnd.choice([0, 17, 41231]),
              "epst": rnd.choice([(), (60, 120, 180, 240, 300)]), "end": rnd.choice([300, 330, 360])}
        r = classify(1, good1(**o1))
        if r["st"] != "PASS":
            bad.append(("b1", k, r["st"], r["cause"], r["why"][:100]))
        o2 = {"lag": rnd.uniform(0.0, 1.99), "floor_rate": rnd.choice([113, 118, 125]), "epst": rnd.choice([(), (60, 120, 180, 240, 300)]), "end": rnd.choice([300, 330]),
              "lead": {rnd.choice([10, 15, 20]): -189886}}
        r = classify(2, good2(**o2), cmp=cmp_pass(o2["end"] * 50 - 100))
        if r["st"] != "PASS":
            bad.append(("b2", k, r["st"], r["cause"], r["why"][:100]))
    return bad


def main(argv):
    quick = "--quick" in argv
    only = [a[len("--only="):] for a in argv if a.startswith("--only=")]
    table, bad = [], 0
    allc = cases() + names_cases()
    miss = names_accounting(allc)
    for c in allc:
        if only and not any(o in c[0] or o in c[1] for o in only):
            continue
        r, ok = run_case(c)
        table.append((c[0], c[1], c[2], exp_text(c[4]), describe(r), ok, r["why"]))
        bad += not ok
        if not ok and "-v" in argv:
            print("WRONG", c[0], c[1][:100]); print("   got", describe(r), r["why"][:300]); print("   rows", [x for x in r["rows"] if x.startswith(("FAIL-ROW", "NOT-JUDGED", "ORACLE", "REMOVED"))][:8])
    if not only:
        for fid, label, e, g, ok, why in extra_rows():
            table.append((fid, label, 0, e, g, ok, why)); bad += not ok
        nfz = 6 if quick else 25
        fz = fuzz(nfz)
        table.append(("T-READER", "%d random good logs of each boot (lags, the pre-init stall, the floor rate, epst batches, lengths, an H lead_min_us of -189886): none other than PASS" % nfz, 0,
                      "all PASS", "all PASS" if not fz else "%d not PASS" % len(fz), not fz, str(fz[:2])))
        bad += bool(fz)
    for fid, label, boot, e, g, ok, why in table:
        print("%-8s b%d %-120s %-40s %-40s %s" % (fid, boot, label[:120], e[:40], g[:40], "ok" if ok else "*** WRONG: " + why[:120]))
    if not only or "--rerun" in argv:
        for nm, fn in (("R0576's", rerun76), ("R0574's", rerun74)):
            rr = fn()
            nr = sum(1 for x in rr if x[4] == "ok"); ns_ = sum(1 for x in rr if x[4] == "skip"); nw = sum(1 for x in rr if x[4] == "WRONG")
            bad += nw
            if "--table" in argv or "-v" in argv:
                print("\n%s boot-1 injections re-run through read_s3.py (R0577's sheet; skipped where they rest on a step or question R0577 has not):" % nm)
                for fid, label, e, g, st, why in rr:
                    if st != "ok" or "--table" in argv:
                        print("  %-8s %-5s %-110s %s" % (fid, st, label[:110], ("declared %s, read %s%s" % (e, g, ("; " + why) if why else "")) if st != "skip" else why))
            print("%s injections through read_s3.py: %d classified as declared, %d skipped (a step or question R0577's sheet does not have, or an edit of their own image's text), %d wrong" % (nm, nr, ns_, nw))
    print("DS-11.5 by name: %d REMOVED and %d KEPT names, each with its row: %s" % (len(R3.REMOVED_B2), len(R3.KEPT_B2), "yes" if not miss else "NO: missing %s" % miss))
    bad += bool(miss)
    nwt = sum(1 for x in table if not x[5])
    print("inject_s3: %d injections, %d classified as declared, %d wrong" % (len(table), len(table) - nwt, nwt))
    return 1 if bad else 0


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
