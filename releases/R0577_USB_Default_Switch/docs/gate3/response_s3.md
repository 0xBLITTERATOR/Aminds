# R0577 Gate 3: dispositions of the blind review of the reader and the run sheet (2026-12-02)

Review: `docs/gate3/blind_review_s3.md` (Opus, blind; committed as written, `94ba2b19`): PASS WITH CONDITIONS, no blocker, three MAJOR, six MINOR, four NITs, and one closing remark on the D4 / G3-3 texts.
The coordinator's instructions of 2026-12-02 set the dispositions below. Where an instruction and the ratified spec (`specs/usb_default_switch.md` revision 2b) differ, the spec was followed and the difference is stated (section "Where the spec was followed over the instruction").
Model: Opus 5.5 (claude-opus-5-5), the Gate 3 reader's author. No subagent ran.

## The order of the work, and the commits

| commit | what |
|---|---|
| `94ba2b19` | the review, alone, as written |
| `3d9eb74b` | THE TESTS FIRST: `inject_s3.py`'s new rows (the reviewer's probes `adv2.py`..`adv6.py` as inputs), the full-reading (CLI) rows, the run sheet's checks; the good boot 1's step b moved to 20.5 s. On the reader before its fixes: 279 injections, 34 WRONG, the five full readings CRASH (`docs/gate3/base_fail/blind_review_s3_reader_before.txt`) |
| `21aac782` | THE FIXES: `read_s3.py` (D9-D16, the crash, MINOR-1, MINOR-2), the run sheet, `docs/gate3/come_leggo_proof.txt`, `docs/gate3/s3_injections.txt` regenerated, two test declarations that the fixes' new row text and D10 change (below) |
| (next) | this file and `gate3_record.txt` |

Two test-side changes were made AFTER the fixes, and are not tests written first: G1's expected row text (the DF1 swap row now prints `eject yes, load yes, insert yes` instead of `inserted`), and two R0574 re-run overrides (R0574's "the Workbench swap was refused" and "no 'inserted' line after the game's load", declared INVALID SWAP-* by R0574, now FAIL MENU-REFUSED by D10). Neither weakens an expectation: each reads the new decision.

## Dispositions

