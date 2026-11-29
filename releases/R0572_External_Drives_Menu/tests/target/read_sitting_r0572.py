#!/usr/bin/env python3
"""read_sitting_r0572.py - R0572's reader of the sitting's logs (docs/gate1/sitting_plan.txt, "CHE COSA LEGGE IL LETTORE DAI LOG" and "AVVIO INVALIDO"; the criteria were
written there BEFORE this script). One capture per call:

  python3 -I -B read_sitting_r0572.py <capture> --boot 1|2|3|4 --name <image name> --df0 <diskette file> [--name-diskette NAME.adf --name-fnv <hex>]
                                      [--cmp <board_compare_exit.sh output>] [--drive-d D.adf]
  python3 -I -B read_sitting_r0572.py --selftest

Prints "BOOT n INVALID (<cause>: <why>)" (exit 3), "BOOT n FAIL (<cause>: ...)" (exit 1) or "BOOT n PASS" (exit 0), then the rows it read. INVALID is decided FIRST, from the capture's
head and run, before any verdict. The causes (one each; a cause the log cannot tell from another is written NOT SEPARABLE in docs/gate3/rule3_injections.txt):
  INVALID  CAPTURE-LATE      the log does not start at the image banner and the initial SD lines (a capture started late, or a line missing)
           WRONG-IMAGE       the banner does not name the expected image, or lacks / wrongly carries ext-drives=on, or (H) lacks board-hash=on
           WRONG-CARD        the [XD] drives.txt line is not that boot's (boots 1-2: absent; boots 3-4: external=1 profile=a500_pal_df1): a refused file is its own line (FILE-REFUSED)
           WRONG-DISKETTE    DF0's diskette (the banner's disk=), DF1's power-on name or its medium_id is not the sheet's
           SD-ERROR          an SD line says a card operation was refused before the machine ran
           BOOT-NOT-COMPLETED  the log ends before the first status line of the machine (power, cable, card unseated: the log cannot tell them apart)
           COPY-CARD-ERROR   (boot 3) the swap's load failed on the card (a "[R0479] df1 load failed" or an sd io refusal), not a menu refusal
           COMPARE-REFUSED   (boots 2, 4) board_compare.sh refused (EXIT 2): the capture or the ADF is not the one it can compare; repeat (another NAME if the ADF changed)
           CAPTURE-DAMAGED   (boots 2, 4) board_compare.sh read a damaged capture (EXIT 3)
  FAIL     RULE-L            (boot 1) a window with lead_min_us < -5000 or throttled != 0 (rule_l_reader.py's reading)
           MENU-NOT-OPENED   (boot 1) the menu was not opened and closed once ("[R0564] menu opened/closed at field" lines)
           COMPARE-FAIL      (boots 2, 4) board_compare.sh exit 1: the board's barrier hash differs from the host's
           MENU-REFUSED      (boot 3) the menu refused DF1's request ("[R0572] df1 disk change NOT taken" or "[R0529] df1 disk change NOT taken")
           KEPT-WARNING      (boot 3) the WARNING line of REFUSED_KEPT (sectors that did not reach the card)
"""
import os, re, subprocess, sys, tempfile

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.abspath(os.path.join(HERE, "../../../.."))
RULE_L = os.path.join(ROOT, "releases/R0558_Spooky_Core0/tests/target/rule_l_reader.py")
BANNER = re.compile(r"^=== Aminds IMAGE: (\S+) \[(.*)\] ===$")
STATUS = re.compile(r"^\[R0449 KS\] t=(\d+)s ")

def lines_of(path):
    raw = open(path, "rb").read().replace(b"\0", b"").replace(b"\r", b"").decode("latin-1")
    return raw.split("\n")

def invalid(cause, why): return ("INVALID", cause, why)
def fail(cause, why): return ("FAIL", cause, why)

