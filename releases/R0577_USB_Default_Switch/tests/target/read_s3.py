#!/usr/bin/env python3
"""read_s3.py - R0577's reader of the sitting S3 (TWO boots; specs/usb_default_switch.md revision 2b, DS-11.1..11.5, DS-10.4..10.9, DS-5.12, DS-5.13, DS-9.2, DS-9.6, HP1-HP8;
the criteria were written there, and ratified 2026-12-01, BEFORE this script; the run sheet is docs/gate3/run_sheet.txt, the plan docs/gate1/sitting_plan.txt).

  python3 -I -B read_s3.py --f r0577_s3_f.log --h r0577_s3_h.log --hcmp r0577_s3_h.cmp.out \\
        --df0-f Wb13_1.adf --shell-disk Wb13_Shell_R0573.adf --wb-disk <his Workbench 1.3 under its card name> --game-disk "Bubble Bobble.adf" \\
        --df1-disk ARKANOID.ADF --swap-disk prova_r0572.adf [--df1-fnv <oracle fnv of the DF1 diskette>] \\
        --q1 si|no ... --q16 si|no --h1 si|no ... --h8 si|no [--skipped-f <steps, e.g. d,g>] [--skipped-h <steps>] \\
        [--img-f <kernel booted at boot 1> --cfg-f <its config.txt> --img-h <kernel booted at boot 2> --cfg-h <its config.txt>]
  python3 -I -B read_s3.py --selftest

THE TWO BOOTS (DS-10.1): boot 1, image r0577-f (the shipped bytes: the pair, USB host + keyboard + mouse + pad + the drives DF1-DF3), log r0577_s3_f.log; boot 2, image r0577-h (H+U: the cores
board-hash image with the four USB options, no flip core), log r0577_s3_h.log, read with the Oracle's output r0577_s3_h.cmp.out (tools/board_compare_exit.sh's, with its EXIT line).

HIS ANSWERS (each si or no; NO question accepts "na": every step is mandatory; a step not done is told by him with --skipped-f / --skipped-h and makes that boot INVALID, repeated once).
The sentences are the plan's, verbatim, all in the POSITIVE form (QUESTIONS_F, QUESTIONS_H below; T-QTEXT compares them with the plan and the run sheet).

HOW THE THREE READERS ARE REUSED (DS-11.1, DS-11.3; none edited, none copied): R0576's read_s4.py is LOADED BY PATH as a private instance; it loads R0574's read_s3b.py and R0576's
docs/gate1/rdesc_check.py as ITS private instances and installs on them its wrappers (IP7's first inequality replaced by IPX3, the dump identity read per dump, the cut last line dropped),
which this reader uses as they are. R0572's read_sitting_r0572.py is LOADED BY PATH as a private instance (the drives' rows). R0574's read_boot() reads BOTH boots through its boot-1 path
(DS-11.5: its boot 2 is the core-0-probe image and cannot read H+U); R0576's rows are re-assembled here from read_s4.py's functions (parse_px, torn_rule, ipx, padcls_rows, expected_walk,
drain_idle, slot_index), because read_s4.read_boot4() is R0576's one-boot sheet (its RECV-NOT-REPLUGGED and its answer map are not R0577's: DS-11.2 (7)).

THE ROWS, BY NAME (DS-11.5): the table REMOVED/KEPT/ADDED below is printed with every reading (--table prints it alone).

Exit: 0 PASS, 1 FAIL, 2 a log unreadable, 3 INVALID, 4 a usage error. The order of each boot's verdict (DS-11.2 (5)):
  (1) the INVALIDs of the capture itself (two banners, a late capture, the wrong image, a wrong sha, no USB boot line, the card's drives.txt or a power-on diskette not the sheet's);
  (2) EVERY FAIL the log shows, except those held NOT-JUDGED by LOG-NOT-DRAINED or RECV-DROPPED (each only in the shape those can make: read_s4.py's rule) and those whose premise his answers,
      his declared skip of a step, step g's absence from the log (D4) or the cold-plug cross-check deny; boot 2's Oracle FAILs (PERTURBED, AFTER-INPUT, no EXIT line) and MOUNT-RECORD are here;
      boot 1's q15 or q16 "no" when step g is not in the log (D4) is here too;
  (2b) INVALID LOG-NOT-DRAINED, then INVALID RECV-DROPPED;
  (3) the INVALIDs of the precondition or the order (STATUS-GAP and STATUS-RATIO and a log shorter than two minutes first: they yield to any FAIL; then boot 1: NOT-COLD, COPY-CARD-ERROR,
      RULE-L-SHORT (D9), ORDER, WRONG-DISKETTE (the menu's), CPRO-NOT-REPLUGGED, NO-SHELL and NO-GAME at DS-10.4's condition, a declared skip; boot 2: NOT-COLD, U-IDLE, ORACLE-REFUSED,
      ORACLE-DAMAGED, ORACLE-COVERAGE, his h2, h3, h7, h8, a declared skip);
  (4) his FAIL answers (boot 1: q2-q5, q7-q12, q14-q16 as DS-10.4 says; boot 2: h4-h6).
S3 VERDICT: PASS iff both boots PASS; FAIL iff either boot FAILs; INVALID otherwise (that boot is repeated once, DS-10.7).

DECISIONS OF THIS SCRIPT BEYOND THE LETTER (Gate 3, 2026-12-01; each with its reason; docs/gate3_record.txt lists them):
  D1 "wr = rd at the end" (DS-10.9 keyboard row, DS-5.12 U-IDLE) is read on the LAST complete status line with a tolerance of TWO frames (wr - rd <= 10 bytes): rd is read before wr in
     ks_on_status (main.c: usb0_kb_capture) and the mouse's floor writes a 5-byte frame every 8 ms, so one or two frames in flight are a healthy board's reading (seen 15 times in 533
     status lines of the three real logs r0576_s4_f, r0574_s3b_f, r0574_s3b_p: always 5 or 10 bytes; docs/gate3/real_log_reading.txt). More than 10 bytes: FAIL KB-RING-END.
  D2 "led requests acknowledged (boot 1)": kb_led_ok >= 2 (the mount's request and at least one of step c's Caps Lock) and no stall or failure (R0573's HK2 reading, led_ok >= 1, raised
     by the mount's own request); otherwise FAIL LED-NOT-ACK, held if he declares step c skipped.
  D3 a declared skip of a step holds the FAIL rows whose premise that step is (boot 1: b, e, f the DF0 menu count and reset, d the DF1 count, e the mouse's PTR-NO-REPORT through R0574's
     a11, f the pad's PAD-NO-CHANGE through a12, g PAD-NOT-ATTACHED and CPRO-NOT-REPLUGGED, c LED-NOT-ACK; boot 2: c a11, d a12, b NO-REPORT); every other FAIL stands (DS-10.4's last line).
  D4 (REPLACED 2026-12-02 by the coordinator's decision G3-3, docs/gate3_record.txt section 10; its first text read an undeclared missing step g as FAIL PAD-NOT-ATTACHED before the
     INVALID, so that DS-10.9's SPECIFIC row "the joystick unplug | 1 | ... | INVALID (step g not in the log)" could never fire: the reader contradicted the ratified table.) NOW: when boot 1's
     log shows NO TRACE of step g at all - the Competition Pro enumerated exactly once (one dev record), pd_mount 1 and pd_unmount 0 on the last snapshot (the cold mount only, no unmount),
     dm_orphan 0, and px_mount 1, px_unmount 0 on the last complete line (no orphan or extra pad mount) - and he did not declare g skipped, the rows whose premise is step g are held as his
     declared skip holds them (D3: PAD-NOT-ATTACHED need 2, PX-MOUNT), printed "NOT-JUDGED ... (step g not in the log (G3-3))", and the boot reads INVALID CPRO-NOT-REPLUGGED (DS-10.9's row).
     ANY trace of g that is incomplete stays FAIL (an unmount without the re-plug's mount, a re-plug enumeration or mount without an unmount, an orphan). His answers are NOT held: q15 or
     q16 "no" with no trace of g is a FAIL (if he unplugged and the Pi did not notice, the character would not stop and q15 would be "no"), read in (2) ahead of the INVALID, as the FAIL
     PAD-NOT-ATTACHED was before; his other answers keep their place in (4). HP6 is NOT-REACHED in the held case. A declared skip of g is D3, unchanged. Boot 2 is untouched.
  D5 RESET-KEYS is a FAIL of (2) when the log lacks a reset after a request AND q5 is "no"; q5 "no" with every reset in the log is the answer's FAIL of (4) (named RESET-KEYS too).
  D6 a .cmp.out whose EXIT line is 1 but that names no field ("FAIL at field k" / "FAIL at [BF] k") is FAIL ORACLE-FAIL-NOFIELD (never guessed PERTURBED or AFTER-INPUT); an EXIT other than
     0-3 is FAIL ORACLE-NO-EXIT's kin ORACLE-EXIT-UNKNOWN; "FAIL at [BF] n" is placed at field n (one [BF] line per field, board_compare.sh step 6).
  D8 RECV-DROPPED's trigger (read_s4.py's, narrow: an rd=dropped record OF THE RECEIVER) attributes an rd=dropped record to the port last CONNECTED OR RESET before it (read_s4.py: connected
     only). R0576's case was step f's replug, whose connect precedes the request; R0577's sheet has no replug, so the receiver can drop only at its cold enumeration, where the hub's
     connect records of every port come first and the port being enumerated is the one last RESET (logs/r0576_s4_f.log: "port t=747 hub=0.3 ev=reset" before the receiver's hid records).
     Without it a cold drop would read FAIL RECV-RECORDS / NOT-PRESENT instead of DS-10.9's INVALID RECV-DROPPED. Still only rd=dropped, never rd=skip.
  D7 T-QTEXT's negative-form test: a sentence holding "non", "nessun*", "mai", "ne'" or "né" is negative; "senza toccare niente" (h2, h8: what he did) is not.
THE BLIND REVIEW (docs/gate3/blind_review_s3.md, PASS WITH CONDITIONS; the coordinator's dispositions, 2026-12-02; docs/gate3/response_s3.md lists each with its spec clause):
  D9  (MAJOR-1) rule L (DS-10.9's first row, "in EVERY window" to `menu opened`) needs RULEL_MIN = 4 windows of 5 s before the first `menu opened`; fewer, or none computed (R0574's short-log
      path returns before rule L), reads INVALID RULE-L-SHORT (step a was not long enough), never PASS and never FAIL; HP1 NOT-REACHED. Calibrated on the real logs: the two sittings whose
      step a said "una trentina di secondi" read 9 (r0574_s3b_f) and 14 (r0576_s4_f) windows; the sheet now says "ASPETTA ALMENO TRENTA SECONDI (guarda l'orologio)" (at least six); four
      (20 s) is the coordinator's floor and leaves ten seconds for a clock started late. DS-10.8's closed INVALID list does not name it: the coordinator's decision, to be noted in the spec.
  D10 (MINOR-4) a DF0 menu swap refused, not loaded or not inserted is FAIL MENU-REFUSED ("the swap NOT taken", DS-10.9's DF1 row), no longer INVALID SWAP-*: DS-10.8, the closed INVALID list,
      does not name it (it names WRONG-DISKETTE, a load of another diskette, which stays INVALID).
  D11 (MAJOR-2) DF1's swap is judged from the log as DS-10.9's expected column names it (DS-10.3: "for DF1's swap the R0529 eject/insert lines of R0572"): after step d's request and before
      the next request, `[R0529] df1 eject`, the swap diskette's load and `[R0479] df1 inserted: <it>`; one absent with no refusal line is FAIL MENU-REFUSED (the swap NOT taken).
  D12 (MAJOR-3) a log shorter than DS-10.8's two minutes (no FATAL) reads INVALID BOOT-NOT-COMPLETED; the FAILs a capture that stops early makes are held NOT-JUDGED in that shape only, as
      LOG-NOT-DRAINED holds its own: MENU-NO-CHOICE when the requests present are the sheet's first k choices in order, LED-NOT-ACK when no request after step b's is in the log, MENU-REFUSED
      "NOT taken" of the last request's swap. Any other FAIL stands. Above two minutes DS-10.8 gives no INVALID: a capture that stops later reads its FAILs (the spec's bound).
      (blind_review_s3b, note 19.5 (3), 2026-12-02) Every R0574 row is now COMPUTED on a short boot 1 (D17), so its own FAILs (STACK, the identities, ORPHAN, rule L) are reported first;
      the shapes held are: MENU-NO-CHOICE only when the log ends before or within the next step (after the last request no `menu opened`, or one followed by fewer than two status
      lines: NIT-2); MENU-REFUSED of the last request's swap only when no `menu opened` and fewer than two status lines follow it; LED-NOT-ACK only in the step-c-not-done shape (led_ok 1,
      no stall, no failure: MINOR-1) and before any request after step b's; MENU-NOT-OPENED and NO-REPORT only when the log holds no F12 at all; R0574's PTR-NO-REPORT until step f begins
      and PAD-NO-CHANGE until step g (the steps that move the mouse and the pad).
  D17 (blind_review_s3b MAJOR-1) R0574's read_boot is run past its short-log return, on read_s3's private instance only and for boot 1 only (the wrapper on parse_status below the imports):
      read_s3b.py is not edited (DS-11.3). Boot 2 keeps R0574's short return: its R0574 rows are not computed under two minutes (the Oracle, MOUNT-RECORD, TORN, KB-RING and the IPX
      identities of read_s3 and read_s4 are, and stand).
  D13b (blind_review_s3b NIT-3 a) board_compare.sh's "FAIL at field k: the host run skipped a script event as late" is NOT a host shortfall: the replay's machine passed the event's frame
      before applying it (tools/refexport/refexport.c:576, "E <frame> - - SKIPPED-late"), so the host and the board disagree about where the event lands; it stays placed by field
      (PERTURBED / AFTER-INPUT), as DS-5.13 reads a differing field.
  D13 (MINOR-6) board_compare.sh's host-side shortfalls ("FAIL at [BF] k: the host run has only m F lines", "FAIL at field k: the host run closed only k complete field partitions") are FAIL
      ORACLE-HOST-SHORT: no phase, HK10 NOT READ, never PERTURBED or AFTER-INPUT. DS-5.13 gives EXIT 1 only FAIL rows and DS-10.8 lists no INVALID for it (the coordinator's reading was INVALID;
      the spec is followed: response_s3.md).
  D14 (N1) a PASS line marked "NOT ADMISSIBLE (dirty build)" is INVALID ORACLE-NOT-ADMISSIBLE (DS-5.13's build-id REFUSED, DS-10.8's ORACLE-REFUSED class).
  D15 (MINOR-3) a [BF] run DAMAGED at ordinal v ("[BF] 0..v-1 valid, k compared equal", no 'BF:' line) meets DS-5.13 (vi) when v is above the last user-kind field: DS-5.13 DAMAGED, the part
      compared PASSES when it meets the coverage.
  D16 (N2) the .cmp.out names no capture (no path, no hash): an INFORMATION line says so, with the capture's [BH] count beside n; no new requirement on the tool.
  Also: MINOR-1 holds per instance (D3: a skip holds only the shape that step makes); MINOR-2 HP5 NOT-REACHED for a boot 2 not read; the crash of hypotheses() on HP2 REFUTED (a misplaced
  parenthesis: every boot 1 with q3 or q5 no, MENU-NOT-OPENED, MENU-NO-CHOICE or RESET-KEYS ended in a TypeError, no verdict) fixed, the full reading tested per verdict class.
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


S4 = _load("read_s4_for_r0577", "releases/R0576_USB_Other_Pads/tests/target/read_s4.py")                    # R0576's reader, a PRIVATE instance (not edited)
R = S4.R                                                                                                  # ITS private R0574 read_s3b.py, with its wrappers
RC = S4.RC                                                                                                # ITS private rdesc_check.py (R0576's selection model)
X = _load("read_sitting_r0572_for_r0577", "releases/R0572_External_Drives_Menu/tests/target/read_sitting_r0572.py")   # R0572's reader, a PRIVATE instance (not edited)


# decision D17 (blind_review_s3b MAJOR-1, note 19.5 (3)): R0574's read_boot returns INVALID BOOT-NOT-COMPLETED under two minutes BEFORE it computes any FAIL row (read_s3b.py:450,
# `if not fatal and last["T"] < 120 and not fails`), so a broken board on a short log read INVALID. read_s3b.py is not edited (DS-11.3: a private module); on THIS private instance, and only
# while read_s3 calls its read_boot for boot 1, parse_status hands back the last status line's T as an int whose `< 120` is False. Its value, its arithmetic and every other comparison
# are the int's (the only `< 120` in read_s3b.py is that return; last["T"] is otherwise printed, at :452 and in the RESETS row). So every R0574 row is computed on a short log, and
# BOOT-NOT-COMPLETED stays read_s3's own (short_inv), with its holds by shape (D12).
class _NotShortT(int):
    def __lt__(self, other):
        return False if other == 120 else int.__lt__(self, other)


_R_PARSE = R.parse_status
_FULL_R0574 = {"on": False}


def _parse_status_d17(L):
    S_ = _R_PARSE(L)
    if _FULL_R0574["on"] and S_:
        S_[-1]["T"] = _NotShortT(S_[-1]["T"])
    return S_


R.parse_status = _parse_status_d17

Unreadable = R.Unreadable
YES, NO = R.YES, R.NO
M32 = R.M32
NAME = {1: "r0577-f", 2: "r0577-h"}
LOGNAME = {1: "r0577_s3_f.log", 2: "r0577_s3_h.log"}
# the delivered images (docs/gate3/images_build.txt; the run sheet): pinned at Gate 3 (built twice from ece978b0, 2026-12-02)
PIN = {1: {"img": "9fb6c8220b4bba52c073c33cac28517813e341dfcc6ccc5ad626354ab589e8bf", "cfg": "e1aac7f25020c32ed22908e71952a8313ed78216d2a55d32347cee60b68fa155"}, 2: {"img": "79b543240567a8665ce2d9d72b69f78b70aa69e3adb52b2f5e4ade1a8c3a61a2", "cfg": "387abe1c826a7d9dc64f5d9468b2a49e8327112961b5324acf3fc0caf5363f2c"}}
USB4 = " usb-host=on usb-kbd=on usb-ptr=on usb-pad=on"
QUIET_MIN = 2500            # DS-5.13 (ii) [CONV]: 50 s at 50 fields a second
KEYS_MIN, PTR_MIN, JOY_MIN = 20, 10, 2      # DS-5.13 (iii) [CONV]
RING_TOL = 10               # decision D1: two 5-byte frames in flight between the reads of rd and wr
RULEL_MIN = 4               # decision D9 (blind_review_s3 MAJOR-1): rule L needs at least four 5-s windows before the first `menu opened` (20 s); fewer: INVALID RULE-L-SHORT
REQ0 = R.REQ                                                                           # DF0's request: no `df` tag (main.c ks_xd_tag, unit 0)
REQ1 = re.compile(r"^\[R0479\] df1 disk change requested: (.+)$")                         # DF1's (ks_xd_tag "df1 ")
DF1_INS = re.compile(r"^\[R0479\] df1 inserted: (.+?) - DSKCHANGE stays low")
MENU_OPEN = "[R0564] menu opened at field"
BI = re.compile(r"^\[BI\] (\d+):(\d+) (.*)$")
BK = re.compile(r"^\[BK\] (\d+):(\d+)")
# R0572's boot-3 FAIL signatures, read again when its first verdict is COPY-CARD-ERROR (FAILs before INVALIDs; read_sitting_r0572.py's own patterns, :115-126)
X_REFUSED = re.compile(r"\[R0572\] df1 disk change NOT taken|\[R0529\] df1 disk change NOT taken")
X_KEPT = re.compile(r"\[R0479\] (?:df\d )?WARNING: the outgoing diskette has sectors that did NOT reach the card")

QUESTIONS_F = {
    1: "i tre dispositivi erano collegati prima di accendere",
    2: "la demo di Spooky Town e' andata come sempre",
    3: "ogni volta che hai premuto F12 il menu si e' aperto",
    4: "premendo F2 la scheda DF1 mostrava ARKANOID.ADF",
    5: "ogni volta che hai premuto Ctrl-Amiga-Amiga la macchina e' ripartita",
    6: "dopo Ctrl-Amiga-Amiga e' comparsa la Shell con il prompt 1>",
    7: "con il Caps Lock acceso il testo era in maiuscolo e con il Caps Lock spento in minuscolo",
    8: "la spia Caps Lock della tastiera si accendeva e si spegneva con il tasto",
    9: "dir df1: ha elencato i file di prova_r0572.adf",
    10: "il puntatore ha seguito la mano nelle quattro direzioni",
    11: "il tasto sinistro del mouse ha selezionato un'icona",
    12: "il tasto destro del mouse ha aperto la barra dei menu",
    13: "il gioco del joystick e' partito",
    14: "il Competition Pro ha mosso il personaggio e ha sparato",
    15: "dopo lo stacco del Competition Pro il personaggio si e' fermato",
    16: "dopo il ricollegamento il Competition Pro ha mosso di nuovo il personaggio",
}
QUESTIONS_H = {
    1: "i tre dispositivi erano collegati e la cattura era partita prima di accendere",
    2: "dopo che la Shell e' comparsa hai aspettato almeno un minuto senza toccare niente",
    3: "e' comparsa la Shell con il prompt 1>",
    4: "le righe che hai scritto sono comparse sullo schermo come le hai scritte",
    5: "con il Caps Lock acceso il testo era in maiuscolo",
    6: "il puntatore ha seguito la mano nelle quattro direzioni",
    7: "hai mosso il joystick nelle quattro direzioni e hai premuto il fuoco tre volte",
    8: "dopo il joystick hai aspettato almeno due minuti senza toccare niente prima di spegnere",
}
NEGATIVE = re.compile(r"(?:^|\s)(?:non|nessun\w*|mai|ne'|né)(?=\s|$)", re.I)       # decision D7
STEPS = {1: "abcdefgh", 2: "abcde"}

# ---------------------------------------------------------------- DS-11.5: THE ROWS BY NAME (the table this reader prints)
REMOVED_B2 = [   # (name, module, reason): rows the three loaded readers can raise that are NOT read on boot 2 (H+U), each printed when it is removed
    ("RULE-L", "read_s3b.py", "R-DM-PROBE-L: rule L is never read on an instrument image; the H status line carries lead_min_us and ratio= (DS-9.2)"),
    ("MENU-NOT-OPENED", "read_s3b.py / read_sitting_r0572.py", "no F12 in boot 2: the menu is closed under the Oracle (DS-10.5)"),
    ("NO-SWAP", "read_s3b.py", "no swap in boot 2"), ("NO-SWAP-WB", "read_s3b.py", "no swap in boot 2"), ("NO-SWAP-GAME", "read_s3b.py", "no swap in boot 2"),
    ("SWAP-NOT-LOADED", "read_s3b.py", "no swap in boot 2"), ("SWAP-NOT-INSERTED", "read_s3b.py", "no swap in boot 2"), ("SWAP-REFUSED", "read_s3b.py", "no swap in boot 2"),
    ("NO-RESET-AFTER-SWAP", "read_s3b.py", "no reset in boot 2 (a reset makes a [BK] and stops the comparison, ADR-0070 D4)"),
    ("WRONG-DISKETTE (menu-load form, read_s3b.py:730)", "read_s3b.py", "the swap block is not run on boot 2 (2b, C3-4); the POWER-ON form (read_s3b.py:426) is KEPT"),
    ("NO-GAME", "read_s3b.py", "no game in boot 2"), ("USAGE (the swap block's)", "read_s3b.py", "the swap block is not run on boot 2"),
    ("FLIP-MBOX", "read_s3b.py", "no flip core in H+U"),
    ("KEPT-WARNING", "read_sitting_r0572.py", "no swap in boot 2"), ("COPY-CARD-ERROR", "read_sitting_r0572.py", "no swap into DF1 in boot 2"),
    ("MENU-REFUSED", "read_sitting_r0572.py", "no menu in boot 2"),
    ("COMPARE-FAIL", "read_sitting_r0572.py", "boot 2's Oracle row is DS-5.13's (two readers of one EXIT line must not both decide)"),
    ("COMPARE-REFUSED", "read_sitting_r0572.py", "the same (DS-5.13's ORACLE-REFUSED reads it)"), ("CAPTURE-DAMAGED", "read_sitting_r0572.py", "the same (DS-5.13's DAMAGED reads it)"),
    ("CPRO-NOT-REPLUGGED", "read_s4.py", "no unplug in boot 2"), ("the two enumerations of the joystick (PAD-NOT-ATTACHED need 2)", "read_s3b.py", "no unplug in boot 2: need 1 (KEPT with need 1)"),
    ("RECV-NOT-REPLUGGED", "read_s4.py", "no receiver replug in R0577's sheet (DS-11.2 (7)), both boots"),
    ("ANSWER-* of R0574 and R0576", "read_s3b.py / read_s4.py", "boot 2's answers are h1-h8 (this reader's own rows)"),
]
REMOVED_B1 = [
    ("RECV-NOT-REPLUGGED", "read_s4.py", "R0576's step f is not a step of R0577's sheet (DS-11.2 (7)); px_walk is 2, not 4"),
    ("ANSWER-PRESA (R0576 q7), ANSWER-RICEVITORE (R0576 q9)", "read_s4.py", "R0576's steps d and f are not in R0577's sheet (DS-11.2 (7))"),
    ("HP8 mouse (the mouse unplug)", "read_s3b.py", "stays NOT-REACHED: his D3 b (R-USB-PTR-UNPLUG-BOARD)"),
    ("NO-SWAP (with a menu line), NO-RESET-AFTER-SWAP", "read_s3b.py", "RECLASSIFIED (revision 2, C-8): MENU-NO-CHOICE (FAIL), RESET-KEYS (FAIL) or ORDER (INVALID) by q5, per step"),
    ("NO-SWAP-WB, NO-SWAP-GAME, SWAP-*, the menu-load WRONG-DISKETTE", "read_s3b.py", "read PER STEP by this reader (b, e, f on DF0; d on DF1), each anchored on its own request line (2a, N2-7); "
     "a swap refused or not taken is FAIL MENU-REFUSED (D10, D11)"),
]
KEPT_B2 = ["REBOOTED", "CAPTURE-LATE", "WRONG-IMAGE", "WRONG-SHA", "NO-USB-BOOT", "BOOT-NOT-COMPLETED", "STATUS-GAP", "STATUS-RATIO", "NO-SNAPSHOT", "NOT-PRESENT", "KB-PROT", "KB-SHORT",
           "MOUSE-NOT-ATTACHED", "MOUSE-NOT-MOVED", "PTR-NO-REPORT", "PTR-PROT", "PTR-SHORT", "DEAD-PTR", "NAMED-NOT-TAKEN", "NAMED-RDESC", "PAD-NOT-ATTACHED(need 1)", "PAD-NOT-MOVED",
           "PAD-NO-REPORT", "PAD-NO-CHANGE", "PAD-UNSUP", "PD-MAP", "NO-PAD-ENUM", "PD-LOST", "STACK", "DEAD", "FATAL", "ORPHAN", "DUMP", "I2", "I3", "I5",
           "IP1-IP10b(IPX3 for IP7's first inequality)", "IPX1-IPX5", "RECV-LINE", "RECV-IDENTITY", "RECV-RECORDS", "RECV-DROPPED", "PADCLS-COUNT", "PADCLS-DT", "PADCLS-FORMAT",
           "PADCLS-NO-DUMP", "PADCLS-PRED", "PX-WALK", "PX-VERDICTS", "PX-MOUNT", "PX-RID", "NO-PX", "TORN-DENSE", "LOG-NOT-DRAINED", "NOT-COLD", "USB-START", "NO-REPORT",
           "NOTE-PTT", "NOTE-PTSTAGE", "HP2", "SD-ERROR", "WRONG-CARD", "WRONG-DISKETTE(power-on: read_s3b.py:426, read_sitting_r0572.py:67, :85, :92, :96)", "KB-RING-END"]
ADDED_B2 = ["U-IDLE", "MOUNT-RECORD", "ORACLE (PASS / PERTURBED / AFTER-INPUT / DAMAGED / REFUSED / [BK] / ORACLE-NO-EXIT / ORACLE-FAIL-NOFIELD)", "ORACLE-COVERAGE",
            "the answers h1-h8 (NOT-COLD, QUIET-NOT-WAITED, NO-SHELL, ANSWER-RIGHE, ANSWER-MAIUSCOLO, ANSWER-DIREZIONI, PAD-NOT-MOVED, WAIT-NOT-DONE)", "SKIPPED-STEP"]
ADDED_B1 = ["MENU-NO-CHOICE", "MENU-KEYS", "RESET-KEYS", "ORDER", "WRONG-DISKETTE (the menu's, per step)", "LED-NOT-ACK", "KB-RING-END", "CPRO-NOT-REPLUGGED (step g)",
            "RULE-L-SHORT (D9)", "MENU-REFUSED (DF1's swap lines: D11; DF0's swap NOT taken: D10)",
            "the answers q1-q16", "SKIPPED-STEP"]


def table_text():
    out = ["THE ROWS BY NAME (DS-11.5; decided before the sitting)", "  BOOT 2 (H+U) REMOVED, each printed when it is removed:"]
    out += ["    - %s [%s]: %s" % x for x in REMOVED_B2]
    out += ["  BOOT 2 KEPT (each as for boot 1): " + "; ".join(KEPT_B2), "  BOOT 2 ADDED: " + "; ".join(ADDED_B2), "  BOOT 1 (the pair) REMOVED OR RECLASSIFIED:"]
    out += ["    - %s [%s]: %s" % x for x in REMOVED_B1]
    out += ["  BOOT 1 ADDED: " + "; ".join(ADDED_B1)]
    return "\n".join(out)


# ---------------------------------------------------------------- the [BI] record of boot 2 (DS-5.12)
USER_RX = [("key", re.compile(r"^key (?:make|break) [0-9a-f]{2}$")), ("key", re.compile(r"^key reset$")),
           ("ptr", re.compile(r"^mouse d[xy] -?\d+$")), ("ptr", re.compile(r"^mouse btn ([1-9]\d*)$")), ("joy", re.compile(r"^joy sw ([1-9]\d*)$"))]
IDLE_RX = re.compile(r"^(?:key status \d+|pad status \d+|mouse btn 0|joy sw 0)$")


def bi_kind(body):
    """-> ('idle', None) or ('user', family) for the text of a [BI] line after its key: the USER kinds of DS-5.12 (any other form is user too: conservative, it ends Q)"""
    if IDLE_RX.match(body):
        return "idle", None
    for fam, rx in USER_RX:
        if rx.match(body):
            return "user", fam
    return "user", "other"


def bi_record(L):
    """-> dict of the record's facts (DS-5.12): the lines (field, text, kind, family), the mount lines' first occurrences, the first user-kind line, the phases, the quiet length"""
    recs, bks = [], []
    for i, l in enumerate(L):
        m = BI.match(l.strip())
        if m:
            body = m.group(3)
            k, fam = bi_kind(body)
            recs.append({"i": i, "field": int(m.group(1)), "body": body, "kind": k, "fam": fam})
            continue
        m = BK.match(l.strip())
        if m:
            bks.append({"i": i, "field": int(m.group(1))})
    first = lambda pred: next((r for r in recs if pred(r)), None)
    mk = first(lambda r: r["body"] == "key status 1")
    mp3 = first(lambda r: r["body"] == "pad status 3")
    mp1 = first(lambda r: r["body"] == "pad status 1")
    mbtn = first(lambda r: r["body"].startswith("mouse btn "))
    u = [r for r in recs if r["kind"] == "user"]
    fu = u[0] if u else None
    lu = u[-1] if u else None
    ph = {}
    for name, fam in (("T", "key"), ("M", "ptr"), ("J", "joy")):
        x = next((r for r in u if r["fam"] == fam), None)
        ph[name] = x["field"] if x else None
    mounts = [x for x in (mk, mp3, mp1) if x is not None]
    latest = max((x["field"] for x in mounts), default=None) if len(mounts) == 3 else None
    quiet = (fu["field"] - latest) if (fu is not None and latest is not None) else None
    return {"recs": recs, "bks": bks, "mk": mk, "mp3": mp3, "mp1": mp1, "mbtn": mbtn, "fu": fu, "lu": lu, "phases": ph, "latest": latest, "quiet": quiet, "users": u}


def phase_of(k, br):
    """the phase (Q, T, M, J) of field k: Q below the first user-kind field, else the latest phase whose start is at or below k"""
    if br["fu"] is None or k < br["fu"]["field"]:
        return "Q"
    best = None
    for p, f in br["phases"].items():
        if f is not None and f <= k and (best is None or f >= best[1]):
            best = (p, f)
    return best[0] if best else "Q"


CMP_PASS = re.compile(r"^PASS over (\d+) fields(?:, comparison stopped at \[BK\] at field (\d+))?")
CMP_FAIL = re.compile(r"^FAIL at (?:field (\d+)|\[BF\] (\d+))")
CMP_DMG = re.compile(r"^DAMAGED at (?:field (\d+)|\[BF\] (\d+))")
CMP_BF = re.compile(r"^BF: (\d+) lines equal, (\d+) not compared")
CMP_DMG_BF = re.compile(r"^DAMAGED at \[BF\] (\d+): .* - \[BF\] 0\.\.(-?\d+) valid, (\d+) compared equal")       # board_compare.sh bf_step's D line (:240-245): no 'BF:' line follows it
CMP_HOST_SHORT = re.compile(r"^FAIL at (?:\[BF\] \d+: the host run has only \d+ F lines|field \d+: the host run closed only \d+ complete field partitions)")   # board_compare.sh: the host's own shortfall


def read_cmp(path):
    """-> dict: exit (int or None), pass_n, bk_f, fail_k, dmg_k, bf (equal, not compared), refused (text), lines"""
    try:
        raw = open(path, "rb").read()
    except OSError as e:
        raise Unreadable("%s: %s" % (path, e))
    c = raw.replace(b"\r", b"").decode("latin-1").split("\n")
    out = {"exit": None, "pass_n": None, "bk_f": None, "fail_k": None, "dmg_k": None, "bf": None, "refused": None, "lines": [l for l in c if l.strip()],
           "notadm": False, "bf_dmg": None, "host_short": None}
    ex = [l for l in c if re.match(r"^EXIT -?\d+\s*$", l)]
    if ex:
        out["exit"] = int(ex[-1].split()[1])
    for l in c:
        m = CMP_PASS.match(l)
        if m:
            out["pass_n"] = int(m.group(1)); out["bk_f"] = int(m.group(2)) if m.group(2) else None
            out["notadm"] = out["notadm"] or "NOT ADMISSIBLE" in l
        m = CMP_DMG_BF.match(l)
        if m and out["bf_dmg"] is None:
            out["bf_dmg"] = (int(m.group(1)), int(m.group(3)))
        if CMP_HOST_SHORT.match(l) and out["host_short"] is None:
            out["host_short"] = l.strip()
        m = CMP_FAIL.match(l)
        if m and out["fail_k"] is None:
            out["fail_k"] = int(m.group(1) or m.group(2))
        m = CMP_DMG.match(l)
        if m and out["dmg_k"] is None:
            out["dmg_k"] = int(m.group(1) or m.group(2))
        m = CMP_BF.match(l)
        if m:
            out["bf"] = (int(m.group(1)), int(m.group(2)))
        if l.startswith("REFUSED") and out["refused"] is None:
            out["refused"] = l.strip()
    return out


def coverage(br, n, bf_ok, bf_why="(vi) no 'BF: <k> lines equal' line"):
    """DS-5.13 (i)-(iv), (vi) over the first n fields compared -> list of what is not met (empty: covered)"""
    miss = []
    if br["fu"] is None:
        return ["no user-kind [BI] line in the record (he typed, moved or pressed nothing that the record holds)"]
    if br["lu"]["field"] >= n:
        miss.append("(i) the last user-kind line (field %d) is not compared (n = %d)" % (br["lu"]["field"], n))
    if br["quiet"] is None:
        miss.append("(ii) the quiet length cannot be measured (a mount line is missing)")
    elif br["quiet"] < QUIET_MIN:
        miss.append("(ii) the quiet length is %d fields, under %d (from the latest of the three mount lines' first occurrences, field %d, to the first user-kind line, field %d)"
                    % (br["quiet"], QUIET_MIN, br["latest"], br["fu"]["field"]))
    comp = [r for r in br["users"] if r["field"] < n]
    nk = sum(1 for r in comp if r["fam"] == "key" and r["body"].startswith(("key make", "key break")))
    np_ = sum(1 for r in comp if r["fam"] == "ptr")
    nj = sum(1 for r in comp if r["fam"] == "joy")
    if nk < KEYS_MIN:
        miss.append("(iii) %d key make/break lines compared, under %d" % (nk, KEYS_MIN))
    if np_ < PTR_MIN:
        miss.append("(iii) %d pointing lines of a user kind compared, under %d (the floor's `mouse btn 0` does not count)" % (np_, PTR_MIN))
    if nj < JOY_MIN:
        miss.append("(iii) %d `joy sw` != 0 lines compared, under %d" % (nj, JOY_MIN))
    bk = [b for b in br["bks"] if b["field"] <= br["lu"]["field"]]
    if bk:
        miss.append("(iv) a [BK] at field %d before the last user-kind line (field %d): the boot has no reset" % (bk[0]["field"], br["lu"]["field"]))
    if not bf_ok:
        miss.append(bf_why)
    return miss


def oracle_row(cm, br):
    """DS-5.13 -> (kind, cause, text): kind in PASS, FAIL, INVALID"""
    if cm["exit"] is None:
        return "FAIL", "ORACLE-NO-EXIT", "the comparison output has no EXIT line (R0542's rule: a FAIL, never a guess; run tools/board_compare_exit.sh, never append the line by hand)"
    e = cm["exit"]
    bf_ok = cm["bf"] is not None
    bf_why = "(vi) no 'BF: <k> lines equal' line"
    fu = br["fu"]["field"] if br["fu"] else None
    if cm.get("notadm") and e in (0, 3):
        # decision D14 (blind_review_s3 N1): a PASS line marked "NOT ADMISSIBLE (dirty build)" is board_compare.sh's own word that the build id is not admissible: DS-5.13's REFUSED cause
        # (build id), DS-10.8's ORACLE-REFUSED class: INVALID, never PASS
        return "INVALID", "ORACLE-NOT-ADMISSIBLE", "the comparison ran on a dirty build ('NOT ADMISSIBLE (dirty build)'): DS-5.13's build-id refusal, INVALID (DS-10.8 ORACLE-REFUSED); rebuilt clean, repeated once"
    if e == 0:
        n = cm["pass_n"]
        if n is None:
            return "FAIL", "ORACLE-NO-EXIT", "EXIT 0 with no 'PASS over n fields' line (not the tool's output)"
        miss = coverage(br, n, bf_ok)
        stop = ", comparison stopped at [BK] at field %d" % cm["bk_f"] if cm["bk_f"] is not None else ""
        if miss:
            return "INVALID", "ORACLE-COVERAGE", "PASS over %d fields%s, but the coverage of DS-5.13 is not met: %s" % (n, stop, "; ".join(miss))
        return "PASS", "", "PASS over %d fields%s; BF: %d lines equal, %d not compared; every user-kind line compared, quiet length %d fields" % (
            n, stop, cm["bf"][0], cm["bf"][1], br["quiet"])
    if e == 1:
        k = cm["fail_k"]
        if cm.get("host_short"):
            # decision D13 (blind_review_s3 MINOR-6): the host run's own shortfall is not a differing field; it is never placed by field and never blamed on core 3 (HK10 not read). DS-5.13
            # gives EXIT 1 only FAIL rows and DS-10.8's closed INVALID list does not name it, so it is a FAIL of its own name, as D6's ORACLE-FAIL-NOFIELD
            return "FAIL", "ORACLE-HOST-SHORT", ("%s: the HOST run fell short (board_compare.sh's own shortfall), not a field where board and host differ: no phase, HK10 NOT READ (core 3 neither "
                                                 "refuted nor cleared); the host tools are the suspect (decision D13)" % cm["host_short"][:120])
        if k is None:
            return "FAIL", "ORACLE-FAIL-NOFIELD", "EXIT 1 with no 'FAIL at field k' line: the phase cannot be placed (decision D6)"
        if fu is None or k < fu:
            return "FAIL", "PERTURBED", ("the first differing field %d is BELOW the first user-kind [BI] line (field %s): phase Q, no hand had moved; the machine had received only the idle events. "
                                         "First suspect: core 3 (its presence, enumeration DMA, the pad's continuous report DMA and transfer events, its memory traffic and cache maintenance, "
                                         "the idle events it publishes); the idle events' path second. HK10 REFUTED unless the corrective release shows the cause in that path"
                                         % (k, fu if fu is not None else "none"))
        last = [r for r in br["users"] if r["field"] <= k]
        return "FAIL", "AFTER-INPUT", ("the first differing field %d is at or above the first user-kind field %d: phase %s, the last user-kind line before it '%s' (field %d). THREE CAUSES "
                                       "NOT SEPARATED BY THIS BOOT: (a) the input path; (b) a perturbation coupled to the keyboard's or the mouse's report traffic; (c) a rare or late-showing "
                                       "perturbation of what Q already contains. HK10 NOT CONFIRMED and NOT CLEARED; neither FAIL row clears core 3 (R-HU-DMA stays open)"
                                       % (k, fu, phase_of(k, br), last[-1]["body"] if last else "-", last[-1]["field"] if last else -1))
    if e == 3:
        n = cm["pass_n"] if cm["pass_n"] is not None else cm["dmg_k"]
        where = "field %s" % cm["dmg_k"]
        if cm.get("bf_dmg") and cm["bf"] is None:
            # decision D15 (blind_review_s3 MINOR-3): a [BF] run damaged at ordinal v prints no 'BF:' line but "[BF] 0..v-1 valid, k compared equal"; DS-5.13 DAMAGED: the part compared
            # PASSES if it meets the coverage, so (vi) holds when the damage lies above the last user-kind field ([BF] v is field v: one [BF] line per field, D6)
            v, keq = cm["bf_dmg"]
            where = "[BF] %d" % v
            bf_ok = br["lu"] is not None and v > br["lu"]["field"]
            bf_why = "(vi) the [BF] run is damaged at [BF] %d, at or below the last user-kind field (%s): the [BF] lines of the input are not all compared" % (v, br["lu"]["field"] if br["lu"] else "-")
        if n is not None and not coverage(br, n, bf_ok, bf_why):
            return "PASS", "", "DAMAGED at %s (a transport event, not a divergence: ADR-0070 D6); the part compared, %d fields, meets the coverage and PASSES" % (where, n)
        return "INVALID", "ORACLE-DAMAGED", "DAMAGED at %s (a transport event, ADR-0070 D6) and the part compared does not meet the coverage: %s; repeated once" % (
            where, "; ".join(coverage(br, n, bf_ok, bf_why)) if n is not None else "nothing compared")
    if e == 2:
        return "INVALID", "ORACLE-REFUSED", "%s (EXIT 2: build id, ROM, ADF or usage); the cause removed, repeated once" % (cm["refused"] or "REFUSED")
    return "FAIL", "ORACLE-EXIT-UNKNOWN", "EXIT %d is not one of board_compare.sh's exits (0-3): not the tool's output (decision D6)" % e


# ---------------------------------------------------------------- the reader
def norm(v):
    if v is None:
        return None
    v = v.strip().lower().replace("ì", "i").replace("í", "i")
    return YES if v in ("si", "s", "yes", "y", "1") else NO if v in ("no", "n", "0") else v


def check_answers(ans):
    """every answer si or no; NO question accepts na"""
    bad = ["--q%d must be si or no" % n for n in QUESTIONS_F if ans.get("q%d" % n) not in (YES, NO)]
    bad += ["--h%d must be si or no" % n for n in QUESTIONS_H if ans.get("h%d" % n) not in (YES, NO)]
    return bad


def cold_bad(L):
    """R0574's cold-plug cross-check (read_s3b.py, MJ-16.3), recomputed: R0574's verdict hides its INVALID NOT-COLD under any FAIL, and this reader needs it after its removals"""
    rec = R.usb_records(L)
    cp = [e for e in rec["enums"] if (e["vid"], e["pid"]) in (R.CPRO, ("0738", "2217"))]
    if not cp:
        return None
    e0 = cp[0]
    try:
        hs, hp = (int(x) for x in e0["parent"].split("."))
    except ValueError:
        return None
    if hs in rec["hubs"]:
        conn = [p for p in rec["ports"] if p[2] == hs and p[3] == hp and p[4] == "connect"]
        if conn and conn[0][1] - rec["hubs"][hs] > R.COLD_MS:
            return "the Competition Pro's first dev record (slot %d, parent %s) belongs to a port whose first connect record is %d ms after the hub's own record: a hot-plug (> %d ms)" % (
                e0["slot"], e0["parent"], conn[0][1] - rec["hubs"][hs], R.COLD_MS)
    return None


def sha_of(p):
    return hashlib.sha256(open(p, "rb").read()).hexdigest()


def read_boot(path, boot, a):
    """-> (verdict, rows, hk, info, facts)"""
    ans = a.get("ans", {})
    skip = set(a.get("skip", {}).get(boot, ""))
    L = R.lines_of(path)                    # read_s4's wrapper: a cut last line is dropped (S4._CUR["cut"]); raises Unreadable
    cut = S4._CUR["cut"]
    text = S4.text_of(L)
    S4._CUR["L"] = L
    S4._CUR["dump_drain"] = set()
    rows, info, hk, facts = [], [], {}, {"boot": boot}
    df0 = a["df0_f"] if boot == 1 else a["shell"]
    if boot == 1:
        a74 = {"a1": ans.get("q1"), "a11": NO if "e" in skip else None, "a12": NO if "f" in skip else None}
    else:
        a74 = {"a1": ans.get("h1"), "a11": NO if "c" in skip else None, "a12": NO if (ans.get("h7") == NO or "d" in skip) else None}
    _FULL_R0574["on"] = boot == 1                         # decision D17 (boot 1 only: the coordinator's scope; boot 2 keeps R0574's short return)
    try:
        v, r74, hk74, info74 = R.read_boot(path, 1, {"name": {1: NAME[boot]}, "df0": df0, "wb_disk": a.get("wb") if boot == 1 else None,
                                                   "game_disk": a.get("game") if boot == 1 else None, "ans": a74, "image_sha": {}})
    finally:
        _FULL_R0574["on"] = False
    if cut is not None:
        info.append("INFORMATION: THE CAPTURE WAS CUT MID-LINE: the log's last line has no line end; it is dropped before every rule (%d characters: %r)" % (len(cut), cut[:80]))
    # ---- (1) the capture itself
    early = ("REBOOTED", "CAPTURE-LATE", "WRONG-IMAGE", "NO-USB-BOOT")
    if v["st"] == "INVALID" and (v["cause"] in early or (v["cause"] == "WRONG-DISKETTE" and "the banner's disk=" in v["why"])):
        return v, rows + r74, hk, info + info74, facts
    S = S4.parse_px(R.parse_status(L))
    if not S:
        return v, rows + r74, hk, info + info74, facts      # R0574's verdict with no status line: BOOT-NOT-COMPLETED, or its early FAIL (DEAD, FATAL, USB-START)
    b = [l for l in L if l.startswith("=== Aminds IMAGE")][0]
    cfg = R.BANNER.match(b.strip()).group(2) + " "
    if USB4 + " " not in " " + cfg:
        return R.verdict("INVALID", "WRONG-IMAGE", "the banner lacks '%s' (DS-10.8)" % USB4.strip()), rows, hk, info, facts
    if " ext-drives=on " not in " " + cfg:
        return R.verdict("INVALID", "WRONG-IMAGE", "the banner lacks ' ext-drives=on' (DS-10.8)"), rows, hk, info, facts
    if boot == 2 and ("board-hash=on" not in cfg or " flip-core=on " in " " + cfg):
        return R.verdict("INVALID", "WRONG-IMAGE", "boot 2 wants H+U: 'board-hash=on' and no ' flip-core=on' in the banner (DS-10.8)"), rows, hk, info, facts
    if boot == 1 and "board-hash=on" in cfg:
        return R.verdict("INVALID", "WRONG-IMAGE", "boot 1 wants the shipped pair: no 'board-hash=on' (DS-10.8)"), rows, hk, info, facts
    for k in ("img", "cfg"):
        p = a.get("files", {}).get(boot, {}).get(k)
        if p:
            h = sha_of(p)
            if h != PIN[boot][k]:
                return R.verdict("INVALID", "WRONG-SHA", "the %s %s has sha256 %s, the run sheet's %s" % ("kernel file" if k == "img" else "config.txt", p, h, PIN[boot][k])), rows, hk, info, facts
    # R0572's head (boot 1 in its boot-3 form, F with DF1; boot 2 in its boot-4 form, H with DF1: DS-11.5)
    if boot == 1:
        xst, xc, xw = X.read(path, 3, NAME[1], df0, name_diskette=a["df1"], drive_d=a["swap"])[0]
    else:
        xst, xc, xw = X.read(path, 4, NAME[2], df0, name_diskette=a["df1"], name_fnv=a.get("df1_fnv"), cmp_path=a["hcmp"])[0]
    if xst == "INVALID" and xc in ("CAPTURE-LATE", "WRONG-IMAGE", "WRONG-CARD", "WRONG-DISKETTE", "SD-ERROR"):
        return R.verdict("INVALID", xc, xw + " (read_sitting_r0572.py)"), rows, hk, info, facts
    xfail, xinv = [], None
    if boot == 1:
        if xst == "FAIL":
            xfail.append((xc, xw))
        elif xst == "INVALID" and xc == "COPY-CARD-ERROR":
            xinv = (xc, xw)
            kst = next((l for l in L if X_REFUSED.search(l)), None) or None
            if kst:
                xfail.append(("MENU-REFUSED", kst.strip()))
            kw_ = next((l for l in L if X_KEPT.search(l)), None)
            if kw_:
                xfail.append(("KEPT-WARNING", kw_.strip()))
    elif xst != "PASS" and xc in ("COMPARE-FAIL", "COMPARE-REFUSED", "CAPTURE-DAMAGED"):
        rows.append("REMOVED %s (read_sitting_r0572.py, boot 2): boot 2's Oracle row is DS-5.13's" % xc)
    # ---- R0574's rows (through its boot-1 path), with boot 2's removals by name
    r74rows = [(r[len("FAIL-ROW "):].split(":", 1)[0], r.split(":", 1)[1].strip() if ":" in r else "") for r in r74 if r.startswith("FAIL-ROW ")]
    keep74 = []
    for c, w in r74rows:
        if boot == 2 and c in ("RULE-L", "MENU-NOT-OPENED", "FLIP-MBOX"):
            rows.append("REMOVED %s (read_s3b.py, boot 2): %s" % (c, dict((x[0], x[2]) for x in REMOVED_B2).get(c, "")))
            continue
        if boot == 2 and c == "PAD-NOT-ATTACHED" and "< 2 " in w:
            rows.append("REMOVED PAD-NOT-ATTACHED need 2 (read_s3b.py, boot 2): no unplug in boot 2; read with need 1")
            pdm = re.search(r"pd_mount (\d+) < 2", w)
            if pdm and int(pdm.group(1)) < 1:
                keep74.append(("PAD-NOT-ATTACHED", "pd_mount %s < 1 (the cold mount; boot 2 has no unplug): a dead pad" % pdm.group(1)))
            continue
        keep74.append((c, w))
    for r in r74:
        if r.startswith("FAIL-ROW "):
            continue
        if boot == 2 and r.startswith("RULE-L "):
            rows.append("REMOVED RULE-L (read_s3b.py, boot 2): never read on an instrument image (R-DM-PROBE-L, DS-9.2); R0574's count, not judged: " + r[len("RULE-L "):])
            continue
        rows.append(r)
    info += info74
    SWAPBLOCK = ("NO-SWAP", "USAGE", "NO-SWAP-WB", "NO-SWAP-GAME", "SWAP-REFUSED", "SWAP-NOT-LOADED", "SWAP-NOT-INSERTED", "NO-RESET-AFTER-SWAP", "WRONG-DISKETTE", "NO-GAME")
    if v["st"] == "INVALID" and v["cause"] in SWAPBLOCK:          # R0574's swap-block verdict (its menu-load WRONG-DISKETTE, read_s3b.py:730, here: the power-on form returned early above)
        if boot == 2:
            rows.append("REMOVED %s (read_s3b.py, boot 2): the swap block is not read on boot 2 (no menu, no swap, no reset: DS-10.5): %s" % (v["cause"], v["why"][:120]))
        else:
            rows.append("RECLASSIFIED %s (read_s3b.py, boot 1): read per step by this reader (MENU-NO-CHOICE, RESET-KEYS, ORDER, WRONG-DISKETTE, the DF0 swap rows; C-8, N2-7): %s" % (v["cause"], v["why"][:120]))
    if boot == 2:
        rows.append("REMOVED (by name, DS-11.5; boot 2 runs no menu, swap, reset, flip core or unplug): " + ", ".join(x[0] for x in REMOVED_B2))
    early_fail = v["st"] == "FAIL" and not r74rows                                         # an R0574 verdict with no FAIL-ROW (its short-log FATAL, DEAD, USB-START): never held
    if early_fail and not (boot == 2 and v["cause"] == "FLIP-MBOX"):
        keep74.insert(0, (v["cause"], v["why"]))
    fails = []                  # (cause, why, premise)
    drainable = set()
    # ---- R0576's rows (read_s4.py's functions)
    nt, tw = S4.torn_rule(S)
    rows.append("TORN %d of %d status lines without the full kb/pt/pd/px snapshot (<= %d percent, no run of %d, the last line untorn)" % (nt, len(S), int(S4.TORN_FRAC * 100), S4.TORN_RUN))
    if tw:
        fails.append(("TORN-DENSE", tw, None))
    full = [s for s in S if s["full"]]
    if any(s["snap"] for s in S) and not full:
        fails.append(("NO-PX", "no status line carries the ' px:' token", None))
    ipw = []
    S4.ipx(S, ipw)
    seen = set()
    for n_, t_, w_ in ipw:
        if (n_, w_[:30]) not in seen:
            seen.add((n_, w_[:30]))
            fails.append((n_, "%s: %s" % (t_, w_), None))
    s4f, s4i = [], []
    recs, recv_enums, driven = S4.padcls_rows(L, text, s4f, s4i)
    fails += s4f
    info += s4i
    cnt = S4.expected_walk(L, text)
    if len(recs) != len(cnt):
        f = ("PADCLS-COUNT", "%d PADCLS records, %d expected (the hid LEN records of class 3/0/0 interfaces of non-named devices, OP-11.5)" % (len(recs), len(cnt)), None)
        fails.append(f)
        lastp = max([r["i"] for r in recs], default=-1)
        if len(recs) < len(cnt) and len(cnt) - len(recs) == sum(1 for (ln, _, _) in cnt if ln > lastp):
            drainable.add(f[:2])
    rows.append("PADCLS %d record(s) (%s); expected px_walk %d (the sheet's: 2, the receiver's two interfaces, enumerated once)" % (
        len(recs), ", ".join("slot %d if %d %s" % (r["slot"], r["if"], r["verdict"]) for r in recs) or "none", len(cnt)))
    last = full[-1] if full else None
    snaps = [s for s in S if s["snap"]]
    lastsnap = snaps[-1] if snaps else None
    deny = set()
    nc_inv = None
    if (ans.get("q1") if boot == 1 else ans.get("h1")) == NO:
        nc_inv = ("NOT-COLD", "his %s: the devices were NOT attached before power%s" % ("q1" if boot == 1 else "h1", "" if boot == 1 else " or the capture did not start before power"))
    else:
        cb = cold_bad(L)
        if cb:
            nc_inv = ("NOT-COLD", "the log's cold-plug cross-check: " + cb)
    if nc_inv:
        deny.add("cold")
    if last is not None:
        x, d = last["px"], last["pd"]
        rows.append("PX  " + " ".join("%s=%d" % (k, x[k]) for k in S4.PXNAMES))
        late = sum(1 for (ln, _, _) in cnt if ln > last["i"])
        if not (len(cnt) - late <= x["walk"] <= len(cnt)):
            f = ("PX-WALK", "px_walk %d on the last snapshot (%s), expected %d (%d LEN record(s) printed after it)" % (x["walk"], last["lbl"], len(cnt), late), None)
            fails.append(f)
            if x["walk"] > len(cnt):
                drainable.add(f[:2])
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
            f = ("PX-VERDICTS", "px_%s %d on the last snapshot, the log's PADCLS records carry %d such verdicts (%d after that line)" % (k_, x[k_], n_all, n_late), None)
            fails.append(f)
            if all(x[k] > n for k, n, _ in pxv):
                drainable.add(f[:2])
        if x["rid"] > 0 and driven == 0:
            fails.append(("PX-RID", "px_rid %d > 0 with no interface driven" % x["rid"], None))
        if d["lost"] > 0:
            fails.append(("PD-LOST", "pd_lost %d > 0 (under the option a pad report is never discarded for room: OP-7.5)" % d["lost"], None))
        info.append("INFORMATION: px_prj %d px_or %d px_defer %d px_flush %d px_dt_max %d px_mfull %d px_coll %d" % (x["prj"], x["or"], x["defer"], x["flush"], x["dtmax"], x["mfull"], x["coll"]))
    rec = R.usb_records(L)
    cp = [e for e in rec["enums"] if (e["vid"], e["pid"]) in (R.CPRO, ("0738", "2217"))]
    recv = [e for e in rec["enums"] if (e["vid"], e["pid"]) == S4.RECEIVER]
    both = [k for k, s in recv_enums.items() if {1, 2} <= s]
    if recv and len(both) < len(recv):
        fails.append(("RECV-RECORDS", "the receiver enumerated %d time(s), %d enumeration(s) carry both PADCLS records of if1 and if2 (HP7)" % (len(recv), len(both)), None))
    if len(recv) > 1:
        info.append("INFORMATION: the receiver enumerated %d times (the sheet has no receiver replug; px_walk follows the LEN records)" % len(recv))
    # RECV-DROPPED (read_s4.py's narrow trigger: an rd=dropped record OF THE RECEIVER)
    rports = {e["parent"] for e in recv}
    devs_, _, _ = S4.slot_index(L)
    rdrop = []
    for i, l in enumerate(L):
        m = R.REC_HID.match(l)
        if m and m.group(6) == "dropped":
            slot = int(m.group(2))
            pc = [p for p in rec["ports"] if p[0] < i and p[4] in ("connect", "reset")]          # decision D8: the port being enumerated is the last one connected OR reset
            prev = [d_ for d_ in devs_.get(slot, []) if d_[0] < i]
            if (pc and "%d.%d" % (pc[-1][2], pc[-1][3]) in rports) or (prev and prev[-1][1] == (int(S4.RECEIVER[0], 16), int(S4.RECEIVER[1], 16))):
                rdrop.append("slot %d if %s rd=dropped (log line %d)" % (slot, m.group(3), i + 1))
    inv_drop = ("RECV-DROPPED", "the receiver 3151:4011 left the bus during a descriptor request (%s): a plug event; repeated once" % ", ".join(rdrop[:3])) if rdrop else None
    idle, dtxt = S4.drain_idle(L, cut)
    rows.append(("DRAIN idle: " if idle else "DRAIN NOT IDLE: ") + dtxt)
    inv_drain = None if idle else ("LOG-NOT-DRAINED", dtxt + " (the sheet's two untouched minutes before power-off); not a reading, repeated once")
    # ---- the keyboard's end state (both boots; decision D1)
    if lastsnap is not None:
        kb = lastsnap["kb"]
        ring = (kb["wr"] - kb["rd"]) & M32
        rows.append("KB-RING at the end (%s): wr %d rd %d, %d byte(s) in flight (<= %d: decision D1)" % (lastsnap["lbl"], kb["wr"], kb["rd"], ring, RING_TOL))
        if ring > RING_TOL:
            fails.append(("KB-RING-END", "wr - rd = %d on the last complete status line (%s): core 0 had not drained the wire at the end (more than two frames in flight)" % (ring, lastsnap["lbl"]), None))
    if S[-1].get("line"):
        tx = re.search(r" tx_stalls=(\d+) tx_max_fill=(\d+)", S[-1]["line"])
        if tx:
            info.append("INFORMATION: tx_stalls %s tx_max_fill %s on the last status line (DS-9.6)" % tx.groups())
    # ---- the step facts and premises
    fatal = any("FATAL" in l for l in L)
    gap, rat = R.status_defects(S)
    stat_inv = ("STATUS-GAP", "a status line is missing inside a segment (%s): a capture defect" % ", ".join(gap[:4])) if gap else \
        ("STATUS-RATIO", "ratio= is 0 or missing on %s, not the first line of its segment: a capture defect" % ", ".join(rat[:4])) if rat else None
    short_inv = ("BOOT-NOT-COMPLETED", "the log ends at T=%s s, before two minutes, without FATAL" % S[-1]["T"]) if (not fatal and S[-1]["T"] < 120) else None
    inv3 = []                   # (cause, why), in the order of (3)
    held_skip = {}              # FAIL cause -> the declared step that holds it (decision D3)
    if boot == 1:
        _boot1(L, S, lastsnap, ans, skip, rows, info, fails, inv3, held_skip, hk, facts, a, cp)
    else:
        _boot2(L, S, lastsnap, ans, skip, rows, info, fails, inv3, held_skip, hk, facts, a, rec)
    fails += [(c, w, None) for c, w in xfail]
    if xinv:
        inv3.insert(0, xinv)
    # ---- the held rows and the verdict (DS-11.2 (5))
    def held(c, w):
        if inv_drain and ((c, w) in drainable or (c == "DUMP" and w in S4._CUR["dump_drain"])):
            return "LOG-NOT-DRAINED"
        if inv_drop and c in ("RECV-RECORDS", "NOT-PRESENT"):
            return "RECV-DROPPED"
        if c in held_skip:
            return "SKIPPED-STEP %s" % held_skip[c]
        if facts.get("g_notrace") and c in ("PAD-NOT-ATTACHED", "PX-MOUNT"):
            return "step g not in the log (G3-3)"
        tr = facts.get("trunc")
        if short_inv and tr and ((c == "MENU-NO-CHOICE" and tr["menu_prefix"])
                                 or (c == "LED-NOT-ACK" and not tr["past_c"] and facts.get("led_not_reached"))
                                 or (c == "MENU-REFUSED" and tr["open_step"] and w.startswith("step %s: " % tr["open_step"]) and "NOT taken:" in w and "refused:" not in w)
                                 or (c in ("MENU-NOT-OPENED", "NO-REPORT") and tr["before_b"])
                                 or (c == "PTR-NO-REPORT" and tr["before_f"])
                                 or (c == "PAD-NO-CHANGE" and tr["before_g"])):
            return "BOOT-NOT-COMPLETED: the log ends before or within the step (decision D12, note 19.5 (3))"
        return None
    allf = [(c, w, None) for c, w in keep74] + [f for f in fails if f[2] not in deny]
    if facts.get("g_notrace"):                                   # decision D4 (G3-3): his q15, q16 no are not held; read in (2), ahead of the INVALID CPRO-NOT-REPLUGGED
        gaf = [x for x in facts.get("answer_fails", []) if x[0] in ("ANSWER-JOY-STACCO", "ANSWER-JOY-RICOLLEGO")]
        facts["answer_fails"] = [x for x in facts["answer_fails"] if x not in gaf]
        allf += [(c, w + " with step g not in the log (D4, G3-3): an unplug the Pi did not see", None) for c, w in gaf]
    live = []
    for c, w, _ in allf:
        h = held(c, w)
        if h:
            rows.append("NOT-JUDGED %s (%s): %s" % (c, h, w))
        else:
            live.append((c, w))
            rows.append("FAIL-ROW %s: %s" % (c, w))
    facts["fail_causes"] = {c for c, _ in live}
    if live:
        return R.verdict("FAIL", live[0][0], live[0][1]), rows, hk, info, facts
    for x in (inv_drain, inv_drop):
        if x:
            return R.verdict("INVALID", x[0], x[1]), rows, hk, info, facts
    for x in [stat_inv, short_inv, nc_inv] + inv3:
        if x:
            return R.verdict("INVALID", x[0], x[1]), rows, hk, info, facts
    if skip:
        return R.verdict("INVALID", "SKIPPED-STEP", "he declares step(s) %s not done: the boot is not a reading (his word); repeated once" % ",".join(sorted(skip))), rows, hk, info, facts
    for c, w in facts.get("answer_fails", []):
        return R.verdict("FAIL", c, w), rows, hk, info, facts
    return R.verdict("PASS"), rows, hk, info, facts


def _boot1(L, S, last, ans, skip, rows, info, fails, inv3, held_skip, hk, facts, a, cp):
    """boot 1, the pair: the menu, the choices, the resets, DF1, the LED, the joystick's unplug (DS-10.3, DS-10.4, DS-10.9)"""
    rew = [i for i, l in enumerate(L) if l.startswith(R.REWOUND)]
    opened = [i for i, l in enumerate(L) if l.startswith(MENU_OPEN)]
    rows.append("MENU opened %d time(s) (the sheet's F12: b, d, e, f)" % len(opened))
    r0 = [(i, REQ0.match(l).group(1).strip()) for i, l in enumerate(L) if REQ0.match(l)]
    r1 = [(i, REQ1.match(l).group(1).strip()) for i, l in enumerate(L) if REQ1.match(l)]
    want0 = [(s, n) for s, n in (("b", a["shell"]), ("e", a["wb"]), ("f", a["game"])) if s not in skip]
    want1 = [(s, n) for s, n in (("d", a["swap"]),) if s not in skip]
    rows.append("REQUESTS DF0 %d (%s); DF1 %d (%s); the sheet's DF0 %d, DF1 %d" % (len(r0), "; ".join(n for _, n in r0) or "none", len(r1), "; ".join(n for _, n in r1) or "none", len(want0), len(want1)))
    choice_fail = False
    if len(r0) < len(want0) or len(r1) < len(want1):
        choice_fail = True
        fails.append(("MENU-NO-CHOICE", "DF0 has %d request line(s) for the sheet's %d choice(s), DF1 %d for %d: a choice by Up/Down and Enter was not made (the USB keyboard in the menu: HP2)" % (
            len(r0), len(want0), len(r1), len(want1)), None))
    anchors = {}
    prev = -1
    for s, n in want0:
        hit = next((i for i, x in r0 if x == n and i > prev), None)
        if hit is None and not choice_fail:
            inv3.append(("WRONG-DISKETTE", "step %s's DF0 request names %r: none of the %d DF0 request(s) after the previous step's names it (%s): the operator's choice (2b, C3-5)" % (
                s, n, len(r0), "; ".join(x for _, x in r0))))
        if hit is not None:
            anchors[s] = (hit, n)
            prev = hit
    for s, n in want1:
        hit = next((i for i, x in r1 if x == n), None)
        if hit is None and not choice_fail:
            inv3.append(("WRONG-DISKETTE", "step %s's DF1 request names %r: the DF1 request(s) read %s: the operator's choice" % (s, n, "; ".join(x for _, x in r1))))
        elif hit is not None:
            anchors[s] = (hit, n)
    allreq = sorted([i for i, _ in r0] + [i for i, _ in r1])
    loads = [(i, R.LOADED.match(l)) for i, l in enumerate(L) if R.LOADED.match(l)]
    ins = [(i, R.INSERTED.match(l).group(1).strip()) for i, l in enumerate(L) if R.INSERTED.match(l)]
    order0 = [s for s, _ in want0 if s in anchors]
    reset_missing = []
    for k, s in enumerate(order0):
        ri, n = anchors[s]
        nxt = min([j for j in allreq if j > ri], default=len(L))
        nxt0 = anchors[order0[k + 1]][0] if k + 1 < len(order0) else len(L)
        ld = [m_ for i, m_ in loads if ri < i < nxt]
        ii = [(i, x) for i, x in ins if ri < i < nxt]
        ref = [l for l in L[ri + 1:nxt] if R.SWAP_REFUSED.match(l)]
        # decision D10 (blind_review_s3 MINOR-4): a DF0 swap refused, not loaded or not inserted is the swap NOT taken: FAIL MENU-REFUSED, as DS-10.9 reads DF1's ("FAIL MENU-REFUSED
        # (the swap NOT taken)"); DS-10.8, the closed INVALID list, does not name it (it names WRONG-DISKETTE, which stays INVALID)
        if ref and not ii:
            fails.append(("MENU-REFUSED", "step %s: DF0's swap of %s NOT taken, refused: %s (DS-10.9, DS-10.8: decision D10)" % (s, n, ref[0][:100]), None))
        elif not ld:
            fails.append(("MENU-REFUSED", "step %s: DF0's swap of %s NOT taken: the request is followed by no '[R0463] storage: loaded' line (DS-10.9, DS-10.8: decision D10)" % (s, n), None))
        elif ld[0].group(1) != n:
            inv3.append(("WRONG-DISKETTE", "step %s: the load line names %r, the sheet's diskette is %r" % (s, ld[0].group(1), n)))
        elif not ii or ii[-1][1] != n:
            fails.append(("MENU-REFUSED", "step %s: DF0's swap of %s NOT taken: no '[R0479] inserted: %s' follows the load (DS-10.9, DS-10.8: decision D10)" % (s, n, n), None))
        if not any(ri < r < nxt0 for r in rew):
            reset_missing.append((s, n, ri))
    if reset_missing:
        t = "; ".join("step %s (%s, request at log line %d)" % (s, n, ri + 1) for s, n, ri in reset_missing)
        if ans.get("q5") == NO:
            fails.append(("RESET-KEYS", "no 'MACHINE TIME REWOUND (reset)' after the request of %s, and his q5 no: Ctrl-Amiga-Amiga by the USB keyboard did not reset the guest" % t, None))
        else:
            inv3.append(("ORDER", "no reset after the request of %s, but his q5 si: a reset before the request, the operator's order (was R0574's NO-RESET-AFTER-SWAP)" % t))
    rows.append("RESETS %d REWOUND line(s); the choices anchored: %s" % (len(rew), ", ".join("%s=%s" % (s, anchors[s][1]) for s in sorted(anchors)) or "none"))
    if "d" in anchors:
        # decision D11 (blind_review_s3 MAJOR-2): DF1's swap lines judged as DS-10.9's expected column names them ("DF1's swap lines (R0529 eject/insert)"; DS-10.3: "for DF1's swap the R0529
        # eject/insert lines of R0572"): after step d's request and before the next request of either drive, `[R0529] df1 eject`, the load of the swap diskette and `[R0479] df1 inserted: <it>`
        # (R0572's real c3b capture's grammar, logs/r0572_c3b_f_wb13_df1.log:181-187). Absent with no refusal line: FAIL MENU-REFUSED, "the swap NOT taken" (DS-10.9's otherwise column)
        di0 = anchors["d"][0]
        dnx = min([j for j in allreq if j > di0], default=len(L))
        span = L[di0 + 1:dnx]
        have = {"eject": any(l.startswith("[R0529] df1 eject at field") for l in span),
                "load": any(l.startswith("[R0463] storage: loaded %s " % a["swap"]) for l in span),
                "insert": any(DF1_INS.match(l) and DF1_INS.match(l).group(1) == a["swap"] for l in span)}
        refused = any(X_REFUSED.search(l) or X_KEPT.search(l) for l in span)
        rows.append("DF1 swap of %s: %s" % (a["swap"], ", ".join("%s %s" % (k, "yes" if v else "NO") for k, v in have.items())))
        if not all(have.values()) and not refused:
            fails.append(("MENU-REFUSED", "step d: DF1's swap of %s NOT taken: the request '[R0479] df1 disk change requested: %s' is followed by no %s before the next request (DS-10.9's "
                          "row 'DF1's tab and the swap into DF1': FAIL MENU-REFUSED, the swap NOT taken; decision D11)" % (a["swap"], a["swap"], " / ".join(
                              {"eject": "'[R0529] df1 eject'", "load": "'[R0463] storage: loaded %s'" % a["swap"], "insert": "'[R0479] df1 inserted: %s'" % a["swap"]}[k]
                              for k, v in have.items() if not v)), None))
    # the skips that hold rows (decision D3)
    # (blind_review_s3 MINOR-1: per instance, not by row name. MENU-NO-CHOICE is never held: want0/want1 already count only the steps not declared skipped, so a skip of d does not
    # hide a DF0 failure at f. PAD-NOT-ATTACHED and PX-MOUNT are held for g only in the shape a missing re-plug makes (pd_mount 1: the cold mount alone; px_mount - px_unmount 0 or 1), and
    # LED-NOT-ACK for c only in the shape a skipped step c makes (led_ok 1, the mount's, no stall, no failure). DS-10.4's last line: a FAIL the skipped step does not make stands)
    if {"b", "d", "e", "f"} <= skip:
        held_skip["MENU-NOT-OPENED"] = "b,d,e,f"
    fl0 = [s_ for s_ in S if s_["full"]]
    if "g" in skip:
        if last is not None and last["pd"]["mount"] == 1:
            held_skip["PAD-NOT-ATTACHED"] = "g"
        if fl0 and fl0[-1]["px"]["mount"] - fl0[-1]["px"]["unmount"] in (0, 1):
            held_skip["PX-MOUNT"] = "g"
    led_nr = last is not None and last["kb"]["led_ok"] == 1 and last["kb"]["led_stall"] == 0 and last["kb"]["led_fail"] == 0
    facts["led_not_reached"] = led_nr          # the shape a step c not done makes (the mount's request alone, acknowledged): the skip of c and the short log hold only this (s3b MINOR-1)
    if "c" in skip and led_nr:
        held_skip["LED-NOT-ACK"] = "c"
    # the LED (decision D2)
    ack = False
    if last is not None:
        kb = last["kb"]
        ack = kb["led_ok"] >= 2 and kb["led_stall"] == 0 and kb["led_fail"] == 0
        rows.append("LED led=%d/%d/%d/%d (sent/ok/stall/fail): %s" % (kb["led_sent"], kb["led_ok"], kb["led_stall"], kb["led_fail"], "acknowledged" if ack else "NOT acknowledged"))
        if not ack:
            fails.append(("LED-NOT-ACK", "the Caps Lock LED requests are not acknowledged: led=%d/%d/%d/%d (decision D2: led_ok >= 2, no stall or failure)" % (
                kb["led_sent"], kb["led_ok"], kb["led_stall"], kb["led_fail"]), None))
    # the joystick's unplug (step g); decision D4 (G3-3): no trace of g at all holds the rows whose premise is g, as his declared skip would (D3)
    fl = [s for s in S if s["full"]]
    pdl = last["pd"] if last is not None else None
    pxl = fl[-1]["px"] if fl else None
    facts["g_notrace"] = bool("g" not in skip and len(cp) == 1 and pdl is not None and pdl["mount"] == 1 and pdl["unmount"] == 0 and not (last.get("dm_orphan") or 0)
                              and pxl is not None and pxl["mount"] == 1 and pxl["unmount"] == 0)
    if facts["g_notrace"]:
        rows.append("STEP-G not in the log (decision D4, G3-3): the Competition Pro enumerated once, pd_mount 1, pd_unmount 0, px_mount 1, px_unmount 0, dm_orphan 0: PAD-NOT-ATTACHED and "
                    "PX-MOUNT held, INVALID CPRO-NOT-REPLUGGED; his q15 and q16 are not held")
    if len(cp) < 2 and "g" not in skip:
        inv3.append(("CPRO-NOT-REPLUGGED", "the Competition Pro enumerated %d time(s): step g (unplug, replug in the lower BLUE socket) is not in the log" % len(cp)))
    # decision D12 (blind_review_s3 MAJOR-3): the shape a capture that ends early makes - the requests in the log are the sheet's first k choices in its order (b, d, e, f, the declared
    # skips left out) and nothing else; step c is passed once any request after step b's is in the log. read_boot holds MENU-NO-CHOICE and LED-NOT-ACK in that shape when the log is
    # shorter than DS-10.8's two minutes (INVALID BOOT-NOT-COMPLETED), as LOG-NOT-DRAINED holds the shapes it makes
    order = [x for x in ("b", "d", "e", "f") if x not in skip]
    got = [x for x in order if x in anchors]
    lastreq = max(allreq) if allreq else None
    lastk = next((x for x, (i_, _) in anchors.items() if i_ == lastreq), None)
    # (blind_review_s3b NIT-2: a hold only when the log ends BEFORE or WITHIN the step, never when it runs past it.) After the last request: the `menu opened` lines and the status lines.
    # No later F12: the log ended before the next step; one later F12 followed by fewer than two status lines: it ended within that step (the choice takes seconds); more: past it.
    after = (lastreq if lastreq is not None else -1)
    tail_menus = [i_ for i_ in opened if i_ > after]
    st_idx = [s_["i"] for s_ in S]
    within_next = len(tail_menus) == 0 or (len(tail_menus) == 1 and sum(1 for i_ in st_idx if i_ > tail_menus[0]) < 2)
    swap_open = lastreq is not None and not tail_menus and sum(1 for i_ in st_idx if i_ > lastreq) < 2
    reached = {x: (x in anchors) for x in ("b", "d", "e", "f")}
    later = lambda x: any(reached[y] for y in ("b", "d", "e", "f")[("b", "d", "e", "f").index(x):])
    facts["trunc"] = {"menu_prefix": got == order[:len(got)] and len(r0) + len(r1) == len(got) and within_next,
                      "past_c": len(r1) > 0 or len(r0) > 1,
                      "open_step": lastk if swap_open else None,   # the last request's swap, cut short by the log's end: "NOT taken" held (never a refusal line)
                      "before_b": not opened and not allreq,       # no F12 at all: MENU-NOT-OPENED and NO-REPORT (the keyboard not yet used) are the early end's
                      "before_f": not later("f"),                  # the mouse is moved at step e: PTR-NO-REPORT is the early end's until step f begins
                      "before_g": len(cp) < 2 and (last is None or last["pd"]["unmount"] == 0)}   # the pad plays at f and g: PAD-NO-CHANGE until step g
    # decision D9 (blind_review_s3 MAJOR-1): rule L needs RULEL_MIN windows before the first `menu opened`; R0574's short-log path computes no rule L at all
    rlrow = next((x for x in rows if x.startswith("RULE-L ")), None)
    m_rl = re.match(r"^RULE-L (\d+) windows", rlrow) if rlrow else None
    facts["rulel_n"] = int(m_rl.group(1)) if m_rl else None
    if m_rl is None:
        rows.append("RULE-L NOT COMPUTED: R0574's boot-1 path returned before rule L (its short-log path: the log ends before two minutes); rule L is not read, so the boot cannot PASS")
        inv3.insert(0, ("RULE-L-SHORT", "rule L was not computed (the log ends before R0574's rule-L reading): step a is not read; repeated once (decision D9)"))
    elif int(m_rl.group(1)) < RULEL_MIN:
        inv3.insert(0, ("RULE-L-SHORT", "rule L read on %s window(s) before the first 'menu opened', fewer than %d (20 s of the sheet's thirty untouched seconds): step a was not long enough; "
                        "repeated once (decision D9)" % (m_rl.group(1), RULEL_MIN)))
    # the [XD] information
    tw = next((l for l in L if " xd: twosel=" in l), None)
    info.append("INFORMATION: the drives' status field %s" % (re.search(r"xd: twosel=\d+ pbon_sel3=\d+", tw).group(0) if tw else "none"))
    # the precondition answers (DS-10.4): q6 and q13 INVALID only at the condition
    def in_order(s):
        if s not in anchors or ans.get("q3") != YES or ans.get("q5") != YES:
            return False
        ri, n = anchors[s]
        nxt = min([j for j in sorted([i for i, _ in anchors.values()]) if j > ri], default=len(L))
        return any(ri < i < nxt and m_.group(1) == n for i, m_ in loads) and any(ri < i < nxt and x == n for i, x in ins) and any(r > ri for r in rew)
    if ans.get("q6") == NO and in_order("b"):
        inv3.append(("NO-SHELL", "his q6 no with q3 and q5 si and the menu, the choice and the reset in order: the diskette or the order, the operator's"))
    if ans.get("q13") == NO and in_order("f"):
        inv3.append(("NO-GAME", "his q13 no with q3 and q5 si and the menu, the choice and the reset in order: the diskette or the order, the operator's"))
    # his FAIL answers (4)
    af = []
    for q, c in ((2, "ANSWER-DEMO"), (3, "MENU-KEYS"), (4, "ANSWER-DF1-TAB"), (5, "RESET-KEYS"), (7, "ANSWER-MAIUSCOLO"), (8, "ANSWER-LED"), (9, "ANSWER-DIR-DF1"),
                 (10, "ANSWER-DIREZIONI"), (11, "ANSWER-SINISTRO"), (12, "ANSWER-DESTRO"), (14, "ANSWER-JOYSTICK"), (15, "ANSWER-JOY-STACCO"), (16, "ANSWER-JOY-RICOLLEGO")):
        if ans.get("q%d" % q) == NO:
            if q == 8 and ack:
                info.append("INFORMATION: his q8 no with the LED requests acknowledged by the keyboard (R-USB-KBD-LEDDEV, as R0573's table): information, not a FAIL")
                continue
            af.append((c, "his q%d '%s' = no" % (q, QUESTIONS_F[q])))
    facts["answer_fails"] = af
    # the hypotheses
    rl_bad = any(x.startswith("FAIL-ROW RULE-L") for x in rows)
    rlw = next((x for x in rows if x.startswith("RULE-L ")), "RULE-L -")
    hk["HP1"] = ("REFUTED", rlw) if rl_bad else ("CONFIRMED", rlw) if " 0 violated" in rlw and (facts.get("rulel_n") or 0) >= RULEL_MIN else ("NOT-REACHED", rlw)
    facts["menu"] = {"opened": len(opened), "anchors": dict(anchors), "reset_missing": reset_missing, "choice_fail": choice_fail}
    facts["cp_enums"] = len(cp)
    facts["led_ack"] = ack


