# R0542 Gate 4 - sitting (b), attempt 1 (Francesco, 2026-10-12)

Written by the Gate 4 session (Sonnet, test-tool change under Francesco's decision D1). Captures: `logs/r0542_1_h.log`, `r0542_2_h.log`, `r0542_3_w.log`,
`r0542_3bis_w.log` (boot 3 repeated, D2), `r0542_4_w.log`, all picocom captures (not `cat | tee`). Their copies, the comparison, grammar and rule outputs are in
`tests/target/sitting_b1/` (the copies carry a `#` provenance header with the original name and sha256; the tools were run on the ORIGINALS, because D1 looks
for picocom's header at the first byte of its input). The pre-D1 outputs of the first reading are in `sitting_b1/first_reading_before_D1/`.

## 1. The first reading (before D1), the facts

- Every compared field equals the host: boot 1 3,155 fields (`[BF]` 0..3154 valid), boot 2 3,168 fields (`[BF]` 3168 equal), boot 3 1,068 fields, boot 4
  3,220 fields (`[BF]` 3220 equal; a clean PASS). No FATAL, no WARNING.
- The H and W `[BH]` streams are identical (boot 1's 3,155 lines equal boot 4's).
- Boots 1 and 2 end with a power-off-cut line (a `[BF]` in boot 1, a `[BH]` in boot 2), followed by picocom's own closing text
  (`\r\nTerminating...\r\nSkipping tty reset...\r\nThanks for using picocom\r\n`); each file also starts with picocom's header (`picocom v3.1` ... `Terminal ready`).
  The file therefore did not end unterminated, and the cut-tail ruling ("R0542 riga tagliata: a.") did not apply: boots 1 and 2 read DAMAGED.
- Boot 3 has mid-capture transport damage at field 1068 (lost lines; R-UART-RX-DAMAGE).
- The W pair has `fqw` = 0 on both boots (`ww` 3004, `wws` 3002 / 3003): INVALID under A-Q3 (c).
- The rule's "pair 3-4 [BH] DIFFER" came only from boot 3's damaged line 1069; boot 4 is identical to the H boots.
- The first verdict of `cores_sitting_rule.py b`: SITTING (b): FAIL (boot 3 n = 1,068 < 3,000; the second reader agreed). The `EXIT n` lines of that reading were
  appended by hand.

## 2. Francesco's decisions, 2026-10-12, verbatim

> "R0542 seduta b: D1 a, D2 ripeti, D3 b."

- **D1 (a):** remove picocom's own text, its header lines at the start and its closing lines at the end, as earlier sittings' readings stripped picocom's header;
  then apply the cut-tail ruling. Boots 1 and 2 should then pass.
- **D2:** boot 3 is repeated. Because of D3 the whole W pair is to be redone with a new W image (designed by the other agent). Boot 3 was in the meantime repeated
  with the same old W image (`r0542_3bis_w.log`); it replaces boot 3 for the transport damage only.
- **D3 (b):** a new forced-wait W image that fills the queue once per field; a short ADR-0081 amendment, Francesco's ratification, then a new W pair.
  (Recorded only; not this session's work.)
- **Firmware** for this sitting, Francesco's words verbatim: **"Firmware R0542 b: lo stesso"** - in the run sheet's terms `start4.elf` of 2026-06-18 and no
  `armstub*.bin`. V5 holds; R-PROBE-FWREV does not trigger.

## 3. D1 as implemented (narrow)

Only picocom's own text is removed, matched by EXACT text and ONLY at the start and the end of the capture: the header (26 lines, `picocom v3.1` through `Terminal
ready`; the device on the `port is` line the only variable word, matched as `/dev/[A-Za-z0-9_./-]+`) at the file's first byte, and the closing block (the newline
picocom prints before it, `Terminating...`, `Skipping tty reset...`, `Thanks for using picocom`, each ending with a newline) at the file's last byte. The board's
NUL after `Terminal ready` is not picocom's text and is handled as before. Then the existing cut-tail rule applies unchanged. Each removed block prints
`picocom header removed (not board output): 26 lines` / `picocom trailer removed (not board output): 3 lines`. A capture made with `cat | tee` has no such text
and is read as before; a board line that resembles picocom's text anywhere else, or a line that is not exactly picocom's, is not removed.

Where it lives (every place has the marked conditions `PC-START`, `PC-EXACT-H`, `PC-END`, `PC-EXACT-T`):
`tools/board_compare.sh` (`picocom_strip`, cores captures only, before `cut_tail`), `tests/check_cores_log_grammar.sh` (`strip_picocom`),
`cores_sitting_rule.py` (`strip_picocom`, used by `split_tail3`; sitting (b) and (c)), the second readers `cores_sitting_rule_b2.sh` and `cores_sitting_rule_c2.sh`
(`picocom_strip`, shell and awk; no code shared with the first). The readers also FAIL a boot whose capture holds picocom's text while `board_compare.sh`'s output
does not say it removed it (a comparison made without D1).

Two further changes made with it (same decision, "D2 ripeti" and the hand-made `EXIT`):
- **The `EXIT` line.** New `tools/board_compare_exit.sh CAPTURE ROM ADF` runs `board_compare.sh`, passes its output through and writes `EXIT <status>` itself. The run
  sheet's command is `bash tools/board_compare_exit.sh <capture> <ROM> "<ADF>" > logs/<name>.cmp.out`; this is exactly what both readers consume. A comparison output
  without an `EXIT` line is still a FAIL in both.
- **The valid prefix.** The W-pair `[BH]` comparison (and the H pair's) runs over each boot's valid prefix (`board_compare.sh`'s `PASS over n fields`), so one
  boot's transport damage is reported as damage and not as a stream difference. Both readers do it.

## 4. The re-reading with D1 (tools of this branch, ROM and ADF read in place)

`board_compare_exit.sh` (the build is `build-r0542-cmp`, `refexport_new`, `oracle`):

| boot | verdict | BF | notes |
|---|---|---|---|
| 1 (H) | PASS over 3,155 fields, EXIT 0 | 3,155 lines equal, 0 not compared | header and trailer removed; cut tail 36 bytes `[BF] 3155 dc63845d...` |
| 2 (H) | PASS over 3,168 fields, EXIT 0 | 3,168 lines equal, 1 not compared | header and trailer removed; cut tail 13 bytes `[BH] 3168 316` |
| 3 (W) | DAMAGED at field 1068 (`[BH]` line 1068 fails its check), PASS over 1,068 fields, EXIT 3 | DAMAGED at `[BF]` 1069 | transport damage, not a defect of D1 |
| 3bis (W) | PASS over 3,188 fields, EXIT 0 | 3,188 lines equal, 1 not compared | cut tail 68 bytes `[BH] 3188 ...` |
| 4 (W) | PASS over 3,220 fields, EXIT 0 | 3,220 lines equal, 0 not compared | header and trailer removed; ends terminated |

The grammar checker passes boots 1, 2, 3bis and 4 (boot 3: `[BF] 1068 where 1067 was due`, the damage). The rule script on boots 1, 2, 3bis, 4:
**SITTING (b): INVALID** (exit 4), the second reader the same. Boots 1-4: each ok; pair 1-2 (H) `[BH]` identical over the common prefix of 3,155; pair 3-4 (W)
identical against boots 1-2's; `fqw` [0, 0], `ww` [3004, 3004], `wws` [3002, 3003]: a pair that never waited, INVALID under A-Q3 (c). On boots 1, 2, 3, 4 (the
original boot 3) the verdict is FAIL (boot 3's n = 1,068 < 3,000), the damage being now reported as damage and not as a `[BH]` difference.

So the H pair (boots 1-2 read with D1) is PASS in every respect; the W pair (boots 3bis and 4, the old W image) is INVALID because the queue never filled (`fqw` = 0).

## 5. What remains

1. The new forced-wait W image (D3 (b)), the short ADR-0081 amendment and Francesco's ratification of it, the image built; then a NEW W pair (two cold boots, State of
   the Art), Francesco's alone. The boots 3, 3bis and 4 of this attempt do not count towards it.
2. Then sitting (b) is judged as a whole: the H pair (boots 1-2 of this attempt, as read with D1) plus the new W pair.
3. ~~Sitting (c) is not run before (b) reads PASS.~~ **Superseded by Francesco's ruling of 2026-10-12, verbatim: "R0542: seduta c prima della b: sì."** Sitting (c) (the K images, `build-r0542-k-*` from `6a8142b3`, not rebuilt) may run before (b) reads PASS, as a recorded exception to the S-1 ordering. Reason: the H boots and boot 3bis already showed the board computing exactly as the host; what (b) still owes is only the proof of the full-queue wait, which does not trigger on these titles. The (c) readers (`cores_sitting_rule.py c`, `cores_sitting_rule_c2.sh`, the grammar checker's K path) apply D1 and the cut-tail rule like the (b) readers.
4. Firmware: the statement above stands for this attempt's boots; the new W pair's firmware is stated again in the run sheet's form.

## 6. Checks run for this change

- `board_compare.sh --selftest`: 20 of 20 cases (12 earlier, 8 of D1: picocom-wrapped with a cut tail, with a terminated last line, a board line after the cut,
  a closing line / a closing middle line / a header line not exactly picocom's, picocom's text in the middle).
- `check_cores_log_grammar.sh --selftest`: 54 `[PASS]`, every case as declared (7 of them D1).
- `cores_sitting_rule.py --selftest`: sitting (b) 32 cases (D1: 7, D2: 2, among them the valid-prefix pair) and sitting (c) 39 cases (D1: 7, among them a picocom-wrapped K capture ending in a cut `[CK]` line and one ending in a cut status line), each also through
  the second reader (`cores_sitting_rule_b2.sh`, `cores_sitting_rule_c2.sh`), every case as declared.
- `mutate_cut_tail.sh` (extended): 5 of 5 identity selftests pass, **32 of 32 mutants killed** (10 of the cut-tail rule as before; 20 of D1 - per place
  `board_compare.sh`, the grammar checker, `cores_sitting_rule.py`, `_b2.sh`, `_c2.sh`: the header matched by its first line alone, the closing block by its
  last line alone, the header found anywhere, the closing block found anywhere; 2 of D2: the valid prefix dropped in the first and the second reader). A first run
  left one survivor per place (ET: the "not exactly picocom's" closing line was the last line, which the mutant still matched); the closing middle line case was added
  and the mutant is killed everywhere.
- Host `verify` (clean build under `/home/francesco/projects/r0542-g4b-scratch/`, deleted afterwards; first without a build type, then `-DCMAKE_BUILD_TYPE=Debug`): it stops
  at `R0526 Denise unit`, `[FAIL] (2) a second peek returns the same row and writes nothing` (`releases/R0526_Denise_Record/tests/host/test_denise_unit.c:178`,
  43 checks, 1 failed), in both build types. **This is not caused by this change**: the diff touches no `src/`, `include/`, `CMakeLists.txt` or R0526 file
  (`git diff HEAD -- src include CMakeLists.txt releases/R0526_Denise_Record` is empty), the assertion `memcmp`s two `am_denise_row`-style `out` structs, and an earlier
  `verify` of this release (`logs/r0542_cut_verify.log`, Debug) ended `rc=0`. It is a finding for the orchestrator (a defect of the tree at `b8b02b17` or of the
  environment, to be read before Gate 4 closes), recorded here and not worked around. Because `verify` stops at its first failing command, the suites after R0526 were
  not run by it; the ones this change can reach were run directly: `test_board_method` (R0522, which runs `board_compare.sh`) 31 checks, 0 failures; `ctest -R`
  `r0542_bf_routine` (9 checks), `r0542_bf_e2e` (3,100 fields through `board_compare.sh`, 489 s), `r0542_board_compare_selftest`, `r0542_cores_board_structure`
  and `_selftest`: all passed.
- `verify_quotes.sh` 139 and `verify_quotes_gate1.sh` 306: see the commit (their one working-tree check passes only on a committed tree).
