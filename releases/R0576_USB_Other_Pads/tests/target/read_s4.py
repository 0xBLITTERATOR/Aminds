#!/usr/bin/env python3
"""read_s4.py - R0576's reader of the sitting S4 (ONE boot, image kernel8-r0576-f, log r0576_s4_f.log; specs/usb_other_pads.md OP-11.4, OP-11.5, OP-18.3, OP-18.4, AT-8, HP1-HP9; the criteria were
written there BEFORE this script; the run sheet is docs/gate3/run_sheet.txt).

  python3 -I -B read_s4.py --f r0576_s4_f.log --df0 <the Spooky Town diskette in DF0> --wb-disk <Workbench 1.3 diskette> --game-disk <joystick title diskette>
                           --q1 si|no ... --q9 si|no [--img <the kernel file he booted>] [--cfg <the config.txt he booted>]
  python3 -I -B read_s4.py --selftest

His nine answers, in the run sheet's order (every one si or no: NO question accepts "na", because every step of the sheet is mandatory; see below):
  q1 "il joystick era collegato prima di accendere"          q2 "il puntatore segue la mano in tutte e quattro le direzioni"   q3 "il tasto sinistro seleziona un'icona"
  q4 "il tasto destro apre la barra dei menu"                q5 "il titolo del joystick e' partito"                             q6 "il Competition Pro muove e spara"
  q7 "scrivendo sulla tastiera con una direzione tenuta, la direzione non cambia"         q8 "dopo aver scollegato il Competition Pro non resta nessuna direzione premuta"
  q9 "dopo aver ricollegato il ricevitore la tastiera funziona"
WHY NO "na" (N-5's lesson: "na" only where the plan allows it): the sitting plan (docs/gate1/sitting_plan.txt) and the run sheet make steps a-f all mandatory, and each question asks about a step
of them; R0574's one "na" (its a8, the mouse unplugged with a button held) belonged to a step R0576's plan does not have. A step not done is an INVALID boot (repeated once), never an "na".

HOW R0574's READER IS REUSED (not edited, not copied): releases/R0574_USB_Mouse_Joystick/tests/target/read_s3b.py is LOADED BY PATH as a private module instance and its read_boot() reads the log
as boot 1 of S3b (the banner, the capture, the keyboard's, the mouse's and the Competition Pro's rows, the identities IP1-IP10b with N-5's TRUE-interval rules, rule L, the swaps, the resets, the dump
identity, HP2's 0x0738 row, the cold-plug cross-check). His answers are mapped onto R0574's: a1=q1, a2=q2, a3=q3, a4=q4, a10=q5, a6=q6, a7=q8; R0574's a5, a8, a9, a11, a12 have no question in R0576's
sheet and are given as "no answer" (None), which R0574's reader reads as neither si nor no (no row fires, no premise is denied). TWO R0574 rows are read differently here. (1) AMENDED by SPEC OP-11.4: IP7's first inequality
(pd_chg <= pd_rep) is replaced under the option by IPX3 (pd_chg <= pd_rep + px_flush + px_unmount: a flush or a non-last unmount's recomputation publishes a SW_STATE with no fed report); the
private instance's identities() is wrapped to drop exactly that row, and IPX3 is read below. (2) The dump identity (MJ-9.2, check_dump) is read PER DUMP, because the sheet's
step f re-enumerates the receiver and R0574's function keyed one dump per (slot, if) per boot (the wrapper below, the rule's meaning unchanged). Every other R0574 row stands as written.

THE R0576 ROWS (OP-11.4, OP-11.5, OP-18.3): IPX1-IPX5 on every status line that carries the full snapshot (kb, pt, pd and px); the PADCLS record count = the expected px_walk = the hid LEN
records (rdlen=) of class 3/0/0 interfaces of non-named devices, each LEN record attributed to the dev and if records of its slot that FOLLOW it (the same enumeration: the board prints them
after hid, rdesc and padcls; blind_review_s4 MAJOR-1, the dated note on OP-11.5 replaces N2-3's "in force at its own log line"; rdesc_check.parse_log's LEN list reused, not its backward
attribution), an interface with rd=stall or rd=skip having no LEN record and no count; px_walk on the last snapshot within [total - late, total] (late: the LEN records printed after that
snapshot's line); EVERY PADCLS record of a descriptor of at most 256 bytes equal to docs/gate1/rdesc_check.py's predict() on the bytes the same log dumped (every field but dt, slot and if;
POOLFULL is INFORMATION: it depends on the other pads); the receiver 3151:4011's two lines FIXED BEFORE THE SITTING from the S3b log (if1 and if2 below) and its bytes equal to those typed in T-RECV
(a receiver whose bytes differ is a FAIL of identity, not a new prediction); a PADCLS record above 2,000 us (its own us figure) FAIL; px_rid > 0 with no interface driven FAIL; px_mount -
px_unmount = 1 at the end (the Competition Pro attached); pd_lost 0; the receiver re-enumerated (step f; HP7) and the Competition Pro re-plugged (step e; HP6); INFORMATION: px_prj, px_or, px_defer,
px_flush, px_dt_max, px_mfull, a driven interface, a descriptor over 256 bytes ("not checkable from the log").

R-S3B-READER-TORN (register; this reader's rule, decided before the sitting): a TORN status line is one whose kb/pt/pd/px snapshot is absent (" kb: - pt: - pd: - px: -" by design when core 0's
seqlock read straddles core 3's publication, or a token that does not parse). A tear needs core 0 to read within the few hundred nanoseconds of core 3's once-a-second publication, so it is rare
by construction: the two real S3b logs (126 and 75 status lines) hold 0. The boot is FAIL "TORN-DENSE" (a stuck or racing stats publication, a code defect: the identities could not be read)
if ANY of: (a) more than 10 percent of the status lines are torn; (b) three or more CONSECUTIVE status lines are torn (15 s of guest time with no identity read); (c) the LAST status line is torn (the
end-of-sitting rows would read a stale snapshot). No minimum count of untorn lines is added: a log shorter than two minutes is R0574's INVALID BOOT-NOT-COMPLETED, and on a complete
log (at least 24 lines) rule (a) already leaves at least 21 untorn. The number of torn lines is always printed.

BLIND_REVIEW_S4 (2026-12-01; docs/gate3/blind_review_s4.md; decided before the sitting; the dated notes in specs/usb_other_pads.md OP-11.5 and OP-18.3):
  A CAPTURE CUT MID-LINE (BLOCKER-2): a last line with no line end ('\n'; a file ending in '\r' lost its '\n') is DROPPED before every rule, R0574's included (its lines_of is wrapped), and printed
  as INFORMATION ("THE CAPTURE WAS CUT MID-LINE"): a status line cut by the power-off is not a torn line, and its missing ratio= is not a capture defect.
  LOG-NOT-DRAINED (BLOCKER-1): core 0 prints core 3's ring records ONLY in usb0_drain(), just after each status line (guest.c:1409 -> usb0_after_status -> usb_boot.c:1515-1538), at most 16
  records and 512 bytes a call (usb_boot.c:673-674), while the counters reach the status line's snapshot within a second (usb_worker.c:270-273): when a boot ends the snapshot may be AHEAD of
  the printed records. THE DRAIN WAS IDLE iff, after the last ring record that is not an epst record, the log holds TWO status lines with NO ring record of any kind between them (the drain
  after the first printed nothing: core 3's ring was empty; the second line shows that drain finished before the log ended). epst records are never "the last record": core 3 takes the epst
  snapshots on its own clock, at 60 s, 120 s, ... 600 s (usb_worker.c:254-256, USBH_EPST_S and USBH_EPST_N, usb_host.h:337-338), whatever the sitting does; but an epst record between the two
  lines spoils that pair (a drain that printed something was not shown empty). A dropped cut last line that begins as a ring record other than epst is a record printed after the last
  status line: not idle. Not idle -> INVALID LOG-NOT-DRAINED (repeated once; the run sheet's two untouched minutes after step f make it idle). It takes precedence over INVALID
  RECV-NOT-REPLUGGED and over EXACTLY the FAIL INSTANCES whose shape undrained records can make (blind_review_s4b F1; the ring is FIFO and a drain prints a prefix of it), printed
  "NOT-JUDGED <row> (LOG-NOT-DRAINED)": PADCLS-COUNT only with FEWER PADCLS records than LEN records, every unmatched LEN record after the last PADCLS record; PX-WALK only with px_walk
  ABOVE the printed LEN records; PX-VERDICTS only when every verdict count in error is ABOVE its printed PADCLS records; DUMP only for a SHORT dump that is a whole prefix and that no record
  but an epst follows. Every other instance of these rows, and every other FAIL, is reported before it (N-5). The one residual: an empty drain can also be a drain that found less than 1,024 bytes free in the UART's 4,096-byte ring (usb_boot.c:1527, uart0.c:113); its records then
  print after the next status line, so only a log that ends exactly there could hide them.
  RECV-DROPPED (MINOR-1): the receiver left the bus during a descriptor request (rd=dropped; its vid:pid joins the learned list, so its later enumerations are rd=skip and its keyboard is not
  mounted: usb_enum.c:1488-1493, :1098-1101, :1120): a plug event, not a reading of step f. THE TRIGGER (blind_review_s4b F2) is an rd=dropped record of the receiver (the last port connect
  before it on a port the receiver is attached to, or the slot's previous device the receiver); an rd=skip alone never fires it (E18's SET_PROTOCOL STALL prints rd=skip and note kbdproto
  with the receiver on the bus, usb_enum.c:1578-1583). INVALID RECV-DROPPED (repeated once; a second time the coordinator stops and asks him), which takes
  precedence over its two consequences, RECV-RECORDS and R0574's NOT-PRESENT (printed NOT-JUDGED); every other FAIL first.
  A LEN or PADCLS record's enumeration (blind_review_s4b F5): its dev and if records are searched forward only up to the slot's next gone record (an abandoned enumeration ends there).
  The cut line (F6): a fragment that may still become epst or another record ('[U' .. '[USBH] e') counts as a record (conservative: a repeat, about 1e-4 per sitting); a lone '[' does not;
  nothing left after the last '\n' once '\r' is deleted is no cut line.
  One numbering of the lines (MINOR-5): the text given to rdesc_check.parse_log has the characters str.splitlines() splits on and split("\n") does not replaced by '?'.

Exit: 0 PASS, 1 FAIL, 2 the log unreadable, 3 INVALID, 4 a usage error. ORDER of the verdict (R0574's, kept): (1) INVALID of the capture itself (two banners, late capture, wrong image, no USB boot
line); (2) EVERY FAIL the log shows, R0574's rows and R0576's, except those whose premise his answers or the cold-plug cross-check deny (the Competition Pro's rows when it was not cold-plugged)
and those held as NOT-JUDGED by LOG-NOT-DRAINED or RECV-DROPPED (above); the capture INVALIDs STATUS-GAP and STATUS-RATIO and a log shorter than two minutes yield to any FAIL (N-5);
(2b) INVALID LOG-NOT-DRAINED, then INVALID RECV-DROPPED (blind_review_s4); (3) INVALID of the precondition or the order (q1 no or the log's cold cross-check, q5 no, the swaps, no reset after a
swap, step e or step f not done, a wrong image sha); (4) his FAIL answers.
"""
import hashlib, importlib.util, os, re, sys

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.abspath(os.path.join(HERE, "..", "..", "..", ".."))


