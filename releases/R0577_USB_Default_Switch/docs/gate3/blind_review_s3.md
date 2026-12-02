# Blind review s3: read_s3.py, inject_s3.py and the S3 run sheet (R0577, before the sitting)

Worktree `/home/francesco/aminds-build/r0577-gate0-wt` (HEAD `13ada1ef`). Reviewed blind, against the ratified text only: `specs/usb_default_switch.md` sections 10 (DS-10.1..10.10) and 11 (DS-11.1..11.5), and `docs/gate1/sitting_plan.txt` (revision 2b). The predecessors I read were R0576's `read_s4.py` and R0574's `read_s3b.py`.

I wrote nothing in the repository except this file. Every run used `python3 -I -B`. The board logs were read in place and never copied. One harness (`real1.py`) rewrites the banner and the drives head in memory only.

**A concurrent edit.** `read_s3.py`, `inject_s3.py` and `run_sheet.txt` changed during the review (the D4 / G3-3 change by another agent). I re-ran every finding below on the current files and each one still reproduces. Line numbers are from the current files.

Scratch work is in `/tmp/claude-1000/-home-francesco/8d703c65-af07-4c63-9210-3497afbd4964/scratchpad/s3r/`:
- `adv2.py` .. `adv6.py`: my injections. They use `inject_s3.good1/good2/classify` and the repository is not edited.
- `real1.py`: the real R0576 S4 log read through `read_s3.read_boot`.
- `table.out`: the full `inject_s3.py --table` output.

## Summary

**I found no BLOCKER.**
- `--selftest` gives 229 of 229 injections as declared. It runs 48 + 106 inherited injections (41 + 62 skipped), and the only two catch-all skips are re-covered by R0577's own cases. Exit 0.
- T-QTEXT passes.
- The images, pins, banners and host tools in the sheet are correct (checked below).
- A healthy log that follows the sheet reads PASS.

**Three MAJOR findings.** Each lets the verdict contradict DS-10.9's own definition of PASS or FAIL:
1. A boot 1 reads PASS with rule L read on 0 windows.
2. DF1's swap that never happened reads PASS.
3. A healthy board whose capture stopped early reads FAIL MENU-NO-CHOICE.

**Five MINOR findings and four NITs.** The one in the sheet that matters at the bench: the "COME LEGGO I LOG" block is not runnable as pasted.

**Overall: PASS WITH CONDITIONS.** The three MAJORs and MINOR-5 should be fixed before the sitting. All four fixes are small and need no change to a step.

## MAJOR-1: rule L, boot 1's main board reading, has no minimum. Zero windows reads PASS

**Where:**
- `read_s3.py:760`: HP1 becomes NOT-REACHED on "RULE-L 0 windows", but nothing changes the verdict.
- `read_s3b.py:586-591` (inherited): the windows are counted only up to the first `menu opened`.
- `run_sheet.txt:55`: step a says "una trentina di secondi", with no clock.

**Input:** `adv2.py` A1 and A1b. Take `good1()` and put `[R0564] menu opened at field 50` before the first status line (F12 pressed in the first seconds). A1b also plants `lead_min_us=-60000` at t=10.
- Both read **PASS**.
- The row reads `RULE-L 0 windows up to the menu's opening: 0 violated`.
- The -60 ms violation is never looked at.

**What the spec says:**
- DS-10.9's first row requires rule L "in EVERY window" up to `menu opened`.
- "S3 VERDICT PASS = ... every row above met".
- The plan: "ALLA SCHEDA RESTANO SOLO: la regola L sulla coppia ...".
- A PASS with HP1 NOT-REACHED switches the shipped image without the reading that boot 1 exists to take.
- Even the healthy synthetic log reads only 3 windows (the menu at 18 s). R0576's real S4 read 14.

