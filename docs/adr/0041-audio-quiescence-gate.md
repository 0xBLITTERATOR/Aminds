# ADR-0041 — The audio quiescence gate: skipping a channel's evaluation while it can do nothing

- **Status:** **Proposed** (Gate 1 draft, 2026-09-04). Blind Gate 2
  review pending. **Model, read from the settings files:** the project's
  `.claude/settings.json` carries a `permissions` block and nothing
  else; `~/.claude/settings.json` carries `"model": "opus"` — Gates 0
  and 1 configured on Opus, a rule-13 deviation recorded under rule 14;
  Gate 0 escalates Gates 2 and 3 to Opus in their own right. Release
  document: `releases/R0432_Audio_Quiescence_Gate/R0432_Audio_Quiescence_Gate.md`.
- **Date:** 2026-09-04.
- **Release:** R0432 (RTF-3's first release). Gate 0 record:
  `releases/R0432_Audio_Quiescence_Gate/docs/research_gate0.md` — every
  F-AQn cited below is defined there.
- **Amends, in place and dated (at Gate 3):** **ADR-0029** (audio DMA)
  — the `aud_tick` reasoning it ratified, "no enable gate wraps this
  loop, and the absence is deliberate: AUDxON is a PER-CHANNEL
  condition on the arcs themselves … not a freeze switch like SPREN",
  stays true and is sharpened: the gate added here is keyed on the
  channel's STATE (000) and DMA-off condition, never on DMAEN or SPREN's
  shape, so a channel in the main loop with DMA off still runs to its
  own exit arc (F-AQ4). No arc, no action, no encoding of ADR-0029 D2
  changes.
- **Governing instruction:** Francesco, Prompt 3 §3.1 (2026-09-04):
  where an engine's missing gate is documented as deliberate, the
  remediation must argue observable equivalence — the idle arcs shown
  to be no-ops, every gating scalar invalidated at every register write
  that could change the answer — as a Gate 2 obligation.
- **Ground truth:** AHRM node00F2, node00E1, node0013, node0170;
  ADR-0029 D2's binding arc table. Emu68/WinUAE not consulted.

## Context

`aud_tick` evaluates four channels every colour clock: a slot compare
plus `aud_service` plus `aud_arc` per channel. R0413's own reasoning
for having no gate is correct for every channel that is NOT idle
(F-AQ1, F-AQ4). For a channel in state 000 with its DMA off the whole
evaluation is one action, the idle self-arc's `percntrld` (F-AQ2), and
the only events that can move the channel out of 000 are register
writes (DMACON for 000→001; AUDxDAT for 000→010, F-AQ3), never the
passage of time. The host proxy measures the four idle channels at 7.00
ns/CCK of 62.77 (11.2%) with the R0362 guest
(`research/RealTime_Fidelity_Recovery/attribution.md` §4) — the second
largest per-CCK item after Denise, and the one with the simplest
equivalence argument. Under Manifest §4.5.1/§17.7 that cost on a
machine not playing sound is a fidelity deficit, not an optimisation
opportunity; under §7.3 it may be removed only if nothing observable
changes.

## Decisions

### D1 — State: `aud_quiet`, a derived mask, reset 0x0F

`am_chipset_t` gains `uint8_t aud_quiet`: bit x set iff channel x is
QUIESCENT, defined as `aud_state[x] == AM_CHIPSET_AUD_IDLE &&
!aud_on(chipset, x)` (`aud_on` = DMAEN and AUDxEN both set, node0170).
It is a cache of that definition, never a decision of its own; the
invariant "bit x == definition(x)" holds at every colour-clock boundary
after the chipset tick, and is asserted by the acceptance suite at
every colour clock of its scenarios (D5). Reset: 0x0F — every channel
is in 000 with DMA off after `am_chipset_reset` (ADR-0029 D1's reset
values; DMACON 0). Placement inside the struct is deliberate: the
determinism suites compare whole machines by memcmp and two machines
in the same state must carry the same mask (the same argument that put
`dma_slot_taken`, `bpl_claimed` and the other derived per-CCK scalars
inside the struct at R0410–R0426); it is derived state, recomputable
from its inputs at any time, and it is invisible to every register
read.

### D2 — Invalidation: any write that could change the answer clears the bit; the arc re-derives it

- **DMACON write** (`am_chipset_custom_write`, the DMACON case): after
  the SET/CLR application, `aud_quiet = 0` (all four bits) — the cheap,
  over-approximate rule; the next colour clock's arcs re-derive the
  four bits. Reason: `aud_on` depends on DMAEN and AUDxEN, both in this
  register, and a channel in 000 whose AUDxON becomes true takes
  000→001 at the next tick (F-AQ2) — its arc must run.
- **The six AUDx registers of channel x** (LCH, LCL, LEN, PER, VOL,
  DAT): `aud_quiet &= ~(1 << x)`. AUDxDAT can take 000→010 inside the
  write itself (`aud_dat_write_event`, F-AQ3) — the state changes and
  the bit must be cleared; AUDxPER changes the value the idle self-arc
  reloads, so the next tick's arc must perform that reload exactly when
  the ungated model would (F-AQ6); LCH/LCL/LEN/VOL change nothing a
  channel in 000 consumes, and are cleared anyway because a rule with
  six registers and no exceptions is the one a reader can verify
  against the write case, which handles all six in one `switch` — the
  cost is one extra arc evaluation per write, not per colour clock.
- **Every `aud_arc` invocation ends by re-deriving its own channel's
  bit** from the definition (the state it leaves the channel in and
  `aud_on` as of this clock). This is the only place a bit is SET.
- **Not invalidated, with the reason stated (F-AQ5):** ADKCON writes
  (attach bits are read only by the main-loop arcs' `napnav`); INTREQ
  writes (`aud_ip` gates only the write-triggered direct-mode entry and
  the main-loop exits); `am_chipset_reset` sets the mask directly to
  0x0F; a channel's own arcs while NOT quiescent re-derive the bit at
  every clock, so a transition into 000 (001→000, 101→000, 011→000)
  sets it the same clock it happens.

### D3 — The tick

```c
static void aud_tick(...)
{
    unsigned channel;

    if (chipset->aud_quiet == 0x0Fu) {
        return;                     /* every channel in 000 with DMA off (D1) */
    }
    for (channel = 0u; channel < 4u; channel++) {
        if ((chipset->aud_quiet & (uint8_t)(1u << channel)) != 0u) {
            continue;
        }
        if (timing->hpos == AUD_SLOT0 + 2 * channel) {
            aud_service(chipset, channel, storage);
        }
        aud_arc(chipset, channel, changed);   /* ends by re-deriving the bit */
    }
}
```

`aud_service` for a quiescent channel is a no-op in the ungated model
(`aud_dr == 0 || !aud_on` — the second holds by definition), so skipping
it is exact. A pending `aud_dr` with DMA off (a request left behind by
001→000) stays pending in both models until DMA is re-enabled, at
which point the DMACON write clears the bit and 000→001 re-raises the
request as before.

### D4 — The proof: equivalence at every instant, and the instrument that shows it

**The argument (F-AQ6).** For a quiescent channel the ungated model's
colour clock performs exactly `aud_percnt := aud_per` and nothing else:
no `changed`, no bus cycle, no interrupt, no other field. `aud_percnt`
and `aud_per` can differ only between a write to AUDxPER and the next
tick; D2 makes that tick's arc run in the gated model; so at every
instant — after any write, after any tick — the two models hold
identical state. There is no colour-clock quantisation to disclose and
no convention to row.

**The instrument — the audio-state golden.** A generator inside the new
suite records, for each scenario, a per-colour-clock snapshot of the
audio observables: the fourteen per-channel fields × 4 (ADR-0029 D1),
`adkcon`, DMACON's audio bits, INTREQ's audio bits and the `changed`
flag's consequence (`am_chipset_ipl`). Gate 3 runs the generator on
main BEFORE any engine edit (commit b27d9f4) and commits the goldens
under `tests/machine/golden/audio_state_<scenario>.golden`; the
post-R0432 build must reproduce every golden byte for byte. Scenarios:
the R0413 suite's groups 2–8 (start sequence, cadence, main loop,
chaining, enable/disable including DMA off mid-output, direct mode,
attach), node02D9's sinewave listing, and this release's own: AUDxPER
written while idle (the stale-then-reload sequence), DMACON toggled at
every colour clock of a line, a channel left with `aud_dr` pending by
001→000 and re-enabled, and a 100-frame idle run. Second instrument:
the R0396 per-cycle bus trace over one PAL frame (70,824 CCK) with
channel 0 playing a DMA waveform, at two offsets, pre- and post-change
identical. Third: `test_audio_dma.c` unchanged and green.

### D5 — Gate 3 bounds and Gate 4 obligations

**Files:** `include/aminds/am_chipset.h` (the field; the header's
`aud_tick` description), `src/machine/am_chipset.c` (`aud_tick`,
`aud_arc`'s re-derivation, the DMACON and AUDx write cases, reset, the
comment that ADR-0029 ratified — annotated, not deleted),
`src/hal/rpi4/main.c` and `mmu.h` (the `sizeof` figure: +1 byte plus
alignment — measured, not predicted), a new
`tests/machine/test_audio_quiescence.c`, the goldens under
`tests/machine/golden/`, `CMakeLists.txt`, the release folder, the
state file at Gate 5, ADR-0029's annotation. **No other file.** No
frozen suite changes (a claim, to be verified by the sweep: `aud_tick`,
`aud_quiet`, `no enable gate`, `freeze switch`, `AUDxON`, `percntrld`,
`every colour clock` across `src/`, `include/`, `tests/`, `docs/adr/`,
the state file).

**Obligations:**
1. **Goldens** (D4): generated from main before the edit; reproduced
   byte-identically after; the generator's own determinism shown by two
   generations from the same build being identical.
2. **The invariant:** at every colour clock of every scenario, each
   bit of `aud_quiet` equals its definition.
3. **R0413's suite:** 230 checks unchanged and green.
4. **R0396 trace:** one PAL frame, channel 0 playing, two offsets, pre
   and post identical.
5. **DMA off mid-output** (node00E1): a channel in 010/011 with AUDxEN
   cleared runs to its own exit arc on the same colour clock as before
   (in the golden) — the case ADR-0029's comment protects.
6. **Direct mode:** an AUDxDAT write with DMA off and no interrupt
   pending enters 010 inside the write and the interrupt lands on the
   same clock as before; a write with the interrupt pending sets
   `aud_datpend` and the channel stays quiescent until INTREQ is
   cleared AND the next write arrives (the entry is write-triggered).
7. **AUDxPER while idle:** after the write `aud_percnt` is stale in
   both models; after the next tick it equals `aud_per` in both.
8. **The figure, host:** `timed68k` Release wall clock before and after
   on the same host, same session; expected saving ≈ 7 ns/CCK (the
   `NO_AUDIO` variant); recorded in the validation report, labelled as
   the host proxy.
9. **The figure, target:** owed to RTF-3's shared validation campaign
   (one session, Francesco's alone), not to this release's freeze.
10. **Mutations Gate 3 must catch:** the DMACON invalidation removed
    (a channel enabled while quiescent never starts); the AUDxPER
    invalidation removed (stale `percnt` after a write, visible in the
    golden); the AUDxDAT invalidation removed (direct mode's state
    change with the bit still set — the arc never runs); the
    re-derivation placed before the arc instead of after; the early
    return keyed on DMAEN instead of the mask (a channel in the main
    loop with DMA off frozen — node00E1's case); reset leaving the mask
    0 (no saving — caught by the invariant check, not by a golden).

## Alternatives considered and rejected

- **(A) Gate on DMAEN, or on "no AUDxEN set" (a freeze switch).**
  Rejected: exactly the shape ADR-0029's comment forbids — a channel in
  the main loop with DMA turned off must run to its exit arc (F-AQ4).
- **(B) Compute the quiescence predicate per channel per clock instead
  of caching it.** Rejected: two loads and two compares per channel per
  clock recover perhaps half of the saving; the cache costs one load
  and one compare for all four, and its correctness is an invariant
  the suite asserts every clock.
- **(C) Skip only `aud_service` and keep the arc.** Rejected: the arc
  is the cost; the service is already a two-compare early return.
- **(D) Update `aud_percnt` at the AUDxPER write while quiescent
  instead of clearing the bit.** Rejected: it would make the gated
  model reload one tick EARLIER than the ungated one — observable in a
  per-instant state comparison, and a divergence for the golden to
  catch; D2's clear-and-re-derive reproduces the ungated timing
  exactly.
- **(E) Fold the invalidation into `derive_ipl` or the tick's
  `changed` path.** Rejected: neither runs on a plain AUDxPER write.
- **(F) Do nothing until RTF-1 has measured the target.** Rejected by
  Francesco's decision of 2026-09-04: the design spends no reserve and
  is valid whatever the session says; the target figure is owed to
  RTF-3's campaign, not to this release.

## Consequences

- The audio engine costs nothing on a colour clock on which it can do
  nothing, and exactly what it cost before on every other clock.
- ADR-0029's "no enable gate" sentence is annotated in place: still
  true of the arcs; the gate is on quiescence, not on enable.
- `sizeof(am_machine_t)` grows by one byte plus alignment; the HAL
  assertion moves.
- The audio-state golden is a new frozen instrument
  (`tests/machine/golden/`), generated once from the pre-change build
  and reproduced by every later build — the same shape as
  `rulez68k.golden`; the Denise gate release will need its own
  (Display Representation lines and CLXDAT per period).
- The ungated-engine pattern (dossier, Group A) loses one of its three
  instances; Denise and serial remain, each its own release.
- Live-register rows at the freeze: none new (no convention); the
  RTF-3 campaign row gains "R0432 — target figure owed".

## Future implications

- The Denise idle gate (RTF-3's next release) follows the same shape —
  a derived mask, write-site invalidation, a per-line golden — but must
  additionally preserve CLXDAT's continuous PF1–PF2 bit and the
  per-line publication; it goes to the Denise owner's Gate 2.
- If RTF-1 shows the deficit is per visit, the same mask pattern is
  what next-event scheduling (E1) would consume: a quiescent engine is
  one with no next event.
