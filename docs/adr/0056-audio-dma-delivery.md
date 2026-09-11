# ADR-0056 — Audio DMA delivery: the PWM FIFO fed by a DREQ-paced DMA-Lite channel from a segment chain with a self-looping hold

- **Status:** PROPOSED 2026-09-11 (Gate 1 of R0454). Blind Gate 2
  (`gate-architecture-review`, Opus) is pending; Gate 0 escalated Gates
  2–3 under rule 13, because this is a new HAL bus-master mechanism, as
  R0440 was. Ratification is Francesco's.
- **Date:** 2026-09-11
- **Release:** R0454 (`releases/R0454_Audio_DMA_Delivery/`). The Gate 0
  record is `docs/research_gate0.md`, findings F-AD1–F-AD15, with
  datasheet extracts in `docs/sources/`; the DMA chapter is cited from
  R0440's `sources/`.
- **Amends** (§24.2, controlled redefinitions; each passage annotated in
  place at Gate 3):
  1. **ADR-0046 D4.** "the Pi 4 audio device drains it at its physical
     rate" now happens through a DMA engine from a segment chain (D1–D4
     below). The underrun policy R1, "repeats the last delivered sample",
     is **kept as the same audible behaviour**, re-implemented (D5).
  2. **ADR-0046 D5's standing rule**, "under polled delivery no wait on
     the core may exceed the FIFO's 144 µs". It is replaced for the DMA
     path by D3's bound: no wait may exceed the chain's fresh depth. It
     survives verbatim for the polled fallback (D7).
- **Not amended:**
  - ADR-0046 D1 (the sink boundary), D2 (the tap and the mix) and R2;
  - C-AO-R1 (DIVI 2 / range 487, 55,441.5 pairs/s);
  - ADR-0052's control law and its tuning constants;
  - the machine model. This is Platform Output only (ADR-0046's
    classification rule).

## Context

Today the drain (`am_audio_rpi4_drain`) is polled: the core pushes each
output pair into the PWM FIFO while the FIFO has room.
- It runs every 32 model steps (`guest.c`'s `DRAIN_EVERY`) and inside every
  wait the HAL owns: the flip's mailbox wait (R0447) and the UART TX spin
  (R0453).
- Any core-blocking wait longer than the time the FIFO takes to empty is an
  audible gap (the register's "Polled audio delivery" row).
- G3-F1 (R0449 host Gate 4) measured a wait the HAL cannot own: during
  Kickstart 1.3's boot a single model step holds the core for up to 68,241
  CCK (19.24 ms, F-AD11). The Copper holds the chip bus inside one CPU
  step, and no HAL loop runs until the step returns.
- The register names the durable fix and its owner: "DMA (DREQ-paced)
  delivery from the ring to the PWM FIFO, the durable form that frees the
  core entirely".

**What Gate 0 established** (F-AD1–F-AD15; datasheet = BCM2711 ARM
Peripherals):
- **The PWM instance and its DREQ.** PWM1 drives the jack (GPIO 40/41 ALT0,
  §5.3 and §8.4). DREQ 1 is "DSI0 / PWM1", muxed by `PACTL_CS` bit 23,
  whose reset value 1 selects PWM1 (§4.2.1.3) (F-AD2).
- **The PWM's DMA register.** `PWM_DMAC` has `ENAB` (bit 31), `PANIC` and
  `DREQ` thresholds, both resetting to 7. The shipped driver never writes
  it (F-AD3).
- **A self-sustaining chain.** `ACTIVE` "is automatically cleared at the
  end of the complete DMA transfer, i.e. after a NEXTCONBK = 0x0000_0000
  has been loaded". A chain that never loads a zero therefore runs without
  the core (F-AD5).
- **The engine's position.** `CONBLK_AD` "will return the address of the
  currently active CB" (F-AD10).
- **Pacing.** The TI fields that pace the transfer are `PERMAP`,
  `DEST_DREQ` and `WAIT_RESP` (F-AD6).
- **The channel family.** DMA-Lite channels 7–10 are "intended for low
  bandwidth peripheral servicing", and their CB is the full CB with word 4
  reserved (F-AD7).
- **Changing a loaded link.** The `NEXTCONBK` register "can be overwritten
  so that the linked list of Control Block data structures can be altered.
  However it is only safe to do this when the DMA is paused" (R0440's
  chapter 4 extract, `_NEXTCONBK` registers).
- **Coherency** is R0440's discipline, verified on this board: clean to the
  PoC before the engine reads (F-AD14).
- **Address reach.** Buffers and CBs must lie below `0x4000_0000` (the
  `PAGELITE` window) (F-AD15).
- **The FIFO depth is unresolved.** The datasheet's only depth statement is
  "sixty-four 32-bit words", and the project's carried "16 words / 144 µs"
  has no source (F-AD4, R-AD3). Nothing below depends on the FIFO's depth.

## Decisions

### D1 — One DMA-Lite channel, DREQ-paced by PWM1, chosen from the firmware's mask

- **The channel.** At init the driver reads the firmware's usable-channel
  mask (tag `0x00060001`, R0440's F-DM10) and takes the **lowest usable
  DMA-Lite channel (7–10)**. If none is usable, it takes the lowest usable
  full channel (0–6). R0440 preferred channel 0 for its external read
  FIFO (F-DM10), a memory-copy feature this stream does not need. If
  neither is usable, the path falls back (D7). The chosen channel and its
  family are printed at bring-up.
- **The CB for each segment** (F-AD6):
  - `TI`: `PERMAP` = 1, `DEST_DREQ` = 1, `WAIT_RESP` = 1, `SRC_INC` = 1,
    `DEST_INC` = 0, `SRC_DREQ` = 0, `TDMODE` = 0, `INTEN` = 0, and
    `BURST_LENGTH`/`WAITS` 0;
  - destination: `PWM_FIF1`'s legacy bus address (`0x7E20C818`);
  - source: the segment's bus address (`ARM_TO_VC_BUS`, R0440's
    translation);
  - word 4 zero (reserved on Lite, `STRIDE` 0 on full);
  - words 6–7 zero.
- **The PWM side, all three writes explicit** (§7.2, No Magic):
  - `PACTL_CS` bit 23 set by read-modify-write. It is already 1 at reset,
    but the write is explicit; the other bits are written back as read.
  - `PWM_DMAC` = `ENAB` | `PANIC` 7 | `DREQ` 7. These are the datasheet's
    reset thresholds, written explicitly. Tuning them waits on R-AD3.
  - `PWM_CTL` keeps today's configuration: both channels, `USEF`, and PWM
    mode per C-AO-R1.
- **Unchanged from today:** the channel's `ENABLE` bit (R0440 D2's
  read-modify-write), the reset of the channel before the chain is armed,
  and `CS` priorities at their defaults.

