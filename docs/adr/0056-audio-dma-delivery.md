# ADR-0056 — Audio DMA delivery: the PWM FIFO fed by a DREQ-paced DMA-Lite channel from a segment chain with per-segment holds

- **Status:** **RATIFIED by Francesco in writing, 2026-09-11 ("ratifico
  R0454"), with Amendments A1 and A2 ratified the same day and A3 on
  2026-09-12 ("ratifico"). Target-validated on the Raspberry Pi 4 across
  four of his sittings, the last on 2026-09-12.** The ratification
  carried D9's five decisions: the ADR-0052 D3 amendment (carried here
  under §28.3 as inseparable from this release's objective), the
  ≤ 0.58 ms recovery bound, the prefill to `TARGET_FILL` (≈ 42 ms) with
  Kickstart's `rs_step` band reported only, C-AD1, and R-AD3 — the FIFO
  at 64 words, then pending its VERIFY and **since discharged on
  silicon**: 568 µs measured against ≈ 577 µs predicted.

  How this ADR and its three amendments were reviewed — fourteen blind
  and mechanical Gate 2 passes in four sets, what each one changed, and
  what the board said — is in
  `releases/R0454_Audio_DMA_Delivery/docs/adr_history.md`.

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
     ADR-0052 D3 declares no target value; it leaves the target to the
     D4(d) VERIFY. The value in force is the code constant
     `AM_AUDIO_RPI4_TARGET_FILL` = 2,048 on the ring (`am_audio_rpi4.h`).
     **This ADR declares, for the first time in an ADR, `TARGET_FILL` =
     2,304 on the whole queue** (C-AD1). The law and its gain are
     unchanged. Under §28.3 this is a change to a validated Platform
     Output behaviour, carried in R0454 as inseparable from its objective:
     without it, the modulation of alternative (I) ships. It is stated in
     the release document's Scope and put to Francesco (D9).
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
  - The longest step lasts 68,241 CCK: 19.24 ms of Amiga time.
  - On the target (R0449 boot 1), **the longest core wait measured in
    that phase was 11,216 µs** (`max_drain_gap_us`), and the longest step
    68,241 CCK (`max_step_cck`). These are two independent watermarks.
    *v* ≈ 1.7 only if they are the same event, which is not shown: at
    t=5 s the step watermark was already 68,241 while the wait was
    10,131 µs.
  - No HAL loop runs until the step returns.
  *(R0458, ADR-0027 A1, shipped 2026-09-11: these Copper-held steps were
  the model's convention CC-18, not the machine's. Under CC-18′ the
  Kickstart 1.3 boot's longest step is 248 CCK, measured on the target in
  the final session. The delivery's rationale stands: any core-blocking
  wait the polled FIFO cannot bridge, whether or not the HAL owns it,
  including the stage's own prints (A2). But this measurement no longer
  motivates it for Kickstart.)*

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
  (R0440 extract, `_TXFR_LEN`). For the Lite channels, Table 48's
  `XLENGTH` is "Updated by the DMA engine as the transfer progresses".
- **DMA-Lite** (§4.5, p. 63, now stored) "will have about half the
  bandwidth … and [is] intended for low bandwidth peripheral servicing".
  Its four differences: a 128-bit internal structure, no 2D, a 16-bit
  length, and no SRC/DEST_IGNORE. Its `DEBUG` (Table 49) has bit 28 `LITE`,
  "Set if the DMA is a reduced performance LITE engine", and bits 7:4
  `OUTSTANDING_WRITES`, "the number of write responses that have not yet
  been received".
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
    `g_mbox`. The query runs **once per boot**, in the first stage that
    initialises audio, after `am_fb_rpi4_init` and before
    `am_audio_rpi4_init`, never concurrently with another mailbox
    message.
  - `main.c` keeps the mask and passes it to every `am_audio_rpi4_init`.
    The audio driver makes no mailbox call, and neither does the producer,
    which the boot check enforces (D8).
  - The driver takes the **lowest usable DMA-Lite channel (7–10)**,
    otherwise the lowest usable full channel (0–6), otherwise the polled
    fallback (D7).
  - **The driver never prints.** A print inside the producer would recurse
    through the UART hook. The driver records its status: the channel, its
    family, `DEBUG.LITE`, the self-test result, and any fallback with its
    reason. `main.c` prints that status.
- **Every segment's CB** (Table 34/35; word 4 zero, reserved on Lite;
  words 6–7 zero). Every TI field is set by name:
  - `INTEN` 0, `WAIT_RESP` 1;
  - `DEST_INC` 0, `DEST_WIDTH` 0 (32-bit), `DEST_DREQ` 1;
  - `SRC_INC` 1, `SRC_WIDTH` 0, `SRC_DREQ` 0;
  - `BURST_LENGTH` 0, `PERMAP` 1, `WAITS` 0;
  - on a Lite channel, `TDMODE`, `DEST_IGNORE`, `SRC_IGNORE` and
    `NO_WIDE_BURSTS` are **reserved** (Table 47: bits 31:26, 11, 7 and 2:1)
    and written 0. On a full channel they are written 0.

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
- **Barriers** (§1.3's rule: a barrier before the first write to a
  peripheral and after the last read). The producer issues a `dsb sy` on
  entry and on exit, because it reads the DMA block and the PWM and runs
  inside UART and mailbox polls.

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
- **The prefill.** At each stage start, the first link out of `H_init` is
  made only once the ring holds `TARGET_FILL` (2,304 samples). That fills
  all seven free segments at once, leaving ≈ 512 samples in the ring, and
  six lie ahead once the first plays. Until then the engine plays
  `H_init`: ≈ 42 ms of held `sample_to_pwm(0)` at each stage start, a
  Platform Output choice (C-AD1, D9).
  - Prefilling to the target makes the controller approach its
    equilibrium from above. From below (`TARGET_FILL` − 256) it would
    still sit under R0447's band 5 s after the prime (the attempt-3
    model).
    - *(Amendment A3, RATIFIED 2026-09-12: the prefill is unchanged, but
      this reason no longer carries the reading. D8.5's band is read on
      the end-of-run step, which the start state does not move; what the
      prefill still buys is D8.4's protection from the first fresh pair,
      and a settle that approaches from above — A3.1, A3.4(f).)*
  - Without it, the queue can grow only at the controller's reach (±2 %).
    The attempt-2 review's model showed *f* = 3 in the first 2 s and
    *f* = 5 up to ≈ 4 s, and Kickstart's Copper phase (≈ 2–7 s after
    reset) lies inside that ramp.
  - With it, *f* ≥ 6 from the first append.
    *(Amendment A2, RATIFIED 2026-09-11: after a call that appends, not before every
    call. The clean
    scale reads `min_fresh_segments` = 5, because the throttle wait
    produces nothing and the fresh count dips each field. A2.2(1) states
    its print budget per stage, from the fresh count at the print.)*
- **What is protected.** Measured from a call that leaves *f* ≥ 6 fresh
  segments queued ahead of the engine, the chain plays at least
  *f* × 4.6175 ms, **27.7 ms of wall time**, before it can reach a hold.
  - It is wall time because the engine drains at the PWM's physical rate.
  - A model step of *c* CCK takes c / (3,546,895 × *v*) wall seconds, *v*
    being the machine's speed inside it. G3-F1 is 19.24 ms at *v* = 1.0
    and 16.7 ms at the RTF-3 floor (*v* = 1.15). The longest core wait
    measured in that phase is 11.2 ms (Context). *(R0458, ADR-0027 A1, shipped 2026-09-11: G3-F1 was
    CC-18's. The 27.7 ms protection stands as D3's design margin.)*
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
    engine has been observed past both it and its hold. Initially every
    slot is unassigned, and so free. Segment state derives from the
    engine's observed position, never from the producer's belief.
  - **An unknown `CONBLK_AD`**, one outside the known set of CBs (for
    example 0 after a stop, or an unexpected alias), is counted as an
    error and triggers the fallback (D7).
