# R0568, Gate 5: the freeze, 2026-11-25

Gate 5 ran in the coordinating session, on Opus 5.5. The project's `.claude/settings.json` carries no model key, so this is a recorded deviation from the Sonnet default (rule 14). The integration trial, revision 7's Gate 3 and the three revision 7 reviews ran on Sonnet subagents.

## 1. His words, verbatim

| When | Question | His answer | Record |
|---|---|---|---|
| After S2 | Q1 | "senza fili (ricevitore)" | `docs/gate4/risposte_s2.md` |
| After S2 | Q2 | "a: torna al Gate 1 (Recommended)" | `docs/gate4/risposte_s2.md` |
| A2's ratification | — | "a: ratifico (Recommended)", with Q2 "a: no, niente richiesta in P3 (Recommended)" and Q3 "c: T3 sempre sui tre (Recommended)" | `docs/gate4/risposte_s2.md` |
| After S2b | the four statements | "sì, sì, blu in basso, stesso joystick" | `docs/gate4/risposte_s2b.md` |
| After S2b | "Come chiudiamo S2b?" | "a: correggo regola e rileggo (Recommended)" | `docs/gate4/risposte_s2b.md` |
| Spec revision 7 | "Ratifichi la revisione 7 della specifica (il joystick riconosciuto come catena di enumerazioni)?" | "a: ratifico (Recommended)" | `docs/gate4/ratifica_rev7.md` |
| The freeze | "R0568: congelo e unisco a main?" | "a: congela e unisci (Recommended)" | `docs/gate5/risposte.md` |

The freeze option said:
- if the full verify passes, main advances to the integrated branch;
- the shipped image is re-checked, R0568 is frozen, and `mutate_smp_bar.sh` is corrected separately;
- after that, R0572 starts from its Gate 3 on main.

## 2. The sitting

S2b was one boot on 2026-11-25, image `kernel8-r0568-s2b-usbhost.img` (sha256 `98069226…dde3b`).

| Read under | Verdict | Record |
|---|---|---|
| Spec revision 6 | S2 VERDICT FAIL (T4, T5) on the joystick's naming | `docs/gate4/s2b_record.md` |
| Spec revision 7 (ratified), same log, no new sitting | **S2 VERDICT PASS** | `docs/gate4/s2b_reader_output_rev7.txt` |

- **The keyboard** delivers 138 reports. H34 and H35 are CONFIRMED. The log does not separate A2 from the keyboard's state as the cause.
- **The joystick** is the lineage {0738:2217, 0079:181C}: 57,801 reports, the unplug at 119,293 ms, the replug on hub port 2.
- **The mouse** delivers 802 reports.
- **Rule L** holds in all 99 windows (information).
- **The demo** went "come sempre".

Why the joystick switches identity, and which report format the Amiga will read, is P5's question.

## 3. The integration (ADR-0092 D13.3: R0568 after R0571)

The branch `r0568-integration-trial` is `origin/main` (ff74892c) with `origin/r0568-gate0` merged in. Its record is `docs/gate5/integration_trial.txt`.

**The conflicts.** There were eight, each resolved with both releases' entries, R0571's first:
- root `CMakeLists.txt`;
- ADR-0084 D3.5;
- `mutate_smp_bar.sh` and `mutate_default_flip.sh`;
- `src/hal/rpi4/CMakeLists.txt`;
- `check_cores_default.sh`;
- `check_flip_mbox.sh`;
- `r0542_frozen_view.py`.

**Changes beyond the union.** None of them changes an assertion:
- R0568's declared patch of the board CMakeLists is re-cut: the same lines, with new context and offsets, and a new pin;
- R0568's layer is the fifteenth;
- `check_usbh_structure.sh` (a) and `check_usbp_structure.sh` (a) peel the other releases' edits first (630f434b).

**The commits.** The tip of `r0568-gate0` (e3e949e1 and its successors: revision 7, the reader, the re-reading) was merged into the integration branch at c8f4e43f. main was then fast-forwarded to c8f4e43f. The last records (d564929c: the freeze question, its check, his answer) entered by merge 1962508d. That merge is documents only: `git diff --stat c8f4e43f 1962508d` lists three files under `releases/R0568_USB_Enumeration/docs/`.

