# ADR-0085 - Denise behind by the queue: collision bits at the read, no field-end wait, the drain behind Denise

- **Status:** **RATIFIED by Francesco 2026-11-09, together with Manifest v2.2 revision 5:** *"R0555: Q1 a, Q2 a, Q3 a, Q4 a, Q5 a, Q6 a"* (on `releases/R0555_Spooky_Real_Time/docs/domande_ratifica.md`, whose labels are these: Q1 Manifest v2.2; Q2 this ADR as written, D1-D12 and Amends rows 1-24, `AM_PRES_ROWS` 1,024 included; Q3 the forced-wait pair; Q4 the no-flip-core fallback; Q5 the models; Q6 the order with R0556). Gate 3 next, on Opus, after R0556 freezes, on the integrated tree. *(Before: PROPOSED, Gate 1 revision 5.1 (2026-11-08), after Gate 2 attempt 5 PASS WITH CONDITIONS (applied); nothing in `src/` changed before ratification.)*
- **Date:** 2026-11-08.
- **Release:** R0555 *Spooky Town in real time, always* (*SIMD Paths*, `SIMD_PATHS_MILESTONE_STATE.md`). Branch `r0555-gate0`.
- **Model in force:** Opus 5.5 (`claude-opus-5-5`), a rule 14 deviation from the Sonnet default. Gate 0 found new architecture, so Gate 2 runs blind on Opus (`gate-architecture-review`) and Gate 3 on Opus (`gate-new-mechanism-implementation`).
- **His words, verbatim:**
  - *"2. Volgio che Spooky Town hirasse la 100% sempre"* (the request);
  - *"R0555: a"* (path (a));
  - *"ok"* (Gate 1);
  - *"ok la accetto come differnza dichiarata"* (F13, *Capricorn One*'s residual);
  - *"R0555, B1: (b)"* (the read's bound, after Gate 2 attempt 1);
  - *"R0555: Q1 a, Q2 a, Q3 a, Q4 a, Q5 a, Q6 a"* (the ratification, 2026-11-09).
- **Evidence** (paths relative to `docs/research/r0555_spooky_rt/` unless stated): `gate0_findings.md` (**F1-F13**); the scratch prototype `evidence/nowrap_prototype.patch`; the host Oracle outputs `evidence/nowrap_oracle_{three,spooky}.out`; the board captures `evidence/sitting_2026-11-08{,b,c,d}/`; **Gate 2 attempt 1**, `releases/R0555_Spooky_Real_Time/docs/gate2_review_attempt1.md` (cited **G2-1 Bn/Cn/Nn**).
- **Gate 2 attempt 2**, `releases/R0555_Spooky_Real_Time/docs/gate2_review_attempt2.md` (cited **G2-2 B-n/C-n/N-n**): FAIL on one citation; the design held.
- **Gate 2 attempt 3**, `releases/R0555_Spooky_Real_Time/docs/gate2_review_attempt3.md` (cited **G2-3**): FAIL on the log's row capacity under D4; the design held.
- **Gate 2 attempt 4**, `…/gate2_review_attempt4.md` (cited **G2-4**): FAIL on the bound's derivation (chained holds) and two citations; the design and 1,024 held. Revision 5 adopts its derivation.
- **The prototype is not this design [G2-2 N-1].** F8-F13 measured revision 1's mechanism: the v2.1 bound recorded at the boundary, a hold not cleared at reset or attach, and no inline rule. Revisions 2-3's D2 bound and D4.4 (i′), D4.5-D4.7 are unprototyped. Gates 3-4 re-run, on the real implementation, the Oracle (four titles, `/KBRST`), T-PFULL and the board's F and K images. The board's gain (F11) rests on the waits' removal, which every revision keeps.
- **Amends and annotates:** the table at the end.

## What revision 2 changes (from G2-1)

| G2-1 | revision 2 |
|---|---|
| B1: revision 1's lazy merge took bits of lines closed inside the current step; timing-dependent on cores | D2: the read takes lines ≤ `den_serial − 2`, evaluated at the read (his "(b)"); deterministic by ADR-0066 D4's own argument; the semantic change declared |
| B2: D5's wait re-entered `am_bus_deliver_rows` | D4.6 (d): the inline drain neither waits nor calls `deliver_rows`; it always frees room (proved) |
| B3: the hold against the wait-everything drains; audio attach/detach uncovered; the final detach's tail | D4.6: a per-caller table; audio attach/detach gets `drain-sink`; D10.2 restated on prefixes |
| B4: `pres-full` contradicted four ratified texts | withdrawn: no new wait at a full log |
| B5: the full-queue wait called "a barrier" | removed from the Manifest; his 2026-10-11 decision followed |
| B6: four citations | corrected (D4.5, D6.1, D7.1; the Manifest's "or reset") |
| C1-C13, N1-N6 | addressed where marked `[G2-1 Cn]` |

## What revision 3 changes (from G2-2)

| G2-2 | revision 3 |
|---|---|
| B-1: "no title in scope reads `CLXDAT`" | "no title of the acceptance set, nor *Spooky Town*" (R0516; F1); the cost for titles that read it stated (D2.4); R-CLX-WAIT's trigger |
| C-1: Manifest contradictions | Manifest v2.2 revision 3: §15.6, the observe rule's (e), positions, at the barrier, §17.5, Appendix A, the record queue defined |
| C-2: ADR-0072 D1's single writer and no rewind | kept: free-running mark counters, no reset at switches; the hold as an epoch pair; `pulled` written only by `am_bus_deliver_rows`; `del_close` dropped (D4.1-D4.5) |
| C-3: P → S delivery named but not made | the cores drain is active on a started cores machine in P and S fields alike; no delivery at the switch (D4.2) |
| C-4: P1 false after S → P | `pub = den_serial − 1` release-stored at S → P (D4.2; Amends row 13) |
| C-5: ADR-0067 D3 (ii) | Amends row 22 |
| C-6: R-EXP-INLINE understated | restated, with its exception in D1.2 and the measured peaks (D4.7) |
| C-7: D10.2's E lines, A-T, END, the excess | restated (D10.1-D10.2) |
| C-8: `fqw` on the host | informational on the host; the board's reading is the rule (D10.3) |
| C-9: the latency bound | stated (D1.3 (c), D4.9) |
| N-1-N-12 | addressed in place, marked `[G2-2 N-n]` |

## What revision 4 changes (from G2-3)

| G2-3 | revision 4 |
|---|---|
| B-1: the log's rows bound under D4 (two long steps plus the lag) | `AM_PRES_ROWS` 512 → 1,024, the bound derived (≤ 714 on the acceptance set), so the inline drain cannot fire there; R-EXP-INLINE restated, its trigger `inline_drains > 0`; an F-line or END difference is a FAIL returned to Francesco (D4.7, D10.2; Amends row 8) |
| C-1-C-6 | the Manifest's "(a)–(e)"; the record queue's clause on the full-queue wait removed; `site=read` removed; "each sink"; revision numbers; the `CLXDAT` window wording |
| N-1-N-11 | in place, marked `[G2-3 N-n]` |

## What revision 5 changes (from G2-4)

| G2-4 | revision 5 |
|---|---|
| B-1: field-end groups can be held one after another, so the bounds assuming one held field end are false | D4.7 by case: 857 rows, 3,428 samples, at most two held field ends on the acceptance set, reach M > ~270 lines across reads; D4.8 (ii), D4.9, D1.3 (c), D10.1 and the Manifest restated; T-HOLD and T-MARKS cover a chained hold |
| B-2: R0528's `test_present_unit.c` T-FULL (a)/(b) missing from D11; Context 12 counts rows, not lines | D11 lists them (with `CMakeLists.txt:2551`, `:4468`, R0528's mutants); D10.1 says "128 window rows (about 172 lines)" |
| C-1-C-4 | sizes (1,856-byte rows, ≈ 0.98 MB, the `.bss` bound checked); Gate 3 measures the longest step (≤ 270); D5's last sentence in Amends row 8; the start refusal's Amends row 24 |
| N-1-N-6 | in place |
| *(5.1)* G2-5 PASS WITH CONDITIONS, `gate2_review_attempt5.md`: C-1 the derivation's premise and steps; C-2 the call graph (no pin's caller set changes); C-3 the Manifest's first clause; N-1-N-6 | applied in place, marked `[G2-5 …]` |

## Context

1. **The problem, measured.** After R0553, *Spooky Town* was below real time in 19 of 70 valid K windows. In each, core 0 (the bus process) waited for core 1 (Denise): `W_P` was 16-23 % of `T_P`, while Denise's busy time `D_1` stayed under B.
2. **The cause (F7; F11 on the board).** ADR-0080 holds Denise within about two lines of the bus process by two waits:
   - the merge's, at every step boundary (D8.3);
   - the field end's, at every wrap (D7.4).

   With them the cores cannot overlap more than a line or two.
3. **Path (a), prototyped (F8) and measured (F9-F13).**
   - Without both waits, Denise runs up to the record queue's depth (256 records, `AM_DEN_POOL`) behind.
   - On the host the frames and audio are exact on the three titles and *Spooky Town*.
   - On the board: core 0 never waited, the lag peaked at 44 lines, `D_1` reached at most 95.3 % of B, `ratio=100` throughout, no crackles.
4. **What it does not give:** his Q2 a margin (0.95 B). That is the second release of his Q1 c (R-SPOOKY-MARGIN).
5. **Why an ADR and the Manifest.**
   - Collision bits enter the machine at a read.
   - There is a cross-core wait inside a line.
   - The timing of the sinks follows core 1.
   - Two waits that ratified text requires are removed.
   - This is Manifest §17.3 content and §6.3 architecture.

## Decisions

### D1 - The contract, and what stays exact

1. This ADR implements Manifest v2.2 revision 5. If v2.2 is not ratified, it is void.
2. **Exact:**
   - every frame and every audio sample against the Frozen Reference on the acceptance set (ε = 0);
   - every `CLXDAT` read between the serial, deferred and cores schedules;
   - every sink-observable output between the serial and cores schedules, **except** in R-EXP-INLINE's construct (D4.7). That construct is unreachable on the acceptance set by D4.7's bound, and reachable only by a title whose steps exceed it. The deferred schedule is test-only and cannot be logged (ADR-0072 D3); its in-read delivery is D2.8's [G2-2 C-6, N-4].
3. **Changed, deterministically:**
   - **(a) the `CLXDAT` value in one case:** a read inside a step that has crossed a line's end returns that line's predecessor's collisions earlier than under v2.1 (D2.4);
   - **(b) the barrier hash**, which publishes the merge where it runs (D2.5);
   - **(c) the step at which a sink receives a callback:** later, in the same order. An item reaches its sink at the first driver read after Denise has replayed the line that closed its step **and the field-end groups held ahead of it have been read**: at most P = 256 records of Denise's work, plus the reads of those held groups (at most two on the acceptance set, D4.7) [G2-2 C-9; G2-4 B-1];
   - **(d) the length of a cores run's barrier and output streams** past the serial run's end (D10).
4. **A loss of coverage, declared [G2-1 C8].** Under v2.1 every boundary's first barrier hashed the post-filter collision mask, so the schedules' collision computations were compared on every line. Under D2 they are compared only where a program reads `CLXDAT`, and no title of the acceptance set does. T-CLXSEQ (D11) replaces the comparison with a guest that reads `CLXDAT` on every line.

### D2 - Collision bits enter `CLXDAT` at the read (his "(b)")

1. **The boundary no longer merges.** `machine_merge` and its call at the step's end (`am_machine.c`, ADR-0068 D1) are removed, so the serial schedule's boundary does nothing for collisions.
   - The cores schedule's `WAIT_MERGE` at the step's end (ADR-0080 D8.3) is removed.
   - The deferred (test) schedule keeps its boundary replay, `am_bus_den_wait(upto)`, for row delivery, and merges nothing there [G2-1 N2].
2. **The read's merge: `am_bus_clx_read_sync(bus)`**, a new function in `am_bus.c`. The memory's custom-read dispatch calls it immediately before `am_chipset_custom_read_effect` for the `CLXDAT` select, through the read path's bus (`am_memory.c:485`; precedent `am_bus_drive_sense_bits`, `am_memory.c:615`). **No function pointer enters `am_chipset_t` or `am_bus_t`**, so two machines stay byte-comparable (F4). Its body is today's merge body (`am_machine.c:330-351`), moved into the bus, with the bound computed at the read:
   - if `den_serial < 3`, return (no line ≤ 0 exists);
   - `bound = den_serial − 2`;
   - `am_bus_den_wait(bus, bound)`: on cores, the spin `WAIT_MERGE` (P1: `bound < pub = den_serial − 1`); on the deferred schedule, the replay up to `bound`; on the serial schedule a no-op, because Denise is at `den_serial − 1` (each record is replayed at its hand-over, `am_bus.c:1325`);
   - the take under the collision lock: `am_denise_take_merge[_locked](den, bound, keys)`, with no wait inside the section (P2);
   - the reset filter against `bus->den_last_reset_key`;
   - Erratum E1's OR into `chipset->clxdat`, and the OR into `clx_merged`.
3. **Why the result is the same on every schedule (§4.4).** This is ADR-0066 D4's argument, `0066:150`, with S+k−2 replaced by `den_serial − 2` at the read.
   - At the read the last published record is `den_serial − 1`. The open record is unpublished, so Denise has replayed either `bound` or `bound + 1`.
   - If she has replayed `bound + 1`, her fold has put lines ≤ `bound` into `due`, and `last` is `bound + 1`. The take (`den_take_merge_body`, `am_denise.c:2352-2367`: `due` always, `last` only if `last_serial <= upto`) returns `due`: the lines ≤ `bound` not yet merged.
   - If she has replayed exactly `bound` (the wait guarantees at least that), `due` holds lines ≤ `bound − 1` and `last` is `bound`'s. The take returns both: the same set.
   - Lines merged by an earlier read were taken from the accumulators and cleared, so they are not taken again.
   - The filter's input, `den_last_reset_key`, is bus-process state at the read.
   - So the merged mask, and with it the value the read returns and clears, is a function of the bus process's state alone, equal on the serial, deferred and cores schedules. **T-CLX** proves it (D11).
4. **What changes for a program (declared; his decision "(b)").** Under v2.1 a read in open line L returned the lines ≤ U, U being the last boundary's S+k−2. Under D2 it returns the lines ≤ L−2.
   - When the last boundary closed line L−1 (the read is in the step after the one that crossed into line L, the common case), U = L−2, and the two are equal.
   - When the current step has itself crossed one or more line ends before the read, U < L−2, and D2 returns lines U+1..L−2 earlier.
   - **Manifest v2.2 §17.6:** the window ends at line N+1's last clock, not at the first step boundary after it. **No title of the acceptance set, nor *Spooky Town*, reads `CLXDAT`** (R0516's counts; F1) [G2-2 B-1], so the Oracle cannot see it. T-CLX asserts the predicted set of differing reads against a v2.1 build, cascade included (a read that returns bits early clears them, so the next read differs too) [G2-2 N-6].
   - **The cost for a title that reads `CLXDAT`** [G2-2 B-1]: each read waits until Denise has replayed line L−2. That is up to her lag behind the bus process, at most P records and 44 lines measured on *Spooky Town* (F11), so roughly one v2.1 drain a read. Its board cost is unmeasured (R-CLX-WAIT).
   - E1's partial clear is exact because bits enter `clxdat` only inside the read, before the value is returned.
