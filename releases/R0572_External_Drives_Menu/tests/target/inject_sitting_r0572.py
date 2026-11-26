#!/usr/bin/env python3
"""inject_sitting_r0572.py - THE OWNER'S RULE 3 (2026-11-25, binding from R0568 on): before a sitting image is delivered, every failure mode the sitting plan foresees is INJECTED on
the PC and shown to give a log that the sitting's reader (read_sitting_r0572.py) classifies as that cause and no other. The injected logs are built here from the formats the board
prints (main.c's own prints: the banner, [R0463] sd:, [XD], [R0449 KS] status lines, [R0564] menu, [R0479]/[R0529]/[R0572] df<k> lines, [BM], board_compare_exit.sh's EXIT line); each
injection is a single edit of a GOOD log of that boot; the table says which cause the reader gave. A good log of every boot must read PASS first.
Usage: python3 -I -B inject_sitting_r0572.py [--table]      exit 0 iff every injection is classified as declared
"""
import os, sys, tempfile
HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import read_sitting_r0572 as rd

NAME = {1: "r0572-f", 2: "r0572-h", 3: "r0572-f", 4: "r0572-h"}
WB = "Wb13_1.adf"; NAMEDISK = "Prova_NAME.adf"; DRIVE_D = "prova_r0572.adf"; FNV = "0123456789abcdef"

def good(boot):
    hashimg = boot in (2, 4)
    cfg = "layout=default kickstart=yes music=on stages=off smp=on smp-cores=on flip-core=on flip-cut=on disk-menu=on ext-drives=on disk=%s" % WB
    if hashimg:
        cfg = "layout=default kickstart=yes music=on stages=off smp=on smp-cores=on disk-menu=on ext-drives=on disk=%s board-hash=on id=abc123def456" % WB
    L = ["", "=== Aminds IMAGE: %s [%s] ===" % (NAME[boot], cfg), "=== Aminds R0374 - Target Configuration ===",
         "[R0463] sd: fw=0x7 clk=1", "[R0463] sd: init ok base=100000000Hz mbox=1 id=400000Hz data=25000000Hz ver=2 ocr=0x1 rca=0x2 us=900"]
    L.append("[XD] drives.txt: " + ("absent - profile a500_pal" if boot in (1, 2) else "external=1 profile=a500_pal_df1"))
    L.append("[XD] boot stop=12345us")
    L.append("[R0463] sd: inserted df0 generation=1")
    if boot in (3, 4):
        # Gate 4 correction (2026-11-26): the board's real form, the load line between the name and " inserted" (r0572_c2_h_wb13.log:55761-55762)
        L += ["[XD] df1 power-on: %s[R0463] storage: loaded %s bytes=901120 clusters=1760 sectors=1760 stop=783914us sha256=%s" % (NAMEDISK, NAMEDISK, "ab" * 32),
              " inserted", "[R0463] sd: inserted df1 generation=1"]
    L.append("[R0449 KS] ROM sha256 ...")
    for t in range(5, 65, 5):
        x = " xd: twosel=0 pbon_sel3=0"
        L.append("[R0449 KS] t=%ds frame=%d pc=$0 ratio=100 x=1 throttled=0x00000000 temp_mC=51000 aw: fields=250 fill_min=2000 rs_step=1..2 lead_min_us=-1234 late=0 kbd=1%s" % (t, t * 50, x))
        if boot == 1 and t == 30: L.append("[R0564] menu opened at field 1500")
        if boot == 1 and t == 35: L.append("[R0564] menu closed at field 1750")
        if boot == 3 and t == 30:
            L += ["[R0479] df1 disk change requested: %s" % DRIVE_D, "[R0529] df1 eject at field 1500", "[R0529] df1 the drive stays empty for 100 fields: %s is inserted at field 1600" % DRIVE_D,
                  "[R0529] df1 insert at field 1600: %s (100 fields empty) insert_us=4800" % DRIVE_D, "[R0479] df1 inserted: %s - DSKCHANGE stays low until the guest steps the heads (Table 8-5)" % DRIVE_D]
    if hashimg:
        L.insert(L.index("[R0449 KS] ROM sha256 ..."), "[BM] medium_id=%s" % "aa" * 8)
        if boot == 4: L.insert(L.index("[R0449 KS] ROM sha256 ..."), "[BM] df1 medium_id=%s" % FNV)
    return L

