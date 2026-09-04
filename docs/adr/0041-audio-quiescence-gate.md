# ADR-0041 — The audio quiescence gate: skipping a channel's evaluation while it can do nothing

- **Status:** **RATIFIED by Francesco, 2026-09-04** — his reply "i
  ratificate, go ahed" to the summary that presented ADR-0041, the
  ADR-0029 D7 amendment and ADR-0042 together as the three pending
  decisions (recorded verbatim so the reading is his to correct). Gate
  3 follows on a release branch, goldens first. History: Proposed as a Gate 1 draft, 2026-09-04; **revised the same
  day after Gate 2 attempt 1** — blind Opus,
  `releases/R0432_Audio_Quiescence_Gate/docs/gate2_review_attempt1.md`,
  FAIL with bounded remedy: B-1 the equivalence proof was FALSE — every
  exit arc into 000 leaves `aud_percnt` stale (011→000 fires at perfin,
  so a channel enters 000 with `aud_percnt == 1`) and the idle
  self-arc's reload on the NEXT clock is exactly what a frozen R0413
  assertion checks; the predicate gains the equality the idle arc
  restores; B-2 F-AQ3's node0013 quotation was not in the corpus — a
  §6.4 failure, re-sourced from node0013's real text and node00F2;
  C-1–C-10 applied; marked "*attempt 1: Bn/Cn*"; **Gate 2 attempt 2**
  — targeted blind Opus, `gate2_review_attempt2.md`, **PASS WITH
  CONDITIONS**: B-1/B-2 closed by seven compiled witnesses; six text
  conditions applied here, marked "*attempt 2: Cn*" — the significant
  one, C-1: ADR-0029 D7's ratified "their order among themselves is
  FREE" is FALSE and guest-observably so (a reversed channel loop
  diverges on attach-linked channels and never re-converges), because
  an attach delivery lands in the same colour clock as the receiving
  channel's reload arc; the ascending order was already load-bearing
  at R0413 and R0432 adds a second dependency on it). **Ratifying this
  ADR therefore also ratifies an amendment to ADR-0029 D7 — a second
  ratification act, named as such.** **Model, read from the settings files:** the project's
  `.claude/settings.json` carries a `permissions` block and nothing
  else; `~/.claude/settings.json` carries `"model": "opus"` — Gates 0
  and 1 configured on Opus, a rule-13 deviation recorded under rule 14;
  Gate 0 escalates Gates 2 and 3 to Opus in their own right. Release
  document: `releases/R0432_Audio_Quiescence_Gate/R0432_Audio_Quiescence_Gate.md`.
- **Date:** 2026-09-04.

### Gate 3 annotation (2026-09-04) — appended, the ratified text above unchanged

Recorded under Gate Model Policy rule 14. Branch
`release/r0432-audio-quiescence-gate`, two commits (`d7e0a51` the
goldens, `70c02ed` the gate), cut from `main` at `689e5e2`; not merged,
not pushed, **not frozen** (Gates 4 and 5 remain separate). Full
detail: `releases/R0432_Audio_Quiescence_Gate/docs/gate3_implementation_notes.md`;
the specification, written before any code:
`.../specs/audio_quiescence_implementation.md`.

**Outcome.** D1–D5 implemented as ratified. Fifteen goldens generated
from the pre-change engine and reproduced BYTE FOR BYTE afterwards
(101,300 records, zero differences). `verify` 28,320/0 against a
baseline of 28,205/0 at `main` — the delta is exactly the new suite's
115 checks, so no frozen suite moved. R0413's 230 checks green and
`test_audio_dma.c` unmodified. R0396 non-interference trace identical
pre and post at both offsets (35,258 records each). R0365's guest
bit-identity assertion unchanged (26,916,013 steps, 134,782,603 colour
clocks). Host proxy: **8.602 s → 7.743 s** (median of three each,
Release, same session), a saving of **6.37 ns/CCK of 63.82**, against
D5 obligation 8's expectation of ≈ 7.0.

