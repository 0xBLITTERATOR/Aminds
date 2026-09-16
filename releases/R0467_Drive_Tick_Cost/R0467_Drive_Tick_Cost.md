# R0467 — The per-CCK drive tick costs the audio its margin

**OPENED 2026-09-16** under Manifest §28.3, on Francesco's decision the same
day, out of **R0463's Gate 4 board half**. Owner: the **Platform Output**
track, with **R0462** as the source of the change.

## The finding

Inside the D8 window **[prime, t = 60 s]** — the window ADR-0059 `:225`
declares *"never contains a stop"* — the audio path's own pre-declared
instrument reads, on the board:

| counter | R0454's board logs (same Kickstart path, no SD path) | 2026-09-16 |
|---|---|---|
| `dma_hold_episodes` | **0** | **14** (and 17 on a second boot) |
| `dma_late_links` | **0** | **35** (38) |
| `min_fresh_segments` | **4** | **0** |
| `max_producer_gap_us` | **145–147** | **404–420** |

R0454's figures are from its own committed target logs
(`releases/R0454_Audio_DMA_Delivery/tests/target/05-R0454a2_bootA_ks_target.log:122`,
`09-R0454a3b_boot4_ks_d8.log:43`). The 2026-09-16 figures are in
`releases/R0463_SD_Storage_Path/docs/gate4_board/uart_boot2_attempt3_written.txt`.

**Nothing was audible** — `fifo_empty_drains=0`, `underruns=0`, `dma_errors=0`,
`window_drops=0` throughout. What is gone is the **margin**: the queue's
freshest-segment floor fell from 4 to 0, meaning the chain reached the point of
having nothing queued ahead of it.

## Why it is not R0463's

1. **The load stop precedes the prime** (ADR-0059 `:219-220`: *"Because the
   load precedes the prime, the governor and the ADR-0056 D8 counters start
   after it"*), so it is outside the window by construction.
2. **The write-back is fenced out of the window in the code itself** —
   `_Static_assert(AM_KS_WRITEBACK_FIRST_SECONDS > AM_KS_D8_RUN_END_SECONDS)`
   at `src/hal/rpi4/main.c:1085`, 65 > 60.
3. **The control is in the same captures.** The R0447 scale and R0459 music
   stages, which run with no diskette in the drive, read
   `dma_hold_episodes=0 dma_late_links=0 min_fresh_segments=6` on the very same
   boots. Only the Kickstart stage — the one with a medium in DF0 — degrades.

## What it is, and the repair is already written down

`am_bus.c:127-128` calls `am_drive_tick` **on every colour clock**, and the
comment beside it says so in advance:

> *"…about 3.5 million times a second, **even with the motor off**. That cost
> is ADR-0061 D4.6's, measured at Gate 4 against RTF-3 ≥ 1.15×, with
> event-sampled pins as the named fallback if it fails."*

`am_drive_tick` itself has no gate on medium or motor: past the
never-initialised guard it increments its own clock, samples the pins and
evaluates every edge, always (`src/machine/am_drive.c:675-760`).

**ADR-0061 D4.6 names the repair**: *"event-sampled pins as the fallback"*, and
states its cost — *"engaging the fallback is an **amendment with its own Gate
2**"*. This release executes that, rather than inventing anything.

## The honest part: the criterion that should have caught this was never read

D4.6 made **RTF-3 ≥ 1.15×** the single go/no-go for exactly this cost, to be
read at R0462's Gate 4 on the standard image. **That reading has never been
taken** — it is still among the board items owed to Francesco. The cost
surfaced anyway, through a different instrument, inside a protected window.

RTF-3 should be taken at the same sitting as this release's own measurement,
as confirmation. **It is not a precondition for opening this release**: the
board evidence above is direct and already sufficient to act on.

## What this release owes

- **Gate 0:** what the event-sampled design must observe to stay faithful —
  the motor latch at SEL0*'s falling edge, the step pulse, the index, rotation
  — given that rotation genuinely needs a clock (D4.6's own "Why").
- **ADR-0061 Amendment A1**, blind-reviewed at Gate 2, then Francesco's to
  ratify.
- **The bar:** on the board, inside [prime, t = 60 s], `dma_hold_episodes` and
  `dma_late_links` back to **0** and `min_fresh_segments` back to **≥ 4**, with
  RTF-3 ≥ 1.15× read beside them — and R0462's disk behaviour unchanged, proven
  by its own suites and by the Kickstart run still booting AmigaDOS off the
  diskette with `bad_sectors=0`.

## Status

**OPEN, Gate 0 not started.**
