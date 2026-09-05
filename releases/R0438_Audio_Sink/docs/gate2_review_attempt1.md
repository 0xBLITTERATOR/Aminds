# R0438 — Gate 2 Architecture Review (attempt 1, BLIND) — ADR-0046, the HAL audio sink

**Reviewer model / effort.** Read from settings actually in force:
`/home/francesco/projects/Aminds/.claude/settings.json` carries a
`permissions` block and **no `model` key** (no project pin — the Machine
Timing design-phase pin is closed and was never committed).
`~/.claude/settings.json` sets `"model": "opus"` and carries **no
`effortLevel` key** — so, per No Magic (§7.2), I record honestly that
effort is **not readable from either settings file as they stand**;
CLAUDE.md asserts a global `effortLevel: max` but that key is not present
in the file read. This Gate runs under the ordinary Gate Model Policy
(the Machine Timing design-phase override is CLOSED; this is the Platform
Output milestone), which escalates an escalated release's Gate 2 to
**Opus**. Executing as **claude-opus-4-8**. No Fable question arises.

**Scope of this review.** ADR-0046 is a **Gate 1 draft** (Proposed, not
pre-authorised). No implementation exists yet: `include/aminds/am_audio_sink.h`,
the `bus->audio` field, `am_bus_audio_attach`, `am_machine_attach_audio_sink`,
`tests/machine/test_audio_sink.c` and the Pi 4 audio device are all absent
(verified). This is therefore a review of the **proposal** against the
ratified precedent (ADR-0044 display sink, ADR-0045 audio representation),
the code they produced, the Manifest, and primary sources. Every
load-bearing fact below was re-derived from code/sources, not taken from
the ADR's claims.

---

## Verdict

**PASS WITH CONDITIONS (C1–C7).**

The boundary shape, the layering, the one-directional tap, the
free-running/governor deferral, the buffer-named-not-deferred decision,
the bring-up hand-off and the off-by-default bit-identity are all sound
and faithfully reuse the ratified ADR-0044/ADR-0045 pattern. None of the
conditions is fundamental; all are bounded corrections to the ADR text or
to one design choice, each with an exact site named below. The review does
**not** send the release back to Gate 0 or Gate 1 — scope (Gate 0) and
specification (Gate 1) are intact; the conditions live inside this ADR.

This is a recommendation for **Francesco's ratification** (§6.3, the one
hard stop — a HAL boundary is never modified unilaterally). It is not a
gate-pass.

---

## What is genuinely new (the escalation ground, not re-litigated)

A **new HAL boundary**: the audio-sink interface (`am_audio_sink.h`), the
audio half of ADR-0008's deferred abstract HAL interface. New CPU/machine
surface: **one optional tap call site** on `am_bus_t` (a new bus field +
attach/detach + the per-CCK mix-and-call), and the machine-layer wiring
helper. No engine semantics change; the representation (R0437) and every
engine are read-only from here. Gate 0's finding (genuinely new
architecture → Opus, Gates 2 and 3) is accepted and correct.

---

## Provenance verification (§6.4 — re-derived, this project has been bitten before)

- **PAL colour clock 3 546 895 Hz** — matches the project's own ground
  truth `AM_TIMING_CCK_HZ_PAL 3546895u` (`include/aminds/am_timing.h:58`).
  3 546 895 / 64 = 55 420 Hz ≈ **55.4 kHz**. Arithmetic confirmed.
- **≈28.9 kHz max output** — this is the **NTSC** period-124 figure
  (3 579 545 / 124 = 28 867 Hz). The **PAL** period-124 rate, the
  standard this release runs at, is 3 546 895 / 124 ≈ **28.6 kHz**. Close,
  but see C4 — the figure and its basis need stating precisely.
- **"No Pi 4 audio HAL exists yet"** — confirmed. `src/hal/rpi4/` holds
  the R0436 display framebuffer (`am_fb_rpi4.c/.h`) plus boot/guest/main/
  mmu/uart/kbd only; **no audio device** of any kind.