## 4. The verify

The full verify ran on a clean clone of c8f4e43f (`/home/francesco/aminds-build/r0568-g5-verify`, git status empty), which is main's tree, with documents only added after it. The command was `cmake -B build-verify`, then `TMPDIR=/home/francesco/aminds-build/tmp nice -n 19 cmake --build build-verify -j3 --target verify`, alone, under `flock -x /home/francesco/aminds-build/.timing.lock`.

| | |
|---|---|
| Start, end | 21:21:57 to 22:59:15 |
| VERIFY_EXIT | 0 |
| [PASS] | 35,290 |
| [FAIL] lines | 0 |
| [SKIP] | 4 |

The count is the R0571 freeze's: `grep -c "\[PASS\]"`. The 68 "[FAIL]" substrings in the log are inside [info] and self-test text, as in R0571's log, which has 68 too.

The four [SKIP]s are by design:
- R0536's B14 and R0541's S1, as at R0571;
- R0568's (g) ELF row and U1-U12 on an ELF, which its build scripts run.

No rerun was needed.

The log is `/home/francesco/aminds-build/r0568-freeze-verify1.log`: 51,469 lines, sha256 `4fa3507cd8565bb78399d03f91962d76f85c1e445ed2c18a6fc4c5d4f0c8cc2a`.

## 5. The identity

`releases/R0569_Disk_Menu_Long_Names/tests/target/build_shipped_r0569.sh 1962508d` reports "ALL CHECKS PASS". Its `shipped-1/kernel8.img` (sha256 `daf1645b552206406cac621abf6eec9b7b48480a770aab1a3cf9dda6dfbb8c0a`) is cmp-identical to `/home/francesco/aminds-target-images/kernel8-r0569-shipped/kernel8-r0569-shipped.img`.

- **THE SHIPPED IMAGE DOES NOT CHANGE.** R0568's code is behind AM_CORES_USB (AMINDS_USB_HOST), which is OFF.
- `kernel8-r0565-shipped.img` stays the rollback.
- Nothing is delivered, and no rule-L reading or board run is owed at this merge. The ADR-0086 amenders owe it: R0572 and Native USB P4.
- The integration trial also rebuilt the S2b recipe on the integrated tree. It is byte-identical to the delivered S2b image.

## 6. Left open, recorded

- **`releases/R0536_Barrier_Instrument/tests/host/mutate_smp_bar.sh`.** It fails its unmutated copy (B11) identically on main before this merge. Its list of copied `declared/` directories lacks R0562 and R0564. The verify does not run it. It is corrected in its own commit on main after this freeze, per his option a.
- **The two joystick identities** go to P5.

R0568 is FROZEN 2026-11-25.

## 7. After the freeze: `mutate_smp_bar.sh` corrected (2026-11-25, his option a)

The runner `releases/R0536_Barrier_Instrument/tests/host/mutate_smp_bar.sh` was stale in two ways. Both are corrected in one commit on main, each with a dated note where it stands.

| Defect | Stale since | Correction |
|---|---|---|
| The copy list lacked the declared directories of R0555, R0558, R0562 and R0564. The frozen view reads them, and `mutate_default_flip.sh` already copies them. Without them the unmutated copy failed B11. | R0555 | The four directories are added. The question check had named R0562 and R0564; the comparison with `tests/r0542_frozen_view.py` found all four. |
| M29's anchor did not find part A. R0571's `#ifdef AM_EXT_DRIVES ... #else` composition sits between part A and `am_machine_init` in `guest.c`. | R0571 | The pattern now follows the block to its `#endif`, as R0539 did for R0537's wrapper. The mutant itself is the same. |

**The run.** It was made on main after the fix, under the timing lock (log `/home/francesco/aminds-build/r0536-mutate-fix.log`):
- the unmutated copy: structural rc 0, host tests rc 0, live tests included;
- **85 mutants: 84 killed, 1 survived (M37).**

M37 is the survivor that Francesco ACCEPTED at R0541's Gate 5 ("R0541 Gate 4: 1 accetto, 2 accetto, 3 registra"). The runner's own note reads exit 1 with exactly M37 surviving as the expected result.

The verify does not run this script, so its count does not change.