**Fix:**
- Make "RULE-L fewer than N windows before the first `menu opened`" an INVALID (for example N = 4, i.e. 20 s, under the sheet's ~30 s). It is a precondition, like the quiet minute of boot 2.
- In the sheet, write step a as "ASPETTA ALMENO TRENTA SECONDI (guarda l'orologio)". This is the explicit-wait form already used at boot 1 h and boot 2 a/e.

## MAJOR-2: DF1's swap lines are never judged. A request with no swap reads PASS

**Where:**
- `read_s3.py:701-703` only prints `"no 'df1 inserted' line (q9 decides)"`.
- R0572's boot-3 form (`read_sitting_r0572.py:145-149`) counts the DF1 insert lines as a row and never judges them.

**Input:** `adv2.py` A2. Take `good1()` and remove every `[R0529] df1 ...` line, the `[R0479] df1 inserted:` line and the swap's `storage: loaded prova_r0572.adf`. The request `[R0479] df1 disk change requested: prova_r0572.adf` stays, and there is no refusal line. With q9 "si" this reads **PASS**.

**What the spec says:**
- DS-10.9, row "DF1's tab and the swap into DF1": expected "DF1's swap lines (R0529 eject/insert) and `dir df1:` (q9)".
- DS-10.3: "for DF1's swap the R0529 eject/insert lines of R0572".
- The sheet's table (`run_sheet.txt:162`, `:164`) promises the same.
- Only q9 guards this, and the sheet never tells him what `dir df1:` of `prova_r0572.adf` should list.
- For DF0 the same shape is caught (SWAP-NOT-LOADED / SWAP-NOT-INSERTED, `:684-691`). DF1, the new path on the pair, is not.

**Fix:** after the step-d anchor, require the `[R0529] df1 eject`, the load and `[R0479] df1 inserted: <swap>`. Absent, with no refusal line, it is not a PASS: either a FAIL (the drive path by the USB keyboard, the same reading as q9 "no") or an INVALID like DF0's SWAP-NOT-*. The spec has to name which. One injection.

## MAJOR-3: a capture that ends early on a healthy board reads FAIL MENU-NO-CHOICE (a false FAIL, so a corrective release)

**Where:**
- `read_s3.py:652-655`: MENU-NO-CHOICE is count-based, with no check that the log covers the step.
- `:591` / `:625-627`: the short-log INVALID yields to that FAIL.
- `read_s3b.py:450-452` (inherited): under 120 s, R0574 returns BOOT-NOT-COMPLETED before it computes any FAIL row, so its RULE-L and identity rows are not computed at all.

**Input** (`adv2.py`):

| Case | Capture ends | Verdict |
|---|---|---|
| A3 | before step f's request (picocom killed, adapter unplugged; the board fine) | **FAIL MENU-NO-CHOICE** ("DF0 has 2 request line(s) for the sheet's 3") |
| A3c | before step e, under 120 s | **FAIL MENU-NO-CHOICE**, not INVALID BOOT-NOT-COMPLETED |
| A3b | the same as A3c, plus a planted `lead_min_us=-60000` at t=10 | FAIL MENU-NO-CHOICE; RULE-L is never computed |

**What the spec says:**
- DS-10.8 makes a capture defect INVALID: "a boot shorter than two minutes without a FATAL", and a late capture.
- DS-10.9 MENU-NO-CHOICE is the USB keyboard failing in the menu ("the missing step not declared skipped"), not a log that stops.
- This is the same lesson as LOG-NOT-DRAINED's NOT-JUDGED: a FAIL whose shape the capture defect itself makes must not stand. Under the protocol a FAIL "counts" and sends the release back to Gate 3.

**Fix:** judge MENU-NO-CHOICE (and the other step-count FAILs) only when the log runs past the step. For example:
- a later step's mark exists (step g's second Competition Pro enumeration, the next request, or the final untouched two minutes);
- otherwise read INVALID, for example "CAPTURE-ENDED: the log ends before step x".

Also add one injection: a truncated healthy boot 1 must read INVALID.

## MINOR findings

### MINOR-1: D3 holds by row NAME. A declared skip of d hides a DF0 menu failure at f

**Where:**
- `read_s3.py:705-710`: `held_skip["MENU-NO-CHOICE"]` is set for any of b, d, e, f.
- Also g holds PX-MOUNT.

