# R0555 Gate 3 — specification: Denise behind by the queue (ADR-0085 rev 5.1, RATIFIED 2026-11-09)

- **Model:** Opus 5.5 (`claude-opus-5-5`), the `gate-new-mechanism-implementation` subagent; his Q5 a (rule 14 deviation, recorded).
- **Authority:** Manifest v2.2 (RATIFIED 2026-11-09) → ADR-0085 rev 5.1 (RATIFIED, *"R0555: Q1 a, Q2 a, Q3 a, Q4 a, Q5 a, Q6 a"*) → this
  specification → the tests → the code. Written **before** the tests and the code (Manifest §5.1, §5.5).
- **Base:** `r0555-gate3` at `f8cd771b` (R0555's ratified documents plus R0556's final code; R0556 FROZEN since, `dabf1c90`, src identical).
- **Scope:** exactly ADR-0085 D1-D12 and Amends rows 1-24. The Frozen Reference (`reference/`) is not touched (D12).

## 1. What the code must do (each item cites the ratified text it implements)

| # | change | where | ADR |
|---|---|---|---|
| C1 | `machine_merge` and its step-end call removed; the deferred boundary keeps `am_bus_den_wait(bus, S+k-2)` and merges nothing | `am_machine.c` | D2.1 |
| C2 | `am_bus_clx_read_sync(bus)`: `den_serial < 3` → return; `bound = den_serial − 2`; `am_bus_den_wait(bound)`; the take (`_locked` under core 0's lock on cores); the filter against `den_last_reset_key`; OR into `clxdat` and `clx_merged`. A stall (wait or lock) raises `den_record_overflow` and merges nothing | `am_bus.c`, decl. `am_bus.h` | D2.2, D2.6 |
| C3 | the call, immediately before `am_chipset_custom_read_effect` for the `CLXDAT` select, in `custom_read_word` (every path that reaches the effect, prefetch included); a no-op with `memory->bus == NULL` | `am_memory.c` | D2.2, D2.8 |
| C4 | the wrap wait removed from `am_bus_cores_step_end`; `bus_den_close` no longer sets `wrap_pending`/`wrap_serial` (members kept) | `am_bus.c` | D3, D2.9 |
| C5 | `AM_PRES_ROWS` 1,024; the log gains `marks[AM_PRES_MARKS = 2048]` (`{u64 close; u32 smp; u32 pad}`), `mk_w`, `mk_r`, `mk_last`, `mk_so`, `pulled`, `hold_at`, `entry_epoch`, `inline_req`, `in_adv`; `_Static_assert(AM_PRES_MARKS >= 4·AM_DEN_POOL + 7)` | `am_present.h` (the assert in `am_bus.c`, where `AM_DEN_POOL` is visible) | D4.1, D4.8 |
| C6 | the drain is the cores drain exactly when `bus->cores != NULL && cores->started` (P and S fields alike); otherwise today's | `am_bus.c` | D4.2 |
| C7 | the push `am_bus_present_mark` at the end of every successful step, immediately before `am_bus_present`, with D4.3's three cases; a full ring raises the capacity flag and appends nothing; it never calls the drain | `am_bus.c`, called from `am_machine_step` | D4.3 |
| C8 | the step-end drain: (i) held → return; (i′) one `am_bus_deliver_rows` before `draining` (which loads `replayed_serial` (acquire) before its first peek and, by ADR-0085 A1.2 (RATIFIED 2026-11-10), stores it into `pulled` when it returns); `bound = max(pulled, newest undelivered log row's serial)`; (ii) groups `close ≤ bound`, samples to `smp` (wrap-safe `(int32_t)(smp − smp_r) > 0`), rows `serial ≤ close`, each `on_frame` after its `on_line`; after a group with a field end `hold_at = entry_epoch` and return; (iii) no mark pending → every remaining sample, no row | `am_bus.c` | D4.4 |
| C9 | `am_bus_pres_entry(bus)` (the ADR's `bus_pres_entry`, spelt with the public prefix because `am_machine.c` calls it): `entry_epoch++`, called after the refusals of the seven entry points (step when `in_adv == 0`, line advance, reset, display attach/detach, audio attach/detach); `in_adv` set after `am_machine_line_advance`'s refusals and cleared on every return | `am_bus.c`, `am_machine.c` | D4.1, D4.5 |
| C10 | the caller table: reset's end as (a); display and audio attach/detach: `drain-sink` (audio's new), then every group ignoring the hold, to the outgoing sink | `am_bus.c` | D4.6 |
| C11 | the inline drain: `bus_pres_make_room` sets `inline_req` around its call of `am_bus_present`; the cores branch with `inline_req` delivers every group with `close ≤ bound` (bound from the log as it stands), then the oldest remaining group's samples up to its `smp` (`smp_w` when none), then every log row; no `deliver_rows`, no hold | `am_bus.c` | D4.7 |
| C12 | `am_bus_cores_start` also refused unless `row_r == row_w` | `am_bus.c` | D4.2, Amends 24 |
| C13 | at S → P, `pub = den_serial − 1` release-stored | `am_machine.c` (`am_machine_cores_set_class`) | D4.2, Amends 13 |
| C14 | the exporter (`RX_NEW_MACHINE`, every schedule): `ev_field`, incremented at the watch's FIELD, in the event predicate, the SKIPPED-late test and the `E` line; after a `/KBRST` reset, `if (s->field_done) goto rx_read_field;` | `tools/refexport/refexport.c` | D6 |
| C15 | the exporter's cores log line gains the counters D4.7/D10 name: `inline_drains`, `row_peak`, `smp_peak` (log, never the manifest) | `refexport.c` | D4.7 (trigger), D10.3 |
| C16 | `ks_boundary` calls `am_fb_rpi4_fc_publish_closing` when `g_fc_active` (under `AM_CORES_FLIP_CUT`) | `src/hal/rpi4/main.c` | D7.1 |
| C17 | `AMINDS_CORES_K_ALLP` (needs `AMINDS_CORES_K`, so refused with the shipped options, which refuse K): `board_cores_k_class` returns P; the banner token `cores-k-allp=on` | `src/hal/rpi4/CMakeLists.txt`, `board_cores.c` | D8.2 |
| C18 | `drain-switch`'s ticks join W in the K reading: the stage times `am_machine_cores_set_class` (CNTPCT) and passes the ticks in `board_cores_obs_t.swt`; the `[CK]` line gains ` sw=N/T` (count and ticks of the switch drains of the class's intervals); the reader adds T to W | `guest.c`, `board_cores.[ch]`, the reader | D8.1 |

