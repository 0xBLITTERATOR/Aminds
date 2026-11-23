# Annex — Reactivity Mechanisms: Inputs for the Platform Output ADR and the Denise Gate 2

**Status:** Annex, prepared 2026-08-26. Companion to
`ANNEX_Latency_Budget_Platform_Output.md`, which owns the numbers this
annex serves. **Input** to the Platform Output ADR and to the Denise
release's Gate 2 — not normative until adopted there. Subordinate to
the Manifest and the ADRs (§11.1). **Quarantine: commit to the
repository only after the blind review has executed** (specified as
R0402; executed as **R0403**, 2026-08-26 — this commit honours that
condition), for the same reason as the budget annex — the publication
boundary and the timing questions are findings that review must be
free to reach on its own.

**Origin and filter.** The mechanisms below were selected from an
external architectural proposal ("Pipeline Asimmetrica a Rilascio
Differito") plus this project's own prior analysis, admitted under one
criterion, stated by Francesco: **only what concretely contains lag.**
The governing requirement:

> **The user must not be able to tell they are not using a real
> Amiga 500.** (Manifest §1.5, §21.2, made operational.)

This is measurable, not rhetorical: it is the budget annex's stretch
objective — added end-to-end latency ≤ +10 ms (≈ half a PAL frame,
under common perception thresholds) versus the measured A500+CRT
baseline, verified button-to-photon at Gate 4 target validation. *(For
progressive content; laced content under ADR-0058 A2 option (b), R0488,
2026-09-23, is presented per field pair and is out of this objective's
reach by declaration — see the latency ANNEX §5.)*

Everything here is a mechanism candidate: chosen by the owning
release **by measurement**, never adopted because this annex names it
(§13 of the execution architecture).

---

## A. Direct lag reducers

### A.1 The planar/colour cut through Denise (the publication-boundary resolution)

**What it buys for lag:** per-line (or line-band) presentation instead
of whole-frame presentation. Whole-frame publication costs +20 ms in
the pipeline; line-band costs +2–5 ms; per-line enables genuine beam
chasing (budget annex §4.3). The enabler is keeping Core 0's per-line
video work minimal, and the cut that achieves it is:

- **Core 0 — planar domain.** Reads the bitplane and sprite data the
  DMA slots fetch, resolves **all machine-visible effects** — sprite/
  playfield collisions and priority — in the planar domain, as boolean
  logic over bits. Never produces final colour.
- **Core 1 — colour domain.** Receives the published per-line work
  item and performs palette application, ARGB conversion, scaling and
  filtering.

The insight that makes this valid: **collision state does not need
colour.** It is computable from planar overlap alone, so the heavy
work (colour, scaling) carries no machine-visible feedback and may
leave the authoritative domain.

**Three conditions of admission — fidelity requirements, not
options.** Without all three, this mechanism is rejected:

1. **Collision detection is pixel-exact.** Actual bit overlap along
   the scanline, honouring the hardware's collision-control
   configuration. Approximations (bounding boxes or any rectangle
   test) are a fidelity violation: historical software depends on
   exact collision semantics. VERIFY the exact register-level
   semantics against the AHRM at the Denise release.
2. **The work item is a copy of what the DMA sampled, never a pointer
   into live Chip RAM.** Real hardware latches data at the DMA slot;
   a later rasterization following live pointers can render a frame
   no A500 ever displayed (Blitter/CPU may have rewritten the memory)
   and violates the published-data-only rule (execution architecture
   §9). Cost: on the order of ~240 bytes of planes plus sprite data
   per line — negligible.
3. **Colour and control state travel as a change-list with beam
   positions, not as an end-of-line snapshot.** Copper writes inside
   the line — multiple COLOR00 changes per row, mid-line scroll or
   control changes — are half of the Amiga's visual identity; an
   end-of-line snapshot flattens them to the last value. VERIFY the
   set of mid-line-effective registers against the AHRM.

**Owner:** the Denise release's Gate 2 (execution architecture §18.3
already reserves the decision there).

### A.2 Display-clock strategy: two branches, one decision

The rate mismatch between machine time and the physical display is
worth ±1 frame of jitter if handled by naive rate conversion. Two
admissible resolutions, both eliminating that stage:

- **Branch A — own the scan-out (preferred where possible).** Bare
  metal can program custom display timing derived from the machine's
  own VSYNC (execution architecture §4.4): the physical raster is
  phase-locked to the machine by construction; the mismatch stage
  does not exist. WinUAE-class beam racing (budget annex §4.3) is the
  documented fallback technique when timing cannot be owned.
- **Branch B — lock the governor to the display clock.** The Real-Time
  Governor paces machine advancement against the display controller's
  rate (e.g. an exact 50.000 Hz). Accepted deviation from the
  historical rate is sub-perceptual; audio then absorbs the drift
  (A.3). This is the external proposal's mechanism, admitted as the
  branch for displays that reject custom timing.

**Owner:** the Platform Output ADR, deciding **by measurement of what
the Pi 4 display path actually accepts** — not by preference. Either
branch satisfies §4.4's constraint: adaptation never occurs in machine
time.

### A.3 Elastic audio on a shallow ring buffer

The audio ring buffer's depth **is** the audio latency. The mechanism
that lets it stay shallow without underruns: the audio worker
monitors the buffer **fill level** and applies bounded resampling-
ratio micro-adjustment (polynomial interpolation) to absorb drift
between machine sample production and the physical DAC clock — never
requesting clock changes from Core 0 (this is execution architecture
§4.4 made concrete, from the external proposal, adopted).

