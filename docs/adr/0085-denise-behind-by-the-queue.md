# ADR-0085 - Denise behind by the queue: the lazy collision merge, no field-end wait, the drain behind Denise

- **Status:** **PROPOSED, Gate 1 revision 1 (2026-11-08). Not ratified.** It is ratified only together with Manifest v2.2 (`Aminds_Development_Manifest_v2.2.md`, `docs/manifest_v2_2_covering_note.md`), which it implements. Nothing in `src/` changes before both are ratified.
- **Date:** 2026-11-08.
- **Release:** R0555 *Spooky Town in real time, always*, in the *SIMD Paths* milestone (`SIMD_PATHS_MILESTONE_STATE.md`, ledger row R0555). Branch `r0555-gate0`.
- **Model in force:** Opus 5.5 (`claude-opus-5-5`), the session's model. The Gate Model Policy's default is Sonnet; this is a recorded rule 14 deviation. Gate 0 found genuinely new architecture: a new in-line wait and a change to the barrier contract's timing. **Gate 2 therefore runs on Opus, blind** (`gate-architecture-review`), and Gate 3 on Opus (`gate-new-mechanism-implementation`).
- **His words, verbatim:**
  - *"2. Volgio che Spooky Town hirasse la 100% sempre"* (the request, after R0553's sitting);
  - *"R0555: a"* (path (a), after F7);
  - *"ok"* (start Gate 1).
- **Evidence** (paths relative to `docs/research/r0555_spooky_rt/`; cited **F1-F13**):
  - `gate0_findings.md`;
  - the prototype `evidence/nowrap_prototype.patch` (scratch, never in `src/`);
  - the host Oracle outputs `evidence/nowrap_oracle_three.out` and `evidence/nowrap_oracle_spooky.out`;
  - the board captures `evidence/sitting_2026-11-08{,b,c,d}/`.
- **Amends** (the table at the end lists each sentence):
  - ADR-0066 D3 and D4;
  - ADR-0068 D1;
  - ADR-0069 D2 (one exclusion) and D6 (the exporter's events);
  - ADR-0072 D1, D3 and D5;
  - ADR-0080 D7.4, D8.2, D8.3, D8.4, D9, D10.4's grammar, D11 (5), D13 and D14;
  - ADR-0081's K instrument (D10) and the forced-wait validity (A-Q3 (c));
  - ADR-0084 D6 (the publication point);
  - ADR-0042 A1.6's R-SPEED-SPOOKY closing rule.
- **Annotates:** ADR-0063 D1; ADR-0079 D2.

## Context

1. **The problem, measured.** After R0553, *Spooky Town* was below real time in 19 of 70 valid K windows. In each of them core 0, the bus process, waited for core 1, Denise: `W_P` was 16-23 % of `T_P`. Denise's own busy time `D_1` was under B (85-92 k cycles).
2. **The cause (F7, confirmed on the board by F11).** The waits, not Denise's work, set the line time. ADR-0080 has two that keep Denise within about two lines of the bus process:
   - the merge wait at every step boundary (D8.3: `replayed_serial >= S+k-2`);
   - the wrap wait at every field's end (D7.4: every record closed in the wrapping step).

   With both, the two cores cannot overlap more than a line or two, and each pays the other's slow lines. F7's line profile, scaled to the board, reproduces both board readings within 2.6 %.
3. **Path (a), prototyped (F8) and measured (F9-F13).**
   - Both waits are removed, and Denise runs up to the record queue's depth behind (256 records, `AM_DEN_POOL`).
   - On the host: frames and audio equal to the Frozen Reference on *State of the Art*, *Capricorn One*, *Workbench 1.3* and *Spooky Town*; the serial and the cores schedules equal to each other.
   - On the board: core 0 never waited (`W_P` = 0 in all 89 windows of the all-P K image); the lag peaked at 44 lines; `D_1` at most 91,941 (95.3 % of B); *Spooky Town* at `ratio=100` in every window; his ear, twice: no crackles.
4. **What path (a) does not give.** His Q2 a margin, 0.95 B in the worst window, is **not** met: `D_1` reaches 95.3 % of B (F11). That is the second release of his Q1 c, a Denise speed gain, and outside this ADR.
5. **Why an ADR (and the Manifest).**
   - The change moves when the collision bits enter the machine's state.
   - It adds a cross-core wait inside a line, at a `CLXDAT` read.
   - It changes when the sinks are called, and the barrier hash.
   - It removes two waits that ratified text requires.
   - Manifest §17.3 says "No cross-core wait inside a line" and "Denise ... one line behind". That is §6.3 architecture, so it needs his ratification of v2.2 and of this ADR.
6. **What the prototype did not cover, found while writing this ADR.** It had no case for a log that fills inside a step on cores (E-PRES-FULL, D5 below). It never arose in the runs read, but it is reachable by a legal program (a long blit that holds the 68000 for hundreds of lines; R0522's 585-line step is the precedent). D5 decides it. Gate 3 must exercise it (T-PFULL).

## Decisions

### D1 - The contract: Manifest v2.2, and what stays exact

1. This ADR implements Manifest v2.2's §13.5, §17.3 and §17.6 as proposed. If v2.2 is not ratified, this ADR is void.
2. **Exact, unchanged** (the obligations of D10):
   - every frame and every audio sample against the Frozen Reference on the acceptance set (ε = 0);
   - every `CLXDAT` read's value against a v2.1 machine on the same program;
   - the serial and the cores schedules against each other, on everything a sink or the 68000 observes.
3. **Changed, deterministically:**
   - the barrier hash (the merge's state is published where the merge runs, D2.5);
   - the step at which a sink receives a row, a field end or a sample (later, in the same order, D4);
   - the length of a cores run's barrier stream past the serial run's end (D10.1).

### D2 - The lazy collision merge, on every schedule

1. **What the boundary does.** At every step boundary that closes lines S..S+k-1, `machine_merge` no longer merges. It records the due bound `bus->clx_due = S+k-2` and sets `bus->clx_due_set = 1`.
   - On the serial schedule it still replays the records there (`am_bus_den_wait`, the inline replay), as before.
   - On the cores schedule it waits for nothing. **ADR-0080 D8.3's `WAIT_MERGE` at the boundary is removed.**
2. **Where the merge runs: `am_bus_clx_sync(bus)`**, a new function in `am_bus.c`. Its body is today's `machine_merge` body moved from `am_machine.c`:
   - the wait `am_bus_den_wait(bus, clx_due)`, which on cores is the spin `WAIT_MERGE` with its per-progress deadline and P1;
   - the accumulators taken under the collision lock (`am_denise_take_merge_locked`), with no wait inside the section (P2);
   - the reset filter against `bus->den_last_reset_key`;
   - Erratum E1's OR into `chipset->clxdat`, and the OR into `clx_merged`.

   It is a no-op when `clx_due_set` is 0. It is called from exactly two places:
   - (a) **the `CLXDAT` read**, in `am_memory.c`'s custom-read dispatch, immediately before `am_chipset_custom_read_effect` for the `CLXDAT` select, through the memory's bus pointer (the read path's existing bus, `am_memory.h`). This makes it a bus-level hook: **no function pointer enters `am_chipset_t`**, so two machines stay byte-comparable (the prototype's pointer broke `test_denise_sprites`' identity check, F4);
   - (b) nowhere else. No barrier, reset, snapshot or sink calls it (the structure check pins the two call sites to one: (a)).
3. **Why the value of every read is v2.1's (the equivalence; Gate 2 to attack).** Let B be the last boundary before a read r, and U = B's S+k-2. Under v2.1 the bits of every line with serial ≤ U have been ORed into `clxdat` by B, each at its own boundary, filtered against the reset key current at that boundary. Under v2.2 the bits of the same lines, minus those already merged by an earlier sync, are ORed at r, filtered against the reset key current at r.
   - **The set of lines is the same.** U is monotone over boundaries, and each sync merges `due` up to the current U. A line merged by an earlier sync is not merged again: its bits were taken from the accumulators and cleared, as at a v2.1 boundary.
   - **The OR is idempotent and associative.** So merging several boundaries' bits at once gives what merging them one by one gives, given the same filter.
   - **The filter gives the same verdict per bit.** A reset between a bit's due boundary and r has a key later than every key of lines ≤ U (those lines closed before the reset), so v2.2 drops the bit. Under v2.1 the bit was ORed at its boundary and then cleared by that reset (`am_chipset_reset` zeroes `clxdat`, `am_chipset.c:915`). Either way it is absent at r. A reset before the due boundary is in both filters. A machine reset clears Denise's accumulators (ADR-0066 D4) and `clxdat`, so in both machines nothing older survives.
   - **Nothing else writes the bits between B and r.** `clxdat`'s only writers are the merge, the read-clear and the reset (`am_chipset.c:915`, `:3067-3068`, `am_machine.c:350`).
   - **The take is the one B would have made.** Denise can have replayed at most line U+1 at r: B is the last boundary before r, so the last published record is B's S+k-1 = U+1, and the record open at r is unpublished. So `due` holds lines ≤ U, and `last` is U's or U+1's. `am_denise_take_merge(U)` takes `due`, plus `last` only if it is U's: ADR-0066 D4's rule, with the same inputs as at B. Lines due at earlier boundaries and never synced are in `due` already, by the fold.
   - **The read-clear (Erratum E1) is unchanged.** It clears what r returned, and r returned v2.1's value.

   So every read returns v2.1's value. This is ADR-0066 D4's "the merged set is the same in every interleaving" argument applied across boundaries. **The proof is Gate 3's T-CLX** (D11), which reads `CLXDAT` in a program at varied lags on three machines (v2.1 eager, v2.2 serial, v2.2 cores) and compares every read.
4. **The in-line wait.** On cores the sync's `WAIT_MERGE` runs inside `enter_one_cck`'s reach (a CPU read).
   - **It is the one cross-core wait inside a line** that Manifest v2.2 §17.3 names, and it amends ADR-0080 D8.4's "No site is reachable from inside `enter_one_cck` (CS6), except the full-queue wait of D6" (Amends row 14).
   - **Liveness:**
     - **P1** holds: U = S+k-2 < den_serial - 1 = pub at B, and pub only grows;
     - **P2** holds: the wait precedes the lock;
     - Denise needs only closed records to finish U, and never waits for core 0 (ADR-0080 D9's table, unchanged);
     - the deadline is the ratified per-progress Delta (ADR-0080 D10).
   - **A sink callback cannot reach it.** No sink runs the CPU, and a step from a callback is refused (ADR-0072 D4).
   - No title in scope reads `CLXDAT` (R0516's counts; F1 for *Spooky Town*), so on the acceptance set the wait never runs. `mw` (its counter) must read 0 there (D10.3).
5. **The published state.** `clxdat` and `clx_merged` are hashed at the line barrier as today (`am_machine.c:1275-1279`), so their values now reflect the merge where it ran.
   - The per-line hash of a v2.2 machine differs from a v2.1 machine's. It is equal between the v2.2 serial and cores schedules and across runs (the sync runs at the same reads on both, and its result is schedule-independent by D2.3). §4.4 holds.
   - **`clx_due` and `clx_due_set` are excluded from the hash by name** (ADR-0069 D2's coverage list, Amends row 6): `clx_due` is the last boundary's S+k-2, a function of the serial counter the hash already carries; `clx_due_set` is 0 only before the first boundary. The coverage check must list them.
6. **What is not changed:** Denise's accumulators, their lock and its three writers (ADR-0066 D4, ADR-0080 D5); the reset-only record's processing; the read-clear.

### D3 - No field-end wait

1. **`am_bus_cores_step_end` no longer waits at a wrap.** `wrap_pending`, `wrap_serial` and `WAIT_WRAP` are removed from the cores schedule. ADR-0080 D7.4 is amended (Amends row 9).
2. **The mark stays.** `rec->eof` is set at the close and copied into the row, and the log's marker is the row's (ADR-0080 D7.1-D7.3, unchanged). The field end now reaches the sinks when the drain delivers the group that holds it (D4).
3. **`ww` and `wws`** read 0 by construction. They stay printed, as a check, until a later release removes them.

### D4 - The drain behind Denise: step groups, delivered in order once replayed

1. **The marks live in the log.** `am_present_log_t` (ADR-0072 D1, caller-owned) gains:
   - a ring of **`AM_PRES_MARKS` = 2,048** marks (D4.2), each `{uint64_t close; uint32_t smp;}`, with `mk_w` (the producer's) and `mk_r` (the drain's);
   - `mk_last`, the last pushed close (the producer's);
   - `mk_so`, whether the last mark is samples-only (the producer's);
   - `del_close`, the last delivered group's close (the drain's);
   - `seen`, the drain's cached `replayed_serial`;
   - `hold` (D4.5);
   - `in_adv` (the machine's, D4.5).

   **`am_machine_t`'s size is unchanged** (the board's static assert, `main.c`); the log grows by about 24 KB, in the caller's object (the board's `g_pres_log`). Every word has one writer, as ADR-0072 D1 requires; R17's writer list gains them.
2. **The capacity, derived and asserted** (P = `AM_DEN_POOL` = 256).
   - **Marks per undelivered record.** A row-mark is pushed only by a step (or an intra-step drain, D5) that closed a record not yet delivered, so pending row-marks ≤ U_c, the closed-undelivered records. Between two row-marks at most one samples-only mark exists, because consecutive samples-only steps coalesce (D4.3). So pending marks ≤ 2 U_c + 1.
   - **Undelivered records.** U_c = unreplayed + replayed-but-undelivered.
     - Unreplayed ≤ P, by the full-queue wait.
     - A drain delivers every replayed group unless it stops at a hold (D4.4 (ii)), so replayed-but-undelivered records exist only behind a hold. When the hold was set they were records closed after the field end and already replayed, so they are bounded by the pool's window: ≤ P.
     - The hold lasts until the driver's next entry: on the board the next step's entry; for the exporter the rest of one advance, which ends when one more line closes, so +1.
     - So U_c ≤ 2P + 1.
   - **So pending marks ≤ 4P + 3 = 1,027.** `AM_PRES_MARKS` = **2,048**, with `_Static_assert(AM_PRES_MARKS >= 4u * AM_DEN_POOL + 3u)`. The log grows by about 24 KB.
   - A push into a full ring raises the existing capacity flag (`den_record_overflow`) and appends nothing. **It never calls the drain**, so the drain's caller set is unchanged (ADR-0072 R16 (b): the prototype's call is withdrawn). That branch is unreachable by the bound. T-MARKS drives the bound's worst case: the pool full, a hold, the exporter's advance.
3. **The push, at the end of every successful step on a started cores machine with a log**, immediately before `am_bus_present` (ADR-0072 D3 (a)). Let `close = den_serial - 1` and `smp = smp_w`.
   - If the ring is empty and `close == mk_last`: nothing is pushed. The step closed nothing new and nothing waits, so the drain delivers its samples directly (D4.4).
   - Else if the ring is non-empty, `close == mk_last` and `mk_so`: the last mark's `smp` is set to `smp` (coalesce).
   - Else a mark `{close, smp}` is pushed, with `mk_so = (close == mk_last)` and `mk_last = close`.
4. **The drain on a started cores machine** (`am_bus_present`, its four callers unchanged):
   - **(i)** If `hold`, return.
   - **(ii)** While marks are pending, take the oldest `{close, smp}`:
     - if `close > seen`, reload `seen = acquire(replayed_serial)`; if still `seen < close`, stop;
     - if `close > del_close`, call `am_bus_deliver_rows` (Denise's ring into the log: the rows she has produced);
     - deliver every sample up to `smp`;
     - then every log row with `serial ≤ close`, each `on_frame` right after its marker's `on_line` (ADR-0072 D3's order);
     - advance `mk_r` and set `del_close = close`;
     - if the group delivered a field end, set `hold = 1` and return.
   - **(iii)** If no mark is pending, deliver every logged sample and no row (rows wait for their group).

   On the serial schedule and on a cores machine not started, the drain is today's.
5. **One step-group with a field end per read (`hold`).**
   - **Why.** On the serial schedule a field's end is delivered by the step that wraps, and that step is the last of its line advance. The exporter's F line closes after it, over the rows and samples delivered by then ("Every sample delivered during the step that contains the field wrap belongs to the closing field", ADR-0067). Without the hold, a drain catching up over several groups delivers the next field's first samples before the driver reads the field: 4 samples a field moved field on the host (F8).
   - **The rule.** After a group with a field end, the drain delivers nothing more until the driver has had its read. `hold` is cleared at the entry of `am_machine_step` when not inside `am_machine_line_advance` (the board reads after every step), at the entry of `am_machine_line_advance` (the exporter reads after every advance), and at the entry of `am_machine_reset` and of each sink attach and detach (D4.6).
   - **The unit is a step-group, not a field end.** A step that wraps twice (a long step) delivers both field ends in its group, as the serial schedule's one drain does (ADR-0072 D8, C-PRES-2WRAP).
6. **The drains that wait for everything** (ADR-0080 D8.4 sites 3 and 5: `drain-reset`, `drain-sink`): they wait for every closed record, clear `hold` at their entry (D4.5), and then call the drain, which delivers every group. All are replayed, so (ii) does not stop. At most one undelivered step-group with a field end can exist: the lag is below a field's length, 256 < 262 lines, and a long step's two field ends are in one group. So "deliver every group" never delivers two field reads in one call. A field end delivered there is read by the driver after the call (D6.2).
7. **What a sink observes.** Exactly the serial schedule's sequence of `on_sample`, `on_line` and `on_frame`, in the same order and with the same field partition; only the step at which each arrives changes (later, up to the queue's depth). ADR-0080 D14's transcript assumption is restated accordingly (D10.2).

### D5 - A full log inside a step (E-PRES-FULL) on cores

1. **The case.** `bus_pres_make_room` (ADR-0072 D5, the one drain call inside `enter_one_cck`) finds the row or sample ring full inside a step. On the serial schedule it drains everything inline. Under D4 the rows of the current step have no mark yet, so the drain could not deliver them, and the log would overflow on a legal program (Context 6).
2. **The rule.** On a started cores machine, `bus_pres_make_room`:
   - pushes an **intra-step mark** `{den_serial - 1, smp_w}` (D4.3's rules; the capacity bound counts it as a step's mark);
   - waits (`WAIT_PRES_FULL`, the deadline name `pres-full`) for `replayed_serial >= den_serial - 1`;
   - then calls the drain with `hold` ignored for this call, so it delivers every group, as the serial inline drain does, field ends included (ADR-0072 D5's "inline drain is output-identical": the consumer is a pure function of the ordered stream);
   - the inline counter `inline_drains` counts it, as today.
3. **Liveness.** P1: the awaited serial is `pub`. Denise needs only closed records. It is the second wait inside `enter_one_cck`'s reach besides the full-queue wait, and a capacity wait of the same kind (Amends row 14).
4. **On the acceptance set it never runs** (the log's peak is 229 rows on the serial schedule, below 512; under D4 the log holds only replayed rows awaiting their group). **T-PFULL** drives it with R0522's 585-line step and a 1,170-line step, serial against cores, with the delay generator.

### D6 - The exporter (cores build only)

1. **The scripted events follow the watch's FIELD** (ADR-0069 D6's driver-independent field, which the keyboard tick and the pointing hook already follow) instead of the presented field count. Under D4 `on_frame` can arrive a field's worth of steps late, and the events would be applied at a different machine point. A field counter `ev_field`, incremented at the watch's FIELD, replaces `s->field` in the event predicate and in the `E` line (Amends row 7). In the serial build the two are equal at every predicate evaluation (ADR-0069 D6's case (a) aside, which the goldens already carry).
2. **A field end delivered by a `/KBRST` reset's drain is read before the next advance**, exactly where the serial build reads the F line before the reset (`goto rx_read_field`; ADR-0069 D9's order).
3. These are the prototype's changes, proved exact by F8 (the `/KBRST` case: rows, audio, F and E lines SAME).

### D7 - Presentation on the board

1. **The cut's buffers are published at the first line boundary after the cut** (F12).
   - With the flip core and the cut on (ADR-0084 D6), `ks_cut` runs at the marker, from the drain. Under D4 the marker arrives after core 0's FIELD hook, where the governor published the closing buffers (ADR-0072 D8's Form H, which rested on "every FIELD step has drained a marker").
   - So the buffers waited a whole field, and the next cut found none free: `cdrop` and `frep` about ten times R0553's (F12).
   - **Decision:** `ks_boundary` (the HAL's line boundary, which does not close a field) calls `am_fb_rpi4_fc_publish_closing` when the flip worker is active. It is a no-op when nothing is closing. The FIELD hook's publication stays (a no-op when already published). ADR-0084 D6's publication point is amended (Amends row 13).
   - The function is non-blocking as ADR-0084 D6.2 requires of the cut: it cleans the closing buffer and stores the publication cell.
2. **What the board showed with the fix (F13; his words: no crackles, the picture as usual, the interlaced stretch "tutto com eprima", *Capricorn One* "come al solito, come prima"):**
   - *Spooky Town* below R0553 on every counter;
   - ***Capricorn One*: `cdrop` about 1.7 times the four shipped builds' range, `frep` 7 % above.** About half is the same field lost earlier (a shift from `fdrop` to `cdrop`). The rest is a real excess, concentrated in t=0-125.
   - The mechanism is not established. **This is Q2 for Francesco**: accept as a disclosed difference, or require a mechanism before Gate 4.
3. **The fallback with no flip core** (a refused grant: ADR-0084 D3.8). The governor's flip at the FIELD hook uses the log's last drained marker's parity (ADR-0072 D6, D8). Under D4 that marker can be the previous field's, so an interlaced title could show one field's parity wrong at each lagged field end.
   - The fallback is not the shipped path (the grant is refused only on a firmware fault), and no sitting reads it.
   - **Recorded as R-PRES-LAG-FALLBACK, not handled** (Q3 for Francesco).
4. **The audio controller** (ADR-0056, the elastic controller at the FIELD hook) reads the device ring's fill, which under D4 lags by the queue. F11 measured it: `ratio=100` in every window, the ring near 2,000, never drifting. No change.

### D8 - The K instrument (ADR-0081)

1. **The P → S switch's drain is counted as a wait.** `drain-switch`'s cycles join `W` in the K reading. Under path (a) it waits for Denise's whole lag inside the P interval, uncounted: K could not measure path (a) (F10).
2. **An all-P option, `AMINDS_CORES_K_ALLP`** (the prototype's `R0555_KALLP`), makes every interval P, for the readings this ADR's rules use. It is a research and acceptance instrument, never shipped. Under it `T_P` is pacing-bound at 96,000 (F11), so the reading is `W_P` and `D_1`, not `T_P` (D8.3).
3. **R-SPEED-SPOOKY's closing rule, restated** (ADR-0042 A1.6, Amends row 16). It closes when, on *Spooky Town*:
   - **(a)** on the all-P K image, every valid window reads `W_P = 0` and `D_1 ≤ B` with `throttled` = 0, read by `k_allp_reading.py`'s rule (F10);
   - **(b)** on the shipped image, `ratio=100` in every status window after t=30;
   - **(c)** his ear: no crackles.

   Reason: under path (a) the old rule ("`T_P ≤ B` in every valid window") reads the pacing on an all-P image, and the drain-switch on the alternating one. F11 already meets (a)-(c) on the prototype; Gate 4 reads them on the real code.

### D9 - The waits, the table and the predicates (ADR-0080 D9, restated)

1. **The core-0 waits** become:
   - `fq` (unchanged, at a line's opening);
   - **`merge` (now at a `CLXDAT` read only, D2.4)**;
   - **`pres-full` (new, D5)**;
   - `drain-reset`, `drain-sink`, `drain-switch`, `quiesce` and `lock` (unchanged).

   **`wrap` is removed.** The stall grammar keeps the name `wrap` as retired (never printed) and gains `pres-full` (Amends row 11).
2. **The wait-for table is unchanged in its edges.** Every new or moved wait awaits `replayed_serial` at a serial ≤ `pub` (P1), and the worker never waits for core 0. So the acyclicity argument of ADR-0080 D9 stands as written.
3. **Sites inside `enter_one_cck`'s reach:** `fq` (the contract's), `merge` at a `CLXDAT` read, and `pres-full` at a full log. All three are on closed records.

### D10 - The epsilon = 0 obligations and the Oracle rules, restated (ADR-0080 D11 (5), D14)

1. **Barriers:**
   - serial against cores: every barrier hash equal **on the common prefix** (the serial run's count). The cores run may be longer by up to the queue's depth plus one field, because core 0 runs ahead while Denise delivers the last field (F8: up to 151 lines);
   - two cores runs: equal on the common prefix.
2. **Frames and audio:**
   - the rows file and the raw audio `cmp`-identical, serial against cores;
   - every `F` line equal to the golden, line by line.

   **The manifest's identity is replaced by:** the `F` lines as one stream and the `E` lines as another, each identical. The `barriers`/`writes` line is excluded, as in item 1. **The transcript assumption A-T** is restated: every sink callback is compared **in its total order**, and the exporter's F lines exactly; the step index of a callback is no longer compared (D4.7).
3. **The counters:**
   - **`fqw` = 0** on the acceptance set's Oracle runs without injected delays. With the cores Oracle's injected delays (up to 10 ms, ADR-0080 D10.6 (c)), `fqw > 0` is the designed backpressure and is allowed (F4);
   - **`ww` = 0 always** (D3);
   - **`mw` = 0 on the acceptance set** (no `CLXDAT` read), and `mw > 0` only in T-CLX.

   ADR-0080 D11 (5)'s "`fqw` = 0" is amended to the first line (Amends row 12); `oracle_cores.sh`'s checks follow.
4. **The board's forced-wait pair** (ADR-0080 D14, sitting (b); A-Q3 (c): valid only if `fqw > 0` and `wws > 0`). `wws` is 0 by construction, so **the pair is valid iff `fqw > 0`** (the queue's backpressure is the only wait left on the acceptance set). The `CLXDAT` wait and `pres-full` are proved on the host (T-CLX, T-PFULL), since no title reaches them (Amends row 15).
5. **Liveness: the pthread proof** (ADR-0080 D11 Part 1 (6)) is re-run on the new code with the same recipes (585 and 1,170 lines), plus T-PFULL and T-CLX under the delay generator, the predicates P1 and P2 checked at every wait entry.

### D11 - Tests and mutants (Gate 3)

**Tests** (in R0555's own `tests/`):
- **T-CLX:** a guest fragment reads `CLXDAT` repeatedly while sprites collide, at lags forced by the delay generator. Every read's value must be equal on three machines: v2.1's eager merge (the pre-R0555 library, built from the base), v2.2 serial and v2.2 cores. `mw > 0`. A reset (`RESET` instruction and machine reset) falls between a due boundary and a read.
- **T-MARKS:** the mark ring's worst case: the pool full, a long step, the hold. The bound is asserted; `den_record_overflow` must stay 0.
- **T-HOLD:**
  - a step that wraps twice (both field ends in one group);
  - a `/KBRST` reset with a field end pending (D6.2);
  - a sink attach and detach with a lag (every row to the old sink first);
  - the 4-sample partition case of F8.
- **T-PFULL:** D5, with 585- and 1,170-line steps, serial against cores, delays injected.
- **T-PUB** (board, structural): `ks_boundary` calls the publication under the flip core's guard; the function stays non-blocking (ADR-0084 D6.2's checks).
- **The Oracle scripts**, restated by D10, on the three titles and *Spooky Town*.

**Mutants** (each killed by a named test; a survivor is a Gate 3 defect):

| # | mutant | killed by |
|---|---|---|
| M1 | the hold removed | T-HOLD (the 4-sample partition), the F lines |
| M2 | the hold not cleared at a reset | T-HOLD (`/KBRST`: the field end not delivered before the read) |
| M3 | the hold applied per field end instead of per step-group | T-HOLD (the two-wrap step) |
| M4 | samples-only marks not coalesced, or coalesced into a row-mark | T-MARKS (the bound), the audio stream |
| M5 | the mark pushed after `am_bus_present` | T-HOLD, the audio partition |
| M6 | the sync omitted at the `CLXDAT` read | T-CLX |
| M7 | the sync without its wait on cores | T-CLX with delays |
| M8 | the merge kept at the boundary on cores with no wait (an eager merge of a partial replay) | T-CLX, the barrier equality |
| M9 | the filter read at the boundary instead of at the sync, or vice versa, wrongly | T-CLX (the reset case) |
| M10 | the mark ring one below the bound, and the push calling the drain | T-MARKS, the R16 (b) check |
| M11 | `pres-full` without its wait | T-PFULL |
| M12 | `ev_field` reverted to `s->field` | the `/KBRST` and scripted-input runs (E lines) |
| M13 | `rx_read_field` removed | T-HOLD (`/KBRST`) |
| M14 | the `ks_boundary` publication removed | T-PUB, and the board's `cdrop` (Gate 4) |

**Retired:** ADR-0080's mutants 9 and 23 (the wrap wait) and 17-18 (the boundary merge's target) are retired or re-targeted to the sync (M7, M8). The table's numbering is kept, with the retired rows marked.

### D12 - What does not change

- The bus process.
- Denise's arithmetic and her rows.
- The record and its mark.
- The pool's depth (256).
- The full-queue wait.
- The worker, its wake protocol and its rule set.
- The collision lock and its three writers.
- The Delta deadlines.
- The flip worker and its schedule (`phi`).
- The shipped options' defaults.
- The Frozen Reference and its goldens.
- The acceptance set.

## Alternatives considered

1. **The lazy merge alone, the field-end wait kept** (F4-F6). Measured on the board: it moved the wait to the field's end and gained nothing (F6). Refused by the measurement.
2. **Path (b), a field-granular Denise** (F2): his first scope answer, refuted by F6's board reading.
3. **The merged mask out of the hash, the merge kept eager at the boundary on the serial schedule only.** The schedules' barrier hashes would differ, losing ADR-0080 D14 (1)'s proof. Refused: D2 makes the merge lazy on both schedules, so the proof survives on the common prefix.
4. **A function pointer in `am_chipset_t` for the sync** (the prototype). Breaks byte-comparability of two machines (F4). Refused: D2.2's bus-level call.
5. **Marks in `am_bus_t`.** Changes `am_machine_t`'s pinned size. Refused: the log is caller-owned.

## Consequences

- *Spooky Town* runs at 100 % on the board, with core 0 never waiting for Denise (F11). The margin is about 4-5 % on average, and the single heaviest fields are at the edge (late by 1-3 ms, absorbed by the audio ring).
- The machine has one cross-core wait inside a line, at a `CLXDAT` read, which no title in scope reaches, and a capacity wait at a full log, which the acceptance set does not reach.
- The barrier hash of every v2.2 image differs from v2.1's. Board-against-host comparisons use v2.2 host runs (the same build, ADR-0070).
- The picture reaches the screen a few milliseconds older (F13: `fage` minimum about 13-14 ms, against 7-10 ms).

## Amends / Annotates (applied by the ratification commit as dated notes; the code is Gate 3's)

| row | text | change |
|---|---|---|
| 1 | ADR-0066 D3: the field's rows reach the sinks "in the step that wrapped" on cores (as amended by ADR-0080 D7.6) | amended: in the step-group's delivery, once Denise has replayed it (D4) |
| 2 | ADR-0066 D4: "A boundary that closes serials S..S+k−1 waits, before its first barrier ... then its first barrier merges" | amended: the boundary records the due bound; the merge and its wait run at the next `CLXDAT` read (D2); the equivalence argument extended across boundaries (D2.3) |
| 3 | ADR-0066 D4: "the first barrier hashes the post-filter mask" | amended: the mask accumulated by the syncs since the last barrier (D2.5) |
| 4 | ADR-0068 D1: the boundary's duties "waits for Denise to S+k−2 ..., applies the collision merge into `CLXDAT`" | amended: records the due bound (D2.1) |
| 5 | ADR-0063 D1 | annotated: the merge's wait moves from the barrier to a `CLXDAT` read, inside the line (Manifest v2.2) |
| 6 | ADR-0069 D2 (coverage) | amended: `clx_due`, `clx_due_set` excluded by name |
| 7 | ADR-0069 D6: the exporter's events follow `on_frame` | amended for the cores build: the watch's FIELD (D6.1) |
| 8 | ADR-0072 D1, D3 | amended: the log's mark ring and words (D4.1); the cores drain's rule (D4.4-D4.6); the caller set unchanged |
| 9 | ADR-0080 D7.4, D7.5 | amended: the wrap wait removed (D3) |
| 10 | ADR-0080 D8.2 gate 3, D8.3 | amended: no merge wait at the step's end; the merge at the sync (D2) |
| 11 | ADR-0080 D9; D10.4's grammar | amended: the wait list (D9.1); `pres-full` added, `wrap` retired |
| 12 | ADR-0080 D11 (5) and checklist row (5) | amended (D10.3) |
| 13 | ADR-0084 D6.1: the closing buffers published by the governor's step-end work | amended: also at the first line boundary after the cut (D7.1) |
| 14 | ADR-0080 D8.4: "No site is reachable from inside `enter_one_cck` ... except the full-queue wait of D6" | amended: and `merge` at a `CLXDAT` read, and `pres-full` (D2.4, D5) |
| 15 | ADR-0080 D14 (sitting (b)) and ADR-0081 A-Q3 (c) | amended: the forced-wait pair valid iff `fqw > 0` (D10.4) |
| 16 | ADR-0042 A1.6, R-SPEED-SPOOKY | its closing rule restated (D8.3) |
| 17 | ADR-0080 D13 | mutants 9, 17, 18, 23 retired or re-targeted (D11) |
| 18 | ADR-0081 D10 (the K instrument) | amended: `drain-switch` counted in `W`; the all-P option (D8) |
| 19 | ADR-0079 D2 | annotated: the contract's waits as restated by D9 |

## Register

| row | what | owner | trigger |
|---|---|---|---|
| **R-PRES-F13** (new) | *Capricorn One*'s `cdrop` about 1.7 times the shipped range, `frep` +7 %, under path (a) with F12's fix (F13); mechanism not established; invisible to him | R0555 (Q2) | his answer to Q2 |
| **R-PRES-LAG-FALLBACK** (new) | the no-flip-core fallback presents with a lagged marker's parity (D7.3) | presentation | any sitting of the fallback, or a firmware refusal seen |
| **R-CLX-WAIT** (new) | the in-line `CLXDAT` wait, never reached by a title in scope; its board cost is unmeasured | R0555 | a title that reads `CLXDAT` |
| **R-SPEED-SPOOKY** | closing rule restated (D8.3) | R0555 | Gate 4 |
| **R-SPOOKY-MARGIN** (new) | Q2 a's 0.95 B not met by path (a): `D_1` 95.3 % of B | the second release of his Q1 c | its Gate 0 |

## Questions for Francesco (the Italian page is written after Gate 2)

1. **Ratify Manifest v2.2 and this ADR**, group by group (D1-D12 and the Amends rows), or strike a group.
2. ***Capricorn One*'s residual `cdrop` (F13, R-PRES-F13).**
   - (a) Accept it as a disclosed difference: Gate 4 records the counters and his eye decides.
   - (b) Require a mechanism and its measurement before Gate 4 (a further research step: an instrument of the publication time against core 2's target, then a fix).
3. **The no-flip-core fallback (R-PRES-LAG-FALLBACK).**
   - (a) Record it, not handled.
   - (b) Fix it in this release, by publishing the fallback's flip at the cut too.

## Revision log

| rev | date | by | what |
|---|---|---|---|
| 1 | 2026-11-08 | R0555 Gate 1 (Opus 5.5, `claude-opus-5-5`) | the draft: D1-D12, 14 mutants, Amends 1-19, Q1-Q3 |
