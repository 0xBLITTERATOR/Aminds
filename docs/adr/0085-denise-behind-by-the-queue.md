# ADR-0085 - Denise behind by the queue: collision bits at the read, no field-end wait, the drain behind Denise

- **Status:** **PROPOSED, Gate 1 revision 2 (2026-11-08). Not ratified.** It is ratified only with Manifest v2.2 revision 2 (`Aminds_Development_Manifest_v2.2.md`, `docs/manifest_v2_2_covering_note.md`). Nothing in `src/` changes before both are ratified.
- **Date:** 2026-11-08.
- **Release:** R0555 *Spooky Town in real time, always* (*SIMD Paths*, `SIMD_PATHS_MILESTONE_STATE.md`). Branch `r0555-gate0`.
- **Model in force:** Opus 5.5 (`claude-opus-5-5`), a rule 14 deviation from the Sonnet default. Gate 0 found new architecture, so Gate 2 runs blind on Opus (`gate-architecture-review`) and Gate 3 on Opus (`gate-new-mechanism-implementation`).
- **His words, verbatim:**
  - *"2. Volgio che Spooky Town hirasse la 100% sempre"* (the request);
  - *"R0555: a"* (path (a));
  - *"ok"* (Gate 1);
  - *"ok la accetto come differnza dichiarata"* (F13, *Capricorn One*'s residual);
  - *"R0555, B1: (b)"* (the read's bound, after Gate 2 attempt 1).
- **Evidence** (paths relative to `docs/research/r0555_spooky_rt/` unless stated): `gate0_findings.md` (**F1-F13**); the scratch prototype `evidence/nowrap_prototype.patch`; the host Oracle outputs `evidence/nowrap_oracle_{three,spooky}.out`; the board captures `evidence/sitting_2026-11-08{,b,c,d}/`; **Gate 2 attempt 1**, `releases/R0555_Spooky_Real_Time/docs/gate2_review_attempt1.md` (cited **G2-1 Bn/Cn/Nn**).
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

1. This ADR implements Manifest v2.2 revision 2. If v2.2 is not ratified, it is void.
2. **Exact:**
   - every frame and every audio sample against the Frozen Reference on the acceptance set (ε = 0);
   - every sink-observable output and every `CLXDAT` read between the serial, deferred and cores schedules.
3. **Changed, deterministically:**
   - **(a) the `CLXDAT` value in one case:** a read inside a step that has crossed a line's end returns that line's predecessor's collisions earlier than under v2.1 (D2.4);
   - **(b) the barrier hash**, which publishes the merge where it runs (D2.5);
   - **(c) the step at which a sink receives a callback:** later, in the same order (D4);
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
   - **Manifest v2.2 §17.6:** late by up to one line, against v2.1's "one line and a step". No title in scope reads `CLXDAT` (R0516's counts; F1), so the Oracle cannot see it. T-CLX asserts the predicted set of differing reads against a v2.1 build.
   - E1's partial clear is exact because bits enter `clxdat` only inside the read, before the value is returned.
5. **The published state.** `clxdat` and `clx_merged` are hashed at the line barrier as today (`am_machine.c:1275-1279`); `clx_merged` accumulates the syncs since the last first barrier, which hashes and clears it.
   - The per-line hash of a v2.2 machine differs from a v2.1 machine's, and is equal across the v2.2 schedules and runs (D2.3).
   - **`am_bus_t` gains no member** [G2-1 C1, N1]: the bound is computed at the read. The machine's sizes (OFF 1,486,032; ON 5,060,736) are unchanged, and Gate 3 measures them against the pins (`main.c:242`, `mmu.h`, `test_disk_drive.c`).
6. **A stall at the read [G2-1 C2].** If the wait expires (Delta, ADR-0080 D10), the stall record is set (`wait=merge site=read`). The sync raises the machine's capacity flag (`chipset->den_record_overflow = 1`, the R-DN1 pattern) and does not merge. The step then returns `AM_ERROR_WORKER_STALLED` (ADR-0080 D10.4, before the capacity status) and the driver halts with the named `FATAL`. The value the 68000 read in the failing step is never observed by a continuing run.
7. **Unchanged:**
   - Denise's accumulators, their keys, their lock and its three writers (ADR-0066 D4, ADR-0080 D5);
   - the reset-only record's processing;
   - the read-clear.

   The bus's call is the merge's one call site.

### D3 - No field-end wait

1. `am_bus_cores_step_end` no longer waits at a wrap: `wrap_pending`, `wrap_serial` and `WAIT_WRAP` leave the cores schedule (ADR-0080 D7.4 amended).
2. The mark (`rec->eof`, copied into the row; ADR-0080 D7.1-D7.3) stays. The field end reaches the sinks with its step-group (D4).
3. `ww` and `wws` read 0 by construction, and stay printed until a later release removes them.

### D4 - The drain behind Denise

1. **Where the state lives.** `am_present_log_t` (ADR-0072 D1, caller-owned) gains the following, so `am_machine_t`'s size is unchanged (D2.5):
   - a ring of `AM_PRES_MARKS` = **2,048** marks `{uint64_t close; uint32_t smp; uint32_t pad;}` (16 bytes; 32 KB) [G2-1 C1], with `mk_w` (the producer's) and `mk_r` (the drain's);
   - `mk_last` and `mk_so` (the producer's);
   - `del_close` (the drain's) and `pulled` (`am_bus_deliver_rows`'s, on cores);
   - `hold` (the drain sets it; the machine's entry points clear it, D4.5);
   - `in_adv` (the machine's).

   R17's writer list gains each word by object and function.
2. **When the cores drain is active [G2-1 C9].** Exactly when `bus->cores != NULL`, `cores->started` and `bus->den_cores` (a P field).
   - In an S field of a K image (`den_cores = 0`), and on a cores machine not started, the push is skipped and the drain is today's.
   - At `am_bus_cores_start` and at every S → P switch the state is reset: `mk_r = mk_w = 0`, `mk_last = del_close = pulled = den_serial − 1`, `mk_so = 0`, `hold = 0`. Every closed record is then replayed and delivered: cores start checks it, and the S field replays inline.
   - At a P → S switch the `drain-switch` delivers every group (D4.6 (e)).
3. **The push, at the end of every successful step while the drain is active**, immediately before `am_bus_present` (ADR-0072 D3 (a)), with `close = den_serial − 1` and `smp = smp_w`:
   - if the ring is empty and `close == mk_last`, nothing is pushed (D4.4 (iii));
   - else if the ring is non-empty, `close == mk_last` and `mk_so`, the last mark's `smp` is set (coalesced);
   - else a mark is pushed, with `mk_so = (close == mk_last)` and `mk_last = close`.

   A push into a full ring raises the capacity flag and appends nothing. **It never calls the drain**, so the caller set of ADR-0072 R16 (b) is unchanged.
4. **The step-end drain** (`am_bus_present` from `am_machine_step`; also the reset's, D4.6 (b)) while the drain is active. All sample comparisons use wrap-safe free-running arithmetic, `(int32_t)(smp − smp_r) > 0` [G2-1 C9].
   - **(i)** If `hold`, return.
   - **(i′) Before `draining` is set:** one call of `am_bus_deliver_rows`.
     - On cores, that function first records `log->pulled = acquire(replayed_serial)`, loaded before its first peek. Denise makes a row visible before she stores `replayed_serial` (ADR-0080 mutant 13's order), so every row with serial ≤ `pulled` is then in the log.
     - **The delivery bound** is `bound = max(pulled, the newest log row's serial)`. A row of serial s in the log means Denise has replayed every record ≤ s, in order, and every row of those records is in the log (the ring is FIFO).
     - If the log fills during that call, `bus_pres_make_room` runs the inline drain (D4.7) normally, because `draining` is still 0. No delivery runs with a ring full and `draining` set.
   - **(ii)** With `draining` set, while marks are pending, take the oldest `{close, smp}`:
     - if `close > bound`, stop: every group with `close ≤ bound` has all its rows in the log;
     - deliver the samples up to `smp`;
     - deliver the log rows with `serial ≤ close`, each `on_frame` right after its marker's `on_line` (ADR-0072 D3's order);
     - advance `mk_r` and set `del_close = close`;
     - if the group delivered a field end, set `hold` and return.
   - **(iii)** No mark pending: deliver every logged sample, and no row.
5. **The hold: one step-group with a field end per driver read.**
   - **Why.** On the serial schedule a field end is delivered by the step that wraps, the last step of its line advance. The exporter's F line closes after it over the rows and samples delivered by then: "Every sample delivered during the step that contains the field wrap belongs to the closing field" (ADR-0067, quoted at ADR-0072 D3). Without the hold, a catching-up drain moved 4 samples a field across fields on the host (F8).
   - **Cleared** at the entry of `am_machine_step` when `in_adv` is 0 (the board reads after every step), at the entry of `am_machine_line_advance` (the exporter reads after every advance), and at the entry of `am_machine_reset` and of every sink attach and detach.
   - **The unit is the step-group.** A step that wraps twice delivers both markers in its group, as one serial drain delivers every row of its step in log order (ADR-0072 D3) [G2-1 B6].
6. **The callers, one by one** [G2-1 B3]:

| | caller | waits first | delivers | hold |
|---|---|---|---|---|
| (a) | the step's end (ADR-0072 D3 (a)) | nothing | D4.4 | applies |
| (b) | the machine reset's end (D3 (b)), after `drain-reset` (ADR-0080 D8.4 site 3: every closed record replayed) | `drain-reset` (unchanged) | D4.4 | applies; cleared at reset entry. A field end delivered here is read by the driver after the call (D6.2) |
| (c) | display attach and detach, **audio attach and detach** (D3 (c); `bus_audio_change`, `am_bus.c:936-948`) | `drain-sink`: every closed record replayed (ADR-0080 D8.4 site 5, **extended to the audio sink's change**) | **every group**, ignoring `hold` (every close is replayed, so (ii) cannot stop), to the outgoing sink | ignored, so ADR-0067 D3 (iii)'s "the current sink first" holds for audio too |
| (d) | the producer when a ring is full (`bus_pres_make_room`, E-PRES-FULL, D3 (d)) | **nothing** | D4.7 | ignored, never set |
| (e) | P → S switch (K images) | `drain-switch` (unchanged) | every group | ignored |

7. **The inline drain (d): no wait, no `deliver_rows`, and it always frees room** [G2-1 B2, B4].
   - **What it does:** with `bound` computed as in D4.4 (i′) from the log as it stands (no reload of `replayed_serial`, no pull), it delivers in order every pending group with `close ≤ bound`. Then, for the oldest remaining group (`close > bound`), or the unmarked current step if none remains, it delivers that group's samples up to its `smp` (`smp_w` for the current step), then every row in the log. It does not call `am_bus_deliver_rows` (the outer call holds a peeked row, `am_bus.c:1566-1576`), and it does not set `hold`.
   - **Why every log row belongs to that oldest group (the prefix property).** Rows enter the log only through `am_bus_deliver_rows`, in serial order. Every earlier group has just been delivered. Every log row's serial is ≤ `bound` < the oldest remaining group's close.
   - **Why rows always make room.** Every row in a full row ring belongs to that group, and is delivered after the group's samples, which precede them in the serial order. N6: ADR-0080 D4.6's ring bound therefore holds; the log never stays full.
   - **Why samples always make room.** The output stage produces one stereo sample every 64 colour clocks: 227 / 64, so at most 4 a line. Unreplayed closes lie within the last 256 closed lines (the full-queue wait). So the samples behind the oldest undeliverable point number at most 4 × (256 + 1) = 1,028, below the ring's 4,096. A full sample ring always holds deliverable samples.
   - So the capacity flag in `bus_pres_make_room` stays unreachable through the machine API, as ADR-0072 D5 states. **No wait on another core is added** (ADR-0072 Q4 and ADR-0079 D2.5 hold; ADR-0083's annotation "not a wait on another core" stays true).
   - **Its partition (declared, R-EXP-INLINE).** Inside a step the inline drain delivers through field ends, as the serial inline drain does (ADR-0072 D5's "output-identical"). The board reads after every step, so nothing changes there. The exporter reads after an advance: its F lines can differ from the serial run only if, within one advance, a field-end group had been delivered and a later step then filled a ring. A legal program can do this only with a step of hundreds of lines; no title does. If it happens, the Oracle's F-line comparison fails visibly; it is never silent.
8. **The mark ring's capacity, re-derived over groups** [G2-1 C9]. P = 256.
   - A row-mark is pending only (i) while its close is unreplayed, or (ii) while it is replayed but stands behind a held field-end group.
   - (i): distinct closes within the last P closed lines, so at most P.
   - (ii): the hold lasts until the driver's next entry. The groups behind it were pushed while the held group's close was unreplayed or within one step after, so their closes are distinct, within at most P + 1 lines: at most P + 1.
   - At most one samples-only mark stands between two row-marks (coalescing), plus one at the end.
   - So pending marks ≤ 2 × (2P + 1) + 1 = 4P + 3 = 1,027 ≤ 2,048: `_Static_assert(AM_PRES_MARKS >= 4u * AM_DEN_POOL + 3u)`. The inline drain pushes no mark. T-MARKS drives the worst case.
9. **What a sink observes.** The serial schedule's sequence of `on_sample`, `on_line` and `on_frame`, in the same total order, with the same field partition at every driver read (R-EXP-INLINE aside). Only the step at which each arrives changes.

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
   - **`merge`, at a `CLXDAT` read only** (D2.2; stall `site=read`);
   - `drain-reset` (unchanged);
   - **`drain-sink`, at display and audio attach and detach**;
   - `drain-switch`, `quiesce` and `lock` (unchanged).

   **`wrap` is removed** (the grammar keeps the name, retired). No `pres-full`.
2. **Sites inside `enter_one_cck`'s reach** [G2-1 C13]: `fq`, `merge` at the read, and **`lock` at the read** (the take's critical section, Delta_lock).
3. **The wait-for table is unchanged in its edges.** Every awaited serial is ≤ `pub` (P1: `bound = den_serial − 2 < pub`), and P2 holds at the read. The worker waits only for `pub` and the lock, except in the W image, where ADR-0081 A1-18's hold waits for core 0 and its 200 µs quiet exit bounds every core-0 wait but `fq`, now including `merge` at the read [G2-1 C4]. The acyclicity argument of ADR-0080 D9 stands.

### D10 - The epsilon = 0 obligations and the Oracle rules (ADR-0080 D11 (5), D14, restated) [G2-1 B3, C12]

1. **Barriers.**
   - The cores run's barrier stream is **at least as long** as the serial run's, and longer by at most **P + 313 + 1** lines (core 0 runs ahead by the queue, plus the last field that Denise delivers, plus one step's line; F8 measured 151).
   - Every barrier hash is equal on the serial run's length.
   - Two cores runs are equal on the common length.
2. **Frames and audio.**
   - Every `F` line is equal to the golden, line by line.
   - The `E` lines are equal as a stream.
   - The `S` lines are equal. The `END` line is equal except its barrier and write counts (item 1).
   - **The rows file and the raw audio:** the serial run's are a prefix of the cores run's. The excess is at most the rows and samples of item 1's excess lines, delivered by the final detach's `drain-sink` (D4.6 (c)).
   - A-T is restated: every sink callback is compared in total order on the serial run's prefix; the step index is not compared.
3. **The counters:**
   - `fqw` = 0 in the Oracle runs with the delay generator off. `oracle_cores.sh` prints each run's delay mode, and Gate 3 names the runs;
   - with injected delays (ADR-0080 D10.6 (c)), `fqw > 0` is the designed backpressure;
   - `ww` = 0 always;
   - `mw` = 0 on the acceptance set, and > 0 in T-CLX and T-CLXSEQ.
4. **The board's forced-wait pair** (ADR-0080 D14; ADR-0081 A-Q3 (c): valid only if `fqw > 0` and `wws > 0`). `wws` is 0 by construction, so the rule can never be met. **Q2 for Francesco** [G2-1 C7]. **No board sitting exercises `merge` at the read or `drain-sink` on audio**; the host's pthread proof does (item 5).
5. **Liveness.** The pthread proof (ADR-0080 D11 Part 1 (6)) is re-run with its recipes (585 and 1,170 lines), plus T-CLX, T-CLXSEQ, T-PFULL and T-HOLD under the delay generator, with P1 and P2 at every wait entry.

### D11 - Tests and mutants (Gate 3)

**Tests** (in R0555's `tests/`):
- **T-CLX:** a guest reads `CLXDAT` while sprites collide, including reads inside long steps that cross line ends, and with a `RESET` instruction and a machine reset between collisions and reads.
  - Every read must be equal across v2.2 serial, deferred and cores, the cores schedule with the delay generator on.
  - Against a v2.1 build (the base), the reads must be equal except exactly the reads D2.4 predicts, which are listed.
  - `mw > 0`.
- **T-CLXSEQ** (D1.4): a guest that reads `CLXDAT` on every line during sprite collisions, over thousands of fields. The barrier streams of serial and cores must be equal: the collision computation compared on every line again.
- **T-MARKS:** the ring's worst case (the pool full, a hold, an advance), with the bound asserted and `den_record_overflow` 0.
- **T-HOLD:** a two-wrap step; `/KBRST` with a field end pending; display and audio attach and detach with a lag (every row and sample to the outgoing sink); F8's 4-sample case.
- **T-PFULL:** 585- and 1,170-line steps filling the row ring, and the sample ring, on cores against serial, with delays; `deliver_rows` never re-entered (an assertion in the test build); `den_record_overflow` 0.
- **T-EXP-EV:** `ev_field` equals `s->field` at every event on the three titles (D6.1).
- **T-PUB** (board, structural): `ks_boundary`'s call under `g_fc_active`; `fb_clean_lines_nohook` is the publication's clean.
- **The Oracle scripts**, restated by D10, on the three titles and *Spooky Town*.

**Mutants** (a survivor is a Gate 3 defect):

| # | mutant | killed by |
|---|---|---|
| M1 | the hold removed | T-HOLD (4 samples), F lines |
| M2 | the hold not cleared at reset entry | T-HOLD (`/KBRST`) |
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

ADR-0080's mutants 9 and 23 (the wrap wait) are retired, and 17-18 are re-targeted (M7, M8).

### D12 - What does not change

The bus process; Denise's arithmetic and rows; the record and its mark; the pool's depth; the full-queue wait; the worker and its wake protocol; the collision lock and its writers; the Delta deadlines; the flip worker and `phi`; the shipped options' defaults; the Frozen Reference and its goldens; the acceptance set.

## Alternatives considered

1. **B1 (a): per-serial collision deltas** (ADR-0080 Alternatives 2's ring), so v2.1's values would be kept exactly. A larger change to ADR-0066 D4, which his "(b)" did not choose.
2. **The lazy merge alone, the field-end wait kept** (F4-F6): no gain on the board (F6).
3. **Path (b), a field-granular Denise** (F2): refuted by F6.
4. **A `pres-full` wait at a full log** (revision 1): contradicted four ratified texts (G2-1 B4), and is unnecessary (D4.7).
5. **A function pointer for the read's sync** (the prototype): breaks byte-comparability (F4).

## Consequences

- *Spooky Town* runs at 100 % on the board, with core 0 never waiting for Denise (F11). The margin is about 4-5 % on average.
- One cross-core wait inside a line, at a `CLXDAT` read, with its lock. No title in scope reaches it.
- `CLXDAT` is late by up to one line instead of one line and a step.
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
| 8 | ADR-0072 D1, D3, D5 | amended: the log's mark ring and words; the cores drain and its caller table (D4); the inline drain's rule (D4.7). The caller set is unchanged |
| 9 | ADR-0072 D8: "every FIELD step has drained a marker" | amended: not under D4; the publication at `ks_boundary` (D7.1) [G2-1 C4] |
| 10 | ADR-0072 R16 (a), (b) and the publication's call sites; R17 | amended: the sink invocations in the cores drain branch; the publication's new caller; the new words' writers [G2-1 C4] |
| 11 | ADR-0067 D3 (iii) | annotated: kept for audio on cores by `drain-sink` (D4.6 (c)) |
| 12 | ADR-0080 D7.4, D7.5 | amended: the wrap wait removed (D3) |
| 13 | ADR-0080 D8.2 gate 3, D8.3; D8.4 sites 5-6 and the closing paragraph | amended: no merge at the step's end; the merge at the read; `drain-sink` on audio; the in-clock sites `merge` and `lock` at the read (D9.2) |
| 14 | ADR-0080 D9; D10.4's grammar | amended: the wait list (D9.1); `site=read`; `wrap` retired |
| 15 | ADR-0080 D11 (5) and checklist row (5) | amended (D10.3) |
| 16 | ADR-0042 A1.6, R-SPEED-SPOOKY | its closing rule restated (D8.3) |
| 17 | ADR-0080 D13 | mutants 9, 23 retired; 17, 18 re-targeted (D11) |
| 18 | ADR-0081 D10 | amended: `drain-switch` in `W`; the all-P option (D8) |
| 19 | ADR-0081 A1-18; ADR-0079 D2 | annotated: the W image's quiet exit covers `merge` at the read; the contract's waits as in D9 |
| 20 | ADR-0084 D6.1 | amended: the closing buffers also published at `ks_boundary` (D7.1) |
| 21 | ADR-0080 D14 (sitting (b)) and ADR-0081 A-Q3 (c) | by Q2's answer (D10.4) |

## Register

| row | what | owner | trigger |
|---|---|---|---|
| **R-PRES-F13** (new) | *Capricorn One*'s `cdrop` about 1.7 times the shipped range, `frep` +7 % (F13); **accepted as a disclosed difference** ("ok la accetto come differnza dichiarata") | R0555 Gate 4 | his eye sees stutter |
| **R-PRES-LAG-FALLBACK** (new) | the no-flip-core fallback presents with a lagged marker's parity (D7.3) | presentation | Q3; a sitting of the fallback |
| **R-CLX-WAIT** (new) | the in-line `CLXDAT` wait and lock; never reached by a title in scope; board cost unmeasured | R0555 | a title that reads `CLXDAT` |
| **R-EXP-INLINE** (new) | the exporter's F-line partition can differ under D4.7 in one construct (a field-end group, then a ring-filling step, in one advance); visible, never silent | R0555 | an Oracle F-line failure on such a program |
| **R-SPEED-SPOOKY** | closing rule restated (D8.3) | R0555 | Gate 4 |
| **R-SPOOKY-MARGIN** (new) | Q2 a's 0.95 B not met: `D_1` 95.3 % of B | the second release of his Q1 c | its Gate 0 |

## Questions for Francesco (the Italian page follows Gate 2)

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
