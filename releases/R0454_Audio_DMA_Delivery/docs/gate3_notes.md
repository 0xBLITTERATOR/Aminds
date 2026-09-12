# R0454 — Gate 3 notes (2026-09-11)

**Model:** Opus 5 (`gate-new-mechanism-implementation`, rule 13, as Gate 0
decided). **Authority:** ADR-0056 revision 4, RATIFIED 2026-09-11, D1–D9
binding; the brief `docs/gate3_brief.md`. **Branch:**
`release/r0454-audio-dma-delivery` from `origin/main` `d3e9fa81`.

## Outcome

- **Implemented as ratified**: D1–D8, D9's five decisions, the check
  clause and the adversarial host unit (1,128 checks, in `verify`).
- **One implementation bug**, found by the unit and fixed (F1).
- **One conflict inside the ratified text, reported and NOT resolved (F2):**
  - D7 watchdog rule 1, counted "from the completion of the link's dsb",
    trips a false stall on D4's own legitimate late-entry path;
  - a false stall is a sticky fallback and a D8.2 failure;
  - the code keeps rule 1 **exactly as ratified**;
  - a one-line amendment is proposed, with evidence. **Francesco's
    decision.**
- **R0456 had not merged** and, per the session's instruction, will not
  merge before Francesco's target reading. This branch does not contain
  it. The textual overlap and the Kickstart integration are described
  below; the scratch merge that built the Kickstart image is deleted.

## Files

