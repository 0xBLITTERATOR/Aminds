# ADR-0049 — The Pi 4 framebuffer goes 16-bit (RGB565): halve the store bandwidth the display cost is bound by

- **Status:** **PROPOSED, 2026-09-07** — awaiting the blind Gate 2
  review (Opus, the Platform Output owner's review) and then Francesco's
  ratification. Real-time execution is Historical Fidelity (Manifest
  §4.5.1) and the authority over it is his (§6.3; Preface).
- **Date:** 2026-09-07.
- **Release:** R0441 (Platform Output — the 16-bpp framebuffer). Gate 0
  record: `releases/R0441_Display_16bpp/docs/research_gate0.md` —
  F-16-1…F-16-5.
- **Discharges:** the first presentation-side lever ADR-0047 D5 named
  for Q-DN-COST ("16-bpp evaluated first, presentation side, before the
  model side is touched"), and Francesco's decision of 2026-09-07 to
  take **Lever A first** for the three reasons in
  `research/Platform_Output_Cost/lever_comparison.md` (§7.3 fidelity
  first; it is the lever D5 already names first; it buys the real number
  cheaply).
- **Amends, in place and dated:** **ADR-0044 D4** (the chosen depth:
  32-bit XRGB8888 → 16-bit RGB565, and its VERIFY list gains D2's items)
  and **ADR-0044 D5** (the colour mapping: the 4→8 `c|c<<4` expansion →
  the 4→5 / 4→6 bit-replication expansion of D1). D5's geometry
  (units→columns, vpos→rows, progressive), the host mock as the Gate 4
  boundary instrument, and single-buffering + the deferrals (ADR-0044 D3)
  are **unchanged**. The board-agnostic boundary `am_display_sink.h` is
  **untouched** — this changes the Pi 4 framebuffer's own pixel format,
  nothing the model sees.
- **Ground truth:** the firmware mailbox property interface (Set depth
  0x48005, Set pixel order 0x48006 — BGR/RGB; stored under R0440's
  `docs/sources/`), and arithmetic; the measured display cost
  (`findings.md`) and the lever comparison.

## Context

RTF-3's target is busy + output ≥ 1.25×. Measured on the reference
config: busy `none` 1.25×, busy + output 1.16× — a ~6-7% erosion, and
the R-PO measurement showed it is **memory-bandwidth-bound** (the
efficient batchable fill cost the same as the naive per-pixel one). Two
ratified recovery levers were spent as regressions: R0439 (D2, Denise
fast path) and R0440 (D3, the DMA line copy — routing the bytes through
a DRAM-backed staging buffer made it *worse*, the traffic crossing DRAM
twice). E1 was closed. The two remaining levers were compared
(`lever_comparison.md`): **Lever A**, 16-bpp — halve the framebuffer
bytes on the direct draw, zero fidelity exposure, projected ~1.20×; and
**Lever B**, Denise's in-window per-CCK cost (Q-DN-COST) — the largest
item but the riskiest work in the project, and its measured target sits
on a degenerate (uniform-playfield) guest. Francesco chose A first.

## Decisions

### D1 — The colour mapping: 12-bit 4:4:4 → RGB565 by bit replication

The Display Representation's 12-bit colour (4 bits per channel) expands
to RGB565 (R:5, G:6, B:5) by replicating the high bits into the vacated
low bits — the 4→8 `c|c<<4` expansion of ADR-0044 D5 generalised to 5
and 6 bits, the exact expansion stated so it is not magic (§7.2):

```
r5 = (r4 << 1) | (r4 >> 3);
g6 = (g4 << 2) | (g4 >> 2);
b5 = (b4 << 1) | (b4 >> 3);
pixel16 = (uint16_t)((r5 << 11) | (g6 << 5) | b5);
```

`0x0 → 0`, `0xF → all-ones`, an even spread. **Lossless for OCS
(F-16-2):** the per-channel expansions are injective, so the 4096 OCS
colours map to 4096 distinct RGB565 values — no colour is lost or
merged, and the panel never showed more than OCS anyway. This is why
Lever A carries no §7.3 fidelity cost. A new function
`expand_12_to_rgb565` replaces `expand_12_to_xrgb8888` in the sink's
draw path; the arithmetic is asserted host-side (D3).

### D2 — Depth 16 requested; the granted format re-verified on the board (ADR-0044 D4's list, extended)

The sink requests **depth 16** (Set depth 0x48005) and pixel order (Set
pixel order 0x48006). Three things the firmware DECIDES are a bring-up
VERIFY (Francesco's, §34.5), exactly as R0436's 32-bit depth and
byte order were:

1. **The granted depth**, read back — Set-depth "may be the previous
   depth or 0 for unsupported". If it is not 16, the sink **falls back
   to 32-bit XRGB8888** (the shipped behaviour today), records it on the
   UART, and the R-PO measurement for R0441 is void (a new session).
2. **The granted pitch.** The natural pitch at 912×16bpp is **1,824
   bytes** (912×2). The draw path uses the *granted* pitch, never
   `width×2`; the whole-framebuffer flush is over `height × pitch`, so a
   pitch that is 16-aligned but not 64-aligned is harmless for the
   direct draw (no per-row cache-line dependency; the DMA path that
   would have cared is not shipped). Printed and confirmed.
3. **The in-memory byte/bit order.** R0436 found the firmware laid R in
   the LOW byte at 32-bpp despite a request for pixel order RGB; the
   analogous 16-bit question — RGB565 vs BGR565, R in bits 15:11 or 4:0
   — is settled ONLY by the eight-band capture (a red band showing blue
   is the R/B swap, R0436's own tell). The sink ships the D1 packing and
   a one-line `#define` selects the swap if the board demands it, as
   R0436's byte order was a one-line fact.

### D3 — The Pi 4 framebuffer's format contract is updated; the boundary and the host mock are not

`am_fb_rpi4.h`'s documented format contract changes:
`AM_FB_RPI4_REQ_DEPTH 32u /* XRGB8888 */` → `16u /* RGB565 */`, and the
header states the new pixel layout. **A host test of `expand_12_to_rgb565`
is added** (the mapping is arithmetic and host-testable — R0440's
precedent), asserting the four sample colours and the injectivity of
each channel's expansion. **The board-agnostic boundary
`am_display_sink.h` is unchanged** (12-bit lines in), and **the host
mock `tests/machine/test_display_sink.c` is unchanged** — it byte-checks
the LINES reaching the sink against `am_chipset_display_line`, which is
the boundary, not the board's pixel format. Future consumers (the pacing
release, any DMA revival) read the format from the granted geometry
(the depth/pitch fields of `am_fb_rpi4_t`), never a hardcode — so the
format contract is a struct fact, not a scattered constant.

### D4 — Pre-declared target acceptance (Francesco's), and the failure branch

**Acceptance for R0441's target session:** on the reference config, busy
guest, frozen R0375 method, the R-PO stage — **`+fb16+audio ≥ 120`**.
Francesco's terms: `none = 125` and `+fb32+audio = 117` (the efficient-
fill 32-bpp display+audio reference; the measured `+fb+audio` direct was
116-117), so `≥ 120` requires 16-bpp to recover **at least half** of the
32-bpp fb erosion. Validity first (the standing discipline): the `none`
controls must be flat within ±1 and none below 124, or the block is void
and re-run in a new session.

**Failure branch:** `+fb16+audio < 120` → **not shipped** (R0439/R0440's
discipline: the release recorded as implemented, measured, not shipped;
the shipped sink stays 32-bpp XRGB8888), and the **byte-proportionality
hypothesis is reopened** — the R0441 finding would then be that halving
the bytes did NOT halve the display cost, which is itself a datum about
where the cost lives (a fixed per-pixel term, or the read side, or the
scan-out), recorded for Q-DN-COST and the pacing release.

### D5 — The final rule reading after R0441's session (Francesco's, unchanged)

After the acceptance above passes, read the RTF-3 rule on `+fb16+audio`:

- **≥ 1.25×** → RTF-3 closes; R0441 freezes.
- **1.24-1.25× (at the line)** → **Francesco's own open, recorded margin
  decision**, taken first; this release freezes as the shipped output
  path either way.
- **~1.20× (below the line, as projected)** → **Q-DN-COST opens** — with
  **the representative busy guest (D6)** and Lever B's own ADR; a
  *smaller* den_tick cut than the ~25% projected on the degenerate guest
  then has to close a smaller gap. No margin revisitation; the busy guest
  is the referent.

### D6 — Lever B's pre-code prerequisite: the representative busy guest, authored in parallel

While R0441 (Lever A) is implemented (its Gate 3), and **not gating it**,
a Research activity authors a **representative busy guest** — real
bitplane data across a full frame (BPL1MOD −40, or a per-frame BPL1PT
reload, so the playfield is NON-uniform, unlike the current guest whose
BPL1MOD 0 leaves it uniform from the fifth open line, F-2) — with its own
committed golden under the frozen `am68k_timed_check` harness. **Lever B
(Q-DN-COST) stays CLOSED TO CODE** until its pre-code re-measure of
`den_tick`'s in-window cost on THIS guest exists: the current 194
cyc/CCK was measured with Denise's colour shortcut active on a uniform
playfield and understates a real bitmap. B's ADR is drafted only after
that number is in hand.

### D7 — §4.5.1 fallbacks: recorded, NOT opened

If A + B together still leave busy + output below 1.25× (and the margin
is not Francesco's to accept), the levers that remain are all Manifest
§4.5.1 decisions — his, not the engineering flow's — and are recorded
here as options so the ladder is legible, **none opened now**: revising
the 1.25× criterion; giving up strict real-time execution; `arm_freq`
above 1.5 GHz (buys margin at the cost of reproducibility, §30.11, and
of thermals); or a faster reference board (Roadmap §12's platform
boundary). They live in the live register with Francesco as owner and
"A + B measured and still short" as the trigger.

### D8 — Bounds

`src/hal/rpi4/am_fb_rpi4.c/.h` (the `expand_12_to_rgb565` function
replacing `expand_12_to_xrgb8888` in the draw path; `AM_FB_RPI4_REQ_DEPTH`
and the format-contract comment; the depth/pitch/byte-order VERIFY
diagnostics; the fall-back-to-32bpp path), `src/hal/rpi4/main.c` (the
bands stage and the R-PO stage print the granted depth/pitch/order and
the acceptance/rule text of D4/D5), a new host test under the release's
`tests/host/`, `tools/check_rpi4_driver_syntax.sh` (the host test in
`verify`, if it enumerates), ADR-0044 (D4/D5 annotations), the release
folder, the state file. **No change to `src/machine/`,
`include/aminds/`, the host mock, `mmu.c`, the audio device, or the sink
boundary.** `sizeof(am_machine_t)` unchanged by construction.

## Alternatives considered and rejected

- **(A) 16-bpp via the R0440 DMA path** (halve the bytes the *engine*
  moves): R0440 measured the DMA staging path as a regression; halving
  its bytes still crosses DRAM twice and still pays the synchronous
  drain. The whole point of Lever A is to write half as many bytes *on
  the direct draw*. Rejected.
- **(B) A palette / CLUT (8-bpp)**: quarter the bytes, but OCS COLOR00
  changes per period (the Copper rewrites it mid-frame), so a fixed
  palette cannot represent the Display Representation without per-line
  palette swaps — machinery the VideoCore path does not cheaply offer,
  and a fidelity risk (colour quantisation) 16-bpp does not have.
  Rejected; 16-bpp is lossless and simpler.
- **(C) RGB555 / a 15-bit format**: one fewer green bit for no bandwidth
  gain over 16-bit (both are 2 bytes/pixel). RGB565 uses the spare bit
  for green, the channel the eye is most sensitive to. Rejected.
- **(D) Do Lever B (Q-DN-COST) first**: the riskiest work in the
  project, on a degenerate measured target; §7.3 and the cheap-
  information argument both put A first (`lever_comparison.md`).
  Deferred behind A, not rejected.

## Consequences

- The Pi 4 framebuffer becomes RGB565; the direct draw writes half the
  bytes; the projection (a range, the target session is the arbiter) is
  busy + output ~1.20× — half the gap, at zero fidelity cost.
- ADR-0044 D4/D5 are amended in place and dated; the pacing release
  inherits a 16-bpp framebuffer as its starting format (its double-
  buffering and swap decisions are unaffected — still deferred).
- The representative busy guest (D6) is authored in parallel; it also
  improves every future RTF measurement, not only B's.
- The §4.5.1 ladder (D7) is legible and owned, opened by nobody until
  A + B are measured and short.

## Future implications

- If the target shows halving the bytes did NOT halve the cost (D4's
  failure branch), the display cost is not purely write-bandwidth — a
  finding that redirects both Q-DN-COST and the pacing release, and is
  worth the one session regardless of the ship/no-ship outcome.
- A Pi 5 (Cortex-A76, RP1) framebuffer path is a different platform
  (Roadmap §12); the RGB565 mapping is board-agnostic arithmetic and
  carries over, the mailbox/format specifics do not.
