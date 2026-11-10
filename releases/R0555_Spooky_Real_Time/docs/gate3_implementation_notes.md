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
  detach; W32's forced-wait pair valid on `fqw > 0` (D10.4, Amends row 21, his Q3 a).
- **`check_smp_barrier.sh`** B12 (`am_present.h`, `am_memory.c` held by CS7 with R0555's declared hunks; the observation check's pin moved);
  **`r0542_frozen_view.py`** (a sixth layer: R0555's declared patch of the board CMakeLists); **`check_cores_default.sh`** CD1 (that layer)
  and CD7 (`AMINDS_CORES_K_ALLP` exempt: it needs K, a deny term); **R0541 `off_preprocessed_identity.sh`** (R0555's five declared hunks).

## 6. Findings for Francesco (reported, not decided)

**G3-F1 - D4.9's partition claim does not hold at a sink change with a field end pending.** D4.9 says the field partition at every driver read
is the serial schedule's except in R-EXP-INLINE's construct. D4.6 (c) says a sink change delivers every group, ignoring the hold. With Denise
behind and a field end pending, a mid-run attach or detach delivers that field end and the lines after it in one call, so a driver that reads
after the call sees one F line where the serial run has two reads (seen in R0541's T-RESET (e2), amended to compare the rows' chain). Not
reachable by the shipped drivers (the board attaches its sinks before the cores start; the exporter detaches at its end, where D10.2 already
counts the excess). D4.6 (c) is implemented as written. Options: (a) annotate D4.9 ("except at a mid-run sink change"); (b) make a sink
change honour the hold for the incoming read (a design change).

**G3-F2 - the inline drain's bound admits groups whose rows are still being pulled (D4.7, D4.4 (i')).** D4.7 computes the inline drain's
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

__TAIL__