- **`am_chipset_audio_output` is a pure const read** — signature
  `am_status_t am_chipset_audio_output(const am_chipset_t *, am_chipset_audio_output_t *)`
  (`include/aminds/am_chipset.h:3543`; body `src/machine/am_chipset.c:7918-7957`).
  It mutates no state and recomputes no arc; it reads `aud_outsample[x]`
  and the **live** `aud_vol[x]` and returns the fixed side map. Confirmed
  state-neutral, so the tap consuming it is a read.
- **Per-channel range** — the accessor's own contract is
  **−8192 .. +8128** (`am_chipset.h:3511` and the struct comment
  `am_chipset.h:3539`, "signed DAC output, -8192..+8128"; body computes
  `aud_outsample[x] (−128..+127) × clamp(vol,0..64)`). This contradicts
  ADR-0046's "±8128" — see C1.

---

## Per-decision verification

### D1 — Callback boundary, mixed stereo sample, modelled on the display sink — PASS (with C1)

The struct shape mirrors `am_display_sink` (`include/aminds/am_bus.h:505-522`,
the display hook field; the attach/detach at `am_bus.c:646-669`). A
mixed **stereo** sample (`int16_t left, int16_t right`) is the right unit:
the two channels on a side must be summed before output, and that side map
is machine knowledge (ADR-0045 D4), so the machine mixes once and the sink
stays a stereo boundary — alternative (A) (per-channel, mix in the HAL)
correctly rejected.

Range check: a side sum is two samples each **−8192..+8128**, i.e.
**−16384 .. +16256**, comfortably inside `int16` (−32768..+32767). The
no-saturation conclusion holds — but the ADR states the inputs as "±8128"
and the sum as "±16 256," which understates the negative extreme and
misquotes its own cited source (R0437 D2). **C1.**

Observation O1: `am_audio_sink.h` can be a **purer** type header than
`am_display_sink.h`. The audio callback takes only `int16_t`, so the header
needs `<stdint.h>` alone and must **not** pull in `am_chipset.h` (unlike
the display sink, which needed it for `am_display_line_t`). Cleaner than the
mirrored precedent; Gate 3 should not include `am_chipset.h` needlessly.

### D2 — The bus mixes and taps at K=64, one-directional — PASS WITH CONDITIONS (C2, C3, C4, C5)

**Layering (§14.2/§14.3/§21.4): sound.** The bus owns the per-CCK loop
(`enter_one_cck`, `am_bus.c:71-138`) and therefore the call site; the
platform owns the implementation; neither the chipset nor any engine
reaches the sink. This is exactly the display hook's placement
(`am_bus.c:124-136`) and the §14.2/§14.3 argument that rejected chipset
placement carries over unchanged. The tap **reads** `am_chipset_audio_output`
(a const accessor) and mutates no model state — every ADR-0045/ADR-0029
observable is untouched. Firing only on an `AM_OK` tick is correct and
matches the display hook (`am_bus.c:87-95`) — see C5 for the second
half of that discipline.

**K=64 arithmetic: correct** (55.4 kHz, above). **The oversampling
guarantee as stated is imprecise (C4).** The sound guarantee is
time-domain — the tap period (64 CCK) is shorter than the minimum
output-change period (~124 CCK, the DMA-fetch floor that yields the
≈28.6 kHz PAL max), so every held DAC value is sampled at least once, with
~1.9× margin. The frequency comparison "55.4 vs 28.9 kHz" alone does not
establish that, and "no aliasing" is not literally true (55.4 < 2×28.9).

**aud_quiet interaction: none — confirmed correct (O3).** The accessor
reads the **held** `aud_outsample × live vol` and does not require
`aud_tick` to have run for a quiescent channel (ADR-0045 D3/C6;
`am_chipset.h:1812-1829`, sample-and-hold; R0432's `aud_quiet` gate
untouched). So the tap yields a valid representation (silence-as-held)
for idle channels; the ADR correctly does not gate the tap on `aud_tick`.
No startup guard analogous to the display hook's `units > 0` is needed:
`aud_outsample` is zero-initialised at reset (`am_chipset.c:635-638`), so
the pre-first-sample reading is honest silence, which is faithful to
deliver.