def _boot2(L, S, last, ans, skip, rows, info, fails, inv3, held_skip, hk, facts, a, rec):
    """boot 2, H+U: U-IDLE, MOUNT-RECORD, the Oracle with its phase split and coverage (DS-5.12, DS-5.13, DS-10.5, DS-10.6, DS-10.9)"""
    br = bi_record(L)
    facts["br"] = br
    rows.append("RECORD %d [BI] line(s) (%d user-kind, %d idle), %d [BK]" % (len(br["recs"]), len(br["users"]), len(br["recs"]) - len(br["users"]), len(br["bks"])))
    ml = lambda x: ("field %d" % x["field"]) if x else "ABSENT"
    rows.append("MOUNT LINES (first occurrences): key status 1 %s; pad status 3 %s; pad status 1 %s; the first `mouse btn` %s" % (ml(br["mk"]), ml(br["mp3"]), ml(br["mp1"]), ml(br["mbtn"])))
    fu = br["fu"]
    rows.append("PHASES Q from field 0 to %s; T %s; M %s; J %s; the quiet length %s fields (from the latest mount line's first occurrence, field %s; >= %d)" % (
        fu["field"] if fu else "-", br["phases"]["T"], br["phases"]["M"], br["phases"]["J"], br["quiet"], br["latest"], QUIET_MIN))
    if br["latest"] is not None and fu is not None and br["quiet"] and br["quiet"] > 0:
        secs = br["quiet"] / 50.0
        nfl = sum(1 for r in br["recs"] if br["latest"] <= r["field"] < fu["field"] and r["body"] == "mouse btn 0")
        nrp = sum(1 for r in br["recs"] if br["latest"] <= r["field"] < fu["field"] and r["body"] == "pad status 1" and r is not br["mp1"])
        info.append("INFORMATION: in Q (%.0f s at 50 fields a second) the floor `mouse btn 0` %d lines (%.1f a second), the repeat `pad status 1` %d lines (%.2f a second)" % (secs, nfl, nfl / secs, nrp, nrp / secs))
    # MOUNT-RECORD (B-1; 2a, C2-1)
    kb, pt, pd = (last["kb"], last["pt"], last["pd"]) if last is not None else (None, None, None)
    gaps = S[-1].get("kbd_seq_gaps")
    inref = R.tok(S[-1]["line"], "in_refused")
    mr = []
    fuf = fu["field"] if fu else 10 ** 12
    if kb is not None and kb["mount"] >= 1 and (br["mk"] is None or br["mk"]["field"] >= fuf):
        mr.append("the keyboard mounted (kb_mount %d) and no `key status 1` before the first user-kind line" % kb["mount"])
    if pd is not None and pd["mount"] >= 1 and (br["mp3"] is None or br["mp3"]["field"] >= fuf):
        mr.append("the Competition Pro mounted (pd_mount %d) and no `pad status 3` before the first user-kind line" % pd["mount"])
    if pt is not None and pt["mount"] >= 1 and (br["mp1"] is None or br["mp1"]["field"] >= fuf or (br["mbtn"] is not None and br["mbtn"]["i"] < br["mp1"]["i"])):
        mr.append("the mouse mounted (pt_mount %d) and no `pad status 1` before the first `mouse btn` line" % pt["mount"])
    if mr:
        fails.append(("MOUNT-RECORD", "%s: the record lacks an event the wire carried (kbd_seq_gaps %s, in_refused %s on the last status line: a bridge gap or a refused push would put a `mouse btn 0` first)"
                      % ("; ".join(mr), gaps, inref), None))
    if br["mk"] and sum(1 for r in br["recs"] if r["body"] == "key status 1") > 1:
        info.append("INFORMATION: more than one `key status 1` (a re-enumeration of the keyboard)")
    if br["mp3"] and sum(1 for r in br["recs"] if r["body"] == "pad status 3") > 1:
        info.append("INFORMATION: more than one `pad status 3` (a re-enumeration of the Competition Pro)")
    # U-IDLE (DS-5.12's preconditions)
    ui = []
    if not rec["hubs"]:
        ui.append("no hub record")
    devs_, ifs_, _ = S4.slot_index(L)                  # the if records follow their dev record on the board (usb_enum.c: dev, then if): read by slot, not by R0574's pending list
    icls = {x[1][0] for v_ in ifs_.values() for x in v_}
    roles = {"keyboard": (3, 1, 1) in icls, "mouse": (3, 1, 2) in icls, "pad": any(x[1] == (0x0079, 0x181c) for v_ in devs_.values() for x in v_)}
    for k_, ok in roles.items():
        if not ok:
            ui.append("the %s was not enumerated (no dev record)" % k_)
    if not (br["mk"] or (kb and kb["mount"])) or not (br["mp1"] or (pt and pt["mount"])) or not (br["mp3"] or (pd and pd["mount"])):
        ui.append("a mount line is absent and its device's counters show no mount")
    snaps = [s for s in S if s["snap"]]
    if len(snaps) >= 2:
        f0, f1 = snaps[0], snaps[-1]
        if f1["pd"]["rep"] <= f0["pd"]["rep"]:
            ui.append("pd_rep did not move (%d -> %d)" % (f0["pd"]["rep"], f1["pd"]["rep"]))
        if f1["pt"]["floor"] <= f0["pt"]["floor"]:
            ui.append("pt_floor did not move (%d -> %d)" % (f0["pt"]["floor"], f1["pt"]["floor"]))
        if f1["kb"]["fr"] < 1:
            ui.append("kb_fr 0 (the keyboard's mount frame never sent)")
        if ((f1["kb"]["wr"] - f1["kb"]["rd"]) & M32) > RING_TOL:
            ui.append("wr != rd at the end")
    else:
        ui.append("fewer than two status lines with the kb/pt/pd snapshot")
    if ui:
        inv3.append(("U-IDLE", "core 3 was not live as the Oracle reading needs (a PASS with core 3 idle proves nothing about HK10): " + "; ".join(ui)))
    facts["uidle"] = ui
    # THE ORACLE (DS-5.13)
    cm = read_cmp(a["hcmp"])
    kind, cause, why = oracle_row(cm, br)
    # decision D16 (blind_review_s3 N2): board_compare.sh's output names neither the capture's path nor its hash (only the banner's id, checked by the tool itself), so the reader
    # cannot check that the .cmp.out belongs to this capture; it says so, with the capture's [BH] count beside the n compared (information, no new requirement on the tool)
    nbh = sum(1 for l in L if l.startswith("[BH] "))
    info.append("INFORMATION: the .cmp.out names no capture (no path, no hash): nothing in it can be checked against the capture given; its n %s, the capture's [BH] lines %d (decision D16)"
                % (cm["pass_n"] if cm["pass_n"] is not None else "-", nbh))
    facts["oracle"] = (kind, cause, why)
    rows.append("ORACLE %s%s: %s" % (kind, (" " + cause) if cause else "", why))
    for l in cm["lines"]:
        if l.startswith(("cut tail", "BF:", "PASS over", "FAIL at", "DAMAGED at", "REFUSED", "EXIT ")):
            rows.append("  cmp: " + l[:200])
    if kind == "FAIL":
        fails.append((cause, why, None))
    elif kind == "INVALID":
        inv3.append((cause, why))
    # the answers (DS-10.6; 2b, N3-3, N3-4)
    if ans.get("h3") == NO:
        inv3.append(("NO-SHELL", "his h3 no: the Shell with its prompt did not appear (the diskette or the order)"))
    if ans.get("h2") == NO:
        inv3.append(("QUIET-NOT-WAITED", "his h2 no: he did not wait at least one minute untouched after the prompt (phase Q)"))
    if ans.get("h7") == NO:
        inv3.append(("PAD-NOT-MOVED", "his h7 no: the joystick step d was not done as asked (R0574's a12; PAD-NO-CHANGE is not read)"))
    if ans.get("h8") == NO:
        inv3.append(("WAIT-NOT-DONE", "his h8 no: he did not wait two minutes untouched before power-off (the drain; LOG-NOT-DRAINED's reason)"))
    if "c" in skip:
        inv3.append(("MOUSE-NOT-MOVED", "his declared skip of step c (R0574's a11; PTR-NO-REPORT is not read)"))
    if "b" in skip:
        held_skip["NO-REPORT"] = "b"
    if "d" in skip:
        held_skip["PAD-NO-CHANGE"] = "d"
    af = []
    for h, c in ((4, "ANSWER-RIGHE"), (5, "ANSWER-MAIUSCOLO"), (6, "ANSWER-DIREZIONI")):
        if ans.get("h%d" % h) == NO:
            af.append((c, "his h%d '%s' = no" % (h, QUESTIONS_H[h])))
    facts["answer_fails"] = af


