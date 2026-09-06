# ADR-0048 — The framebuffer copy leaves Core 0: the Pi 4 display sink's DMA line copy

- **Status:** **PROPOSED, 2026-09-06** — awaiting the blind Gate 2
  review (Opus, the Platform Output owner's review), then Francesco's
  ratification (§6.3: a HAL boundary's implementation changes by ADR;
  the real-time consequence is §4.5.1's).
- **Date:** 2026-09-06.
- **Release:** R0440 (Platform Output — the DMA line copy). Gate 0
  record: `releases/R0440_Display_DMA_Line_Copy/docs/research_gate0.md`
  — F-DM1–F-DM14.
- **Discharges:** **ADR-0047 D3** (ratified: "the copy is off Core 0 or
  halved or both, and the release re-measures busy + output under the
  frozen method") and **C-DN8's disposition** (fired 2026-09-06, owner
  the Platform Output ADR: "remedy on the presentation side"). Performs
  **ADR-0047 D5's** "display release → busy + output re-measure → the
  rule" step.
- **Amends, in place and dated:** **ADR-0044 D3's draw path** — "draws
  each completed Display-Representation line into it" becomes "converts
  each completed line into a staging buffer and a DMA channel copies it
  into the framebuffer"; D3's buffer policy (single-buffered, tear on
  scan-out) and its deferrals (governor, double-buffering, swap) are
  **unchanged**; D5's mapping (XRGB8888, R in the low byte, units →
  columns, vpos → rows) is **unchanged**; D4's VERIFY list gains the
  items in D4 below. Nothing in ADR-0046 changes.
- **Ground truth:** the BCM2711 ARM Peripherals datasheet, chapter 4
  and §1.2.4, and the firmware mailbox property interface — fetched,
  extracted and read this session (Gate 0, family A); the measured
  output cost (`research/Platform_Output_Cost/findings.md`).

## Context

The Pi 4 display sink (ADR-0044 D3, R0436) writes every pixel of every
completed line straight into the VideoCore framebuffer through the
ARM's cached mapping — 912 × 313 × 4 bytes per frame, more than the L2
holds, so the stores miss to DRAM. Measured on the reference target
(two boots, `findings.md`): busy `none` 1.25×, `+fb` 1.18×, `+fb+audio`
1.16-1.17×; and the "efficient" fill — wide, non-volatile stores — cost
the same as the naive one: **the ~6% is bandwidth, not instructions.**
That 6% is the whole gap between the busy machine and the 1.25× line.
ADR-0047 evaluated the alternatives and ratified D3: take the copy off
Core 0 (or halve it, or both) in the display release, then read the
rule. R0439 (D2, the Denise fast path) was measured and not shipped;
the order proceeds here with busy at 1.25×.

The BCM2711 has sixteen DMA channels that load an eight-word control
block from memory and copy by legacy master addresses (Gate 0 F-DM1–
F-DM9); the firmware publishes which channels are the ARM's (F-DM10).
A line is 3,648 bytes; a channel moves it in 128-bit beats while the
core runs the next line's 227 colour clocks. What the core keeps is a
conversion into a buffer that stays in L1 (3.6 KB) and a handful of
register accesses.

## Decisions

### D1 — The draw path: convert into cache-resident staging, DMA into the framebuffer

