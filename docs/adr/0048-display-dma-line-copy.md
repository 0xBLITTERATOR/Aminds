# ADR-0048 — The framebuffer copy leaves Core 0: the Pi 4 display sink's DMA line copy

- **Status:** **PROPOSED — attempt 2, 2026-09-07**, after the blind
  Gate 2 review of attempt 1 (FAIL: B-1..B-3, C-1..C-8, m-1..m-10 —
  `releases/R0440_Display_DMA_Line_Copy/docs/gate2_review_attempt1.md`;
  every finding applied, each source citation re-verified by the author
  against the stored extracts). Awaiting the second blind review, then
  Francesco's ratification (§6.3: a HAL boundary's implementation changes by ADR;
  the real-time consequence is §4.5.1's).
- **Date:** 2026-09-06.
- **Release:** R0440 (Platform Output — the DMA line copy). Gate 0
  record: `releases/R0440_Display_DMA_Line_Copy/docs/research_gate0.md`
  — F-DM1–F-DM15.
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
  extracted, stored in the release's `docs/sources/` and read (Gate 0,
  family A); the measured output cost
  (`research/Platform_Output_Cost/findings.md`). **The ARM-side facts
  this ADR rests on** — `dc cvac` / `dc civac` by virtual address, the
  Point of Coherency, the 64-byte line stride, the `dsb` ordering — are
  the Arm Architecture Reference Manual's (DDI 0487, Manifest §4.3.1 as
  amended 2026-08-25, the ground truth `src/hal/rpi4/mmu.c` already
  cites) and are used here exactly as R0436 used and **verified on the
  board** them (`am_fb_rpi4_flush`: the first bands capture showed the
  torn streaks the clean removed). The datasheet is silent on ARM cache
  maintenance; nothing in it states that the legacy DMA masters snoop
  the ARM caches, and §1.2.4's "uncached" is the VPU L2's, so this ADR
  ASSUMES non-coherence (the conservative assumption) and D4 keeps
  "is a clean to the PoC sufficient for this master" as a VERIFY.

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

The Pi 4 sink's `on_line` no longer writes the framebuffer. Per line:

1. **Convert** the line's `units` colour values — clamped to the
   granted width AND to `AM_FB_RPI4_REQ_WIDTH`, the staging buffers'
   own size (the boundary header promises no `units` bound; a wider
   granted mode must not overrun .bss) — with the **unchanged** ADR-0044
   D5 mapping into the free one of **two static staging line buffers**
   (ping-pong; each `AM_FB_RPI4_REQ_WIDTH × 4` bytes, **64-byte
   aligned**, in .bss — ADR-0016 C10, no heap). Plain stores: the
   buffer is 3.6 KB and stays cache-resident across frames.
2. **Clean** that buffer to the point of coherency (`dc cvac` per
   64-byte line over the converted bytes, then `dsb sy`); write the
   buffer's control block's two per-line words (DEST_AD, TXFR_LEN) and
   clean the CB (one 64-byte line — the CBs are 64-byte aligned too, so
   no CB or staging buffer shares a cache line with another).
