# ADR-0041 — The audio quiescence gate: skipping a channel's evaluation while it can do nothing

- **Status:** **Proposed** (Gate 1 draft, 2026-09-04; **revised the same
  day after Gate 2 attempt 1** — blind Opus,
  `releases/R0432_Audio_Quiescence_Gate/docs/gate2_review_attempt1.md`,
  FAIL with bounded remedy: B-1 the equivalence proof was FALSE — every
  exit arc into 000 leaves `aud_percnt` stale (011→000 fires at perfin,
  so a channel enters 000 with `aud_percnt == 1`) and the idle
  self-arc's reload on the NEXT clock is exactly what a frozen R0413
  assertion checks; the predicate gains the equality the idle arc
  restores; B-2 F-AQ3's node0013 quotation was not in the corpus — a
  §6.4 failure, re-sourced from node0013's real text and node00F2;
  C-1–C-10 applied; marked "*attempt 1: Bn/Cn*"). Targeted second
  blind pass pending on D1/D2/D4 and the re-sourced F-AQ3. **Model, read from the settings files:** the project's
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
QUIESCENT, defined as **`aud_state[x] == AM_CHIPSET_AUD_IDLE &&
!aud_on(chipset, x) && aud_percnt[x] == aud_per[x]`** (`aud_on` =
DMAEN and AUDxEN both set, node0170). The third term is *attempt 1's
B-1*: the three exit arcs into 000 (001→000, 101→000, 011→000) carry no
actions (ADR-0029 D2), and 011→000 fires at perfin, so a channel
ENTERS 000 with `aud_percnt == 1` and the idle self-arc's `percntrld`
on the next clock is real work the ungated model performs — R0413's
suite asserts it ("the idle self-arc's [percntrld] keeps the period
counter loaded"). **The reusable form of the finding: a quiescence
predicate must include every equality the idle arc would restore, not
merely the state and the enable.** With the term, a channel becomes
quiescent one clock after entering 000 — after the reload — and stays
so until a write changes `aud_per`, DMACON, or the state.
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

- **DMACON write** — at the shared SET/CLR tail of
  `am_chipset_custom_write` (the case itself only selects
  `target`/`mask`; the store happens in the tail), guarded on `reg ==
  AM_CHIPSET_CUSTOM_DMACON` in the form R0417's three-clause precedent
  established there, and named as the tail's second engine-state write
  (*attempt 1: C-2*): `aud_quiet = 0` (all four bits) — the cheap,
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
- **After every `aud_arc` call, `aud_tick` re-derives that channel's
  bit** from the definition (state, `aud_on`, `aud_percnt == aud_per`)
  — one line in `aud_tick` immediately after the call, `aud_arc` being
  called from nowhere else; `aud_arc`'s eight returns and ADR-0029 D2's
  arc-by-arc transcription are untouched (*attempt 1: C-3*). This is
  the only place a bit is SET.
- **The attach delivery is a second writer of a quiescent channel's
  `aud_per`/`aud_vol`** (*attempt 1: C-1*; node00F2's glossary:
  percntrld "can also be written by attach mode"): channel x's
  `aud_attach` delivers to channel **x + 1** (never to itself; channel
  3 delivers to nothing) through `aud_deliver`, which routes through
  `am_chipset_custom_write` (ADR-0029 D5's one spelling, three writers)
  — so the AUDx write-site clear above catches it. The gate depends on
  three facts, stated as dependencies (§16.3): (i) that routing; (ii)
  the x + 1 direction; (iii) `aud_tick`'s ASCENDING channel order, so
  the clear lands before the receiving channel's own iteration reads
  the mask (the mask is read per iteration, never snapshotted before
  the loop). ADR-0029 D7's "the order among the four channels is free"
  is narrowed by this release to "free, except that the mask is read
  live" — annotated there.
- **Not invalidated, with the reason stated (F-AQ5, *attempt 1: C-6*):**
  ADKCON writes — an attach bit's CONSEQUENCE for a quiescent channel is
  a write to its PER/VOL latch that arrives through the write path
  (above), and the bits themselves are read only by the main-loop arcs
  and by `aud_attach`, never by a channel in 000; INTREQ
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
        aud_arc(chipset, channel, changed);
        aud_requiet(chipset, channel);        /* the one place a bit is SET (D2) */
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

**The argument (F-AQ6, corrected by *attempt 1: B-1*).** For a channel
in 000 with DMA off the ungated model's colour clock performs exactly
`aud_percnt := aud_per` and nothing else: no `changed`, no bus cycle,
no interrupt, no other field. That assignment is a no-op iff
`aud_percnt == aud_per` already — which is the third term of D1's
predicate. The two can differ (a) after a write to AUDxPER or an attach
delivery into the channel (both clear the bit at the write site, D2),
and (b) on the clock a channel ENTERS 000 by an action-less exit arc
(the bit is re-derived after that arc and is 0 because `aud_percnt` is
stale; the next clock's self-arc reloads it and the re-derivation then
sets the bit). So at every instant — after any write, after any tick —
the gated and ungated models hold identical state. No convention is
rowed.

**The instrument — the audio-state golden, specified as an artifact
(*attempt 1: C-10*).** Location: `tests/machine/golden/audio_state_<scenario>.golden`,
text, one record per colour clock, fields in this fixed order: `cck`;
for channel 0..3 the fourteen ADR-0029 D1 fields in D1's order (`lc,
len, per, vol, dat, ptr, lencnt, percnt, outbuf, state, dr, dmasen,
intreq2, datpend`); then `adkcon`, `dmacon & 0x020F` (DMAEN + AUDxEN),
`intreq & 0x0780` (the four audio bits), `dma_slot_taken`, and the IPL
`am_chipset_ipl` reports. Driver: the new suite's scenario functions,
each a deterministic register script on a freshly reset machine; length
bound: two PAL frames per scenario (141,648 records), the 100-frame idle
scenario sampled once per line. Generator: the suite itself, invoked
with `--generate <dir>`; the same binary in check mode compares. Commit
order, auditable: the goldens land in their own commit whose PARENT is
the last commit before any engine edit, and the Gate 3 notes record
that parent's hash and the goldens' sha256. Gate 3 runs the generator on
main BEFORE any engine edit (commit b27d9f4) and commits the goldens
under `tests/machine/golden/audio_state_<scenario>.golden`; the
post-R0432 build must reproduce every golden byte for byte. Scenarios:
the R0413 suite's groups 2–8 (start sequence, cadence, main loop,
chaining, enable/disable including DMA off mid-output, direct mode,
attach), node02D9's sinewave listing, and this release's own: AUDxPER
written while idle (the stale-then-reload sequence), DMACON toggled at
every colour clock of a line, a channel left with `aud_dr` pending by
001→000 and re-enabled, a 100-frame idle run, and **the B-1 witness**: a
channel that exits 011→000 at perfin, whose `aud_percnt` must read 1 on
the exit clock and `aud_per` on the next, in both models. Second
instrument, re-labelled (*attempt 1: C-5*): the R0396 per-cycle bus
trace records granted CPU bus cycles only and is BLIND to audio DMA; it
is kept as a NON-INTERFERENCE check (one PAL frame, channel 0 playing,
two offsets: the CPU's cycles and grants identical pre and post), and
the audio DMA's own timing is covered by the golden's `dma_slot_taken`
and `aud_ptr` per clock. Third: `test_audio_dma.c` unchanged and
green.

### D5 — Gate 3 bounds and Gate 4 obligations

**Files:** `include/aminds/am_chipset.h` (the field; the header's
`aud_tick` description), `src/machine/am_chipset.c` (`aud_tick`,
`aud_arc`'s re-derivation, the DMACON and AUDx write cases, reset, the
comment that ADR-0029 ratified — annotated, not deleted),
`src/hal/rpi4/main.c` (two sites: the assertion and its comment) and
`mmu.h` (the `sizeof` figure: +1 byte plus alignment — measured, not
predicted; *attempt 1: C-4*), a new
`tests/machine/test_audio_quiescence.c`, the goldens under
`tests/machine/golden/`, `CMakeLists.txt`, the release folder,
ADR-0029's annotation, and — the live register (*attempt 1: C-9*):
the Roadmap revision is approved but not yet written into
`Aminds_Strategic_Roadmap_v1.4.md` and no RTF state file exists, so
**R0432 freezes into `CUSTOM_CHIPSET_MILESTONE_STATE.md` §3d (the
performance cadence and its campaign rows) as an interim**, stated
here so the rows have a referent; the Roadmap v1.5 text and an RTF
state file are owed as a separate act. **No other file.** No frozen
suite changes (a claim, to be verified by the sweep: `aud_tick`,
`aud_quiet`, `no enable gate`, `freeze switch`, `AUDxON`, `percntrld`,
`every colour clock`, `fifty-seven|FIFTY-SEVEN` — the select count,
unchanged by this release, five hits in `test_audio_dma.c` to
disposition as unchanged — across `src/`, `include/`, `tests/`,
`docs/adr/`, the state file).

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
   both models; after the next tick it equals `aud_per` in both. **The
   exit into 000:** on the clock a channel leaves 011 (or 001, 101) for
   000, `aud_percnt` holds the value the exit left (1 at perfin); one
   clock later it equals `aud_per`; the bit is 0 on the exit clock and 1
   after the reload (*attempt 1: B-1*).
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
    0 (no saving — caught by the invariant check, not by a golden);
    **the `aud_percnt == aud_per` term dropped from the predicate (the
    B-1 witness: `aud_percnt` frozen at 1 after 011→000 — caught by
    the golden AND by R0413's own assertion); the mask snapshotted
    before `aud_tick`'s loop instead of read per iteration (an attach
    delivery to channel x + 1 in the same clock is missed for one
    clock); `aud_attach` short-circuited to a direct store into
    `aud_per` (bypassing the write path and its clear)** (*attempt 1:
    C-1*).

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
  true of the arcs; the gate is on quiescence, not on enable. Its D7
  ("the order among the four channels is free") gains the note that
  the mask is read live per iteration and the loop is ascending, which
  is what makes an attach delivery to x + 1 visible in the same clock
  (*attempt 1: C-1*).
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