5. **The published state.** `clxdat` and `clx_merged` are hashed at the line barrier as today (`am_machine.c:1275-1279`); `clx_merged` accumulates the syncs since the last first barrier, which hashes and clears it.
   - The per-line hash of a v2.2 machine differs from a v2.1 machine's, and is equal across the v2.2 schedules and runs (D2.3).
   - **`am_bus_t` gains no member** [G2-1 C1, N1]: the bound is computed at the read. The machine's sizes (OFF 1,486,032; ON 5,060,736) are unchanged, and Gate 3 measures them against the pins (`main.c:242`, `mmu.h`, `test_disk_drive.c`).
6. **A stall at the read [G2-1 C2; G2-2 N-2].** If the wait expires (Delta) or the lock's does (Delta_lock, ADR-0080 D10), the stall record is set: `wait=merge` or `wait=lock`. Under D2 `merge` arises only at a read, so the name identifies the site. `site=` keeps its caller-derived meaning (the step). `am_cores_stall_t` gains no field, and the grammar is unchanged but for `wrap`'s retirement. The sync raises the machine's capacity flag (`chipset->den_record_overflow = 1`, the R-DN1 pattern) and does not merge. The step then returns `AM_ERROR_WORKER_STALLED` (ADR-0080 D10.4, before the capacity status) and the driver halts with the named `FATAL`. The value the 68000 read in the failing step is never observed by a continuing run.
7. **Unchanged:**
   - Denise's accumulators, their keys, their lock and its three writers (ADR-0066 D4, ADR-0080 D5);
   - the reset-only record's processing;
   - the read-clear.

   The bus's call is the merge's one call site.
8. **Entry paths [G2-2 N-4, N-5].**
   - The sync runs on every path that reaches the `CLXDAT` read effect, the prefetch path (`am_memory_prefetch_read16`, `am_memory.c:1297-1316`) included.
   - It is a no-op when `memory->bus == NULL` (`am_memory.c:862`): no Denise process is attached.
   - On the deferred (test) schedule, `am_bus_den_wait` replays records inside the read and its delivery calls the sinks there (`am_bus.c:1405-1410`), with `on_frame`'s guard taken from the timing at the read. That is an in-clock delivery of R-PA5's class, on a schedule that cannot be logged. It is declared, not changed.
9. **Members kept [G2-2 N-3].** `wrap_pending`, `wrap_serial` and `step_close_*` (`am_bus.h:659-661`, `:698-699`) stay as members, unused by the cores schedule, so no size changes. Their removal is a later release's.

### D3 - No field-end wait

1. `am_bus_cores_step_end` no longer waits at a wrap: `wrap_pending`, `wrap_serial` and `WAIT_WRAP` leave the cores schedule (ADR-0080 D7.4 amended).
2. The mark (`rec->eof`, copied into the row; ADR-0080 D7.1-D7.3) stays. The field end reaches the sinks with its step-group (D4).
3. `ww` and `wws` read 0 by construction, and stay printed until a later release removes them.

### D4 - The drain behind Denise