- **To append segment *k*:**
  1. **Publish before linking.** Write *k*'s 256 pairs. Write `h_k`
     (*k*'s last pair ×16). Write `C_k`, with `NEXTCONBK` = `H_k`, and
     `H_k`, with `NEXTCONBK` = `H_k` (self). Clean all of them to the PoC,
     then `dsb sy`. Nothing that makes *k* reachable is stored before
     this barrier completes, because a Normal-WB store can reach DRAM by
     eviction ahead of its clean.
  2. **Link in both places the engine may load from.** Write
     `C_tail.NEXTCONBK` = `C_k` and `H_tail.NEXTCONBK` = `C_k`, clean both
     lines, `dsb sy`. For the first append from `H_init` there is no
     `C_tail`, so only `H_init` is linked.
  3. `tail` = *k*; `seq_k` = next.
- **Why every race converges.**
  - If the engine has not yet fetched `C_tail`, it follows `C_k` directly.
  - If it already holds `C_tail` in its registers, whose loaded
    `NEXTCONBK` is `H_tail`, it goes on to `H_tail`, fetched from memory:
    either already re-linked (it plays that lap, then `C_k`), or fetched
    just before the link became visible (it plays that lap, re-fetches,
    then `C_k`).
  - If it is inside `H_tail` (a hold), it finishes the lap it loaded with
    the self-link, re-fetches `H_tail`, and still plays that lap before
    following the new link to `C_k`.
  - **The bound:** from the moment the link is visible in DRAM, the engine
    plays at most the remainder of one hold lap plus one full lap, **≤ 2 ×
    16 pairs ≈ 0.58 ms** of the last delivered pair (R1), per recovery.
    The attempt-2 model's maximum was exactly two laps.
  - A fetch that races the clean reads either the old self-link (one
    more lap) or the new link. Both are well-formed aligned words in one
    64-byte line, and the next lap converges.
- **No segment is ever skipped,** because each append links only from the
  current tail, in `seq` order. Recovery therefore resumes at the
  **oldest** fresh segment by construction.
- **Not used:** no pause, and no `NEXTCONBK` register write (the §4.2.1
  tension in Context). The cost is at most 0.58 ms of R1 hold per
  recovery, and only when the engine was already on the tail or in its
  hold. Such an append is counted (`dma_late_links`, D8).
- **The one silicon premise** is that a self-linked hold is re-fetched from
  memory at every transfer start.
  The attempt-3 model confirmed the bound as exactly two laps, counted from
  the link's visibility in DRAM. It is sourced (Context), and it is the
  point where silicon could surprise. D7's self-test reads it, and D8
  names it as a target VERIFY.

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

  DMA pairs are counted as ring samples, and they differ by `rs_step`.
  - At the measured steady-state step (65,508–65,561) the scale error is
    about 1 sample; at the ±2 % clamp it is at most ≈ 41.
  - Either way it is a quasi-static offset. It shifts the equilibrium,
    changes the loop gain by under 2 %, and cannot oscillate, since
    `rs_step` changes only once per field.
  - (The `DEADBAND` macro and its prose in `am_audio_rpi4.h/.c` are
    residue of R0444's retired drop/duplicate law. No code uses them; D6's
    Gate 3 corrects that prose, in scope.)
- **The read protocol.** The controller reads `CONBLK_AD`, then
  `TXFR_LEN`, then `CONBLK_AD` again, and retries on a change. It computes
  the queued count from its own read, never from the producer's
  bookkeeping, so a segment boundary crossed between two reads cannot add
  a one-field 256-sample spike.
- **Why.** Revision 1's ring-only input carries a one-segment sawtooth
  (256 samples at 4.62 ms). Sampled once per 20 ms field it modulates
  `rs_step` by ≈ 0.25 %, the oscillation ANNEX §A.3 warns of ("an
  undamped fill-level follower oscillates audibly"). The whole queue is
  smooth at the output rate.
- **`TARGET_FILL` re-declared: 2,304 samples** (41.6 ms), the old 2,048
  plus one segment. This is C-AD1.
  - The DMA chain holds 6–7 segments; the ring keeps ≈ one segment of
    slack for whole-segment refills.
  - **Total output latency ≈ 41.6 ms against today's ≈ 37 ms** (the code
    constant 2,048; the FIFO adds at most ≈ 0.6 ms in both, depending on
    the threshold semantics). As an ESTIMATE, the picture itself is
    presented about one field (20 ms) after it is drawn: ADR-0052 D2 flips
    at the field boundary, and the latency annex's display row gives
    "Tight double: +0–20 ms" (`ANNEX_Latency_Budget_Platform_Output.md:62`).
    So sound would trail the picture by roughly 22 ms, against roughly
    17 ms today. *(2026-09-23, ADR-0058 A2 option (b), R0488: for LACED
    content the long field's picture is presented about two fields, ≈ 40
    ms, after it is drawn, so this offset — audio latency minus video
    latency — is ≈ 2 ms for the long field and ≈ 22 ms for the short: an
    asymmetry within each pair, not a uniform change. Disclosed, not
    re-tuned: TARGET_FILL is a queue-depth target set for the progressive
    case the R-PO stages measure; a laced-content A/V offset is a
    Historical Validation observation, owner Platform Output.)* ANNEX
    §A.3
    ("the audio ring buffer's depth **is** the audio latency") and
    Manifest §21.4 ("must avoid introducing timing behavior that changes
    the original machine experience") are honoured by keeping the queue
    shallow and declared.
- **Unchanged:** the resampler (R0447) and the law, `err × 41 / 64`
  (`am_audio_rpi4.c`).

### D7 — The polled path is the disclosed, self-testing fallback

**The arming self-test, in two stages.** Each is a bounded busy-wait on
the generic timer, a HAL-owned wait.
- **Pacing, inside `am_audio_rpi4_init`** after arming on `H_init`: the
  driver must observe at least two distinct `TXFR_LEN` values within 5 ms.
  `H_init`'s lap is 0.29 ms, so 5 ms is about 17 laps: enough to rule out
  a coincidence, short enough to fall back before audio starts.
- **Re-fetch (the silicon premise), inside the producer call that makes
  the first link after the prefill,** once per stage: `CONBLK_AD` must
  leave `H_init` within three laps, 0.87 ms, counted from the completion
  of the link's `dsb sy`. The bound is D4's two-lap maximum plus one lap of
  margin.
- **If either stage fails,** the driver falls back and records the stage
  that failed.

**The fallback sequence** (a failed self-test, a runtime error, a stall,
or an unknown `CONBLK_AD`):
1. `PWM_DMAC.ENAB` = 0;
2. a bounded wait for both `CS.DREQ_STOPS_DMA` = 1 ("paused and not
   transferring data due to the DREQ being inactive", F-AD8) and
   `DEBUG.OUTSTANDING_WRITES` = 0 (Table 49). This closes the race of a
   write granted by a DREQ sampled before `ENAB` fell;
3. `CS.RESET` (bounded), then a `pwm_delay`;
4. `PWM_CTL.CLRF`, with init's `pwm_delay` spacing between PWM register
   writes (the BERR precedent) and `PWM_CTL` written as init writes it;
5. the polled drain, whose held `last` is the producer's last delivered
   pair.

The ordering keeps a word landing after `CLRF` from shifting the channels'
alternation (§8.6 FIF1). **Two writers are never live on `FIF1`.** The
polled drain runs only in polled mode (ADR-0048 D3's rule).

**What a fallback costs,** disclosed: a runtime fallback discards up to
36.9 ms of queued audio. **A fallback is sticky** for the rest of the boot:
later stage inits stay polled, and `main.c` prints the recorded reason at
each stage.

**Runtime detection** happens at every producer call, not only at status
lines:
- `CS.ERROR` set (§4.4 clears `ACTIVE`, so the engine stops);
- **the stall watchdog:**
  - **rule 1:** the engine seen in a hold whose in-memory link is **not**
    self for more than **three laps (0.87 ms), counted from the
    completion of the link's `dsb sy`** (D4's two-lap maximum plus one
    lap of margin for the clean's latency and call sampling).
    *(Amendment A1, RATIFIED 2026-09-11: the origin moves to the first producer call
    that observes the engine in the re-linked hold. Counted from the link,
    the rule false-trips on D4's own recovery paths. The new origin
    absorbs the clean's latency and call sampling, so the third lap gets a
    new purpose: CB-fetch latency, bus contention and timer-read
    reordering (A1.2).)*
  - **rule 2, only while `CONBLK_AD` maps to a segment CB:** `CONBLK_AD`
    and `TXFR_LEN` unchanged across calls spanning more than 2 ms (43 % of
    a segment). In a segment, `TXFR_LEN` falls monotonically, so equality
    means a real stall. In a self-linked hold (`H_init` during the
    prefill, or a tail hold after a run plays out) `TXFR_LEN` cycles
    through 32 values, so two samples could match by chance. There the
    output is already R1's hold, and rule 1 catches a stall as soon as an
    append links the hold, so no coverage is lost.
    *(Amendment A1, RATIFIED 2026-09-11: two corrections to this paragraph.
    (1) Under A1, rule 1 catches such a stall three laps after the first
    sighting of the re-linked hold, not as soon as the append links it.
    (2) "The output is already R1's hold" holds for a starving engine that
    loops in a self-linked hold. It does not hold for a stalled engine: a
    stalled engine writes nothing, so the FIFO empties and the PWM gaps
    (RPTL = 0, alternative (L)).)*

Each is counted (`dma_errors`, `dma_stalls`) and triggers the fallback.

**The polled fallback keeps today's code**, `DRAIN_EVERY` = 32 and
ADR-0046 D5's conservative 144 µs rule. On the DMA path every call site
calls the producer: the wait hooks (mailbox, UART), the throttle wait,
`DRAIN_EVERY`, and the R0438 loop. R0456's clean inside the flip calls the
same hook, which on the DMA path is the producer. When nothing is free, a
call costs one `CONBLK_AD` read, one `TXFR_LEN` read, one `PWM_STA`
sample and one timer read.

> **[Annotated by ADR-0084 (R0546), 2026-10-31, by Francesco's decision "R0546: correzione D9; poi release per il livello 2" (as received, 2026-10-31).]** **One call site leaves this rule: the publication's clean, in the flip-core images with the cut at the field marker.** `am_fb_rpi4_fc_publish_closing` cleans each closing buffer with `fb_clean_lines_nohook` (`am_fb_rpi4.c`, under `AM_CORES_FLIP_CUT`, ADR-0084 D6), which calls no wait hook and therefore no producer. **Every other call site keeps the producer**: `fb_clean_lines` (the init clear and the flip's clean), the mailbox and UART waits, the throttle wait, `DRAIN_EVERY`, `ks_drain`, the governor's wait and the R0438 loop. Every image without the cut, the shipped R0543 image included, is byte for byte what it was (R0546 Gate 3 part C, the OFF identity).
> **The evidence** (R0546, finding B1-HANG, `releases/R0546_Flip_Core/docs/`): with the cut on, core 0 stopped at machine t ≈ 77 s inside the wait hook called from that clean, with no exception and no `FATAL` (D7's watchdog dump, `gate4_finding_b1_hang.md` Addendum 3); the same kernel without the hook in that clean, D9, ran to t = 255 s (Addendum 4); the layout lottery (`gate4_lottery.md`) stopped the unfixed kernel at t = 75 s in every code placement of its U arm that ran, and never stopped the kernel with this change, at eight placements (its X arm). The hook path holds no unbounded loop, no clobbered register, no stack overrun and no re-entrancy (Addendum 4 D2): **the access that never completes is not named.**
> **The audio cost, as measured on *State of the Art***: `fifo_empty_drains` = 0 on D9 (to t = 255 s, `max_drain_gap_us` 14,020, `fill_min` 2,162) and on the eight X boots (to t = 100 s, `max_drain_gap_us` 14,012-14,025, `fill_min` 2,184-2,197). Recorded, not judged.
> **Scope: this one call site, and only with the cut.** Taking the producer out of every framebuffer clean, in every image including the shipped one, with an audio measurement sitting, is the later release his words name ("il livello 2"); the unnamed access is its open residue. This annotation does not decide it.
> **[Annotated by ADR-0084 Amendment A-4 (R0582), RATIFIED by Francesco 2026-12-07 ("a: ratifico (Recommended)"); the late-field rule L1 ("L1: parte appena pulito"); placed 2026-12-07 at R0582's Gate 3.]** (A-4.6 row 20) The call site this note names no longer exists (the publication does not clean); "every wait feeds the FIFO" has no exception from the publication; core 2's clean has no hook (the worker has none; F9 forbids `am_audio_`); level 2 is unaffected. The text above is not removed.

**Re-initialisation** (`am_audio_rpi4_init` runs once per stage, and the
hooks stay installed):
1. `ready` = 0;
2. the fallback sequence's steps 1–4;
3. rewrite the segments, CBs and holds;
4. re-arm on `H_init`, and the pacing self-test (a busy-wait of at most
   5 ms);
5. enter the prefill: the first link waits for the ring threshold (D3),
   and the call that makes it runs the re-fetch self-test.

The producer returns immediately while `!ready`.

### D8 — Instruments, and the pre-declared Gate 4 reading

**Every counter's window** is **[prime, run end]**. It starts after the
stage's **prime** (the stage's first second of Amiga time, R0447's re-arm
point) and ends at the run's end, where **all counters are snapshotted
before any print**, as `final_fill` is. The chain's play-out into its tail
hold after a run, and the printing that follows, lie outside the window.
Windows are reset per stage.
*(Amendment A2, RATIFIED 2026-09-11: on Kickstart the run end is
**declared** at the t = 60 s status, where `run_end()` snapshots every
counter and the D8 lines print once; the stage keeps running afterwards,
outside the window. A2.2(1).)*
The prime is re-armed in all three reading stages: the scale,
R-PO +pacing and Kickstart. Re-arming it in R-PO +pacing is a Gate 3
obligation (the same gap as R0456's N-6).

**Counters on the DMA path:**
- `dma_hold_episodes`: counted when a call finds the engine in `H_tail`
  with `H_tail`'s link still self (a starvation hold), one per episode.
  The prefill's `H_init` at a stage start falls before the prime and is
  not counted.
- `dma_late_links`: appends whose tail was the engine's current CB or its
  hold at that call's `CONBLK_AD` read. These are the recoveries whose R1
  hold can reach 0.58 ms, the ANNEX §A.3 rule "every … underrun is
  counted".
- `min_fresh_segments`: the smallest pre-append count of queued fresh
  segments at a call.
- `max_producer_gap_us`: the wall time between producer calls.
- `fifo_empty_seen` and `fifo_full_seen`: `PWM_STA.EMPT1` and `FULL1` in
  the sample each call takes. `fifo_full_seen` tells the threshold
  semantics apart at no extra cost: a level comparison keeps the FIFO
  near 7 words, a free-space comparison keeps it near full.
- `ring_short`: calls where a free segment existed, fewer than N − 1
  segments were queued, and the ring lacked a segment's worth.
  - *(Amendment A2, RATIFIED 2026-09-11: it is a cadence and depth report
    with **no pass/fail**. It counts calls, not starvation; D8.2 and D8.4
    bind that — A2.2(2).)*
- `rs_step_min` and `rs_step_max` after the prime.
  - *(Amendment A2, RATIFIED 2026-09-11: plus `rs_step_min5`/`max5`, the
    same pair from 250 fields after the prime — A2.2(3).)*
  - *(Amendment A3, RATIFIED 2026-09-12: plus `rs_step_end` (binding),
    `rs_step_mean5`, the signed leads `lead_min5_us`, `lead_end_us` and
    `lead_at_step_min5_us`, the lead-corrected queue `q_dl` with
    `q_dl_min5`/`max5`/`dmax5`, and `window_drops`. They live in the pure
    unit `am_audio_rs_window.c`, which the host test checks — A3.5.)*
- `dma_errors`, `dma_stalls`, `dma_fallbacks`, and the fallback's recorded
  reason.
- `final_fill` (the whole queue), **sampled at the run's end before any
  print**.

**PWM flags.** Read and clear `STA` after the prime. Read it again at the
run's end while the stream still runs: GAPO1, GAPO2, WERR1, RERR1 and
BERR.
*(Amendment A2, RATIFIED 2026-09-11: on Kickstart "the run's end" is the
**declared** one, the t = 60 s status — A2.2(1).)*

**The reading rule**, pre-declared, on the target, for the scale, the
R-PO +pacing stage and Kickstart 1.3's stage:
1. Clean by ear (Francesco).
2. After the prime: `dma_hold_episodes` = 0, `dma_late_links` = 0,
   `fifo_empty_seen` = 0, `dma_errors` = 0 and `dma_stalls` = 0. `STA` at
   the end shows GAPO1 = GAPO2 = WERR1 = RERR1 = BERR = 0.
3. `max_producer_gap_us` < 27,700 through Kickstart's Copper phase.
4. `min_fresh_segments` ≥ 1 after the prime on all three stages. The
   derivation is 6 − 11.2 / 4.6175 = 3.6 at the longest measured wait, and
   1.8 at the *v* = 1.0 bound.
5. The controller settles: `rs_step_min` and `rs_step_max` after the prime
   lie within ±2 % (its reach) on all three stages; `ring_short` does not
   increase after the prime. **On the scale and R-PO +pacing,** they also
   lie inside R0447's band (65,508–65,561) from 5 s after the prime. **On
   Kickstart the band is reported only.** During the Copper phase the
   controller's sampling instant moves with each field's compute time:
   the direction of that effect is certain, and its size is modelled, not
   measured.
   - *(Amendment A2, RATIFIED 2026-09-11: `ring_short`'s clause is
     **retired** — it counted calls, not starvation, and was structurally
     unmeetable (A2.2(2)). The ±2 % clause is **replaced** by a clamp
     criterion: from 5 s after the prime the step never reaches 64,225 or
     66,847, read on the new `rs_step_min5`/`max5` pair (A2.2(3)).)*
   - *(Amendment A3, RATIFIED 2026-09-12: the **band clause is
     replaced**. The window's extremes measure the host's per-field lead
     jitter (35.5 step units per ms) and the tail of D6's settle, and
     R0447's band contains neither — it is four end-of-run samples. What
     binds now is **`rs_step_end`, the last field's step, inside
     65,508–65,561 inclusive**, read together with D8.2; the from-5 s pair
     and A3's new instruments are **reported**. A heard pitch wobble takes
     this item's disposition (below). A3.2.)*
6. **R-PO.** The bar is the one Francesco fixed on 2026-09-11 for R0456,
   **capacity ≥ 115** (ADR-0052 A1.3 and A1.7(1), which names this D8.6).
   The overhead is reported, not binding.
   - **Binding validity:** `none` flat within ±1, `throttled` = 0x0, and
     the workload identical (every `[run]` line reads
     `steps=26885971 cck=134784170`, as boot 2 printed).
   - **The informational comparison** with R0449 boot 2 (`none` 137 ×4,
     `+lut+audio` 128, capacity 127) is made only if `none` ≥ 136. Below
     that it is void, and the absolute bar alone decides.
   - The ±1 is the controls' flatness, not a tolerance on the bar.
7. Left and right: R0438's tone on the left, and the scale on its
   documented side.
8. The Kickstart reading runs on R0449's stage (branch
   `release/r0449-kickstart-cold-start`, or `main` once R0449 merges).
9. **The re-fetch VERIFY:** the self-test's recorded result, printed by
   `main.c`, shows both stages passed.
10. **R-AD3's VERIFY** (the FIFO depth), run at a stage end: with the FIFO
    full (`FULL1`), set `ENAB` = 0 and time until `EMPT1` sets. Expect
    ≈ 577 µs for 64 words.

**Dispositions:**
- Failing items 2–6 or 9 sends the release back, and the DMA path does
  not ship (ADR-0048 D5's branch). The polled path stays as today.
- Failing item 1 (by ear) or item 7 (sides) is a defect to find before
  any freeze.
  - *(Amendment A3, RATIFIED 2026-09-12: one exception. A **pitch
    wobble** heard on the scale or on R-PO's paced run takes item 5's
    disposition — the release goes back and the DMA path does not ship —
    because A3 removes the only measured guard on sub-clamp modulation and
    the ear becomes it. Clicks and gaps stay in this class, with D8.2
    binding them; Kickstart's D8.1, on a silent Paula, stays here too.
    A3.2(4).)*
- Item 8 is a precondition, not a reading.

**Boot-image check clauses:** no `uart0_` call and no mailbox call in the
producer, in `am_audio_rpi4.c` **and** in `am_pwm_dma_rpi4.c`. That
`H_init` is self-linked at arming is a host-unit assertion; a static image
check cannot see it.

### D9 — Conventions, residuals, and Francesco's decisions

**Conventions:**
- **C-AD1** (Platform Output):
  - 8 × 256 pairs;
  - the protected interval of 27.7 ms;
  - `TARGET_FILL` 2,304 on the whole queue (≈ 41.6 ms total latency);
  - 16-pair holds;
  - the prefill, ≈ 37 ms of held `sample_to_pwm(0)` at each stage start;
  - the recovery bound, ≤ 0.58 ms of R1 hold.

  Trigger: `max_producer_gap_us` above 20 ms on any paced run, or
  Francesco's report of perceptible audio latency. Owner: the next
  Platform Output audio release.

**Residuals, each with an owner and a trigger:**
- **The re-fetch premise** (D4). Owner: R0454. Trigger: R0454's Gate 4
  session. Its reading is D8.9. Its register row is written now, and
  stays until that session discharges it.
- **R-AD3**, the FIFO depth: resolved to 64 words, pending a direct
  VERIFY (D8.10's procedure). Owner: R0454. Trigger: R0454's Gate 4
  session, the same sitting as D8.9.
- **The DREQ/PANIC threshold semantics** (§8.6 is silent). Owner: R0454.
  Trigger: its Gate 4 session, read by `fifo_full_seen`, or
  `fifo_empty_seen` > 0 on any DMA run.
- **Alternative (K)**, `PANIC_PRIORITY`. Owner: Platform Output. Trigger:
  `fifo_empty_seen` > 0 on any DMA run.
- **Waits longer than D3's interval.** They sound as R1's hold and are
  counted. Owner: Platform Output. Trigger: `dma_hold_episodes` or
  `dma_late_links` > 0 after the prime on any paced run, or
  `max_producer_gap_us` > 23 ms.
- **The polled fallback's 144 µs rule** (conservative). Owner: Platform
  Output. Trigger: any fallback observed on the target.
- **The last partial segment of a run** (fewer than 256 samples, never
  played). Harmless. Owner: R0454, recorded at Gate 5. Trigger: a stage
  whose last 5 ms of audio matters.
- **The audio row in `ANNEX_Latency_Budget_Platform_Output.md`** (ANNEX
  §A.3: "buffer depth is a declared figure in the latency budget's
  per-stage table"). The annex has no audio row; that debt predates
  ADR-0052. Owner: Francesco, whose annex it is. Trigger: the next
  revision of the annex, or this ADR's ratification.
- **The FIFO-depth blast radius.** The 16-word / 144 µs statement
  survives as fact in `guest.c`, `main.c`, `am_audio_rpi4.h` and
  `am_fb_rpi4.h`: Gate 3 corrects them, all four being in its file list.
  It also survives in `CUSTOM_CHIPSET_MILESTONE_STATE.md`, closed
  history, which is left unedited with this stated reason.

**Francesco's decisions at ratification:**
1. **The ADR-0052 D3 amendment** (D6): `TARGET_FILL` 2,304 on the whole
   queue, ≈ 41.6 ms. Under §28.3 it is carried in R0454 as inseparable
   from its objective.
2. **The recovery cost:** at most 0.58 ms of R1 hold per recovery, in
   exchange for no pause and no register write (D4).
3. **The prefill** (D3): ≈ 42 ms of held mid-level silence at each stage
   start (to `TARGET_FILL`), in exchange for full protection from the
   first fresh pair. Recommended.
   - The alternatives: prefilling to `TARGET_FILL` − 256 (≈ 37 ms, whose
     controller approach sits under R0447's band at the check
     *[Amendment A3, RATIFIED 2026-09-12: "at the check" is now the
     end-of-run step, which the start state does not move; the prefill's
     reason is D8.4's protection]*), or no
     prefill at all (a disclosed ramp of about 4 s with reduced protection,
     overlapping Kickstart's Copper phase).
   - Kickstart's `rs_step` band is reported only (D8.5).
4. **C-AD1's geometry.**
5. **R-AD3** resolved to 64 words pending the VERIFY, with 144 µs kept as
   a conservative fallback rule.

## Alternatives considered

- **(A) Keep polling, and drain on push** from the audio sink's per-tap
  callback inside the model's bus loop (the alternative named in the
  register's G3-F1 row). *(R0458, ADR-0027 A1, shipped 2026-09-11: G3-F1 was CC-18's; the
  rejection's other grounds stand.)*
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
  latency one-for-one. *(R0458, ADR-0027 A1, shipped 2026-09-11: G3-F1 was CC-18's; the
  chain's depth is kept as D3's margin.)*
- **(K) Raise `PANIC_PRIORITY` above `PRIORITY`,** so that PANIC has an
  effect. Deferred with a trigger (D9). R0440's verified configuration
  kept 0.
- **(L) The PWM's own repeat-last (`RPTL`).** Excluded by the datasheet:
  "sharing channels must have their RPTL i bit set to zero" (§8.6). With
  RPTL = 0, "Transmission interrupts when FIFO is empty". That is why
  every FIFO starvation is audible today. R0449's session heard sounds in
  Kickstart's Copper phase
  (`releases/R0449_Kickstart_Cold_Start/docs/gate4_target_boot3.md`,
  "Francesco's answer"). The attribution to FIFO starvation rests on
  their timing ("after the scale and before the Kickstart screen") and on
  boot 1's counters in that phase.

## Consequences

- **Core cost.** On the DMA path the FIFO pushes go. A call costs four
  reads when nothing is free (D7), and real work happens once per segment
  (4.6 ms). Gate 4 measures the net effect (D8.6).
- **Integration** follows R0449 and R0456. R0456 also touches
  `am_fb_rpi4.c` (the flip and the init) and ADR-0052 (A1), so R0454's
  Gate 3 rebases on R0456's merge. D8.6's validity rule covers the image
  difference.
- **Latency** ≈ 41.6 ms, declared (C-AD1).
- **Code.**
  - `src/hal/rpi4/am_pwm_dma_rpi4.c/.h`: new, the channel, the chain and
    the holds.
  - `am_audio_rpi4.c/.h`: the producer, the whole-queue observable, the
    counters and the fallback.
  - `am_fb_rpi4.c/.h`: `am_fb_rpi4_query_dma_mask`.
  - `main.c`: the mask query, the prints of the driver's recorded status,
    and the prime re-armed in R-PO +pacing. `guest.c`: the prints and the
    FIFO-depth correction.
  - The stale `DEADBAND` prose in `am_audio_rpi4.h/.c`, corrected (D6).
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

  More cases: the start-up and the prefill; a refill batch longer than one
  lap; N = 2 wrap-around, with a reachability assertion on every store; a
  runtime error and a stall; an unknown `CONBLK_AD`. The simulated memory
  makes a store engine-visible only at its clean or at an earlier random
  eviction.

  It asserts that every fresh segment plays exactly once and in order;
  D5's invariant; and D4's 0.58 ms bound.
- **Target:** Francesco's validation on D8's reading.

## Future implications

- The same chain-with-holds pattern serves a future PCM/I²S output, at a
  different DREQ.
- Multicore could move the producer without touching D1–D5.
- R-AD3's direct VERIFY is a one-line addition to any session.

---

## Amendment A1 (R0454, RATIFIED 2026-09-11, revision 2) — the stall watchdog's rule 1 is timed from the first sighting of the re-linked hold

**Status:** **RATIFIED by Francesco in writing, 2026-09-11 ("Ratifico e
aspetto le nuove versioni per Pi"), revision 2** (R0454 Gate 3 finding
F2), and **target-validated**: across the 2026-09-12 boots not one
`fallback=stall-rule-1-hold` line appeared, so the false trip this
amendment exists to prevent did not occur. Its three Gate 2 passes are
in `releases/R0454_Audio_DMA_Delivery/docs/adr_history.md`.
- **The procedure** follows the R0446 precedent: ADR-0054 D3 Amendment A1,
  raised at that release's Gate 4 under D5's failure branch, for amending a
  ratified ADR inside its own open release. The steps are a blind Gate 2,
  Francesco's ratification, then a Gate 3 addendum. Until ratification the
  code keeps the ratified form (Manifest §11.1).

**Release (§28.3).**
- A1 changes a specification and requires new acceptance tests.
- It stays in R0454 because the mechanism it corrects is R0454's own: it is
  unfrozen and not validated on the target. No validated behaviour changes.

**Evidence.**
- On branch `release/r0454-audio-dma-delivery` at `2ff51412` only, not on
  `main`:
  - `releases/R0454_Audio_DMA_Delivery/docs/gate3_notes.md` F2;
  - the host unit `releases/R0454_Audio_DMA_Delivery/tests/host/test_pwm_dma_chain.c`.
- On `main`: the Gate 2 attempt 1 review's reproduction, its Appendices A
  and B (`releases/R0454_Audio_DMA_Delivery/docs/gate2_review_a1_attempt1.md`).

**Amends D7:**
- rule 1 of the stall watchdog;
- the rule-2 paragraph's sentence "rule 1 catches a stall as soon as an
  append links the hold", which A1 makes false. Its other sentence, "the
  output is already R1's hold", was already wrong for a stalled engine (not
  a starving one), and is corrected in the same annotation.

Both are annotated in place. The rest of D7 is unchanged (rule 2, the
self-test, the fallback sequence), and so is D4's bound.

### A1.1 — The conflict

- **D7's rule 1, as ratified:** it trips when the engine is seen in a hold
  whose in-memory link is not self "for more than three laps (0.87 ms),
  counted from the completion of the link's `dsb sy`".
- **D4's bound:** at most two laps **in the hold** after the link is
  visible.
- **A later entry is legitimate.** The engine may **enter** an already
  re-linked tail hold well after the link: after the remainder of
  `C_tail`, up to one segment (4.6 ms) later. It then plays one lap there,
  which is D4's own second bullet.
- **Two paths.** Counted from the link, such an entry exceeds three laps on
  two paths, both reproduced in the host unit and again by the review:
  1. a late link made while the engine is inside `C_tail` (18 trips in
     T5);
  2. at queue depth 1, the engine crossing from `C_{tail−1}` into `C_tail`
     between the call's `CONBLK_AD` read and the link's visibility. This
     one is **not** a late link by D8's definition. T5c reproduces it
     deterministically: a trip 128 words (1.15 ms) after the link, with
     D8's counters clean.
- **The consequence.** A trip counts as a stall, and the fallback is
  sticky (D7). One such trip would fail D8.2 and turn the rest of the boot
  polled. The only visible sign would be the recorded reason in the log.

### A1.2 — The decision

**Rule 1 becomes:** the engine seen in a hold whose in-memory link is not
self for more than three laps, **counted from the first producer call that
observes the engine in that hold after the link.** That call records the
time after its `CONBLK_AD` read, in program order. The sighting call itself
does not judge.

**The bound: two laps after the first sighting.** A healthy engine leaves a
re-linked hold within two laps of the first sighting (the review, §2.2).
- If it was in the hold, or had just fetched it, when the link became
  visible, it leaves within two laps of visibility (D4). The sighting is
  after visibility.
- If it entered later, it leaves within one lap of its entry. The sighting
  is at or after the entry.

**The margin: the third lap (288.6 µs).** The new origin is an
observation of the engine itself, so it already absorbs the clean's latency
and call sampling. The lap now covers three things:
- the engine's CB-fetch latency;
- a lap slowed by bus contention;
- any hardware reordering of the timer read against the earlier Device
  load. No stored source establishes that a `CNTPCT_EL0` read is ordered
  after an earlier Device load in hardware, and the safety does not depend
  on it: the skew is at most the loads in flight, orders of magnitude below
  one lap. F1's fix to the self-tests stands on the same footing.

**The premises the safety rests on,** each one edit from a false trip (the
review's mutants Mb and Mc show this):
- **P1:** D4's bound, ratified.
- **P2:** within a producer call the watchdog runs before the appends, so
  the sighting belongs to a call strictly after the link's call.
- **P3:** `seen[h]` is reset exactly where `linked[h]` rises, the only
  place it does. A slot is freed only once the engine has been observed
  past it (D4's free rule). So a sighting always belongs to the current
  generation of the hold.
- **P4:** the timer is monotonic and the producer is not re-entrant (no
  hook, UART or mailbox call inside it), so `now` − `t_seen` cannot wrap.

**The corollary: A1 only removes trips.** Because `t_seen` ≥ `t_link`, on
the same engine trajectory every trip the amended rule makes is also a trip
the ratified rule makes, at the same call.

**What it costs.**
- **When stalls are detected:** at the first call more than three laps
  after the first sighting. The first sighting is at most one call interval
  after the later of the link and the engine's entry. So the worst case is
  **three laps plus two call intervals, from the later of the link and the
  entry.**
  - Engine already in the hold at the link: at most one call interval later
    than the ratified rule.
  - Late-entry path: up to one segment plus one call interval later. The
    review measured 611 words
    (5.5 ms) from the link to the trip, with calls every 8 words.
  - Detection is never lost.
- **The bound on the call interval** is `max_producer_gap_us` (D8.3's bar
  is 27.7 ms).
- **What the delay sounds like:**
  - a frozen engine: the FIFO empties and the PWM gaps (RPTL = 0,
    alternative (L));
  - an engine that does not re-fetch: R1's hold.

  Either way the fallback follows, and it discards up to 36.9 ms of queued
  audio anyway (D7).
- **One extra timer read and two stores** (`seen`, `t_seen`) on the first
  sighting of a re-linked hold only, and one store per append (the reset of
  `seen`). In steady state no hold is entered, so the new watchdog branch
  never runs.

**Unaffected: the re-fetch self-test** (D7 stage 2).
- `H_init` is the hold the engine occupies at the link, so "from the
  `dsb`" is exact there.
- Its busy-wait tests the position before the time.
- Once it passes, the engine never returns to `H_init`.

### A1.3 — Evidence and acceptance

**The scratch evidence.**
- **The shipped unit against the amended logic:** 1,163 checks, **1
  failure**. The failure is T8(b), whose window is timed from `t_link`: the
  rule tripped 109 words after the link, which is 8 words to the sighting
  and then 101 words, three laps plus one call. Everything else passes, with 0 rule-1 trips:
  - T5: all 243 runs complete, 6,232,150 fresh pairs, where the ratified
    rule truncated 18 runs;
  - T5c: the engine plays `C_6`, one lap of `H_6`, then `C_7`;
  - T11: all 30 re-init runs.
- **The review's variant** (the classifier set to "no trip is ever
  acceptable", T8(b) re-based, and cases A1-a to A1-d added): 2,955 checks,
  0 failures.
  - 522 randomised runs, 99 of them with a live re-init: 0 rule-1 trips.
  - The largest value judged while the engine was still in the hold: 61
    words, against the 96-word threshold.

**The Gate 3 addendum's scope.**
1. The diff in `gate3_notes.md` F2: two struct fields, one reset, and four
   lines in the watchdog.
2. The stale origin comments in `am_pwm_dma_rpi4.c` rewritten: the line
   "the completion of that dsb is watchdog rule 1's origin" and the
   watchdog's rule-1 comment.
3. Comments on the two new fields in `am_pwm_dma_rpi4.h`.
4. `am_pwm_dma_chain_bind` initialises `seen[]` and `t_seen[]`, as it does
   every sibling field.
5. The unit's "known conflict" classification becomes an assertion of
   **zero** rule-1 trips on every healthy schedule.
6. **T8(b)** re-based on `t_seen`: the trip comes more than 96 words after
   the sighting, and at most 96 words plus one call's slack.
7. **A late-entry stall case** (the review's A1-a): gaps of 0, 8, 97, 500
   and 4,000 words before the first sighting. Each gives `STALL_HOLD`, with
   the sighting-to-trip time in (96, 104] words.
8. **A later hold that is not re-fetched** (the review's A1-b): the
   self-test passes on `H_init`, then the re-link of a later hold is not
   fetched. It must give `STALL_HOLD`.
9. **The mutation set:**
   - re-anchor M7, whose anchor is the ratified rule's line;
   - add the review's Ma (`t_seen` read before the position), Mb (`seen`
     not reset at the link), Mc (the sighting call judges) and Md (the
     threshold at two laps);
   - the ratified origin must fail the zero-trip assertion.
10. T11's S ≤ 16 restriction lifted, since its only reason was the known
    conflict.

**The target reading** is D8's, unchanged.
- **A `fallback=stall-rule-1-hold` line cannot tell this conflict from a
  genuine stall in a re-linked hold.** Both print the same reason.
- **The rule for images built before A1** (the prepared session's boots 3
  and 4), pre-declared: a rule-1 fallback **voids that boot's DMA
  reading**. It is neither a pass nor excused as F2. The reading is
  re-taken on an A1 build.
- **What carries over from a clean pre-A1 reading to the A1 build:**
  - **D8.1–5, 7, 9 and 10.** By the corollary, a run the ratified rule did
    not trip is a run the amended rule would not trip. The only other
    differences are one timer read and two stores on a first sighting, and
    one store per append.
  - **D8.6 (R-PO capacity)** is a property of the image measured. The Gate
    5 image inherits it only if it differs from the measured image by A1's
    diff (in steady state one store per append; the new watchdog branch
    never runs) and by integration edits outside the paced
    path. R0454's Gate 5 record must show that diff. Otherwise D8.6 is
    re-read.

### A1.4 — Alternatives

- **(a) Keep the ratified rule.** Rejected: a latent sticky fallback in
  normal use (path 2).
- **(b) Widen rule 1 to one segment plus three laps (≈ 5.5 ms), counted
  from the link.**
  - **Its merits:** it is safe on both paths and adds no state. Its worst
    case is fixed from the link (≈ 5.5 ms plus one call interval),
    independent of when the engine enters the hold.
  - **Why A1.2 is chosen instead:** A1.2 carries no geometry constant,
    which (b) would have to track through any change to C-AD1.
  - **Detection time compared:** both rules wait up to one call interval
    after their threshold.
    - If the engine is already in the hold at the link, or enters it soon
      after, A1.2 detects up to one segment sooner.
    - If the engine enters about one segment after the link (a late link
      near the start of `C_tail`, or A1.1's path 2), the two are
      comparable, and (b) can be one call interval sooner.
- **(c) Drop rule 1 and rely on rule 2.** Rejected: rule 2 applies only
  inside a segment (N-2), so a stall in a re-linked hold would go
  undetected.

---

## Amendment A2 (R0454, RATIFIED 2026-09-11, revision 4) — D8 read as ratified on the Kickstart stage: a declared run end, in-run prints inside a derived budget, the band read from 5 s

**Status:** **RATIFIED by Francesco in writing, 2026-09-11
("ratifico"), revision 4, with R-a (A2.6)**, and **target-validated on
2026-09-12**: the declared run end it introduced is what made the
Kickstart stage's D8 block readable at all, and every counter in it
passed. It comes from R0454's Gate 4 target reading (boots 3 and 4,
Francesco, 2026-09-11;
`releases/R0454_Audio_DMA_Delivery/docs/gate4_target_boot3.md` and
`gate4_target_boot4.md`). Its four Gate 2 passes — one of which
reproduced a real defect on the shipped chain code and supplied the
repair — are in the same folder's `adr_history.md`.

It is carried in R0454 under §28.3 for the same reason as A1: the
instrument it corrects is R0454's own, unfrozen and not yet validated.
Until ratification the code keeps D8 as ratified (Manifest §11.1).

**Amends** (each annotated in place at Gate 3):
- D8's window paragraph: the Kickstart stage's run end is **declared**. The
  window rule itself is unchanged.
- D8's PWM-flags paragraph: on Kickstart, "the run's end" is that declared
  end.
- D8's counter list: `ring_short`'s description; the new `rs_step_min5`
  and `rs_step_max5`.
- The reading rule:
  - item 5: the `ring_short` clause retired, the ±2 % clause replaced;
  - D8.3 and D8.4 as read on Kickstart: the image's composition,
    A2.3.
- D9's residual "Waits longer than D3's interval": its trigger fired;
  A2.5 gives the disposition.
- D3's "*f* ≥ 6 from the first append." The clean scale reads
  `min_fresh_segments` = 5: in the throttle wait nothing is produced, so
  the fresh count dips each field (A2.2(1)).

Not amended:
- A1.3's inheritance rule stands. D8.6 is simply re-read on the A2 R-PO
  image, the configuration that ships (A2.3).
- R0449's acceptance 7 is untouched. Its text and its status figures stay
  as pre-declared at Gate 1 and amended on 2026-09-11 before any reading
  (`246fe66c`).

### A2.1 — The three conflicts, measured

**G4T-A1 — the Kickstart stage prints inside its own D8 window, for
longer than the queue.**
- **The window.** D8's window is [prime, run end]. The Kickstart stage
  never ends, so the Gate 3 integration snapshots at every 5 s status and
  lets the counters run on from the prime.
- **The print.** Each status prints 739 characters, 745 on the wire (CR per
  LF): **64.7 ms** at 115,200 baud, synchronously, plus one mailbox
  round-trip for the health query. The block is the status line, three D8
  lines and the delivery line.
- **The starvation.** The machine does not step during a print, so the
  ring gets no new pairs. The queue holds 32–41 ms (the whole-queue fill
  at the snapshots, 1,791–2,264 pairs). The chain therefore runs dry for
  the last 24–32 ms of each print.
- **Boot 3's counters** at the t = 5, 10, 15 and 20 s lines:
  - `dma_hold_episodes` 0, 1, 2, 3 and `dma_late_links` 0, 1, 4, 7: one
    episode per preceding print.
  - `min_fresh_segments` 3, then 0.
  - The t = 5 s window's own longest wait (10,189 µs) predicts 3 or more
    (6 − 10.19 / 4.6175 = 3.8; the ratified derivation gives 3.6 at
    11.2 ms). The t = 5 s snapshot precedes the first status print, and
    it is clean.
- **The polled image** (R0456 boot 1) prints about 190 characters per
  status, about 16.5 ms, which is less than its queue. Its counter rose
  142 → 214 within [5, 10] s, which is G3-F1, and is flat from t = 10 s.
- **The review's check.** Attempt 1 reproduced the mechanism on the
  shipped chain code (its Appendix A). A print longer than the queue gives
  one hold and a `min_fresh` of 0. A print well inside the queue leaves the
  window clean.

**G4T-A2 — D8.5's `ring_short` clause cannot be met by a correct run.**
- **What the counter counts:** producer **calls** that found a free slot,
  fewer than N − 1 segments queued, and a ring short of a segment. On a
  paced stage that is the ordinary refill interval.
- **Measured:** 4,907,546 and 4,981,949 (the scale), and 38,808 (R-PO
  +pacing).
- **Why the stages differ.** The raw counts differ by about 126 to 1, and
  the counts per second of window by about 520 to 1. The counter counts
  calls, and call density in the throttle wait differs between the
  stages. So may the queue's operating point: that the R-PO paced run
  starts over-full after the capacity run is a hypothesis (G4T-A3).
- It is not a measure of the ring falling behind, and "does not increase
  after the prime" is unattainable.

**G4T-A3 — D8.5's band clause cannot be read, and its ±2 % clause is
vacuous.**
- **The band clause.** R0447's band (65,508–65,561) is read "from 5 s
  after the prime". The instrument prints only the since-prime minimum and
  maximum, first 5 s included: 65,442–65,754 on the scale, 65,418–66,847
  on R-PO.
- **The ±2 % clause.** "Within ±2 % (its reach)" is the controller's clamp
  (`AM_AUDIO_RPI4_RS_STEP_MAX_DEV` = 1,311 = 2.0004 %), so it can only be
  met.
- **The R-PO since-prime maximum sits at the upper clamp, 66,847.** One
  identifiable cause, a hypothesis and not evidence: the ring is not reset
  between the capacity run and the paced run (the R-PO stage at
  `c67917b8`, `main.c` ~1674–1682), and the paced line reads
  `ring_dropped=280`.

### A2.2 — The decisions

**(1) Kickstart: a declared run end, with in-run prints inside a
derived budget (the review's R-a).**
- **The run end is the t = 60 s status.** That is R0449 acceptance 5's
  extent.
  - At that instant `run_end()` snapshots every D8 counter. The window is
    [prime, t = 60 s], exactly as D8 ratifies, including the Copper phase.
  - The D8 lines and the delivery line then print **once**.
  - The stage keeps running and presenting afterwards. Its later prints
    fall outside the window, as the scale's and R-PO's do.
  - **After t = 60 s** the D8 block (about 555 characters or more, ≥ 48 ms,
    since the A2 lines gain `rs_step_min5`/`max5`) starves
    the chain outside the window. That produces an R1 hold, silent on
    Kickstart. R0449's later status lines cannot see it, because a
    starvation hold keeps the FIFO fed (boot 3: 3 holds with
    `fifo_empty_seen` = 0).
- **In-run prints must fit a budget:** P + W ≤ (f₀ − 1) × 4.6175 ms.
  - **f₀ is the fresh count at the print's start.** From f₀ fresh segments
    ahead, the chain stays at ≥ 1 through a stall of P + W. This is D8.4's
    own derivation, rearranged, and the attempt-2 review confirmed it at
    the boundary on the unit's engine: from f₀ = 6, 5 × S − 8 pairs is
    clean and 5 × S + 8 is a late link. f₀ = 6 corresponds to a whole
    queue of ≥ 1,791 pairs at that instant.
  - **P is the print's duration:** characters × 10 bits / 115,200, CR
    included.
    - This is conservative: the UART's 32-entry transmit FIFO (BCM2711
      §11.1, "Separate 32x8 transmit … FIFO") lets the machine resume
      before the last 32 characters leave, up to 2.8 ms earlier.
    - The health query's mailbox round-trip is added as an **assumption**,
      ≤ 1.85 ms. That figure is the flip's worst drain gap in R0447 boot
      10, not a measured health-query time.
  - **W** is the longest producer wait of the model the image carries.
- **The premise, on Kickstart.** `run_end()` snapshots before the status
  line prints, so each snapshot is a print-start instant. Boot 3's four
  whole-queue snapshots read **1,791, 2,264, 2,191 and 2,262 pairs**. The
  status lands 0.4 field later each time, so a 60 s run samples every
  phase.
  - **f₀ ≥ 6 at all four.**
    - 1,791 = 6 × S + 255, with the ring stranded below S.
    - The protection is (whole queue − 511) / 55,441.5 pairs per second,
      where 511 is those 255 plus the one segment D8.4 keeps.
  - The first snapshot sits at the floor: 23.1 ms of protection, a margin
    of about **4.7 ms**.
  - The other three give ≥ 30.3 ms, a margin of about **11.9 ms**.
- **Not every stage meets the premise.** The clean scale reads
  `min_fresh_segments` = 5, because the throttle wait produces nothing and
  the count dips each field. From 5 the budget is 18.5 ms, and the status
  line's P + W ≈ 18.4 ms sits on it with no usable margin (inside one
  call's slack). The budget is therefore stated per stage, through f₀.
- **What is printed in-run:**
  - R0449's status line: about 190 characters on the wire, **16.5 ms**;
  - the LED transition lines: 60–61 characters, 5.3 ms each. Boot 3 has two
    back to back at frame 16, about 10.4 ms together, within budget;
  - nothing else. The per-status D8 lines and per-status delivery line are
    removed.
- **The margin.**
  - With the status line, P ≈ 16.5 + 1.85 = 18.4 ms.
  - W, under R0458's Copper halt, is the steady-state producer gap: 41–85
    µs on the scale and R-PO, and a longest host step of 248 CCK.
  - From boot 3's snapshots, the margin is about **4.7 ms** at the first
    snapshot (the floor, f₀ = 6) and about **11.9 ms** at the other three.
  - The attempt-2 host model found the line clean at every field phase for
    machine speeds up to 3× real time.
- **The error-class evidence** (the review's C-1) is observed over the
  whole run, since nothing is re-armed:
  - `dma_errors`, `dma_stalls`, `dma_fallbacks` and `fifo_empty_seen` are
    cumulative from the prime;
  - `STA` is read at the run end;
  - D8.2 also reads `path=dma` and `fallback=none` on the run-end delivery
    line.
- **R0449's status line keeps its meaning,** cumulative from the stage
  prime, so acceptance 7 is read exactly as pre-declared.

**(2) `ring_short`: the D8.5 clause is retired as a pass/fail item. The
counter is kept unchanged and reported.**
- It is described as what it is: calls in the refill interval, a cadence
  and depth report with no pass/fail.
- The binding starvation criteria remain D8.2 (holds 0, late links 0) and
  D8.4 (`min_fresh_segments` ≥ 1). Each binds the audible consequence.
- This corrects a structurally unmeetable criterion before a re-read. It
  is not an excuse of boots 3–4, whose D8.5 stays "not passed".

**(3) `rs_step` from 5 s after the prime, and a clamp criterion in place
of the vacuous one.**
- **What is recorded:** `rs_step_min5` and `rs_step_max5`, from **250
  fields** after the prime. That is Amiga time, the prime's own clock, and
  it is counted in the per-field controller, so no timer read is added.
  They and their field count are reset by the prime and by
  `am_audio_rpi4_reset_counters`, and an empty pair prints `none`.
- **D8.5's band** is read on the from-5 s pair, on the scale and R-PO
  (the ratified clause, now readable).
  - *(Amendment A3, RATIFIED 2026-09-12: superseded. The band is read on
    `rs_step_end`, and the from-5 s pair is reported — A3.2(1). A2's clamp
    criterion below is unchanged.)*
- **On Kickstart the band stays report-only,** as ratified, but on a new
  ground: D8.5's Copper-phase reason no longer applies under R0458.
  - R0447 measured its band on the scale alone.
  - D8.5 extended it to R-PO by pre-declaration.
  - A2 makes no such declaration for Kickstart. Kickstart's first reading
    under R0458 could found one, as a later pre-declaration.
- **The ±2 % clause is replaced by a new pre-declared criterion,** which
  replaces a vacuous one: from 5 s after the prime, the step is never at a
  clamp, **64,225** or **66,847**. It binds on the scale and R-PO. On
  Kickstart it is reported only, as the band is. An empty pair on a
  binding stage fails.

### A2.3 — Composition, acceptance, the Gate 3 addendum, the re-read

**Composition, decided.** ADR-0027 A1 (R0458, the Copper halts on a
refused MOVE) was RATIFIED by Francesco on 2026-09-11 (`dd91174d`).
- **What the images carry.** The A2 images are built on the merged tree
  R0449 → R0456 → R0458 → R0454 (A1 + A2). The R0458 code is its Gate 3
  commit `3a1d9a7a` on `release/r0458-copper-halt`, host `verify` green.
  **If that code is not ready when the images are built, the images
  wait.** No image is built without it.
- **What the Kickstart boot then reads.** It has no G3-F1 waits, so D8.3
  and D8.4 on Kickstart are read as they print.
- **The G3-F1 evidence.** The delivery's tolerance of G3-F1-length waits
  rests on boot 3's first window, [prime, t = 5 s]: `min_fresh` 3 at a
  10.2 ms wait, 0 holds, 0 late links, 0 errors. That window is before any
  status print, so G4T-A1 does not affect it, and it stands as evidence.
  It is no longer a requirement of the configuration that ships.

**The Gate 3 scope:**
- In the Kickstart integration (`guest.c` and `main.c`, the R0449 stage):
  - `run_end()` only at the t = 60 s status;
  - the D8 lines and the delivery line printed once after it;
  - the per-status D8 and delivery lines removed.
- `am_audio_rpi4.c`: `rs_step_min5`/`max5`, counted in fields from the
  prime.
- `main.c`: `print_d8_line` prints them, `none` when empty.
- **Two host cases on the unit's engine** (attempt 1's B-1 requirement,
  in attempt 2's corrected form):
  1. **From the premise's boundary state:** 6 fresh segments ahead, the
     current segment within one call of its end, and the ring holding
     less than S. A stall of 5 × S less one call's slack stays clean
     (holds 0, late links 0, `min_fresh` ≥ 1). A stall of 5 × S plus
     one call's slack gives a late link.
  2. **A stall longer than the whole queue at its start** (chain plus ring)
     gives a hold.

  Both are expressed in pairs, because the unit's engine runs on its own
  time scale.
- The integration diff committed under
  `releases/R0454_Audio_DMA_Delivery/docs/`, so that the images' source is
  recorded (the review's m-7).
- `verify`, the cross builds and the boot-image check green.

**The re-read, one sitting:**
- `kernel8-r0454a2-ks.img`, with a capture through the t = 60 s D8 lines;
- `kernel8-r0454a2-rpo.img`;
- D8.7 (the sides, by ear) on the same run sheet.

**Every D8 item the A2 images print is read on them, D8.6 included. There
is no selective carry-over (the review's C-6 and m-6).** A failure there
is a failure. This re-read is the pre-declared rule, and no further
exception is admitted on it.

### A2.4 — Alternatives

- **(R-b) Re-prime 1 s of Amiga time after each status's prints.** It
  works, but leaves 1 s in every 5 unobserved, including part of the
  Copper phase. It also changes the meaning of R0449's status figures. Not
  chosen.
- **(a) Revision 1's re-arm at the end of each status's prints.** Rejected
  on attempt 1's evidence: the window opens inside the print's own
  starvation hold (B-1).
- **(b) Enlarge the queue past a print.** Rejected: it adds latency to
  every stage to carry a diagnostic print.
- **(c) Redefine `ring_short` as a binding depth count** (two or more free
  slots, queued ≤ N − 3). Rejected: the clean scale reaches `queued` = 5
  (`min_fresh_segments` = 5), so the count can read above zero on a clean
  run. D8.2 and D8.4 already bind the audible consequence, and
  `min_fresh_segments` already reports depth.
- **(d) Excuse boot 3's failures without changing D8.** Not chosen.
  - **The project's rule, in the record's own terms.** "A pre-declared
    numeric condition may not be passed through silently; it may be
    excepted once, recorded and motivated (the R0443/ADR-0051 precedent)"
    (ADR-0054 A1, D5's host-floor disposition).
  - **When it was used before.**
    - The live register's RTF-3 row (RULING 2026-09-06) applied it where
      "the condition detects structural deficits" and the trigger was
      judged not to be one. A pre-declared re-measure rule with "NO further
      exceptions" followed, and that rule fired when the re-measure refuted
      the exception's premise.
    - ADR-0051 granted its exception with the target confirmation still
      owed.
  - **Why A2 does not use it.** Boot 3's trigger is a diagnostic artefact,
    the stage's own prints, which such an exception could cover. A2
    corrects the instrument instead and re-reads in one sitting. That
    re-read is the pre-declared rule, with no further exception.

### A2.5 — Register

- **D9's residual "Waits longer than D3's interval" fired on boot 3**
  (holds 3, late links 7 after the prime, on a paced run).
  - The disposition: the cause is the stage's own in-run prints (G4T-A1),
    repaired by A2.2(1)'s budget.
  - The row stays open with its trigger.
- **A new row: a stage's in-run prints are bounded by P + W ≤ (f₀ − 1) ×
  4.6175 ms**, where f₀ is that stage's fresh count at the print instant
  (A2.2(1)).
  - On Kickstart, f₀ ≥ 6 (boot 3's snapshots).
  - On the scale, f₀ = 5 gives 18.5 ms. Its per-second lines (38–40
    characters, about 3.5 ms) fit, as its clean reading shows.
  - Owner: Platform Output.
  - Trigger: `dma_hold_episodes` or `dma_late_links` > 0, or
    `min_fresh_segments` = 0, on a paced run; or a stage that adds in-run
    prints or a longer wait.
- **A new row: G4T-A1 to G4T-A3.**
  - Owner: R0454, blocking its Gate 5.
  - Trigger: the A2 re-read.
  - *(Amendment A3, RATIFIED 2026-09-12: the trigger **fired** at the
    final session (boots A and B, 2026-09-11). G4T-A1 and G4T-A2 were read
    clean. G4T-A3 — D8.5's unreadable band and vacuous ±2 % clause —
    continues as A3, which replaces the band clause; the row stays open,
    owner unchanged, until R0454's re-read.)*

### A2.6 — Decisions for Francesco

1. **Ratify A2 revision 4**, with R-a: a declared Kickstart run end at
   t = 60 s, and in-run prints under a stated, evidenced budget. R-b is
   the alternative.
2. **Nothing to decide on composition.** His ratification of ADR-0027 A1
   already settled it: the images carry R0458 (A2.3).

---

## Amendment A3 (R0454, RATIFIED 2026-09-12, revision 4) — D8.5's band: the end-of-run step against R0447's end-of-run band, the window reported with the instruments that explain it

**Status:** **RATIFIED by Francesco 2026-09-12 ("ratifico"), revision
4**, with his two accompanying decisions recorded in A3.5 — the window
reported and not binding, and the sitting deferred to the layout
result. **Target-validated 2026-09-12:** the clause it introduced,
`rs_step_end` inside 65,508–65,561, held on **six readings out of six**
across three stages, and A3.1's lead mechanism was confirmed
quantitatively — see `docs/gate4_result_a3.md`.

It comes from R0454's final target session of 2026-09-11 (boots A and
B; `releases/R0454_Audio_DMA_Delivery/docs/gate4_target_bootA_final.md`,
`gate4_target_bootB_final.md`), at which **R0454 did not pass Gate 4**:
Francesco's disposition was "1 Regola alla lettera", option 1 of two,
**against** the session's recommendation of a one-time exception, and
option 1 was itself "serve un A3 e un'altra sessione sul Pi". Its four
Gate 2 passes and the four revisions they forced are in
`adr_history.md`.

- **Gate 3 addendum:** ran on Opus, the base ADR's rule-13 escalation,
  unchanged (rule 14). Done, and the re-read it waited on — which was
  itself deferred to R0460's layout result — was taken on 2026-09-12.
- **Release (§28.3).** A3 is carried in R0454, for the same reason as A1
  and A2: "the instrument it corrects is R0454's own, unfrozen and not yet
  validated".

**Amends** (each annotated in place at Gate 3):
- D8.5, the band clause (the "controller settles" item);
- D8's counter list, with the instruments of A3.5;
- **D8's dispositions paragraph,** for a pitch wobble heard on the scale
  or R-PO (A3.2(4));
- A2.2(3)'s band bullet;
- D3's prefill rationale and D9 decision 3, where they give "under R0447's
  band at the check" as a reason. The prefill itself is unchanged;
- A2.5's G4T-A1–A3 row. Its trigger, the A2 re-read, has fired.
  G4T-A1 and G4T-A2 were read clean. G4T-A3 continues as A3;
- the live register's R0454 row.

**Unchanged:**
- D8.5's clamp clause (A2.2(3));
- every other D8 item and every other disposition;
- the decisions D1–D7;
- R0447's band itself, which is used as ratified.

### A3.1 — What the clause measures, and the record behind it

**R0447's band is made of end-of-run values.**
- It is the step four LISTEN runs printed when they finished, in two
  boots:
  - 65,508 and 65,561 (`releases/R0447_Audio_Rate_Match/tests/target/06-R0447_target.log:13,16`);
  - 65,508 and 65,541 (`07-R0447_target.log:9,12`).
- **Two kinds of run make it up:**
  - The two 65,508s are clean runs: A with no flip (boot 9), and F with
    the flip and the drain in the mailbox wait (boot 10).
  - 65,561 and 65,541 are B runs, which Francesco heard crackle
    (`06-…:2-5`; `07-…:2-5`):
    - boot 9's B was the treatment, "B = paced WITH the flip" (`06-…:10`);
    - boot 10's B was its control, with 7 FIFO empties and a 1,846 µs gap
      (`07-…:12`).

    Gaps cut consumption, and the step rises with them.
- **So the band's width comes from gap-shifted runs.** Its clean edge is
  two samples at 65,508.
- **R0447 had no window instrument,** and its band runs had no in-run
  prints. Today's scale prints ten lines in-run.

**D8.5 compares a window's extremes with that band.** This comparison was
not discovered by the final session; it was known when ratified.
- **Gate 2 attempt 3's N-5 flagged it:** "R0447's band, 65,508–65,561,
  comes from end-of-run values. Its lower edge sits at the observed
  equilibrium" (`gate2_review_attempt3.md:225-227`).
- **Its N-5(b) also named the sampling mechanism,** for Kickstart and for
  "today's ring-only path" (`:237-241`).
- **What the ratified model covered.** Attempt 3's queue model had two
  cases: a scale-like one and a Kickstart-like one (`:136-140`).
  - On the scale it predicted a pass: prefilled to `TARGET_FILL`, the
    approach comes from above and "stays at 65,509–65,522 from second 6"
    (`:139`, `:235-236`).
  - Revision 4 adopted that prefill and made the band binding on the scale
    and R-PO.
- **R-PO's binding had no model.** It was a pre-declared extension: "R0447
  measured its band on the scale alone. D8.5 extended it to R-PO by
  pre-declaration" (A2.2(3)).
  - R-PO's paced run starts over-full: A2.1 carried this as a hypothesis
    on boot 4 (`ring_dropped=280`, `04-…:146`). Boot B repeats it,
    `ring_dropped=194` with `rs_step_max` at the clamp, 66,847
    (`06-R0454a2_bootB_rpo_target.log:146,156`).
  - No model covered that start.

**The target diverged from the scale's model, and R-PO was never
modelled.**
- **On all three binding readings, the whole-run minimum is also the
  from-5 s minimum:**
  - scale 65,456 (`05-R0454a2_bootA_ks_target.log:99`);
  - scale 65,460 (`06-…:99`);
  - R-PO 65,408 (`06-…:156`).
- So each run reached its lowest step after 5 s, 54–104 units under its
  own end-of-run step:
  - scale: 65,514 (boots A and B);
  - R-PO: 65,512.
- A proportional loop approaching from above does not undershoot by
  settling. **These are not a slow settle.** Revision 1 of this amendment
  called them one without evidence, and is withdrawn on that point.
- **The seen data, in full.** Boots 3–4 also printed end values: 65,514
  (`03-…:97`), 65,513 and 65,511 (`04-…:97,146`).
  - All six DMA-path end values lie inside the band.
  - So do all 25 end-of-run values in the repository's target logs, on both
    paths (R0446–R0459). That includes three runs heard to crackle
    (65,541, 65,548 and 65,561) and one with 33 underruns (65,531).

**The lower extremes: the lead mechanism, derived from the code.**
- **Where the controller samples.** It samples the whole queue once per
  field, in `gov_present_and_track`. That runs after the field's compute
  and its flip, and **before** the throttle wait (branch `main.c:600-606`,
  `:646-652`). *(2026-09-23, ADR-0058 A2 option (b), R0488: under LACE the
  gated field has no flip and no clean, so its sample falls earlier by that
  work — raw `fill`, and with it `rs_step`, alternates within the pair by
  up to ≈ 21 units at 25 Hz; `q_dl` does not move, the same delta entering
  the lead with the same 55.44 pairs/ms and cancelling, so A3.5's zones
  stand. The sample is still "inside `gov_present_and_track`": R0488 split
  that function into a gated present and an ungated controller call.)*
- **Why the sample moves with the field's lead.** At that instant the tap
  has produced audio up to the field's end in Amiga time, within one
  64-CCK tap. `gov_deadline` maps that instant to wall time, as the
  field's deadline (branch `main.c:586-595`). The PWM has consumed at
  55,441.5 pairs/s up to the sample instant. So the sampled queue is:
  - the queue referred to the deadline,
  - plus 55.44 pairs per ms of **lead** L, where L = the deadline − the
    sample instant. L is negative on a field that overruns.
- **The sensitivity.** The law is `err × 41 / 64` (`am_audio_rpi4.c`,
  `am_audio_rpi4_elastic_field`), so the step moves by **35.5 units per
  ms** of lead. That is 41/64 × 55.44.
  - The sensitivity is exact.
  - The linear relation holds within:
    - ±1 unit of truncation;
    - the FIFO's uncounted content;
    - ring drops;
    - the queue's own slow motion, the settle.
  - One field's step, even at −100 units, moves the real queue by about
    1.7 samples, 100 / 65,536 × 1,106.6, where 1,106.6 pairs is the tap's
    own production over one field (the model's PAL field, below).
- **Both paths sample at the same point.** On the polled path the sample is
  the ring alone, which the drain empties at the same PWM rate, and the
  uncounted FIFO adds up to 32 pairs.
- **What the dips then imply.** The sensitivity fixes the conversion.
  - The observed dips, 54–58 units on the scale and 104 on R-PO, imply
    fields that finished about 1.5–1.6 ms and 2.9 ms later than the run's
    last field.
  - These are lower bounds if the lowest field lies early in the window,
    where the settle lifts the step.
  - The re-read measures the leads directly (A3.5).
- **Known sources of that jitter:**
  - **The flip's mailbox wait.** It ran up to 1,846 µs in R0447 boot 10,
    that boot's longest drain gap, isolated to the flip by the F/B
    contrast (29 µs against 1,846 µs), on the flip as it stood before
    R0456.
  - **The scale's in-run prints.** Each is 38–40 characters, 6–8 past the
    UART's 32-entry FIFO, so it shortens its field's lead by about
    0.5–0.7 ms, a dip of 18–25 units.
  - Together these can cover the scale's 1.5–1.6 ms. R-PO's 2.9 ms needs a
    share of compute time as well.
- **Two corroborations, not fitted.** They are the attempt-2 reviewer's
  arithmetic on this ADR's constants, and they are model-grade
  (`gate2_review_a3_attempt2.md` §4, Appendix A.3).
  - **Kickstart's status line**, about 190 characters inside a field's
    compute (A2.2(1)), stalls the core about 13.7 ms past the FIFO, plus up
    to 1.85 ms for the health query.
    - That predicts a dip of 487–553 units.
    - The capture shows 469–520 below 65,512 (`rs_step_min5` = 65,043 and
      `rs_step_min` = 64,992, `05-…:123`).
  - **R-PO's run-end snapshot** reads `final_fill` = 2,110 (`06-…:157`).
    - The end step, 65,512, implies a sampled queue of 2,265–2,266 at the
      last field.
    - The run's 134,784,170 CCK is 1,903 whole fields plus 6,098 CCK, so a
      partial field of about 95 pairs and about 1.41 ms of wall time
      follows the last sample.
    - The difference then gives a last-field lead of about **3.1 ms**,
      against the about 3.6 ms a capacity of 1.22 leaves per field.
- **How strong the account is.** At the sample instant production is
  `cck_now` / 64 by construction (`src/machine/am_bus.c:180`), and
  consumption is the PWM's own clock. So a dip in the sampled queue that
  is **not** a lead dip requires either a delivery anomaly (a hold, a
  stall, an underrun) or a counting error (a ring drop, a failed
  `TXFR_LEN`/`CONBLK_AD` read). D8.2 binds the first, the drop counter
  and `q_dl` show the second.
  - For these particular readings the lead account is still a hypothesis:
    the leads were not recorded.
  - A3.5's lead-corrected instrument can refute it.

**The upper extremes: D6's own settle.** They come from the model of the
ADR's law in `gate2_review_a3_attempt2.md` (Appendix A.1). That is a
model, hypothesis-grade.
- **The per-field gain** is 0.01082, so 250 fields decay an excursion by a
  factor of 0.0659. (Attempt 2's model used the long PAL field; at the
  model's own field, below, the predictions below move by less than a
  unit.)
- **The scale.** From the since-prime maxima, 65,750 and 65,749
  (`05-…:99`, `06-…:99`), the law predicts about 65,527 at the window's
  first field. The captures read `rs_step_max5` = 65,528 and 65,529.
- **R-PO.** From a whole queue full at the paced run's start, the law gives
  66,847 at the prime, as read, and 65,617 at 6 s. The capture reads
  65,623.
  - **R-PO's upper failure, 65,623 above 65,561, is therefore its
    over-full start** decaying. It is not jitter.
  - A2.1's hypothesis is now quantitatively consistent with the law.

**What the clause therefore compares.**
- **Neither extreme answers D8.5's question**, "has the loop settled to
  R0447's end-of-run band?":
  - the window's lower extremes measure the host's per-field lead jitter,
    at 35.5 units per ms, a property of the workload and the HAL;
  - its upper extremes measure the tail of D6's settle from each stage's
    start state.
- **R0447's band contains neither.** Its width comes from gap-shifted runs,
  and its clean edge is two single samples.
- **An extreme is biased toward failure** against that band, for any
  controller sampled this way. That holds over about 200 fields (the
  scale: the prime at 1 s, the window from 6 s to 10 s) or about 1,600
  (R-PO's 38 s paced run).
- **Why the scale's model predicted a pass:** it had no per-field jitter.
- **D8.5 itself gives the sampling mechanism for Kickstart** ("the
  controller's sampling instant moves with each field's compute time",
  `:509-510`), as N-5(b) did for the ring-only path. It assumed the
  mechanism absent on the scale and R-PO.

**Why a second amendment of D8.5 after a failed reading is not an
opportunistic revisit:**
- **It rescues nothing.** Francesco's disposition stands: R0454 did not
  pass, and the DMA path does not ship. The new binding clause is weak,
  and this is disclosed: every recorded end value meets it, crackling runs
  included (above, and A3.2(1)).
- **It is read at a new sitting,** on every D8 item.
- **It rests on derivations from the code's constants,** not on where the
  end values happened to fall:
  - the sensitivity;
  - the settle's decay.
- **It adds an instrument that can refute the lead derivation** at the
  re-read (A3.5). If it does, the register row fires (A3.4).

### A3.2 — The decision

D8.5's band clause becomes one binding clause, plus a report-only window
read with its explaining instruments. The clamp clause stays as A2.2(3)
wrote it. All of this binds on the scale and R-PO; on Kickstart it is
reported only, as ratified.

**1. The settled value, like with like (binding).**
- **The clause.** 65,508 ≤ `rs_step_end` ≤ 65,561, inclusive.
  `rs_step_end` is the step the controller set at its last field before
  the run end, **taken in the run-end snapshot**.
  - A missing or empty snapshot on a binding stage fails.
  - A failure by a few units is a failure.
- **Why the band transfers from the polled path to the DMA path.**
  - At steady state the mean step equals the production-to-consumption
    rate ratio, or the queue would drift.
  - The ratio is set by two clocks, not by the controller's observable or
    its target:
    - the tap: 3,546,895 / 64 = 55,420.23 pairs per Amiga second
      (ADR-0046, `0046-hal-audio-sink.md:146`), one Amiga second per wall
      second when paced;
    - the PWM: 27 MHz / 487 = 55,441.5 pairs/s (`PWM_RANGE` = 487, DIVI
      2).
  - One initialisation serves both paths, with the same register values.
  - **Nominally, 65,536 × 55,420.23 / 55,441.5 ≈ 65,511.** A difference
    between the pacer's time base (the generic timer) and the PWM's clock
    (the oscillator) would move it.
- **Measured references on today's stages, polled path:**
  - 65,510 on the scale: R0449 `01-…:122`, `02-…:94`, `03-R0456diag…:94`;
    R0456 `01-…:94`, `02-…:94`; R0459 `01-…:94`;
  - 65,512 on R-PO: R0449 `02-…:136`; R0456 `02-…:136`.
- **The premise is a gap-free, hold-free delivery.** FIFO gaps and R1
  holds cut consumption and raise the step. So the transfer holds on a run
  that passes D8.2, and clause 1 is read only together with D8.2.
- **Its power, stated.**
  - **What it detects:** a shift of the equilibrium, such as a rate or
    configuration error. The detection is asymmetric: a downward shift of
    about 3 units, but an upward shift only of about 50 (0.08 %).
  - **What it does not detect:**
    - crackle: the crackling R0447 runs lie inside the band, and D8.2
      binds gaps instead;
    - sub-clamp modulation: a single end sample often lands inside the band
      whatever the modulation.
  - **Every recorded end value meets it:** 25 of 25, crackling runs
    included.
- **Its fragility, stated.**
  - The floor lies 2.9 units under the nominal equilibrium, about 0.08 ms
    of lead. So a clean run whose last field finishes 0.1 ms late can fail.
  - The end sample is one deterministic field of a deterministic workload,
    so the fragility is per image, not per boot. A change to that field's
    host work (A3.5's instruments, or a layout change) moves it.
  - 21 of the repository's 25 end values lie within 65,508–65,514. The
    other four come from R0447 runs with 33 underruns (65,531) or heard
    crackle (65,541, 65,548 and 65,561).
  - This is accepted, stated, and not softened at the reading.

**2. No clamp from 5 s after the prime (binding, A2.2(3) unchanged).**

**3. The window, reported with the instruments that explain it.**
- **Reported:**
  - the from-5 s extremes, `rs_step_min5` and `rs_step_max5`, as today;
  - their mean, `rs_step_mean5`;
  - the leads;
  - the lead-corrected queue of A3.5.
- **No pass/fail of their own.** What they feed is set out in A3.4.

**4. A heard pitch wobble keeps item 5's disposition.**
- **The requirement.** ANNEX §A.3 requires a damped loop, and names
  audible oscillation as the harm of an undamped one ("the control loop
  must be damped (an undamped fill-level follower oscillates audibly)",
  `ANNEX_Reactivity_Mechanisms.md:117-118`).
- **After A3,** damping below the clamp rests on the loop's design, D6's
  first-order proportional law. No measured pass/fail check covers it: the
  lead-corrected instrument reports, and it does not bind (A3.4, and
  Decision 2).
- **The harm is judged by D8.1, by ear.** A3 amends D8's dispositions for
  that one harm.
  - A **pitch wobble** heard on the scale or on R-PO's paced run takes
    item 5's disposition. It sends the release back, and the DMA path does
    not ship.
  - Everything else stays as ratified:
    - clicks and gaps heard stay in item 1's class ("a defect to find
      before any freeze"), with D8.2 as the binding counter of gaps;
    - Kickstart's D8.1, on a silent Paula, stays in item 1's class.
- **The reason for narrowing to wobble.** Wobble is the harm §A.3 names,
  and the only harm whose measured guard A3 removes. Clicks and gaps keep
  both their counters and their disposition.
- **Its limit, stated.** This keeps the protection's class, not its
  power: an instrumented threshold becomes a listener's judgement. No
  source in the record fixes the audibility of 0.1–0.3 % single-field
  excursions, and A3 asserts none.
- **The reading must be made on both binding stages** (A3.5). It has never
  been made on R-PO.
- **What stays counted,** per ANNEX §A.3's second clause:
  - the controller adjusts once per field, so the adjustment count is the
    field count, and the window reports the adjustments' magnitudes;
  - every underrun (`underruns`, `fifo_empty_seen`).

### A3.3 — What A3 does not do

- **It does not pass the final session,** or boots 3–4.
  - Their end values lie inside the band. This is disclosed in A3.1, and
    they are not a reading of A3.
  - A3 is read at a new sitting, on every D8 item (A2.3's rule).
- **It does not fix a bound for the window.**
  - No record has measured the lead-corrected queue.
  - A3.5 measures it at the re-read.
  - The bound is derived afterwards, by the row's owner (A3.4).
- **It does not remove the lead term at its source.** Alternative (g), and
  the residual in A3.4.
- **The precedent, on similar terms, not the same.**
  - A2.2(2) retired `ring_short` because it was structurally unmeetable:
    "This corrects a structurally unmeetable criterion before a re-read. It
    is not an excuse of boots 3–4".
  - The window clause is not unmeetable: a run with little per-field
    jitter, starting at equilibrium, can meet it.
  - It is **structurally mis-aimed**: its extremes measure host lead jitter
    and the settle's tail, and R0447's band contains neither (A3.1). A3
    corrects it before a new reading, and excuses nothing.

### A3.4 — Alternatives and the register

**Alternatives:**
- **(a) Keep the clause as written.** Rejected. Its lower extremes measure
  host lead jitter, and its upper extremes the settle from each stage's
  start. Both are biased toward failure against four single samples
  (A3.1).
- **(b) A window band derived from a model of the per-field jitter.** Not
  chosen:
  - it would rest on a modelled compute-time distribution;
  - clause 1's nominal rests on two exact register constants.
- **(c) A 0.25 % peak-to-peak bound**, the modulation D6 names as the
  oscillation ANNEX §A.3 warns of, which Alternative (I) would have
  accepted and the ADR rejected for D6. Not chosen:
  - D6's figure describes a periodic segment sawtooth;
  - the observed dips are, on A3.1's hypothesis, single-field lead
    excursions, and a peak-to-peak bound cannot tell the two apart;
  - it would be chosen after seeing the DMA path's spreads (R-PO's is
    0.33 %).

  The sawtooth's own signature is used instead: every field jumps (A3.5).
- **(d) A polled reference image in the same sitting.** Rejected, in
  revision 3.
  - **Not like-for-like for the window's extremes.** D3's prefill is the
    DMA path's alone, and the polled path starts from an empty ring. So
    its settle differs:
    - by D6's law, the polled scale reads about 65,456–65,462 at 6 s, an
      approach from below. That alone equals the DMA path's dip;
    - its R-PO paced run starts over-full with the ring alone, not the
      ring and the chain.

    These figures come from the attempt-2 reviewer's model. It misfits the
    polled scale's end by about 5 units, so they are orders of magnitude.
  - **Not needed for the discriminator.** The lead-corrected queue (A3.5)
    is its own reference: it removes the lead term by construction, and
    its bound is derived from the code's constants.
  - So the extra boot buys nothing A3 uses, and target sittings are the
    scarcest resource.
- **(e) Bind the window against a polled reference.** Not chosen.
  - Two runs' extremes of noisy per-field samples: with equal distributions,
    either exceeds the other about half the time.
  - The different start states make it worse.
- **(f) Bind the window mean, `rs_step_mean5`.** Reported, not bound.
  - It is lead-insensitive, and it estimates the equilibrium that clause
    1's transfer argument concerns.
  - But the settle lifts it by the stage's start state: about 6–7 units on
    both stages by D6's law. On R-PO those 6 units **are** its over-full
    start, spread over a window eight times longer; from the prefill the
    lift would be about zero. Its position against the band would then
    measure the start state, not the equilibrium.
- **(g) Remove the lead term at its source**, by sampling the queue at a
  fixed lead or lead-correcting the controller's observable. Not in A3.
  - It changes a validated Platform Output behaviour on both paths, D6 and
    ADR-0052 D3, so it is its own release (§28.3).
  - The residual it leaves is registered (below).

**The register** (these rows are written in the live register at A3's
ratification):
1. **A pre-declared window bound for the controller.**
   - **The magnitudes seen, all from-5 s:**
     - lower extremes (lead): scale 65,456 and 65,460; R-PO 65,408;
       Kickstart 65,043 (reported only);
     - upper extremes (settle): scale 65,528 and 65,529; R-PO 65,623,
       from its over-full start; Kickstart 65,522.
   - **Owner:** the next Platform Output audio release (C-AD1's owner).
   - **Triggers:**
     - **At the A3 re-read:** zone 2 or zone 3 of A3.5's pre-declared
       reading of `q_dl_dmax5` — that is, any value above the correct-run
       bound. The owner then investigates before any window bound is set.
     - **Zone 1 supplies the measured reference** from which the owner
       derives the bound.
     - **The next Platform Output audio release** opens with this row in
       scope.
2. **The output's pitch carries host timing, on both paths.** This is the
   lead term, alternative (g).
   - **The size:** about 0.16 % for one field on R-PO, and about 0.72 %
     for a field at each Kickstart status print (65,043 against 65,512).
     Paula is silent there today.
   - **Owner:** the next Platform Output audio release.
   - **Triggers:**
     - a tonal stage with in-run prints or a long in-compute wait;
     - a pitch wobble heard on any stage;
     - zone 1 at the re-read, which confirms the lead derivation on
       silicon and so establishes the term.
3. **R-PO's paced run starts over-full.** The ring is not re-primed after
   the capacity run (A2.1).
   - **The effect:** its upper extreme sits above the band, and it drops
     pairs at the start.
   - **Owner:** the next Platform Output audio release.
   - **Triggers:**
     - any window bound made binding on R-PO (row 1);
     - a click heard at the start of R-PO's paced run.

### A3.5 — Acceptance, the Gate 3 addendum, the re-read, and decisions for Francesco

**The instruments.**
- **The lead's contract.**
  - The governor reads the generic timer right after the controller's
    sample, on **paced fields only**. It hands over L = the deadline − now,
    as **signed** microseconds (`int32_t`).
  - It does so through one call, declared in `am_audio_rpi4.h`:
    `am_audio_rpi4_field_lead(dev, lead_us)`.
  - The lead pairs with the fill and the step of the controller call just
    made; the device keeps that call's sampled fill.
  - An unpaced field hands over nothing and is not counted.
- **The lead-corrected queue.** Per paced field:
  - `q_dl` = the sampled fill − L × 55,441.5 / 10⁶ pairs, in integer
    arithmetic: L × 110,883 / 2,000,000, in 64 bits.
  - This is the queue referred to the deadline, which the lead no longer
    moves.
- **Recorded from 250 fields after the prime,** on paced fields:
  - `q_dl_min5` and `q_dl_max5`;
  - `q_dl_dmax5`, the largest |Δ `q_dl`| between consecutive counted
    fields. The first counted field has no predecessor, so no difference
    crosses the window's edge;
  - `lead_min5_us` (signed), `lead_end_us` at the last paced field, and
    `lead_at_step_min5_us`, the lead of the field that set
    `rs_step_min5`. The companion is what makes the "first field keeps
    the minimum" rule observable, and it reads the dip's own lead;
  - `rs_step_mean5`, a 64-bit sum and a count;
  - `rs_step_end`, the step set at the last field.
- **How the minima update:** on strict "<", so the first field to reach a
  minimum keeps it, and its companion lead is the one recorded.
- **The window's drops.** `ring_dropped` is reset by
  `am_audio_rpi4_reset_counters`, not by the prime (branch
  `am_audio_rpi4.c:585`, `:621-638`), and R-PO's paced run drops at its
  start. So the prime records the counter's value, and the snapshot
  reports the window's own drops as the difference. Without that, a drop
  inside the window cannot be told from one before it, and `q_dl`'s
  reading would be unsound.
- **The snapshot.** All are reset by the prime and by
  `am_audio_rpi4_reset_counters`, and taken in
  `am_audio_rpi4_window_snapshot` into the `d8` struct. The controller's
  later calls leave the snapshot unchanged, which matters on Kickstart,
  whose stage runs on after t = 60 s.

**`q_dl_dmax5`'s two figures, derived from the code's constants.**
- **On a correct run, at most 39 pairs.** The bound does not depend on the
  stage's longest model step: the deadline is computed from
  `m->timing.cck` itself (branch `main.c:648`, `:586-595`), the same count
  the tap has produced to, so a long step moves production and the
  deadline together and cancels in `q_dl`. The terms are:
  - **the real queue's change per field: |step − equilibrium| / 59
    pairs**, so at most 2 pairs up to 118 units (R-PO's own window maximum
    is 112 above the nominal 65,511);
  - **the FIFO's uncounted content: at most 32 pairs**, the full 64 words,
    whichever threshold semantics hold. `fifo_full_seen` = 0 on every DMA
    run suggests a level comparison, which would make this term far
    smaller;
  - **quantisation: about 5 pairs**, five independent floors entering a
    difference — the tap's own pair, the ring's `rs_frac`, the µs-to-pairs
    truncation across a sign change, `TXFR_LEN`/8's half pair, and one
    in-flight DMA pair.
- **On Kickstart the status fields dip about 520 units,** so the first term
  grows to 9 pairs: a bound of **46**.
- Holds and stalls are excluded by D8.2. A ring drop inside the window
  would add a jump, and A3.5 counts the window's drops.
- **The regression's signature.** A ring-only observable carries D6's
  256-pair segment sawtooth.
  - **The field is the model's PAL field, 70,824 CCK = 19.968 ms**
    (`AM_TIMING_CCK_PER_FRAME_PAL`, `include/aminds/am_timing.h:115`).
    The long field, 71,051 CCK, exists only while LACE stands, and
    `am_timing.c` clears the flop at every wrap that finds LACE clear
    (ADR-0040's C-IL3). No A3 stage interlaces: the scale writes no
    `BPLCON0`, the busy guest writes `0x1200`
    (`tests/execution/busy.c:195`), the music guest writes no `BPLCON0`
    either (`tests/execution/valkyries.c`), and Kickstart reads
    `$2302`/`$0302`
    (`05-…:110-121`). The same capture settles it by counting:
    `frame=250` at t = 5 s, `frame=500` at 10 s and `frame=3004` at 60 s
    are 70,824-CCK fields.
  - A segment lasts 4.6175 ms, so the sample's phase advances 0.32441 of
    a segment each field. **Every** field then jumps by 256 × 0.32441 =
    **83.05 pairs**, and a field that wraps — about one in three — by
    **172.95**.
  - `q_dl_dmax5` is a **maximum** over the window, so the regression shows
    through the wrap jumps.
- **The trigger, 86 pairs, is chosen inside a separation interval.**
  - Its floor is the correct-run bound: 39 pairs, or 46 on Kickstart.
  - Its ceiling is the smallest wrap jump less that bound: about 134
    pairs, or 127 on Kickstart.
  - 86 sits inside it with margin on both sides.
  - If A3.1's lead derivation is wrong, `q_dl` keeps the raw dips: about
    160 pairs on R-PO, which fires it. On the scale the raw dips are
    84–91 pairs, which straddle 86 — which is why the reading has three
    zones, not two.
- **The reading, pre-declared, per stage:**
  1. `q_dl_dmax5` **≤ the correct-run bound** (39; 46 on Kickstart): the
     lead derivation is confirmed on silicon, and the reading supplies the
     measured reference the window bound needs;
  2. **between the bound and 86:** an unmodelled term. The bound's own
     derivation is refuted, and the owner investigates before any window
     bound is set;
  3. **≥ 86:** a D6 regression, a failed lead derivation, or a drop or
     read anomaly. The owner investigates.
- It is report-only at this reading (Decision 2).

**The Gate 3 addendum.** It changes instruments, not delivery.
- **A pure, MMIO-free unit, `src/hal/rpi4/am_audio_rs_window.c/.h`.**
  - It holds the per-field statistics: A2's `rs_step_min`/`max` and
    `min5`/`max5`, moved unchanged, and the new instruments.
  - `am_audio_rpi4.c` feeds it the step and fill, and the lead call feeds
    it the lead.
  - It is compiled on the target and on the host.
  - This gives A2's never host-checked from-5 s pair a host check too.
- **`main.c`:**
  - the lead call in `gov_field_paced`;
  - the new snapshot fields in `print_d8_line`, `none` when empty;
  - **a signed print path.** The leads are signed, and Kickstart's status
    fields imply about −10 ms. `main.c` has only `put_dec(uint64_t)`, which
    would print a negative lead as a 20-digit number. Either the pure unit
    hands over a sign and a magnitude, which the host test then covers, or
    `main.c` gains a signed printer. The boot-image check's static clause
    covers the sign as well as the field.
- **The host test,
  `releases/R0454_Audio_DMA_Delivery/tests/host/test_audio_rs_window.c`**,
  follows the `test_pwm_dma_chain` pattern. It checks, on scripted step,
  fill and lead sequences:
  - every statistic, with a negative lead included;
  - the 250-field edge;
  - the reset;
  - that the snapshot is unchanged by later updates;
  - a scripted sawtooth at the derived phase advance, 0.32441 of a segment
    per field, whose wrap fields drive `q_dl_dmax5` to about 173;
  - **a no-wrap sawtooth of 83-pair steps, which must stay below 86.** It
    is the case that tests the threshold's semantics, 83.05 < 86 < 134;
  - a scripted lead-dip sequence staying ≤ 39.
- **The mutation set,** each of which the test must kill:
  1. the live step in place of the snapshot;
  2. an unsigned lead;
  3. "≤" in place of "<" in `rs_step_min5`'s update — killable only
     through the companion lead, which is why A3.5 records it. The other
     three minima carry no companion, so there the mutant is equivalent;
  4. a first difference taken across the window's edge;
  5. the lead's sign inverted in `q_dl`;
  6. the mean's count including pre-window fields;
  7. the lead paired with a fresh queue read instead of the controller
     call's sampled fill;
  8. an unpaced field counted.
- **The print path is target-only.** The boot-image check gains a static
  clause: `print_d8_line` references each new snapshot field, and prints
  the signed ones through the signed path.
- **The unit's purity is enforced, not asserted.**
  `tools/check_rpi4_boot_image.sh` gains `am_audio_rs_window.c` to its
  no-`uart0_`, no-mailbox loop, and asserts that it contains no `MMIO32`
  and no `mrs`.
- **The build wiring is named:** `src/hal/rpi4/CMakeLists.txt`'s source
  list for the target, and a host target in the root `CMakeLists.txt` with
  its test added to `verify`'s dependencies, as `test_pwm_dma_chain` is.
- **The annotations** of the Amends list, **with A2's owed D8
  annotations** (the window paragraph, the PWM-flags paragraph, the
  counter list and item 5). D8.5 must no longer read as three binding
  clauses, two of which (±2 % and `ring_short`) are gone.
- **`verify`**, the cross builds and the boot-image check are green.

**Before the images.** The unattributed slowdown row (the live register's
row for it) has fired: R0375 read 3.21× on the R0459 image. The A3 images
carry R0459, and D8.6 binds at capacity ≥ 115; boot B read 122.
- The images are staged only after that sitting's reading is recorded
  (`research/Target_Speed_Variance/plan.md`).
- **A D8.6 reading under 115 is a failure (A2.3).** No exception is
  pre-declared.
  - If that activity attributes the loss to image layout, the layout
    remedy is its own release, merged before the A3 images are built.

**The images, from one tree:** `main` at the build (which carries R0449,
R0456, R0458 and R0459), plus R0454 with A1, A2 and A3. The integration
diff is committed under `releases/R0454_Audio_DMA_Delivery/docs/`, as A2.3
required. Both images carry R0459's music stage, which lies outside the
Kickstart-only block.
1. `kernel8-r0454a3-ks.img`: the scale, the music stage and Kickstart.
2. `kernel8-r0454a3-rpo.img`: the scale, the music stage and R-PO. The
   music's 30 s of audio run before R-PO's thermal control, as on every
   image since R0459.

**The music stage on the DMA path.** These are the first images to run it
there: R0459 merged after the A2 images were built. Gate 3 disposes of it.
- It takes the queried mask, like the scale and R-PO. It is not a polled
  island inside a DMA image.
- **It prints its own delivery line at its end** (`path=`, `fallback=`),
  as the scale and R-PO do. Without it a fallback inside the music — which
  D7 makes sticky for the rest of the boot — would first appear at the next
  stage's line, and would be attributed to the wrong stage.
- **Its in-run prints fit A2.2(1)'s budget.** One line per Amiga second,
  38–40 characters, about 3.5 ms: it is the scale's own line, printed by
  the same `guest_play_image` path with the stage's tag. Against P + W ≤
  18.5 ms at the scale's own f₀ = 5, with W the steady-state producer gap
  of 41–86 µs, that disposes of A2.5's in-run-print row for it.
- **Its D8 counters are reported,** not binding. It is a listening object
  (A3.5's re-read).

**The re-read, one sitting, two boots:**
- **Every D8 item the images print is read,** D8.6 included. A failure is
  a failure (A2.3).
- **D8.1, by ear, on both binding stages.** The run sheet names:
  - **the scale**, for clicks and for pitch wobble;
  - **R-PO's paced run**, for the same. It is the third run: it starts
    after the first `[pacing run]` line (the capacity run's end) and ends
    at the second.
    - It carries about 38 s of the busy guest's looped sample on one
      channel (`tests/execution/busy.c:20`).
    - The busy+output run and the capacity run before it are unpaced, and
      they are not D8.1 objects;
  - **R0459's music stage**, a tonal 30 s. It is report-only as a
    listening object.
- **D8.7, the sides, on the run sheet** as A2.3 had it.
- **Clause 1 and the clamp** on the scale and R-PO. The window and the
  instruments above are reported.

**Decisions for Francesco:**
1. **Whether to ratify A3 revision 4. RATIFIED 2026-09-12 ("ratifico").**
   It trades as follows:
   - **The binding band check** becomes the end-of-run step against R0447's
     end-of-run band. It is like with like, but weak: every recorded end
     value meets it, crackling runs included. It is also fragile per
     image, by about 0.1 ms of lead.
   - **The clamp** stays binding.
   - **The window** is reported, not bound. Until the register row's bound
     exists, no measured pass/fail check bears on sub-clamp modulation on
     the DMA path.
   - **Your ear becomes the binding guard** for pitch wobble, with item 5's
     disposition: heard on the scale or R-PO, the DMA path does not ship.
2. **Whether `q_dl_dmax5` binds already at this reading. DECIDED
   2026-09-12: not binding** ("Non vincolante"), as recommended. It is
   read in the three zones and it feeds the register row; no zone fails
   the release at this reading. Binding would have meant: zone 3
   (≥ 86 pairs) fails and the DMA path does not ship; zone 2 passes, and
   still obliges the register row's investigation.
   - **Recommended: report-only.** The instrument has never run on
     silicon. Its bound of 39 pairs is derived, but a first reading
     validates the derivation.
   - **Binding** would restore a measured damping check now. It would also
     risk failing the DMA path again on an observation term no one has yet
     seen.
3. **When the sitting happens, and whether to share one. DECIDED
   2026-09-12: it waits for the layout result** ("Aspettiamo i risultati
   sul layout"). The shared sitting is therefore not taken: the A3 images
   are built after the speed-variance reading is recorded, not before it.
   - It follows the speed-variance reading.
   - **A saving, if you want it:** the A3 images can be built beforehand
     and taken to the speed-variance sitting, read only if that sitting's
     controls exonerate image layout. That makes one visit instead of two.
     The risk is small and stated: if the layout verdict calls for a fix,
     those two boots are not read, and the images are rebuilt after it.
   - It is not needed for the milestone's objective, "the first successful
     historical software execution"
     (`HISTORICAL_BOOT_MILESTONE_STATE.md:12`). Kickstart 1.3 reached the
     hand on the polled path, R0449 FROZEN.
   - `main` keeps the polled path in the meantime.
