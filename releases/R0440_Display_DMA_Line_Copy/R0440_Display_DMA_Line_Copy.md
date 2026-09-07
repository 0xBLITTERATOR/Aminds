# R0440 — Platform Output: the framebuffer copy off Core 0 (the DMA line copy)

**Status:** **CLOSED 2026-09-07 — IMPLEMENTED, MEASURED, NOT SHIPPED.** Gates 0-4 complete on `release/r0440-display-dma-line-copy` (head e6d3fec6, kept, not merged); Gate 5 read the target capture under ADR-0048 D5's pre-declared rule — a REGRESSION (+fb 115 < 118, and below the direct draw's 117): the DMA path is not shipped, the direct draw stays on `main`. The path is CORRECT (bands pixel-identical, coherency VERIFY passed, counters clean); it is slower. ADR-0048 kept (ratified; its D5 not-shipped branch fired). Identifier permanent (§10.1). **Opened 2026-09-06** as ADR-0047 D5's next
step after R0439 (measured, not shipped) and as **C-DN8's disposition**
(ADR-0047 D3, ratified: "the copy is off Core 0 or halved or both, and …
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
to a **BCM2711 DMA channel**; the core's part is 912 cache-resident stores, a
57-line cache clean and exactly three peripheral accesses per line (the
poll's `CS` read, the `CONBLK_AD` write, the `CS` write),
and the DRAM traffic is the DMA engine's, in parallel with the model.
**No machine behaviour changes** — the Display Representation, its
publication and the pixel mapping are untouched; this is the Platform
Output layer's own convention, downstream of the model (§21.3).

## Scope

IN (*as ADR-0048 stands after Gate 2 — this paragraph outranks the ADR
under §11.1 and is swept accordingly*): a Pi 4 DMA channel driver
confined to `src/hal/rpi4/` (channel selection from the firmware's
usable-channel mask, lowest usable **full** channel 0-6; the global
enable written read-modify-write; one 64-byte-aligned control block per
staging buffer; polled, bounded completion — no interrupt; the below-1 GB
check of both ranges); two staging line buffers (ping-pong), each
one line of the granted framebuffer width, converted by the existing
12-bit → XRGB8888 mapping (ADR-0044 D5, unchanged); per line: convert
into the free staging buffer (so the conversion overlaps the previous
line's copy), clean it to the point of coherency, **wait for the channel
to be idle — `CS.ACTIVE == 0` before every `CONBLK_AD` write, bounded,
with stall/timeout/error counters printed, expected zero** — then arm
(CONBLK_AD, CS.ACTIVE|END) with source = the staging buffer's legacy
master address and destination = the framebuffer row's; at init, clean-and-invalidate the
framebuffer range once so no dirty ARM line can later overwrite a DMA'd
pixel, and never write the framebuffer from the ARM again; `on_frame`
stays a no-op (single-buffered, ADR-0044 D3); the R0436 bring-up stage
re-run through the new path (the same eight bands — the visual VERIFY
that the DMA path is pixel-identical to the direct one); the R-PO
measurement stage reduced to its target configuration with the
interleaved thermal controls (`none`, `+fb`, `none`, `+fb+audio`,
`none`) with the DMA sink — **the measurement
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
control blocks are static, 64-byte aligned — the CB's 256-bit requirement
and the cache line's 64). The engines are 30-bit: both ranges must lie
below 0x4000_0000 with `ENABLE.PAGE` at 0 (checked at init, fallback
otherwise). The DMA engine reads and
writes RAM by legacy master addresses (datasheet §1.2.4: 0xC000_0000-
0xFFFF_FFFF, the 1 GB RAM window — "uncached" in the datasheet's own
word, §1.2.3 and chapter 4, on the VideoCore's side; the ARM's caches
are the ARM's to maintain, ADR-0048 D1/D3) — the same alias the
framebuffer allocate already returns and `ARM_TO_VC_BUS` already spells.

## Expected behaviour

On the board: the eight bands appear exactly as R0436's capture (same
colours, same edges, no seam — the DMA path is pixel-identical); the
stall counter reads 0 (a line's DMA of 3.6 KB completes long before the
next line's 227 colour clocks elapse); and the R-PO stage prints its five runs
— `none`, `+fb`, `none`, `+fb+audio`, `none` — with the DMA sink. *Projection, not a
claim, and a RANGE:* what leaves Core 0 is the 1.1 MB/frame working set
and its misses; what stays includes a per-line `dc cvac` + `dsb sy`
that drains the same 3,648 bytes to the point of coherency, whose cost
no source estimates (ADR-0048 D1, C-1). If most of the ~6% goes, busy +
output lands **at or just above the 1.25× line** (busy is 1.25×; the
audio tap's ~0.8% remains) — which is why the reading rule names the
at-the-line case explicitly, and why it also names "measured, not
shipped" (R0439's discipline) if `+fb` on the DMA path does not read
≥ 118 at identical workload.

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
- **Gate 2 (in progress):** attempt 1 blind Opus (2026-09-06) — FAIL,
  "The decision itself is right": 3 blocking (the arm's invariant
  `CS.ACTIVE == 0` before every `CONBLK_AD` write unstated and the
  ping-pong's rationale false under the spec's sequence; "32-bit
  addressing" contradicted by the source — 30-bit engines through the
  `ENABLE.PAGE` 1 GB window, a dependency now decided and checked; an
  A-v inference presented as the source's statement, and the ARM-side
  cache facts unsourced), 8 conditions, 10 minor — all applied
  2026-09-07, each citation re-verified by the author against the stored
  extracts; `docs/gate2_review_attempt1.md`. Attempt 2 blind Opus (2026-09-07) — FAIL, no design fault
  (the sequence re-derived from the call structure and confirmed): 3
  blocking, all citations — ADR-0044 D3 quoted with `am_fb_rpi4.h`'s
  words; "§1.2.4's 'uncached'" wrong (the word is §1.2.3's and chapter
  4's, and names the RAM window this design uses — on the VideoCore's
  side); attempt 1's B-1/B-2 surviving in the Gate 0 record (a
  two-of-three sweep) — 9 conditions (channel reset before the fallback;
  the bands cannot detect a dropped line — counters are the detector;
  the acceptance made numeric, ≥ 118 at identical workload, with the
  not-shipped mechanism; validity tolerance ±1 / none below 124; init
  idempotence; the L1 expectation unsourced; the one-line lag stated;
  a live-register row for the PAGE dependency; PRIORITY 0 recorded), 9
  minor — all applied; `docs/gate2_review_attempt2.md`. **The reviewer's
  disposition: no third blind review; a recorded mechanical verification
  pass instead** — `docs/gate2_verification_pass.md`. **Ratified by Francesco 2026-09-07** ("Ok chiaro, ratifico e vai avanti"; his question — is this multicore? — answered no and recorded in the ADR's status).
- **Gate 3 (2026-09-07, complete):** Opus, branch `release/r0440-display-dma-line-copy` (head e6d3fec6). The driver, the staging sink, the reduced R-PO stage; a host arithmetic test (67 assertions) inside `verify`; two real defects found and fixed (the staging range inverted by the .bss link order; a second init that could leave two masters on the framebuffer); eleven mutations caught; verify 28,752/0. Notes: `docs/gate3_implementation_notes.md`.
- **Gate 4 (2026-09-07, complete):** independent verify 28,752/0; cross images rebuilt with identical hashes; obligations mapped; hand-off. `tests/host/validation_report.md`.
- **Gate 5 (2026-09-07) — NOT SHIPPED.** Target capture `tests/target/01-R0440_target.log`, D5's rule applied: validity OK (none×3 = 125), but **+fb = 115, +fb+audio = 114** — acceptance (+fb ≥ 118) FAILS and the DMA path is a REGRESSION against the direct draw (117/118). Coherency PROVEN (bands pixel-identical to R0436; the R-PO busy display clean; counters stalls/timeouts/errors 0 in every run) — the path is correct, it is slower. Rule read on the direct-draw numbers: busy+output 1.16× < 1.24× → RTF-3 stays open, **Q-DN-COST opens** with 16-bpp as its first presentation-side lever. Not merged; the branch, the DMA driver, the host test and the datasheet extraction kept as measured precedent.