| file | change |
|---|---|
| `src/hal/rpi4/am_pwm_dma_rpi4.h/.c` | **new.** Part 1, the chain logic: `seq` bookkeeping, D4's publish-then-link in both places, per-segment holds and `H_init`, the prefill gate, watchdog rules 1 and 2, the two self-tests, D6's read protocol, D8's chain counters. It reaches the engine only through `am_pwm_dma_port_t`. Part 2, the MMIO port: the channel from the mask (the lowest Lite channel 7–10, else the lowest full one 0–6); `PACTL_CS` bit 23 and `ENABLE` by read-modify-write; `CS.RESET` (bounded); `DEBUG` W1C; `CONBLK_AD` then `ACTIVE`; `PWM_DMAC` = ENAB \| PANIC 7 \| DREQ 7; D7's steps 1–3; the below-1 GB check; the static 18,624 B store (64-byte aligned, `.bss` at 0x10C000 in the image). Never prints, never calls the mailbox. |
| `src/hal/rpi4/am_audio_rpi4.h/.c` | `am_audio_rpi4_drain` is the producer on the DMA path: `dsb` in and out, one timer read and one `PWM_STA` sample, then `am_pwm_dma_service`. The R0447 resampler is moved verbatim into `rs_take`, shared by both paths. `TARGET_FILL` = 2,304 on the whole queue (`am_audio_rpi4_queue_fill`). D7's re-initialisation order is in `am_audio_rpi4_init(dev, mask)`, and step 4 in `pwm_fifo_restart`. The D8 window (`am_audio_rpi4_window_open` / `_window_snapshot`, `dev->d8`) and D8.10's probe (`am_audio_rpi4_fifo_depth_probe`) are new. The DEADBAND residue and the "8-pair / 144 µs" statement are corrected. |
| `src/hal/rpi4/am_fb_rpi4.h/.c` | `am_fb_rpi4_query_dma_mask` (tag `0x00060001`), appended at the end of both files — **only that**, per the brief. |
| `src/hal/rpi4/main.c` | The mask is queried once, in the R0438 stage (after R0436's `am_fb_rpi4_init`, before the first `am_audio_rpi4_init`), and passed to every init. `print_audio_delivery` (the recorded status) runs at each stage's init; `print_d8_line` runs on the scale's and R-PO +pacing's reading lines. The prime is re-armed in R-PO +pacing (`g_gapo_armed = 0`). `gov_arm_instrument` opens the window. The run-end hook is installed. D8.10's probe runs at the scale's end. Three FIFO-depth comments are annotated. The legacy lines' `final_fill` is relabelled `ring_fill_after_prints` (J20). |
| `src/hal/rpi4/guest.c/.h` | `guest_set_run_end_hook`, called right after the loop of `guest_measure_pacing` and `guest_play_scale` (J10). The `DRAIN_EVERY` comment and the scale's status-line comment are corrected on the FIFO depth. |
| `src/hal/rpi4/CMakeLists.txt` | `am_pwm_dma_rpi4.c` added to the image. |
| `tools/check_rpi4_boot_image.sh` | The new clause: no `uart0_` and no mailbox reference (`am_fb_rpi4_*`, `mbox`) in `am_audio_rpi4.c` or `am_pwm_dma_rpi4.c`, with comments stripped. |
| `CMakeLists.txt` | `test_pwm_dma_chain`, registered with `add_test` and in `verify`: 172 commands, main's 171 plus this one. |
| `releases/R0454_Audio_DMA_Delivery/tests/host/test_pwm_dma_chain.c` | The adversarial unit (below). |
| `releases/R0454_Audio_DMA_Delivery/tests/host/mutate_pwm_dma_chain.py` | The mutation set (`gate4_host_result.md`); not in `verify`. |
| `docs/adr/0046, 0048, 0052` | The passages ADR-0056 amends, annotated in place: 0046 D4 and D5's 144 µs rule; 0052 D3's observable and `TARGET_FILL`; 0048's `am_dma_rpi4` bullet. |

Not touched: `src/machine`, `include/`, every golden, the Kickstart ROM.

## The host unit

`test_pwm_dma_chain.c` compiles the shipped TU and drives part 1 against a
simulation.

**The memory.**
- The chain's stores land in the CPU's view; the engine reads a separate
  simulated DRAM.
- A line becomes visible at its clean: at a random point up to the next
  barrier, which flushes all.
- Or earlier, by random eviction.

**The engine.**
- One word per time unit; a lap is 32 units.
- It fetches every CB from DRAM at every transfer start, and reads every
  source word from DRAM when it transfers it.
- It advances by random amounts, with large jumps, at every port call and
  inside the source's fill.

**The oracle checks:**
- a segment CB outputs only the next fresh pair;
- a hold outputs only the last delivered pair (R1);
- at most 32 hold pairs after a re-link becomes visible (D4);
- no dirty or visible change to a line the engine can reach, other than a
  tail CB's `NEXTCONBK` linked to a fully published segment. Checked at
  every control point and every visibility event;
- a hold is never linked onward unless its segment CB carries the same link
  (D4, "both places").

**The cases:**
- T1: the static layout;
- T2: the prefill;
- T3: two appends inside one hold lap;
- T4: a refill batch longer than a lap;
- T5: a 243-run campaign, N ∈ {2, 3, 8} × S ∈ {1, 4, 16, 256}, calm and
  wild;
- T5b: the D8 regime;
- T5c: the conflict's second path, deterministic;
- T6: N = 2 wrap-around;
- T7: a runtime error;
- T8: stalls, and no trip in self-linked holds;
- T9: an unknown `CONBLK_AD`;
- T10: the self-test fallbacks and stickiness;
- T11: re-init while live, through stop-then-arm and through arm alone;
- NC1–NC5: negative controls showing the checker fires.

**The campaign exercised both named races**: C_tail fetched with its link
not yet visible, 78,526 times; a hold fetched racing its re-link, 265,167
times.

**Granularity is stated in the file.** The simulation interleaves at port
calls, not between two adjacent plain stores.

## Judgement calls

- **J1 — the split.** The brief asks for the chain logic to build on the
  host, apart from the MMIO glue. ADR-0056's Code list names one file,
  `am_pwm_dma_rpi4.c/.h`.
  - One TU, two parts, with part 1 calling the engine only through a port
    struct.
  - The unit `#include`s the TU, as `test_colour_lut` does.
  - Part 2 compiles on the host (an AArch64 host, as `test_colour_lut`
    already requires) but is never called there.
- **J2 — runtime N and S.** The chain carries its own `nseg` and `spairs`
  (at most 8 and 256), so the unit can run N = 2 and short segments. The
  target always binds 8 × 256.
- **J3 — the `queued < N − 1` bound.** D4's free rule alone lets the
  prefill fill all 8 slots, since every slot is unassigned. D3 says it
  fills **seven**, leaving ≈ 512 samples, and D8's `ring_short` presumes an
  N − 1 cap.
  - Both rules are implemented.
  - In steady state they coincide. This is why mutant M1 (the free rule
    weakened) is equivalent alone and killed together with M20.
- **J4 — the pacing self-test ignores `TXFR_LEN` = 0.** 0 is the register's
  reset value, read before the engine loads `H_init`. "0, then 128" would
  pass an engine that never received a DREQ.
  - T10 has that fault: loaded, no DREQ, a load latency.
  - Mutant M14+M14b is killed by it.
- **J5 — time before position in every busy-wait.** See F1.
- **J6 — the per-call reads.** D7's cost sentence lists four reads per
  call: `CONBLK_AD`, `TXFR_LEN`, `PWM_STA` and the timer. D7's detection
  rule ("CS.ERROR set", at every producer call) needs a fifth, CS.
  - The code reads CS at every call, as the rule requires.
  - It reads `TXFR_LEN` only when `CONBLK_AD` maps to a segment, rule 2's
    only use.
  - So a call costs CS, `CONBLK_AD`, `PWM_STA` and the timer in a hold,
    plus `TXFR_LEN` in a segment, plus the two D1 `dsb`s. D8.6 measures the
    net.
- **J7 — hold episodes are keyed by the hold's `seq`.**
  - My first form, a flag cleared when a call saw the engine in a segment,
    missed a second episode when no call happened to land in a segment.
  - A tail hold starves at most once, so one count per `seq` is exact.
- **J8 — the D6 retry bound.** Eight tries. On the board the second always
  matches: three reads take under 1 µs, against 0.29 ms laps. On
  exhaustion the last `CONBLK_AD` is used, without a remainder.
- **J9 — the window mechanics.**
  - Counters count always. `window_open` at the prime resets them;
    `window_snapshot` at the run's end freezes a copy that the prints read.
  - `dma_errors`, `dma_stalls` and `dma_fallbacks` are windowed like the
    rest.
  - A fallback outside the window still shows: the sticky status and its
    reason are printed at every stage and on every D8 line.
- **J10 — the run-end hook.** `guest_play_scale` and `guest_measure_pacing`
  print their own `[... run]` line before returning, so a snapshot taken
  in `main.c` would already be after a print. Moving those prints would
  change lines other readings depend on (D8.6 reads `[run] steps=…`).
  - A hook with the shape of the UART and mailbox hooks, called right
    after the loop, outside the timed interval.
- **J11 — one instrument per quantity.** On the DMA path, `fifo_empty_seen`
  is the existing `fifo_empty_drains` field and `max_producer_gap` is
  `max_drain_gap`: the same quantity on both paths. So R0456's paced-line
  print and R0449's `ks_on_status` read the DMA path's values unchanged.
  `fifo_full_seen` is new.
- **J12 — `TARGET_FILL` on the polled fallback.** One constant. On the
  fallback the whole queue is the ring, the PWM FIFO being unreadable, and
  2,304 applies to it: C-AD1's "whole queue" read literally.
- **J13 — D8.10's probe has a second method.** The procedure as written
  needs `FULL1` under the DMA. With a level-comparison DREQ (§8.6 is
  silent), the FIFO sits near 7 words and `FULL1` never comes, which would
  leave R-AD3 open after the one session.
  - If `FULL1` is not seen within 1 ms, the chain is stopped, the FIFO is
    filled by the core with the last pair, and it is timed the same way.
  - The method is printed. This is an addition to the procedure; it changes
    nothing on the delivery path.
- **J14 — D7 step 2's bound.** 1 ms, R0440's `DMA_WAIT_DIVISOR` precedent.
  Expiries are counted in `quiesce_timeouts`; step 3's reset is
  unconditional.
- **J15 — `rs_take`.** The resampler is moved character for character out
  of the polled loop, so both paths run one resampler ("the resampler
  (unchanged) fills segments"). The polled drain's flow is otherwise
  byte-identical.
- **J16 — the DEADBAND macro is deleted.** D6: "No code uses them; Gate 3
  corrects that prose". Keeping a macro whose documentation says "unused"
  would be noise. Nothing in the repository references it.
- **J17 — `can_fill`.** It requires `floor((rs_frac + n × rs_step) /
  65536) + 1` ring samples, so no output of a segment reaches the
  resampler's underrun branch. The chain's hold is then the only underrun
  (D5).
- **J18 — re-init step 4.** Init's existing PWM configuration (CTL 0, STA
  clear, RNG, CLRF1, CTL enable) performs step 4 after the chain's steps
  1–3. `pwm_fifo_restart` runs only after a failed arm or a runtime
  fallback.
- **J19 — `am_fb_rpi4.h:119`'s "PWM FIFO's 144 us" is NOT corrected.** The
  brief limits edits to that file to the mask query, because R0456 edits
  it. It is the one remaining instance of D9's FIFO-depth blast radius,
  owed at integration after R0456 merges: one comment line.
- **J20 — the legacy `final_fill=` is relabelled `ring_fill_after_prints=`**,
  on the scale's and R-PO +pacing's lines. D8's `final_fill`, the whole
  queue at the run's end, is on the D8 line, so no two different quantities
  print under one name.
- **J21 — the recorded status is also printed at the R-PO (busy) stage's
  init.** It is not a reading stage, but a fallback there must be visible.

## Findings

### F1 — an implementation bug, found by the unit, fixed

Both self-test busy-waits read the register **before** the timer.

- A delay between the two reads judges an old position against a newer
  time.
- The re-fetch loop failed an engine that had left `H_init` 140 words
  earlier: `CONBLK_AD` read at t = 77, the timer at t = 217, and the
  engine left at t = 105.
- The fix is the time first, then the register, so the value is never
  older than the time. The producer already did this for the runtime rules:
  `now` is read before `am_pwm_dma_service`.
- Mutant M21 (the old order) is killed.

On the board the gap is nanoseconds with DAIF masked, but the order is the
only correct one.

### F2 — the ratified watchdog rule 1 false-trips on D4's legitimate path (REPORTED; RESOLVED by ADR-0056 Amendment A1, ratified 2026-09-11 — `gate3_addendum_a1.md`)

**The text** (D7): "the engine seen in a hold whose in-memory link is not
self for more than **three laps (0.87 ms), counted from the completion of
the link's `dsb sy`** (D4's two-lap maximum plus one lap of margin …)".

