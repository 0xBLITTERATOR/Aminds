# R0555 — Gate 3 implementation notes

- **Model:** Opus 5.5 (`claude-opus-5-5`), the `gate-new-mechanism-implementation` subagent, as his Q5 a chose (rule 14 deviation from
  the Sonnet default, recorded). No fallback was seen.
- **Authority read:** Manifest v2.2 and its covering note; ADR-0085 rev 5.1 (RATIFIED 2026-11-09, *"R0555: Q1 a, Q2 a, Q3 a, Q4 a, Q5 a,
  Q6 a"*); the Release Document; `docs/research/r0555_spooky_rt/gate0_findings.md` (F1-F13) and the prototype patch (evidence, not
  copied); Gate 2 attempts 1-5; `CLAUDE.md`, `SIMD_PATHS_MILESTONE_STATE.md`, `CONCURRENT_RELEASE_PROTOCOL.md`.
- **Base:** `r0555-gate3` at `f8cd771b` (R0555's documents plus R0556's final code; R0556 FROZEN since at `dabf1c90`, src identical).
- **The specification**, written before the tests and the code: `specs/denise_behind_by_the_queue.md`.

## 1. What was implemented (ADR-0085, group by group)

| ADR | where | what |
|---|---|---|
| D2.1 | `am_machine.c` | `machine_merge` and its step-end call removed; the deferred boundary keeps `am_bus_den_wait(bus, S+k-2)` (row delivery) and merges nothing |
| D2.2-D2.6 | `am_bus.c` `am_bus_clx_read_sync`; `am_memory.c` `custom_read_word` | the merge at the CLXDAT read: `den_serial < 3` returns; bound `den_serial - 2`; the wait (`merge` on cores, the replay on the deferred schedule, nothing on the serial one); the take under core 0's lock on cores; the reset filter; E1's OR into `clxdat` and `clx_merged`. A stall raises `den_record_overflow` and merges nothing; the step returns `AM_ERROR_WORKER_STALLED` (unchanged path). One call site, immediately before `am_chipset_custom_read_effect` for the CLXDAT select; a no-op with `memory->bus == NULL` |
| D3 | `am_bus.c` | no wait at a wrap (`am_bus_cores_step_end`); `bus_den_close` no longer sets `wrap_pending`/`wrap_serial` (members kept, D2.9); `ww`, `wws` read 0 |
| D4.1, D4.8 | `am_present.h` | `AM_PRES_ROWS` 1,024; `AM_PRES_MARKS` 2,048 and `am_pres_mark_t`; the words `mk_w`, `mk_r`, `mk_last`, `mk_so`, `inline_req`, `in_adv`, `pulled`, `hold_at`, `entry_epoch`; `_Static_assert(AM_PRES_MARKS >= 4 AM_DEN_POOL + 7)` in `am_bus.c` (where `AM_DEN_POOL` is visible) |
| D4.2 | `am_bus.c` | the cores drain exactly when `bus->cores != NULL && cores->started` (P and S fields); `am_bus_cores_start` also refused unless `row_r == row_w` (Amends row 24) |
| D4.3 | `am_bus.c` `am_bus_present_mark`, called by `am_machine_step` immediately before `am_bus_present` | the push with its three cases; a full ring raises the capacity flag; it calls no drain |
| D4.4, D4.7 | `am_bus.c` `am_bus_present` (its cores branch) | (i) hold; (i') one `am_bus_deliver_rows` before `draining`, which records `pulled` (acquire) before its first peek; bound = max(`pulled`, the newest undelivered log row); (ii) groups `close <= bound` (samples by the wrap-safe `(int32_t)(smp - smp_r) > 0`, rows `serial <= close`, each `on_frame` after its `on_line`), the hold after a group with a field end; (iii) the remaining samples, no row. With `inline_req`: no hold, no pull, the groups `close <= bound`, then the oldest remaining group's samples (`smp_w` if none) and every log row |
| D4.5 | `am_bus_pres_entry` (the ADR's `bus_pres_entry`) and its six callers | `entry_epoch++` after the refusals of the step (when `in_adv == 0`), the line advance, the reset, the display and audio attach/detach; `in_adv` set after the line advance's refusals and cleared on both of its return paths that follow (a no-op with no log) |
| D4.6 (c) | `am_bus_display_attach`/`_detach`, `bus_audio_change` | `drain-sink` (audio's new), then every group ignoring the hold - see 2.2 |
| D4.2 / Amends 13 | `am_machine_cores_set_class` | at S -> P, `pub = den_serial - 1` release-stored |
| D6 | `tools/refexport/refexport.c` | `ev_field` (the watch's FIELD) in the event predicate, the SKIPPED-late test and the E line (`RX_NEW_MACHINE`, every schedule); `goto rx_read_field` after a `/KBRST` reset when `field_done`; the cores log line `r0555: inline_drains N row_peak N smp_peak N merge_entries N wws N` (log only, never the manifest) |
| D7.1 | `src/hal/rpi4/main.c` `ks_boundary` | `am_fb_rpi4_fc_publish_closing(&g_fb, &g_flip_shared.pub)` under `if (g_fc_active)`, inside `#ifdef AM_CORES_FLIP_CUT` |
| D8.1 | `guest.c`, `board_cores.[ch]` | the stage brackets `am_machine_cores_set_class` with `board_cores_k_switch_begin/end` (CNTPCT); the `[CK]` line gains ` sw=N/T` after ` mw=`; `tests/target/k_allp_rule.py` adds T to W |
| D8.2 | `src/hal/rpi4/CMakeLists.txt`, `board_cores.c` | `AMINDS_CORES_K_ALLP`: refused without `AMINDS_CORES_K` (so with the shipped options, which refuse K); `AM_CORES_K_ALLP=1` defined in the K block; the banner token `cores-k-allp=on`; `board_cores_k_class` returns 1 |

`am_bus_t` and `am_machine_t` gained no member (D2.5). The OFF (non-`AM_CORES`) build carries D2.1-D2.3 and the log's new size and words;
the drain behind Denise is `AM_CORES` code, so the OFF drain's text is unchanged (R0541's CS7 holds with R0555's declared hunks,
`tests/host/declared/`).

## 2. Implementation readings, declared (no design decision taken)

1. **`bus_pres_entry` is spelt `am_bus_pres_entry`**: `am_machine.c` calls it, and the repository's non-static bus functions carry the
   `am_` prefix. It is the one writer of `entry_epoch` (R17 pins it).
2. **D4.6 (c)'s "every group, ignoring the hold"** is, inside the ratified call graph (one textual `am_bus_present` in each of the four
   functions; R16 (b) unchanged), `do { am_bus_pres_entry(bus); am_bus_present(bus); } while (bus_pres_held_work(bus));` - after
   `drain-sink` every close is replayed, so each call delivers at least one group and the loop ends. No new log word.
3. **The hold, the marks and the entry are written only in `AM_CORES` code.** The words exist in every build (the log is one header);
   on a machine that cannot start cores the drain is today's (D4.2), so the OFF drain's text, and R0528's mutants of it, are unchanged.
4. **D8.1 as a HAL bracket and a K token.** `am_bus_t` gains no member (D2.5) and `ww_t` must read 0 (D3.3), so the machine records no
   `drain-switch` ticks; the stage times the call (CNTPCT) and the K line prints them as ` sw=N/T` (calls/ticks), optional in the grammar so
   the pre-R0555 captures still parse; the reader `tests/target/k_allp_rule.py` adds T to W. On the all-P image no switch runs (`sw=` counts
   the no-op calls of `set_class(P)`).
5. **D8.2's refusal**: `AMINDS_CORES_K_ALLP` needs `AMINDS_CORES_K`, which the shipped options refuse (it is a deny term of the default and
   refused with the flip core), so the option is refused with the shipped options by construction.
6. **A seventh cores library**, `aminds_machine_cores_switch_check` (`AM_CORES AM_CORES_SWITCH AM_CORES_CHECK`), for T-CLX's SWITCH+CHECK
   case (D11, M19); CS10 amended where it lives.

## 3. Tests first

The new tests were compiled against the UNCHANGED tree (`f8cd771b`'s libraries) and run before any `src/` change
(`tests/host/tests_first_r0555.sh`; record `docs/gate3_evidence/tests_first.txt`):

| test | against the unchanged tree |
|---|---|
| T-CLX | 1 FAIL - the deferred run (a test-authoring bug, below); the other schedules agree on v2.1 too (its merge at the boundary is schedule-independent), so T-CLX's power against v2.1 is the v2.1 comparison, not this run |
| T-CLXSEQ | 1 FAIL - 241,767 merge-wait entries (v2.1: one a boundary) against the 300,000 asserted (v2.2: one a read) |
| T-MARKS | DOES NOT COMPILE - the log has no `mk_r` |
| T-HOLD | 1 FAIL - (b): no chained hold (v2.1's wrap and merge waits keep Denise within two lines) |
| T-PFULL | PASS (12 checks) - a robustness test: v2.1's drain is also stream-exact |
| test_counters | DOES NOT COMPILE - the log has no `mk_r` |

## 4. Test-authoring bugs found and fixed (recorded, not silently corrected)

1. **T-CLX's deferred run used a pool of 8 records** - the blit's long steps closed more than 8 lines, the pool filled and the run stopped
   after 3 reads. Pool 1,024 (as R0541's T-FA).
2. **The CLX ROM's read count took `a0` before the guest had loaded it** (a garbage pointer: "2147614720 reads"). The guest now stores its
   pointer at `$000F0` after every read, and the harness reads that.
3. **T-PFULL asserted the row peak at 1,024 on run F** - under load (ctest -j2) Denise lagged inside the step, the SAMPLE ring filled first
   and the rows peaked at 987. The construct is a full ring, either one.
4. **The v2.1 comparison's cascade rule** was "the read after a differing read": a crossed read whose OR happened to be equal (read 208)
   still takes lines U+1..L-2 early, so the next read differs. The rule is now next(crossed or differing).
5. **T-HOLD's identity runs took 2 s** while the runner's limit was 900 s, so a mutant that loops in the sink change's drain (M14, M18)
   cost 15 minutes each; the limit is 120 s.

## 5. Frozen tests and checks amended in place (each marked `[R0555 / ADR-0085 ...]` where it lives, with "Was: ...")

D11's list: R0541 `test_cores_merge.c` (the guest reads CLXDAT; the policies at `den_serial - 2`), `test_cores_fa.c` (F lines by content,
`ww = 0`), `test_cores_stall.c` (merge and lock on a CLXDAT-reading guest; wrap retired; (a)'s long wait is the final drain-sink),
`test_cores_live.c` (run F's partition is R-EXP-INLINE's; run S's `mw > 0` dropped), `mutate_cores.sh` (9 and 23 retired, 17-18 re-targeted
to the read; 5 and 6 re-targeted to the read's merge and killed by T-CLX; 11's anchor moved); R0542 `test_k_instrument.c` (` sw=`);
`check_cores_structure.sh` CS6 (seven waits; `am_bus_den_wait`'s one caller the read; audio `drain-sink`), CS2 (`pub` stored at S -> P), CS10
(the seventh library; R0555's tests); `check_cores_log_grammar.sh` (`wait=wrap` retired, ` sw=`); `check_denise_process_structure.sh` (14)
(the merge in `am_bus.c`, its caller the read); `check_component_observation.sh` R14 (a), R16 (a), R17 (the cores views' second sink
call sites, the new words' writers, the exporter's counters line); R0528 `test_present_unit.c` T-FULL (a) to run F (1,170 lines) and (b)
to 1,200 lines, with `CMakeLists.txt`'s two descriptions; R0541's `oracle_cores.sh` is superseded for R0555's runs by
`tests/host/oracle_r0555.sh` (D10's rules), its own text kept.

Beyond D11's list, because a ratified rule changed what they assert:
- **R0518 `test_denise_process.c`, R0520 `test_hal_boundary.c`**: their CLXDAT read is now the memory dispatch's pair (the bus's sync, then the
  read effect); R0520's twin-run and reset cases read CLXDAT so that the accumulated mask exists (D2.5).
- **R0522 `test_board_hash.c`**: the AMBAR2 pin of the T7(b) script moves to the v2.2 machine's (`f3708bed...`; the manifest unchanged);
  R0526 `run_reentry.sh`: the bars= tokens against a new pin `ref/reentry_r0555.txt`, everything else still against HEAD's.
- **R0541 `test_cores_reset.c`, `test_cores_sinks.c`, `test_cores_switch.c`, `cores_harness.h`** (a new helper `hx_fl_prefix`): the
  delivery-point comparisons (ADR-0079 D2.6 (c)) become order comparisons (D1.3 (c), Amends row 22); the drivers read after a reset and
  after a sink attach (D4.6 (b), (c), D6.2); T-SWITCH's stall is reached through a worker that replays only in full-queue waits.
- **R0542 `test_den_worker_asm.c`, `test_den_worker_asm_w32.c`**: the F-line digest without the step, the last F line read after the final
  detach; W32's forced-wait pair valid on `fqw > 0` (D10.4, Amends row 21, his Q3 a). W32's (6) "THE NECESSITY: at depth 256 the hold
  cannot fill the queue" is no longer true: with v2.1's two waits gone the hold fills the queue at depth 256 as well (fqw 344,161 in the
  first run); amended to the v2.2 fact. **An observation for Gate 4, not decided here:** ADR-0081 A1 D18's reason for the W image's depth
  of 32 rested on v2.1's waits; under ADR-0085 a forced-wait image at depth 256 would also exercise `fq`.
- **`check_smp_barrier.sh`** B12 (`am_present.h`, `am_memory.c` held by CS7 with R0555's declared hunks; the observation check's pin moved);
  **`r0542_frozen_view.py`** (a sixth layer: R0555's declared patch of the board CMakeLists); **`check_cores_default.sh`** CD1 (that layer)
  and CD7 (`AMINDS_CORES_K_ALLP` exempt: it needs K, a deny term); **R0541 `off_preprocessed_identity.sh`** (R0555's five declared hunks).
- **The other mutant runners in verify**, re-run: R0542 `mutate_bf.sh` - Q1 ("the flag tested once per line") was a DECLARED EQUIVALENT
  because the wrapping step waited for its records (ADR-0080 D7.4); with that wait gone it is a real mutant and `test_bf_e2e` kills it, so
  it moves to the kills (the runner had failed on "a declared equivalent was killed"; `test_bf_e2e.c`'s comment annotated). R0542
  `mutate_fw_hold.sh` - H2 ("the hold's time bound removed") was killed by core 0's per-line merge wait expiring under Delta_h; under
  ADR-0085 the merge waits only at a CLXDAT read, which the runner's State of the Art input never executes, so H2 is not observable there:
  DECLARED and counted apart (the quiet exit still matters for a W image on a title that reads CLXDAT, D9.3 - untested by any input in
  scope; recorded). R0543 `mutate_default_flip.sh` - its scratch copy now takes R0555's declared directory (CD1's new layer). The others
  (R0542 7c, K instrument; R0543 7d; R0546's three; R0550's) pass unedited.

## 6. Findings for Francesco (reported, not decided)

**[DECIDED 2026-11-10: D1 a, Amendment A1.1, RATIFIED.]** **G3-F1 - D4.9's partition claim does not hold at a sink change with a field end pending.** D4.9 says the field partition at every driver read
is the serial schedule's except in R-EXP-INLINE's construct. D4.6 (c) says a sink change delivers every group, ignoring the hold. With Denise
behind and a field end pending, a mid-run attach or detach delivers that field end and the lines after it in one call, so a driver that reads
after the call sees one F line where the serial run has two reads (seen in R0541's T-RESET (e2), amended to compare the rows' chain). Not
reachable by the shipped drivers (the board attaches its sinks before the cores start; the exporter detaches at its end, where D10.2 already
counts the excess). D4.6 (c) is implemented as written. Options: (a) annotate D4.9 ("except at a mid-run sink change"); (b) make a sink
change honour the hold for the incoming read (a design change).

**[DECIDED 2026-11-10: D2 a, Amendment A1.2, RATIFIED; fixed, section 13.]** **G3-F2 - the inline drain's bound admits groups whose rows are still being pulled (D4.7, D4.4 (i')).** D4.7 computes the inline drain's
bound "as in D4.4 (i')": max(`pulled`, the newest log row). `pulled` guarantees that every row of a serial <= `pulled` is in the log only
once that `am_bus_deliver_rows` call has finished; an inline drain triggered by a row push runs INSIDE that call. Groups with close <=
`pulled` whose later rows are still in Denise's ring are then delivered and their marks consumed; the rows pulled after them belong to no
pending group, wait for the next group's delivery (late, outside their group) or, at a sink change or the run's end, are never delivered to
the outgoing sink. Evidence: `tests/host/pfull64.sh` - T-PFULL built with the 64-row log (R0528's test-only override): with the held worker,
run B's cores run delivers 3,057 rows and 9 field ends against the serial run's 3,120 and 10 (63 rows and a marker left in the log after the
final detach); run F likewise (2,433 against 2,496). **Reach:** only where the row ring fills during a pull, i.e. R-EXP-INLINE's construct;
`inline_drains = 0` on the four titles (section 8), so the acceptance set and *Spooky Town* are unaffected. A naive fix (the inline bound from
the log's rows alone) was tried in scratch and breaks the audio-only case (no row bounds a group) - not committed. Options: (a) for an inline
drain triggered by the row ring, bound = the newest log row (every row below the one being pushed is in the log), and max(`pulled`, newest)
for the sample ring's (a D4.7 amendment); (b) leave it and widen R-EXP-INLINE's register row (per-sink streams not exact in the construct);
(c) another mechanism. **Consequence for D11:** M13 (the inline drain stopping at an unreplayed close) is not killed: with 1,024 rows its
branch is unreachable (Denise at most 255 records behind, so a full ring always holds a replayed close), and the 64-row build that reaches
it fails unmutated by G3-F2.

## 7. Mutants

**R0555's M1-M20** (`tests/host/mutate_r0555.sh`; `docs/gate3_evidence/mutate_r0555.txt`): **20 of 21 killed**, M13 survives (6.2, G3-F2).
The first run (`mutate_r0555_first_run.txt`) killed 17: M5, M9, M10 and M13 survived it, and the killers were then strengthened:

| mutant | first run | now killed by |
|---|---|---|
| M5 the push after the drain | survived T-HOLD: every group is delivered one read later with the same content and partition | T-HOLD (h): in S fields every F line is closed at the serial run's step (D4.9's latency bound, deterministic there) |
| M9 the boundary merge kept as well | survived T-CLX: an extra merge of lines <= den_serial - 2 changes no value a read returns | T-BARPIN: R0526's re-pinned barrier hashes (a programme that reads no CLXDAT; the boundary merge changes `clx_merged` at the barriers) |
| M10 the filter's key read stale | survived T-CLX v2.1: Denise clears her accumulators when she replays a reset, and the CLX ROM read nothing between | T-CLX v2.1: the CLX ROM now turns collisions on for two lines before its RESET and reads twice right after each reset, with CLXCON $0FFF and no window - only pre-reset bits can reach those reads |
| M13 | survived T-PFULL | not killed - see G3-F2 |

Every other mutant was killed at the first run by the test D11 names (M14, M18 and M20 by T-HOLD hanging in the sink change's drain loop:
a hang to the limit is a kill, as in R0541's runner).

**ADR-0080's mutants** (R0541's `mutate_cores.sh`, amended; `mutate_cores_r0541.txt`): **26 of 26 killed** (9 and 23 retired; 17-18
re-targeted to the read; 5 and 6 to the read's merge, by T-CLX). Mutant 19 (the reset's Paula sync omitted on cores) survived the first
run - its kill had been the delivery point, which D1.3 (c) moves - and T-RESET (a3) now checks ADR-0067 D3 (iv) where it acts (Paula idle
and every sample taken when the reset returns); the re-run kills it.

**R0528's code mutants** (`mutate_presentation_code.sh`, re-run as D11 asks, with JC5's second anchor matching both drains and the v2.2
exporter as its base; `r0528_mutate_presentation_code.txt`): 7 of 7 killed, JC7 declared equivalent as before.

## 8. The Oracle, the goldens and the counters

`tests/host/oracle_r0555.sh` (D10's rules; `docs/gate3_evidence/oracle_r0555.txt`), build `r0555-g3-build` (src at `f4fa4e33`, unchanged
since):

| title | fields | F lines vs golden | S, END | frames / audio vs the Frozen Reference | barriers | rows, audio | cores counters (c1 / c2) |
|---|---|---|---|---|---|---|---|
| State of the Art | 12,800 | equal, serial and both cores runs | equal | VERDICT PASS / PASS | serial a prefix of cores (3,993,600 of 3,993,601); c1 = c2 on the common length | serial a prefix | ww 0, mw 0, inline 0, rows 376 / 351, samples 1,576 / 1,575, fqw 3,476 / 3,823 (informational) |
| Capricorn One | 12,000 | equal | equal | PASS / PASS | prefix; c1 = c2 | prefix | inline 0, rows 231 / 236, samples 908 / 908 |
| Workbench 1.3 | 6,000 | equal | equal | PASS / PASS | prefix; c1 = c2 | prefix | inline 0, rows 256 / 256, samples 906 / 906 |
| Spooky Town | 18,500 | cores = serial (no golden) | END equal | PASS / PASS | prefix; c1 = c2 | prefix | inline 0, rows 256 / 256, samples 930 / 940 |

- The `/KBRST` case (c): F, S and END equal; E, rows, audio and barriers the serial run's as a prefix. T-EXP-EV (E): on the three titles
  with R0522's script, `refexport_new`'s E lines carry the Reference exporter's field and line at every event; the cores E lines continue
  the serial ones; the F lines equal.
- The script's exit is 5: every check holds and `rcm` (the worker's largest per-replay CPU time, a host measure) is above 100 us on the
  loaded host - a FINDING as at R0546-R0551, reported, not an epsilon failure.
- **The counters on the step driver** (`tests/host/counters_r0555.sh`, `counters.txt`; no injected delay): the longest step M = 194 lines on
  State of the Art, 1 on Capricorn One and Workbench 1.3, 13 on *Spooky Town* - **M <= 270 holds** (D4.7's premise); cores peaks: rows
  236 / 48 / 106 / 51, samples 994 / 273 / 613 / 274, pending marks 438 / 154 / 346 / 156, inline drains 0, overflow 0 - **within 857,
  3,428 and 1,031**. No bound of D4.7 or D4.8 is exceeded on the acceptance set or *Spooky Town*.

## 9. Liveness, the board, sizes

- **D10.5's pthread proof** re-run (`test_cores_live full`, the check library; `liveness_t_live_full.txt`): T-LIVE-2 (run B, 585 lines,
  the worker held: 3,489 forced waits, P1-P3 held, output equal), T-LIVE-3 (run F, 1,170 lines: 1,617 forced waits), T-LIVE-4, the litmus,
  and T-LIVE-1's 16 seeded titles: 26 checks, 0 failures (14 rcm findings, a host measure). T-CLX, T-CLXSEQ (2,000 fields, 624,011 barriers
  equal, 541,022 read waits), T-PFULL and T-HOLD ran under the delay generator with P1/P2 at every wait (the check libraries), all PASS.
- **The board** (`tests/target/build_r0555_images.sh f4fa4e33`, scratch only; `board_images_f4fa4e33.txt`): the shipped configuration on the
  four diskettes (F) and the K instrument with every interval P on *Spooky Town* (`cores-k=on cores-k-allp=on`) build under `-Wall
  -Wextra -Werror` with the absolute toolchain file; `tools/check_rpi4_boot_image.sh` 41 PASS each; the shipped image's `.bss` is
  10,066,160 bytes, below the cores bound 11,963,312 (D4.1; the ADR estimated about 10.19 MB). Nothing was placed in
  `/home/francesco/aminds-target-images/`; nothing was sat.
- `sizeof(am_machine_t)` is unchanged (OFF 1,486,032; ON 5,060,736 - `check_rpi4_boot_image.sh` and R0541's layout test read them).

## 10. Verify on a clean clone

`git clone --no-hardlinks` of `r0555-gate3`, detached at **`2a8944d6`**, TMPDIR outside the clone; `cmake -B build-verify -S .
-DCMAKE_BUILD_TYPE=Release && cmake --build build-verify -j3 --target verify`: **exit 0** (03:03-04:02, 333 steps, 33,185 `[PASS]`
lines, no line beginning `[FAIL]`; `docs/gate3_evidence/verify_clean_clone.txt`, the log's sha256 recorded). R0555's steps (T-CLX, the v2.1
comparison, T-CLXSEQ, T-MARKS, T-HOLD, T-PFULL, T-PUB and the pins, the K rule's selftest) and the amended frozen runners (R0541's
26/26, R0542's fw_hold 9/9 and bf 9/9, R0543's, R0546's, R0550's) are in it.

Three earlier clean-clone attempts failed and are recorded: (1) at `f9d7e8a2` a shell quoting error in a new verify echo (a lone apostrophe
in "D2.4's"); (2) at `d4113901` likewise for parentheses in two amended echo texts (the recipe is unquoted; every recipe line is now checked
with `sh -n`), and `test_clx_dump` missing from verify's DEPENDS (fixed in `d4113901`); (3) at `983c0025` at R0542 A1's W32 (its depth-256
"necessity", section 5) - the local run of the remaining steps then found mutate_bf's Q1, mutate_fw_hold's H2 and mutate_default_flip's
copy list (section 5), all fixed in `2a8944d6`.

## 11. Open for Gate 4

- **His goal, verbatim (2026-11-09, through the session):** *"ok l'obiettivo è spooky a ratio=100 su ogni frame"*. How "ogni frame" is
  read on the board is a Gate 4 reading rule, to be proposed to him before the sitting; it is not defined here.
- **What the ratified instruments can read per field.** The status line gives `ratio` and the audio controller's late count per 5 s
  window (not per field); the all-P K image gives per window `T_P`, `W_P`, `D_1` and `tmax` - the largest per-interval (per-field) T of the
  window's counted fields - and the [CH] histogram of per-field T pooled over the windows labelled 185-200 only. So the instruments bound
  the worst field of each window (`tmax`), and count late fields per window, but **they do not list lateness field by field**; no
  instrument was added (the ADR names none).
- D8.3's closing rule on *Spooky Town* (now with R0556's three HAM scenes doing real work): (a) the all-P K image, every valid window `T_P
  <= B`, `W_P = 0`, `D_1 <= B`, throttled 0 (`tests/target/k_allp_rule.py`, its selftest in verify); (b) the shipped image, `ratio=100` in
  every window after t = 30; (c) his ear.
- `fqw = 0` on the board's K and F captures (D10.3: the board's reading is the rule); the forced-wait pair valid if `fqw > 0` (his Q3 a).
- R-PRES-F13 (*Capricorn One*'s `cdrop`/`frep`, a disclosed difference: his eye decides); R-PRES-LAG-FALLBACK recorded; R-CLX-WAIT,
  R-EXP-INLINE, R-SPOOKY-MARGIN as registered.
- **Findings G3-F1 and G3-F2** (section 6) are decided by ADR-0085 Amendment A1, RATIFIED 2026-11-10 (section 12, section 13); neither
  was reachable by the shipped drivers on the acceptance set or *Spooky Town* (no mid-run sink change; `inline_drains = 0`). *(2026-11-10:
  this bullet said "are his to decide", true only until his "D1 a; D2 a" and "R0555 A1: ratifico". Fixed, not worked around.)*
- The board images are to be rebuilt from the frozen commit at Gate 4 (`build_r0555_images.sh <commit> <out>`), the run sheet in Italian
  with the table kernel / nome log / esito da verificare first.




## 12. His decisions on the Gate 3 findings and the per-frame reading (2026-11-10)

The session put three questions to him (Italian):

- **L**: "ratio=100 on every frame" is read on the shipped image of *Spooky Town*, from power-on to the demo's end (about t = 370). In every 5 s window: the audio window's `aw: late=0` (no paced field ended after its deadline, R0489's per-field form of "below 100"), `ratio=100` and `throttled=0`; and his ear hears no slow-down and no crackles. The all-P K image explains a failure; it does not judge.
  Baseline, read from R0556's capture `r0556_f_spooky.log`:
  - 45 of 76 windows break this rule, with 9,892 late fields;
  - the worst stretch is t = 300-350, up to about 3 s behind.
- **D1** (G3-F1): (a) annotate D4.9 to exclude a mid-run sink change, or (b) change the design. Recommended: a.
- **D2** (G3-F2): (a) fix the inline drain's bound now, by an ADR-0085 amendment ratified before the images are built, or (b) leave it and widen R-EXP-INLINE. Recommended: a.

His reply, verbatim: *"R0555: L sì; D1 a; D2 a, apri R0557"*.

So L is the reading rule of R0555's Gate 4 sitting. D1 and D2 go into ADR-0085 Amendment A1, which is drafted, proved in scratch and brought to him for ratification before any `src/` change and before the board images.

**Amendment A1, 2026-11-10.** D1 a and D2 a were drafted as ADR-0085 Amendment A1 (`docs/adr_0085_a1.md`), proved in a scratch copy
(`docs/gate3_evidence/a1_*`) and **RATIFIED by Francesco: *"R0555 A1: ratifico"*** (as received). **G3-F1 is decided** (D4.9 annotated,
no code). **G3-F2 is decided and fixed**: `pulled` is stored when `am_bus_deliver_rows` completes (A1.2); T-PFULL64 joins verify; M13 is
killed by it and M21 is added (A1.4). The A1 implementation's runs are section 13.


## 13. Amendment A1 implemented and re-run (2026-11-10, Opus)

**The code** is `gate3_evidence/a1_prototype.patch`, applied as proved (commit `c0af293d`): `am_bus_deliver_rows` loads
`replayed_serial` into a local before its first peek and stores it into `log->pulled` after its last row (A1.2), inside `#ifdef AM_CORES`.
The serial build is untouched: `off_preprocessed_identity.sh` PASS with no declared hunk moved (A1 is `AM_CORES`-only, so CS7's declared
set needs no change - the "make the declared hunk exact" step had nothing to make).

**Wired:** T-PFULL64 (`tests/host/pfull64.sh`: its own configure with `-DCMAKE_C_FLAGS=-DAM_PRES_ROWS=64u`, `test_cores_pfull` built and
run there) is a verify step and the ctest `r0555_pfull64`; `mutate_r0555.sh` configures the 64-row scratch build once, M13 now names
T-PFULL64 and M21 (A1.4: `pulled` stored at the start again) is added; the spec amended in place (C8; M13, M21, T-PFULL64 rows). Every
verify recipe line passes `sh -n` (700 of 700).

**R0541's and R0528's mutants:** A1 changes no line any of their anchors names (R0541's `mutate_cores.sh`: 16 `am_bus.c` anchors, none
on A1's lines; R0528's `mutate_presentation_code.sh`: its `am_bus.c` anchors are in the append/drain loop, unchanged). Both still run
inside verify (the clean-clone verify below), not re-run separately.

**Mutants** (`gate3_evidence/a1_mutate_r0555.txt`): the identity run passes every named test (T-PFULL64 included); **22 of 22 killed**
(M1-M21, M11 in its two halves a and b): M13 and M21 both by T-PFULL64. Before A1: 20 of 21, M13 a survivor (G3-F2).

**The Oracle** (`gate3_evidence/a1_oracle_r0555.txt`, the four titles, the build at `c0af293d`): epsilon = 0 on *State of the Art*,
*Capricorn One*, *Workbench 1.3* and *Spooky Town*; the goldens equal; 82 PASS, 0 FAIL; exit 5 as before (the rcm FINDING, a host
measure, D10.3). Against the pre-A1 run (`oracle_r0555.txt`) the only lines that differ are the host-timing ones: the cores runs'
lengths past the serial prefix, `fqw`, wait ticks, `rcm`, the row peaks (largest 372 <= 857), and the cores manifest hashes that carry
them; every equality line is the same.

**The counters** (`gate3_evidence/a1_counters.txt`): every bound holds; `inline_drains` 0 and `overflow` 0 on the four titles; the
cores peaks (rows <= 194, samples <= 774, marks <= 140) are within D4.7's and D4.8's bounds (857, 3,428, 1,031). They differ from the
pre-A1 run's (`counters.txt`, rows <= 236) because the host's interleaving differs run to run; the serial lines are identical.

**Verify on a clean clone** (`gate3_evidence/a1_verify_clean_clone.txt`): `git clone --no-hardlinks` of `r0555-gate3`, detached at
`3ceb4efd` (the commit above, with the A1 code at `c0af293d`), TMPDIR outside the clone: **VERIFY EXIT 0**, 334 steps (333 before A1,
plus T-PFULL64), 33,212 `[PASS]` lines, no line beginning `[FAIL]`, 10:06 to 11:06. T-PFULL64 in it: 27 checks, 0 failures. R0541's
`mutate_cores.sh` 26/26 killed and R0528's runners, inside verify, as before.

**The Gate 4 board images** (`gate3_evidence/a1_board_images_3ceb4efd.txt`): `build_r0555_images.sh 3ceb4efd <out>` into
`/home/francesco/aminds-build/r0555-g4-images/` (a scratch directory; nothing placed in the delivery directory, nothing sat): F x4 (the
shipped configuration on *Spooky Town*, *State of the Art*, *Capricorn One*, *Workbench 1.3*), H x2 (the board-hash image with the cores,
the board Oracle, on *Capricorn One* and *Workbench 1.3*, R0556's recipe, its id `3ceb4efd245a`), K-ALLP (*Spooky Town*); every image's
configure line and banner tokens checked and `tools/check_rpi4_boot_image.sh` 41 PASS on each (.bss 10,066,184 bytes on F, bound
11,963,312); `build-r0555-cmp` (`refexport_new`, `oracle`) from the same clone, `refexport_new --version` naming `3ceb4efd245a`. The set
carries R0556-BOARD's rows 2-6 (F on the three acceptance titles; H on *Capricorn One* and *Workbench 1.3*). **R0555 IMAGES: ALL CHECKS
PASS.** The sitting is Francesco's alone.