Specification notes for the owning release: the control loop must be
damped (an undamped fill-level follower oscillates audibly); every
adjustment and every underrun is counted and reported (§6.1); buffer
depth is a declared figure in the latency budget's per-stage table.

### A.4 Input path: GPIO-native base, RP2040 as the optional variant

The base path stands as the budget annex §4.2 defines it: **quadrature
mouse, DB9 joystick and the Amiga keyboard's serial protocol read
directly on GPIO, polled at the scanline boundary (64 µs)** — near-zero
added latency, no USB stack, deterministic by construction.

**The RP2040 offload is admitted as an optional HAL input variant**,
never a requirement — the execution architecture's own §24 lists
"require RP2040 integration" among the non-goals, and this annex does
not overturn it. What the variant buys, honestly scoped:

- **For USB devices: the real gain.** The USB stack — the hardest
  bare-metal subsystem — moves entirely off the Pi; jittery HID
  polling becomes a clean fixed-format SPI/UART stream that Core 0
  reads at the line boundary. This converts the budget table's worst
  controllable row into a deterministic one.

  > **[Annotated by ADR-0034 A2 (R0566), RATIFIED by Francesco 2026-11-22 ("a: ratifico (Recommended)"); placed 2026-11-23.]** (A2.5; A2.8 row 11) The USB stack moving off the Pi was the RP2040 variant's gain. Roadmap v2.3's Native USB Input milestone brings it back onto the Pi, on core 3, as ADR-0034's variant D; the cost this paragraph names is the milestone's main risk (Roadmap v2.3 §9B).

- **For GPIO-native peripherals: little over direct GPIO.** The PIO
  blocks decode quadrature with near-hardware precision, but direct
  GPIO polling already meets the budget; the variant adds robustness,
  not latency.
- **Historical resonance, claimable after verification:** the A500's
  own keyboard carried a dedicated microcontroller scanning the
  matrix and speaking serial to the CIA. An external input
  microcontroller is closer to the original structure than a USB
  stack is. VERIFY against A500 schematics at the input release.
- **Honest costs the proposal omitted:** a second firmware codebase
  with its own provenance, versioning and validation surface; and
  "zero CPU impact" is an overstatement — reading the packaged stream
  at the line boundary is cheap, not free, and enters the budget as a
  measured figure.

**Integration shape (both variants):** events enter through the
deterministic event boundary (§10), quantized to the scanline —
Core 0 polls at the line boundary in the base design; if an interrupt
path is ever wanted, it lands on a secondary core via GIC affinity and
feeds the event queue, never Core 0 (§5.1).

---

## B. Margin protectors — indirect, admitted with their honesty labels

These do not reduce today's latency; they prevent tomorrow's. A
machine whose real-time margin erodes eventually misses pacing
deadlines, and that is lag by another road.

### B.1 WFE/SEV worker idling (adopted)

Secondary cores wait for published work with `WFE` instead of
spin-loops; Core 0 publishes with store → barrier → `SEV`. Near-zero
idle power directly serves the thermal-margin rule (§4.5) — sustained
clocks are what keep the governor's wait-time margin healthy. Bonus:
the same family resolves the governor's own wait (`WFI` on the
per-core generic timer, §5.1's one exception). Specification note:
`WFE` wakeups can be spurious; the standard recheck-condition pattern
is mandatory, and the publication barrier sequence is part of the §13
platform specification.

### B.2 Memory policy for the two buffer classes (relocated from the proposal)

The external proposal prescribed strict Write-Combining for the
publication buffers. **As prescribed, rejected**: WC helps the writer
and punishes the reader with uncached DRAM reads, and the Pi 4's A72
cluster is hardware-coherent with a shared L2 — an *advantage* for a
producer–consumer hand-off (published lines land in L2; Core 1 reads
them there). The relocated, admissible shape:

- **Publication buffers (Core 0 → Core 1):** cacheable,
  inner-shareable, with the §11/§13 barrier protocol — candidate
  default, chosen by measurement.
- **ARGB framebuffer (Core 1 → display):** Write-Combining /
  streaming stores — here WC is right, preventing shared-L2 pollution
  by hundreds of MB/s of pixel writes (§23's interference measurement
  is the judge).

Both are §13 decisions: measured, never asserted.

---

## C. Deliberately excluded from this annex

- **Everything in the source proposal that served fidelity questions
  rather than lag** — admitted only as the conditions of A.1, because
  there they are load-bearing.
- **Any mechanism choice as final.** Every item above is an input to
  the release that owns it; the words "chosen by measurement" appear
  throughout because they are the rule (§13), not a disclaimer.
- **The source proposal's title concept** ("deferred-release
  pipeline") — never defined in its text, and nothing above requires
  it.

## Known weaknesses of this annex

1. **The A.1 conditions rest on recalled hardware behaviour** —
   pixel-exact collisions, mid-line register effects, DMA latch
   timing, the keyboard microcontroller. All are marked VERIFY and
   all must be established from the AHRM and schematics before any
   implementation (§6.4). If verification contradicts a condition,
   the condition — not the source — is wrong.
2. **The latency benefits are argued, not measured.** The budget
   annex's protocol is what converts them to facts; this annex only
   ranks candidates against that yardstick.
3. **A.4's cost asymmetry is estimated.** Whether the RP2040 variant's
   engineering surface (second codebase) is worth its USB benefit is a
   judgment for Francesco at the input release, and reasonable people
   could decide either way.
4. **This annex was assembled by the same session that revised the
   execution architecture**; the blind review (executed as R0403)
   precedes its commit precisely because of that.
