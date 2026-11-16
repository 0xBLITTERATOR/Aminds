# ADR-0041 — The audio quiescence gate: skipping a channel's evaluation while it can do nothing

- **Status:** **RATIFIED by Francesco, 2026-09-04** ("i ratificate, go
  ahed", on the summary that presented this ADR, the ADR-0029 D7
  amendment and ADR-0042 as three decisions), **implemented and FROZEN
  with R0432 the same day** (verify 28,324 / 0; fifteen audio-state
  goldens generated from the unmodified engine and reproduced byte for
  byte). This is the clean ratified text produced at Gate 5; the two
  Gate 2 attempts, the ratification and the Gate 3 annotations are
  recorded with their dates in
  `releases/R0432_Audio_Quiescence_Gate/docs/adr_history.md` and in the
  release folder's `gate2_review_attempt{1,2}.md` and
  `gate3_implementation_notes.md`. Nothing decided there is absent here.
- **Model:** Gates 0–3 configured on Opus (the user-level settings file
  pins `"model": "opus"`; the project file carries no pin) — a rule-13
  deviation for Gates 0 and 1, recorded under rule 14; Gate 0 escalates
  Gates 2 and 3 to Opus in their own right.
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
  changes. **ADR-0029 D7 — AMENDED, not annotated:
  its "their order among themselves is FREE — stated, not accidental"
  is withdrawn; the order is ASCENDING and load-bearing (the attach
  delivery from channel x lands in the same colour clock as channel
  x + 1's own reload arc, so x must run first), and the code comment
  giving the wrong reason is corrected in place. This amendment is
  its own ratification act.**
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
DMAEN and AUDxEN both set, node0170). The third term is needed
because the three exit arcs into 000 (001→000, 101→000, 011→000) carry no
actions (ADR-0029 D2), and 011→000 fires at perfin, so a channel
ENTERS 000 with `aud_percnt == 1` and the idle self-arc's `percntrld`
on the next clock is real work the ungated model performs — R0413's
suite asserts it ("the idle self-arc's [percntrld] keeps the period
counter loaded"). **The reusable form of the finding: a quiescence
predicate must include every equality the idle arc would restore, not
merely the state and the enable.** The three exits into 000 differ: after **011→000**
(at perfin) `aud_percnt` is 1 and differs from `aud_per` unless `aud_per
== 1`, so the channel becomes quiescent one clock later, after the
self-arc's reload; after **001→000** and **101→000** no arc between
the 000→001 load and the exit touched `aud_percnt`, so `aud_percnt ==
aud_per` already holds and the channel is quiescent on the exit clock
itself. It is a cache of that definition, never a decision of its own.
**The invariant, in two parts:** SOUNDNESS, at every
instant — bit x set ⟹ definition(x) true — is what the equivalence
needs and what the acceptance suite asserts at every colour clock;
COMPLETENESS — bit x == definition(x) — holds at the end of any tick in
which nothing wrote that channel's inputs after `aud_tick`'s point in
the engine order (ADR-0029 D7's write-ordering contract: the Copper's
MOVE lands later in the same clock, so a bit can be 0 for one clock
while the definition is true — D2's rules are deliberately
over-approximate in that direction, never the other). Reset: 0x0F — every channel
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
  established there, and named as the tail's second engine-state write: `aud_quiet = 0` (all four bits) — the cheap,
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
  arc-by-arc transcription are untouched. This is
  the only place a bit is SET.
- **The attach delivery is a second writer of a quiescent channel's
  `aud_per`/`aud_vol`**: channel x's
  `aud_attach` delivers to channel **x + 1** (never to itself; channel
  3 delivers to nothing) through `aud_deliver`, which routes through
  `am_chipset_custom_write` (ADR-0029 D5's one spelling, three writers)
  — so the AUDx write-site clear above catches it. The gate depends on
  three facts, stated as dependencies (§16.3): (i) that routing; (ii)
  the x + 1 direction; (iii) `aud_tick`'s ASCENDING channel order, so
  the clear lands before the receiving channel's own iteration reads
  the mask (the mask is read per iteration, never snapshotted before
  the loop). **The ascending order was ALREADY load-bearing at R0413**: the delivery lands in the same colour clock as
  the receiving channel's own reload arc, so reversing the loop changes
  guest-observable behaviour (the reviewer's witness: two attach-linked
  channels at equal periods, 321 of 600 clocks diverging); ADR-0029 D7's
  "FREE" and the code comment's reason ("a back-up latch neither
  channel's arcs read within the same colour clock") were both wrong.
  R0432 adds a second dependency on the same order and rows it as a
  convention (Consequences), and this must close before the goldens are
  generated, since generating them freezes the choice.
- **Not invalidated, with the reason stated (F-AQ5):**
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

**The argument (F-AQ6).** For a channel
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

> **[Amended by ADR-0041 Amendment A1 (R0559), RATIFIED by Francesco 2026-11-15** — *"R0559 A1: ratifico; ordine audio; Q1 a; Q2 a; Oracolo no; Q3 b"* — **(1)]**: from R0559 the sentence reads *identical **exact** state*. The period counter's decrement of a non-quiet channel in 010/011 is deferred between observation points (a debt and a horizon, `aud_lazy_debt` and `aud_lazy_left`), the field is renamed `aud_percnt_stored`, and the counter is read through `am_chipset_aud_percnt` (stored minus the debt for a non-quiet channel): the stored field alone is no longer the model's value between observations. The golden instrument below gains that one reader (the accessor) and nothing else; D1-D3 stand. The amendment's text is `releases/R0559_Lazy_Audio/docs/adr_0041_a1_draft.md`.

**The instrument — the audio-state golden, specified as an artifact.** Location: `tests/machine/frozen/audio_state_<scenario>.golden`,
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
the last commit before any engine edit (no hash pinned here), and the Gate 3 notes record that parent's hash and the
goldens' sha256. Location: `tests/machine/frozen/`,
the "frozen" name the project's one existing golden already uses
(`tests/execution/frozen/rulez68k.golden`), placed with the machine
suites that generate and check them rather than under the guest
execution tree; the Denise golden (R0433) inherits the convention. Gate 3 runs the generator on
main BEFORE any engine edit (commit b27d9f4) and commits the goldens
under `tests/machine/frozen/audio_state_<scenario>.golden`; the
post-R0432 build must reproduce every golden byte for byte. Scenarios:
the R0413 suite's groups 2–8 (start sequence, cadence, main loop,
chaining, enable/disable including DMA off mid-output, direct mode,
attach), node02D9's sinewave listing, and this release's own: AUDxPER
written while idle (the stale-then-reload sequence), DMACON toggled at
every colour clock of a line, a channel left with `aud_dr` pending by
001→000 and re-enabled, a 100-frame idle run, and **the B-1 witness**: a
channel that exits 011→000 at perfin, whose `aud_percnt` must read 1 on
the exit clock and `aud_per` on the next, in both models. Second
instrument, re-labelled: the R0396 per-cycle bus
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
`mmu.h` (the `sizeof` figure — measured, never predicted: the reviewer
measured `sizeof(am_machine_t)` UNCHANGED at 1,319,000 with the byte
landing in existing padding, on host gcc and aarch64 alike; the files are in bounds so that the measured figure, whatever
it is, is what they state), a new
`tests/machine/test_audio_quiescence.c`, the goldens under
`tests/machine/frozen/`, `CMakeLists.txt`, the release folder,
ADR-0029's annotation, and — the live register:
the Roadmap revision is approved but not yet written into
`Aminds_Strategic_Roadmap_v1.4.md` and no RTF state file exists, so
**R0432 freezes into `CUSTOM_CHIPSET_MILESTONE_STATE.md` §3d (the
performance cadence and its campaign rows) as an interim**, stated
here so the rows have a referent; the Roadmap v1.5 text and an RTF
state file are owed as a separate act. **No other file.** No frozen
suite changes (a claim, to be verified by the sweep: `aud_tick`,
`aud_quiet`, `no enable gate`, `freeze switch`, `AUDxON`, `percntrld`,
`every colour clock`, `fifty-seven|FIFTY-SEVEN` — ADR-0029 D1's FIELD
count (14 × 4 + adkcon; the audio selects number 24), with EIGHT hits to disposition: five in `test_audio_dma.c`
(unchanged: the count of ADR-0029's fields is not changed by a field of
this ADR's), `include/aminds/am_chipset.h:62` and `:1713` (prose,
unchanged), and `src/machine/am_chipset.c:515` — "every one of their
fifty-seven fields has its own [reset line]" — which becomes FALSE the
moment reset gains `aud_quiet = 0x0F` and is re-worded ("fifty-seven
plus R0432's mask") — across `src/`, `include/`, `tests/`, `docs/adr/`,
the state file).

**Obligations:**
1. **Goldens** (D4): generated from main before the edit; reproduced
   byte-identically after; the generator's own determinism shown by two
   generations from the same build being identical.
2. **The invariant, two parts:** SOUNDNESS at every
   colour clock of every scenario — a set bit implies its definition;
   COMPLETENESS at the end of every tick in which no write to that
   channel's inputs landed after `aud_tick`'s point — bit equals
   definition; and, directly, `aud_quiet == 0x0F` after
   `am_chipset_reset`.
3. **R0413's suite:** 230 checks unchanged and green.
4. **R0396 trace:** one PAL frame, channel 0 playing, two offsets, pre
   and post identical.
5. **DMA off mid-output** (node00E1): a channel in 010/011 with AUDxEN
   cleared runs to its own exit arc on the same colour clock as before
   (in the golden) — the case ADR-0029's comment protects.
6. **Direct mode:** an AUDxDAT write with DMA off and no interrupt
   pending enters 010 inside the write and the interrupt lands on the
   same clock as before; a write with the interrupt pending sets
   `aud_datpend`; the channel then stays quiescent until the next
   AUDxDAT write (the entry is write-triggered) OR until DMA is enabled
   — and in that case the `datpend` left by the refused write drives
   001→101 on the first clock with no word fetched, identically in both
   models: ADR-0029's behaviour, not this release's.
7. **AUDxPER while idle:** after the write `aud_percnt` is stale in
   both models; after the next tick it equals `aud_per` in both. **The
   three exits into 000, separately:**
   after 011→000 `aud_percnt` is 1 on the exit clock (the bit 0 unless
   `aud_per == 1`) and equals `aud_per` one clock later (the bit 1);
   after 001→000 and after 101→000 `aud_percnt == aud_per` already and
   the bit is 1 on the exit clock itself.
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
    0 (no saving — caught by the direct post-reset check, which
    soundness alone would not give); the HAL `sizeof`
    figure updated without measuring;
    **the `aud_percnt == aud_per` term dropped from the predicate (the
    B-1 witness: `aud_percnt` frozen at 1 after 011→000 — caught by
    the golden AND by R0413's own assertion); the mask snapshotted
    before `aud_tick`'s loop instead of read per iteration (an attach
    delivery to channel x + 1 in the same clock is missed for one
    clock); `aud_attach` short-circuited to a direct store into
    `aud_per` (bypassing the write path and its clear)**.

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
  is what makes an attach delivery to x + 1 visible in the same clock.
- `sizeof(am_machine_t)`: measured at Gate 3, not predicted — the
  reviewer's measurement says the new byte lands in padding and the
  figure does not move; the HAL files state
  whatever the compiler says.
- This release is the first to depend on ADR-0029 D5's "one spelling,
  three writers" for CORRECTNESS rather than tidiness: the single
  `aud_per` write site is what lets D2's six-register rule catch the
  attach delivery.
- The audio-state golden is a new frozen instrument
  (`tests/machine/frozen/`), generated once from the pre-change build
  and reproduced by every later build — the same shape as
  `rulez68k.golden`; the Denise gate release will need its own
  (Display Representation lines and CLXDAT per period).
- The ungated-engine pattern (dossier, Group A) loses one of its three
  instances; Denise and serial remain, each its own release.
- Live-register rows at the freeze: **one convention
  row, owed and new — "`aud_tick` evaluates the four channels in
  ASCENDING order, and the order is load-bearing: channel x's attach
  delivery lands in the same colour clock as channel x + 1's reload
  arc, and R0432's quiescence mask is read per iteration | convention,
  R0413 (unstated) / R0432 (stated; ADR-0029 D7 amended) | trigger:
  hardware evidence about the intra-colour-clock delivery/reload
  order; owner: the milestone release flow"**; the RTF-3 campaign row
  gains "R0432 — target figure owed".

## Future implications

- The Denise idle gate (RTF-3's next release) follows the same shape —
  a derived mask, write-site invalidation, a per-line golden — but must
  additionally preserve CLXDAT's continuous PF1–PF2 bit and the
  per-line publication; it goes to the Denise owner's Gate 2.
- If RTF-1 shows the deficit is per visit, the same mask pattern is
  what next-event scheduling (E1) would consume: a quiescent engine is
  one with no next event.

## Amendment A1 (R0559) — the audio countdown deferred: a debt of pure-countdown colour clocks, paid at a closed set of observation points (RATIFIED by Francesco 2026-11-15: *"R0559 A1: ratifico; ordine audio; Q1 a; Q2 a; Oracolo no; Q3 b"*; proposed 2026-11-15)

Carries out his *"R0558: Q1 b, Q2 audio"* (R-BUS-LAZY re-opened, the audio countdown first, the CIA second). Full text, review history and the proofs: `releases/R0559_Lazy_Audio/docs/adr_0041_a1_draft.md` (revision 4), `docs/gate2_review_{1,2,3}.md` with their responses, `docs/gate3_implementation_notes.md`. Gate 2 was blind on Opus: attempts 1 and 2 BLOCKED, attempt 3 PASS.

- **A1.1 (D1), what is deferred:** only the period counter's decrement of a non-quiet channel in state 010 or 011 whose counter is neither 1 nor 0. Every arc, transition, request, `aud_service`, interrupt, output change and write is evaluated at the Reference's own colour clock, as before.
- **A1.2 (D2-D4), the state and the payment:** a debt and a horizon (`aud_lazy_debt`, `aud_lazy_left`); the field `aud_percnt` is renamed `aud_percnt_stored`; its exact value is read through `am_chipset_aud_percnt` (stored minus the debt, for a non-quiet channel). The payment (`aud_lazy_pay`) is one `static` function called from three places (O1-O3), observers never mutate.
- **A1.3 (D5, D6), the observation points are a closed set,** held by `tests/check_audio_lazy_structure.sh` at four levels, with its blind spots named.
- **A1.4, ADR-0041 D4 and ADR-0029 D1 annotated in place:** D4's *identical state* reads *identical **exact** state* (the golden instrument gains the accessor and nothing else); ADR-0029 D1's `aud_percnt` is `aud_percnt_stored`. D1-D3 stand. R0481's sentence *"nothing is deferred, batched or made lazy"* is annotated in `src/machine/am_chipset.c` and `releases/R0481_Audio_Event_Scheduling/`: true of R0481, false of R0559.
- **A1.5, the discipline stated once for reuse:** the order a deferred-evaluation amendment in the bus process follows (what is deferred; the state and its invariants; where the debt is paid; the closed table of observation points; the structural check; tests first; the three mandatory proofs: the Oracle at epsilon = 0, the whole-machine hash at every line, the bus trace). R0561's amendment of ADR-0022 cites it.
- **Does not amend:** the arc table (ADR-0029 D2), the order (D7), the delivery (D5), ADR-0045, ADR-0046/0067. No arc, no action, no encoding changes. The Frozen Reference is untouched.
- **Register:** two standing rows, **R-LA-OBS** (the closed set of observation points) and **R-LA-CLOCK** (the debt counts `aud_tick` calls), added to `SIMD_PATHS_MILESTONE_STATE.md` at the freeze.
- **Rework after the visit of 2026-11-15** (`gate3_implementation_notes.md` sections 14 and 15; section 15.1: *"No text of ADR-0041, ADR-0029, A1's draft, the Release Document or `reference/` is edited"*): P1 (the horizon pass stops when the horizon reaches 0: the same value, D3 unchanged) and F1 (`aud_attach` gives channels 0-3 the same truth, so the compiler no longer splits `aud_tick`'s channel loop). Neither changes this amendment's text: both are code, the value of every observation is the one D3 states.

| rev | date | by | what |
|---|---|---|---|
| A1 | 2026-11-15 | R0559 (Sonnet 5.5; Gate 2 blind on Opus) | Amendment A1 PROPOSED, revision 4 after three blind Gate 2 attempts (BLOCKED, BLOCKED, PASS) |
| A1-R | 2026-11-15 | Francesco | Amendment A1 RATIFIED: *"R0559 A1: ratifico; ordine audio; Q1 a; Q2 a; Oracolo no; Q3 b"*. Text unchanged but for its status. |