def _load(name, rel):
    sp = importlib.util.spec_from_file_location(name, os.path.join(ROOT, rel))
    m = importlib.util.module_from_spec(sp)
    sys.dont_write_bytecode = True
    sp.loader.exec_module(m)
    return m


R = _load("read_s3b_for_r0576", "releases/R0574_USB_Mouse_Joystick/tests/target/read_s3b.py")      # R0574's reader, a PRIVATE instance (not edited)
RC = _load("rdesc_check_for_r0576", "releases/R0576_USB_Other_Pads/docs/gate1/rdesc_check.py")      # the Gate 1/2 model of the selection (not edited)

Unreadable = R.Unreadable
YES, NO = R.YES, R.NO
NAME = "r0576-f"
LOGNAME = "r0576_s4_f.log"
# the delivered image (docs/gate3/images_build.txt; the run sheet): pinned
PIN_IMG = "08a70c4457162b5c18e75d46110aeb099cb3fb7c028845e69fd080a7fb7ea237"
PIN_CFG = "4fd2d424c2231e285f132ae9739ffe3c6637343de5dec4ccefac7bcb1457e340"
PIN_ELF = "ec1eeaa27e7126f88e490e7033c95fada91a47a573ddd43acb987fd67b969ed4"
DT_MAX_US = 2000        # OP-10.2: a detector, a quarter of the mouse floor's 8 ms period
TORN_FRAC, TORN_RUN = 0.10, 3     # R-S3B-READER-TORN's rule (the docstring)
RECEIVER = ("3151", "4011")
# THE RECEIVER'S TWO LINES, FIXED BEFORE THE SITTING (docs/gate3/s3b_log_reading.txt; T-RECV in tests/host/test_pad_sel.c) and its bytes as typed there
RECV_LINE = {1: "coll=0/0 verdict=notjoy app=c:1 rid=0 cand=0 extra=0 len=177/0 mps=16 f=0x00",
             2: "coll=0/0 verdict=notjoy app=ffff:2 rid=0 cand=0 extra=0 len=20/0 mps=8 f=0x00"}
RECV_HEX = {1: "050c0901a101850319002a3c031500263c03950175108100c005010980a101850205011981298315002501950375018102950175058101c005010906a101850105071500250119002977957875018102c005010902a10185060901a1000509150025011901290575019505810295038101050116018026ff7f093009317510950281061581257f0938750895018106050c0a380295018106c0c006ffff0901a10185050901150026ff00750895038102c0",
            2: "06ffff0902a10109021580257f95407508b102c0"}