**The conflict.** D4's two-lap maximum bounds the time spent **in the
hold** after the link is visible. Rule 1 counts wall time **since the
link**. These differ whenever the engine is not yet in the hold when the
link becomes visible.

**Path 1: a late link made while the engine is inside `C_tail`.**
- `C_tail` loaded `NEXTCONBK = H_tail` at its fetch, so the engine enters
  the re-linked `H_tail` only after `C_tail`'s remainder, up to 4.6 ms. It
  then plays one lap: D4's own second bullet.
- A call that sees it there more than 0.87 ms after the link trips.
- This happens whenever `C_tail` has more than about two laps left at the
  link.
- T5: 18 trips, all at S = 256.

**Path 2: at queue depth 1, not a late link by D8's definition.**
- The engine crosses from `C_{tail−1}` into `C_tail` between the call's
  one `CONBLK_AD` read and the link's visibility.
- It fetches `C_tail` with `NEXTCONBK = H_tail`, plays the whole segment,
  and enters the re-linked hold.
- T5c reproduces it deterministically: a trip 128 words (1.15 ms) after the
  link, with **D8's counters clean** (`late_links` 0, `min_fresh` 1, no hold
  episode, oracle clean).

**The consequence.** A trip is a stall, and a stall is a sticky fallback:
- `dma_stalls` = 1 fails D8.2 by itself;
- the rest of the boot runs polled, which voids every later stage's DMA
  reading;