**Input:** `adv6.py` C1. Take `good1(no_df1_req=1)`, step d declared skipped (true). Then remove the game's request, load and insert, with step f NOT declared.
- The read is **INVALID SKIPPED-STEP**, with MENU-NO-CHOICE NOT-JUDGED.
- The same log without the d declaration reads FAIL MENU-NO-CHOICE.

**Why it is wrong:** `want0` and `want1` (`:648-649`) already drop the skipped steps from the count, so the hold is redundant. DS-10.4's last line says "a FAIL of the log for a rule the skipped step does not touch is reported first and stands". This is the same class as R0576 blind_review_s4b F1 (held per name, not per instance).

**Fix:** hold MENU-NO-CHOICE only for the drive of the declared step. Hold PX-MOUNT only for the shape that a missing re-plug makes.

### MINOR-2: HP5 prints CONFIRMED for a boot 2 that was never read

**Where:** `read_s3.py:889-890`. `f2` holds only `{"boot": 2}` when `read_boot` returns early (REBOOTED, CAPTURE-LATE, WRONG-IMAGE, no status line). `f2.get("uidle")` is then None, which reads as CONFIRMED.

**Input:**
- `adv5.py` C3 (two banners in boot 2) gives INVALID REBOOTED with HP5 CONFIRMED.
- The CLI on the real logs (`--f r0576_s4_f.log --h r0574_s3b_p.log`) gives both boots INVALID WRONG-IMAGE and `HP5 CONFIRMED`.

**Why it matters:** the HP lines go into the record and the freeze. **Fix:** CONFIRMED only when `"uidle" in f2`.

### MINOR-3: a [BF] transport damage after the last user line reads INVALID, not PASS

**Where:**
- `read_s3.py:334-339` together with `coverage()` (vi) at `:298`.
- `board_compare.sh` `bf_step` (`:240-245`) prints no `BF:` line when the [BF] run is damaged. It prints the `DAMAGED at [BF] v ... - [BF] 0..v-1 valid, k compared equal` line, then `PASS over N`, then exit 3.

**Input:** `adv4.py` B1. A good boot 2 with `DAMAGED at [BF] 16000: ...`, `PASS over 16400 fields`, `EXIT 3` (all user lines end at 6325). This reads **INVALID ORACLE-DAMAGED** "(vi) no 'BF:' line". The text also calls it "DAMAGED at field 16000", but 16000 is a [BF] ordinal.

**What the spec says:** DS-11.2 (5) / DS-5.13: "A DAMAGED whose compared part meets the coverage is not an INVALID: the part compared PASSES". The cost is a needless repeat of boot 2.

**Fix:** take the [BF] count from the DAMAGED line's "k compared equal", and require only that the damage ordinal is above the last user-kind field.

### MINOR-4: on DF0, a refused or un-inserted menu swap can never FAIL, while the same on DF1 is FAIL MENU-REFUSED

**Where:** `read_s3.py:683-691`: SWAP-REFUSED, SWAP-NOT-LOADED and SWAP-NOT-INSERTED are INVALIDs of (3).

**Input** (`adv2.py`):
- A4: step e's DF0 swap with `[R0529] disk change NOT taken` / no insert reads INVALID.
- A5: step b's insert missing, with q6 "no", reads INVALID SWAP-NOT-INSERTED. q6's DS-10.4 condition is unmet, so the "FAIL rows decide first" branch has no FAIL to give.

**Consequence:** a broken DF0 menu-insert path by the USB keyboard reads INVALID twice and then goes to him. It is never a FAIL.

**What the spec says:** DS-10.8 is the closed INVALID list ("decided here"). It names WRONG-DISKETTE and "a reset before the request", but not these three. DS-10.9 makes DF1's refusal a FAIL.

**Fix:** decide the class in the spec (a refusal line is a FAIL like MENU-REFUSED), or list the three in DS-10.8 explicitly.

### MINOR-5: the sheet's "COME LEGGO I LOG" block is not runnable as written