**Members and sizes.** `am_bus_t` and `am_machine_t` gain no member (D2.5). The OFF (non-`AM_CORES`) build carries C1-C3, C5's
`AM_PRES_ROWS` and the log's new words; the words of C6-C13 are written only in `AM_CORES` code (on a machine that cannot start cores the
drain is today's by D4.2), so the OFF drain's text is unchanged. Gate 3 measures `sizeof(am_machine_t)` (OFF 1,486,032; ON 5,060,736)
and the cores image's `.bss` against `check_rpi4_boot_image.sh`'s bound (11,963,312).

**One implementation reading, declared (D4.6 (c)).** "Every group, ignoring the hold" at a sink change is implemented, inside the
ratified call graph (one textual `am_bus_present` call in each of the four functions, R16 (b) unchanged), as
`do { am_bus_pres_entry(bus); am_bus_present(bus); } while (bus_pres_held_work(bus));` where `bus_pres_held_work` is 1 iff the cores drain is
active and a mark or a sample is still pending. After `drain-sink` every close is replayed, so each call delivers at least one group and the
loop ends; `entry_epoch` keeps its one writer (`am_bus_pres_entry`) and stays monotone. No new log word.

## 2. The tests (`releases/R0555_Spooky_Real_Time/tests/host/`), inputs and expected values