**C2 — the tap state.** The ADR claims the tap is "the exact shape of the
R0436 display hook." It is **not**: the display hook is **stateless** — a
predicate on already-existing master-clock state (`bus->timing->hpos == 0u`,
`am_bus.c:124`), mutating nothing when the sink is off. A "reload-to-K tap
counter" introduces **new mutable bus state** that ticks every colour
clock even with no sink attached — not the same shape, and avoidable
(§15.6 one-owner/minimal state; §6.5 Smallest Correct Change). The
faithful mirror is a stateless predicate on the master clock that already
exists: `bus->timing->cck % K == 0u`, read post-tick exactly parallel to
the display hook's `hpos == 0u`. It needs no `am_bus_init` value, no
`am_bus_reset` handling, and no determinism plumbing, and is bit-identical
off by construction. **Recommended remediation: use the stateless
`timing->cck % K` predicate.** If a counter is retained instead, the ADR
must (a) drop the "exact shape" claim, (b) specify `am_bus_init`'s value
and `am_bus_reset`'s treatment of the counter, and (c) record that it is
excluded from `machine_state_equal` (which compares only chipset/cpu/
timing — `tests/machine/test_denise_sprites.c:2216-2221`), so the
bit-identity claim stays auditable. Site: ADR-0046 D2 tap description +
the D6 files list.

**C3 — mix by the accessor's `side[x]`, not hardcoded indices.**
`am_chipset_audio_output` already publishes `side[4]`
(`am_chipset.c:7927-7932, 7954`) precisely so the consumer routes by it.
ADR-0045 D4 requires the sink release "MUST NOT re-decide" the sides.
Hardcoding `left = ch0+ch3 / right = ch1+ch2` in `am_bus.c` re-encodes the
side map in a **second** place and leaves the published `side[]` field
dead — the exact "two spellings of one fact" the project refused in R0396
(the CPU-eligibility parity macro) and enforces with check (5). This is a
No-Hidden-Coupling issue (§16.3). Remediation: route each sample by
`out->side[x]` into the two accumulators. Site: ADR-0046 D2 mix sentence.

**C5 — guard on the accessor's `AM_OK`.** The display hook checks
`am_chipset_display_line(...) == AM_OK` (`am_bus.c:127`); the ADR's D2
prose reads the accessor and mixes without stating the return guard.
Though the accessor cannot fail given an initialised chipset (which the bus
requires), the mirrored discipline is to check and skip on non-`AM_OK`.
Low severity; name it. Site: ADR-0046 D2.

### D3 — Free-running delivery; elastic audio + DAC-clock governor deferred — PASS

Correct and correctly justified. The deferral mirrors R0436's governor
deferral exactly, and its ground is anti-fabrication (§6.4): the resampling
control loop (§A.3) and which physical clock the governor paces to
(Exec §4.4) are decided by measuring what the Pi 4 audio path accepts, and
that measurement cannot exist until this release's device exists.
Alternative (D) (decide it now) is rightly rejected as it would be
fabricated. "This release is the instrument" is the same faithful posture
R0436 took. No condition.

### D4 — The device buffer is a named ring, not deferred — PASS (with C6)

Correctly **not** deferred: a draining device must have a buffer, so it is
a decision (parallel to R0436 naming its single-buffer policy). The SPSC
ring is the right minimal shape and keeps buffering policy out of the sink
boundary (supporting the per-sample choice over alternative (B)).

**C6 — decide the underrun policy (one, not "or").** D4 says the device
"repeats the last sample **or** emits silence." No Magic (§7.2) wants one
decided behaviour, or an explicit statement that the choice is a named
bring-up VERIFY item (D5) with the reason either is acceptable pre-elastic
(they differ audibly — hold vs click). Low severity. Site: ADR-0046 D4.

Observation O2: an SPSC ring across producer (the bus per-CCK loop) and
consumer (a PWM/DMA IRQ or a second core) on bare metal needs memory-order
care. Correctly a Gate 3 / bring-up HAL detail under D5, not a Gate 2
concern — noted so it is not lost.

### D5 — Bring-up VERIFY items are Francesco's Bare-Metal Target Validation — PASS

Correct §34.5 hand-off. The device route (PWM-to-jack / I2S / HDMI), clock
divisor, sample format and buffer depth/latency are the board's to
confirm; the ADR does not fabricate any of them (§6.4). The host mock (D6)
proves the model-side path with no hardware, which is the right division.
No condition.