**Where:** `run_sheet.txt:135-148`.
- (a) Lines 136 and 138 put an Italian comment in parentheses after the assignment, for example `HOST=/home/.../host-ece978b0      (refexport_xd, ...)`. Pasted into bash, this is a syntax error, and `$HOST` stays empty. The compare then gives `REFUSED: no exporter at /refexport_new`, i.e. ORACLE-REFUSED.
- (b) `SHELL=...Wb13_Shell_R0573.adf` overwrites the exported login-shell variable for the rest of the session and its children. Name it `SHELLADF` or similar.
- (c) "dalla radice del repository, con i log in logs/": the main checkout (`/home/francesco/projects/Aminds`, on `main`) has no `releases/R0577_.../read_s3.py`. The worktree's `logs/` holds only `README.md`. Name the directory to `cd` into and give the logs' absolute paths.

What I checked as correct:
- `tools/board_compare_exit.sh` with 4 arguments takes the XD path (`board_compare.sh:406-428`) and needs REFEXPORT_NEW, REFEXPORT_XD and ORACLE, all three given.
- `$HOST/refexport_xd --version` and `refexport_new --version` both print `ece978b051e874bec71924ccac9068b0ba876a29`, which equals the banner `id=` in `kernel8-r0577-h.img`.
- The ROM path exists, and `oracle fnv <file>` works.
- The image folder names `kernel8-r0577-f` / `kernel8-r0577-h` and the file names are correct.
- `sha256sum -c SHA256SUMS` passes in both delivered folders, and the four pins equal `read_s3.PIN` and the sheet's table.
- The banners in the images carry ` usb-host=on usb-kbd=on usb-ptr=on usb-pad=on ext-drives=on disk=Wb13_1.adf` (F) and the same with `disk=Wb13_Shell_R0573.adf board-hash=on id=...` and no `flip-core` (H).

### MINOR-6 (low): tool-limitation FAIL lines are placed by field and blamed on core 3

**Where:** `read_s3.py:321-333`. board_compare's "FAIL at [BF] k: the host run has only m F lines" and "FAIL at field k: the host run closed only k complete field partitions" are host-side shortfalls. The reader places them by k as AFTER-INPUT or PERTURBED ("HK10 REFUTED ...").

**Input:** `adv4.py` B3 reads **FAIL AFTER-INPUT, phase J**.

**Fix:** in the spirit of D6, give these two texts their own cause (for example ORACLE-HOST-SHORT, a FAIL without a phase), so the record does not blame core 3.

## NITs

- **N1.** `CMP_PASS` (`:238`) accepts a `PASS ... - NOT ADMISSIBLE (dirty build)` line (`adv4.py` B2 reads PASS). This cannot happen with this clean id, but the reader should refuse it.
- **N2.** Nothing checks that the `.cmp.out` belongs to this capture (`adv4.py` B6: a stale `cmp_pass(16000)` reads PASS). A cheap check: the PASS `n` against the log's count of valid `[BH]` lines.
- **N3.** `run_sheet.txt:206` says the receiver's drop is recognised "dalla presa appena azzerata ('reset')". The trigger is still `rd=dropped` only; the reset just attributes it (D8). Worth saying so, so that nobody reads a port reset as a drop.
- **N4.** `run_sheet.txt:26`: "ESATTAMENTE questi sei dischetti" can be read as "remove every other ADF". `:91`: `/home/francesco/Amiga_Floppy/r0577/` does not exist yet ("crea la cartella").

*Not a finding (D4 is out of scope): the D4/G3-3 texts must agree when the concurrent change lands. These are `read_s3.py`'s docstring D4, TABLE line "the joystick's unplug", `run_sheet.txt:167` and its "PRECISAZIONI" line on step g.*

## Checked and found sound

