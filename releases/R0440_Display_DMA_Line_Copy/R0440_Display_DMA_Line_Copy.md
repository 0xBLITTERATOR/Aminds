# R0440 — Platform Output: the framebuffer copy off Core 0 (the DMA line copy)

**Status:** **PLANNED — Gate 0 complete, Gate 1 (ADR-0048) drafted,
Gate 2 (blind Opus) pending; opened 2026-09-06** as ADR-0047 D5's next
step after R0439 (measured, not shipped) and as **C-DN8's disposition**
(ADR-0047 D3, ratified: "the copy is off Core 0 or halved or both, and
the release re-measures busy + output under the frozen method").
**Milestone:** Custom Chipset — the Platform Output track (ADR-0044's
successor); the second Platform Output release for video. **Design
owner:** the Platform Output ADRs (ADR-0044, ADR-0046) — this release's
ADR-0048 amends ADR-0044 D3's *draw path* (how a line reaches the
framebuffer), not its buffer policy, mapping, geometry or boundary.
**Model policy:** Gate 0 flagged a new HAL mechanism (a bus-master DMA
engine driven from the display sink) — **Opus for Gates 2 and 3** (rule
13), recorded under rule 14; Gates 0, 1, 4 on the session's model
(Fable 5.1 — a rule-13 deviation for Gates 0/1, recorded under rule 14);
Gate 5's model stated when it runs. **Ground truth:** the BCM2711 ARM
Peripherals datasheet (chapter 4, DMA Controller; §1.2.4, legacy master
addresses) and the firmware mailbox property interface (Get DMA
channels 0x60001; the framebuffer tags), fetched and read this session
(`docs/research_gate0.md`); the model's own Display Representation
contract (ADR-0037 D5, C-DN8); the measured output cost
(`research/Platform_Output_Cost/findings.md`). Gate 0 record:
`docs/research_gate0.md`.

## Objective

Remove the framebuffer copy from Core 0. Today the Pi 4 display sink
writes every pixel of every completed Display-Representation line
straight into the VideoCore framebuffer through the ARM's cached
mapping: 912 × 313 × 4 bytes per frame, a working set larger than the
L2, so the stores miss and the core spends its time on DRAM traffic —
the **~6% of the busy run** the R-PO measurement attributed to the
display path and showed to be bandwidth-bound (the efficient fill cost
the same as the naive one). After this release the sink converts each
line into a small **cache-resident staging buffer** and hands the copy
to a **BCM2711 DMA channel**; the core's part is L1-resident stores, a
57-line cache clean and three peripheral register accesses per line,
and the DRAM traffic is the DMA engine's, in parallel with the model.
**No machine behaviour changes** — the Display Representation, its
publication and the pixel mapping are untouched; this is the Platform
Output layer's own convention, downstream of the model (§21.3).

## Scope

IN (*as ADR-0048 stands after Gate 2 — this paragraph outranks the ADR
under §11.1 and is swept accordingly*): a Pi 4 DMA channel driver
confined to `src/hal/rpi4/` (channel selection from the firmware's
usable-channel mask, lowest usable **full** channel 0-6; the global
enable; one 32-byte-aligned control block per staging buffer; polled
completion — no interrupt); two staging line buffers (ping-pong), each
one line of the granted framebuffer width, converted by the existing
12-bit → XRGB8888 mapping (ADR-0044 D5, unchanged); per line: convert
into the free staging buffer, clean it to the point of coherency, arm
the channel (CONBLK_AD, CS.ACTIVE) with source = the staging buffer's
legacy master address and destination = the framebuffer row's; before
reusing a buffer, wait for the channel to be idle (a stall counter is
kept and printed — expected zero); at init, clean-and-invalidate the
framebuffer range once so no dirty ARM line can later overwrite a DMA'd
pixel, and never write the framebuffer from the ARM again; `on_frame`
stays a no-op (single-buffered, ADR-0044 D3); the R0436 bring-up stage
re-run through the new path (the same eight bands — the visual VERIFY
that the DMA path is pixel-identical to the direct one); the R-PO
measurement stage reduced to its target configuration (`none`,
`+fb`, `+fb+audio`, `none`) with the DMA sink — **the measurement
ADR-0047 D5 names**; the pre-declared reading rule (ADR-0048 D5); the
ADR-0044 D3 annotation.

## Exclusions

The 16-bit framebuffer (RGB565 — ADR-0044 D5's mapping and
`AM_FB_RPI4_REQ_DEPTH`): recorded as the next lever if this release's
measurement falls short, not taken now (the target configuration
directly; halving bytes the DMA engine moves is not a Core 0 saving);
double-buffering, the swap policy and the governor (ADR-0044 D3's
deferrals — the pacing release's); interlace field alternation
(ADR-0044 D5); the audio path (ADR-0046); DMA4 channels (11-14) and
Lite channels (7-10); interrupt-driven completion; any change to
`src/machine/`, `include/aminds/` or the host mock (the model side is
untouched by construction); the RTF-3 closure decision itself (the rule
is applied, not revisited).

## Constraints

§7.3 (Historical Fidelity first: nothing in the model moves; the
representation reaches the screen unchanged, tear-on-scan-out as
before), §6.4 (every DMA register, bit and address from the datasheet as
read; every VERIFY named), §7.2 (every constant explained), §6.5;
ADR-0008 (board code confined to `src/hal/rpi4/`; the board-agnostic
boundary `am_display_sink.h` unchanged); ADR-0044 D3/D5 (buffer policy
and mapping unchanged); ADR-0016 C10 (no heap — staging buffers and
control blocks are static, 32-byte aligned). The DMA engine reads and
writes RAM by legacy master addresses (datasheet §1.2.4: 0xC000_0000-
0xFFFF_FFFF, the 1 GB uncached window) — the same alias the framebuffer
allocate already returns and `ARM_TO_VC_BUS` already spells.

## Expected behaviour

On the board: the eight bands appear exactly as R0436's capture (same
colours, same edges, no seam — the DMA path is pixel-identical); the
stall counter reads 0 (a line's DMA of 3.6 KB completes long before the
next line's 227 colour clocks elapse); and the R-PO stage prints
`none`, `+fb`, `+fb+audio` with the DMA sink. *Projection, not a
claim:* the display path's ~6% falls to well under 1% of the run, so
busy + output lands **at or just above the 1.25× line** (busy is 1.25×;
the audio tap's ~0.8% remains) — which is why the reading rule below
names the at-the-line case explicitly.

## Completion criteria

Gate 0 (done); Gate 1 (ADR-0048 + `specs/dma_line_copy.md`); Gate 2
(blind Opus; ratification — Francesco's); Gate 3 (the driver, the sink,
the stages; host: the freestanding syntax check, the model suites
unchanged and green, the host mock green; cross build green); Gate 4
(verify; bounds audit; the hand-off); **the target session (Francesco's,
one boot): the bands capture + the R-PO numbers**; Gate 5 (the rule
applied — ADR-0048 D5 — then freeze; the state file's RTF-3 row).

## Machine configuration baseline (Manifest §10.2)

Unchanged.

## Gate plan

- **Gate 0 (2026-09-06, complete):** `docs/research_gate0.md`.
- **Gate 1 (2026-09-06, complete):** `docs/adr/0048-display-dma-line-copy.md`
  (PROPOSED), `specs/dma_line_copy.md`.
- **Gate 2:** blind Opus (the Platform Output owner's review), then
  ratification.
- **Gate 3:** Opus, release branch.
- **Gate 4:** verify; bounds; hand-off.
- **Target session:** Francesco.
- **Gate 5:** the rule, then freeze.