def hypotheses(res, ans):
    """HP1-HP8 (SPEC 13) over both boots"""
    hk = {}
    b1, b2 = res.get(1), res.get(2)
    f1 = b1[4] if b1 else {}
    f2 = b2[4] if b2 else {}
    hk["HP1"] = (b1[2].get("HP1") if b1 else None) or ("NOT-REACHED", "boot 1 not read")
    fc1 = f1.get("fail_causes", set())
    m = f1.get("menu")
    if b1 and (fc1 & {"MENU-NOT-OPENED", "MENU-NO-CHOICE", "RESET-KEYS"} or ans.get("q3") == NO or ans.get("q5") == NO):
        hk["HP2"] = ("REFUTED", "MENU-NOT-OPENED, MENU-KEYS, MENU-NO-CHOICE or RESET-KEYS (%s)" % ", ".join(sorted((fc1 & {"MENU-NOT-OPENED", "MENU-NO-CHOICE", "RESET-KEYS"})
                                                                                                    | ({"MENU-KEYS"} if ans.get("q3") == NO else set()) | ({"RESET-KEYS"} if ans.get("q5") == NO else set()))))
    elif m and m["opened"] >= 1 and {"b", "d", "e", "f"} <= set(m["anchors"]) and not m["reset_missing"] and ans.get("q3") == YES and ans.get("q5") == YES:
        hk["HP2"] = ("CONFIRMED", "the menu opened %d times; the four choices by their request lines; a reset after each DF0 choice; q3, q5 si" % m["opened"])
    else:
        hk["HP2"] = ("NOT-REACHED", "boot 1 not read through its menu steps")
    o = f2.get("oracle")
    if o is None:
        hk["HP3"] = hk["HP4"] = ("NOT-REACHED", "boot 2 not read")
    elif o[0] == "PASS":
        hk["HP3"] = ("CONFIRMED", "HK10: " + o[2][:160]); hk["HP4"] = ("CONFIRMED", "every user-kind [BI] line through the wire replayed to the same fields")
    elif o[1] == "PERTURBED":
        hk["HP3"] = ("REFUTED", "FAIL PERTURBED (phase Q)"); hk["HP4"] = ("NOT-REACHED", "HP3 refuted first (DS-5.13)")
    elif o[1] == "AFTER-INPUT":
        hk["HP3"] = ("NOT-CONFIRMED", "FAIL AFTER-INPUT: three causes not separated (DS-5.11)"); hk["HP4"] = ("NOT-CONFIRMED", "FAIL AFTER-INPUT")
    else:
        hk["HP3"] = hk["HP4"] = ("NOT-REACHED", "%s %s" % (o[0], o[1]))
    if b2 and "uidle" in f2:                     # blind_review_s3 MINOR-2: a boot 2 returned before U-IDLE (REBOOTED, CAPTURE-LATE, WRONG-IMAGE, no status line) was not read
        hk["HP5"] = ("CONFIRMED", "boot start=1, the hub and three devices enumerated, the three mount lines, the counters moving") if not f2.get("uidle") and "MOUNT-RECORD" not in f2.get("fail_causes", set()) \
            else ("REFUTED", "; ".join(f2.get("uidle") or ["MOUNT-RECORD"]))
    else:
        hk["HP5"] = ("NOT-REACHED", "boot 2 not read%s" % (" (%s %s)" % (b2[0]["st"], b2[0]["cause"]) if b2 else ""))
    if b1 and f1.get("g_notrace"):
        hk["HP6"] = ("NOT-REACHED", "step g not in the log (G3-3): the Competition Pro enumerated once, never unplugged in the log")
    elif b1:
        ok = f1.get("cp_enums", 0) >= 2 and ans.get("q15") == YES and ans.get("q16") == YES and not (fc1 & {"ORPHAN", "PAD-NOT-ATTACHED", "PX-MOUNT"})
        hk["HP6"] = ("CONFIRMED", "the Competition Pro enumerated %d times (step g), q15 and q16 si, dm_orphan 0" % f1["cp_enums"]) if ok else \
            ("REFUTED", "q15 or q16 no, or an orphan / attach row") if (ans.get("q15") == NO or ans.get("q16") == NO or fc1 & {"ORPHAN", "PAD-NOT-ATTACHED", "PX-MOUNT"}) else ("NOT-REACHED", "step g not read")
    else:
        hk["HP6"] = ("NOT-REACHED", "boot 1 not read")
    rl = [b for b in (b1, b2) if b]
    if any(f[4].get("fail_causes", set()) & {"RECV-LINE", "RECV-IDENTITY"} for f in rl):
        hk["HP7"] = ("REFUTED", "RECV-LINE or RECV-IDENTITY")
    elif rl and all(any(r.startswith("PADCLS ") and "notjoy" in r for r in f[1]) for f in rl):
        hk["HP7"] = ("CONFIRMED", "the receiver's two interfaces `notjoy` as fixed before the sitting, on %d boot(s)" % len(rl))
    else:
        hk["HP7"] = ("NOT-REACHED", "no receiver PADCLS record read")
    infos = []
    for b in rl:
        infos += [x for x in b[3] if x.startswith(("INFORMATION: px_prj", "INFORMATION: the drives", "INFORMATION: tx_stalls"))]
    hk["HP8"] = ("INFORMATION", " | ".join(x[len("INFORMATION: "):] for x in infos)[:400] or "-")
    return hk