### D6 — Mapping, host mock, Gate 3 bounds / Gate 4 obligations — PASS (with C7)

The **host mock** design is sound and is the correct Gate-4 observability
instrument: record every `on_sample`, run a known Paula waveform (including
a two-channel same-side case), and check the mixed stream equals
`am_chipset_audio_output` summed per side at the tap instants — the sink
adds and drops nothing. Mirrors R0436's mock exactly.

**C7 — the discipline guard must exclude the defining TU.** The greppable
predicate as worded ("`am_chipset_audio_output(` appears in
`src/machine/*.c` only in `am_bus.c`") is **realizable** — I confirmed the
accessor has **zero** `src/` callers today (defined in `am_chipset.c`,
called only in `tests/machine/test_audio_output.c`), so `am_bus.c` becomes
its one licensed `src/` caller. But the guard must be written like check
(5) for the display sink (`tests/check_bus_discipline.sh:239-296`): sweep
`src/machine/*.c` while **excluding both** `am_bus.c` (the licensed caller)
**and** `am_chipset.c` (the **defining** TU — M-25; otherwise the check
fires on the definition), and it must also assert the licensed caller
**does** call it (the "edge exists" half, `check_bus_discipline.sh:276-296`).
The ADR's D6 bullet names only the `am_bus.c` exclusion. Site: ADR-0046 D6
discipline-guard bullet.

The remaining D6 bounds (one optional call site, no engine change, no
frozen-suite change, sink NULL by default) are consistent with the code:
bit-identity is structurally supported because `machine_state_equal`
compares only chipset/cpu/timing and **excludes the bus** entirely
(`test_denise_sprites.c:2216-2221`) — see O4.

---

## Boundaries touched, and how

- **§14.2 Layer Responsibility** — TOUCHED, held. The bus (which owns the
  per-CCK loop) owns the call site and the mix; the platform owns the sink;
  engines never reach it. Mirrors the display hook.
- **§14.3 No Leakage** — TOUCHED, held. The HAL sink type stays out of the
  machine header via forward declaration + the attach helper (as for the
  display sink, `am_bus.h:111-121`); `am_audio_sink.h` is a pure type
  header (O1).
- **§14.4 HAL boundaries** — TOUCHED, held. Audio output behind one
  interface across boards; alternative (C) (draw from the representation in
  the HAL, no interface) correctly rejected.
- **§15.6 State Ownership** — TOUCHED. The tap-counter design would add
  new bus state where none is needed; C2 keeps the surface minimal.
- **§16.2 Component Isolation** — held. The sink is a function-pointer
  boundary; the device is isolated behind it and mockable on the host.
- **§16.3 No Hidden Coupling** — TOUCHED. The hardcoded side sum (C3)
  would couple `am_bus.c` to `am_chipset.c`'s side map by duplication;
  routing by `side[x]` removes it.

## Priority Order (§7.3) evaluation

- **Historical Fidelity (1):** upheld — the sink reads only the Paula
  representation (§2170); the sides are consumed, not re-decided (C3
  strengthens this); the free-running deferral avoids fabricating pacing
  (D3). C4 tightens the fidelity claim about the tap rate.
- **Architectural Correctness (2):** upheld with C2 (state minimality) and
  C7 (guard correctness).
- **Maintainability (3):** C1 (accurate numbers), C3 (single source of
  truth), C6 (one decided policy) serve it.
- **Reproducibility (4):** upheld — off-by-default bit-identity holds; C2
  keeps it auditable.
- **Performance / Development Convenience (5,6):** not in tension; the
  per-CCK NULL compare is the accepted display-hook cost, and the
  per-sample call rate has a named block-form rework path (alt B).

No priority inversion found.

## ADR requirement (§7.5) and the count

A **new ADR is required and correctly present** — this is a genuinely new
HAL boundary (§6.3/§14.4), not a variation the project has already
resolved (the display sink is a *sibling*, not the same boundary). ADR-0046
is that ADR; it should be ratified only after C1–C7 are applied. Per the
project convention, the new-ADR count for R0438 is **one (ADR-0046)**, to
be recorded in the milestone state file at Gate 5, with the Gate-2 attempt
history moved to `releases/R0438_Audio_Sink/docs/adr_history.md` (clean
ratified text — the standing rule).

## Scope / spec regression check (can this go backward?)

No. Gate 0 scope (audio sink + Pi 4 device, elastic/governor deferred) and
Gate 1 specification are intact and internally consistent with ADR-0044/
ADR-0045. Every condition is a correction **within** ADR-0046; none
requires reopening Gate 0 or Gate 1.

---

## Conditions (each with the exact site)

- **C1 — Correct the sample-range figures.** ADR-0046 D2 states each
  channel "±8128" and the side sum "±16 256"; the true per-channel range
  (R0437 / ADR-0045 D2; `am_chipset.h:3511, 3539`) is **−8192..+8128**, so
  a side sum is **−16384..+16256**. Both fit `int16`, so the
  no-saturation conclusion stands — but restate the figures accurately.
  Site: ADR-0046 D2, the "±8128 / ±16 256" sentence.
- **C2 — Tap state.** Adopt the **stateless** `bus->timing->cck % K == 0u`
  predicate (read post-tick, parallel to the display hook's `hpos == 0u`,
  `am_bus.c:124`), truly mirroring the display hook and avoiding new bus
  state. If a reload counter is kept, drop the "exact shape" claim and
  specify its `am_bus_init` value, its `am_bus_reset` treatment, and its
  exclusion from `machine_state_equal`. Site: ADR-0046 D2 (tap) + D6
  (files).
- **C3 — Mix by `out->side[x]`, not hardcoded ch0+ch3/ch1+ch2.** The side
  map has one source (`am_chipset.c:7927-7932`); ADR-0045 D4 forbids
  re-deciding it. Route each sample by the accessor's published side.
  Site: ADR-0046 D2 mix sentence.
- **C4 — State the K=64 guarantee as time-domain and give its basis.**
  Tap period 64 CCK < minimum output-change period (~124 CCK, the DMA
  floor) ⇒ every held DAC value sampled at least once (~1.9× margin).
  Correct ≈28.9 kHz to the PAL period-124 rate ≈28.6 kHz (or label it
  NTSC), drop "no aliasing," and disclose that AUDxPER < 64 would
  undersample as a residual the elastic/resampling release resolves.
  Site: ADR-0046 D2 (K=64 justification); consistent with F-AS5.
- **C5 — Guard the tap on the accessor's `AM_OK`**, mirroring
  `am_bus.c:127`. Site: ADR-0046 D2.
- **C6 — Decide the underrun policy** (one behaviour, not "repeats the
  last sample or emits silence"), or state explicitly that it is a named
  bring-up VERIFY item (D5) with the reason either is acceptable
  pre-elastic. Site: ADR-0046 D4.
- **C7 — The discipline guard must exclude the defining TU
  (`am_chipset.c`) as well as the licensed caller (`am_bus.c`), sweep the
  rest of `src/machine/*.c`, and assert the licensed caller actually calls
  the accessor** — exactly as check (5) does for the display sink
  (`tests/check_bus_discipline.sh:239-296`). Realizability confirmed
  (zero `src/` callers today). Site: ADR-0046 D6 discipline-guard bullet.

## Observations (non-blocking)

- **O1** — `am_audio_sink.h` should include only `<stdint.h>` (its
  callback uses only `int16_t`), not `am_chipset.h`; purer than the
  mirrored display-sink header.
- **O2** — SPSC ring memory-ordering across the producer/IRQ boundary is a
  Gate 3 / bring-up HAL detail (D5), correctly out of Gate 2.
- **O3** — `aud_quiet` interaction: none; the accessor is sample-and-hold
  and needs no `aud_tick` for idle channels. Confirmed correct.
- **O4** — Off-by-default bit-identity holds because `machine_state_equal`
  excludes the bus (`test_denise_sprites.c:2216-2221`); C2 keeps that
  identity from resting on an unobserved-by-accident field.

---

*Prepared for Francesco's ratification decision (§6.3). This document is a
recommendation, not a gate-pass; ratification authority is Francesco's
alone.*