| # | finding | disposition | spec clause | test (first WRONG on the old reader) |
|---|---|---|---|---|
| 0 | THE CRASH (mine, reported at G3-3): `hypotheses()` applied `|` to the list from `sorted(...)`; every boot 1 with q3 or q5 "no", MENU-NOT-OPENED, MENU-NO-CHOICE or RESET-KEYS ended in a TypeError, no verdict | FIXED (the parenthesis). The full reading (`read_s3.main`) is now tested for each of the five, and once per verdict class (PASS, FAIL, INVALID; from boot 1 and from boot 2); a crash after `read_boot` is a WRONG row, never the end of the run | DS-11.2 (5) (a verdict for every reading) | E2E rows: the five CRASHED on the old reader |
| MAJOR-1 | rule L read on 0 windows reads PASS | FIXED: decision D9, `RULEL_MIN = 4` windows before the first `menu opened`; fewer, or rule L not computed at all, is INVALID RULE-L-SHORT (step a not long enough), never PASS, never FAIL; HP1 NOT-REACHED. CALIBRATION from the real logs, read in place: the two sittings whose step a said "una trentina di secondi" read 9 windows (r0574_s3b_f, t 5..45 s) and 14 (r0576_s4_f, t 5..70 s); the sheet now says "ASPETTA ALMENO TRENTA SECONDI (guarda l'orologio)", which gives at least six; four (20 s) is the floor the coordinator set, and leaves ten seconds for a clock started late. The good synthetic boot 1 now opens the menu at 20.5 s (four windows) | DS-10.9 row 1 ("in EVERY window"), DS-10.3 (a). DS-10.8 is a closed INVALID list and does not name RULE-L-SHORT: the coordinator's decision, which needs a dated note in the spec (the coordinator's to place) | MAJOR-1 rows (0 windows, 0 windows with a late violation, 3 windows) |
| MAJOR-2 | DF1's swap lines never judged | FIXED: decision D11. After step d's request and before the next request: `[R0529] df1 eject`, `[R0463] storage: loaded prova_r0572.adf`, `[R0479] df1 inserted: prova_r0572.adf` (R0572's real c3b grammar, `logs/r0572_c3b_f_wb13_df1.log:181-187`). One absent with no refusal line is FAIL MENU-REFUSED, "the swap NOT taken" | DS-10.9 row "DF1's tab and the swap into DF1" (expected: "DF1's swap lines (R0529 eject/insert)"; otherwise: "FAIL MENU-REFUSED (the swap NOT taken)"), DS-10.3 | MAJOR-2 rows (no swap lines; no insert; no eject) |
| MAJOR-3 | a capture that ends early on a healthy board reads FAIL MENU-NO-CHOICE; R0574's short path leaves rule L uncomputed | FIXED within the spec's bound: decision D12. Under two minutes without FATAL the boot is INVALID BOOT-NOT-COMPLETED and the FAILs the early end makes are held NOT-JUDGED in that shape only (MENU-NO-CHOICE when the requests present are the sheet's first k choices in order; LED-NOT-ACK when no request after step b's is in the log; MENU-REFUSED "NOT taken" of the last request's swap). Any other FAIL stands (a missing step e with step f present is FAIL). Rule L never silently uncomputed: no RULE-L row is INVALID RULE-L-SHORT with "RULE-L NOT COMPUTED" printed (D9) | DS-10.8 ("a boot shorter than two minutes without a FATAL"), DS-10.7 | MAJOR-3 rows |
| MINOR-1 | D3 holds by row name | FIXED: per instance. MENU-NO-CHOICE is never held (the counts already leave the declared steps out); g holds PAD-NOT-ATTACHED only at pd_mount 1 and PX-MOUNT only at px_mount - px_unmount 0 or 1; c holds LED-NOT-ACK only at led_ok 1 with no stall or failure | DS-10.4's last line | MINOR-1 rows (adv6 C1, adv5 C2, a failed LED request with c declared) |
| MINOR-2 | HP5 CONFIRMED for a boot 2 never read | FIXED: CONFIRMED only when boot 2 reached U-IDLE; otherwise NOT-REACHED with the boot's verdict | spec section 13 (HP5) | MINOR-2 rows (REBOOTED, WRONG-IMAGE) |
| MINOR-3 | a [BF] transport damage after the last user line reads INVALID | FIXED as DS-5.13 says: decision D15. "DAMAGED at [BF] v ... k compared equal" meets (vi) when v is above the last user-kind field; below it, INVALID ORACLE-DAMAGED. The text now says "[BF] v", not "field v" | DS-5.13 DAMAGED ("If the n compared before it satisfies PASS's coverage the part compared PASSES") | MINOR-3 row (adv4 B1) |
| MINOR-4 | a DF0 menu swap refused or not inserted can never FAIL | FIXED: decision D10, FAIL MENU-REFUSED (refused, not loaded, not inserted), as DF1's. A load of another diskette stays INVALID WRONG-DISKETTE | DS-10.8 does not list it as INVALID (it lists WRONG-DISKETTE); DS-10.9's DF1 row | MINOR-4 rows (adv2 A4, A5; the old SWAP-NOT-LOADED row re-declared) |
| MINOR-5 | the sheet's command block is not runnable as pasted | FIXED: the block sits between `----- INIZIO DEL BLOCCO DA INCOLLARE IN BASH -----` and `----- FINE DEL BLOCCO -----`; comments on their own `#` lines; `SHELLADF`, `DF1ADF` (no `SHELL=`); the reader and `tools/board_compare_exit.sh` by the worktree's absolute path; the logs by `/home/francesco/projects/Aminds/logs/...`; the answers in one `RISPOSTE=` line and the skips in `SALTATI_F` / `SALTATI_H`; the reader's exit printed. PROOF: `docs/gate3/come_leggo_proof.txt` - the block pasted byte for byte into `env -i ... bash --noprofile --norc`, with ONLY the logs, the two diskettes and the image folder substituted by a scratch copy of synthetic files: bash exit 0, the compare ran with `$HOST` set (the refusal names the exporter's id ece978b0), the reader printed both boots, every HP line and `S3 VERDICT INVALID`, exit 3 (the synthetic capture's build id is refused by the real exporter, as it must be; boot 1 PASS) | - | SHEET row (bash -n, no SHELL=, absolute paths) |
| MINOR-6 | the host-side shortfalls are placed by field and blamed on core 3 | FIXED, BY THE SPEC: decision D13, FAIL ORACLE-HOST-SHORT, no phase, HK10 NOT READ (core 3 neither refuted nor cleared; the host tools the suspect). The coordinator's reading was INVALID; see below | DS-5.13 (EXIT 1: FAIL rows only), DS-10.8 (closed list) | MINOR-6 rows (adv4 B3; "closed only k complete field partitions") |
| N1 | a "NOT ADMISSIBLE (dirty build)" PASS reads PASS | FIXED: decision D14, INVALID ORACLE-NOT-ADMISSIBLE | DS-5.13 REFUSED (build id), DS-10.8 ORACLE-REFUSED | N1 row (adv4 B2) |
| N2 | nothing ties the .cmp.out to its capture | FIXED as instructed: board_compare.sh's output names neither the capture's path nor its hash (`tools/board_compare.sh`: only the banner's id, which the tool itself checks), so an INFORMATION line says so, with the capture's [BH] count beside n (decision D16); no new requirement on the tool | - | N2 row |
| N3 | the sheet's RECV-DROPPED wording | FIXED: "lo dice solo una riga "rd=dropped" del ricevitore: la presa appena azzerata ("reset") serve soltanto a dire di quale dispositivo e' quella riga (un reset da solo non e' uno stacco)" | D8 | SHEET row |
| N4 | "ESATTAMENTE questi sei dischetti"; the r0577 folder does not exist | FIXED: "DEVONO esserci questi sei dischetti, ognuno con QUESTO nome esatto (...; gli altri dischetti che hai nella cartella possono restare, non danno fastidio)"; the folder "la prepara vuota il coordinatore alla consegna". Its contents: below | - | SHEET row |
| remark | the D4 / G3-3 texts must agree | FIXED: the docstring's D4, the verdict TABLE line, the sheet's verdict-table row for step g (now: no trace NON VALE CPRO-NOT-REPLUGGED, G3-3; a partial trace or q15/q16 "no" FAIL) and the sheet's note on step g say the same. `docs/gate1/sitting_plan.txt:122` (the ratified Gate 1 plan) is not edited | - | SHEET row (the step-g row) |

## Where the spec was followed over the instruction

1. **MINOR-6.** The instruction read a host-side shortfall as INVALID. DS-5.13 gives EXIT 1 only the FAIL rows, and DS-10.8, "INVALID (decided here)", is a closed list that does not name it; only the board_compare REFUSED (EXIT 2) is INVALID. So it is a FAIL with its own name, ORACLE-HOST-SHORT, like D6's ORACLE-FAIL-NOFIELD. It is never PERTURBED or AFTER-INPUT, and it never refutes HK10 (HP3, HP4 NOT-REACHED). If you want it INVALID, DS-10.8 needs a dated amendment that names it.
2. **MAJOR-2.** The instruction said "eject, load, insert of the drives.txt name". DS-10.9 and DS-10.3 name step d's swap diskette: `[R0479] df1 disk change requested: prova_r0572.adf` "and its R0529 eject/insert lines". The drives.txt name (ARKANOID.ADF) is DF1's power-on diskette, the one the swap ejects. The lines are judged on the swap diskette's name (the sheet's `--swap-disk`).
3. **MAJOR-3, the bound.** It is held to DS-10.8's two minutes, as instructed ("under the spec's bound"). Residual risk: a capture that stops later than two minutes into boot 1 (in the real sitting that is any stop after step b) still reads its FAILs, for example MENU-NO-CHOICE for the steps after the stop. DS-10.8 gives no INVALID for it. A wider rule (the reviewer's CAPTURE-ENDED) would need a spec amendment.
4. **Not contrary, but beyond DS-10.8's letter.** RULE-L-SHORT (D9) and the short-log holds (D12) are readings the spec does not write: DS-10.8's list is closed, and DS-11.2 (5) names only LOG-NOT-DRAINED and RECV-DROPPED as holds. They follow your instructions, and a dated spec note is yours to place, as for G3-2.

## /home/francesco/Amiga_Floppy/r0577/ (for you to prepare at delivery; not created here)

Create it EMPTY. After boot 2 he copies into it, from the card, the two diskettes boot 2 had at power-on. The compare reads them (DF0 against the log's `[BM] medium_id`, DF1 against `[BM] df1 medium_id`), and so does `--df1-fnv`:
- `Wb13_Shell_R0573.adf`: the Shell diskette. PC reference: `/home/francesco/aminds-build/r0573-images/sitting-diskette/Wb13_Shell_R0573.adf` (also `/home/francesco/aminds-target-images/r0573-s3a-dischetto/`), sha256 ff2ad815c3a5f2a0aa67ec0accf59d0dcf81f05dcc3c40279714c2598d6d1114, oracle fnv 85fbc970c28783f8.
- `ARKANOID.ADF`: DF1's power-on diskette. PC reference: `/home/francesco/Aminds game/ARKANOID.ADF`, sha256 f590bd6f77a9cc76f595b3373b83eeba3abb95dc8e0e1d9ef5a2011c1c2ebd65, oracle fnv 5d9dca402ad328ee (R0572's `[BM] df1 medium_id`).

Do not pre-fill it from the PC copies. Boot 1 uses the Shell diskette in DF0 (step b), so the card's copy is the one boot 2 powered on with. The PC references are for checking only (`oracle fnv` against the log's `[BM]` lines).

The card's other diskettes go on the card, not in this folder:
- `Wb13_1.adf` = `/home/francesco/Amiga_Floppy/spooky_town_fixed.adf` (sha256 df13516d...).
- `Bubble Bobble.adf` (sha256 782971fe...).
- `prova_r0572.adf`. Note that the PC's `/home/francesco/Amiga_Floppy/prova_r0572.adf` (sha256 be48bcc6...) is not the file R0572's c3b log loaded (sha256 7c754b84...). His card copy is the one that counts.
- His Workbench renamed `Wb13_mio.adf`.

## The re-runs after the fixes

Not the full verify. On `21aac782` (read_s3.py sha256 ba5189727bcbdaebec7f95359968299e59f07a42153efe7d61be8e20209819cd, inject_s3.py ef1006b2...):
- `read_s3.py --selftest`: 279 injections, 279 as declared, exit 0.
- `inject_s3.py --table`: 279 of 279, exit 0. Every row of the G3-3 table is byte-identical except six: the SWAP row (re-declared by D10), R0574's three FP26 rule-L rows (the window at t=20 now lies before the menu; the two remaining overrides' texts say 20.5 s) and its two FP27 swap rows (D10). 43 rows were added (`docs/gate3/s3_injections.txt`).
- R0576's injections through the reader: 48 as declared, 41 skipped, 0 wrong. R0574's: 106, 62, 0. Unchanged in count; one R0574 row now reads its own declaration again: rule L at t=20 lies before the first menu since step b moved to 20.5 s.
- T-QTEXT: PASS, 24 sentences.
- verify's T-READ3 step alone, as `ctest -R r0577_reader` in a scratch configure: `r0577_reader_selftest`, `r0577_reader_injections`, `r0577_reader_qtext`, 3 of 3 passed.
- The real logs, read in place:
  - `real_log_reading.txt`'s harness: every line identical to its G3-3 run (R0572's boot 4 not re-run: that harness cuts a copy of a root-owned log).
  - The reviewer's `real1.py` (the real r0576_s4_f as boot 1, with the banner rewritten in memory): RULE-L 14 windows, 0 violated, so above the minimum.
  - The calibration of D9 (windows before the first `menu opened`, in place):