TABLE = """THE VERDICT TABLES (decided before the sitting: specs/usb_default_switch.md DS-10.9 and DS-5.13; docs/gate3/run_sheet.txt):
  boot 1: rule L on at least 4 windows (20 s) before the first 'menu opened' ............................ else INVALID RULE-L-SHORT (D9; none computed: the same)
  boot 1: rule L to the first 'menu opened' (lead_min_us >= -5,000 us, ratio 100, throttled 0) ......... else FAIL RULE-L
  boot 1: a 'menu opened' line for the sheet's F12 and q3 si ......................................... else FAIL MENU-NOT-OPENED (no line at all) / FAIL MENU-KEYS (q3 no)
  boot 1: the choices COUNT-BASED PER DRIVE (DF0 3: b, e, f; DF1 1: d) ................................ fewer: FAIL MENU-NO-CHOICE; all there but a step's name absent: INVALID WRONG-DISKETTE
  boot 1: a reset after each DF0 choice and q5 si ..................................................... else FAIL RESET-KEYS (q5 no) / INVALID ORDER (q5 si)
  boot 1: DF1's tab and swap (q4, q9; after step d's request: df1 eject, load, df1 inserted) ........... else FAIL MENU-REFUSED (refused or NOT taken: D11) / FAIL (q4 or q9 no)
  boot 1: each DF0 choice's swap (load and inserted of its diskette) .................................... else FAIL MENU-REFUSED (D10) / INVALID WRONG-DISKETTE (another diskette loaded)
  both: IP*, IPX* on every complete status line; TORN at most 10 %, never 3 in a row, never the last ..... else FAIL (TORN-DENSE)
  both: the receiver's two interfaces notjoy (RECV_LINE); px_walk = the LEN records (2) ................. else FAIL RECV-LINE / PX-WALK
  both: the Competition Pro rd=named, no vid 0x0738, pd_map 1, pd_rep, pd_chg > 0, pd_lost 0, px_mount - px_unmount 1 ... else FAIL
  both: the keyboard kb_present, wr = rd at the end (two frames in flight: D1), kb_drop 0, kbd_seq_gaps 0; boot 1 the LED acknowledged ... else FAIL
  both: stk <= 4,096, no DEAD, no FATAL; boot 1 no WARNING flip-mbox, no KEPT warning ..................... else FAIL
  boot 1: the joystick's unplug and replug (two enumerations) ........................................ else INVALID CPRO-NOT-REPLUGGED (no trace of g: its rows held; q15/q16 no a FAIL; a partial trace FAIL: D4, G3-3)
  both: after the last [USBH] ring record (epst aside) two status lines with no ring record between ........ else INVALID LOG-NOT-DRAINED
  boot 2: U-IDLE (boot start=1, the hub and three devices, the three mount lines, the counters moving) .... else INVALID U-IDLE (unless a FAIL first)
  boot 2: MOUNT-RECORD (the FIRST key status 1, pad status 3, pad status 1 before the first user-kind line; pad status 1 before the first mouse btn) ... else FAIL MOUNT-RECORD
  boot 2: THE ORACLE: PASS with the coverage (every user-kind line compared; quiet >= 2,500 fields; >= 20 keys, 10 pointing, 2 joystick; no [BK] before the last user line; BF line)
          ... HK10 CONFIRMED; FAIL below the first user line: FAIL PERTURBED; at or above it: FAIL AFTER-INPUT; no EXIT line: FAIL; DAMAGED: PASS if the part compared is covered, else
          INVALID ORACLE-DAMAGED ([BF] damage above the last user line covers: D15); REFUSED: INVALID ORACLE-REFUSED; PASS without the coverage: INVALID ORACLE-COVERAGE;
          'NOT ADMISSIBLE (dirty build)': INVALID ORACLE-NOT-ADMISSIBLE (D14); the host run's own shortfall: FAIL ORACLE-HOST-SHORT, no phase, HK10 not read (D13)
  both: a log shorter than two minutes without FATAL ....................................................... INVALID BOOT-NOT-COMPLETED; the FAILs the early end makes NOT-JUDGED, by shape (D12);
          on boot 1 every R0574 row is computed and its other FAILs come first (D17, note 19.5 (3))
  his answers: all si (q8 no with the LED acknowledged is information) ................................ q1, h1, h2, h3, h7, h8 no: INVALID; q6, q13 no INVALID only at DS-10.4's condition; any other no: FAIL
  S3 VERDICT PASS = both boots PASS; FAIL = either boot FAIL (the shipped image is NOT switched; a corrective release); INVALID = repeat that boot ONCE (a second INVALID goes to him)"""