PX = re.compile(r" px: walk=(\d+) drv=(\d+) notjoy=(\d+) struct=(\d+) other=(\d+) full=(\d+) mnt=(\d+)/(\d+) rid=(\d+) or=(\d+) defer=(\d+) flush=(\d+) coll=(\d+) dtmax=(\d+) prj=(\d+) mfull=(\d+)(?= |$)")
PXNAMES = ["walk", "drv", "notjoy", "struct", "other", "full", "mount", "unmount", "rid", "or", "defer", "flush", "coll", "dtmax", "prj", "mfull"]
PADCLS = re.compile(r"^\[USBH\] padcls t=(\d+) slot=(\d+) if=(\d+) (coll=\d+/\d+ verdict=(\w+) app=(\S+) rid=\d+ cand=\d+ extra=\d+ len=\d+/\d+ mps=\d+) dt=(\d+)/(\d+) f=(0x[0-9a-f]{2})(?: #\d+)?$")
CNTFRQ = re.compile(r" cntfrq=(\d+)")

# ---------------------------------------------------------------- the one R0574 row amended (OP-11.4: IPX3 replaces IP7's first inequality under the option)
_orig_identities = R.identities


def _identities_r0576(S, why, pairinfo=None):
    tmp = []
    _orig_identities(S, tmp, pairinfo)
    why.extend(w for w in tmp if not (w[0] == "IP7" and w[2].startswith("pd_chg ")))


R.identities = _identities_r0576

# ---------------------------------------------------------------- the second R0574 row read per dump (the sheet's step f replugs the receiver: its interfaces are dumped once per enumeration)
# R0574's check_dump (MJ-9.2) keys the rdesc records by (slot, if) for the whole boot and compares them with the LAST HID LEN record of that (slot, if): right for R0574's sheet, where no 3/0/0
# interface was enumerated twice, and a false FAIL for R0576's, where the receiver is replugged (24 records for one 177-byte descriptor). The rule's meaning is kept PER DUMP: each run of records
# that starts at off=0 is one dump and is checked by R0574's own function against the HID LEN record of the same (slot, if) printed before it.
_orig_check_dump = R.check_dump
_CUR = {"L": [], "dump_drain": set()}


def _check_dump_per_dump(rec):
    L = _CUR["L"]
    lens = {}
    for i, l in enumerate(L):
        m = R.REC_HID.match(l)
        if m and m.group(4):
            lens.setdefault((int(m.group(2)), int(m.group(3))), []).append((i, int(m.group(4)), int(m.group(5), 16)))
    bad = []
    for key, chunks in rec["rdesc"].items():
        runs, cur = [], None
        for c in chunks:
            if c[0] == 0 or cur is None:
                cur = []
                runs.append(cur)
            cur.append(c)
        for run in runs:
            before = [x for x in lens.get(key, []) if x[0] < run[0][3]]
            hl = {key: (before[-1][1], before[-1][2], before[-1][0])} if before else {}
            b = _orig_check_dump({"rdesc": {key: run}, "hidlen": hl})
            # blind_review_s4b F1: the only dump defect undrained records can make is a SHORT dump that is a whole prefix (offsets 0, 16, ...) and that no record but an epst follows
            # (the ring is FIFO: a later record printed means this dump's records were all printed); only such an instance may be held by LOG-NOT-DRAINED
            ln, want = run[0][1], (min(run[0][1], 256) + 15) // 16
            if b and len(run) < want and all(c[0] == 16 * k and c[1] == ln for k, c in enumerate(run)) and \
                    not any(RING.match(l) and not l.startswith("[USBH] epst ") for l in L[run[-1][3] + 1:]):
                _CUR["dump_drain"].update(b)
            bad += b
    return bad


R.check_dump = _check_dump_per_dump

# ---------------------------------------------------------------- blind_review_s4 BLOCKER-2: a capture cut mid-line (decided 2026-12-01, before the sitting)
# R0574's lines_of (the private instance's, wrapped, not edited) deletes every '\r' and NUL and splits on '\n'. A LAST LINE with no '\n' after it was cut by the power-off or by the
# capture's stop: it is DROPPED here, before every rule (R0574's and R0576's both read through this wrapper), and printed as INFORMATION. A file that ends with '\r' (a CRLF capture
# that lost its last '\n') ends with an unterminated line too: it is dropped the same way. A whole capture ends with '\n' ('\r\n'), and nothing is dropped.
_orig_lines_of = R.lines_of


def _lines_of_r0576(path):
    L = _orig_lines_of(path)                    # raises Unreadable for an unreadable or empty file, exactly as R0574's
    raw = open(path, "rb").read().replace(b"\0", b"")
    _CUR["cut"] = None
    if not raw.endswith(b"\n") and L[-1] != "":         # blind_review_s4b F6.3: nothing left after the last '\n' once '\r' is deleted (a '\n\r' capture) is no cut line
        frag = L[-1]
        _CUR["cut"] = frag
        L = L[:-1] + [""]                       # the shape of a whole capture: a final empty element after the last '\n'
        if not any(l.strip() for l in L):
            raise Unreadable("%s: no complete line (the capture holds one unterminated line)" % path)
    return L


R.lines_of = _lines_of_r0576
_CUR["cut"] = None


def parse_px(S):
    """px per status line (None when absent or torn) and the torn flag of each line"""
    for s in S:
        m = PX.search(s["line"])
        s["px"] = dict(zip(PXNAMES, map(int, m.groups()))) if m else None
        s["full"] = bool(s["snap"] and s["px"])
    return S


def torn_rule(S):
    """R-S3B-READER-TORN: -> (n_torn, reason or None)"""
    n = len(S)
    torn = [not s["full"] for s in S]
    nt = sum(torn)
    run = best = 0
    for t in torn:
        run = run + 1 if t else 0
        best = max(best, run)
    why = []
    if n and nt > TORN_FRAC * n:
        why.append("%d of %d status lines torn (> %d percent)" % (nt, n, int(TORN_FRAC * 100)))
    if best >= TORN_RUN:
        why.append("%d consecutive torn status lines (>= %d)" % (best, TORN_RUN))
    if n and torn[-1]:
        why.append("the last status line is torn (the end-of-sitting rows would read a stale snapshot)")
    return nt, ("; ".join(why) if why else None)


def ipx(S, why):
    for s in S:
        if not s["full"]:
            continue
        x, d = s["px"], s["pd"]
        if x["walk"] != x["drv"] + x["notjoy"] + x["struct"] + x["other"] + x["full"]:
            why.append(("IPX1", s["lbl"], "px_walk %d != drv %d + notjoy %d + struct %d + other %d + full %d" % (x["walk"], x["drv"], x["notjoy"], x["struct"], x["other"], x["full"])))
        if not (0 <= x["mount"] - x["unmount"] <= 8):
            why.append(("IPX2", s["lbl"], "px_mount - px_unmount = %d outside 0..8" % (x["mount"] - x["unmount"])))
        if d["chg"] > d["rep"] + x["flush"] + x["unmount"]:
            why.append(("IPX3", s["lbl"], "pd_chg %d > pd_rep %d + px_flush %d + px_unmount %d" % (d["chg"], d["rep"], x["flush"], x["unmount"])))
        if x["or"] > d["chg"]:
            why.append(("IPX4", s["lbl"], "px_or %d > pd_chg %d" % (x["or"], d["chg"])))
        if x["flush"] > x["defer"]:
            why.append(("IPX5", s["lbl"], "px_flush %d > px_defer %d" % (x["flush"], x["defer"])))