1. **Where the state lives.** `am_present_log_t` (ADR-0072 D1, caller-owned) gains the following, so `am_machine_t`'s size is unchanged (D2.5):
   - a ring of `AM_PRES_MARKS` = **2,048** marks `{uint64_t close; uint32_t smp; uint32_t pad;}` (16 bytes; 32 KB) [G2-1 C1], with `mk_w` (the producer's) and `mk_r` (the drain's);
   - `mk_last` and `mk_so` (the producer's);
   - `pulled` (`am_bus_deliver_rows`'s alone; monotone, because `replayed_serial` is);
   - `hold_at` (the drain's alone) and `entry_epoch`, both `uint64_t`; `entry_epoch` is written by one bus function alone, `bus_pres_entry`, called by the seven entry points (step, line advance, reset, display attach and detach, audio attach and detach) after their refusals [G2-4 N-2] (ADR-0072 D4: a refused call changes nothing) [G2-3 N-1, N-2];
   - `inline_req` (`bus_pres_make_room`'s alone, set and cleared around its call of `am_bus_present`, D4.7);
   - `in_adv` (`am_machine_line_advance`'s alone; set after its refusals, not at entry, so a refused call changes no log byte (`test_present_unit.c:160`); a no-op when `bus->pres == NULL`; cleared on **every** return path [G2-4 N-3], the step-error return at `am_machine.c:1394-1397` included [G2-3 N-2]);
   - **and the row ring grows: `AM_PRES_ROWS` 512 → 1,024** (D4.7) [G2-3 B-1].

   **ADR-0072 D1's rule is kept [G2-2 C-2]:** every word has one writer, and no counter rewinds (`mk_r`, `mk_w` and `entry_epoch` are free-running). R17's writer list gains each word by object and function. The board's `g_pres_log` grows by about 0.98 MB of BSS: 512 more rows of 1,856 bytes, plus 32 KB of marks [G2-4 C-1]. `check_rpi4_boot_image.sh:188` bounds the cores image's `.bss` at 8,388,608 + `g_machine` − 1,486,032 = 11,963,312 (the non-cores images at 8,388,608) [G2-5 N-1], and the prototype's 9,204,384 becomes about 10.19 MB. Gate 3 checks it.
2. **When the cores drain is active [G2-1 C9; G2-2 C-2, C-3, C-4].** Exactly when `bus->cores != NULL` and `cores->started`, **in P and S fields alike**.
   - In an S field of a K image, core 0 replays inline, so every group is deliverable at once and the same rule delivers it. No state is reset at a switch, and the P → S switch delivers nothing: its `drain-switch` waits for the worker to be idle and pulls rows, as ratified.
   - **At the S → P switch** core 0 release-stores `pub = den_serial − 1`, equal to `replayed_serial`, so the worker stays idle (`b.hi`, ADR-0081 D2.3) and P1 holds for a read before the first close of the P interval (amending ADR-0080 D8.4 site 2, Amends row 13). T-CLX has a case in a SWITCH+CHECK build.
   - **At `am_bus_cores_start`** the mark ring is empty (`mk_r == mk_w`, as the log's attach left it). Cores start checks that every closed record is replayed (`am_bus.c:1784`), not that its rows are delivered. Since no mark covers rows left in the log, the start is **also refused unless the log holds no row** (`row_r == row_w`). A machine stepped on the serial schedule meets this after any **successful** step, because its step-end drain delivers every logged row; a failed step leaves its rows (C-PRES-ERR). This refusal amends ADR-0080 D3.4's list of refusals (Amends row 24) [G2-3 N-5; G2-4 C-4].
   - **On a cores machine that is not started**, or after `am_machine_cores_stop`, the drain is today's. **`am_machine_cores_stop` with marks pending** [G2-2 N-7] is a teardown (ADR-0080 D8.4 site 9: "rows still in the ring are not delivered"): pending marks are disregarded, and a detach after the stop delivers the log's contents in log order. No driver reads a partition after a stop.
3. **The push, at the end of every successful step while the drain is active**, immediately before `am_bus_present` (ADR-0072 D3 (a)), with `close = den_serial − 1` and `smp = smp_w`:
   - if the ring is empty and `close == mk_last`, nothing is pushed (D4.4 (iii));
   - else if the ring is non-empty, `close == mk_last` and `mk_so`, the last mark's `smp` is set (coalesced);
   - else a mark is pushed, with `mk_so = (close == mk_last)` and `mk_last = close`.

   A push into a full ring raises the capacity flag and appends nothing. **It never calls the drain**, so the caller set of ADR-0072 R16 (b) is unchanged.
4. **The step-end drain** (`am_bus_present` from `am_machine_step`; also the reset's, D4.6 (b)) while the drain is active. All sample comparisons use wrap-safe free-running arithmetic, `(int32_t)(smp − smp_r) > 0` [G2-1 C9].
   - **(i)** If held (`hold_at == entry_epoch`, D4.5), return.
   - **(i′) Before `draining` is set:** one call of `am_bus_deliver_rows`.
     - On cores, that function first records `log->pulled = acquire(replayed_serial)`, loaded before its first peek. Denise makes a row visible before she stores `replayed_serial` (ADR-0080 mutant 13's order), so every row with serial ≤ `pulled` is then in the log.
     - **[Amended by A1.2, RATIFIED 2026-11-10: the value is loaded before the first peek and STORED into `pulled` after the last row, when the call returns - `pulled` is always the last completed pull's, also for an inline drain run inside the call.]**
     - **The delivery bound** is `bound = max(pulled, the newest log row's serial)`. A row of serial s in the log means Denise has replayed every record ≤ s, in order, and every row of those records is in the log (the ring is FIFO).
     - If the log fills during that call, `bus_pres_make_room` runs the inline drain (D4.7) normally, because `draining` is still 0. No delivery runs with a ring full and `draining` set.
   - **(ii)** With `draining` set, while marks are pending, take the oldest `{close, smp}`:
     - if `close > bound`, stop: every group with `close ≤ bound` has all its rows in the log;
     - deliver the samples up to `smp`;
     - deliver the log rows with `serial ≤ close`, each `on_frame` right after its marker's `on_line` (ADR-0072 D3's order);
     - advance `mk_r`;
     - if the group delivered a field end, set `hold_at = entry_epoch` and return.
   - **(iii)** When (ii) has used up the marks (none pending), deliver every remaining logged sample, and no row. This covers the trailing samples at the reset's and at `drain-sink`'s drain (ADR-0067 D3 (iii)) [G2-3 N-3].
5. **The hold: one step-group with a field end per driver read.**
   - **Why.** On the serial schedule a field end is delivered by the step that wraps, the last step of its line advance. The exporter's F line closes after it over the rows and samples delivered by then: "Every sample delivered during the step that contains the field wrap belongs to the closing field" (ADR-0067, quoted at ADR-0072 D3). Without the hold, a catching-up drain moved 4 samples a field across fields on the host (F8).
   - **Released** when `entry_epoch` advances. `bus_pres_entry` increments it at the entry of `am_machine_step` when `in_adv` is 0 (the board reads after every step), at the entry of `am_machine_line_advance` (the exporter reads after every advance), and at the entry of `am_machine_reset` and of every sink attach and detach. The log's attach zeroes the log (`am_bus.c:1593`), so the attach is the writer of the initial values. `bus_pres_entry` runs before any drain of an active cores machine and makes `entry_epoch` ≥ 1 while `hold_at` is 0, so nothing is held at first [G2-2 C-2; G2-3 N-1].
   - **The unit is the step-group.** A step that wraps twice delivers both markers in its group, as one serial drain delivers every row of its step in log order (ADR-0072 D3) [G2-1 B6].
6. **The callers, one by one** [G2-1 B3]:

| | caller | waits first | delivers | hold |
|---|---|---|---|---|
| (a) | the step's end (ADR-0072 D3 (a)) | nothing | D4.4 | applies |
| (b) | the machine reset's end (D3 (b)), after `drain-reset` (ADR-0080 D8.4 site 3: every closed record replayed) | `drain-reset` (unchanged) | D4.4 | applies; released at reset entry. A field end delivered here is read by the driver after the call (D6.2) |
| (c) | display attach and detach, **audio attach and detach** (D3 (c); `bus_audio_change`, `am_bus.c:936-948`) | `drain-sink`: every closed record replayed (ADR-0080 D8.4 site 5, **extended to the audio sink's change**) | **every group**, ignoring `hold` (every close is replayed, so (ii) cannot stop), to the outgoing sink | ignored, so ADR-0067 D3 (iii)'s "the current sink first" holds for audio too |
| (d) | the producer when a ring is full (`bus_pres_make_room`, E-PRES-FULL, D3 (d)) | **nothing** | D4.7 | ignored, never set |

   *(Revision 2's row (e), a delivery at the P → S switch, is withdrawn [G2-2 C-3]: the switch makes no `am_bus_present` call, and none is added. D4.2 keeps the rule active in S fields.)*

7. **The inline drain (d): no wait, no `deliver_rows`, and it always frees room** [G2-1 B2, B4]. **The call graph** [G2-5 C-2]:
     - `bus_pres_make_room` calls `am_bus_present`, as today (R16 (b) unchanged). Around the call it sets and clears a producer's word of the log, `inline_req`.
     - `am_bus_present`'s cores branch runs D4.7 when `inline_req` is set, and D4.4 otherwise. On the serial schedule `am_bus_present` is today's.
     - So `am_bus_present` stays the only caller of the sinks (R16 (a)) and the one writer of `row_r`, `smp_r`, `mk_r` and `hold_at` (R17's pins `row_r`/`smp_r` ⇒ `am_bus_present` unchanged; the new words added). No pin's caller set changes.
   - **[Annotated by A1.2, RATIFIED 2026-11-10: "as in D4.4 (i′)" reads the completed-pull `pulled`; the proof of every-row-present and no-stranding for the row-ring, sample-ring and both-full triggers is A1.3.]**
   - **What it does:** with `bound` computed as in D4.4 (i′) from the log as it stands (no reload of `replayed_serial`, no pull), it delivers in order every pending group with `close ≤ bound`. Then, for the oldest remaining group (`close > bound`), or the unmarked current step if none remains, it delivers that group's samples up to its `smp` (`smp_w` for the current step), then every row in the log. It does not call `am_bus_deliver_rows` (the outer call holds a peeked row, `am_bus.c:1566-1576`), and it does not set `hold`.
   - **Why every log row belongs to that oldest group (the prefix property).** Rows enter the log only through `am_bus_deliver_rows`, in serial order. Every earlier group has just been delivered. Every log row's serial is ≤ `bound` < the oldest remaining group's close.
   - **Why rows always make room.** Every row in a full row ring belongs to that group, and is delivered after the group's samples, which precede them in the serial order. N6: ADR-0080 D4.6's ring bound therefore holds; the log never stays full.
   - **Why samples always make room.** The output stage produces one stereo sample every 64 colour clocks: 227 / 64, so at most 4 a line. Unreplayed closes lie within the last 256 closed lines (the full-queue wait). The inline drain's `bound` is current, not the step's start's: the in-clock pulls at every line end (`am_bus.c:206-213`) refresh `pulled` and the newest log row. A frozen bound would overflow on a 1,170-line step (1,170 × 3.55 ≈ 4,150 > 4,096) [G2-3 N-10]. So the samples behind the oldest undeliverable point number at most 4 × (256 + 1) = 1,028, below the ring's 4,096. A full sample ring always holds deliverable samples.
   - So the capacity flag in `bus_pres_make_room` stays unreachable through the machine API, as ADR-0072 D5 states. **No wait on another core is added** (ADR-0072 Q4 and ADR-0079 D2.5 hold; ADR-0083's annotation "not a wait on another core" stays true).
   - **Its reach, bounded (R-EXP-INLINE) [G2-2 C-6; G2-3 B-1].** An inline drain that fires delivers through field ends and past a held group. Each sink still receives its own stream in order. But the exporter's `on_frame` only sets a flag (`refexport.c:172`) and its `frame_hash` resets only when the F line is written (`:544`), so two field ends in one read **collapse into one F line**. Every later F line then shifts against the golden, and END, which folds them (`:534`, `:575`), differs too. The timing-dependent result is an exception to D1.2. **D4.7's job is therefore to make it unreachable where it matters, by capacity:**
     - **What the log holds under D4** [G2-4 B-1]. Let C be the last closed serial and c_last the last delivered close. The log holds at most C − c_last rows, because rows enter one per serial, in order, only up to what Denise has replayed. The full-queue wait keeps Denise at most 255 records behind (`am_bus.c:1262-1263`). With M the longest step's lines, P = 256 and F the field's lines, there are three cases:
       - **no hold:** at most M + (P − 1) + M + 1 = 2M + P − 1;
       - **one hold:** the same bound, since the held group's close is the drain's stop;
       - **chained holds:** a drain stops after each field-end group, so field-end groups can be held one after another, one per driver read. Their **wraps** are F apart, and each close lies at most M − 1 lines after its wrap, so consecutive held closes are at least F − (M − 1) apart [G2-5 C-1 (a)]. Let D_n = C − c_last at the drain of the n-th chained hold, with D₀ at the first hold: D₀ ≤ M + (P − 1) − 1, and D_n ≤ D₀ + n(M − F) + (M − 1). Since M < F the maximum is at n = 1, and the step in progress adds at most M rows, so rows ≤ D₁ + M ≤ 4M + P − F − 3 [G2-5 C-1 (b)].
       - So **rows ≤ max(2M + P − 1, 4M + (P − 1) − F − 2)**.
     - **On the acceptance set** (M = 229, the longest step, *State of the Art*, ADR-0072 Context 6; F = 312): **857 rows**, and **samples ≤ 4 × 857 = 3,428 < 4,096**, so the sample ring bounds the reach too. At most **two** field-end groups can be held ahead of any group [G2-5 C-1 (c)]. At the read after a hold whose group has wrap w, C − w ≤ D₀ + (M − 1) + M = 940. A third later wrap, w + 3F = w + 936, therefore falls inside that read's own step (936 > 711, the span before the step), so no closed group lies behind it. The board and the exporter (a read is one line advance, with at most one line-crossing step) give the same figure.
     - **On *Spooky Town*:** steps of at most 2,778 colour clocks, about 12 lines (the largest `max_step_cck` of `evidence/sitting_2026-11-08d/r0555_fnowrap3_spooky.log`); log peak 91 rows (largest `pres_peak`, 91/372); `pres_inline` 0 over the whole run.
     - **So `AM_PRES_ROWS` becomes 1,024** (ADR-0072 D5 amended, Amends row 8): 857 < 1,024, a margin of 167. The inline drain cannot fire on the acceptance set or on *Spooky Town*. *Spooky Town* has no stacking: chains need D₀ + 2M − 1 ≥ F, i.e. 3M + P − 3 ≥ F, and at M ≈ 12 that is 289 < 312 [G2-5 C-1 (d)].
     - **The premise M = 229 dates from R0528's era**, before R0549 and R0551. R0553's board capture of *State of the Art* (`releases/R0553_Denise_Replay/tests/target/sitting_2026-11-08/r0553_f_sota.log`, 54 status lines) reads at most 44,100 colour clocks, about 194 lines [G2-5 N-2]. **Gate 3 measures the longest step over the full acceptance set on the v2.2 host build and asserts it is ≤ 270** (the reach below) [G2-4 C-2].
     - **The cost:** about 0.98 MB more in each caller-owned log (rows of 1,856 bytes, plus the marks), the board's `g_pres_log` in BSS among them (D4.1's check). `am_machine_t`'s pins are unaffected.
     - **On the serial schedule** the larger log only drains inline later. R0528's `test_present_unit.c` T-FULL (a) (`:178`, an inline drain on the 585-line step) moves to a step of more than 1,024 lines, and T-FULL (b) (`:186-192`, 700 lines to overflow the log) to more than 1,024 lines. Both are in D11's in-place list [G2-4 B-2 (a)].
     - **The reach:** the inline drain becomes reachable when 4M + 255 − F − 2 > 1,023, i.e. **steps of more than about 270 lines, consecutive across reads**. On the board a read is one step, so revision 4's "two steps within one read" was wrong.
     - **The trigger:** `inline_drains > 0` on a started cores machine (`pres_inline` on the board's status line, the exporter's log). A cores run with an inline drain on the acceptance set is invalid and returned to Francesco.
     - **T-PFULL** drives the construct with steps beyond the bound, and compares the per-sink streams, not the partitions.
8. **The mark ring's capacity, re-derived over groups** [G2-1 C9]. P = 256.
   - A row-mark is pending only (i) while its close is unreplayed, or (ii) while it is replayed but stands behind a held field-end group.
   - (i): distinct closes within the last P closed lines, so at most P.
   - (ii): behind held field-end groups (chained holds, D4.7) the replayed span can exceed P + 1 lines. But the extra lines come from long steps, which are few groups (one mark each), so the replayed pending groups number at most P + 1 plus one per held read. That is at most P + 3 on the acceptance set, and at most P + 1 + n for n chained holds [G2-4 B-1].
   - At most one samples-only mark stands between two row-marks (coalescing), plus one at the end.
   - So pending marks ≤ 2 × (2P + 3) + 1 = 4P + 7 = 1,031 ≤ 2,048 on the acceptance set: `_Static_assert(AM_PRES_MARKS >= 4u * AM_DEN_POOL + 7u)`. Where steps exceed the reach, the margin of 2,048 − 1,031 = 1,017 covers about 500 more chained holds. The inline drain pushes no mark. T-MARKS drives the worst case, a chained hold included.
9. **What a sink observes.** Each sink receives the serial schedule's stream, in its order. Cross-sink order and the field partition at every driver read are the serial schedule's except in R-EXP-INLINE's construct **[and, by A1.1 (RATIFIED 2026-11-10), at a sink attach or detach made while Denise is behind with a field end pending]**. Only the step at which each item arrives changes: at the first driver read after Denise has replayed the line that closed the item's step **and the field-end groups held ahead of it have been read**. That is at most P records of Denise's work plus that many reads (at most two on the acceptance set, D4.7) [G2-2 C-9; G2-4 B-1].

### D5 - (withdrawn in revision 2)

Revision 1's `pres-full` wait is withdrawn; D4.7 replaces it.

### D6 - The exporter (the new-machine build, both schedules [G2-1 C5])

1. **The scripted events follow the watch's FIELD** (ADR-0069 D6's driver-independent field, which the keyboard tick and the pointing hook already follow in that build), not the presented field count.
   - A counter `ev_field`, incremented at the watch's FIELD, replaces `s->field` in the event predicate and in the `E` line, in the `RX_NEW_MACHINE` build on every schedule, so the serial and cores exporters apply events at the same machine point, including after a case (a).
   - The two counts differ only after a case (a) (ADR-0069 D6). ADR-0069 records no case (a) on the titles (`0069:245`) [G2-1 B6], so the goldens are unchanged. T-EXP-EV checks it on the three titles.
2. **A field end delivered by a `/KBRST` reset's drain is read before the next advance** (`goto rx_read_field`), where the serial build reads the F line before the reset (ADR-0069 D9's order).
3. F8 proved both changes exact (the `/KBRST` case: rows, audio, F and E lines SAME).

### D7 - Presentation on the board

1. **The cut's buffers are published at the first line boundary after the cut** (F12).
   - Under D4 the marker, and so the cut (`ks_cut`, ADR-0084 D6), comes after core 0's FIELD hook. ADR-0072 D8's Form H rested on "every FIELD step has drained a marker", and that premise is amended.
   - The buffers then waited a field: `cdrop` and `frep` about ten times R0553's (F12).
   - **Decision:** with the flip worker active, `ks_boundary` (the HAL's line boundary that does not close a field, run between steps, ADR-0068 D5) calls `am_fb_rpi4_fc_publish_closing`. It is a no-op when nothing is closing. The FIELD hook's publication stays.
   - **It is not the cut** [G2-1 B6]. ADR-0084 D6.2's "no clean" binds `ks_cut`, which is unchanged. The publication cleans, as at the FIELD hook, between steps, never inside the clock.
   - **B1-HANG [G2-1 C11].** Under the cut the publication cleans with `fb_clean_lines_nohook`, ADR-0084's level-1 fix (Note of 2026-10-31: "its one caller is the publication"), so the new call site carries no wait hook. R-HOOK-L2 (level 2) is unaffected and stays open.
     > **[Changed by ADR-0084 Amendment A-4 (R0582), RATIFIED by Francesco 2026-12-07 ("a: ratifico (Recommended)"); the late-field rule L1 ("L1: parte appena pulito"); placed 2026-12-07 at R0582's Gate 3.]** (A-4.6 row 21) `ks_boundary`'s publication DOES NOT CLEAN (core 2 cleans, ADR-0084 A-4); the sentence above about the publication's clean and this B1-HANG sentence are moot (no clean on core 0 in the publication, with or without the cut); R-HOOK-L2 (level 2) is unaffected. The text above is not removed.
   - The HAL pins that name the publication's callers (ADR-0072 R16, R18's driver-read list is untouched: `ks_boundary` reads `g_fc_active`, HAL state) are amended (Amends row 20).
2. **F13, decided.** *Capricorn One*'s `cdrop` is about 1.7 times the shipped range and `frep` 7 % above, under F12's fix.
   - **His words: *"ok la accetto come differnza dichiarata"*.**
   - R-PRES-F13 is a disclosed difference. At Gate 4 the counters are recorded and his eye decides; if he sees stutter, it returns to him.
   - F13's suggestion of a phase-reference mechanism is **not** carried: his decision makes it unnecessary [G2-1 C10].
3. **The no-flip-core fallback** (a refused grant, ADR-0084 D3.8) presents with the log's last drained marker's parity, which under D4 can be the previous field's (ADR-0072 D6, D8). It is not the shipped path. R-PRES-LAG-FALLBACK, Q3.
4. **The audio controller** (ADR-0056) sees the device ring's lagged fill. F11: `ratio=100`, the ring near 2,000, no drift. No change.

### D8 - The K instrument (ADR-0081)

1. `drain-switch`'s cycles join `W` in the K reading. Under D4 that wait drains Denise's lag inside the P interval, uncounted (F10).
2. **`AMINDS_CORES_K_ALLP`** makes every interval P. It is research and acceptance only, enters CS10's `-D` sets and refusals, and is refused with the shipped options [G2-1 N4].
3. **R-SPEED-SPOOKY's closing rule** (ADR-0042 A1.6, Amends row 16), on *Spooky Town*:
   - (a) on the all-P K image, every valid window reads `T_P ≤ B`, `W_P = 0` and `D_1 ≤ B`, with `throttled` = 0 [G2-1 C6: `T_P ≤ B` kept; under all-P it reads the pacing, so it states that core 0 keeps the pace];
   - (b) on the shipped image, `ratio=100` in every window after t = 30;
   - (c) his ear: no crackles.

### D9 - The waits, the table and the predicates (ADR-0080 D9, restated)

1. **The core-0 waits:**
   - `fq` (unchanged);
   - **`merge`, at a `CLXDAT` read only** (D2.2; under D2 the name alone identifies the read, D2.6);
   - `drain-reset` (unchanged);
   - **`drain-sink`, at display and audio attach and detach**;
   - `drain-switch`, `quiesce` and `lock` (unchanged).

   **`wrap` is removed** (the grammar keeps the name, retired). No `pres-full`.
2. **Sites inside `enter_one_cck`'s reach** [G2-1 C13]: `fq`, `merge` at the read, and **`lock` at the read** (the take's critical section, Delta_lock).
3. **The wait-for table is unchanged in its edges.** Every awaited serial is ≤ `pub` (P1: `bound = den_serial − 2 < pub`), and P2 holds at the read. The worker waits only for `pub` and the lock, except in the W image, where ADR-0081 A1-18's hold waits for core 0 and its 200 µs quiet exit bounds every core-0 wait but `fq`, now including `merge` at the read [G2-1 C4]. The acyclicity argument of ADR-0080 D9 stands.

### D10 - The epsilon = 0 obligations and the Oracle rules (ADR-0080 D11 (5), D14, restated) [G2-1 B3, C12]

1. **Barriers** [G2-2 C-7 (d)].
   - The cores run's barrier stream is **at least as long** as the serial run's.
   - **The excess is bounded as follows** [G2-4 B-1, B-2 (b)]. The serial exporter stops after reading its last F line. The cores exporter stops after reading the same F line, which arrives once Denise has replayed its group's close and the field-end groups held ahead of it have been read. A group's close can lie up to one step past the wrap: steps span wraps by up to 128 window rows (ADR-0072 Context 12), about 172 lines. Core 0 is at most P − 1 records ahead of Denise, and up to two held reads add their steps. So the excess is at most about **(P − 1) + 3M lines plus the advance in progress**; F8 measured 151.
   - Every barrier hash is equal on the serial run's length.
   - Two cores runs are equal on their common length.
2. **Frames and audio** [G2-2 C-7].
   - Every `F` line is equal to the golden, line by line. **An F-line or END difference is a FAIL returned to Francesco, never excused** (D4.7 makes R-EXP-INLINE unreachable on the acceptance set) [G2-3 B-1].
   - **The `E` lines:** the serial run's stream is a **prefix** of the cores run's. The cores exporter keeps advancing past the serial run's stop with `ev_field` ahead of the presented count by the lag (`refexport.c:465-467`, `:557-561`), so it applies and prints the events of the excess lines [C-7 (a)].
   - The `S` lines and the `END` line are equal. The separate `barriers … writes …` line (`refexport.c:592`) follows item 1 [C-7 (c)].
   - **The rows file and the raw audio:** the serial run's are a prefix of the cores run's. The excess is at most the rows and samples of item 1's excess lines, delivered by the final detach's `drain-sink` (D4.6 (c)).
   - **A-T is restated with ADR-0080 A-T's own limit** [C-7 (b)]. Each sink's callbacks are compared in order on the serial run's prefix. Cross-sink order is exact only where no inline drain fires, and the step index is not compared.
3. **The counters:**
   - **`fqw` on the host is informational** [G2-2 C-8]. Under D4 Denise's lag on the host is bounded only by the host's scheduling: a descheduled worker thread lets the queue fill with exact output (§17.5). `oracle_cores.sh` prints `fqw` and each run's delay mode and asserts nothing on `fqw`. **The rule is the board's:** `fqw` = 0 on the acceptance set's and *Spooky Town*'s K and F captures at Gate 4 (F11 read 0 over the whole run);
   - with injected delays (ADR-0080 D10.6 (c)), `fqw > 0` is the designed backpressure;
   - `ww` = 0 always;
   - `mw` = 0 on the acceptance set. T-CLX and T-CLXSEQ count the merge wait's **entries** (`wait_n[MERGE]`), which every read makes even when it returns at once, rather than `mw`'s spun waits [G2-2 N-6].
4. **The board's forced-wait pair** (ADR-0080 D14; ADR-0081 A-Q3 (c): valid only if `fqw > 0` and `wws > 0`). `wws` is 0 by construction, so the rule can never be met. **Q2 for Francesco** [G2-1 C7]. **Answered 2026-11-09 (the page's Q3 a): the pair is valid if `fqw > 0`.** **No board sitting exercises `merge` at the read or `drain-sink` on audio**; the host's pthread proof does (item 5).
5. **Liveness.** The pthread proof (ADR-0080 D11 Part 1 (6)) is re-run with its recipes (585 and 1,170 lines), plus T-CLX, T-CLXSEQ, T-PFULL and T-HOLD under the delay generator, with P1 and P2 at every wait entry.

### D11 - Tests and mutants (Gate 3)

**Tests** (in R0555's `tests/`):
- **T-CLX:** a guest reads `CLXDAT` while sprites collide, including reads inside long steps that cross line ends, and with a `RESET` instruction and a machine reset between collisions and reads.
  - Every read must be equal across v2.2 serial, deferred and cores, the cores schedule with the delay generator on.
  - Against a v2.1 build (the base), the reads must be equal except exactly the reads D2.4 predicts, which are listed.
  - `wait_n[MERGE] > 0` (entries; D10.3) [G2-3 N-6].
- **T-CLXSEQ** (D1.4): a guest that reads `CLXDAT` on every line during sprite collisions, over thousands of fields. The barrier streams of serial and cores must be equal: the collision computation compared on every line again.
- **T-MARKS:** the ring's worst case (the pool full, a hold, an advance), with the bound asserted and `den_record_overflow` 0.
- **T-HOLD:** a two-wrap step; **two field-end groups deliverable at one read (a chained hold)** [G2-4 B-1]; `/KBRST` with a field end pending; display and audio attach and detach with a lag (every row and sample to the outgoing sink); F8's 4-sample case.
- **T-PFULL:** 585- and 1,170-line steps filling the row ring, and the sample ring, on cores against serial, with delays; `deliver_rows` never re-entered (an assertion in the test build); `den_record_overflow` 0.
- **T-EXP-EV:** `ev_field` equals `s->field` at every event on the three titles (D6.1).
- **T-PUB** (board, structural): `ks_boundary`'s call under `g_fc_active`; `fb_clean_lines_nohook` is the publication's clean.
  > **[Changed by ADR-0084 Amendment A-4 (R0582), RATIFIED by Francesco 2026-12-07 ("a: ratifico (Recommended)"); the late-field rule L1 ("L1: parte appena pulito"); placed 2026-12-07 at R0582's Gate 3.]** (A-4.6 row 22) T-PUB reads: "`ks_boundary`'s call under `g_fc_active`; the publication holds no clean (`fb_clean_lines*` absent from `am_fb_rpi4_fc_publish_closing`; core 2's `fw_clean` cleans)". The text above is not removed.
- **The Oracle scripts**, restated by D10, on the three titles and *Spooky Town*.

**Frozen tests and checks amended in place** (they belong where they live) [G2-2 N-8]:
- R0541: `test_cores_merge.c`, `test_cores_fa.c`, `oracle_cores.sh` rule (6), `test_cores_stall.c`, `test_cores_live.c`, `mutate_cores.sh`;
- R0542: `test_k_instrument.c`;
- `check_cores_structure.sh` CS6 (the wait callers: the read's `merge`, audio `drain-sink`);
- `check_cores_log_grammar.sh` (`wrap` retired);
- `check_denise_process_structure.sh` (14) (the merge's site in `am_bus.c`);
- `check_component_observation.sh` R16 and R17;
- `tools/research/run_guest_hash.c` (it folds `clxdat`, so its values change; a research tool, noted);
- **R0528: `releases/R0528_Presentation/tests/host/test_present_unit.c`**: T-FULL (a) (`:178`: `inline_drains > 0 && row_peak == AM_PRES_ROWS` on the 585-line step) and T-FULL (b) (`:186-192`: 700 lines to overflow), both moved to steps of more than 1,024 lines; their descriptions at `CMakeLists.txt:2551` and `:4468`; R0528's `mutate_presentation_code.sh` re-run [G2-4 B-2 (a)];
- R0541's frozen `docs/sources/verify_quotes_gate1.sh:171` and `verify_quotes.sh:126` pin `AM_PRES_ROWS 512u`. They are frozen records, not in ctest, and are not re-run [G2-4 N-6].

**Mutants** (a survivor is a Gate 3 defect):

| # | mutant | killed by |
|---|---|---|
| M1 | the hold removed | T-HOLD (4 samples), F lines |
| M2 | `entry_epoch` not advanced at reset entry | T-HOLD (`/KBRST`) |
| M3 | the hold per field end instead of per step-group | T-HOLD (two-wrap step) |
| M4 | samples-only marks not coalesced | T-MARKS |
| M5 | the push after `am_bus_present` | T-HOLD, the audio partition |
| M6 | the read's sync omitted | T-CLX |
| M7 | the read's wait omitted on cores | T-CLX with delays (timing-dependent values) |
| M8 | the read's bound `den_serial − 1` | T-CLX (timing-dependent values) |
| M9 | the boundary merge kept as well | T-CLX against the predicted set; barriers |
| M10 | the filter's key read stale | T-CLX (reset case) |
| M11 | the ring below the bound; or the push calling the drain | T-MARKS; the R16 (b) check |
| M12 | the inline drain calling `deliver_rows` | T-PFULL (assertion; overflow) |
| M13 | the inline drain stopping at an unreplayed close without delivering that group's log rows | T-PFULL (overflow) |
| M14 | audio attach/detach without `drain-sink` | T-HOLD (samples to the new sink) |
| M15 | `ev_field` reverted | T-EXP-EV; the scripted-input runs |
| M16 | `rx_read_field` removed | T-HOLD (`/KBRST`) |
| M17 | the `ks_boundary` publication removed | T-PUB; Gate 4's `cdrop` |
| M18 | the sample comparison not wrap-safe | a unit test across 2^32 |
| M19 | no `pub` store at S → P | T-CLX's SWITCH+CHECK case (P1 aborts) |
| M20 | the cores drain inactive in S fields (today's drain with marks pending) | T-HOLD in a K-like SWITCH run (order across groups) |

ADR-0080's mutants 9 and 23 (the wrap wait) are retired, and 17-18 are re-targeted (M7, M8).

### D12 - What does not change

The bus process; Denise's arithmetic and rows; the record and its mark; the pool's depth; the full-queue wait; the worker and its wake protocol; the collision lock and its writers; the Delta deadlines; the flip worker and `phi`; the shipped options' defaults; the Frozen Reference and its goldens; the acceptance set.

## Alternatives considered

1. **B1 (a): per-serial collision deltas** (ADR-0080 Alternatives 2's ring), so v2.1's values would be kept exactly. A larger change to ADR-0066 D4, which his "(b)" did not choose.
2. **The lazy merge alone, the field-end wait kept** (F4-F6): no gain on the board (F6).
3. **Path (b), a field-granular Denise** (F2): refuted by F6.
4. **A `pres-full` wait at a full log** (revision 1): contradicted four ratified texts (G2-1 B4), and is unnecessary (D4.7).
5. **A function pointer for the read's sync** (the prototype): breaks byte-comparability (F4).
6. **The merge wait kept, the field-end wait removed** [G2-2 N-12]: F7's line profile, scaled to the board, puts the per-line merge wait's cost in the waiting itself. With it kept, Denise could never be more than about two lines behind, and the stretches F7 read would stay above the bound. Not prototyped; F7's simulation is the reason.

## Consequences

- *Spooky Town* runs at 100 % on the board, with core 0 never waiting for Denise (F11). The margin is about 4-5 % on average.
- One cross-core wait inside a line, at a `CLXDAT` read, with its lock. No title of the acceptance set, nor *Spooky Town*, reaches it. A title that reads `CLXDAT` pays up to Denise's lag at each read, with its board cost unmeasured.
- `CLXDAT` is late by the window from a collision's colour clock to the end of the next line (up to two lines less one clock), where v2.1's window ran to the first step boundary after it.
- The barrier hash of v2.2 images differs from v2.1's. Board-against-host comparisons use v2.2 host runs.
- The picture reaches the screen a few milliseconds older (F13).

## Amends / Annotates (dated notes at ratification; the code is Gate 3's)

| row | text | change |
|---|---|---|
| 1 | ADR-0066 D3 (as amended by ADR-0080 D7.6): the field's rows "in the step that wrapped" on cores | amended: with the step-group, once replayed (D4) |
| 2 | ADR-0066 D4: the boundary's wait and first-barrier merge | amended: the merge at a `CLXDAT` read, bound `den_serial − 2` (D2) |
| 3 | ADR-0066 D4: "the first barrier hashes the post-filter mask" | amended: the mask the reads merged since the last first barrier (D2.5) |
| 4 | ADR-0066 D7 (13)/(14) and ADR-0068 D8 (`check_denise_process_structure.sh:277-296`: `clxdat` writers, `machine_merge`'s definition and callers in `am_machine.c`) | amended: the merge body in `am_bus.c`, one caller (the read) [G2-1 C4] |
| 5 | ADR-0068 D1: the boundary "waits for Denise ..., applies the collision merge" | amended: the boundary does neither (D2.1) |
| 6 | ADR-0063 D1 | annotated: the merge's wait is inside the line, at a read (Manifest v2.2) |
| 7 | ADR-0069 D6: the exporter's events follow `on_frame` | amended for the new-machine build: the watch's FIELD (D6.1) |
| 8 | ADR-0072 D1, D3, D5 | amended: the log's mark ring and words; the cores drain and its caller table (D4); the inline drain's rule (D4.7); **D5's capacity, `AM_PRES_ROWS` 512 → 1,024** ("512 is the next power of two above twice the peak measured": re-derived under D4, D4.7) [G2-3 B-1]; **D5's last sentence**, "With 512 rows the acceptance set never drains inline (peak 229); R0522's 585-line step does, by design (Q4)" (`0072:39`), and Q4's matching sentence, are amended: with 1,024 rows, a step of more than 1,024 lines drains inline [G2-4 C-3]. Q4's sentence (`0072:154`: "A terminal log is the cores' form, but it overflowed R0522's frozen 585-line test …") and Alternatives 3 (`0072:91`) are historical rationale and are **annotated**, not amended [G2-5 N-3]. Gate 3 updates `am_present.h:46-47`'s comment ("the shipped value is 512") [G2-5 N-6]. The caller set is unchanged |
| 9 | ADR-0072 D8: "every FIELD step has drained a marker" | amended: not under D4; the publication at `ks_boundary` (D7.1) [G2-1 C4] |
| 10 | ADR-0072 R16 (a), (b) and the publication's call sites; R17 | amended: the sink invocations stay in `am_bus_present` (its cores branch, D4.4 and D4.7); R16 (b) unchanged (`bus_pres_make_room` → `am_bus_present`); R17's existing pins (`row_r`, `smp_r` ⇒ `am_bus_present`, `check_component_observation.sh:2488`) unchanged, and the new words' writers added (`mk_r`, `hold_at` ⇒ `am_bus_present`; `mk_w`, `mk_last`, `mk_so`, `inline_req` ⇒ the producer; `pulled` ⇒ `am_bus_deliver_rows`; `entry_epoch` ⇒ `bus_pres_entry`; `in_adv` ⇒ `am_machine_line_advance`); the publication's new caller (`ks_boundary`) [G2-1 C4; G2-5 C-2] |
| 11 | ADR-0067 D3 (iii) | annotated: kept for audio on cores by `drain-sink` (D4.6 (c)) |
| 12 | ADR-0080 D7.4, D7.5 | amended: the wrap wait removed (D3) |
| 13 | ADR-0080 D8.2 gate 3, D8.3; D8.4 sites 2, 5-6 and the closing paragraph | amended: no merge at the step's end; the merge at the read; at S → P, `pub = den_serial − 1` is stored (D4.2) [G2-2 C-4]; `drain-sink` on audio; the in-clock sites `merge` and `lock` at the read (D9.2) |
| 14 | ADR-0080 D9; D10.4's grammar | amended: the wait list (D9.1); `wrap` retired; the `site=` grammar unchanged (D2.6) [G2-3 C-3] |
| 15 | ADR-0080 D11 (5) and checklist row (5) | amended (D10.3) |
| 16 | ADR-0042 A1.6, R-SPEED-SPOOKY | its closing rule restated (D8.3) |
| 17 | ADR-0080 D13 | mutants 9, 23 retired; 17, 18 re-targeted (D11) |
| 18 | ADR-0081 D10 | amended: `drain-switch` in `W`; the all-P option (D8) |
| 19 | ADR-0081 A1-18; ADR-0079 D2 | annotated: the W image's quiet exit covers `merge` at the read; the contract's waits as in D9 |
| 20 | ADR-0084 D6.1 | amended: the closing buffers also published at `ks_boundary` (D7.1) |
| 21 | ADR-0080 D14 (sitting (b)) and ADR-0081 A-Q3 (c) | by his answer (the page's Q3 a, 2026-11-09): the forced-wait pair is valid if `fqw > 0`; `wws > 0` is no longer required (D10.4) |
| 22 | ADR-0067 D3 (ii): "Every tap's sample is therefore delivered by the end of the step that executed the tap … the board's guest loop" (`0067:199-203`) | amended for a started cores machine: by the first driver read after Denise has replayed its step-group (D4.9) [G2-2 C-5] |
| 23 | ADR-0072 D1: "no word has two writers; no counter ever rewinds" | annotated: kept by D4.1's words [G2-2 C-2] |
| 24 | ADR-0080 D3.4 (`0080:87`), `am_bus_cores_start`'s refusals | amended: also refused unless the log holds no row (D4.2) [G2-4 C-4] |

## Register

| row | what | owner | trigger |
|---|---|---|---|
| **R-PRES-F13** (new) | *Capricorn One*'s `cdrop` about 1.7 times the shipped range, `frep` +7 % (F13); **accepted as a disclosed difference** ("ok la accetto come differnza dichiarata") | R0555 Gate 4 | his eye sees stutter |
| **R-PRES-LAG-FALLBACK** (new) | the no-flip-core fallback presents with a lagged marker's parity (D7.3) | presentation | recorded, not handled (his answer, the page's Q4 a, 2026-11-09); a sitting in that mode, or a refusal seen |
| **R-CLX-WAIT** (new) | the in-line `CLXDAT` wait and lock: reached by no title of the acceptance set, nor *Spooky Town*; up to Denise's lag at each read for a title that reads `CLXDAT`; board cost unmeasured | R0555 | the first sitting of a title in Roadmap scope that reads `CLXDAT` [G2-2 B-1] |
| **R-EXP-INLINE** (new) | under D4 an inline drain collapses two field ends into one exporter F line, timing-dependently. It is unreachable on the acceptance set and *Spooky Town* by `AM_PRES_ROWS` = 1,024 (bound 857 rows and 3,428 samples, D4.7); reachable by steps of more than about 270 lines, consecutive across reads | R0555 | `inline_drains > 0` on a started cores machine (`pres_inline` on the board); a measured longest step > 270 lines on any title [G2-4 B-1, C-2] |
| **R-SPEED-SPOOKY** | closing rule restated (D8.3) | R0555 | Gate 4 |
| **R-SPOOKY-MARGIN** (new) | Q2 a's 0.95 B not met: `D_1` 95.3 % of B | the second release of his Q1 c | its Gate 0 |

## Questions for Francesco (the Italian page follows Gate 2)

**All answered 2026-11-09:** *"R0555: Q1 a, Q2 a, Q3 a, Q4 a, Q5 a, Q6 a"*, on the Italian page, which asked them as its Q1-Q2 (this list's 1), Q3 (this list's 2) and Q4 (this list's 3), with Q5 (the models) and Q6 (the order with R0556) added there.

1. **Ratify Manifest v2.2 and this ADR**, group by group (D1-D12, the Amends rows), or strike a group.
2. **The forced-wait pair of the board sittings (D10.4).** Its ratified rule ("`fqw > 0` and `wws > 0`") can no longer be met, because the field-end wait is gone.
   - (a) Valid if `fqw > 0`: the queue's backpressure, the one wait the titles still exercise. This is the option he declined in ADR-0081 A-Q3, when the field-end wait existed.
   - (b) Retire the forced-wait pair. The host's pthread proof alone carries liveness for the new waits.
3. **The no-flip-core fallback (R-PRES-LAG-FALLBACK).**
   - (a) Record it, not handled.
   - (b) Fix it in this release.

*(F13 and B1 are answered: R-PRES-F13 above, and D2.)*

## Revision log

| rev | date | by | what |
|---|---|---|---|
| 1 | 2026-11-08 | R0555 Gate 1 (Opus 5.5) | the draft: D1-D12, 14 mutants, Amends 1-19, Q1-Q3 |
| 2 | 2026-11-08 | R0555 Gate 1 revision (Opus 5.5) | after G2-1 (FAIL, B1-B6): D2 rewritten on his "(b)"; D4 (the caller table, the inline drain without a wait, the bound over groups); D5 withdrawn; D6 in both new-machine builds; D7 citations; D8.3 keeps `T_P`; D9-D10 restated; D11 18 mutants; Amends 1-21; Q2 the forced-wait pair; F13 recorded as decided |
| 3 | 2026-11-08 | R0555 Gate 1 revision (Opus 5.5) | after G2-2 (FAIL on B-1 only; the design held): B-1's wording and cost; D1.2's exception; D1.3 (c) and D4.9's latency bound; D2.6 stalls, D2.8 entry paths, D2.9 members kept; D4.1-D4.5 single writers and no rewind (the hold as an epoch pair); D4.2 active in P and S, `pub` at S → P, no delivery at P → S; D4.7 R-EXP-INLINE restated with the measured peaks; D10.1-D10.3 restated; D11's in-place list, M19-M20; Amends 13, 22, 23; Alternatives 6 |
| 4 | 2026-11-08 | R0555 Gate 1 revision (Opus 5.5) | after G2-3 (FAIL on B-1; the design held): `AM_PRES_ROWS` 1,024 with D4.7's bound; R-EXP-INLINE restated, trigger `inline_drains > 0`; D10.2's F-line rule; C-1-C-6 and N-1-N-11 (entry_epoch's writers and type, `in_adv` on every return, (iii) after (ii), the inline branch, the start's row check, D10.1's excess) |
| 5 | 2026-11-08 | R0555 Gate 1 revision (Opus 5.5) | after G2-4 (FAIL on the derivation and two citations; the design and 1,024 held): D4.7 by case (857 rows, 3,428 samples, chained holds, reach M > ~270); D4.8 (ii), D4.9, D1.3 (c), D10.1; D11's R0528 tests; sizes; Amends rows 8 and 24; N-1-N-6 |
| 5.1 | 2026-11-08 | R0555 Gate 1 (Opus 5.5) | G2-5's conditions applied (text only): D4.7's derivation (wraps, D_n, the two-hold argument, the no-stacking condition); the call graph with `inline_req`; Amends rows 8 and 10; N-1-N-6 |
| R | 2026-11-09 | Francesco | RATIFIED: *"R0555: Q1 a, Q2 a, Q3 a, Q4 a, Q5 a, Q6 a"*. Text unchanged but for the status, his words, D10.4's answer, Amends row 21 and the register row R-PRES-LAG-FALLBACK. |
| A1 | 2026-11-10 | R0555 Gate 3 (Opus 5.5) | Amendment A1 PROPOSED (his *"R0555: L sì; D1 a; D2 a, apri R0557"*): D4.9's sink-change exception (A1.1); `pulled` stored when the pull completes (A1.2, D4.4 (i'), D4.7); T-PFULL64, M13's killer, M21 (A1.4) |
| A1-R | 2026-11-10 | Francesco | Amendment A1 RATIFIED: *"R0555 A1: ratifico"*. Text unchanged but for its status. |
| A2 | 2026-11-14 | R0558 Gate 0 (Sonnet 5.5) | Amendment A2 PROPOSED (R0555-KSW; `docs/research/r0558_core0/gate0_findings.md` section 7): D8.1 counts `drain-switch` only when the class changes; D8.3 (a)'s `W_P` floors the `sw` ticks at 32 a call for captures that bracket every call |
| A2-R | 2026-11-14 | Francesco | Amendment A2 RATIFIED: *"R0558: Q1 b, Q2 audio, Q3 a, Q4 a, Q5 sì, Q6 sì, Q7 sì"* (Q5 sì: A2 as written in section 7 of the Gate 0 findings). Text unchanged but for its status. |
| A3 | 2026-11-14 | R0558 (Sonnet 5.5) | Amendment A3 PROPOSED (the S1-S3 research instruments; revisions 1-3 BLOCKED by blind Gate 2 reviews 1-3; S2 withdrawn by the coordinator's decision) |
| A3-R | 2026-11-14 | Francesco | Amendment A3 RATIFIED **for S1 only**: *"R0558: L1 c0, L2 5, A3 a"* (his A3 (a): only the first instrument). **S3 is withdrawn** (his answer; its reading rule BLOCKED three times; Gate 0's corrigendum points to instructions and IPC). Text unchanged but for its status. |
| A4 | 2026-11-15 | R0562 (Sonnet 5.5) | Amendment A4 PROPOSED (the core-0 probe, `AMINDS_CORE0_PROBE`: HAL-only, research, off by default; revision 2 after Gate 2 attempt 1 BLOCKED; Gate 2 attempt 2 PASS) |
| A4-R | 2026-11-15 | Francesco | Amendment A4 RATIFIED: *"R0562 A4: ratifico e R0561: ratifico; Q1 a; Q2 a; Q3 b; Q4 a"* (the first clause is this amendment; the second is R0561's), option (a): not a deny term, the A4.5 thresholds in block. Text unchanged but for its status. |

## Amendment A1 (RATIFIED by Francesco 2026-11-10: *"R0555 A1: ratifico"*; proposed 2026-11-10)

Carries out his decisions *"R0555: L sì; D1 a; D2 a, apri R0557"* (2026-11-10) on the Gate 3 findings G3-F1 and G3-F2. Full text, proof
and evidence: `releases/R0555_Spooky_Real_Time/docs/adr_0085_a1.md` and `docs/gate3_evidence/a1_*`.

- **A1.1 (D1 a), D4.9 annotated:** the field partition at every driver read is the serial schedule's except in R-EXP-INLINE's construct
  **and at a sink attach or detach made while Denise is behind with a field end pending** (D4.6 (c) delivers every group to the outgoing
  sink in one call). Each sink's stream and order stay the serial schedule's. No code.
- **A1.2 (D2 a), D4.4 (i') and D4.7 amended:** `am_bus_deliver_rows` loads `replayed_serial` before its first peek (as ratified) and
  **stores it into `pulled` after its last row**, so `pulled` is always the last completed pull's. The bound of every drain, the inline one
  included, stays `max(pulled, the newest undelivered log row's serial)`. Proof obligations, for the row-ring, sample-ring and both-full
  triggers and the audio-only case: every row of a delivered group is in the log at its delivery; no group or row is stranded; the
  inline drain still frees room. Behaviour changes only in a row-triggered inline drain (R-EXP-INLINE's construct, unreachable on the
  acceptance set and *Spooky Town*).
- **A1.4, D11:** T-PFULL64 (T-PFULL with the 64-row log) joins; M13 is killed by it; a new mutant M21 (`pulled` stored at the start again)
  is killed by it.

## Amendment A2 (RATIFIED by Francesco 2026-11-14: *"R0558: Q1 b, Q2 audio, Q3 a, Q4 a, Q5 sì, Q6 sì, Q7 sì"*, Q5 sì; proposed 2026-11-14)

Carries out his Q2 a of R0555's freeze, *"R0555: Q1 a, Q2 a; R0557 SOTA a"* (2026-11-14): R0555-KSW, the K instrument's rule (a) is
unsatisfiable by construction. R0558 Gate 0 found the cause and the text (`docs/research/r0558_core0/gate0_findings.md` section 7;
evidence `docs/research/r0558_core0/evidence/ck_table.py`, `ck_table_kallp.txt`).

**The finding.** D8.1 added `drain-switch`'s ticks to `W`. The stage brackets every call of `am_machine_cores_set_class` with two `CNTPCT`
reads (`guest.c`, `board_cores.c` `board_cores_k_switch_begin/end`). On the all-P image (D8.2) the class never changes: after the first
call `am_machine_cores_set_class(m, 1)` takes neither branch (`am_machine.c`), so the bracket measures the two timer reads and a call
that does nothing: 8.8-16.7 ticks a call (244-464 cycles), 76 windows of the R0555 capture, at most 1.49 cycles a line, so `W_P` reads 1
in every window and D8.3 (a)'s `W_P = 0` cannot hold. It is not a wait. A real `P -> S` drain waits for Denise's lag, at least one line's
replay: about 3,200 ticks.

- **A2.1, D8.1 amended.** `drain-switch`'s cycles join `W` **when the call changes the class**. A call that changes nothing (`P -> P`,
  `S -> S`) is not a wait and adds nothing to `W` or to `sw`. The stage brackets a call only if the requested class differs from the class
  of the interval that is ending (`m->bus.den_cores` against `board_cores_k_class(f)`, both read by the stage as machine words, as it reads
  the other words it prints). The time of an unbracketed call stays inside the interval's `T` and `ticks`, as any other work of the stage.
- **A2.2, D8.3 (a) amended.** On the all-P K image, every valid window reads `T_P <= B`, `W_P = 0` and `D_1 <= B`, with `throttled` = 0,
  where `W_P` counts the waits `fq`, `ww`, `mw` and the `sw` ticks **in excess of `SW_FLOOR` = 32 ticks a call** (`max(0, sw_t - 32 sw_n)`).
  The floor is for captures made by an image that brackets every call (R0555's); on an image built under A2.1 `sw` is the true drain and the
  floor changes nothing in a window with no drain (`sw_n` = 0). `SW_FLOOR` is twice the largest per-call cost of a call that changes
  nothing read on the R0555 all-P capture (16.7 ticks), an instrument floor and not a tolerance on waits: one line of drain is about 3,200
  ticks. `T_P <= B` under all-P reads the pacing (G2-1 C6) and states that core 0 keeps the pace (unchanged).
- **A2.3, the reader.** R0555's `k_allp_rule.py` is the instrument of record of a frozen release and **stays unedited**; its reading of
  the R0555 capture (`k_allp_rule_reading.txt`) stands as recorded. The reader under A2 is
  `releases/R0558_Spooky_Core0/tests/target/k_allp_rule_ksw.py` (R0555's with `sw_wait`), selftest in the verify chain.
- **A2.4, D11.** Tests: `releases/R0558_Spooky_Core0/tests/host/test_ksw.c` (K1-K5 on synthetic reads) with four mutants
  (`mutate_ksw.sh`), and the reader's selftest. `test_k_instrument.c` (R0542) is amended where it lives: its `interval()` calls the
  bracket with the class pair (a class change, as before), so T2's `sw=8/24` is unchanged.
- **Unchanged.** Every image without `AM_CORES_SWITCH` (the shipped image and every non-K image) is byte-identical: the bracket and
  both functions exist only under the K image's definitions (`AM_CORES_SWITCH`, `AMINDS_CORES_K`), refused with the shipped options. The K
  image's bytes change (the two functions' bodies and the stage's bracket), and K images are research images.
- **Amends:** ADR-0085 D8.1, D8.3 (a); annotates ADR-0081 D10 (the K reading's `W`); register row R0555-KSW closes at R0558's freeze.

## Amendment A3 (RATIFIED by Francesco 2026-11-14, FOR S1 ONLY: *"R0558: L1 c0, L2 5, A3 a"*; proposed 2026-11-14)

Carries out his Q7 sì of *"R0558: Q1 b, Q2 audio, Q3 a, Q4 a, Q5 sì, Q6 sì, Q7 sì"* as narrowed by his later answer. Full text, review history and tests: `releases/R0558_Spooky_Core0/docs/adr_0085_a3.md` (revision 4) and `docs/gate2_a3_{review,response}_*.md`.

- **A3.1 (S1), D8 extended, ADR-0057 D2.3 annotated, D2.4 stated unchanged:** the research option `AMINDS_CORES_K_PROBE` (needs `AMINDS_CORES_K_ALLP`; macro `AM_CORES_K_PROBE`; banner ` cores-k-probe=on`) adds to the K all-P image (a) **`pw=N/T/I`**, the governor's throttle loop bracketed by `CNTPCT` (the pace-wait; `O_P = T_P - W_P - PW_P`, a lower bound), (b) **`tmaxf=F`**, the 1-based ordinal of the field closed at the read that ended the window's largest-`T` interval, and **`nb=N@E`**, the intervals over `E` = `BCK_NB_EDGE` = 96,450 (D8.3's B; a standing rule keeps it equal to the reader's), (c) **core 0's counter 1 = `L2D_CACHE_REFILL` (0x17)** instead of `L1I_CACHE_REFILL`, the `[PMU]` labels `l2d_refill=` / `l2d_refill_per_1k_x100` under S1 only; **counter 2 and the probe are unchanged**; a reading near zero a line is a declared null result.
- **A3.2, S2 (the K image with the flip core on): withdrawn** (its premise, that the flip core takes presentation off core 0, is false: ADR-0084 Q1 a, D4.3; ADR-0083 D3). Refusal (16) is not amended.
- **A3.3, S3 (Denise's replay drained): withdrawn** by his A3 (a).
- **Every HAL edit sits under an `AM_CORES*` conditional;** the CMake edit is a declared layer (`R0558_DECLARED`, the very first layer of the frozen view and of CD1). Default images are byte-identical (`tests/target/a3_identity.txt`).
- **Amends:** ADR-0085 D8; ADR-0081 D10.6-D10.7 (the `[CK]` P and S lines' optional tokens); ADR-0057 D2.3 (counter 1 under the option); ADR-0082 D1 / CD7 (the option classified).

## Amendment A4 (RATIFIED by Francesco 2026-11-15: *"R0562 A4: ratifico e R0561: ratifico; Q1 a; Q2 a; Q3 b; Q4 a"* [the first clause; his message as `releases/R0562_Core0_HAL/docs/domande_ratifica.md` records it]; proposed 2026-11-15)

Carries out his *"R0562: Q1 a; Q2 a; Q3 a"* (Q2 a: the measurement, in the stacked visit) and adds what that answer did not ratify: the structural edits, the classification and the thresholds. Full text, review history and tests: `releases/R0562_Core0_HAL/docs/adr_0085_a4_probe_draft.md` (revision 2) and its specification `releases/R0562_Core0_HAL/specs/core0_probe.md` (revision 2), `docs/gate2i_review_{1,2}.md` with their responses.

- **A4.1 (core 0's probe), D8 extended:** the research option `AMINDS_CORE0_PROBE` (macro `AM_CORES_C0P`, default OFF, banner token ` core0-probe=on`, five refusals) adds `PMCCNTR_EL0` brackets around nine pieces of core 0's work on the flip-core image (`step`, `pres`, `draw`, `sink`, `drain`, `bound`, `field`, `clean`, `pace`), printed as `[C0P]` lines after each 5 s status line; the present drain by a linker wrap, so **no `src/machine`, `include/` or `reference/` file changes**. The record digests are not bracketed.
  > **[Annotated by ADR-0084 Amendment A-4 (R0582), RATIFIED by Francesco 2026-12-07 ("a: ratifico (Recommended)"); the late-field rule L1 ("L1: parte appena pulito"); placed 2026-12-07 at R0582's Gate 3.]** (A-4.6 rows 13 and 31) The probe's `clean` bracket has nothing left to bracket in the started mode (A-4.D9): it is removed under `AM_CORES_C0P`, the slot stays and prints 0. The CMakeLists refusal R0562-2's stated reason ("the clean it measures is the cut's publication clean (`fb_clean_lines_nohook`)") is historical (the function is removed); its condition (the cut on) still holds; the CMakeLists text is left untouched (it lies inside R0562's declared patch). The text above is not removed.
- **A4.2, ADR-0057 D2.1 annotated:** `am_pmu_rpi4_c0p_now` (`isb; mrs pmccntr_el0`), under `AM_CORES_C0P` only, in `am_pmu_rpi4.c`; D2.3 and D2.4 unchanged.
- **A4.3, ADR-0082 D1 / CD7:** the option is classified in CD7's `EXEMPT` list as an instrument added to the shipped configuration, **not a deny term** (his option (a)); the cores default's fifteen deny terms are unchanged.
- **A4.4, the frozen checks edited, a closed list:** `tests/r0542_frozen_view.py` (`R0562_DECLARED`, an eighth layer, first), the declared patch of `src/hal/rpi4/CMakeLists.txt` pinned by sha256, `tests/check_cores_default.sh` (CD1's eighth layer, CD7's entry), `releases/R0543_Cores_Default_Flip/tests/host/mutate_default_flip.sh` (the declared directory copied). Nothing else.
- **A4.5, the reading rule:** B (the clean on core 2) is withdrawn if the clean measures under 2,000 cycles a line (his Q2 a: *"se risulta sotto 2 mila a riga, lo ritiro"*); the median, windows, 10 % instrument share, CONTESTED band and the other thresholds of the table in the draft's A4.5 are ratified in block.
- **Not amended:** ADR-0084 D4.7 and F6, ADR-0085 D8.3's closing rule, refusal (16) of the board `CMakeLists.txt`, ADR-0057 D2.3 and D2.4, the Frozen Reference, the shipped image and every image without the option (byte-identical: `releases/R0562_Core0_HAL/tests/target/r0562_images.txt`).
- **Amends:** ADR-0085 D8; ADR-0057 D2.1 (annotated); ADR-0082 D1.6 / CD7 (annotated).
- **The reading:** the probe image ran in the stacked visit of 2026-11-15; the clean measures **2,083 cycles a line** (median, clean-only fallback; the instrument cost 25-47 % of a window), so by his decision *"Q2 b"* (2026-11-15) B is parked as R-CLEAN-CORE2 (``releases/R0559_Lazy_Audio/tests/target/sitting_2026-11-15/reading.md`, row 4, and `r0562_map_probe.txt` beside it; the reader is `releases/R0562_Core0_HAL/tests/target/r0562_map.py``).