Shared: `r0555_harness.h` (R0541's `cores_harness.h` and R0528's `synth_rom.h` by include path) with the **CLX ROM**: after `rom_init`,
`DIWSTRT $2C81`, `DIWSTOP $2CC1`, a buffer pointer kept at `$000F0` across resets (chip RAM survives a machine reset), and a loop that
writes `CLXCON = $0000` (bit 0, PF1-PF2, on every displayed period: all planes disabled match) and `CLXCON = $0FFF` (no collision) with
delays varying by the loop counter, reads `CLXDAT` into the buffer (`$40000`-`$7FFFF`) after each, every 8th iteration starts a nasty
A→D blit of 64×32 words and reads `CLXDAT` at once (the read's bus cycle waits across line ends: D2.4's case), and every 61st iteration
executes `RESET`. Every cores run below uses the **switch+check library** `aminds_machine_cores_switch_check` (AM_CORES AM_CORES_SWITCH
AM_CORES_CHECK, a seventh cores library: P1 and P2 at every wait entry and poll, D10.5) unless named otherwise.

| test | file | inputs | expected |
|---|---|---|---|
| **T-CLX** | `test_clx_read.c` | the CLX ROM, 40 fields; a machine reset at field 20 (a step index fixed by the serial run); drivers: serial step, serial line (`am_machine_line`), deferred line (`am_bus_den_defer`, pool 8), cores with the pthread worker and the Oracle delays (seed 1), cores with the LIVE delays (seed 7), and a SWITCH run (classes P,S,P,… at each wrapping step) | the read buffers (every `CLXDAT` value, in order) byte-equal across all six; ≥ 2,000 reads, ≥ 100 non-zero, ≥ 50 inside a step that crossed a line end before the read; `wait_n[MERGE] > 0` on the cores runs; `mw` printed; `den_record_overflow` 0 |
| **T-CLX v2.1** | `clx_v21.sh` + `test_clx_read.c --dump` | the same ROM, serial step driver, in the v2.2 tree and in the base tree `f8cd771b` (git archive, compiled with the host gcc, `-std=c17 -Wall -Wextra -Werror`) | every read equal except a set D ⊂ C ∪ next(D), where C = the reads whose step crossed a line end before the read (from the bus trace: the read cycle's `cck` ≥ the step's first line end); D non-empty; D listed in the evidence |
| **T-CLXSEQ** | `test_clxseq.c` | the CLX ROM, 2,000 fields, `am_line` attached, line driver; serial against cores (check library, Oracle delays) | the barrier hash streams equal over the serial run's length (2,000 fields); ≥ 300,000 reads; the cores run's `wait_n[MERGE]` ≥ the read count |
| **T-MARKS** | `test_marks.c` | the parked ROM with the audio sink (a sample every 64 cck), scripted worker (single thread, the clock hook) that replays only inside full-queue waits, one record per poll; step driver 30 fields, then a line driver 10 fields | `den_record_overflow` 0; the largest `mk_w − mk_r` seen after any push ≤ 1,031 and ≥ 400 (the pool full: 255 row marks plus their samples-only marks); `fqw > 0`; the per-sink streams equal the serial run's |
| **T-HOLD** | `test_hold.c` | (a) run B (585 lines, two wraps in one step), step driver, cores (Oracle delays) against serial; (b) run S with a scripted worker (one record a poll inside waits, everything after any step that closed ≥ 50 lines): two field-end groups deliverable at one read; (c) as (b) with `am_machine_reset` at the read after the long step; (d) the parked ROM, 60 fields, line driver (the exporter's read), a scripted worker lagging 3-40 lines; (e) a lagged run, both sinks detached and re-attached to second recorders at fields 7 and 9; (f) a SWITCH run (P,S alternation, K-like) | (a), (b), (d), (f): the F lines (the exporter's emulation, rows, samples, counts) equal the serial run's line by line; (b) the two groups are delivered at two consecutive reads (the F lines' step indices differ by one); (c) the field end of the long step's group is delivered by the reset's drain: the recorder's `field_done` is set when `am_machine_reset` returns, and the next F line's content equals (b)'s; (e) the outgoing recorders hold exactly the serial run's streams up to the same step, the incoming the rest |
| **T-WRAP32** | `test_hold.c` (g) | (d)'s run with the log's `smp_r = smp_w = row_r = row_w = 2^32 − 3,000` set after the start (both counters equal: the log is consistent) | the F lines equal (d)'s serial; the samples cross 2^32 (M18) |
| **T-PFULL64** *[ADR-0085 A1.4, RATIFIED 2026-11-10]* | `pfull64.sh` | T-PFULL built with `-DAM_PRES_ROWS=64u` on every unit (its own configure) | every check of T-PFULL; the held worker's rows and field ends equal to the serial run's on runs B and F (A1.2's case: the inline drain inside a pull with Denise behind) |
| **T-PFULL** | `test_pfull.c` | run B (585) and run F (1,170 lines in one step) with both sinks, cores with the Oracle and LIVE delays, check library (`deliver_rows` re-entry asserted); serial against cores | per-sink streams equal; `inline_drains > 0` on run F (rows: 1,170 > 1,024; samples: about 4,150 > 4,096); `den_record_overflow` 0; no step `AM_ERROR_CAPACITY` |
| **T-EXP-EV** | `oracle_r0555.sh` | the three titles with R0522's `t7b_script.txt` at 400 fields: the Reference, `refexport_new`, `refexport_cores` | the E lines' field and vpos columns of `refexport_new` equal the Reference's (`ev_field == s->field` at every event); the serial run's E lines are a prefix of the cores run's |
| **T-PUB** | `check_r0555_structure.sh` | `main.c`, `am_fb_rpi4.c` | `ks_boundary` calls `am_fb_rpi4_fc_publish_closing(&g_fb, &g_flip_shared.pub)` under `if (g_fc_active)` inside `#ifdef AM_CORES_FLIP_CUT`; `am_fb_rpi4_fc_publish_closing`'s clean is `fb_clean_lines_nohook`; plus the structural pins of C2 (one caller), C7 (the push before the drain and calls no drain), C9 (the seven callers), C11 (`inline_req`'s writer), C17 (the refusal) |
| **Oracle** | `oracle_r0555.sh` (R0541's `oracle_cores.sh` and R0553's `oracle_spooky_r0553.sh` adapted by D10 only) | the three titles (12,800 / 12,000 / 6,000 fields) and *Spooky Town* (18,500) | D10.1: barriers equal on the serial run's length, two cores runs equal on their common length; D10.2: every F line equal to the golden (an F-line or END difference is a FAIL, never excused); E lines prefix; S and END equal; rows and raw audio: serial a prefix of cores; frames and audio VERDICT PASS against the Frozen Reference; D10.3: `ww = 0`, `fqw` informational, `inline_drains = 0`, `row_peak ≤ 857`, `smp_peak ≤ 3,428`; the `/KBRST` case (c) |
| **Longest step** | `counters_r0555.sh` + `test_counters.c` | the four titles, the serial schedule, step driver, to the golden's field count | the longest step's lines M ≤ 270 on the acceptance set (D4.7); M, the peak rows, samples and marks printed for the four titles on cores |