### D2 — The output buffer is a ring of N segments, one CB each, and every word pair stays aligned

- **The geometry: N = 8 segments of S = 256 output pairs.** One pair is 2
  words, in today's word order (`sample_to_pwm(right)` then `left`), so a
  segment is 2 KiB. One segment is 4.62 ms at 55,441.5 pairs/s, and the
  whole ring is 36.9 ms. The storage is static in `.bss`, 32-byte aligned
  (CBs), below `0x4000_0000` (F-AD15; ADR-0016 C10: no heap on target).
- **Every transfer length is an even number of words** (segments and the
  hold buffer). The FIFO words alternate between the two channels in a
  single continuous stream, so a pair can never split. The polled drain's
  `half_pairs` failure mode cannot occur (R0447's diagnostic).
- **Why 8 × 256.** The depth is set by D3's bound. The segment size trades
  position resolution against the per-refill overhead: one CB and one
  `CONBLK_AD` decode per 4.62 ms. This is a Platform Output convention
  (C-AD1) with a stated trigger (D8).

### D3 — The producer keeps every segment the engine is not reading filled with fresh audio; the fresh depth is the declared latency

- **The producer** is the drain, `am_audio_rpi4_drain`, still called from
  all of today's sites: `DRAIN_EVERY`, the mailbox hook and the UART hook.
  - It reads `CONBLK_AD` and maps the address to a segment index or to the
    hold CB.
  - For every segment that is neither the one the engine is reading nor
    already queued fresh, it resamples output pairs from the ring (R0447's
    interpolator, **unchanged**) into that segment.
  - It cleans the written range to the PoC (`dc cvac` + `dsb sy`, scoped to
    the segment), and appends the segment to the chain (D4).
  - It writes a segment **only when it can fill all of it with fresh
    audio**. With an empty ring it appends nothing, and the chain runs into
    the hold (D5).
- **The bound replaces D5's 144 µs rule.** Once a segment boundary has
  passed, a core-blocking wait of up to (N − 1) segments, **32.3 ms**, is
  inaudible. G3-F1's 19.24 ms is covered with a 13 ms margin.
- **The latency, declared** (Platform Output convention C-AD1): the fresh
  depth adds up to 36.9 ms of output latency on top of the ring's target
  fill (ADR-0052's `TARGET_FILL` = 2048 samples ≈ 36.9 ms), about 74 ms
  in all. ADR-0052's law and constants are unchanged. A lower target fill
  is a tuning question for a later release (D8), not this one.
- **Steady state.** The ring is drained at the output rate, as today. The
  ring fill the controller reads is lower by a constant equal to the DMA
  buffer's content, and the control loop steers it back to the target by
  its unchanged law. That the loop settles on the board is Gate 4's VERIFY
  (D6).

### D4 — Appending a segment: the chain is patched in memory, or in the register only while paused

Each fresh CB's `NEXTCONBK` is written, before the CB is published, to
point to the **hold CB** H (D5). To append segment k after the current
tail T:
1. Write and clean k's samples and CB (k.`NEXTCONBK` = H).
2. Read `CONBLK_AD`.
   - **If the engine is on neither T nor H**, T's CB has not been loaded
     yet. Write T.`NEXTCONBK` = k in memory and clean it: one aligned
     32-bit store, so the engine loads either the old or the new value,
     both consistent.
   - **If the engine is on T or H**, the loaded `NEXTCONBK` register
     already points to H. Pause the channel (clear `CS.ACTIVE`), wait for
     `CS.PAUSED`, write the channel's `NEXTCONBK` register = k, and set
     `ACTIVE` again. Also write T.`NEXTCONBK` = k in memory, for the next
     lap. This is exactly the case the datasheet makes safe: "only safe to
     do this when the DMA is paused".
3. k becomes the tail.

The pause lasts a few register accesses. The PWM keeps sounding from its
FIFO meanwhile, and any drain of the FIFO during the pause is one DREQ
cycle of delay, not a gap. Gate 4 checks this: `STA.GAPO1` stays clear
across forced pauses (D6).

### D5 — Underrun: the hold CB loops on itself, so an empty chain sounds exactly like ADR-0046 R1's hold

- **The hold.** H is a CB whose `NEXTCONBK` is H itself. Its source is a
  small hold buffer of 16 pairs (32 words, 0.29 ms per lap), each pair set
  to the last pair of the most recently appended fresh segment. The
  producer rewrites the hold buffer (and cleans it) whenever it appends a
  segment. In steady state the engine never plays H, so the rewrite is
  safe. In an underrun, H plays the last pair written before it.
- **What that sounds like.** When the engine exhausts the fresh chain it
  enters H and **repeats the last delivered sample** for as long as the
  underrun lasts, the phenomenology R1 ratified. It never replays stale
  segment audio from an earlier lap: a segment is only ever reached
  through a `NEXTCONBK` written after it was filled.
- **Recovery.** The producer appends as in D4 step 2 (the engine is on H,
  so the register patch applies). The engine leaves H after at most one
  hold lap, 0.29 ms.
- **R1 stands as a convention; only its mechanism moves** from the CPU's
  per-word write to the chain's terminal CB. R1 remains a Platform Output
  behaviour with no Paula claim.

### D6 — Instruments, and the Gate 4 reading

**The counters** replace the polled-era counters on the DMA path:
- `dma_hold_entries`: the number of times the producer observed
  `CONBLK_AD` = H after a fresh segment. This is the underrun count: 0 on
  a clean run.
- `min_fresh_segments`: the smallest number of queued fresh segments seen
  at a refill (a watermark).
- `dma_pauses`: D4's register patches.
- `CS.ERROR` and `DEBUG`, read and printed at each status line, as in
  ADR-0048 D4.
- `CS.DREQ_STOPS_DMA`, sampled, as evidence that the channel is paced by
  PWM1's DREQ (F-AD8).

**The polled path's counters are removed from the DMA path:**
`fifo_empty_drains` would be meaningless there, and `max_drain_gap_us`
stays as a measure of core waits only.

**The Gate 4 reading rule**, pre-declared:
- R0447's scale and Kickstart 1.3's boot with audio live are **clean by
  ear**.
- `dma_hold_entries` = 0 on paced runs, after the stage's prime.
- `CS.ERROR` = 0.
- `min_fresh_segments` ≥ 2 through Kickstart's Copper-held phase.
- The ADR-0052 loop settles: `rs_step` within its measured band, and
  `underruns` (ring empty) 0.
- The R-PO reading at the cadence: `busy+output` not below the polled
  path's figure (the DMA path removes the per-32-step STA polls, so the
  expected sign is ≥).

A failure of any of these sends the release back: the DMA path does not
ship, as in ADR-0048 D5.

### D7 — The polled path remains as the disclosed fallback

If no usable channel exists (D1), or the channel reports `CS.ERROR` at
arming, the driver keeps today's polled drain, unchanged, with its
counters. It prints `audio: polled (no DMA channel)` at bring-up, and D5's
144 µs rule from ADR-0046 applies to it verbatim. The wait hooks (mailbox,
UART) stay installed on both paths. On the DMA path they call the
producer, which keeps the chain topped up during long HAL-owned waits,
and cost one `CONBLK_AD` read when nothing is free (F-AD12).

### D8 — Conventions and residuals entered

- **C-AD1** (Platform Output convention): the geometry 8 × 256 pairs; the
  declared fresh depth of 36.9 ms (32.3 ms protected); the hold buffer of
  16 pairs. **Trigger:** a measured core wait above 25 ms (the margin
  halved), or Francesco's report of perceptible audio latency. Either
  re-decides N or S.
- **R-AD3, carried** (FIFO depth, 16 against 64 words): not load-bearing
  here. **Trigger:** the first tuning of `PWM_DMAC`'s thresholds, or a
  release that states a FIFO-empty time as fact. **Owner:** Platform
  Output.
- **Latency lowering** (ADR-0052's `TARGET_FILL` with DMA's depth in front
  of it): **trigger:** Francesco's latency report, or the display-sync
  work of Historical Validation. **Owner:** a later Platform Output
  release.
- **Unbounded waits:** a wait longer than 32.3 ms sounds as R1's hold (D5),
  not as a crackle, and is counted. The register's "Unbounded denial under
  a Copper MOVE run" row is unchanged.

## Alternatives considered

- **(A) Keep polling, and drain on push**, from the audio sink's per-tap
  callback inside the model's bus loop (R0447 boot 10's prepared form).
  - It covers G3-F1, since the model keeps producing inside a
    Copper-held step, at a per-sample MMIO status read.
  - It does not cover a wait in which the model does not run, such as a
    firmware call or a future driver's wait. It keeps the core polling,
    and it couples a HAL MMIO path into the model's tick.
  - Rejected. It fixes the measured case, not the class, and the register
    names DMA as the durable form.