```
r0572_c1_f_spooky.log        status lines   75; before the first 'menu opened':   7 status lines (t 5..35 s), rule-L windows   7, violated 0
r0573_s3a_f.log              status lines   56; before the first 'menu opened':  10 status lines (t 5..50 s), rule-L windows  10, violated 0
r0573_s3a_f2.log             status lines   43; before the first 'menu opened':  20 status lines (t 5..100 s), rule-L windows  20, violated 0
r0574_s3b_f.log              status lines  126; before the first 'menu opened':   9 status lines (t 5..45 s), rule-L windows   9, violated 0
r0575_c2_f_spooky.log        status lines   78; before the first 'menu opened':   9 status lines (t 5..45 s), rule-L windows   9, violated 0
r0576_s4_f.log               status lines  332; before the first 'menu opened':  14 status lines (t 5..70 s), rule-L windows  14, violated 0
```

  The two sittings whose step a said "una trentina di secondi" are r0574_s3b_f (9) and r0576_s4_f (14); the others had other sheets.

---

# The narrow re-review s3b (2026-12-02)

Review: `docs/gate3/blind_review_s3b.md` (Opus, blind, narrow; committed as written, `a4f36183`): PASS WITH CONDITIONS, one MAJOR, one MINOR, three NITs. Each of the fourteen findings above is confirmed fixed with the first reviewer's probes. The rule for (3) is the coordinator's dated note 19.5 on the spec (`b65acb69`).