**In-place amendments (D11's list, amended where they live):** R0541 `test_cores_merge.c` (the merge at a read: a guest that reads
`CLXDAT`; the scripted policies at the read's bound `den_serial − 2`), `test_cores_fa.c`, `test_cores_stall.c`, `test_cores_live.c`,
`oracle_cores.sh` rule (6), `mutate_cores.sh` (mutants 9 and 23 retired, 17-18 re-targeted to the read); R0542 `test_k_instrument.c`;
`check_cores_structure.sh` CS6 (seven waits; the read's `merge`, audio `drain-sink`) and CS10 (the seventh library);
`check_cores_log_grammar.sh` (`wrap` retired; ` sw=`); `check_denise_process_structure.sh` (14); `check_component_observation.sh` R16 and
R17; R0528 `test_present_unit.c` T-FULL (a) to run F (1,170 > 1,024) and (b) to 1,200 lines, with `CMakeLists.txt`'s two descriptions;
R0541 `off_preprocessed_identity.sh` (R0555's declared OFF hunks); every other frozen assertion the tests-first run shows failing because
a ratified rule changed is listed in the implementation notes with its reason.

## 3. Mutants (D11) and the test that kills each

Run by `mutate_r0555.sh` (one source edit each, the test named rebuilt and run; a survivor is a Gate 3 defect). *[Amended at Gate 3 after the
first run (17/21; M5, M9, M10, M13 survived): the killers of those four as below; the record is in the implementation notes.]*

| # | mutant (the edit) | killed by |
|---|---|---|
| M1 | the hold removed (`hold_at = entry_epoch` deleted) | T-HOLD (b), (d) |
| M2 | `am_bus_pres_entry` removed from `machine_reset` | T-HOLD (c) |
| M3 | the hold per field end (return after the first marker inside a group) | T-HOLD (a) |
| M4 | samples-only marks not coalesced (the coalescing branch deleted) | T-MARKS (the ring overflows) |
| M5 | the push after `am_bus_present` | T-HOLD (h) (added at Gate 3: in S fields each F line is closed at the serial run's step - D4.9's latency bound; (d) and T-PFULL do not see it, the first mutant run) |
| M6 | the read's sync omitted (`am_memory.c`'s call deleted) | T-CLX (zero reads non-zero) |
| M7 | the read's wait omitted on cores | T-CLX (cores with delays against serial) |
| M8 | the take's bound `den_serial − 1` | T-CLX (cores with delays; deferred) |
| M9 | the boundary merge kept as well | T-BARPIN, R0526's re-pinned barrier hashes (the read values are unchanged by an extra merge of lines <= den_serial - 2, so T-CLX cannot see it: the first mutant run) |
| M10 | the filter's key read stale (`0` instead of `den_last_reset_key`) | T-CLX v2.1, with the CLX ROM's post-reset reads (CLXCON $0FFF and no window after each reset, then two reads: only pre-reset bits could reach them; added at Gate 3 after the first mutant run) |
| M11 | (a) `AM_PRES_MARKS 1024u`; (b) the push calling `am_bus_present` | (a) the `_Static_assert` (the build fails); (b) R16 (b) |
| M12 | the inline drain calling `am_bus_deliver_rows` | T-PFULL (the check build's re-entry assertion) |
| M13 | the inline drain stopping at an unreplayed close without delivering its log rows | T-PFULL64: T-PFULL built with the 64-row log (R0528's test-only `-DAM_PRES_ROWS=64u`, `pfull64.sh`); with 1,024 rows the case is unreachable (Denise is at most 255 records behind). *[Amended by ADR-0085 A1.4, RATIFIED 2026-11-10: before A1 the 64-row build failed unmutated (G3-F2)]* |
| M21 | `pulled` stored at the start of `am_bus_deliver_rows` again (A1.2's defect) | T-PFULL64 *[added by ADR-0085 A1.4, RATIFIED 2026-11-10]* |
| M14 | audio attach/detach without `drain-sink` | T-HOLD (e) |
| M15 | `ev_field` reverted to `s->field` | T-EXP-EV (the cores E lines) |
| M16 | `rx_read_field`'s `goto` removed | oracle (c), the `/KBRST` case (F lines) |
| M17 | the `ks_boundary` publication removed | T-PUB |
| M18 | the sample comparison not wrap-safe (`smp_r < smp`) | T-WRAP32 |
| M19 | no `pub` store at S → P | T-CLX's SWITCH run (P1 aborts) |
| M20 | the cores drain inactive in S fields | T-HOLD (f) |

ADR-0080's mutants 9 and 23 (the wrap wait) are retired; 17-18 re-targeted to M7-M8 (D11).

## 4. Board

At least one board configuration is built in scratch (never in `/home/francesco/aminds-target-images/`), and `AMINDS_CORES_K_ALLP` with
`AMINDS_CORES_K` (the K instrument builds, D8). No board validation: Gate 4, Francesco's alone.

## 5. Bounds and stop conditions

D4.7's bounds (857 rows, 3,428 samples) and D4.8's (1,031 marks) on the acceptance set and *Spooky Town*; the longest step ≤ 270. A bound
exceeded, an F-line difference, or an Oracle failure not caused by a test-authoring bug stops the release and returns it to Francesco.