- **(B) A plain circular chain (the last CB pointing back to the first)**,
  with no hold CB.
  - It is simpler, but an underrun replays up to 36.9 ms of stale audio in
    a loop, a new and worse phenomenology than R1's hold. It would need
    its own convention and ratification.
  - Rejected in favour of D5, which keeps R1.
- **(C) The producer writes hold samples into every freed segment it
  cannot fill fresh.**
  - It keeps R1's sound only if the producer runs during the underrun,
    which it does not in the case that matters (a stall). It also queues
    hold audio ahead of fresh audio when the ring refills, a latency jump.
  - Rejected.
- **(D) A full DMA channel (0–6), as R0440 used.** It works with the same
  CB layout. The Lite family is the datasheet's stated fit, and it leaves
  the full channels for bandwidth work. Kept as D1's second choice.
- **(E) Interrupt-driven refill** (`INTEN` on each CB's end, with an IRQ
  handler).
  - It would refill during a stall, but this HAL has no interrupt path:
    `boot.S` runs "all of DAIF masked" and installs no vector table.
  - It adds a vector table and a handler for no gain over D3's depth.
  - Rejected. Revisit with multicore.
- **(F) Moving the drain to a second core.** Out of scope: multicore is a
  separate decision (the ADR-0048 ratification note).