| commit | what |
|---|---|
| `a4f36183` | the re-review, alone, as written |
| `07e9b478` | THE TESTS FIRST (the reviewer's probes `s3r2/p1.py`, `p2.py`, `p4.py` as inputs): on the reader before its fixes 293 injections, 13 WRONG (`docs/gate3/base_fail/blind_review_s3b_reader_before.txt`) |
| `b9cc10dd` | THE FIXES: `read_s3.py` (D17, D12 by shape, D13b), the run sheet's exceptions, `s3_injections.txt` regenerated |
| (next) | this section and `gate3_record.txt` |

| # | finding | disposition | spec clause | test (first WRONG on the old reader) |
|---|---|---|---|---|
| MAJOR-1 | Under two minutes, R0574's own FAIL rows were never computed (its `read_boot` returns BOOT-NOT-COMPLETED first, `read_s3b.py:450`), so a broken board read INVALID. | FIXED: decision D17. `read_s3b.py` is not edited (DS-11.3). On read_s3's private instance, and only while it calls R0574's `read_boot` for boot 1, `parse_status` returns the last status line's T as an int whose `< 120` is False. Its value, its arithmetic and every other comparison are unchanged, and that is the only `< 120` in `read_s3b.py`. So every R0574 row is computed on a short boot 1. BOOT-NOT-COMPLETED stays read_s3's own, and its holds are by shape only (D12, next rows). R0574's other FAILs come first: STACK, IP4, ORPHAN, and rule L, so a rule-L window below -5,000 us on a short log is FAIL RULE-L. Shapes held as "the early end's": MENU-NOT-OPENED and NO-REPORT when the log holds no F12 at all; R0574's PTR-NO-REPORT until step f begins; PAD-NO-CHANGE until step g. "RULE-L NOT COMPUTED" stays only as a safety net. | note 19.5 (3), DS-10.7 | S3B-MAJOR-1 rows (p1 S1stk, S2drop, S3gaps, S4orph; the healthy short logs), and the A3b row re-declared FAIL RULE-L |
| MINOR-1 | The short-log LED-NOT-ACK hold was by name. | FIXED: it uses the step-c skip predicate (led_ok 1, no stall, no failure: "the Caps Lock requests never reached"). A failed request, a stall, or the mount's own request never acknowledged stays FAIL. | note 19.5 (3) | S3B-MINOR-1 rows (p2 ledfail, led0, ledstall; led1ok held) |
| NIT-1 | The sheet's "UNICA ECCEZIONE" was stale. | FIXED: "LE ECCEZIONI" lists, in plain Italian, LOG-NOT-DRAINED, RECV-DROPPED, the log under two minutes, step g with no trace, and a step he says he skipped, each "solo per i FAIL che quel motivo crea". The COME LEGGO block did not change, so its proof stands (`come_leggo_proof.txt`, block sha256 5322ad7e...). | - | SHEET row |
| NIT-2 | The menu holds did not look at whether the log runs past the step. | FIXED. MENU-NO-CHOICE is held only when, after the last request, there is no `menu opened` (the log ended before the next step), or one followed by fewer than two status lines (it ended within that step). MENU-REFUSED for the last request's swap is held only when no `menu opened` and fewer than two status lines follow that request. | note 19.5 (3) ("before (or within) that step") | S3B-NIT-2 rows (p4 M1, M2) |
| NIT-3 (a) | "FAIL at field K: the host run skipped a script event as late" | LEFT placed by field (PERTURBED / AFTER-INPUT): decision D13b. It is not a shortfall of the host run. The replay's machine passed the event's frame before applying it (`tools/refexport/refexport.c:576`, `E <frame> - - SKIPPED-late`), so host and board disagree about where the event lands. That is a differing placement, which DS-5.13 reads by field, not "the host run has only m F lines". | DS-5.13; note 19.5 (4) names only the shortfall | S3B-NIT-3 row (passes on both readers by design) |
| NIT-3 (b) | D10 and a UART interleave merged into a DF0 swap line | LEFT as is; recorded in `gate3_record.txt` (G3-9) as a Gate 4 reading point. A swap line merged with another line on the UART would read FAIL MENU-REFUSED. At Gate 4 such a FAIL is read first against the raw log. | - | - |

## Departures from the coordinator's message (s3b)

1. **D17 is for boot 1 only**, as the message scoped it ("in a boot-1 log under two minutes"). A boot 2 under two minutes keeps R0574's short return, so its R0574 rows are not computed. read_s3's and read_s4's own rows on boot 2 (the Oracle, MOUNT-RECORD, TORN, KB-RING, the IPX identities) are computed and stand. Extending D17 to boot 2 would need boot-2 shapes for PAD-NO-CHANGE and NO-REPORT (phase J not reached). That was not asked.
2. **D12 holds two R0574 rows the message does not name**: MENU-NOT-OPENED and NO-REPORT when the log holds no F12 at all, and PTR-NO-REPORT and PAD-NO-CHANGE for the steps not reached (e, f/g). Without them, D17 would turn a healthy short log into a FAIL: those rows are created only by the early end. This is the instruction's "only the FAILs the early end itself creates are held".

## The re-runs after the s3b fixes

Not the full verify. On the fixes' commit (read_s3.py sha256 04cd79f5f2212ce746ec12d86ea1dd9f632940b32f3471f6030520fde08f9473, inject_s3.py 7c784726...):
- `read_s3.py --selftest`: 293 injections, 293 as declared, exit 0.
- `inject_s3.py --table`: 293 of 293, exit 0. Every earlier row is unchanged except the A3b row, re-declared FAIL RULE-L (note 19.5 (3)). 14 rows were added (`docs/gate3/s3_injections.txt`).
- R0576's injections through the reader: 48 / 41 / 0. R0574's: 106 / 62 / 0. Both unchanged.
- T-QTEXT: PASS, 24 sentences.
- `ctest -R r0577_reader` (verify's T-READ3 step alone): 3 of 3 passed.
- The real-log harness (in place): identical to its earlier runs. The reviewer's `real1.py` on r0576_s4_f: RULE-L 14 windows, 0 violated; FAIL MENU-NO-CHOICE (information), unchanged.
- The COME LEGGO block did not change; its proof stands.
