# R0436 (Platform Output — the display framebuffer) — Gate 0 research record

**Status:** COMPLETE 2026-09-05. **Protocol:**
`docs/guides/GATE0_RESEARCH_PROTOCOL.md`. **Milestone:** Platform Output
(Roadmap v1.4, "make the reconstructed machine seen and heard"), placed
between Custom Chipset and Historical Boot. This is the milestone's
FIRST release and the design-phase opener. **Model in force:** the
session model; no project pin.

**Why this release, and why first.** The Roadmap names Platform
Output's first concrete problem exactly: "Denise generates pixels, and
without a framebuffer she is not observable, and therefore not
validatable — which Manifest §34.7 makes mandatory." The RTF work froze
three quiescence gates and the build reserve on a machine whose display
output has never reached a screen; the Display Representation
(`am_chipset_display_line`, R0427–R0431) is a per-line colour+code+sprite
buffer with no consumer. This release gives it its first physical
consumer — a VideoCore framebuffer on the Pi 4 — and nothing more.

## Scope researched

The `Display Representation → Platform Output Layer → Physical Display`
path (Manifest §21.3): how the machine's per-line colour buffer becomes
a framebuffer the Pi 4's VideoCore scans out; the HAL display boundary
ADR-0008 deferred to "Paula or later" (§14.4); what a first
framebuffer release must and must NOT decide — specifically, that the
two-physical-clocks pacing problem (Exec §4.4) is DEFERRED because it
cannot be decided without measuring what the Pi 4 display path accepts,
and this release is what produces that measurement.

## Sources, three families