def pred_line(d, mps):
    r = RC.predict(d, mps)[0]
    app = "none" if r["app"] is None else "%x:%s" % (r["app"][0], "-" if r["app"][1] is None else "%x" % r["app"][1])    # rdesc_check.pad_line's form (blind_review_s4 MINOR-4)
    return "coll=0/%d verdict=%s app=%s rid=%d cand=%d extra=%d len=%d/%d mps=%d f=0x%02x" % (
        r["ncoll"], r["verdict"], app, r["rid"], r["ncand"], max(0, r["ncoll"] - 1), len(d), r["plen"], mps, r["f"]), r["verdict"]


# blind_review_s4 MINOR-5: str.splitlines() (rdesc_check.parse_log's) also splits on these characters, split("\n") (lines_of's) does not; each is replaced in the text handed to
# parse_log, so that ONE numbering of the lines (L's) is used everywhere
_SPLITLINES_EXTRA = dict.fromkeys(map(ord, "\x0b\x0c\x1c\x1d\x1e\x85\u2028\u2029"), "?")


def text_of(L):
    return "\n".join(l.translate(_SPLITLINES_EXTRA) for l in L)


REC_DEV_ANY = re.compile(r"\[USBH\] dev t=(\d+) slot=(\d+) .*vid=0x([0-9a-f]+) pid=0x([0-9a-f]+)")     # rdesc_check.parse_log's own patterns
REC_IF_ANY = re.compile(r"\[USBH\] if t=(\d+) slot=(\d+) if=(\d+) cls=(\d+)/(\d+)/(\d+) ep=0x([0-9a-f]+) mps=(\d+)")


REC_GONE_ANY = re.compile(r"^\[USBH\] gone t=\d+ slot=(\d+) ")


def slot_index(L):
    """-> (devs {slot: [(line, (vid, pid))]}, ifs {(slot, if): [(line, ((c, s, p), mps))]}, gones {slot: [line]})"""
    devs, ifs, gones = {}, {}, {}
    for i, l in enumerate(L):
        m = REC_DEV_ANY.search(l)
        if m:
            devs.setdefault(int(m.group(2)), []).append((i, (int(m.group(3), 16), int(m.group(4), 16))))
            continue
        m = REC_IF_ANY.search(l)
        if m:
            ifs.setdefault((int(m.group(2)), int(m.group(3))), []).append((i, ((int(m.group(4)), int(m.group(5)), int(m.group(6))), int(m.group(8)))))
            continue
        m = REC_GONE_ANY.match(l)
        if m:
            gones.setdefault(int(m.group(1)), []).append(i)
    return devs, ifs, gones


def near(lst, ln, gone):
    """the record of `lst` that belongs to the enumeration printed at line ln: the first one AFTER ln and BEFORE the slot's next gone record (blind_review_s4b F5: an enumeration
    abandoned after ln ends at its gone record, and the slot's next occupant is another device), else the last one before ln, else None"""
    stop = min([g for g in gone if g > ln], default=10 ** 9)
    after = [x for x in lst if ln < x[0] < stop]
    before = [x for x in lst if x[0] < ln]
    return after[0][1] if after else (before[-1][1] if before else None)


def expected_walk(L, text):
    """the expected px_walk (OP-11.5), per LEN record: -> list of the counted LEN records' (log line, slot, if).
    ATTRIBUTION (blind_review_s4 MAJOR-1, the dated note on OP-11.5): the board prints an enumeration's hid LEN record, its rdesc dump and its PADCLS record at E15 and the dev and if
    records of the SAME enumeration only after them (usb_enum.c:1521, :1038, :1072 before :572, :581; logs/r0574_s3b_f.log:193-216). Each LEN record is therefore attributed to the FIRST
    dev record of its slot and the FIRST if record of its (slot, if) AFTER its own log line and BEFORE the slot's next gone record (blind_review_s4b F5), as padcls_rows attributes a
    PADCLS record to its enumeration; the last ones before it are used only when none follows (an enumeration abandoned after its LEN record, or a log cut there). rdesc_check.parse_log attributes backward (the device in force at the LEN line, the
    previous occupant of the slot): its LEN list and line numbers are reused here, its attribution is not (its own callers are unchanged)."""
    hid = RC.parse_log(text)[1]
    devs, ifs, gones = slot_index(L)
    out = []
    for k, recs in hid.items():
        for (ln, _, _, _) in recs:
            ifr = near(ifs.get(k, []), ln, gones.get(k[0], []))
            if ifr is not None and ifr[0] == (3, 0, 0) and near(devs.get(k[0], []), ln, gones.get(k[0], [])) != RC.NAMED:
                out.append((ln, k[0], k[1]))
    return sorted(out)


# ---------------------------------------------------------------- blind_review_s4 BLOCKER-1: the drain idle (decided 2026-12-01, before the sitting; the docstring's LOG-NOT-DRAINED)
RING_NAMES = ("up", "up2", "psi", "addr", "port", "dev", "if", "hub", "hid", "gone", "err", "note", "dead", "ifx", "epst", "rdesc", "padcls", "unknown")
RING = re.compile(r"^\[USBH\] (?:%s) t=\d+" % "|".join(RING_NAMES))    # a ring record: usb0_format_rec's names, then " t=" always (usb_boot.c:292-353)
DRAIN_DEP = ("DUMP", "PADCLS-COUNT", "PX-WALK", "PX-VERDICTS")       # the rows undrained records can make FAIL, each held only for an instance of their shape (blind_review_s4b F1)


def cut_is_record(cut):
    """the unterminated last line is (the start of) a ring record other than epst: '[U' .. '[USBH] ', or '[USBH] ' and a word that is, or may still become, a record name"""
    if len(cut) >= 2 and "[USBH] ".startswith(cut):
        return True
    m = re.match(r"^\[USBH\] (\w*)(.?)", cut)
    if not m:
        return False
    names = [n for n in RING_NAMES if n.startswith(m.group(1))] if m.group(2) == "" else [n for n in RING_NAMES if n == m.group(1)]
    return any(n != "epst" for n in names)


def drain_idle(L, cut):
    """-> (idle, text). idle iff, after the last ring record that is not an epst record, two status lines follow with NO ring record of any kind between them. `cut` is the dropped
    unterminated last line: if it begins as a ring record other than epst (from '[U' on; a prefix that may still become epst or another record counts as a record; a lone '[' cannot tell
    a record from a status line and does not), a record was being printed after the last status line."""
    recs = [i for i, l in enumerate(L) if RING.match(l) and not l.startswith("[USBH] epst ")]
    if cut is not None and cut_is_record(cut):
        return False, "the capture ends inside a record line (%r): core 0 was still printing core 3's records when the log stopped" % cut[:40]
    last = recs[-1] if recs else -1
    st = [i for i, l in enumerate(L) if i > last and R.STATUS.match(l)]
    for a, b in zip(st, st[1:]):
        if not any(RING.match(l) for l in L[a + 1:b]):
            return True, "the drain after the status line at log line %d printed nothing (the next status line, line %d, follows it): the ring was empty after the last record (line %d); %d status line(s) after it" % (
                a + 1, b + 1, last + 1, len(st))
    return False, "%d status line(s) after the last record (log line %d), and no two of them with no record between them: core 0 had not printed every record of core 3 when the log ended" % (
        len(st), last + 1)