- after Gate 5, one long wait would silently switch audio to polled for the
  rest of the boot.

I first estimated that only runs already failing D8.4 could trip, since
path 1 needs `min_fresh` = 0. **Path 2 shows that was wrong**: a run clean
on D8.2 and D8.4 can trip. In the D8 regime campaign (T5b: 24 runs, waits
up to 80 % of (N − 2) × S) it tripped **0** times, because the queue stays
≥ 2 deep there. It needs `min_fresh` to touch exactly 1 at an append, and
the engine to cross a segment boundary in the few microseconds of that
append.

**What the code does.** Rule 1 is exactly as ratified (Manifest §11.1:
code never overrides an approved spec). The unit classifies every trip:

- a trip counts as this conflict only if the engine entered the hold after
  its re-link became visible and has played at most two laps of it;
- any other trip fails `verify`;
- 19 trips, all classified, 0 unclassified;
- the unit prints them as `[KNOWN CONFLICT, reported — not a pass]`.

**The proposed amendment**, for Francesco (a change to ratified text,
therefore an ADR-0056 amendment under the R0446 precedent: blind Gate 2,
then ratification):

> Rule 1: the engine seen in a hold whose in-memory link is not self for
> more than three laps, **counted from the first producer call that
> observes the engine in that hold after the link, timed after that
> call's `CONBLK_AD` read**. The sighting call itself does not judge.