**Deviations (rule 14).**

- **D-1 — `am_chipset_init` gains the mask's line too, although D2
  names reset only.** `am_chipset_init` does not call
  `am_chipset_reset`; it memsets and then writes every field whose
  canonical value is not zero (`pot_open`, `pot_pin`, `joy_pins`,
  `ser_rxd`, `ser_rx_prev`). A mask of 0 after init would still be
  SOUND and would converge after one colour clock, but D1's own
  placement argument — two machines in the same state carry the same
  mask — is what makes the sibling line necessary. Same file, same
  field, one line. Its own mutation (M7) is in the table.
- **D-2 — `src/hal/rpi4/main.c` and `mmu.h` are NOT edited.** D5 puts
  them in bounds so that the MEASURED figure, whatever it is, is what
  they state. Measured: `sizeof(am_machine_t)` **UNCHANGED at
  1,319,000** and `sizeof(am_chipset_t)` at **8,056**, on host gcc, on
  `aarch64-linux-gnu-gcc` and in the `aarch64-none-elf` cross build —
  the byte lands in existing padding, confirming *attempt 2: C-4a*.
  There was nothing to correct, and editing them would have been a
  change with no reason.
- **D-3 — the two state files are NOT touched at Gate 3.** D5's
  §3d/live-register rows (the ascending-order convention, the RTF-3
  target-figure row) are Gate 5 closure text by the release document's
  own Gate plan. Recorded so Gate 5 does not find them half done.
- **D-4 — one internal inconsistency in this ADR, disclosed rather
  than silently resolved.** D4 names the goldens' home
  `tests/machine/frozen/` twice, with the reason that closes *attempt
  2: O-2*; D5's file list and Consequences still say
  `tests/machine/golden/`, the pre-condition-pass wording. Gate 3 used
  `tests/machine/frozen/` — the later, reasoned text. The two stale
  mentions are Gate 5's clean-text step.

**Renderings the ADR did not fix (§6.4, least invented state).** R-1
the field's offset (after the audio block); R-2 the DMACON guard is one
clause, not R0417's three, and why; R-3 the AUDx clear sits BEFORE the
inner switch, the only position that covers AUDxDAT's early return;
R-4 `aud_requiet` is a function, so the predicate exists exactly once;
R-5 the golden's home (D-4 above); R-6 a scripted write lands before
the colour clock's `am_bus_elapse` and the record is taken after it;
R-7 the init line (D-1 above); R-8 the suite compiles under
`-DAM_R0432_PREGATE` against an engine with no `aud_quiet`, which is
how the goldens were produced and how anyone can re-derive them from
the parent commit.

**Mutations.** All twelve of D5 obligation 10's list applied and
caught — nine by the goldens and the invariant, two by the direct
reset/init checks, one by the compiler. **One survived on the first
pass and exposed a test-authoring bug**: "reset leaving the mask 0" was
invisible because the check was taken after `am_machine_reset`, whose
CPU reset-vector fetches cost eight colour clocks and re-derive the
mask before any assertion can see it. Fixed by asserting directly after
`am_chipset_reset`, with no colour clock in between — which is what
obligation 2's word "directly" means, and what *attempt 2: C-2*
anticipated.