## Consequences

- **Core cost.** On the DMA path the per-32-step `PWM_STA` polls go. The
  producer does one `CONBLK_AD` read per call, and real work once per
  segment, 4.62 ms. The expected effect on `busy+output` is ≥ 0; Gate 4
  measures it (the realtime-is-fidelity rule).
- **Latency.** Up to 36.9 ms is added on the DMA path (C-AD1, declared).
- **The hooks** (R0447, R0453) stay and change their job: they now top up
  the chain (F-AD12). `guest.c`'s `DRAIN_EVERY` becomes a refill cadence,
  and its value is Gate 3's choice, bounded by D3 and recorded.
- **Code.**
  - `am_audio_rpi4.c/.h` gain the channel, the segments, the hold and the
    producer. The ring, the resampler and the controller are unchanged.
  - A small DMA helper is added, shared in shape with R0440's `dma_reg()`.
    Its unmerged branch is a reference, not a merge: `am_dma_rpi4` is
    re-derived for the Lite CB and the looping chain.
  - `main.c` and `guest.c` change only their prints and the fallback
    banner.
  - No `src/machine` change.
- **Host checks.**
  - A host-buildable unit of the producer's chain logic, with a simulated
    engine: segment selection, the append race (the engine on T or H), the
    hold-buffer update, the counters and the fallback.
  - `tools/check_rpi4_boot_image.sh` learns two clauses: the hold CB's
    self-link, and no `uart0_` call in the producer.
- **Target:** Francesco's validation, batched with the next session, on
  D6's reading.

## Future implications

- The same chain-with-hold pattern serves any future streaming output (a
  PCM/I²S DAC path) at the cost of a different DREQ number.
- Multicore, if it ever comes, can move the producer off Core 0 without
  touching D1–D5.
- R-AD3's measurement (the FIFO's true depth) is a one-line VERIFY that any
  target session can add: the time `EMPT1` takes to set after `ENAB` is
  cleared with a full FIFO.