The Pi 4 sink's `on_line` no longer writes the framebuffer. It converts
the line's `units` colour values with the **unchanged** ADR-0044 D5
mapping into one of **two static staging line buffers** (ping-pong;
each `AM_FB_RPI4_REQ_WIDTH × 4` bytes, 32-byte aligned, in .bss —
ADR-0016 C10, no heap), cleans that buffer to the point of coherency
(`dc cvac` per 64-byte line, `dsb sy` — F-DM11), and arms the channel:
`CONBLK_AD` ← the legacy address of that buffer's control block,
`CS` ← `ACTIVE` (F-DM4/F-DM5). The control block (static, 32-byte
aligned, one per staging buffer, cleaned once after it is written): TI
= `SRC_INC | DEST_INC | SRC_WIDTH | DEST_WIDTH` (128-bit reads and
writes, incrementing, no DREQ, no interrupt, 1D — F-DM6), SOURCE_AD =
`ARM_TO_VC_BUS(staging)`, DEST_AD = `ARM_TO_VC_BUS(framebuffer row)`,
TXFR_LEN = `min(units, width) × 4` bytes (F-DM7), STRIDE = 0, NEXTCONBK
= 0 (one transfer per line — no chain, so a lost line cannot stall the
next). DEST_AD and TXFR_LEN are rewritten per line (they live in the
CB, which is cleaned again after the write — 32 bytes, one cache line).
Before a staging buffer is reused (two lines after it was armed) the
sink polls `CS.ACTIVE == 0` and counts the polls that had to wait
(F-DM12); the count is a diagnostic the stages print, expected 0.

**Why per line, ping-pong, no chain.** Per line because the
representation is published per line (ADR-0037 D5) and the cost model
is per line; two buffers because one line's copy must not race the
next line's conversion; no chain because a control-block list for a
frame would need a frame of staging — which is the DRAM working set
this ADR removes.

### D2 — The channel: the lowest usable full channel, from the firmware's mask

At init the sink asks the firmware for the usable-channel mask (tag
0x00060001, F-DM10) and takes the **lowest set bit among channels
0-6** — the full channels (Table 34's CB, 32-bit addressing, 2D-capable
though 2D is not used). Lite channels (7-10) and DMA4 channels (11-14,
a different CB) are not used; channel 15 is the VPU's (F-DM2). The
driver sets the channel's bit in ENABLE (0xfe007ff0, F-DM8) — idempotent
if the firmware's own statement holds, load-bearing if it does not —
and writes `CS.RESET` once. **If no full channel is usable, the sink
falls back to the direct draw of ADR-0044 D3 and says so on the UART**;
the R-PO measurement is then not the DMA path's, and the capture
reports which path ran.

### D3 — Coherency and ownership of the framebuffer

Once the channel owns the copy, **the ARM never writes the framebuffer
again**: at init, after the mailbox allocate, the sink clean-and-
invalidates the framebuffer range once (`dc civac`, the idiom the
mailbox buffer already uses), so no dirty ARM line can later be evicted
over a DMA'd pixel; `am_fb_rpi4_flush` is kept for the direct-draw
fallback and is a no-op on the DMA path. Scan-out coherency is now the
engine's: it writes RAM through the 0xC000_0000 window the VideoCore
reads (F-DM9) — the same alias the allocate returned. Single-buffered,
tear on scan-out, as ADR-0044 D3 decided; `on_frame` stays a no-op.

### D4 — Bring-up VERIFY (Francesco's, §34.5), added to ADR-0044 D4's list

1. The firmware's mask on this board and firmware, and the channel
   chosen (printed).
2. That the channel accepts the 0xC000_0000 alias for both a .bss
   staging buffer and the framebuffer (a DEBUG readback and the CS
   ERROR bit are printed after the first line).