def run(paths, a, out=print):
    res = {}
    for b in (1, 2):
        v, rows, hk, info, facts = read_boot(paths[b], b, a)
        res[b] = (v, rows, hk, info, facts)
        out("BOOT %d (%s, %s)" % (b, NAME[b], os.path.basename(paths[b])))
        for r in rows:
            out("  " + r)
        for i in info:
            out("  " + i)
        out("BOOT %d %s%s" % (b, v["st"], "" if v["st"] == "PASS" else " (%s: %s)" % (v["cause"], v["why"])))
    hk = hypotheses(res, a.get("ans", {}))
    out("HYPOTHESES (SPEC 13)")
    for k in ["HP%d" % n for n in range(1, 9)]:
        s, w = hk.get(k, ("NOT-REACHED", "-"))
        out("  %s %-13s %s" % (k, s, w))
    sts = [res[b][0]["st"] for b in (1, 2)]
    overall = "FAIL" if "FAIL" in sts else "INVALID" if "INVALID" in sts else "PASS"
    out("S3 VERDICT %s" % overall)
    return overall, {"PASS": 0, "FAIL": 1, "INVALID": 3}[overall], res


def questions_text():
    """the sentences of his answers, as the plan and the run sheet print them (T-QTEXT compares them)"""
    out = ["HIS ANSWERS, each si or no (no question accepts na), boot 1 (--q1..--q16):"]
    out += ['  q%-2d "%s"' % (n, s) for n, s in QUESTIONS_F.items()]
    out += ["boot 2 (--h1..--h8):"] + ['  h%d  "%s"' % (n, s) for n, s in QUESTIONS_H.items()]
    return "\n".join(out)


