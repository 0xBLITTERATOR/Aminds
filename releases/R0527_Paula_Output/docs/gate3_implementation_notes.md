# R0527 — Gate 3 implementation notes

**Model in force: Sonnet** (Sonnet 5.5, `claude-sonnet-5-5`; the Gate Model Policy default, decided once at Gate 0; Gate 3 stays on Sonnet, no escalation: no `src/` line changed, so none of the Release Document's re-decision triggers fired). Date 2026-10-06. Specification: `specs/paula_output.md` revision 3, against Amendment A1 to ADR-0067 as ratified the same day ("ratifico A1 ad ADR-0067, A sì"). Logs: `logs/r0527_*`. Build directory `build-r0527`, configured from `build-r0530`'s cache (Release; the ROM and diskette paths). **Nothing committed.**

## What was written (and where)

| file | what |
|---|---|
| `tests/check_component_observation.sh` | rule **R15 (a)–(h)** in row (8) (Perl subs `r15`, `r15_cmp`, `r15_files`, `r15_norm`, before `eprof_expiry`; the wiring in row (8) after R12), the header (row (8) line, the R15 paragraph of RULES, "(c) … restated for Paula by R15", item (i)'s P1–P8 sentence, the mutation-testing paragraph), the row's PASS text |
| `tests/host/mutate_paula_backedge.sh` | the runner: **P01–P35** and controls **PN1–PN5**; each mutant must fail row (8) with `R15 (<letter>)` in its message |
| `tests/host/test_paula_flag.c` | **T-FLAG**, the six reads of the flag (S1–S6) |
| `tests/host/test_paula_reset_storm.c` | **T-RPA3**, the reset storm (63/64 run, the 65th terminal, permanence, recovery) |
| `tests/host/t_open_eq.sh`, `t_idle.sh`, `t_blind.sh`, `t_tail.sh`, `common.sh`, `run_differentials.sh`, `silent_control.py` | the four differentials (Gate 4 instruments, not in `verify`) |
| `tests/host/patches/` | the Gate 0 scratch patches re-homed: `patch_x1_instrument.pl`, `patch_x2_stamped_stream.pl` (**with the checkpoint line**, below), `patch_x2_exact_total.sh`, `patch_x3_never_idle.pl` (new file for X3's one line), `patch_x4_barrier_chain_and_blind.pl`, `patch_x6_poison_tail.pl`, `patch_x6_poison_head.pl` |
| `tests/host/mutate_paula_code.sh` | the code mutants **JP01–JP11** (spec §6), run against the instruments claimed to kill them |
| `CMakeLists.txt` | `test_paula_flag` and `test_paula_reset_storm` (link `aminds_machine`), their `add_test` lines (`paula_flag`, `paula_reset_storm`) and two `verify` echo/run pairs. **Nothing else**: no image target, no source list, no flag |
| ADR-0067, `docs/adr_history.md`, the Release Document | Job 1 (the ratification applied) |

`git diff --stat 3ebcf283 -- src include tools reference golden` prints nothing: **no `src/`, `include/`, `tools/` or `reference/` change**, none found necessary.

## Findings and deviations from the specification (each a difference, not an adjustment)

1. **R15 (h) and PN4 disagreed in the spec; resolved in the implementation, not by weakening a pin.** Spec §2 (h) spells the status condition `st != AM_OK || p->cursor.serial == s`; spec §4 PN4 requires that renaming the local `p` of `bus_pa_through` passes. Both cannot hold literally. The check takes the pointer's name from the one declaration that (g) pins (`am_paula_t *<name>` in `bus_pa_through`) and builds the expected condition and the receiver set from it (receivers: `paula`, `p`, and that name). A rename passes (PN4); every other edit of the condition fails (P33–P35). Same for (b)'s `cursor` receivers.
2. **(c)'s "controlled statement" is compared after whitespace collapse and block-unwrapping**, so `{ return AM_ERROR_CAPACITY; }` and `return AM_ERROR_CAPACITY;` are the same; the receivers of the flag are the Paula-pointer set of item 1.
3. **Two sub-assertions the spec text implies were added:** (b) fails if `am_denise.c` names `paula` in code; (c) checks that the one assignment in `am_paula.c` is `= 1u`.
4. **T-OPEN-EQ's checkpoint line.** Gate 0's X2 printed the 2^20-sample checkpoints with a line the scratch copy on file (`docs/gate0_scratch/x2_stamped_stream_and_defer.pl`) does not carry (`x2_results.txt`: "+ the checkpoint line"). It is re-written in `patches/patch_x2_stamped_stream.pl` (`R0527-X2-CK <samples> <hash>`); it changes nothing else. The expected common prefixes (13, 12, 6) and every other figure reproduced.
5. **T-OPEN-EQ's deferred pool is 512 records for all three titles** (the exact-total recipe's own setting), not 512 / 64 / 64 as spec §5 says for the checkpoint run; the pool size does not change the stream, and the one run per title serves the checkpoints, the exact total and the open share.
6. **The old runners' premises.** R0530's `mutate_irq_level.sh` controls **CTL-UNCHANGED** and **CTL-NEXTCCK** are built from "HEAD's sources (before R0530)" and "HEAD + a patch": HEAD is now post-R0530, so CTL-UNCHANGED reports *SURVIVED* (nothing to fail) and CTL-NEXTCCK's patch is "reversed or previously applied" and does not apply. That is a premise of that runner (valid at R0530's own Gate 3/4, before the fix was committed), unrelated to R15; **not edited** (R0526's M22 precedent would amend it where it lives; Francesco's call whether to retire the two controls). ML0 (the control) and **ML1–ML13 all killed** as named.
7. **`/tmp` is 100 % full** on this machine (7.7 GB of it is `…/bb2d4b3e-…/scratchpad` — R0530-era acceptance trees, not touched). Consequences: all my scratch work lives in `/home/francesco/r0527_tmp` (`TMPDIR`); and two older tests hard-code `/tmp` (`test_complete_hash`'s T3 uses `/tmp/r0521_t3_*`), so `verify` was run **inside a private mount namespace with `/tmp` bind-mounted to that directory** (`unshare -m -r`; the real `/tmp` is untouched). Running as the namespace's root rather than as the user is the one difference from R0530's `verify`.
8. **`docs/check_citations.py`** (Gate 4 item 8) already fails at HEAD on **four line numbers into `INDEPENDENT_COMPONENTS_MILESTONE_STATE.md`** (`:96`, `:111`; the quotations are present at `:86-97` and `:101-112`): R0528's Gate 0 edited that file after revision 3. Noted in `docs/adr_history.md`; to be re-pointed at the freeze's text pass. Not touched here (the file is R0528's, and the ratified text stays as ratified).
9. **Check run time:** 0.97 s (0.37 s at Gate 1: R15 walks every `.c` of `src/` and `tools/`; the same order).

## Results

**R15 and its runner** (`logs/r0527_mutate_paula_backedge.log`, final text of the check): controls PN1–PN5 as required; **35 of 35 mutants killed, each with row (8) failing and its own letter** (P01–P08 (a), P09–P17 and P31 (b), P18–P22 (c), P23 (d), P24–P26 (e), P27–P28 (f), P29–P30 (g), P32 (a), P33–P35 (h)). `check_component_observation.sh`: 17 `[PASS]` lines, 0 `[FAIL]`.

**The older runners, unedited** (`logs/r0527_r0524_mutations.log`, `_r0525_`, `_r0526_`, `_r0529_`, `_r0530_mutants.log`): R0524 **58 + 17 = 75** all killed; R0525 **62 + 8 = 70**; R0526 **42 + 8 = 50**; R0529 **29**; R0530 ML0 control passes, **ML1–ML13 killed** (item 6 for the two controls).

**Tests in `verify`** (`logs/r0527_ctest.log`, `ctest -j2`: **216 of 216 passed**, including `paula_flag` and `paula_reset_storm`): T-FLAG 21 assertions and T-RPA3 12, all as derived — no expectation needed correcting.

**The four differentials** (`logs/r0527_t_open_eq.log`, `_t_idle.log`, `_t_blind.log`, `_t_tail.log`; `run_differentials.sh`): **T-OPEN-EQ 23 PASS**, **T-IDLE 15 PASS**, **T-BLIND 15 PASS**, **T-TAIL 13 PASS**, 0 FAIL, every Gate 0 figure reproduced on the committed tree: host totals and stamped-stream hashes `8dddc395f153d836` (14,164,800) / `013f8bdf1bcc85f1` (13,282,107) / `9652ae6cee1208f4` (6,639,750); 13 / 12 / 6 common checkpoints identical; the line-boundary run's hash at the host's exact total equal on all three; its open share 3.59 / 3.33 / 0.83 % (≤ 3.6 %: *State of the Art* 508,392 of 14,164,800 has 0.01 point of margin, *Capricorn One* 442,927 of 13,282,107 = 3.3347 %, printed 3.33 % by the test, which A1 and Gate 0 write as 3.34 %: a rounding slip of the documents, not a difference of the figure); X1 margin `min_free_slots 8`, `max_pending_after_process` 4 / 3 / 3; T-IDLE calls 13,390,896 → 81,472,785, 16,291,147 → 98,305,602, 8,487,267 → 360,836,220; T-BLIND chains `a89174040b58e68a` (3,993,600), `be5155802e6a2b05` (3,744,735), `4a1b0497da8984ee` (1,872,000) equal, the audio hash differing from golden in 11,115 of 12,800 and 11,021 of 12,000 fields (*Workbench 1.3* silent: computed, 0 of 6,000, **recorded as carrying no control**); T-TAIL: the tail-poisoned runs identical, the head control's `--out` text (`logs/r0527_t_tail_control.log`) carries `ERROR machine line failed at field 0`.

**Code mutants JP01–JP11** (`logs/r0527_mutate_paula_code.log`; the unmutated control passes T-FLAG, T-RPA3, R0519's `test_paula_output` and the check): JP01–JP06 killed by **T-FLAG** (S1–S6); **JP07 killed by R0519's `test_paula_output`** (frozen group (d), as spec §6 expected [derived] — and by T-FLAG's S6 as well); **JP08 killed by R0519's test and by R14 (b)** of the check; **JP09 killed by T-RPA3 (a compile-time kill: its `_Static_assert` on 2 × 64) and R0519's group (c)**; **JP10 killed by T-RPA3 and R0519**; **JP11 (the idle shortcut always true) killed by R0519's `test_paula_output` and by the exporter on *Workbench 1.3* (600 fields: the F lines differ from golden)**: none survives.

**`verify`** (`logs/r0527_verify.log`, inside the `/tmp` namespace of item 7): **30,881 `[PASS]` lines, 0 `[FAIL]`**, ends `Built target verify`; lines containing PASS: 31068 (R0530: 31035); R0530's `[PASS]` count was 30,848, and 30,881 = 30,848 + 33, exactly the 21 + 12 assertions of T-FLAG and T-RPA3 (the check's rows keep 17 `[PASS]` lines, their text grew).

## Images

**No board image changes and none is rebuilt** (`build-r0530-rpi4`, `build-r0530-bench-rpi4` stay the images of this tree). The images' inputs are `src/`, `include/` and `tools/`, of which none changed (empty diff above); this release's edits are `tests/check_component_observation.sh` (a host script, in no image), `CMakeLists.txt` (two host test executables linked to `aminds_machine`, their `add_test` and `verify` lines: no image target's sources or flags) and files under `releases/R0527_Paula_Output/`. No sitting, nothing on the physical Raspberry Pi 4.

## Left for Gate 4

R0517's `acceptance.sh` (the Oracle at ε = 0), the build-to-build `cmp` of `--rows`/`--barriers` against `build-r0530/refexport_new`, `check_citations.py` after the state-file line numbers are re-pointed (item 8), the freeze's register rows.