3. The eight-band capture (R0436's stage, through the DMA path):
   **pixel-identical to R0436's capture** — same colours, same
   line-aligned edges, no seam, no streak. A streak means a coherency
   step is missing (F-DM11); a wrong colour means a mapping regression
   (D5 of ADR-0044 is unchanged — so it would be an addressing error).
4. The stall counter after a full field: expected 0.
5. The R-PO numbers (D5 below).

### D5 — The measurement and its reading rule, pre-declared

One boot, the R-PO stage in its target configuration — `none`, `+fb`
(the DMA sink), `+fb+audio`, `none` — the frozen busy guest, the frozen
R0375 method, the reference configuration (force_turbo, cool,
`throttled=0x0`). This is ADR-0047 D5's "busy + output re-measure",
and the rule that reads it is Francesco's, unchanged:

- **busy + output ≥ 1.25×** (`+fb+audio ≥ 125` with `none` at 125) →
  **RTF-3 CLOSES**; this release freezes.
- **1.24-1.25× (at the line)** → the margin is **Francesco's open,
  recorded decision** (his ruling's third constraint); this release
  freezes as the shipped output path either way (it is not the model),
  and the closure waits for his decision.
- **< 1.24×** → RTF-3 stays open and **Q-DN-COST's evaluation opens**
  (ADR-0047 D4: D2 and D3 delivered and measured, and busy + output
  still short); the 16-bpp lever (F-DM14) is evaluated inside it as the
  presentation-side option before the model side is touched.

No margin revisitation; the busy guest is the referent.

### D6 — Bounds

`src/hal/rpi4/am_dma_rpi4.c/.h` (new — the channel driver: mask query
via the existing mailbox helper, enable, reset, arm, poll; the CB
type), `src/hal/rpi4/am_fb_rpi4.c/.h` (the sink's `on_line`, the
staging buffers and CBs, the init clean-and-invalidate, the fallback,
the stall counter), `src/hal/rpi4/main.c` (the bands stage prints the
channel/DEBUG/stall diagnostics; the R-PO stage reduced to the target
configuration — the `nullfill`/`efficient` research variants removed),
`src/hal/rpi4/CMakeLists.txt` (the new file), `tools/check_rpi4_driver_syntax.sh`
(the new file in the freestanding syntax check, if it enumerates
files), ADR-0044 (D3/D4 annotations), the release folder, the state
file. **No change to `src/machine/`, `include/aminds/`, the host mock,
any frozen suite, the memory map (`mmu.c`), the audio device or the
model's sink boundary.** `sizeof(am_machine_t)` unchanged by
construction (nothing in the model moves).

## Alternatives considered and rejected

- **(A) RGB565 only** (halve the bytes the core writes): halves a
  DRAM-bound cost, does not remove it; amends ADR-0044 D5's mapping for
  an uncertain half. Kept as the next lever (F-DM14), not the first.
- **(B) Map the framebuffer non-cacheable / write-combining and keep
  the direct draw**: every store still goes to DRAM from the core — the
  cost is the traffic, not the cache.
- **(C) A frame-sized back buffer plus one DMA per frame**: the core
  still writes 1.1 MB per frame into DRAM-backed memory — the very
  working set being removed; and it is the double-buffering decision
  ADR-0044 deferred to the pacing release, taken by the back door.
- **(D) DMA4 channels (11-14)**: 40-bit addressing and a different CB
  for no benefit at 1 GB.
- **(E) Interrupt-driven completion**: the channel is idle when polled
  in the expected case (F-DM12 measures it); an interrupt path is more
  machinery than the fact it would report.
- **(F) A chained control-block list per frame**: needs a frame of
  staging (= C) or a per-line re-link that is the per-line arm by
  another name.
- **(G) Do nothing on the presentation side and go to the model
  (Q-DN-COST) first**: inverts ADR-0047 D5's ratified order and §7.3
  (the presentation side has zero fidelity exposure; the model side has
  the most).

## Consequences

- The Pi 4 display path stops charging Core 0 for the framebuffer
  copy; the projection (not a claim) is busy + output at or just above
  1.25×, and D5's rule names each outcome.
- ADR-0044 D3's draw path is amended in place; its buffer policy and
  deferrals stand for the pacing release, which inherits a sink that
  already stages per line (a natural place for a later swap policy).
- A new board-confined driver (`am_dma_rpi4`) exists for any later HAL
  need (audio buffers are SPSC by value per ADR-0046 R2 — no change
  implied).
- If D5's third case fires, Q-DN-COST opens with the presentation side
  exhausted except for 16 bpp, which it evaluates first.

## Future implications

- The pacing release decides double-buffering/swap/governor on top of
  this staging shape; it also owes the display-clock choice (Exec §4.4).
- A Pi 5 (Cortex-A76, RP1) has a different DMA and framebuffer path —
  Roadmap §12's platform boundary; `am_dma_rpi4` is one board behind
  `am_display_sink.h`, exactly as ADR-0008 asks.
- The R-PO instrument's research variants (`nullfill`, `efficient`) are
  retired with this release; their record is `findings.md`.