def cmpout(code=0):
    return {0: ["PASS over 3000 fields (script 5 events, host 3002 fields)", "EXIT 0"], 1: ["FAIL at field 1234: the board's barrier hash differs", "EXIT 1"],
            2: ["REFUSED: ADF df1: the capture's [BM] df1 medium_id '%s', the ADF's ffff" % FNV, "EXIT 2"], 3: ["DAMAGE: a [BH] line is invalid", "EXIT 3"]}[code]

def classify(boot, L, cmp=None):
    d = tempfile.mkdtemp(prefix="r0572_inj.")
    p = os.path.join(d, "cap.log"); open(p, "w").write("\n".join(L) + "\n")
    cp = None
    if cmp is not None:
        cp = os.path.join(d, "cmp.out"); open(cp, "w").write("\n".join(cmp) + "\n")
    (st, cause, why), rows = rd.read(p, boot, NAME[boot], WB, NAMEDISK, FNV, cp, DRIVE_D)
    for f in os.listdir(d): os.unlink(os.path.join(d, f))
    os.rmdir(d)
    return st, cause, why

def sub(L, old, new):
    out = [l.replace(old, new) for l in L]; assert out != L, old; return out
def drop(L, pre):
    out = [l for l in L if not l.startswith(pre)]; assert out != L, pre; return out
def after(L, pre, extra):
    i = next(i for i, l in enumerate(L) if l.startswith(pre)); return L[:i + 1] + extra + L[i + 1:]

