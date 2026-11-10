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

__REST__

