# ADR-0056 — Audio DMA delivery: the PWM FIFO fed by a DREQ-paced DMA-Lite channel from a segment chain with per-segment holds

- **Status:** PROPOSED, revision 2, 2026-09-11 (Gate 1 of R0454).
  - Revision 1 failed its blind Gate 2
    (`releases/R0454_Audio_DMA_Delivery/docs/gate2_review_attempt1.md`:
    3 blocking, 8 conditions, 11 minors). The architecture was endorsed;
    D4/D5's protocol was not. This revision re-specifies the protocol and
    applies every finding.
  - A blind Gate 2, attempt 2 (Opus), is next. Ratification is
    Francesco's; the decisions that are his are listed in D9.
- **Date:** 2026-09-11
- **Release:** R0454 (`releases/R0454_Audio_DMA_Delivery/`).
  - The Gate 0 record is `docs/research_gate0.md` (F-AD1–F-AD15, with
    dated corrections).
  - Datasheet extracts are in `docs/sources/`: chapter 8, §4.2.1.3,
    §4.3–4.6 and §5.3, plus Figure 14 decoded.
  - Chapter 4 up to §4.4 is cited from R0440's `sources/`.
- **Amends** (§24.2, by analogy for validated Platform Output behaviour;
  each passage is annotated in place at Gate 3):
  1. **ADR-0046 D4.** "the Pi 4 audio device drains it at its physical
     rate" now means a DMA engine draining a segment chain (D1–D5). R1,
     "repeats the last delivered sample", is **kept**. D5 makes it true by
     construction, and it is re-implemented, not redefined.
  2. **ADR-0046 D5's standing rule** ("no wait on the core may exceed the
     FIFO's 144 µs"). On the DMA path it is replaced by D3's protected
     interval. It survives for the polled fallback (D7) as a
     **conservative** rule: the FIFO is 64 words, so the true figure is
     ≈ 577 µs (Figure 14; R0447 boot 2's data; F-AD4 re-disposed).
  3. **ADR-0052 D3's observable.** "The ring fill" becomes **the whole
     output queue**: the ring fill plus the DMA chain's queued pairs (D6).
     Its `TARGET_FILL` is re-declared (C-AD1). The law and its gain are
     unchanged.
  4. **Register rows.**
     - *Polled audio delivery*: its 144 µs figure is marked
       conservative, and its GAPO clause is re-read by D8's protocol.
     - *G3-F1's audio side*: owned and closed here, on D8's reading.
     - *`final_fill` read after prints*: absorbed by D8.
  5. **ADR-0048's Consequences bullet**, "A new board-confined driver
     (`am_dma_rpi4`) exists". That driver exists only on the unmerged
     branch `e6d3fec6`; this ADR's driver is a different file
     (`am_pwm_dma_rpi4.c`), so the two are never confused.
- **Not amended:**
  - ADR-0046 D1, D2 and R2;
  - C-AO-R1 (DIVI 2 / range 487, 55,441.5 pairs/s);
  - ADR-0052's control law and gain;
  - the machine model, since this is Platform Output only.

## Context

Today the drain (`am_audio_rpi4_drain`) is polled. The core pushes pairs
into the PWM FIFO while it has room.
- **Where it runs:** every 32 model steps (`guest.c`'s `DRAIN_EVERY`), in
  the governor's throttle wait (`main.c`, `gov_field_paced`), in the R0438
  stage's loop, and in every wait the HAL owns: the flip's mailbox wait
  (R0447) and the UART TX spin (R0453).
- **The measured wait the HAL cannot own (G3-F1).** A single Kickstart 1.3
  model step holds the core while the Copper holds the chip bus.
  - It lasts 68,241 CCK: 19.24 ms of Amiga time.
  - On the target it took **11,216 µs of wall time** (R0449 boot 1,
    `max_step_cck=68241`, `max_drain_gap_us=11216`), the model running at
    ≈ 1.7× inside it.
  - No HAL loop runs until the step returns.

**What Gate 0 and its review established:**
- **PWM1 drives the jack** (GPIO 40/41 ALT0: §5.3 and §8.5 "Quick
  Reference", p. 128).
- **Its DREQ is DREQ 1**, "DSI0 / PWM1", muxed by `PACTL_CS` bit 23,
  whose reset value 1 selects PWM1 (§4.2.1.3). §8.5 writes it "PWM1 DMA
  is mapped to DMA channel 1 (muxed with DSI0)": a DREQ line, which
  `PERMAP` = 1 selects, not DMA engine channel 1 (F-AD2).
- **`PWM_DMAC`** has `ENAB` (bit 31), `PANIC` (15:8) and `DREQ` (7:0),
  both thresholds resetting to 7 (§8.6) (F-AD3).
- **The FIFO is 64 × 32-bit words** (Figure 14's label "64x32 bit fifo";
  §8.1's "sixty-four 32-bit words"; R0447 boot 2 measured 34 pairs per
  refill from empty).
- **How a chain runs, and restarts.** `ACTIVE` "is automatically cleared
  at the end of the complete DMA transfer, i.e. after a NEXTCONBK =
  0x0000_0000 has been loaded". At a transfer's end `CONBLK_AD` "will be
  updated with the ADDR field of the NEXTCONBK Control Block register",
  and the DMA "will begin its transfer by loading the contents of the
  addressed CB". **So every CB, a self-linked one included, is fetched
  from memory at the start of each transfer** (F-AD5; R0440 extract,
  `CONBLK_AD`).
- **Readbacks.** `CONBLK_AD` "will return the address of the currently
  active CB" (F-AD10). `TXFR_LEN` "is updated by the DMA engine as the
  transfer progresses, so it will indicate the data left to [transfer]"
  (R0440 extract, `_TXFR_LEN`).
- **DMA-Lite** (§4.5, p. 64, now stored) "will have about half the
  bandwidth … and [is] intended for low bandwidth peripheral servicing".
  Its four differences: a 128-bit internal structure, no 2D, a 16-bit
  length, and no SRC/DEST_IGNORE. `DEBUG` bit 28 `LITE` is "Set if the DMA
  is a reduced performance LITE engine".
- **A source tension, recorded (Family B).**
  - §4.2.1 says only `CS`, `CONBLK_AD` and `DEBUG` are directly writable.
  - §4.2.1.1 and Table 45 say `NEXTCONBK` "can be overwritten … only safe
    … when paused".
  - R0440 read the first. **This design writes no `NEXTCONBK` register
    and never pauses** (D4), so it does not depend on either reading.
- **Coherency** is R0440's verified discipline (clean to the PoC before
  the engine reads, F-AD14). The address reach is below `0x4000_0000`
  (`PAGELITE`, F-AD15).

## Decisions

### D1 — One DREQ-paced channel, preferably DMA-Lite, chosen from the firmware's mask

- **The channel.** `main.c` asks the firmware for its usable-channel mask
  (tag `0x00060001`) through a new public `am_fb_rpi4_query_dma_mask`.
  - The framebuffer driver owns the single property-mailbox buffer
    `g_mbox`. The query runs after `am_fb_rpi4_init` and before
    `am_audio_rpi4_init`, never concurrently with another mailbox
    message.
  - `main.c` passes the mask to `am_audio_rpi4_init`. The audio driver
    makes no mailbox call, and neither does the producer, which the boot
    check enforces (D8).
  - The driver takes the **lowest usable DMA-Lite channel (7–10)**,
    otherwise the lowest usable full channel (0–6), otherwise the polled
    fallback (D7).
  - At bring-up it prints the channel, its family and `DEBUG.LITE`.
- **Every segment's CB** (Table 34/35; word 4 zero, reserved on Lite;
  words 6–7 zero). Every TI field is set by name:
  - `INTEN` 0, `TDMODE` 0, `WAIT_RESP` 1;
  - `DEST_INC` 0, `DEST_WIDTH` 0 (32-bit), `DEST_DREQ` 1, `DEST_IGNORE` 0;
  - `SRC_INC` 1, `SRC_WIDTH` 0, `SRC_DREQ` 0, `SRC_IGNORE` 0;
  - `BURST_LENGTH` 0, `PERMAP` 1, `WAITS` 0, `NO_WIDE_BURSTS` 0.

  `WAIT_RESP` follows §4.2.1.3: "the DMA WAIT_RESP mechanism can be used to
  ensure that only one write is in flight at any one time". The
  destination is `PWM_FIF1`'s legacy bus address `0x7E20C818`; the source
  is the buffer's bus address (R0440's `ARM_TO_VC_BUS`).