def padcls_rows(L, text, fails, info):
    """-> (records, receiver enumerations with both lines, driven count)"""
    groups = RC.parse_log(text)[0]
    rec = R.usb_records(L)
    devs, ifs, gones = slot_index(L)
    recs = []
    for i, l in enumerate(L):
        m = PADCLS.match(l.strip())
        if m:
            recs.append({"i": i, "slot": int(m.group(2)), "if": int(m.group(3)), "fields": m.group(4), "verdict": m.group(5), "ticks": int(m.group(7)), "us": int(m.group(8)), "f": m.group(9)})
        elif l.startswith("[USBH] padcls "):
            fails.append(("PADCLS-FORMAT", "a padcls line not in the printer's form (OP-11.1): %s" % l.strip()[:120], None))
    fq = CNTFRQ.search(text)
    freq = int(fq.group(1)) if fq else None
    recv_enums, driven = {}, 0
    for r in recs:
        line = "%s f=%s" % (r["fields"], r["f"])
        if r["us"] > DT_MAX_US:
            fails.append(("PADCLS-DT", "slot %d if %d: dt %d ticks / %d us > %d us (OP-10.2's detector: the selection's time on core 3)" % (r["slot"], r["if"], r["ticks"], r["us"], DT_MAX_US), None))
        if freq and abs(r["ticks"] * 1000000 // freq - r["us"]) > 1:
            fails.append(("PADCLS-DT", "slot %d if %d: dt %d ticks is %d us at the log's cntfrq %d, the record prints %d us" % (r["slot"], r["if"], r["ticks"], r["ticks"] * 1000000 // freq, freq, r["us"]), None))
        if r["verdict"] == "driven":
            driven += 1
        g = [x for x in groups if x["key"] == (r["slot"], r["if"]) and x["line"] < r["i"]]
        stop = min([x for x in gones.get(r["slot"], []) if x > r["i"]], default=10 ** 9)          # blind_review_s4b F5: not past the slot's next gone record
        enum = next((e for e in rec["enums"] if e["slot"] == r["slot"] and r["i"] < e["i"] < stop), None)
        is_recv = enum is not None and (enum["vid"], enum["pid"]) == RECEIVER
        if not g:
            fails.append(("PADCLS-NO-DUMP", "slot %d if %d: a PADCLS record with no rdesc dump before it (E15's order: the dump, then the call, OP-6.2)" % (r["slot"], r["if"]), None))
            continue
        g = g[-1]
        if g["len"] > RC.DUMP_MAX:
            info.append("INFORMATION: slot %d if %d: the descriptor has %d bytes, more than the dump's %d: its verdict %s is NOT CHECKABLE FROM THE LOG (OP-11.5)" % (r["slot"], r["if"], g["len"], RC.DUMP_MAX, r["verdict"]))
            continue
        d, notes = RC.reassemble(g)
        ifr = near(ifs.get((r["slot"], r["if"]), []), r["i"], gones.get(r["slot"], []))            # the if record of this enumeration (F5), as expected_walk reads it
        mps = ifr[1] if ifr else RC.COPY_MAX
        if is_recv:
            recv_enums.setdefault(enum["i"], set()).add(r["if"])
            if r["if"] in RECV_HEX and d.hex() != RECV_HEX[r["if"]]:
                fails.append(("RECV-IDENTITY", "the receiver 3151:4011's if%d dumped bytes that differ from those typed in T-RECV (%d bytes, sum 0x%x): a different device or firmware, not a new prediction" % (r["if"], len(d), sum(d)), None))
                continue
            elif r["if"] in RECV_LINE and line != RECV_LINE[r["if"]]:
                fails.append(("RECV-LINE", "the receiver's if%d PADCLS reads '%s', fixed before the sitting '%s' (HP2: the PC and the board disagree on the same bytes)" % (r["if"], line, RECV_LINE[r["if"]]), None))
        want, wv = pred_line(d, mps)
        if line != want:
            if r["verdict"] == "poolfull" and wv == "driven" and line.replace("verdict=poolfull", "verdict=driven") == want:
                info.append("INFORMATION: slot %d if %d POOLFULL (the pool of 8 was taken; it depends on the other pads, never predicted: OP-11.5)" % (r["slot"], r["if"]))
            else:
                fails.append(("PADCLS-PRED", "slot %d if %d: the board '%s', the host prediction for the same bytes '%s' (FPJ, or a code defect)" % (r["slot"], r["if"], line, want), None))
        if r["verdict"] == "driven":
            info.append("INFORMATION: slot %d if %d DRIVEN (%s): a generic pad on the board, not an expected outcome of the sheet (OP-18.3)" % (r["slot"], r["if"], line))
    return recs, recv_enums, driven


def read_boot4(path, a):
    L = R.lines_of(path)                        # the wrapper: a cut last line is already dropped (_CUR["cut"])
    cut = _CUR["cut"]
    text = text_of(L)                           # one numbering of the lines (MINOR-5)
    b1 = [l for l in L if l.startswith("=== Aminds IMAGE")]
    if len(b1) == 1:
        m = R.BANNER.match(b1[0].strip())
        if m and " usb-pad=on" not in m.group(2):
            return R.verdict("INVALID", "WRONG-IMAGE", "the banner lacks ' usb-pad=on' (the wrong image: R0574's or another)"), [], {}, []
    ans = a.get("ans", {})
    amap = {"a1": ans.get("q1"), "a2": ans.get("q2"), "a3": ans.get("q3"), "a4": ans.get("q4"), "a10": ans.get("q5"), "a6": ans.get("q6"), "a7": ans.get("q8")}
    a74 = {"name": {1: a.get("name", NAME)}, "df0": a.get("df0"), "wb_disk": a.get("wb_disk"), "game_disk": a.get("game_disk"), "ans": amap, "image_sha": {1: PIN_IMG}}       # a banner that carries a sha must carry the delivered image's
    _CUR["L"] = L
    _CUR["dump_drain"] = set()                  # filled by the per-dump wrapper: the DUMP texts whose shape undrained records can make (blind_review_s4b F1)
    v, rows, hk74, info = R.read_boot(path, 1, a74)
    r74rows = [(i, r[len("FAIL-ROW "):].split(":", 1)[0], r.split(":", 1)[1].strip() if ":" in r else "") for i, r in enumerate(rows) if r.startswith("FAIL-ROW ")]
    if cut is not None:
        info.insert(0, "INFORMATION: THE CAPTURE WAS CUT MID-LINE: the log's last line has no line end (the power went off, or the capture stopped, while it was printed); it is dropped "
                       "before every rule (%d characters: %r)" % (len(cut), cut[:80]))
    EARLY = ("REBOOTED", "CAPTURE-LATE", "WRONG-IMAGE", "WRONG-DISKETTE", "NO-USB-BOOT")
    hk = {}
    if v["st"] == "INVALID" and v["cause"] in EARLY:
        return v, rows, hk, info
    S = parse_px(R.parse_status(L))
    fails = []                      # (cause, why, premise)
    drainable = set()               # blind_review_s4b F1: the (cause, why) of the FAIL instances whose SHAPE undrained records can make; only these may be held by LOG-NOT-DRAINED
    # ---- R0576's rows
    nt, tw = torn_rule(S)
    rows.append("TORN %d of %d status lines without the full kb/pt/pd/px snapshot (R-S3B-READER-TORN's rule: <= %d percent, no run of %d, the last line untorn)" % (nt, len(S), int(TORN_FRAC * 100), TORN_RUN))
    if S and tw:
        fails.append(("TORN-DENSE", tw, None))
    full = [s for s in S if s["full"]]
    if S and any(s["snap"] for s in S) and not full:
        fails.append(("NO-PX", "no status line carries the ' px:' token (the printer omits it, OP-11.3)", None))
    ipw = []
    ipx(S, ipw)
    seen = set()
    for n, t, w in ipw:
        if (n, w[:30]) not in seen:
            seen.add((n, w[:30]))
            fails.append((n, "%s: %s" % (t, w), None))
    recs, recv_enums, driven = padcls_rows(L, text, fails, info)
    cnt = expected_walk(L, text)
    if len(recs) != len(cnt):
        f = ("PADCLS-COUNT", "%d PADCLS records, %d expected (the hid LEN records of class 3/0/0 interfaces of non-named devices, OP-11.5; FPM)" % (len(recs), len(cnt)), None)
        fails.append(f)
        lastp = max([r["i"] for r in recs], default=-1)
        if len(recs) < len(cnt) and len(cnt) - len(recs) == sum(1 for (ln, _, _) in cnt if ln > lastp):
            drainable.add(f[:2])        # FEWER PADCLS records, every unmatched LEN record after the last PADCLS record: the FIFO tail not yet printed
    rows.append("PADCLS %d record(s) (%s); expected px_walk %d" % (len(recs), ", ".join("slot %d if %d %s" % (r["slot"], r["if"], r["verdict"]) for r in recs) or "none", len(cnt)))
    last = full[-1] if full else None
    if last is not None:
        x, d = last["px"], last["pd"]
        rows.append("PX  " + " ".join("%s=%d" % (k, x[k]) for k in PXNAMES))
        late = sum(1 for (ln, _, _) in cnt if ln > last["i"])
        if not (len(cnt) - late <= x["walk"] <= len(cnt)):
            f = ("PX-WALK", "px_walk %d on the last snapshot (%s), expected %d (%d LEN record(s) printed after it): FPM" % (x["walk"], last["lbl"], len(cnt), late), None)
            fails.append(f)
            if x["walk"] > len(cnt):
                drainable.add(f[:2])    # the snapshot AHEAD of the printed LEN records (a snapshot behind is the late window's, already allowed)
        if x["mount"] - x["unmount"] != 1:
            fails.append(("PX-MOUNT", "px_mount - px_unmount = %d on the last snapshot (the Competition Pro attached at the end: 1)" % (x["mount"] - x["unmount"]), "cold"))
        bucket = lambda v_: {"driven": "drv", "notjoy": "notjoy", "struct": "struct", "poolfull": "full"}.get(v_, "other")
        pxv = []
        for k_ in ("drv", "notjoy", "struct", "full", "other"):
            n_all = sum(1 for r in recs if bucket(r["verdict"]) == k_)
            n_late = sum(1 for r in recs if bucket(r["verdict"]) == k_ and r["i"] > last["i"])
            if not (n_all - n_late <= x[k_] <= n_all):
                pxv.append((k_, n_all, n_late))
        if pxv:
            k_, n_all, n_late = pxv[0]
            f = ("PX-VERDICTS", "px_%s %d on the last snapshot, but the log's PADCLS records carry %d such verdicts (%d after that line): a record counted on the wrong verdict (FPL)" % (k_, x[k_], n_all, n_late), None)
            fails.append(f)
            if all(x[k] > n for k, n, _ in pxv):
                drainable.add(f[:2])    # EVERY bucket in error is AHEAD of its printed PADCLS records
        if x["rid"] > 0 and driven == 0:
            fails.append(("PX-RID", "px_rid %d > 0 with no interface driven (a report of a foreign ID reached a pad pipe: FPB)" % x["rid"], None))
        if d["lost"] > 0:
            fails.append(("PD-LOST", "pd_lost %d > 0 (under the option a pad report is never discarded for room: OP-7.5)" % d["lost"], None))
        info.append("INFORMATION: px_prj %d px_or %d px_defer %d px_flush %d px_dt_max %d px_mfull %d px_coll %d" % (x["prj"], x["or"], x["defer"], x["flush"], x["dtmax"], x["mfull"], x["coll"]))
        if recs and max(r["ticks"] for r in recs) > x["dtmax"]:
            info.append("INFORMATION: a PADCLS dt above px_dt_max on the last snapshot (a later record or a lag: information)")
    # ---- the steps the log must show (premises of HP6, HP7)
    rec = R.usb_records(L)
    cp = [e for e in rec["enums"] if (e["vid"], e["pid"]) in (R.CPRO, ("0738", "2217"))]
    recv = [e for e in rec["enums"] if (e["vid"], e["pid"]) == RECEIVER]
    inv = None
    if len(recv) < 2:
        inv = ("RECV-NOT-REPLUGGED", "the receiver 3151:4011 enumerated %d time(s): step f (unplug and replug the receiver) is not in the log; HP7 cannot be read" % len(recv))
    else:
        both = [k for k, s in recv_enums.items() if {1, 2} <= s]
        if len(both) < 2:
            fails.append(("RECV-RECORDS", "the receiver enumerated %d times but only %d enumeration(s) carry both PADCLS records of if1 and if2 (HP7)" % (len(recv), len(both)), None))
    # blind_review_s4 MINOR-1: the receiver left the bus during its descriptor request (rd=dropped; its vid:pid joins the learned list, so every later enumeration of it is
    # rd=skip and its keyboard is not mounted: usb_enum.c:1488-1493, :1098-1101, :1120): a plug event, not a reading of step f
    # blind_review_s4b F2: the trigger is an rd=dropped record OF THE RECEIVER (the device left the bus during E15's request); an rd=skip alone is not one (E18's SET_PROTOCOL STALL
    # prints rd=skip and note kbdproto with the receiver on the bus, usb_enum.c:1578-1583). An rd=dropped record's enumeration is abandoned before its dev record: it is the receiver's
    # when the last port connect before it is on a port the receiver is attached to (a dev record's parent=), or when the slot's previous dev record is the receiver's
    rports = {e["parent"] for e in recv}
    devs_, _, _ = slot_index(L)
    rdrop = []
    for i, l in enumerate(L):
        m = R.REC_HID.match(l)
        if m and m.group(6) == "dropped":
            slot = int(m.group(2))
            pc = [p for p in rec["ports"] if p[0] < i and p[4] == "connect"]
            prev = [d_ for d_ in devs_.get(slot, []) if d_[0] < i]
            if (pc and "%d.%d" % (pc[-1][2], pc[-1][3]) in rports) or (prev and prev[-1][1] == (int(RECEIVER[0], 16), int(RECEIVER[1], 16))):
                rdrop.append("slot %d if %s rd=dropped (log line %d)" % (slot, m.group(3), i + 1))
    inv_drop = ("RECV-DROPPED", "the receiver 3151:4011 left the bus during a descriptor request (%s): its later enumerations are not asked (rd=skip) and its keyboard is not "
                "mounted; step f (HP7) and q9 cannot be read; repeated once (a second time: the release stops and asks him)" % ", ".join(rdrop[:3])) if rdrop else None
    # blind_review_s4 BLOCKER-1: had core 0's drain printed every record of core 3 when the log ended?
    idle, dtxt = drain_idle(L, cut)
    rows.append(("DRAIN idle: " if idle else "DRAIN NOT IDLE: ") + dtxt)
    inv_drain = None if idle else ("LOG-NOT-DRAINED", dtxt + " (the run sheet: two minutes untouched after step f's Ctrl-Amiga-Amiga); not a reading, repeated once")
    if len(cp) < 2 and inv is None:
        inv = ("CPRO-NOT-REPLUGGED", "the Competition Pro enumerated %d time(s): step e (unplug and replug on another socket) is not in the log; HP6 cannot be read" % len(cp))
    if a.get("img"):
        h = hashlib.sha256(open(a["img"], "rb").read()).hexdigest()
        if h != PIN_IMG:
            inv = inv or ("WRONG-SHA", "the kernel file %s has sha256 %s, the run sheet's %s" % (a["img"], h, PIN_IMG))
    if a.get("cfg"):
        h = hashlib.sha256(open(a["cfg"], "rb").read()).hexdigest()
        if h != PIN_CFG:
            inv = inv or ("WRONG-SHA", "the config.txt %s has sha256 %s, the run sheet's %s" % (a["cfg"], h, PIN_CFG))
    # ---- combine with R0574's verdict
    deny = {"cold"} if (v["st"] == "INVALID" and v["cause"] == "NOT-COLD") else set()
    # the FAILs that are CONSEQUENCES of an INVALID of the log (blind_review_s4): printed NOT-JUDGED, never a FAIL; every other FAIL keeps N-5's order (before any INVALID)
    # blind_review_s4b F1: held PER INSTANCE, by its shape (drainable, and the per-dump wrapper's DUMP texts), never by the row's name alone
    def held(c, w):
        if inv_drain and ((c, w) in drainable or (c == "DUMP" and w in _CUR["dump_drain"])):
            return "LOG-NOT-DRAINED"
        if inv_drop and c in ("RECV-RECORDS", "NOT-PRESENT"):
            return "RECV-DROPPED"
        return None
    mine = [f for f in fails if f[2] not in deny and not held(f[0], f[1])]
    for c, w, _ in [f for f in fails if f[2] not in deny and held(f[0], f[1])]:
        rows.append("NOT-JUDGED %s (%s): %s" % (c, held(c, w), w))
    for c, w, _ in mine:
        rows.append("FAIL-ROW %s: %s" % (c, w))
    r74fail = v["st"] == "FAIL" and not v["cause"].startswith("ANSWER-")
    if r74fail and (inv_drain or inv_drop):
        for i, c, w in r74rows:
            if held(c, w):
                rows[i] = "NOT-JUDGED %s (%s): %s" % (c, held(c, w), w)
        if held(v["cause"], v["why"]):          # R0574's verdict names a held FAIL: its first FAIL that is not held stands (a verdict R0574 returns without a FAIL-ROW, e.g. its short-log FATAL, is never held)
            r74live = [(c, w) for _, c, w in r74rows if not held(c, w)]
            if r74live:
                v = R.verdict("FAIL", r74live[0][0], r74live[0][1])
            else:
                r74fail = False                 # R0574's only FAILs were held: the INVALID that holds them (inv_drain or inv_drop, never None here) is returned below
    # ---- hypotheses (SPEC 17)
    hk["HP1"] = hk74.get("HP2", ("NOT-REACHED", "-"))
    rl = [r for r in recs if r["slot"] in {e["slot"] for e in recv}]
    hk["HP2"] = ("REFUTED", "; ".join(w for c, w, _ in mine if c in ("RECV-LINE", "RECV-IDENTITY"))) if any(c in ("RECV-LINE", "RECV-IDENTITY") for c, _, _ in mine) else \
        ("CONFIRMED", "%d receiver PADCLS record(s), each equal to the line fixed before the sitting" % len(rl)) if rl else ("NOT-REACHED", "no receiver PADCLS record")
    pdl = last["pd"] if last else None
    hk["HP3"] = ("CONFIRMED", "pd_rep %d pd_chg %d px_rid %d pd_lost %d, his q6 si" % (pdl["rep"], pdl["chg"], last["px"]["rid"], pdl["lost"])) if pdl and pdl["rep"] > 0 and pdl["chg"] > 0 and last["px"]["rid"] == 0 and pdl["lost"] == 0 and ans.get("q6") == YES else \
        ("REFUTED", "q6 no, or a missing frame (pd_chg 0), or px_rid / pd_lost > 0") if pdl and (ans.get("q6") == NO or pdl["chg"] == 0 or last["px"]["rid"] or pdl["lost"]) else ("NOT-REACHED", "no snapshot")
    dts = [r["us"] for r in recs]
    hk["HP4"] = ("CONFIRMED", "the largest dt of a PADCLS record %d us <= %d" % (max(dts), DT_MAX_US)) if dts and max(dts) <= DT_MAX_US else \
        ("REFUTED", "a dt above %d us" % DT_MAX_US) if dts else ("NOT-REACHED", "no PADCLS record")
    hk["HP5"] = hk74.get("HP7", ("NOT-REACHED", "-"))
    hk["HP6"] = ("CONFIRMED", "the Competition Pro enumerated %d times (step e), pd_mount %d pd_unmount %d, his q8 si, dm_orphan 0" % (len(cp), pdl["mount"], pdl["unmount"])) if pdl and len(cp) >= 2 and pdl["unmount"] >= 1 and pdl["mount"] >= 2 and ans.get("q8") == YES and not (S[-1]["dm_orphan"] or 0) else \
        ("REFUTED", "his q8 no, or dm_orphan > 0 after the unplug") if ans.get("q8") == NO or (S and (S[-1]["dm_orphan"] or 0)) else ("NOT-REACHED", "step e not read")
    both = [k for k, s in recv_enums.items() if {1, 2} <= s]
    hk["HP7"] = ("NOT-REACHED", "%s: %s" % (inv_drain or inv_drop)) if (inv_drain or inv_drop) else ("CONFIRMED", "%d receiver enumerations each with both PADCLS records, px_walk = the LEN records (%d), his q9 si" % (len(both), len(cnt))) if len(both) >= 2 and ans.get("q9") == YES and not any(c in ("PADCLS-COUNT", "PX-WALK") for c, _, _ in mine) else \
        ("REFUTED", "his q9 no, or the counts disagree") if ans.get("q9") == NO or any(c in ("PADCLS-COUNT", "PX-WALK") for c, _, _ in mine) else ("NOT-REACHED", "step f not read")
    hk["HP8"] = ("INFORMATION", "px_defer %d, driven interfaces %d (expected absent on the board; read, never a FAIL)" % (last["px"]["defer"], driven)) if last else ("NOT-REACHED", "no snapshot")
    hk["HP9"] = ("NOT-REACHED", "real third-party pads: none on the board (his D1 b), R-USB-PAD-REAL")
    # ---- the verdict (the order of the docstring)
    if r74fail:
        return v, rows, hk, info
    if mine:
        return R.verdict("FAIL", mine[0][0], mine[0][1]), rows, hk, info
    for x in (inv_drain, inv_drop):             # before R0574's INVALIDs and RECV-NOT-REPLUGGED (it yields to LOG-NOT-DRAINED), after every FAIL that is not their consequence
        if x:
            return R.verdict("INVALID", x[0], x[1]), rows, hk, info
    if v["st"] == "INVALID":
        return v, rows, hk, info
    if inv:
        return R.verdict("INVALID", inv[0], inv[1]), rows, hk, info
    if v["st"] == "FAIL":                                       # an ANSWER-* of R0574's mapping (q2, q3, q4, q6, q8)
        return v, rows, hk, info
    for k, c, t in (("q7", "ANSWER-PRESA", "scrivendo sulla tastiera con una direzione tenuta, la direzione non cambia (a take-over, OP-12.4)"),
                    ("q9", "ANSWER-RICEVITORE", "dopo aver ricollegato il ricevitore la tastiera funziona")):
        if ans.get(k) == NO:
            return R.verdict("FAIL", c, "his %s '%s' = no" % (k, t)), rows, hk, info
    return R.verdict("PASS"), rows, hk, info


QUESTIONS = ["il joystick era collegato prima di accendere", "il puntatore segue la mano in tutte e quattro le direzioni", "il tasto sinistro seleziona un'icona",
             "il tasto destro apre la barra dei menu", "il titolo del joystick e' partito", "il Competition Pro muove e spara",
             "scrivendo sulla tastiera con una direzione tenuta, la direzione non cambia", "dopo aver scollegato il Competition Pro non resta nessuna direzione premuta",
             "dopo aver ricollegato il ricevitore la tastiera funziona"]


def norm(v):
    if v is None:
        return None
    v = v.strip().lower().replace("ì", "i").replace("í", "i")
    return YES if v in ("si", "s", "yes", "y", "1") else NO if v in ("no", "n", "0") else v


def check_answers(ans):
    """every answer si or no; NO question accepts na (the docstring)"""
    return ["--q%d must be si or no" % n for n in range(1, 10) if ans.get("q%d" % n) not in (YES, NO)]


TABLE = """THE VERDICT TABLE (decided before the sitting; docs/gate3/run_sheet.txt, SPEC OP-18.3):
  PASS (the log's rows, R0574's that still apply and R0576's, and his nine answers si) ........... PASSES: the release goes to its freeze (Gate 5)
  FAIL in a rule (named: FAIL-ROW lines) .................................................... DOES NOT PASS: the rule named, a corrective release
  the receiver's PADCLS line differs from the line fixed before the sitting (HP2) ............. DOES NOT PASS (FAIL RECV-LINE): the PC and the board disagree on the same bytes, a code defect
  HP1 REFUTED (a dev record with vid 0x0738) ................................................. DOES NOT PASS (FAIL HP2 in R0574's row names)
  INVALID (two banners, wrong or late capture, wrong image or sha, no USB boot line, the joystick not plugged before power (q1 or the log), the title did not start (q5), a swap
           missing or no reset after it, step e or f not in the log, a status line missing or ratio 0 on a non-first line, the log ended before core 0 printed every record (LOG-NOT-DRAINED),
           the receiver dropped during its descriptor request (RECV-DROPPED)) ... NOT a reading: repeated ONCE; a FAIL in the log is reported first, except the FAILs printed
           NOT-JUDGED (the consequences of LOG-NOT-DRAINED: DUMP, PADCLS-COUNT, PX-WALK, PX-VERDICTS, each only in the shape undrained records make; of RECV-DROPPED: RECV-RECORDS, NOT-PRESENT)
  rule L before the menu: lead_min_us >= -5,000 us, ratio = 100, throttled 0 in every window (R0574's rule as written) ......... else FAIL RULE-L
  a no of his (q2-q4, q6-q9) with a healthy log ................................................ FAIL (q5 no is INVALID, q1 no is INVALID)
  INFORMATION, never a FAIL: px_prj, px_or, px_defer, px_flush, px_dt_max, px_mfull, a driven interface, a descriptor over 256 bytes, a last line cut by the power-off (dropped)"""


def run(path, a, out=print):
    v, rows, hk, info = read_boot4(path, a)
    for r in rows:
        out("  " + r)
    for i in info:
        out("  " + i)
    out("HYPOTHESES")
    for k in ["HP%d" % n for n in range(1, 10)]:
        s, w = hk.get(k, ("NOT-REACHED", "the boot was not read"))
        out("  %s %-11s %s" % (k, s, w))
    out("S4 VERDICT %s%s" % (v["st"], "" if v["st"] == "PASS" else " (%s: %s)" % (v["cause"], v["why"])))
    return v, {"PASS": 0, "FAIL": 1, "INVALID": 3}[v["st"]]


def main(argv):
    if argv[:1] == ["--selftest"]:
        sys.path.insert(0, HERE)
        import inject_s4
        return inject_s4.main(["--quick"])
    import argparse

    class P(argparse.ArgumentParser):
        def error(self, m):
            sys.stderr.write("usage error: %s\n" % m)
            sys.exit(4)
    ap = P()
    ap.add_argument("--f", required=True)
    ap.add_argument("--name", default=NAME)
    ap.add_argument("--df0", required=True)
    ap.add_argument("--wb-disk", required=True)
    ap.add_argument("--game-disk", required=True)
    ap.add_argument("--img"); ap.add_argument("--cfg")
    for n in range(1, 10):
        ap.add_argument("--q%d" % n)
    ns = ap.parse_args(argv)
    ans = {"q%d" % n: norm(getattr(ns, "q%d" % n)) for n in range(1, 10)}
    e = check_answers(ans)
    if e:
        ap.error("; ".join(e))
    a = {"name": ns.name, "df0": ns.df0, "wb_disk": ns.wb_disk, "game_disk": ns.game_disk, "ans": ans, "img": ns.img, "cfg": ns.cfg}
    try:
        _, code = run(ns.f, a)
    except Unreadable as e:
        print("UNREADABLE: %s" % e)
        return 2
    print(TABLE)
    return code


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