- **Why it is safe:**
  - an engine in the hold when the link becomes visible leaves within two
    laps of visibility, which is at or before the first sighting;
  - an engine entering later leaves within one lap of its entry, which is
    at or before the first sighting.
- **What it costs:**
  - detection of a genuine stall in a re-linked hold moves from three laps
    after the link to three laps after the first sighting;
  - one extra timer read, on the first sighting of a re-linked hold only.
- **Evidence** (scratch, not on this branch; the same unit, compiled
  against the amended file): **0 trips** anywhere.
  - T5: all 243 runs complete, 6.2 M fresh pairs, where the ratified rule
    truncated 18 runs;
  - T5c: the engine plays `C_6`, one lap of `H_6`, then `C_7`;
  - T8's stall detection still trips: 109 words after the link, three laps
    after the sighting;
  - T11: all 30 re-init runs.
- **The diff** (15 lines):

```c
 /* am_pwm_dma_rpi4.h, am_pwm_dma_chain_t */
+    int      seen[1u + AM_PWM_DMA_NSEG];
+    uint64_t t_seen[1u + AM_PWM_DMA_NSEG];
 /* append_segment, after the link's barrier */
     ch->linked[th] = 1;
+    ch->seen[th] = 0;
     ch->t_link[th] = pt->now(pt->ctx);
 /* am_pwm_dma_service, the hold branch */
-        if (ch->linked[hi] && now - ch->t_link[hi] > 3u * ch->lap_ticks) {
+        if (ch->linked[hi] && !ch->seen[hi]) {
+            ch->seen[hi] = 1;                     /* first sighting: the origin, */
+            ch->t_seen[hi] = pt->now(pt->ctx);    /* timed AFTER the position read */
+        } else if (ch->linked[hi] && now - ch->t_seen[hi] > 3u * ch->lap_ticks) {
```

The re-fetch self-test (D7 stage 2) is **not** affected. `H_init` is the
hold the engine is in at the link, so "from the dsb" is exact there.

**Recommendation.** The staged images carry the ratified rule, and the
target session can run on them: in the regime D8 requires, the rule did
not trip in 24 runs. If it trips on the board, the D8 line prints
`fallback=stall-rule-1-hold` with the hold's address, and that is this
conflict. Decide the amendment before Gate 5. Shipping the ratified rule
leaves a latent sticky fallback in normal use.

### F3 — the D7 cost sentence omits the CS read

See J6. This is a disclosure: the decision rule is followed, and the cost
sentence is one read short.

### F4 — test-authoring bugs of mine, found and fixed

Recorded, not silently corrected:
- a stray check line referencing an undefined macro;
- `cp_max = 0` set before a self-test busy-wait, which would never end;
- in T11, the oracle re-armed after `am_pwm_dma_chain_arm`, but `H_init`
  plays during the arm's own self-test;
- in T11's arm-alone variant, the oracle re-armed before the arm, where it
  must be re-armed at the arm's internal quiesce;