- **Normative (the Manifest):** §21.3 (the display pipeline flow, and
  "the display system must not bypass the recreated video hardware
  model"); §14.4 (the HAL boundaries — display output is a named HAL
  responsibility; "every supported board has its own HAL implementation
  behind the same interface"); §34.5 (bare-metal validation includes
  display timing and framebuffer behaviour); §34.7 (compatibility
  emerges from accurate reconstruction — the observability mandate);
  §1.5 (the Pi 4 is the reference platform, its peripherals datasheet
  the ground truth); §6.3 (HAL boundaries are never modified
  unilaterally — this release's ADR is the proposal, its ratification
  Francesco's).
- **Advisory (the Exec Architecture v1.4 and its annexes):** §4.4 (the
  two physical clocks — the display pixel clock and the audio DAC clock
  are independent oscillators, neither the machine's 1× rate; the
  governor paces to exactly one, chosen by the Platform Output ADR, the
  other absorbs drift in its own worker — a decision this release
  DEFERS); §21.3's own pipeline; `ANNEX_Latency_Budget_Platform_Output.md`
  (the input-to-photon budget, its measurement protocol, and §4.1
  "quantize input per scanline, not per frame"); `ANNEX_Reactivity_Mechanisms.md`
  §A.2 (the display-clock strategy — Branch A "own the scan-out" vs
  Branch B "lock the governor to the display clock", "decided by
  measurement of what the Pi 4 display path actually accepts") and §A.3
  (elastic audio). These are inputs to the milestone's pacing ADR, not
  to this release.
- **Platform ground truth (the BCM2711):** the VideoCore mailbox
  property interface (channel 8) — this project already uses it (the
  RTF research instruments on the `research/rt-fidelity` branch use it
  (the session-2/3 PMU images query the ARM clock through it), but the
  SHIPPED tree does not — `guest.c` on main reads the clock through the
  ARM generic timer `cntpct_el0`, not the mailbox (Gate 2 attempt 1's
  B2 corrected the "proven in-repo" claim). The mailbox property
  interface is documented (the firmware property-interface reference,
  the peripherals datasheet), not proven in the shipped tree: the
  framebuffer is allocated and configured through the same mailbox
  (the "allocate buffer", "set physical/virtual size", "set depth",
  "set pixel order" tags), returning a bus address the ARM writes
  pixels to. **VERIFY at bring-up (Francesco's, §34.5):** the exact tag
  sequence, the returned pitch, and whether the Pi 4 firmware in this
  configuration gives a linear framebuffer at the expected depth — the
  datasheet plus the firmware property-interface documentation are the
  authority, and the board is the arbiter.

## Findings

### F-PO1 — The pipeline is fixed by the Manifest; only the last arrow is this release's (§21.3)

`Virtual Amiga Video State → Display Representation → Platform Output
Layer → Physical Display`. The first two arrows exist (Denise writes the
Display Representation, R0427–R0431). This release builds the third and
fourth: a Platform Output Layer that reads `am_chipset_display_line` and
a physical framebuffer it fills. "The display system must not bypass the
recreated video hardware model" (§21.3) is honoured by construction: the
framebuffer is filled ONLY from the Display Representation the model
produces, never from a shortcut around Denise.

### F-PO2 — The HAL display boundary is ADR-0008's deferred interface, firing here (§14.4, §6.3)

ADR-0008 registered an abstract HAL interface to be designed when a
core component "needs an actual reason to call a future HAL interface"
and named Paula's audio output or a later consumer as the trigger.
Display output is that consumer now. §14.4 makes display output a HAL
responsibility behind "the same interface" across boards; §6.3 forbids
modifying HAL boundaries unilaterally. **This release therefore
proposes a HAL display-sink interface (an ADR), and its ratification is
Francesco's** — the one hard stop. The interface is minimal: a sink the
machine layer hands completed lines to, implemented on the Pi 4 by the
mailbox framebuffer, mockable on the host. The `am_chipset_display_line`
accessor's borrowed-pointer contract (valid until the next line
boundary, ADR-0037 C-DN8) is the machine-side half already in place.

### F-PO3 — What this release must NOT decide, and why (Exec §4.4, ANNEX_Reactivity §A.2)

The two-physical-clocks pacing problem — which physical reference the
Real-Time Governor paces to, own-the-scan-out (Branch A) vs
lock-to-display (Branch B), custom PAL timing vs frame-repeat — is
"decided by measurement of what the Pi 4 display path actually accepts"
(Exec §4.4, §A.2). That measurement does not exist and cannot until a
framebuffer is on the screen. **This release is the instrument that
produces it, not the release that decides it.** It draws the Display
Representation to the framebuffer WITHOUT a governor: free-running, one
model frame drawn per model VSYNC, no pacing, no drift compensation —
enough to make Denise observable (§34.7) and to measure the display
path's real refresh, tearing and latency. The pacing ADR is the
milestone's next release, and it consumes this release's measurements.

### F-PO4 — The observability this unlocks, and the RTF-3 closure tie-in

With the framebuffer live, Denise's output is validatable on hardware
for the first time (§34.7): the R0427–R0431 listings (lores/hires/HAM
playfields, sprites, collisions, the interlace fields) produce a
picture a person can see and a camera can capture. It also begins to
discharge the RTF-3-closure condition (`research/RealTime_Fidelity_Recovery/attribution.md`
§12): the busy machine's 1.30× was measured with the display MODELLED
but not scanned out; drawing the framebuffer adds the Platform Output
path's own per-frame cost, which is exactly the cost the RTF-3 condition
requires measured before RTF-3 closes. This release's framebuffer fill
is the first component of that Platform Output cost; audio out and
pacing follow.

### F-PO5 — What the corpus and datasheet do NOT settle here (A-v)

The historical PAL field rate (close to but not exactly 50.000 Hz — Exec
§4.4) is taken from the AHRM at the pacing ADR, not asserted here; this
release free-runs. The exact VideoCore mailbox tag sequence and the
returned framebuffer geometry are the board's to confirm at bring-up
(F-PO0's VERIFY). Whether the Pi 4 will accept custom display timing
derived from the machine's VSYNC (Branch A) is a bring-up measurement,
not a Gate 0 fact.

## Dependency analysis — model policy

The release adds a HAL boundary (ADR-0008's deferred interface) and a
bare-metal framebuffer bring-up, and a thin machine-side sink hand-off;
no `src/machine/` engine changes, no CPU state. The HAL-boundary ADR is
genuinely new architecture (§6.3) → **Opus for Gates 2 and 3**, and its
Gate 2 is the ADR-0008-interface review ADR-0008 itself deferred.

## What the ADR must decide

D1 the HAL display-sink interface (the type the machine hands a
completed line or frame to; the host mock; the Pi 4 mailbox-framebuffer
implementation); D2 the Display-Representation-to-framebuffer mapping
(colour 12-bit → the framebuffer's depth; the 908/912-period line to the
framebuffer's width; borders; the interlace field to framebuffer rows —
progressive for now); D3 the free-running, ungoverned draw (F-PO3: no
pacing, explicitly deferred, with the deferral named and its trigger the
pacing release); D4 the bring-up VERIFY items (the mailbox sequence, the
geometry) as Francesco's Bare-Metal Target Validation; D5 bounds and
obligations (host mock tested; the model untouched; the RTF-3 cost
component measured; the observability demonstrated on hardware).

## The decisions that are Francesco's (surfaced now, per the explain-ratifications discipline)

Two, and they are why this stops at ratification:
1. **The HAL display-sink interface shape** (§6.3, §14.4) — a HAL
   boundary, ratified not imposed. The ADR proposes the minimal sink;
   Francesco ratifies or reshapes it.
2. **Confirming the deferral of pacing** (Exec §4.4) — that the first
   release free-runs and the two-clocks/own-scan-out decision waits for
   this release's own bring-up measurements. The alternative (deciding
   pacing now) is rejected in the ADR as undecidable without the
   measurement this release produces; Francesco confirms that framing.

Everything else in the milestone — audio output (§21.4), input latency
(the latency annex), the pacing governor and the Stage-5 SMP question —
is later releases, named here so the first release's scope is visibly
the framebuffer alone.