- **Rates from ratio=.** read_s3 computes no rate. The pair rules are R0574's `identities` with the ratio-weighted interval (inherited: 34,037 pairs judged on the real r0576_s4_f, 0 not judged). BOOT-NOT-COMPLETED is a duration in guest T, not a rate.
- **The drain lag.**
  - `S4.drain_idle` counts ring records only. The `[BH]`/`[BI]`/`[BF]` lines do not count (C-6 injections).
  - The holds are per shape (`drainable`, the DUMP texts), as read_s4.py.
  - None of read_s3's own FAILs (MENU-*, MOUNT-RECORD, KB-RING-END, PX-MOUNT) is ring-record-shaped.
  - The sheet's two untouched minutes are explicit at boot 1 h and boot 2 e ("guarda l'orologio").
- **The cut last line.** It is dropped by read_s4's wrapper before every rule. A cut ring record gives LOG-NOT-DRAINED, a cut `[BI]` line is dropped (selftest CUT rows). The real r0576_s4_f ends with a 992-character cut status line, and the reader reads it as information.
- **TORN-DENSE** is a FAIL, also on the H line's usb field. **FAILs before INVALIDs**: the order at `:620-633` matches DS-11.2 (5).
- **RECV-DROPPED only on `rd=dropped`.** D8's attribution (last connect OR reset) matches the real cold order of r0576_s4_f (`hub=0.3 ev=reset` at t=747 before the receiver's hid records). The rd=skip-only E18 shape reads PASS.
- **The Oracle row.**
  - The phase split (Q/T/M/J) is anchored on the first user-kind field.
  - The quiet length is measured from the FIRST mount occurrences (f1), coverage (i)-(iv)/(vi) holds, and DAMAGED from `[BH]` with coverage gives PASS.
  - No EXIT line gives a FAIL; EXIT 1 with no field gives ORACLE-FAIL-NOFIELD.
  - The `[BI]` text grammar was checked against `src/hal/am_input_record.c:145-182` (`key make %02x`, `mouse dx -N`, `mouse btn N`, `joy sw N`, `pad status N`, `key status N`): IDLE_RX and USER_RX match the firmware's forms.
- **D1 (wr - rd <= 10).** `kbd_input_poll` runs in `ks_drain` (about 28,000 times a second, also under AMINDS_BOARD_HASH, `main.c:3190-3205`), so a backlog of more than two frames at a status line is not a healthy shape.
- **The sheet's steps against the reader.**
  - b: DF0 request, load, insert, reset.
  - c: at least 2 LED acknowledgements with the mount's.
  - d: the DF1 request, plus `dir df1:`.
  - e and f: the requests plus resets; the mouse and the pad move.
  - g: the second Competition Pro enumeration in port 2.
  - h: drained.
  - Boot 2: Shell from DF0, 60 s plus the Shell boot is more than 2,500 fields, five lines of text are more than 20 key lines, the four mouse directions with L/R clicks, the four joystick directions with three fires.
  - Every step is mandatory. Every question is positive, and "si" means right.
  - "SE URTI IL TAVOLO, NON FERMARTI" is present for boot 2 (`:83`).
  - q1-q16 and h1-h8 are word for word in the reader, the plan and the sheet (T-QTEXT, and read by eye).
- **The real logs, in place.**
  - The CLI on r0576_s4_f / r0574_s3b_f (boot 1) and r0574_s3b_p (boot 2) reads INVALID WRONG-IMAGE on both boots, exit 3, as it must.
  - `real1.py` reads r0576_s4_f as boot 1, with the banner and drives head rewritten in memory. Every inherited row parses: TORN 0 of 332, RULE-L 14 windows 0 violated, DRAIN idle, KB-RING 0, LED 3/3/0/0 acknowledged, PADCLS notjoy.
  - The steps that R0576 did not have read FAIL MENU-NO-CHOICE (DF0 2 of 3, DF1 0 of 1). That is information, not a finding.

## Verdict: PASS WITH CONDITIONS

Fix MAJOR-1 (a minimum number of rule-L windows, and the sheet's step a with "guarda l'orologio"), MAJOR-2 (the DF1 swap lines judged), MAJOR-3 (no step-count FAIL past the end of the capture) and MINOR-5 (the sheet's command block). Each fix needs an injection. MINOR-1..4 and 6 can be fixed in the same pass. No step of the sitting changes.