def qtext_check(plan_path, sheet_path):
    """T-QTEXT (DS-11.2 (6), AT-5): the sentences of q1-q16 and h1-h8 are the same in this reader, in the plan and in the run sheet, each once, all in the positive form -> list of defects"""
    bad = []
    for nm, d in (("q", QUESTIONS_F), ("h", QUESTIONS_H)):
        for n, t in d.items():
            if NEGATIVE.search(t):
                bad.append("%s%d in the reader is in a negative form: %r" % (nm, n, t))
    for label, p in (("plan", plan_path), ("run sheet", sheet_path)):
        try:
            txt = open(p, encoding="utf-8").read()
        except OSError as e:
            bad.append("%s: %s" % (label, e)); continue
        for nm, d in (("q", QUESTIONS_F), ("h", QUESTIONS_H)):
            found = {}
            for m in re.finditer(r'^\s*%s(\d+)\s+"([^"]*)"' % nm, txt, re.M):
                found.setdefault(int(m.group(1)), []).append(m.group(2))
            for n, t in d.items():
                got = found.get(n, [])
                if len(got) != 1:
                    bad.append("%s: %s%d appears %d times as a quoted question (want 1)" % (label, nm, n, len(got)))
                elif got[0] != t:
                    bad.append("%s: %s%d reads %r, the reader %r" % (label, nm, n, got[0], t))
                elif NEGATIVE.search(got[0]):
                    bad.append("%s: %s%d is in a negative form" % (label, nm, n))
            for n in found:
                if n not in d:
                    bad.append("%s: %s%d is not a question of the reader" % (label, nm, n))
    return bad