- **The PWM side** (§7.2, No Magic):
  - `PACTL_CS` bit 23 set by read-modify-write, other bits written back
    as read;
  - `PWM_DMAC` = `ENAB` | `PANIC` 7 | `DREQ` 7. These are the datasheet's
    reset thresholds, written explicitly; whether they compare against
    fill level or free space is unstated (§8.6), and D8 records it;
  - `PWM_CTL` as today (C-AO-R1).
- **Channel `CS` priorities stay 0**, as in R0440. `PANIC_PRIORITY` "is
  used when the panic bit of the selected peripheral channel is 1"; raising
  it is alternative (K), with a trigger.
- **As in R0440 D2:** the channel's `ENABLE` bit is set by
  read-modify-write, the channel is reset (`CS.RESET`, a bounded wait) and
  `DEBUG`'s error flags cleared before arming.
- **An error interrupt** (§4.4) stays masked by DAIF (`boot.S`, "all of
  DAIF masked"). No vector table exists.

### D2 — N = 8 segments of S = 256 pairs, each with its own hold

- **The segments.** Each segment *i* is 256 pairs × 2 words = 2 KiB,
  4.6175 ms at 55,441.5 pairs/s. Word order is today's
  (`sample_to_pwm(right)`, then `left`), and every length is an even
  number of words, so a pair never splits.
- **The CBs.** Each segment has its CB `C_i`. Each `C_i` has a **hold CB
  `H_i`**, whose source is a 16-pair (128 B, 0.29 ms) hold buffer `h_i`
  filled with segment *i*'s last pair.
- **The arming hold.** One more hold, `H_init`, has `h_init` filled with
  `sample_to_pwm(0)` pairs, which matches the polled path's initial
  `last = 0`.
- **Storage.** All of it is static `.bss`, below `0x4000_0000`. **Every CB
  and every buffer is 64-byte aligned**, so no CB shares a Cortex-A72
  cache line with any other object (R0440 D1's rule). The total is about
  18 KiB.

### D3 — The protected interval, in wall time

- **The rule.** At every producer call, the producer keeps every segment
  that is neither being played nor held filled with fresh audio, as the
  ring allows (D4, D6).
- **What is protected.** Measured from a call that leaves *f* ≥ 6 fresh
  segments queued ahead of the engine, the chain plays at least
  *f* × 4.6175 ms, **27.7 ms of wall time**, before it can reach a hold.
  - It is wall time because the engine drains at the PWM's physical rate.
  - A model step of *c* CCK takes c / (3,546,895 × *v*) wall seconds, *v*
    being the machine's speed inside it. G3-F1 is 19.24 ms at *v* = 1.0,
    16.7 ms at the RTF-3 floor (*v* = 1.15), and **11.2 ms as measured**.
- **The instrument behind the bound** is `max_producer_gap_us`, the wall
  time between two producer calls (D8).

### D4 — Appending a segment: publish, then link in memory; no pause, no register write

- **The bookkeeping.**
  - Every segment carries a sequence number `seq`, assigned when it is
    appended. `tail` is the last appended segment, or `H_init` before the
    first.
  - At each call the producer reads `CONBLK_AD` once and maps it to (*e*,
    in-segment or in-hold).
  - A segment is **free** only if its `seq` is below *e*'s, that is, the
    engine has been observed past both it and its hold. Segment state
    derives from the engine's observed position, never from the
    producer's belief.
- **To append segment *k*:**
  1. **Publish before linking.** Write *k*'s 256 pairs. Write `h_k`
     (*k*'s last pair ×16). Write `C_k`, with `NEXTCONBK` = `H_k`, and
     `H_k`, with `NEXTCONBK` = `H_k` (self). Clean all of them to the PoC,
     then `dsb sy`. Nothing that makes *k* reachable is stored before
     this barrier completes, because a Normal-WB store can reach DRAM by
     eviction ahead of its clean.
  2. **Link in both places the engine may load from.** Write
     `C_tail.NEXTCONBK` = `C_k` and `H_tail.NEXTCONBK` = `C_k`, clean both
     lines, `dsb sy`.
  3. `tail` = *k*; `seq_k` = next.
- **Why every race converges.**
  - If the engine has not yet fetched `C_tail`, it follows `C_k` directly.
  - If it already holds `C_tail` in its registers, whose loaded
    `NEXTCONBK` is `H_tail`, it plays **one lap of `H_tail`**: 0.29 ms
    of the last delivered pair, which is R1. It then re-fetches `H_tail`
    from memory (Context) and finds `C_k`.
  - If it is inside `H_tail` (a hold), it finishes the lap and re-fetches
    `H_tail`, which now points to `C_k`.
  - A fetch that races the clean reads either the old self-link (one
    more lap) or the new link. Both are well-formed aligned words in one
    64-byte line, and the next lap converges.
- **No segment is ever skipped,** because each append links only from the
  current tail, in `seq` order. Recovery therefore resumes at the
  **oldest** fresh segment by construction.
- **Not used:** no pause, and no `NEXTCONBK` register write (the §4.2.1
  tension in Context). The cost is at most one extra hold lap (0.29 ms,
  R1-compliant) per recovery, and only when the engine was already on the
  tail.

### D5 — Holds keep R1 by construction

- **The invariant.** When the engine reaches a hold, it plays **the last
  pair it has just delivered**: `H_i` follows `C_i`, and `h_i` holds
  *i*'s last pair. `h_i` and `H_i` are written only when segment *i* is
  (re)filled, which D4 allows only after the engine has been observed
  past `C_i` and `H_i`. **No hold is ever rewritten while reachable.**
- **What an underrun sounds like** (a wait longer than D3's interval, or
  an empty ring): the engine plays the last delivered pair for as long as
  the underrun lasts. That is ADR-0046 R1's hold. It never replays stale
  segment audio, because a segment is reached only through a link written
  after it was filled.
- **The host unit asserts the invariant.** For every underrun schedule,
  the held value equals the last delivered pair.

### D6 — The elastic controller observes the whole output queue

- **The observable (amends ADR-0052 D3).** The controller's input
  becomes, once per field:
  - the ring fill, plus
  - the queued fresh segments × 256, plus
  - the current segment's remainder, `TXFR_LEN` / 8 (0 in a hold).

  DMA pairs are counted as ring samples. They differ by `rs_step`, within
  ±2 %, so the DMA part's scale error is at most ≈ 40 samples, inside the
  controller's 256-sample deadband.
- **Why.** Revision 1's ring-only input carries a one-segment sawtooth
  (256 samples at 4.62 ms). Sampled once per 20 ms field it modulates
  `rs_step` by ≈ 0.25 %, the oscillation ANNEX §A.3 warns of ("an
  undamped fill-level follower oscillates audibly"). The whole queue is
  smooth at the output rate.
- **`TARGET_FILL` re-declared: 2,304 samples** (41.6 ms), the old 2,048
  plus one segment. This is C-AD1.
  - The DMA chain holds 6–7 segments; the ring keeps ≈ one segment of
    slack for whole-segment refills.
  - **Total output latency ≈ 41.6 ms against today's ≈ 37 ms** (ADR-0052
    D3's 2,048; the FIFO's 64 words add ≈ 0.6 ms in both). ANNEX §A.3
    ("the audio ring buffer's depth **is** the audio latency") and
    Manifest §21.4 ("must avoid introducing timing behavior that changes
    the original machine experience") are honoured by keeping the queue
    shallow and declared.
- **Unchanged:** the resampler (R0447) and the law, `err × 41 / 64`
  (`am_audio_rpi4.c`).

### D7 — The polled path is the disclosed, self-testing fallback

**The arming self-test.**
- After arming on `H_init` and the first appends, the producer must see
  consumption within 10 ms, measured on the generic timer: `CONBLK_AD`
  leaving `H_init`, or `TXFR_LEN` changing.
- If it does not, the driver falls back: channel reset (bounded),
  `PWM_DMAC.ENAB` = 0, `PWM_CTL.CLRF`, then the polled drain. It prints
  `audio: polled (DMA did not start)`.
- It prints `audio: polled (no DMA channel)` when the mask offers none.

**A runtime `CS.ERROR`** is counted and the channel reset. `ENAB` = 0,
`CLRF`, and the run continues polled. **Two writers are never live on
`FIF1`**: the polled drain runs only in polled mode (ADR-0048 D3's rule).

**The polled fallback keeps today's code**, `DRAIN_EVERY` = 32 and D5's
conservative 144 µs rule. On the DMA path the wait hooks (mailbox, UART)
and every call site (the throttle wait, `DRAIN_EVERY`, the R0438 loop)
call the producer. When nothing is free it costs one `CONBLK_AD` read.

**Re-initialisation** (`am_audio_rpi4_init` runs once per stage, and the
hooks stay installed):
1. `ready` = 0;
2. channel `CS.RESET` (bounded);
3. `PWM_DMAC.ENAB` = 0;
4. `CLRF`;
5. rewrite the segments, CBs and holds;
6. re-arm on `H_init`.

The producer returns immediately while `!ready`.

### D8 — Instruments, and the pre-declared Gate 4 reading

**Counters on the DMA path:**
- `dma_hold_episodes`: counted when a producer call finds the engine in
  `H_tail` with `H_tail`'s link still self, one per episode, cleared when
  the engine leaves. A true hold spans at least one call, because leaving
  it needs an append, so every episode is counted. The at-most-one-lap
  recovery lap of D4 is by design, and it is not an underrun.
- `min_fresh_segments`: the watermark of queued fresh segments at a call.
- `max_producer_gap_us`: the wall time between producer calls.
- `fifo_empty_seen`: `PWM_STA.EMPT1` sampled at each producer call, the
  successor of `fifo_empty_drains` for FIFO starvation.
- `ring_short`: calls where a free segment existed, fewer than N − 1 were
  queued, and the ring lacked a segment's worth of samples.
- `dma_errors`, `dma_fallbacks`; and `CS.ERROR`, `DEBUG`, `DREQ_STOPS_DMA`
  sampled at each status line.
- `final_fill` (the whole queue), **sampled at the run's end before any
  print** (the register row it absorbs).

**PWM flags.** Read and clear `STA` (GAPO1/2, WERR1, RERR1, BERR) once
after the stage's prime (the stage's first second of Amiga time, the
point where R0447's instrument re-arms). Read `STA` again at the run's
end while the stream still runs.

**The reading rule**, pre-declared, on the target, for the scale, the
R-PO +pacing stage and Kickstart 1.3's stage:
1. Clean by ear (Francesco).
2. `dma_hold_episodes` = 0, `fifo_empty_seen` = 0 and `dma_errors` = 0,
   with `STA` at the end showing GAPO1 = WERR1 = BERR = 0.
3. `max_producer_gap_us` < 27,700 through Kickstart's Copper phase.
4. `min_fresh_segments` ≥ 1 through that phase. The derivation is
   6 − 11.2 / 4.6175 = 3.6 at the measured gap, and 1.8 at the *v* = 1.0
   bound.
5. The controller settles: `rs_step` within ±2 % (its reach) and inside
   the R0447 band after the prime, and `ring_short` stable after the
   prime.
6. **R-PO**, the baseline pinned to R0449 boot 2 (2026-09-11): `none` 137
   ×4 flat, `+lut+audio` 128, capacity 127, overhead 0.02×.
   - Validity: `none` flat within ±1 and `throttled` = 0x0.
   - **`+lut+audio` ≥ 127 and capacity ≥ 115** (RTF-3's 1.15× floor;
     ADR-0052 D5's bars). The tolerance ±1 follows ADR-0048 D5.
7. Left and right: R0438's tone on the left, and the scale on its
   documented side.
8. The Kickstart reading runs on R0449's stage (branch
   `release/r0449-kickstart-cold-start`, or `main` once R0449 merges).

Failing 2–6 sends the release back; the DMA path does not ship (ADR-0048
D5's branch).

**Boot-image check clauses:** no `uart0_` call and no mailbox call in the
producer; `H_init` self-linked at arming.

### D9 — Conventions, residuals, and Francesco's decisions

**Conventions:**
- **C-AD1** (Platform Output): 8 × 256 pairs; the protected interval of
  27.7 ms; `TARGET_FILL` 2,304 on the whole queue (≈ 41.6 ms total
  latency); 16-pair holds.
  - Trigger: `max_producer_gap_us` above 20 ms on any paced run, or
    Francesco's report of perceptible audio latency.
  - Owner: Platform Output (the next audio release).

**Residuals, each with an owner and a trigger:**
- **R-AD3**, the FIFO depth: resolved to 64 words, pending a direct
  VERIFY (the time `EMPT1` takes to set with a full FIFO and `ENAB` = 0).
  Trigger: any session with spare time, or the first `PWM_DMAC` tuning.
  Owner: Platform Output.
- **The DREQ/PANIC threshold semantics** (level or free space, §8.6
  silent). Trigger: a `fifo_empty_seen` > 0 on the DMA path. Owner:
  R0454's successor.
- **Alternative (K)**, `PANIC_PRIORITY`. Same trigger and owner.
- **Longer waits than D3's interval** sound as R1's hold and are counted
  by `dma_hold_episodes`. The register's Copper-MOVE row is unchanged.
  Owner: this release's register rows.
- **The polled fallback's own residual** (the 144 µs rule, conservative).
  Trigger: a fallback observed on the target. Owner: Platform Output.
- **The last partial segment of a run** (fewer than 256 samples) is never
  played. That is harmless, and recorded.

**Francesco's decisions at ratification:**
1. The amendment of ADR-0052 D3's observable (D6), with `TARGET_FILL`
   2,304 and ≈ 41.6 ms latency.
2. Accepting at most one 0.29 ms R1 hold lap per recovery in exchange
   for no pause and no register write (D4).
3. C-AD1's geometry.
4. R-AD3 resolved to 64 words pending the VERIFY, with 144 µs kept as a
   conservative fallback rule.

## Alternatives considered

- **(A) Keep polling, and drain on push** from the audio sink's per-tap
  callback inside the model's bus loop (the alternative named in the
  register's G3-F1 row).
  - It covers G3-F1, since the model produces inside the step, at a
    per-sample MMIO read.
  - It does not cover a wait in which the model does not run, it keeps
    the core polling, and it couples a HAL MMIO path into the model's
    tick. Rejected.
- **(B) A plain circular chain, with no hold.** An underrun would replay
  up to 36.9 ms of stale audio: a new phenomenology against R1. Rejected.
- **(C) The producer writes hold samples into freed segments.** It needs
  the producer to run during the stall, and it queues hold audio ahead of
  fresh. Rejected.
- **(D) A full DMA channel (0–6).** It works with the same CB layout and
  is D1's second choice.
- **(E) An interrupt-driven refill.** No IRQ path exists (DAIF masked, no
  vector table). Rejected; revisit with multicore.
- **(F) A producer on a second core.** Out of scope (the ADR-0048
  ratification note).
- **(G) Per-segment holds** (or a double-buffered hold with the same
  invariant). **Adopted as D5.** Revision 1's single shared hold,
  rewritten on each append, broke R1 in recovery.
- **(H) Leave a hold by re-linking the hold CB in memory,** with no pause
  and no register write. **Adopted as D4.** Revision 1's pause-and-patch
  of the `NEXTCONBK` register collapsed a refill batch in recovery, lost
  patches to the fetch window, and rested on the §4.2.1 tension.
- **(I) Keep the ring-only observable** and re-declare D8's `rs_step`
  band. It accepts a 0.25 % modulation against ANNEX §A.3. Rejected for
  D6.
- **(J) Size N × S to the measured 11.2 ms gap** (for example 4 × 256).
  It halves the chain, but G3-F1's Amiga-time bound (19.24 ms at *v* =
  1.0) would not be covered. Rejected: with D6 the depth no longer costs
  latency one-for-one.
- **(K) Raise `PANIC_PRIORITY` above `PRIORITY`,** so that PANIC has an
  effect. Deferred with a trigger (D9). R0440's verified configuration
  kept 0.

## Consequences

- **Core cost.** On the DMA path the per-32-step `PWM_STA` polls give way
  to one `CONBLK_AD` read per call. Real work happens once per segment
  (4.6 ms). Gate 4 measures the net effect against R0449 boot 2 (D8.6).
- **Latency** ≈ 41.6 ms, declared (C-AD1).
- **Code.**
  - `src/hal/rpi4/am_pwm_dma_rpi4.c/.h`: new, the channel, the chain and
    the holds.
  - `am_audio_rpi4.c/.h`: the producer, the whole-queue observable, the
    counters and the fallback.
  - `am_fb_rpi4.c/.h`: `am_fb_rpi4_query_dma_mask`.
  - `main.c`: the mask query and the prints. `guest.c`: the prints.
  - No `src/machine` change.
- **Host checks.** A host-buildable, **adversarial** unit of the chain
  logic, against a simulated engine that fetches CBs from memory at every
  transfer start. Its cases:
  - two appends inside one hold lap;
  - the engine fetching `C_tail` between the `CONBLK_AD` read and the
    link's clean;
  - a fetch racing a hold's re-link;
  - every underrun schedule;
  - re-init while live;
  - the self-test and error fallbacks.

  It asserts that every fresh segment plays exactly once and in order, and
  D5's invariant.
- **Target:** Francesco's validation on D8's reading.

## Future implications

- The same chain-with-holds pattern serves a future PCM/I²S output, at a
  different DREQ.
- Multicore could move the producer without touching D1–D5.
- R-AD3's direct VERIFY is a one-line addition to any session.