def cases():
    C = []
    # (label, boots, mutate(boot, L, cmp) -> (L, cmp), expected (status, cause))
    for b in (1, 2, 3, 4):
        C.append(("a good log of boot %d" % b, [b], lambda b, L, c: (L, c), ("PASS", "")))
    ex = lambda s, c: (s, c)
    C += [
     ("capture started late: the banner is missing", [1, 2, 3, 4], lambda b, L, c: (L[3:], c), ex("INVALID", "CAPTURE-LATE")),
     ("capture started late: an initial SD line is missing", [1, 2, 3, 4], lambda b, L, c: (drop(L, "[R0463] sd: init ok"), c), ex("INVALID", "CAPTURE-LATE")),
     ("capture started late: only junk before the banner", [1, 3], lambda b, L, c: (["garbage line"] + L, c), ex("INVALID", "CAPTURE-LATE")),
     ("the banner names another image", [1, 2, 3, 4], lambda b, L, c: (sub(L, "IMAGE: " + NAME[b], "IMAGE: r0569-f"), c), ex("INVALID", "WRONG-IMAGE")),
     ("the banner lacks ext-drives=on (the previous image)", [1, 2, 3, 4], lambda b, L, c: (sub(L, " ext-drives=on", ""), c), ex("INVALID", "WRONG-IMAGE")),
     ("the H image was booted for an F boot", [1, 3], lambda b, L, c: (sub(L, "disk=" + WB, "disk=%s board-hash=on id=abc" % WB), c), ex("INVALID", "WRONG-IMAGE")),
     ("the F image was booted for an H boot", [2, 4], lambda b, L, c: (sub(L, " board-hash=on id=abc123def456", ""), c), ex("INVALID", "WRONG-IMAGE")),
     ("the card HAS drives.txt at a boot that wants none", [1, 2], lambda b, L, c: (sub(L, "absent - profile a500_pal", "external=1 profile=a500_pal_df1"), c), ex("INVALID", "WRONG-CARD")),
     ("the card has NO drives.txt at a boot that wants it", [3, 4], lambda b, L, c: (sub(L, "external=1 profile=a500_pal_df1", "absent - profile a500_pal"), c), ex("INVALID", "WRONG-CARD")),
     ("drives.txt is REFUSED (a wrong line)", [3, 4], lambda b, L, c: (sub(L, "external=1 profile=a500_pal_df1", "line 2 has a bad grammar - profile a500_pal"), c), ex("INVALID", "WRONG-CARD")),
     ("DF0's diskette is not the sheet's", [1, 2, 3, 4], lambda b, L, c: (sub(L, "disk=" + WB, "disk=Other.adf"), c), ex("INVALID", "WRONG-DISKETTE")),
     ("DF1's power-on diskette is not NAME", [3, 4], lambda b, L, c: (sub(L, "power-on: " + NAMEDISK, "power-on: Another.adf"), c), ex("INVALID", "WRONG-DISKETTE")),
     ("DF1's power-on: the load line names another diskette", [3, 4], lambda b, L, c: (sub(L, "storage: loaded " + NAMEDISK, "storage: loaded Another.adf"), c), ex("INVALID", "WRONG-DISKETTE")),
     ("DF1's power-on: the load line, then not ' inserted' (insert refused)", [3, 4], lambda b, L, c: ([" insert refused" if l == " inserted" else l for l in L], c), ex("INVALID", "WRONG-DISKETTE")),
     ("DF1's power-on: the old one-line form, never printed by the board", [3, 4], lambda b, L, c: ([("[XD] df1 power-on: %s inserted" % NAMEDISK) if l.startswith("[XD] df1 power-on: ") else l for l in L if l != " inserted"], c), ex("INVALID", "WRONG-DISKETTE")),
     ("DF1's medium_id is not NAME's", [4], lambda b, L, c: (sub(L, "[BM] df1 medium_id=" + FNV, "[BM] df1 medium_id=deadbeefdeadbeef"), c), ex("INVALID", "WRONG-DISKETTE")),
     ("the SD card init is refused", [1, 2, 3, 4], lambda b, L, c: (after(L, "[R0463] sd: fw=", ["[R0463] sd: init refused timeout step=3 cmd=8 present=1"]), c), ex("INVALID", "SD-ERROR")),
     ("the log ends before the machine ran (power, cable, card unseated)", [1, 2, 3, 4], lambda b, L, c: (L[:L.index("[R0449 KS] ROM sha256 ...")], c), ex("INVALID", "BOOT-NOT-COMPLETED")),
     ("boot 3: DF1's load fails on the card", [3], lambda b, L, c: (after(L, "[R0529] df1 eject at field", ["[R0479] df1 load failed - the drive is left EMPTY rather than holding a zeroed image"]), c), ex("INVALID", "COPY-CARD-ERROR")),
     ("boot 3: the MENU refuses DF1's request (the code's behaviour, not the card's)", [3], lambda b, L, c: (after(L, "[R0479] df1 disk change requested", ["[R0572] df1 disk change NOT taken: %s is in DF0" % DRIVE_D]), c), ex("FAIL", "MENU-REFUSED")),
     ("boot 3: DF1's swap refused for another drive's interval", [3], lambda b, L, c: (after(L, "[R0479] df1 disk change requested", ["\n[R0529] df1 disk change NOT taken at field 1500: the drive is empty until field 1600; requested x"]), c), ex("FAIL", "MENU-REFUSED")),
     ("boot 3: sectors that did not reach the card (WARNING ... kept)", [3], lambda b, L, c: (after(L, "[R0529] df1 eject at field", ["[R0479] df1 WARNING: the outgoing diskette has sectors that did NOT reach the card - the swap is REFUSED so they are not lost; the diskette goes back in"]), c), ex("FAIL", "KEPT-WARNING")),
     ("board_compare: the barrier hash differs (EXIT 1)", [2, 4], lambda b, L, c: (L, cmpout(1)), ex("FAIL", "COMPARE-FAIL")),
     ("board_compare: REFUSED, the ADF is not the one the capture names (EXIT 2)", [2, 4], lambda b, L, c: (L, cmpout(2)), ex("INVALID", "COMPARE-REFUSED")),
     ("board_compare: the capture is damaged (EXIT 3)", [2, 4], lambda b, L, c: (L, cmpout(3)), ex("INVALID", "CAPTURE-DAMAGED")),
     ("board_compare: no EXIT line (not run through board_compare_exit.sh)", [2, 4], lambda b, L, c: (L, cmpout(0)[:1]), ex("INVALID", "COMPARE-REFUSED")),
     ("rule L: a window with lead_min_us -6000", [1], lambda b, L, c: (sub(L, "t=30s frame=1500 pc=$0 ratio=100 x=1 throttled=0x00000000 temp_mC=51000 aw: fields=250 fill_min=2000 rs_step=1..2 lead_min_us=-1234", "t=30s frame=1500 pc=$0 ratio=100 x=1 throttled=0x00000000 temp_mC=51000 aw: fields=250 fill_min=2000 rs_step=1..2 lead_min_us=-6000"), c), ex("FAIL", "RULE-L")),
     ("rule L: a window throttled", [1], lambda b, L, c: (sub(L, "t=40s frame=2000 pc=$0 ratio=100 x=1 throttled=0x00000000", "t=40s frame=2000 pc=$0 ratio=100 x=1 throttled=0x00050005"), c), ex("FAIL", "RULE-L")),
     ("boot 1: the menu was never opened", [1], lambda b, L, c: (drop(drop(L, "[R0564] menu opened"), "[R0564] menu closed"), c), ex("FAIL", "MENU-NOT-OPENED")),
    ]
    return C