- in T5b, production that ignored the time the engine runs at control
  points, so the "D8 regime" was starving: my first T5b figures, "12 of 24
  runs tripped, 2 with D8 clean", came from that non-compliant regime.
  Path 2 is real (T5c), but those counts were not the D8 regime's;
- T5b's waits not scaled to the protected interval at S = 64;
- T8a's rule-2 window too tight by one call's slack;
- T11's coverage eaten by the known conflict at S = 64;
- mutant M14 written so that it could not exercise the zero case; the
  engine fault it needed (a load latency) was added;
- the D6 probe run at a cadence where the simulation's slow port reads
  crossed 8-word segments at nearly every read;
- in the scratch proposal of F2, an unsigned underflow on the sighting
  call. It was caught by its own run and corrected before any evidence was
  taken from it.

## Integration notes (for the session)

**R0456 (textual; it merges first).** On the scratch merge R0449 → R0456 →
R0454, `git merge` stopped on:
- **`tools/check_rpi4_boot_image.sh`**: R0456's flip-clean clause and
  R0454's clause at the same place. **Keep both**, R0456's first.
- **`main.c` hunk 1**: R0454's `audio_run_end_cb` against R0449's
  `#if !defined(AM_ENGINE_PROFILE) && !defined(AMINDS_KICKSTART)`. **Keep
  `audio_run_end_cb` outside the guard, then R0449's guard line.**
- **`main.c` hunk 2**: R0456 and R0454 both add `g_gapo_armed = 0;` before
  R-PO +pacing's paced run. **Keep the one line**, with R0456's comment and
  a note that it is also D8's prime.

`am_fb_rpi4.c/.h` merged without conflict: the mask query is appended at
the end of both files. **Owed after R0456 merges:** J19's comment line in
`am_fb_rpi4.h`.

**R0449 (semantic; git does not flag these).** Three edits:
- `main.c`, the Kickstart stage: `am_audio_rpi4_init(&g_audio)` becomes
  `am_audio_rpi4_init(&g_audio, g_dma_mask)`. It does not compile
  otherwise.
- `guest.c`, `guest_run_kickstart`: call `run_end();` at each 5 s status
  instant, right after `uint64_t now = timer_now();` and before the
  `[R0449 KS] t=` print. That is the reading instant of a run that never
  ends: D8's snapshot comes before the line's prints.
- `main.c`, `ks_on_status`: after the health fields, `uart0_puts("\n");
  print_d8_line("[R0454 KS]");`. The status line is then followed by D8's
  line; the guest's closing `"\n"` leaves one blank line.

`ks_on_start` already re-arms the prime (`g_gapo_armed = 0`) and resets the
counters, and D8.10's probe runs at the scale's end in that image too. The
scratch branch `research/r0454-ks-session` carried exactly these
resolutions; it was never pushed and is deleted.

**Register rows (the session's).**
- F2 needs a row, owned by R0454 and blocking Gate 5, with the
  amendment's trigger.
- The FIFO-depth blast-radius row: `guest.c`, `main.c` and
  `am_audio_rpi4.h` are corrected; `am_fb_rpi4.h` is pending (J19).
- The re-fetch, R-AD3 and threshold rows are unchanged; their readings
  are printed (D8.9, D8.10, `fifo_full_seen`).

## What Bare-Metal Target Validation needs (Francesco's alone; not attempted)

Run D8's pre-declared reading on the two staged images:
- the scale and R-PO +pacing, on `kernel8-r0454-rpo.img`;
- the scale and Kickstart 1.3, on `kernel8-r0454-ks.img`.

What to check:
- clean by ear;
- item 2's counters, and `STA` at the end;
- `max_producer_gap_us` < 27,700 through Kickstart's Copper phase;
- `min_fresh_segments` ≥ 1;
- `rs_step` inside ±2 % (and R0447's band on the scale and R-PO +pacing);
- R-PO capacity ≥ 115 under D8.6's validity;
- the sides;
- the self-test line (D8.9: both PASS, `DEBUG.LITE`, the channel);
- D8.10's FIFO time and method;
- the `fifo_full_seen` threshold reading.