def read(path, boot, name, df0, name_diskette=None, name_fnv=None, cmp_path=None, drive_d=None):
    L = lines_of(path)
    rows = []
    first = next((l for l in L if l.strip()), "")
    bi = next((i for i, l in enumerate(L) if BANNER.match(l.strip())), None)
    # --- INVALID, from the head and the run
    if bi is None or any(l.strip() for l in L[:bi]):
        return invalid("CAPTURE-LATE", "the log does not start at the image banner (first line: %r)" % first[:60]), rows
    kstart = next((i for i, l in enumerate(L) if STATUS.match(l)), None)
    head = L[bi:kstart] if kstart is not None else L[bi:]
    need = ["[R0463] sd: fw=", "[R0463] sd: init ok base="]
    for n in need:
        if not any(l.startswith(n) for l in head):
            if any(re.match(r"\[R0463\] sd: \S+ refused", l) for l in head):
                break
            return invalid("CAPTURE-LATE", "the initial SD line %r is missing" % n), rows
    m = BANNER.match(L[bi].strip()); iname, cfg = m.group(1), m.group(2)
    if iname != name:
        return invalid("WRONG-IMAGE", "the banner names %r, the sheet %r" % (iname, name)), rows
    if " ext-drives=on " not in cfg + " ":
        return invalid("WRONG-IMAGE", "the banner lacks ext-drives=on"), rows
    hashimg = "board-hash=on" in cfg
    if (boot in (2, 4)) != hashimg:
        return invalid("WRONG-IMAGE", "boot %d wants the %s image (board-hash=on %s in the banner)" % (boot, "H" if boot in (2, 4) else "F", "absent" if not hashimg else "present")), rows
    dm = re.search(r" disk=(\S+)", cfg)
    if not dm or dm.group(1) != df0:
        return invalid("WRONG-DISKETTE", "the banner's disk=%s, the sheet's %s" % (dm.group(1) if dm else None, df0)), rows
    for l in head:
        if re.match(r"\[R0463\] sd: \S+ refused", l):
            return invalid("SD-ERROR", l.strip()[:100]), rows
    xd = next((l for l in head if l.startswith("[XD] drives.txt: ")), None)
    want = "absent - profile a500_pal" if boot in (1, 2) else "external=1 profile=a500_pal_df1"
    if xd is not None:
        got = xd[len("[XD] drives.txt: "):].strip()
        if got != want:
            if boot in (3, 4) and got.endswith("- profile a500_pal"):
                return invalid("WRONG-CARD", "FILE-REFUSED: the card's drives.txt was refused (%s): correct the file and repeat" % got), rows
            return invalid("WRONG-CARD", "the [XD] line says %r, this boot's card wants %r" % (got, want)), rows
    elif kstart is not None:
        return invalid("WRONG-CARD", "no [XD] drives.txt line before the first status line"), rows
    if kstart is None:
        return invalid("BOOT-NOT-COMPLETED", "the log ends before the first status line of the machine (%d lines)" % len(L)), rows
    ins0 = [l for l in head if l.startswith("[R0463] sd: inserted df0")]
    if not ins0:
        return invalid("WRONG-DISKETTE", "no DF0 insert line before the machine ran"), rows
    if boot in (3, 4):
        # Gate 4 correction (2026-11-26, docs/gate4/question_check_avvio2.txt B1): the board prints "[XD] df1 power-on: <name>", then
        # am_disk_io_load's own "[R0463] storage: loaded <name> ..." line, then " inserted" (main.c:2233-2282, in that order, one core), so
        # the power-on line is always split by the load line. Read it in that form: the name, the load line naming it, " inserted" next.
        pre = "[XD] df1 power-on: %s[R0463] storage: loaded %s " % (name_diskette or "", name_diskette or "")
        if not any(l.startswith(pre) and i + 1 < len(head) and head[i + 1].strip() == "inserted" for i, l in enumerate(head)):
            return invalid("WRONG-DISKETTE", "DF1's power-on line does not say %s inserted" % name_diskette), rows
    if boot == 4 and name_fnv:
        bm = next((l for l in L if l.startswith("[BM] df1 medium_id=")), None)
        if bm is None or name_fnv.lower() not in bm.lower():
            return invalid("WRONG-DISKETTE", "[BM] df1 medium_id is %r, NAME's is %s" % (bm, name_fnv)), rows
    # --- the per-boot verdict
    if boot == 1:
        r = subprocess.run([sys.executable, "-I", "-B", RULE_L, path], capture_output=True, text=True)
        rows.append("RULE-L " + (r.stdout.strip().splitlines() or ["?"])[-1])
        if r.returncode != 0:
            return fail("RULE-L", (r.stdout.strip().splitlines() or ["?"])[-1]), rows
        op = sum(1 for l in L if l.startswith("[R0564] menu opened at field"))
        cl = sum(1 for l in L if l.startswith("[R0564] menu closed at field"))
        rows.append("MENU opened %d closed %d" % (op, cl))
        if op < 1 or cl < 1:
            return fail("MENU-NOT-OPENED", "the menu opened %d and closed %d times" % (op, cl)), rows
        return ("PASS", "", ""), rows
    if boot in (2, 4):
        if cmp_path is None:
            return invalid("COMPARE-REFUSED", "no board_compare output was given (--cmp)"), rows
        c = lines_of(cmp_path)
        ex = next((l for l in reversed(c) if l.startswith("EXIT ")), None)
        if ex is None:
            return invalid("COMPARE-REFUSED", "the comparison output has no EXIT line"), rows
        code = int(ex.split()[1])
        rows.append("COMPARE " + ex + " " + next((l for l in c if l.startswith(("PASS", "FAIL", "REFUSED"))), ""))
        if code == 0: return ("PASS", "", ""), rows
        if code == 1: return fail("COMPARE-FAIL", next((l for l in c if l.startswith("FAIL")), ex)), rows
        if code == 3: return invalid("CAPTURE-DAMAGED", next((l for l in c if "DAMAGE" in l or "damage" in l), ex)), rows
        return invalid("COMPARE-REFUSED", next((l for l in c if l.startswith("REFUSED")), ex) + " - repeat (another NAME if the ADF changed)"), rows
    # boot 3
    if any(re.search(r"\[R0479\] df1 load failed|\[R0463\] sd: io refused", l) for l in L[kstart:]):
        return invalid("COPY-CARD-ERROR", "a card error on DF1's load"), rows
    if any(re.search(r"\[R0572\] df1 disk change NOT taken|\[R0529\] df1 disk change NOT taken", l) for l in L[kstart:]):
        return fail("MENU-REFUSED", next(l for l in L[kstart:] if "df1 disk change NOT taken" in l)), rows
    # the plan says 'nessun "WARNING ... kept"': the board's own line is main.c's "[R0479] [df<k> ]WARNING: the outgoing diskette has sectors that did NOT reach the card - the swap is
    # REFUSED so they are not lost; the diskette goes back in" (the outcome REFUSED_KEPT); the reader matches that text, found by the injection of rule 3 (it first looked for the word "kept")
    kw = re.compile(r"\[R0479\] (?:df\d )?WARNING: the outgoing diskette has sectors that did NOT reach the card")
    if any(kw.search(l) for l in L[kstart:]):
        return fail("KEPT-WARNING", next(l for l in L[kstart:] if kw.search(l))), rows
    d = drive_d or "D.adf"
    ins = [l for l in L[kstart:] if re.search(r"\[R0529\] df1 insert at field .*: %s " % re.escape(d), l)]
    rows.append("DF1 insert of %s: %d line(s)" % (d, len(ins)))
    tw = next((l for l in L if " xd: twosel=" in l), None)
    rows.append("INFO status field: %s" % (re.search(r"xd: twosel=\d+ pbon_sel3=\d+", tw).group(0) if tw else "none"))
    return ("PASS", "", ""), rows

def main(argv):
    if argv[:1] == ["--selftest"]:
        sys.path.insert(0, HERE)
        import inject_sitting_r0572 as inj
        return inj.main(["--quick"])
    import argparse
    ap = argparse.ArgumentParser()
    ap.add_argument("capture"); ap.add_argument("--boot", type=int, required=True); ap.add_argument("--name", required=True); ap.add_argument("--df0", required=True)
    ap.add_argument("--name-diskette"); ap.add_argument("--name-fnv"); ap.add_argument("--cmp"); ap.add_argument("--drive-d")
    a = ap.parse_args(argv)
    (st, cause, why), rows = read(a.capture, a.boot, a.name, a.df0, a.name_diskette, a.name_fnv, a.cmp, a.drive_d)
    for r in rows: print("  " + r)
    if st == "PASS":
        print("BOOT %d PASS" % a.boot); return 0
    print("BOOT %d %s (%s: %s)" % (a.boot, st, cause, why))
    return 3 if st == "INVALID" else 1

if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