3. **Wait for the channel to be idle — the arm's invariant:
   `CS.ACTIVE == 0` before EVERY `CONBLK_AD` write.** `ACTIVE` is a
   property of the CHANNEL (cleared "at the end of the complete DMA
   transfer, i.e. after a NEXTCONBK = 0x0000_0000 has been loaded"),
   so this wait is for the PREVIOUS line's transfer; the datasheet's
   start protocol is "writing the address of a CB structure into the
   CONBLK_AD register and then setting the ACTIVE bit", and the only
   permission it gives to alter a live descriptor is "when the DMA is
   paused" — a `CONBLK_AD` write while ACTIVE is never licensed. The
   wait is **bounded** (an iteration cap sized to several lines' worth
   of the generic timer); on expiry the sink counts it, drops the line,
   and switches to the direct-draw fallback (D2) for the rest of the
   run — a stalled channel must not hang the one target session. A
   read barrier (`dsb`) follows the last `CS` read before the next
   line's RAM stores (datasheet §1.3). `CS.ERROR` is sampled on this
   same poll and counted (§4.4: an errored transfer clears ACTIVE, so
   without the sample a failed line would be invisible).
4. **Arm**: `CONBLK_AD` ← the legacy address of that buffer's CB;
   `CS` ← `ACTIVE | END` (END is write-1-to-clear; writing it clears
   the previous transfer's flag). Completion is not awaited here.

**Why two buffers, and why the wait sits where it does.** The wait is
immediately before the arm, AFTER the conversion and the clean — so the
conversion of line N overlaps the copy of line N−1, and the copy gets
the model's whole line time plus the conversion time to finish. That
overlap is the second buffer's only reason: with the wait placed
before the conversion, one buffer would be exactly as safe and the
second would be state without a reason (§7.2). Per line rather than
per frame because the representation is published per line (ADR-0037
D5) and the cost model is per line; no chain (`NEXTCONBK = 0`) because
a control-block list for a frame would need a frame of staging — the
DRAM working set this ADR removes — and a lost line must not stall the
next.

The control block (Table 34, static, one per staging buffer): TI =
`SRC_INC | DEST_INC | SRC_WIDTH | DEST_WIDTH` (128-bit reads and
writes — "the address will increment by 4, if DEST_WIDTH=0 else by
32"; incrementing; no DREQ; no interrupt; linear mode), SOURCE_AD =
`ARM_TO_VC_BUS(staging)`, DEST_AD = `ARM_TO_VC_BUS(framebuffer row)`,
TXFR_LEN = `n × 4` bytes (linear mode; 3,648 < 2¹⁶; a zero length is
guarded out — the bus never delivers an empty line, `am_bus.c`'s own
`units > 0` guard, and the full-channel table is silent on zero),
STRIDE = 0, NEXTCONBK = 0. **Alignment:** the CB must be 256-bit
aligned (the datasheet's requirement); source and destination need no
alignment ("The DMA can deal with byte aligned transfers and will
minimise bus traffic by buffering and packing misaligned accesses") —
the allocate requests 16-byte alignment and rows are `base + vpos ×
3648`, and 3,648 = 57 × 64 so every row and staging line is cache-line
aligned from a 64-byte-aligned base. **Completion semantics, recorded:**
`ACTIVE == 0` means the transfer completed, not that every write has
been acknowledged; `WAIT_FOR_OUTSTANDING_WRITES` is left clear — the
ARM never reads the framebuffer and successive lines target different
rows, so nothing depends on write landing order.

**What is and is not removed from Core 0 (C-1, stated honestly).**
Removed: the 1.1 MB/frame working set — its read-for-ownership misses,
write-backs and cache pollution. Kept: 912 L1-resident stores, three
peripheral accesses and one poll per line — **and a per-line `dc cvac`
+ `dsb sy` that is a synchronous drain of 3,648 bytes to the PoC**, the
same byte count the direct draw wrote, whose cost no stored source
estimates. The measured ~6% is more than a write drain, so the
projection is that most of it goes; but it is a range, and D5's
measurement is its arbiter. If the drain proves to dominate, the
mitigation is alternative (I) — 2D-mode batching of N lines per CB,
one barrier per N — recorded as the next lever beside 16 bpp.

### D2 — The channel: the lowest usable full channel, from the firmware's mask; the 1 GB window it addresses

At init — **after the framebuffer allocate's output words have been
latched into `am_fb_rpi4_t`**, because the property-message helper has
ONE static buffer (`g_mbox`) and a second message would overwrite the
geometry the sink reads back from it (§16.3: stated, not left to be
discovered) — the sink asks the firmware for the usable-channel mask
(tag 0x00060001) and takes the **lowest set bit among channels 0-6**:
the "full" channels — Table 34's control block, 2D-capable (not used),
**30-bit engines**: the datasheet's own words are "the 30-bit DMA
engines (DMA0-6)", which reach RAM through **the 1 GB legacy window
0xC000_0000-0xFFFF_FFFF positioned by `ENABLE.PAGE` (bits 27:24, reset
0)**: "( page<<30 | addr[29:0] )". Lowest-first prefers channel 0 on
purpose: "DMA channel 0 and 15 are fitted with an external 128-bit 8
word read FIFO. This enables efficient memory to memory transfers to
be performed" — a mask without bit 0 costs that FIFO (recorded, not a
failure). Lite channels (7-10, Table 35, no STRIDE) and DMA4 channels
(11-14, Table 36's 40-bit split CB) are not used; channel 15 is the
VPU's.

**A load-bearing platform dependency, decided rather than assumed:**
this release requires PAGE to stay at its reset value 0 and **both the
staging buffers and the granted framebuffer to lie below
0x4000_0000** — `ARM_TO_VC_BUS` masks with `0x3FFFFFFF`, so an address
above 1 GB would not fault, it would alias into the wrong RAM. On the
measured board the framebuffer is at 0x3EADD000 and .bss at the low
load address. Gate 3 checks both bounds at init
(`base + height × pitch ≤ 0x40000000`, and the staging block's end)
and falls back to the direct draw if either fails; D4 prints the two
bus addresses. **`ENABLE` (0x7e007ff0) is written read-modify-write**
— its upper bits hold PAGE/PAGELITE and the other channels' enables,
and "Disabling whilst the DMA is operating will be fatal" — setting the
chosen channel's bit (idempotent if the firmware's "has enabled all the
usable DMA channels" holds, load-bearing if it does not). Then
`CS.RESET` once, and the DEBUG error flags cleared once (they are
write-1-to-clear and would otherwise report a previous user's error as
ours).

**If no full channel is usable, or a bound fails, or the bounded wait
expires, the sink falls back to the direct draw of ADR-0044 D3 and says
so on the UART**; the R-PO measurement is then not the DMA path's, and
the capture reports which path ran.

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

1. The firmware's mask on this board and firmware, the channel
   chosen, and **the two bus addresses** (staging block, framebuffer)
   with the below-1 GB check's result (printed).
2. That the channel accepts the 0xC000_0000 alias for both a .bss
   staging buffer and the framebuffer (a DEBUG readback and the CS
   ERROR bit are printed after the first line), **and that a clean to
   the PoC is sufficient for this master** — the bands capture is that
   proof (a streak = a coherency gap).
3. The eight-band capture (R0436's stage, through the DMA path):
   **pixel-identical to R0436's capture** — same colours, same
   line-aligned edges, no seam, no streak. A streak means a coherency
   step is missing (F-DM11); a wrong colour means a mapping regression
   (D5 of ADR-0044 is unchanged — so it would be an addressing error).
4. The stall, timeout and error counters — **reset per run** and
   printed after the bands field and after each R-PO configuration:
   expected 0, 0, 0.
5. The R-PO numbers (D5 below).

### D5 — The measurement and its reading rule, pre-declared

One boot, the R-PO stage in its target configuration **with the
interleaved thermal controls the instrument already has** — `none`,
`+fb` (the DMA sink), `none`, `+fb+audio`, `none` — the frozen busy
guest, the frozen R0375 method, the reference configuration
(force_turbo, cool, `throttled=0x0`). This is ADR-0047 D5's "busy +
output re-measure".

**Validity first (the condition-trigger discipline):** the three `none`
controls must be flat and at 125; if they decay or differ, the block
is void and re-run, and no case below fires.

**The release's own acceptance, read before the rule:** `+fb` with the
DMA sink must be **better than the frozen direct-draw figure** (118
naive / 117 efficient, `findings.md`), with the bands pixel-identical
and the counters at zero. **If it is not better, the DMA path is not
shipped** — R0439's discipline: the sink keeps the direct draw (the D2
fallback shape), the release is recorded as implemented, measured, not
shipped, and the rule below is read on the direct-draw numbers as they
stand.

**Then the rule — Francesco's, unchanged:**

- **busy + output ≥ 1.25×** (`+fb+audio ≥ 125` with the controls at
  125) → **RTF-3 CLOSES**; this release freezes.
- **1.24-1.25× (at the line)** → the margin is **Francesco's open,
  recorded decision** (his ruling's third constraint), taken first;
  **Q-DN-COST's trigger is conditionally met** (ADR-0047 D4 names "or
  at the line") and is resolved by that decision. This release freezes
  as the shipped output path (its own acceptance above is what it
  owes), and the closure waits.
- **< 1.24×** → RTF-3 stays open and **Q-DN-COST's evaluation opens**
  (ADR-0047 D4: D2 and D3 delivered and measured, and busy + output
  still short); the 16-bpp lever (F-DM14) and the 2D-batching lever
  (alternative (I)) are evaluated inside it as the presentation-side
  options before the model side is touched.

No margin revisitation; the busy guest is the referent.

### D6 — Bounds

`src/hal/rpi4/am_dma_rpi4.c/.h` (new — the channel driver: mask query
via the existing mailbox helper, enable, reset, arm, poll; the CB
type), `src/hal/rpi4/am_fb_rpi4.c/.h` (the sink's `on_line`, the
staging buffers and CBs, the init clean-and-invalidate, the below-1 GB
checks, the fallback, the stall/timeout/error counters; **the header's
`am_fb_rpi4_flush` contract changes** — a no-op on the DMA path, the
fallback's clean otherwise — and says so), `src/hal/rpi4/main.c` (the bands stage prints the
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
- **(H) The VideoCore scaling a narrower framebuffer** (ADR-0047 D3's
  third option): a 456-wide buffer for lores content halves the bytes
  — but the granted mode is one per boot, the representation is 912
  hires periods wide by contract (ADR-0044 D5's geometry), hires
  content needs all 912, and the saving would be on the engine's side
  once the copy is DMA's. Answered: not taken; it would amend D5's
  geometry for a Core 0 saving of zero on this design.
- **(I) 2D-mode batching — N lines per control block** (TDMODE,
  YLENGTH = N, XLENGTH = line bytes, destination stride `pitch −
  n × 4`, source stride 0): the full channels support it and it is
  the exact mitigation for the per-line drain (C-1) — one barrier and
  three register accesses per N lines — at the price of N × 3.6 KB of
  staging and N lines of latency. **Considered and DEFERRED, not
  rejected**: the per-line shape is measured first; (I) is the next
  lever if the drain dominates, and it does not have (C)/(F)'s
  frame-of-staging problem because N is bounded.
- **(J) Non-cacheable staging** (to avoid the clean): the arm still
  needs the `dsb` for the writes to be observable, and it makes the
  912 conversion stores uncached — the very cost this release removes.
  Rejected.

## Consequences

- The Pi 4 display path stops charging Core 0 for the framebuffer's
  DRAM working set; the projection (not a claim, and a RANGE — the
  per-line drain's cost is unmeasured, D1) is busy + output at or just
  above 1.25×, and D5's rule names each outcome, including "measured,
  not shipped".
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
