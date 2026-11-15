# Idle-skip research: the bound and the throwaway prototype

Exploratory Research, nothing ratified; no `src/` change on this branch (patches in `evidence/`). Base `main` `ea11ce18`. Classes: MEASURED, DERIVED, ESTIMATED. Host figures are not board units. **Timing rule of 2026-11-15 applied from the A/B on:** every timing under `flock -x /home/francesco/aminds-build/.timing.lock` at normal priority, everything else at `nice -n 19`, load average recorded per timing (`evidence/ab_timings.txt`: load 5-14 during the runs). Idle counts are deterministic and were taken before the rule (nice 10, then 0), which does not affect them.

## 1. The cost of a clock

- **MEASURED (R0558 Gate 0 section 2, the same host):** core 0's machinery per clock (bus/grant loop, tick glue, timing, engine gates) is about 19 ns of 35-39 ns per clock on *Spooky Town* (core 0 = 695 / 690 / 619 ms per 5 s window in the forest / cathedral / credits, 17.7 M clocks: 39.3 / 39.0 / 35.0 ns).
- **MEASURED (this note):** the skipped clock saves about 18.5 ns (Capricorn One boot, 12.3 M clocks skipped, CPU-time triple of modes 0, 1 and 3, noisy then; the 19-21 ns of `bench_floor` for an empty machine includes Denise's replay in the serial schedule and is an upper figure).

## 2. The bound (ESTIMATED from MEASURED idle shares)

Ceiling = V3 idle share x 19 ns / core-0 ns per clock. It assumes every idle clock is skipped for free (a persistent horizon, no attempt cost) and the audio and CIA countdowns are closed-form.

| stretch | idle V3 | ceiling on core 0, host | the board's deficit (R0558) |
|---|---:|---:|---|
| forest t = 30-44 | 15.4 % | **7.4 %** | up to 3.8 % of a line at t = 40 |
| cathedral t = 115-124 | 28.0 % | 13.6 % | the t = 120 spike |
| credits t = 300-349 | 19.6 % | 10.6 % | about 1 % |

Realistic, ESTIMATED: runs shorter than 2 and every clock inside a fetch window or next to a Blitter step are not reachable by a conservative horizon; an on-demand horizon costs attempts (section 3). If R0559 lands first the idle clock is cheaper (its audio gate is already a compare), so the ceiling after R0559 is roughly 75-80 % of the above. Board mapping is unknown (R0558 section 3: the host does not identify what makes the board's core 0 late; R0545 found the host overstating the CIA 2.5 times): **ESTIMATED board gain 0.5-1 times the host's.** So in the forest the realistic gain (half the ceiling, half to all of it on the board) is about 2-4 % against a 3.8 % deficit: borderline. In the credits it is enough.

## 3. The prototype (throwaway; `evidence/prototype_skip.patch`)

At the start of each clock of `settle_debt`, of `am_bus_elapse` and of a stopped 68000's step it asks `am_chipset_idle_horizon` for k idle clocks and, if k >= 2, applies their closed form (timing, CIA E-clocked timer counters, audio output-state period counters, the cleared claim flags and stamps). The horizon is the minimum of limits derived from each engine's own early return (line end, tap, drive boundary, Blitter/UART/disk idle, CIA counters and pulse, audio counters and the slot window, bitplane window, Copper WAIT with full mask, sprite window). Modes: 1 skip, 2 verify (run the clocks anyway and compare chipset, timing and record counters with the predicted state), 3 attempt and discard. Nothing was run on the board.

**Exactness (MEASURED).**
- Verify mode: **0 failures** on the full runs of *Spooky Town* (86.0 M skips, 253 M clocks), *State of the Art* (50.1 M, 112 M), *Capricorn One* (99.4 M, 231 M), *Workbench 1.3* (21.9 M, 133 M); skip mode state and stream digests equal the unmodified machine's (`evidence/` and `digests_final_prototype.txt`, with the per-cycle bus trace digest on 2,500 / 2,500 / 1,500 / 2,300 fields).
- **Oracle (`evidence/oracle_skip_result.txt`): PASS, epsilon = 0, on *State of the Art* 12,800, *Capricorn One* 12,000, *Workbench 1.3* 6,000 fields**: manifest, rows, audio and the whole-machine per-line hash (`--barrier-groups`, 3.99 M / 3.74 M barriers) identical to the unmodified machine, rows and audio identical to the Reference, F lines equal `golden/`. Host serial schedule only; not the cores schedule, not the board.

**Failure histogram (`evidence/why_horizon_failures.txt`).** Horizon 0 because the Blitter/UART/disk is busy in 55 % of the attempts on *Spooky Town* (the Blitter), 43 % on *State of the Art*, 20 % on *Capricorn One*; because `bpl_fetched` is set (inside a fetch window) 17-40 %; Copper WAIT with a **partial mask** appears in *Spooky Town* after t = 150 (10.6 M attempts of 1.4 G) and never in the three other titles.

**Timing (interleaved A/B, 5 reps, CPU time, ms per field, lock held, spread = max/min; `evidence/ab_summary.txt`).** Config "1:2:0" skips with an attempt at every clock; "1:2:1" skips with a retry delay after a failure that the failing condition names; "3:2:0" attempts and discards.

| title (fields) | base | skip, attempt every clock | skip, retry delay | attempts only (cost of asking) |
|---|---:|---:|---:|---:|
| *Capricorn One* (2,500) | 3.00-3.05 | 2.98-3.01 (-0.8 %) | **2.87-2.93 (-4.8 %)** | 3.62-3.68 (+20.6 %) |
| *State of the Art* (2,500) | 3.80-4.05 | 3.97-3.99 (+4.3 %) | 3.88-3.99 (+2.1 %) | 4.24-4.29 (+11.5 %) |
| *Workbench 1.3* (1,500) | 3.27-3.32 | 3.44-3.53 (+5.6 %) | **3.23-3.30 (-1.4 %)** | 4.24-4.28 (+29.5 %) |
| *Spooky Town* (2,300, to t = 46) | 4.56-4.64 | 4.93-4.99 (+8.2 %) | 4.72-4.80 (+3.0 %) | 5.36-5.41 (+17.1 %) |

Spreads 0.5-2.8 % (6.6 % on one base series). **The on-demand prototype does not pay on the host: -4.8 % to +3 % with the retry delay.** It is the attempt, not the skip, that costs (8 ns per attempt, 40-120 M attempts per title).

**Free-horizon estimate (ESTIMATED; saving = measured change plus the attempts' share of the "attempts only" overhead, scaled by the attempt counts of the two modes):** *Capricorn One* about 16 %, *State of the Art* about 4 %, *Workbench 1.3* about 18 % (a paced title: capacity only), *Spooky Town* t < 46 about 6.5 % of the serial run, about 11 % of core 0 alone (the serial harness includes Denise). This is consistent with the ceilings above and says: **a persistent horizon (valid until an event or a write, so that no attempt is paid at most clocks) is the whole design; a horizon computed on demand loses what the skip gains.**

## 4. Limits
Host, serial schedule, one board-unrelated number set. The prototype refuses partial-mask WAITs, active sprites and a busy Blitter, so it under-uses the ceiling. Spooky timing covers t < 46 only. Last two timing repetitions of "3:2:0" finished after the summary (4 of 5 reps on two rows).