def main(argv):
    if argv[:1] == ["--selftest"]:
        print(questions_text())
        sys.path.insert(0, HERE)
        import inject_s3
        return inject_s3.main(["--quick"])
    if argv[:1] == ["--table"]:
        print(table_text()); print(TABLE); return 0
    if argv[:1] == ["--qtext"]:
        rel = os.path.join(ROOT, "releases/R0577_USB_Default_Switch/docs")
        bad = qtext_check(os.path.join(rel, "gate1/sitting_plan.txt"), os.path.join(rel, "gate3/run_sheet.txt"))
        for b in bad:
            print("  [FAIL] T-QTEXT " + b)
        print("T-QTEXT: %s (%d sentences: q1-q16, h1-h8, compared in the reader, the plan and the run sheet; the positive form)" % ("PASS" if not bad else "FAIL", len(QUESTIONS_F) + len(QUESTIONS_H)))
        return 1 if bad else 0
    import argparse

    class P(argparse.ArgumentParser):
        def error(self, m):
            sys.stderr.write("usage error: %s\n" % m)
            sys.exit(4)
    ap = P(description="R0577's reader of the sitting S3 (two boots)", epilog=questions_text(), formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("--f", required=True); ap.add_argument("--h", required=True); ap.add_argument("--hcmp", required=True)
    ap.add_argument("--df0-f", required=True); ap.add_argument("--shell-disk", required=True); ap.add_argument("--wb-disk", required=True); ap.add_argument("--game-disk", required=True)
    ap.add_argument("--df1-disk", required=True); ap.add_argument("--swap-disk", required=True); ap.add_argument("--df1-fnv")
    ap.add_argument("--skipped-f", default=""); ap.add_argument("--skipped-h", default="")
    for k in ("img-f", "cfg-f", "img-h", "cfg-h"):
        ap.add_argument("--" + k)
    for n in QUESTIONS_F:
        ap.add_argument("--q%d" % n)
    for n in QUESTIONS_H:
        ap.add_argument("--h%d" % n)
    ns = ap.parse_args(argv)
    ans = {"q%d" % n: norm(getattr(ns, "q%d" % n)) for n in QUESTIONS_F}
    ans.update({"h%d" % n: norm(getattr(ns, "h%d" % n)) for n in QUESTIONS_H})
    e = check_answers(ans)
    sk = {1: set(ns.skipped_f.replace(",", "").replace(" ", "")), 2: set(ns.skipped_h.replace(",", "").replace(" ", ""))}
    for b in (1, 2):
        if not sk[b] <= set(STEPS[b]):
            e.append("--skipped-%s names step(s) %s, the sheet's steps are %s" % ("f" if b == 1 else "h", ",".join(sorted(sk[b] - set(STEPS[b]))), ",".join(STEPS[b])))
    if e:
        ap.error("; ".join(e))
    if not os.path.isfile(ns.hcmp):
        print("UNREADABLE: %s: no such file (the Oracle's output, tools/board_compare_exit.sh)" % ns.hcmp)
        return 2
    a = {"df0_f": ns.df0_f, "shell": ns.shell_disk, "wb": ns.wb_disk, "game": ns.game_disk, "df1": ns.df1_disk, "swap": ns.swap_disk, "df1_fnv": ns.df1_fnv, "hcmp": ns.hcmp,
         "ans": ans, "skip": sk, "files": {1: {"img": ns.img_f, "cfg": ns.cfg_f}, 2: {"img": ns.img_h, "cfg": ns.cfg_h}}}
    try:
        _, code, _ = run({1: ns.f, 2: ns.h}, a)
    except Unreadable as e:
        print("UNREADABLE: %s" % e)
        return 2
    print(table_text())
    print(TABLE)
    return code


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