NOT_SEPARABLE = [
    "the sha256 of the folder against the sheet's: it is not in the log (the person compares sha256sum before the boot; the banner's name and tokens are all the log carries of the image)",
    "a power loss, a cable pulled and a card unseated while booting: one class, BOOT-NOT-COMPLETED (the log of each ends at the same place)",
    "a capture started after the banner and an empty capture: one class, CAPTURE-LATE (an empty file has no first line to be late from)",
    "which of two causes ended a boot-3 copy that never started when the log shows neither a request line nor a card error (the person's 'no' on row 3 decides; the log reads PASS with 0 insert lines of D)",
    "his answers (the rows 1-6 and 'nessun rallentamento': si/no) are not in the log at all",
]

def main(argv):
    quick = "--quick" in argv
    bad = 0; table = []
    for label, boots, mut, (est, ecause) in cases():
        for b in boots:
            L, c = mut(b, good(b), cmpout(0) if b in (2, 4) else None)
            st, cause, why = classify(b, L, c)
            ok = (st == "PASS" and est == "PASS") or (st == est and cause == ecause)
            table.append((label, b, "%s %s" % (est, ecause) if ecause else est, "%s %s" % (st, cause) if cause else st, ok, why))
            if not ok: bad += 1
    if "--table" in argv:
        print("%-78s %-4s %-26s %-26s %s" % ("INJECTION (one edit of a good log)", "boot", "EXPECTED", "THE READER SAYS", "OK"))
        for label, b, e, g, ok, why in table:
            print("%-78s %-4d %-26s %-26s %s" % (label[:78], b, e, g, "ok" if ok else "*** WRONG: " + why))
        print("\nNOT SEPARABLE on the PC (written before the sitting):")
        for n in NOT_SEPARABLE: print("  - " + n)
    print("inject_sitting_r0572: %d injections, %d classified as declared, %d wrong" % (len(table), len(table) - bad, bad))
    return 1 if bad else 0

if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