**No MC68000 behaviour was uncertain at any point**; §6.4's
stop-and-flag rule was not triggered. **No Bare-Metal Target Validation
was performed or simulated** — obligation 9 remains owed to RTF-3's
shared campaign, Francesco's session alone.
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
  changes. **ADR-0029 D7 (*attempt 2: C-1*) — AMENDED, not annotated:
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
DMAEN and AUDxEN both set, node0170). The third term is *attempt 1's
B-1*: the three exit arcs into 000 (001→000, 101→000, 011→000) carry no
actions (ADR-0029 D2), and 011→000 fires at perfin, so a channel
ENTERS 000 with `aud_percnt == 1` and the idle self-arc's `percntrld`
on the next clock is real work the ungated model performs — R0413's
suite asserts it ("the idle self-arc's [percntrld] keeps the period
counter loaded"). **The reusable form of the finding: a quiescence
predicate must include every equality the idle arc would restore, not
merely the state and the enable.** The three exits into 000 differ (*attempt 2: C-3*): after **011→000**
(at perfin) `aud_percnt` is 1 and differs from `aud_per` unless `aud_per
== 1`, so the channel becomes quiescent one clock later, after the
self-arc's reload; after **001→000** and **101→000** no arc between
the 000→001 load and the exit touched `aud_percnt`, so `aud_percnt ==
aud_per` already holds and the channel is quiescent on the exit clock
itself. It is a cache of that definition, never a decision of its own.
**The invariant, in two parts (*attempt 2: C-2*):** SOUNDNESS, at every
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
  the loop). **The ascending order was ALREADY load-bearing at R0413
  (*attempt 2: C-1*)**: the delivery lands in the same colour clock as
  the receiving channel's own reload arc, so reversing the loop changes
  guest-observable behaviour (the reviewer's witness: two attach-linked
  channels at equal periods, 321 of 600 clocks diverging); ADR-0029 D7's
  "FREE" and the code comment's reason ("a back-up latch neither
  channel's arcs read within the same colour clock") were both wrong.
  R0432 adds a second dependency on the same order and rows it as a
  convention (Consequences), and this must close before the goldens are
  generated, since generating them freezes the choice.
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
(*attempt 1: C-10*).** Location: `tests/machine/frozen/audio_state_<scenario>.golden`,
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
the last commit before any engine edit (no hash pinned here — *attempt
2: C-6*), and the Gate 3 notes record that parent's hash and the
goldens' sha256. Location (*attempt 2: O-2*): `tests/machine/frozen/`,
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
`mmu.h` (the `sizeof` figure — measured, never predicted: the reviewer
measured `sizeof(am_machine_t)` UNCHANGED at 1,319,000 with the byte
landing in existing padding, on host gcc and aarch64 alike — *attempt
2: C-4a*; the files are in bounds so that the measured figure, whatever
it is, is what they state), a new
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
`every colour clock`, `fifty-seven|FIFTY-SEVEN` — ADR-0029 D1's FIELD
count (14 × 4 + adkcon; the audio selects number 24 — *attempt 2:
C-4b*), with EIGHT hits to disposition: five in `test_audio_dma.c`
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
2. **The invariant, two parts (*attempt 2: C-2*):** SOUNDNESS at every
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
   models: ADR-0029's behaviour, not this release's (*attempt 2: C-5*).
7. **AUDxPER while idle:** after the write `aud_percnt` is stale in
   both models; after the next tick it equals `aud_per` in both. **The
   three exits into 000, separately (*attempt 1: B-1; attempt 2: C-3*):**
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
    soundness alone would not give — *attempt 2: C-2*); the HAL `sizeof`
    figure updated without measuring (*attempt 2: C-4a*);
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
- `sizeof(am_machine_t)`: measured at Gate 3, not predicted — the
  reviewer's measurement says the new byte lands in padding and the
  figure does not move (*attempt 2: C-4a*); the HAL files state
  whatever the compiler says.
- This release is the first to depend on ADR-0029 D5's "one spelling,
  three writers" for CORRECTNESS rather than tidiness: the single
  `aud_per` write site is what lets D2's six-register rule catch the
  attach delivery (*attempt 2: O-3*).
- The audio-state golden is a new frozen instrument
  (`tests/machine/golden/`), generated once from the pre-change build
  and reproduced by every later build — the same shape as
  `rulez68k.golden`; the Denise gate release will need its own
  (Display Representation lines and CLXDAT per period).
- The ungated-engine pattern (dossier, Group A) loses one of its three
  instances; Denise and serial remain, each its own release.
- Live-register rows at the freeze (*attempt 2: C-1*): **one convention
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
