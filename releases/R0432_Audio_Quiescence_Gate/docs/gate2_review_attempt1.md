# Gate 2 — Architecture Review (attempt 1, FULL) — R0432 / ADR-0041

**Artifacts under review.** `docs/adr/0041-audio-quiescence-gate.md`
(Proposed, Gate 1 draft); `releases/R0432_Audio_Quiescence_Gate/docs/research_gate0.md`;
`releases/R0432_Audio_Quiescence_Gate/R0432_Audio_Quiescence_Gate.md`.

**Reviewer:** Opus 5 (`gate-architecture-review`), blind and
independent. My reading of the audio engine was formed FIRST from
`src/machine/am_chipset.c`, `include/aminds/am_chipset.h`,
`tests/machine/test_audio_dma.c`, the mirrored AHRM corpus and
ADR-0029 — my own greps, my own re-run of the Gate 0 sweep, and an
executable witness compiled against the repository's own sources
(§4 below). The ADR's own equivalence argument was read only after I
had derived what a quiescent channel's colour clock actually does.

**Model in force:** Opus (`claude-opus-5`), this subagent's ordinary
frontmatter default. Read rather than assumed (§7.2): this
repository's `.claude/settings.json` carries a `permissions` block and
nothing else — no `model`, no `fallbackModel`, no effort key;
`~/.claude/settings.json` carries `"model": "opus"`,
`"agentPushNotifEnabled": true` and a `permissions` block. **Neither
file carries an `effortLevel` key**, so `CLAUDE.md`'s claim that the
user file "already forces `effortLevel: max` globally" remains untrue
of the files as they stand (R0431 attempt 2's O-6 and attempt 3's
header, unchanged — carried forward here as O-1). The Machine Timing
design-phase override does not apply: that phase closed 2026-08-24, so
no `model: fable` was owed and **no Fable→Opus substitution was made
or is being recorded**. **No fallback observed.**

**Date:** 2026-09-04. **HEAD:** `04d94a7`.

---

## 1. What is genuinely new

Gate 0's escalation finding is not re-litigated. Stated in my own
terms, the genuinely new architectural surface is:

**A derived per-engine RUN PREDICATE — a cached scalar inside
`am_chipset_t` whose value decides whether an engine's per-colour-clock
evaluation happens at all, invalidated at register-write sites and
re-derived inside the engine's own tick.**

Every prior gate in this model is a *live* read of the machine's own
registers at the point of use: `aud_on` (`am_chipset.c:4309-4315`,
"EVALUATED FRESH AT EVERY ARC, never cached"), the Copper's DMACON gate
(`:3840`), the sprite gate (`:4167`), the disk gate (`:4942`), the
blitter's `blt_busy`. `aud_quiet` is the first scalar in this codebase
that is *not* a register, *not* an engine's own working state, and
whose staleness is a correctness bug rather than a stale reading. The
per-CCK derived scalars the ADR cites as precedent — `dma_slot_taken`,
`bpl_claimed`, `cop_claimed` — are all **cleared at the head of every
tick and rebuilt within that same colour clock** (`:7284`, `:7265-7284`);
none of them persists across colour clocks, and none of them gates its
own producer. `aud_quiet` persists indefinitely and gates the very code
that maintains it. That closed loop is the new thing, and it is exactly
where this review found the release's defect.

Also new, and correctly identified by the ADR: this is the first
release whose entire content is an **observable-equivalence claim about
a ratified engine**, under Francesco's Prompt 3 §3.1 instruction — "the
arcs taken while idle must be shown to be no-ops, and any scalar that
gates them must be invalidated at every register write that could
change the answer."

**Does this need an ADR?** Yes, and the conclusion is not a default.
Three independent triggers under §7.5: (i) it adds a field to
`am_chipset_t` and therefore to the machine state model (§15.5), which
this project has required an ADR for at every previous occurrence
(R0410, R0426, R0428, R0429); (ii) it amends a *ratified* piece of
reasoning in another ADR (ADR-0029's "no enable gate" paragraph,
`am_chipset.c:4871-4876`), which §11.2 puts beyond unilateral change;
(iii) it establishes the pattern two further releases are already
queued to copy (`releases/R0433_Denise_Quiescence_Gate/` exists at
HEAD; serial follows). ADR-0041 is therefore the right instrument. Its
*content* is what fails below.

---

## 2. §7.3 Priority Order

| Rank | Assessment |
|---|---|
| 1. Historical Fidelity | The framing is right and is the release's best argument: under §4.5.1 and §17.7 a machine that cannot hold real time is a fidelity deficit, so removing idle cost is fidelity work, not optimisation. The gate is keyed on the channel's STATE, never on DMAEN or a SPREN-shaped freeze switch — node00E1's disabled-mid-output channel keeps running to its own exit arc. That much is correct and I verified it against the code and the corpus. **But the equivalence on which the whole claim rests is false as written (B-1), and the model it produces diverges from the ratified one.** Fidelity is therefore not yet satisfied. |
| 2. Architectural Correctness | The invalidation architecture is sound in shape and incomplete in fact: one writer of a quiescent channel's inputs is unnamed (C-1), one invalidation site is misplaced (C-2), and one invariant is not implementable as specified (C-3). |
| 3. Maintainability | Good. The six-registers-no-exceptions rule (D2) is deliberately over-approximate so a reader can check it against one `switch`; that trade is correctly reasoned and I endorse it. |
| 4. Reproducibility | The golden is the right instrument and is under-specified (C-10); the R0396 trace obligation is the wrong instrument for this subject (C-5). |
| 5. Performance | 7.00 ns/CCK of 62.77 (11.2%), `research/RealTime_Fidelity_Recovery/attribution.md` §4, `NO_AUDIO` row — verified as quoted. Second largest per-CCK item. The saving survives the B-1 repair unchanged. |
| 6. Development Convenience | Not a factor anywhere in the ADR. Correct. |

---

## 3. Architectural boundaries touched

- **§14.2 Layer Responsibility / §14.3 No Leakage / §14.4 HAL.** Not
  touched, with one bookkeeping exception: `sizeof(am_machine_t)` moves,
  so the HAL's `_Static_assert` at `src/hal/rpi4/main.c:114` and the
  prose figures at `:99` and `src/hal/rpi4/mmu.h:22` move with it. No
  HAL *behaviour* changes. See C-4 on the site count.
- **§15.5 Machine State Model / §15.6 State Ownership.** `aud_quiet`
  is chipset state, owned by the chipset subsystem, deterministic, and
  serializable — it satisfies all three. Placement inside
  `am_chipset_t` is **correct and consistent with precedent**: the four
  frozen determinism suites compare whole chipsets by `memcmp`
  (`test_agnus_skeleton.c:319`, `test_copper.c:412`,
  `test_bitplane_dma.c:435`, `test_blitter.c:2022`), and a derived
  scalar left outside would be a state element with no owner. Padding
  is a non-issue: every one of those suites composes through a
  `memset(m, 0, sizeof(*m))` (`test_audio_dma.c:225`), so new padding
  bytes are zero in both machines.
- **ADR-0018 D8 ("identity, not state").** Not violated, and the
  distinction is worth stating rather than assuming. ADR-0018's cached
  object is an *identity* — a rebuildable dispatch index that is a
  property of the program, not of the machine, and is therefore
  legitimately outside the compared state. `aud_quiet` is the opposite
  case: it is a function *of* machine state at every instant, so it
  belongs inside the compared state precisely so that two machines in
  the same state cannot differ in it. D1's reasoning reaches the right
  answer.
- **§15.7 State Visibility.** Satisfied provided the golden generator
  lives in the test suite and reads public struct fields, as D4 says it
  will. Nothing may be instrumented inside `am_chipset.c` — the R0413
  suite's own recorder discipline ("Nothing is instrumented inside the
  implementation", `test_audio_dma.c:315-317`) is the standard to hold.
- **§16.2 Component Isolation.** Unchanged; no new cross-component
  reach. `dma_slot_taken`'s writer set is untouched (four assignments,
  four functions — `check_blitter_structure.sh:124-126`), and
  `am_chipset_tick`'s engine order is untouched
  (`check_blitter_structure.sh:83-94`). Both structural checks stay
  green.
- **§16.3 No Hidden Coupling.** **Three new couplings, none of them
  named in the ADR.** (a) The gate's correctness depends on ADR-0029
  D5's decision that the attach delivery routes through
  `am_chipset_custom_write` rather than assigning `aud_per` directly
  (C-1). (b) It depends on `aud_tick`'s ASCENDING channel order and on
  `aud_attach` only ever delivering to `channel + 1` (C-1). (c) The
  DMACON invalidation lands on a tail shared by four registers, whose
  own comment already says §16.3 requires such an extension to be named
  (`am_chipset.c:2114-2118`) — and D2 names the wrong site (C-2).

---

## 4. Item-by-item verification of D1–D5

### D1 — `aud_quiet`, a derived mask, reset 0x0F

**Definition, verified.** `aud_on` is `DMAEN & AUDxEN`
(`am_chipset.c:4309-4315`), node0170/node00E0 as cited. `AM_CHIPSET_AUD_IDLE`
= 0 = the figure's 000 (ADR-0029 D1's encoding). Reset: `dmacon = 0`
(`:330`), `aud_state[0..3] = IDLE` (`:573-576`) — so all four channels
are quiescent after `am_chipset_reset` and 0x0F is right. ✔

**Placement, verified.** See §3 above. ✔

**"It is a cache of that definition, never a decision of its own; the
invariant bit x == definition(x) holds at every colour-clock boundary
after the chipset tick" — FALSE as a sufficient condition.** The
invariant as stated is maintainable; what it does not deliver is what
D4 needs it to deliver. See B-1.

### D2 — Invalidation

**Bullet 1 (DMACON) — the site is misnamed.** The DMACON case at
`am_chipset.c:1190-1200` does not apply anything: it only sets
`target = &chipset->dmacon` and `mask`, then `break`s. The SET/CLR
application happens at the **shared tail**, `:2109-2113`, which INTENA,
INTREQ and ADKCON all reach as well (`:1183`, `:1187`, `:1215`). "After
the SET/CLR application, `aud_quiet = 0`" therefore cannot be written
"in the DMACON case". It must be written at the tail, guarded on
`reg == AM_CHIPSET_CUSTOM_DMACON` — exactly the three-clause shape
R0417 used for `ser_ovrun` at `:2140-2144`. An unguarded clear would
also silently contradict D2's own "Not invalidated" list, since every
INTREQ acknowledgement and every ADKCON write would clear the mask.
See C-2.

**Bullet 2 (the six AUDx registers) — correct, and covering more than
the ADR knows.** All 24 selects share one case
(`am_chipset.c:1610-1703`) with `channel = index / 6`, so a single
`aud_quiet &= ~(1 << channel)` at the head of that case covers LCH,
LCL, LEN, PER, VOL and DAT for all four channels, from the CPU, from a
Copper MOVE (`:2201` routes $096 and the audio offsets through the same
function), from `aud_service`'s arrival delivery (`:4602`) **and from
the attach delivery** (`:4415-4422`). That last route is the one the
ADR never mentions and it is load-bearing — see C-1.

**Bullet 3 ("every `aud_arc` invocation ends by re-deriving its own
bit") — not implementable as written.** `aud_arc` has **eight**
`return` statements (`:4646`, `:4670`, `:4713`, `:4720`, `:4757`,
`:4771`, `:4791`, `:4850`). There is no single exit to append to. See
C-3.

**Bullet 4 ("Not invalidated, with the reason stated") — conclusions
right, one reason wrong.**
- ADKCON: the *conclusion* (no invalidation needed) is right, but the
  stated reason — "attach bits are read only by the main-loop arcs'
  `napnav`" — is not what the code does. `aud_ap`/`aud_av` are read at
  **four** sites: through `aud_napnav` at `:4707` and `:4838`, directly
  at `:4744`, and **inside `aud_attach` at `:4462` and `:4467`**. The
  last of these is how channel x's ADKCON bits change channel **x+1**'s
  `aud_per` — the very input a quiescent channel consumes. See C-6.
- INTREQ: verified correct. `aud_ip` (`:4327-4330`) is read only at
  `aud_dat_write_event` (`:4519`, inside a write that clears the bit
  anyway) and at the 011→000 exit (`:4773`, a non-IDLE state). A
  quiescent channel with `aud_datpend = 1` stays quiescent when AUDxIP
  is later cleared, because no arc out of 000 reads `dat` — the IDLE
  case (`:4631-4646`) branches on `on` alone. D5 obligation 6's
  statement of this is correct. ✔
- Reset sets the mask directly: correct, and it must, since reset may
  not `memset` (`:329-334`). ✔
- "A channel's own arcs while NOT quiescent re-derive the bit at every
  clock, so a transition into 000 sets it the same clock it happens" —
  **this sentence is the defect.** See B-1.

**Closure check (mine, not the ADR's).** I enumerated every writer of
every input to the predicate. `aud_state`: reset (`:573-576`),
`aud_dat_write_event` (`:4522`), `aud_arc` (six sites). `aud_per`:
reset (`:545-548`), the write case (`:1652`) — and nothing else, so the
attach delivery is covered only because it goes through that case.
`dmacon`: reset (`:330`), the shared tail (`:2109-2113`). `aud_percnt`:
reset (`:565-568`), `aud_dat_write_event` (`:4520`), `aud_arc`
(`:4640`, `:4644`, `:4702`, `:4719`, `:4755`, `:4770`, `:4841`).
**With the B-1 repair applied, that set is closed and the invariant is
airtight.** Without it, it is not.

### D3 — The tick

`aud_service` for a quiescent channel is genuinely a no-op: it returns
at `:4568-4570` on `!aud_on` **before** touching `dma_slot_taken`
(`:4593`), so skipping it cannot change the slot the blitter reads at
`:6171`. ✔ The pending-`aud_dr`-with-DMA-off argument is correct in
both directions. ✔ The loop must read `chipset->aud_quiet` **live at
each iteration**, not into a local snapshot before the loop — see C-1.
Cosmetic: the pseudocode says `AUD_SLOT0`; the constant is
`AM_CHIPSET_AUD_SLOT0` (`:4885`).

### D4 — The proof and the instrument

#### B-1 (BLOCKER) — the equivalence argument is false, and the gate as specified breaks a frozen assertion

D4 states: *"`aud_percnt` and `aud_per` can differ only between a write
to AUDxPER and the next tick."*

They can also differ — permanently, and without any AUDxPER write —
**at every entry into state 000**, because ADR-0029 D2's binding arc
table gives all three exit arcs **no actions at all**:

| `docs/adr/0029-audio-dma.md:93` | `001→000` | `(/AUDxON)` | — |
| `docs/adr/0029-audio-dma.md:95` | `101→000` | `(/AUDxON)` | — |
| `docs/adr/0029-audio-dma.md:101` | `011→000` | `perfin·/AUDxON·AUDxIP` | — |

and the code transcribes them faithfully: `:4651`, `:4675`, `:4790`
each assign `aud_state = IDLE` and nothing else.

The 011→000 case is not an edge case, it is **guaranteed**. That arc is
taken only when `perfin`, and `perfin` is `aud_percnt == 1`
(`:4627`, F-AU14c's terminal count). So a channel entering 000 through
its documented exit arc **always** arrives with `aud_percnt == 1`,
while `aud_per` holds the program's period. In the ungated model the
idle self-arc (`:4644`) repairs this on the very next colour clock. In
the gated model D2 sets the bit at that same exit arc, D3 skips the
channel from then on, and `aud_percnt` is frozen at 1 forever.

**Witness, executed against the repository's own sources at HEAD**
(scratchpad only; nothing added to the repository). Channel 0, period
447 (`PER_1KHZ`), direct-mode entry, interrupt never cleared — R0413
group 7's own scenario:

```
after direct entry: state=2 percnt=447 per=447 intreq_aud0=1
EXIT 011->000 at tick 893: state=0 aud_percnt=1 aud_per=447
  +1 clock: state=0 aud_percnt=447
  +2 clock: state=0 aud_percnt=447
```

Three consequences, all provable:

1. **D4's proof is false.** "at every instant — after any write, after
   any tick — the two models hold identical state" does not hold. The
   models diverge in `aud_percnt[x]` by (period − 1) from the clock
   after every exit into 000, indefinitely.
2. **A frozen R0413 assertion goes red.**
   `tests/machine/test_audio_dma.c:1607-1609`:
   ```c
   CHECK(g_m.chipset.aud_percnt[0] == (uint16_t)PER_1KHZ,
         "the idle self-arc's [percntrld] keeps the period counter loaded, ready for "
         "the next entry - the figure's own 000 self-loop");
   ```
   That check sits immediately after the 011→000 exit it names. Under
   the gated model it reads 1 against 447 and fails. D5's "No frozen
   suite changes" and D5 obligation 3 ("230 checks unchanged and
   green") both fail. R0413's own author wrote this assertion precisely
   because the idle self-arc has an observable effect after an exit —
   the release is proposing to skip the one action a frozen test
   exists to observe.
3. **D4's own instrument would catch it.** The audio-state golden
   records the fourteen per-channel fields, `aud_percnt` among them, at
   every colour clock, over scenarios that include R0413 group 6
   (enable/disable, DMA off mid-output) and group 7 (direct mode). The
   goldens generated from main would not reproduce. **The
   specification is internally inconsistent: its proof asserts an
   equivalence its own instrument would refute.**

**Repair (bounded, and it strengthens the release).** Add the missing
term to the predicate:

> a channel is QUIESCENT iff
> `aud_state[x] == AM_CHIPSET_AUD_IDLE && !aud_on(chipset, x) && aud_percnt[x] == aud_per[x]`

This is necessary and sufficient, and I verified the sufficiency by
enumeration: the idle self-arc's *only* action is
`aud_percnt := aud_per` (`:4644`), so the ungated tick of a quiescent
channel is a no-op **exactly when** those two are already equal;
nothing else in state 000 is touched (`aud_lencnt`, `aud_dr`,
`aud_dmasen`, `aud_datpend`, `aud_outbuf`, `intreq`, `changed`,
`dma_slot_taken` all unwritten — I checked each). With the term added:

- After 011→000: percnt(1) ≠ per(447) → bit NOT set → the next clock's
  arc runs, performs the reload, and *then* sets the bit. Byte-for-byte
  the ungated trace, one arc later. `test_audio_dma.c:1607` passes.
- After 001→000 or 101→000 with no intervening AUDxPER write: the
  values are already equal (`:4640` loaded them at 000→001, and states
  001/101 never touch `aud_percnt`) → the bit is set immediately, as
  D2 intended.
- After an AUDxPER write while quiescent: D2's write-site clear already
  handles it, and the new term makes that clear **provably** necessary
  rather than merely asserted.
- At reset: `aud_per = aud_percnt = 0` (`:545-548`, `:565-568`) → equal
  → 0x0F stands unchanged.
- Cost: one 16-bit compare in the re-derivation, on non-skipped
  channels only. The steady-state saving (all four idle) is
  **unchanged** — the mask still reads 0x0F and `aud_tick` still
  returns at its first line.

Alternative D (do the reload at the write) remains correctly rejected;
this repair is a different thing and does not resurrect it — it delays
the *bit*, not the *reload*.

**D5 obligation 10 must gain the mutation this would have caught:**
*the equality term dropped from the predicate — a channel that exits
011→000 freezes `aud_percnt` at 1; caught by `test_audio_dma.c:1607`
and by the golden's enable/disable and direct-mode scenarios.*

#### C-5 — the R0396 trace is the wrong instrument for this subject

D4's second instrument and D5 obligation 4 propose "the R0396 per-cycle
bus trace over one PAL frame with channel 0 playing a DMA waveform, at
two offsets, pre- and post-change identical."

The R0396 trace records **only granted CPU bus cycles and instruction
boundaries** — `AM_BUS_TRACE_CYCLE = 0, /* one granted CPU bus cycle */`
(`include/aminds/am_bus.h:258-261`). Audio DMA fetches are chipset-internal
storage reads (`am_chipset.c:4579`, `am_memory_storage_read16`) and never
reach the grant path, so **no audio DMA cycle appears in the trace at
all.** Nor can audio perturb the trace indirectly in the proposed
scenario: `steal_wait` counts denials by `am_chipset_bitplane_claims`
(`am_bus.c:146`), not by `dma_slot_taken`, and R0413's own group 9
already proves the point — "*A CPU CHIP-RAM ACCESS COSTS EXACTLY THE
SAME with four audio channels running as with none*"
(`test_audio_dma.c:1946-1953`), because every audio slot is odd and the
CPU takes only even ones.

The obligation is therefore a check that **cannot fail**, and would pass
unchanged even if R0432 broke audio completely. Worse, the scenario
chosen ("channel 0 playing") is the one case the gate provably never
touches, since a playing channel is never quiescent.

It is not worthless — it is a real *non-interference* check — but it
must be labelled as one, with its blindness stated, and the audio leg
must be carried by the golden. Add `dma_slot_taken` to the golden's
per-CCK snapshot: it is the one chipset-wide observable audio produces
(`:4593`) and the one the blitter consumes (`:6171`), and it closes the
cross-engine leg the trace cannot see.

#### C-10 — the golden needs to be specified, not described

D4 names the content but not the artifact. Before Gate 3 the ADR must
fix: (i) the exact field list and order — the fourteen per-channel
fields **×4 in channel order**, `adkcon`, `dmacon & 0x020F`,
`intreq & 0x0780`, `am_chipset_ipl`'s level, plus `dma_slot_taken` per
C-5; (ii) the record format — fixed-width text, one line per colour
clock, so a divergence names a clock rather than a byte offset (the
`rulez68k.golden` precedent at `tests/execution/frozen/` is the right
shape); (iii) the scenario driver — one CCK at a time through
`am_bus_elapse(&bus, 1u, &memory)`, never `timing` written directly
(ADR-0013 D1); (iv) the length bound per scenario, so a golden cannot
silently truncate; (v) that the generator lives in
`tests/machine/test_audio_quiescence.c` and instruments nothing inside
`src/` (§15.7).

On "generated from main BEFORE the edit is enforceable at Gate 3": it
is, and the mechanism should be named rather than trusted — commit the
goldens **in their own commit, whose parent is `b27d9f4`**, before the
first engine edit, and record that commit's hash in the Gate 3 notes.
A reviewer can then verify the order with `git log --follow` on the
golden directory. Without that the obligation is an honour system.

**Scenarios: sufficient once B-1 is repaired, with one addition.** The
list covers the arcs that matter. Add the case B-1 exposes as its own
named scenario: *a channel driven into the main loop, DMA cleared, the
interrupt left pending, run 200 colour clocks past the 011→000 exit* —
the minimal witness, and the one whose golden would have failed.

### D5 — Bounds and obligations

**Files.** The bound is right in shape. Two corrections:
- The `sizeof` figure has **three** sites, not two: `src/hal/rpi4/main.c:99`
  (prose), `:114` (the `_Static_assert`, whose own message says "update
  the figure in this comment and in mmu.h") and `src/hal/rpi4/mmu.h:22`
  (prose). ADR-0040 D6 made precisely this omission and had to record a
  deviation for it (`main.c:105-108`); R0432 should not repeat it.
- "the state file at Gate 5" does not resolve — see C-9.

**"No other file" / "No frozen suite changes".** False as it stands
(B-1), and false a second, milder way: the sweep terms miss the count
sites. `test_audio_dma.c` says "FIFTY-SEVEN" at `:448`, `:575`,
`:1994`, `:2016` and `:2036`. Fifty-seven = ADR-0029 D1's fourteen
fields × 4 + `adkcon` — I verified the count against the header
(`am_chipset.h:1793-1797` plus the nine wider arrays). Adding
`aud_quiet` makes fifty-eight audio-related fields, and `:2016`'s
message — *"am_chipset_reset zeroes ALL FIFTY-SEVEN audio fields
explicitly"* — becomes a claim about a set that now has a member reset
does **not** zero (it writes 0x0F). The assertions stay green; the
prose goes stale, which is the class this project's own sweep
discipline exists to catch. Add `fifty-seven|FIFTY-SEVEN|fourteen
fields` to D5's sweep terms and disposition all five sites — the honest
disposition is probably "fifty-seven remains ADR-0029 D1's count;
`aud_quiet` is ADR-0041's field and is deliberately outside it", stated
in the ADR and in the reset line's comment, rather than a renumbering.

**Structural checks: verified unaffected.** `check_blitter_structure.sh`
check (1) greps `am_chipset_tick`'s engine-call order (`:83-94`) —
unchanged; check (3) pins the `dma_slot_taken` writer set to four
assignments in `am_chipset_tick`, `aud_service`, `dsk_tick`, `spr_tick`
(`:124-126`) — unchanged; check (4) is blitter-scalar-only.
`check_denise_structure.sh:180` unaffected. ✔

**Obligations 1–9.** Obligation 2 (the invariant asserted at every
colour clock) is the right instrument and must be restated with B-1's
third term. Obligation 5 (DMA off mid-output) is exactly the case B-1
breaks and must be extended past the exit clock, not stopped at it.
Obligation 6 (direct mode) I verified correct against the code as
described. Obligation 8's host figure is properly labelled a proxy.
Obligation 9 correctly defers the target figure to Francesco's session.

**Obligation 10 (mutations).** Six named; all six are real and all six
are catchable. Four are missing:
- the B-1 mutation (above);
- the DMACON invalidation left **unguarded** at the shared tail, so
  INTREQ/INTENA/ADKCON writes also clear the mask — behaviour stays
  correct, the saving silently degrades, and D2's own "not invalidated"
  list is contradicted. Catch it with a test that writes INTREQ while
  four channels are quiescent and asserts the mask is still 0x0F;
- the mask **snapshotted into a local before the loop** instead of read
  live per channel — breaks the attach case (C-1);
- `aud_attach` short-circuited to a direct `aud_per` store instead of
  `am_chipset_custom_write` — the "second spelling" `:4406-4407`
  already forbids, which would now also break the gate silently (C-1).

---

## 5. The Gate 0 record

**The sweep reproduces exactly.** I re-ran it independently with Python
`re` over `corpus_flat.txt`: **745 nodes, 13 with hits**, and the node
set is identical to the record's table, hit-for-hit
(node0011 ×1, node0013 ×2, node00D5 ×1, node00E0 ×1, node00E1 ×1,
node00E2 ×1, node00F2 ×12, node0170 ×1, node01AD ×1, node01CE ×1,
node0245 ×1, node024A ×1, node0291 ×1). Credit where due: this is a
clean, reproducible A-i sweep.

#### B-2 (BLOCKER) — F-AQ3's node0013 "verbatim" quotation is not in the corpus

The record heads F-AQ3 *"Direct mode is write-driven (node0013,
verbatim)"* and prints
(`research_gate0.md:109-113`):

> "AUDxDAT … Audio channel x data. This register is the audio channel x
> (x=0,1,2,3) DMA data **register**. It contains 2 bytes of data that
> are each **7 bits plus sign. The data is used to modulate the audio
> output. Writing this register starts the state machine**"

node0013's actual text is:

> "AUDxDAT 0AA W P Audio channel x data This register is the audio
> channel x (x=0,1,2,3) DMA data **buffer**. It contains 2 bytes of
> data that are each **2's complement and are outputted sequentially
> (with digital-to-analog conversion) to the audio output pins.
> (LSB = 3 MV)** The DMA controller automatically transfers data to
> this register from RAM. The processor can also write directly to this
> register. When the DMA data is finished (words outputted=length) and
> the data in this register has been used, an audio channel interrupt
> request is set."

I searched the **whole 745-node corpus**, not just node0013:

| phrase | occurrences in corpus |
|---|---|
| `starts the state machine` | **0** |
| `7 bits plus sign` | **0** |
| `modulate the audio` | **0** |
| `DMA data register` | **0** |

Four distinctive phrases, none of which exists anywhere in the
Authorized Technical Ground Truth, presented as a verbatim quotation
and used as the sole cited support for a finding. That is a §6.4 No
Fabricated Knowledge failure and a §7.2 failure, at the one artifact
this project uses to keep sourcing honest. It is a blocker regardless
of the fact that the **conclusion** survives.

**Blast radius: contained.** I swept the repository for all four
phrases: they appear only in `research_gate0.md` at `:56` (the
disposition line) and `:110-112` (the quotation). R0413's records and
ADR-0029 quote node0013 correctly throughout, and the code comment at
`am_chipset.c:4809` cites "words outputted = length", which **is**
verbatim. ✔

**Repair.** The finding is independently supportable and should be
re-sourced, not withdrawn:
- node00F2, verbatim: *"In interrupt-driven operation, transfer to the
  main loop (states 010 and 011) occurs immediately after data is
  written by the processor."*
- node0013, verbatim: *"The processor can also write directly to this
  register."*
- ADR-0029 D2's ratified arc `000→010 (AUDxDAT-write·/AUDxON·/AUDxIP)`
  (`0029:102`) — the cause is the *write*, which is why a gate over the
  tick cannot miss it.

Also correct the disposition line at `:56`, which repeats the invented
phrase.

**F-AQ1 and F-AQ4: verbatim, verified.** F-AQ1's node00F2 block matches
character for character. F-AQ4's node00E1 block matches, with its
ellipsis correctly marked and one incidental whitespace difference
(the source prints "two sampling periods )"). ✔

#### C-7 — node01CE's disposition misattributes its hit

The table reads `| node01CE | Glossary / clock (1) | CONSULTED —
"clock constant" |`. The phrase "clock constant" does not appear in
node01CE. Its single hit is `state machines`, in
*"A free running signal driven at a fixed frequency to the bus, used
mainly for clocking **state machines** on Zorro II cards."* — a
**FALSE POSITIVE** of exactly the same family as node0291, which the
record does dispositon correctly. One-line correction; it matters
because A-i's dispositions are what a later reader trusts instead of
re-running the sweep.

#### C-6 — F-AQ5(b)'s reason (see §4, D2 bullet 4)

#### C-8 — the C-CX3 comparison is a category error

F-AQ6 closes: *"Equivalence holds at every instant, not merely at
colour-clock boundaries — stronger than R0429's C-CX3 quantisation."*
C-CX3 is a **hardware-fidelity** convention (a CPU read sees collision
bits quantised to the colour clock, where the hardware is per-pixel —
`CUSTOM_CHIPSET_MILESTONE_STATE.md:497`). R0432's claim is
**model-to-model** equivalence between a gated and an ungated engine.
They are not on the same axis and one cannot be "stronger" than the
other. The honest sentence is the simpler one: *R0432 introduces no new
divergence from the hardware at all, so no convention row is owed —
unlike R0429, whose C-CX3 was a genuine granularity divergence.* Worth
correcting because the register's integrity depends on conventions
being classified accurately.

#### Model-policy statements: verified accurate

Both artifacts state that `.claude/settings.json` carries a
`permissions` block and nothing else and that `~/.claude/settings.json`
carries `"model": "opus"` with no `fallbackModel` or `effortLevel` — I
read both files and confirm both statements exactly. Gates 0 and 1
running configured on Opus is a rule-13 deviation ("Gates 0, 1, and 5
stay on Sonnet even in an escalated release") and is correctly recorded
under rule 14 rather than silently absorbed, which is the outcome
`CLAUDE.md`'s "Model changes are never a reason to stop" prescribes.
The Gate 2/3 escalation is correctly decided once, at Gate 0, per rule
13. ✔

---

## 6. Findings

### Blockers

- **B-1 — The equivalence argument (F-AQ6 / D4) is false; the gate as
  specified diverges permanently in `aud_percnt` and turns a frozen
  R0413 assertion red.** ADR-0029 D2's three exit arcs into 000 carry
  no actions (`0029:93`, `:95`, `:101`; `am_chipset.c:4651`, `:4675`,
  `:4790`), and the 011→000 exit is taken exactly at `perfin`, so a
  channel *always* becomes quiescent with `aud_percnt == 1 ≠ aud_per`.
  Witness executed at HEAD: exit at `aud_percnt=1, aud_per=447`; ungated
  reload to 447 one clock later. Breaks
  `tests/machine/test_audio_dma.c:1607-1609`, D5 obligation 3, D5's "No
  frozen suite changes", and D4's own golden. **Repair:** add
  `aud_percnt[x] == aud_per[x]` to the predicate in D1, D2's
  re-derivation and D5 obligation 2; restate D4's proof paragraph;
  add the mutation and the named scenario. Bounded, and it makes the
  invariant provably closed (§4, D2 closure check).

- **B-2 — F-AQ3's node0013 quotation is fabricated.** Four distinctive
  phrases, zero occurrences in the 745-node corpus, presented as
  verbatim and carrying a finding. §6.4, §7.2. **Repair:** re-source
  from node00F2's "…occurs immediately after data is written by the
  processor", node0013's "The processor can also write directly to this
  register", and ADR-0029 D2's `000→010` cause; fix the disposition
  line at `research_gate0.md:56`. Blast radius verified contained to
  this file.

### Conditions

- **C-1 — Name the attach delivery, and the two orderings the gate
  silently depends on.** `aud_attach` (`:4456-4472`) writes channel
  **x+1**'s `aud_per`/`aud_vol` — node00F2's own glossary says so:
  *"percntrld Reload period counter from back-up latch typically
  written by processor with AUDxPER (**can also be written by attach
  mode**)"*. This is a second writer of the exact value a quiescent
  channel's idle arc consumes, and the ADR does not mention it. It is
  **covered**, but only because of three facts that must be stated as
  the dependencies they are (§16.3): (i) `aud_deliver` routes through
  `am_chipset_custom_write` (`:4421`, ADR-0029 D5's "one spelling,
  three writers") so the AUDx write-site clear catches it; (ii)
  `aud_attach` only ever delivers to `channel + 1` and returns for
  channel 3 (`:4458-4460`); (iii) `aud_tick` iterates **ascending**
  (`:4883`), so the clear always lands before the receiving channel's
  own iteration. Add the sentence, and add the two corresponding
  mutations (snapshotted mask; `aud_attach` short-circuited to a direct
  store) to D5 obligation 10.
- **C-2 — Correct D2's DMACON invalidation site.** Not "the DMACON
  case" (`:1190-1200`, which only sets `target`/`mask`) but the shared
  SET/CLR tail at `:2109-2113`, guarded on
  `reg == AM_CHIPSET_CUSTOM_DMACON`, following R0417's three-clause
  precedent at `:2140-2144`. Name it as the tail's second engine-state
  write, as `:2114-2118` says §16.3 requires.
- **C-3 — Name the shape of the re-derivation.** `aud_arc` has eight
  `return` statements; "ends by re-deriving" is not implementable by
  appending. Choose and state one: a one-line re-derivation call in
  `aud_tick` immediately after `aud_arc` (my recommendation — `aud_arc`
  is called from nowhere else, `:4888`, and it leaves ADR-0029 D2's
  arc-by-arc transcription untouched, which §6.5 wants), or a `done:`
  label. Do **not** restructure `aud_arc`'s exits.
- **C-4 — Complete D5's bounds and sweep.** Three `sizeof` sites
  (`main.c:99`, `:114`, `mmu.h:22`), not two. Add
  `fifty-seven|FIFTY-SEVEN` to the sweep terms and disposition all five
  hits in `test_audio_dma.c` (`:448`, `:575`, `:1994`, `:2016`,
  `:2036`).
- **C-5 — Re-label the R0396 obligation and close the leg it cannot
  cover.** The trace records only granted CPU bus cycles
  (`am_bus.h:258-261`); audio DMA never appears in it, and R0413 group
  9 already proves audio cannot perturb CPU timing
  (`test_audio_dma.c:1946-1953`). Keep it as a **non-interference**
  check with its blindness stated; add `dma_slot_taken` to the golden's
  per-CCK snapshot.
- **C-6 — Correct F-AQ5(b)'s reason.** `aud_ap`/`aud_av` are read at
  four sites (`:4707`, `:4744`, `:4838`, and inside `aud_attach` at
  `:4462`/`:4467`), not only through `napnav`. The conclusion (no
  ADKCON invalidation) is right; the reason is that the *consequence*
  of an attach bit for a quiescent channel is routed through the write
  path, which is C-1.
- **C-7 — Fix node01CE's disposition** to FALSE POSITIVE ("clocking
  state machines on Zorro II cards"), same family as node0291.
- **C-8 — Drop or rewrite the "stronger than C-CX3" comparison** (§5).
- **C-9 — Resolve the milestone and the live register before Gate 5.**
  `Aminds_Strategic_Roadmap_v1.4.md` contains **zero** occurrences of
  "RTF" or "Fidelity Recovery", and its own Revision History ends at
  v1.3. The milestone R0432 declares itself to belong to exists in
  `research/RealTime_Fidelity_Recovery/` and in Prompt 3's approval,
  but not in the Roadmap; and there is no RTF state file (the five
  present are Correctness, CPU, Machine Timing, Memory System, Custom
  Chipset). So D5's "the state file at Gate 5" has no referent, and the
  release's rows have nowhere to land. This does not touch the
  engineering and is not a blocker, but under §28.2 it must be settled
  before the freeze: either write the approved revision into the
  Roadmap and open an RTF state file, or state explicitly that R0432
  freezes into `CUSTOM_CHIPSET_MILESTONE_STATE.md` as an interim.
- **C-10 — Specify the golden as an artifact** (field list and order,
  record format, driver, length bound, generator location) and name the
  commit-order mechanism that makes "generated from main BEFORE the
  edit" auditable: goldens in their own commit with parent `b27d9f4`,
  hash recorded in the Gate 3 notes. Add the B-1 witness scenario.

### Observations

- **O-1** — Neither settings file carries an `effortLevel` key, so
  `CLAUDE.md`'s claim that the user file "already forces
  `effortLevel: max` globally" remains untrue of the files as they
  stand. Carried forward from R0431 attempt 2's O-6; outside this
  release's bounds, recorded so it is not lost.
- **O-2** — The Gate 0 sweep reproduces exactly (745 nodes, 13 hits,
  identical set). F-AQ1 and F-AQ4 are genuinely verbatim. The A-i
  discipline is being applied properly; B-2 is a single-finding failure
  inside an otherwise sound record, not a systemic one.
- **O-3** — D1's placement argument, D3's `aud_service` no-op argument,
  D3's pending-`aud_dr` argument and D5 obligations 6 and 8 were each
  independently re-derived from the code and are **correct as
  written**. So is the central historical claim: keying on state rather
  than on DMAEN preserves node00E1's disabled-mid-output channel, and
  ADR-0029's "no enable gate" sentence is sharpened rather than
  contradicted. The release's architectural instinct is right; what
  fails is the proof of one arc's emptiness.
- **O-4** — `sizeof(am_machine_t)` is 1,319,000 at HEAD
  (`main.c:114`). D1's "+1 byte plus alignment — measured, not
  predicted" correctly applies the rule R0428 wrote and R0431 followed.
- **O-5** — **Propagation.** `releases/R0433_Denise_Quiescence_Gate/`
  already exists at HEAD and ADR-0041's Future implications says it
  "follows the same shape". Its Gate 0 record is, on this specific
  point, more careful than R0432's — it reasons explicitly about what
  the gated clock must still *perform* (`research_gate0.md:122-130`)
  rather than assuming the idle path is empty. Whatever B-1's repair
  becomes, the general lesson should be carried into R0433's Gate 2 as
  an explicit check: **a quiescence predicate must include every
  equality the idle arc would restore, not merely the state and the
  enable.** That is the reusable form of this finding, and it is the
  one thing this release should hand forward.
- **O-6** — No Gate 0 or Gate 1 rework is required. B-2 is a
  re-sourcing inside an existing, correctly-dispositioned node; B-1 is
  a specification defect repaired inside D1/D2/D4/D5. **The release
  does not go backward to Gate 0 or Gate 1.** Scope (the Objective's
  "no observable difference at any instant") is unchanged and, with
  B-1's repair, becomes true rather than aspirational.

---

## 7. Verdict

# FAIL

Two blockers, both disqualifying on their own.

**B-1** is the substantive one: the release's entire content is an
equivalence claim, the claim is false, and it is false in a way the
release's own frozen suite already measures and its own proposed
instrument would refuse. Approving Gate 2 on the text as it stands
would send an implementation to Gate 3 that cannot pass Gate 4 —
Francesco's Prompt 3 §3.1 asked for the equivalence to be **argued**,
and the argument as written skips the one arc that is not empty.

**B-2** would enter a fabricated quotation into the permanent
preservation record at the artifact whose whole purpose is sourcing
integrity (§6.4). This project has treated that class as
disqualifying before and should again.

**The remedy is bounded and documentary.** No new research, no new
mechanism, no change of scope, and the measured saving is untouched:
one term added to a predicate, one quotation re-sourced from text
already in the corpus, and eight documentation corrections. I estimate
the whole remediation is a single editing pass over ADR-0041 D1/D2/D4/D5
and four passages of `research_gate0.md`.

**Is a second blind attempt warranted?** **Yes, but targeted, not
full.** B-1 changes the release's central technical claim, and a
changed proof deserves an independent reader — but only §4's D1/D2/D4
items and B-2's re-sourcing need re-reading. The sweep is reproduced,
the boundary analysis is done, the structural checks are verified
unaffected, and O-3's list is settled. A second full pass would
re-derive what this one already establishes.

**Authority.** This is a recommendation for Francesco, not a
gate-pass. Gate 2 approval, and the ratification of ADR-0041, are his
alone (Manifest §6.3, *Human and AI Collaboration*; Roadmap §3).

---

**Evidence generated** (scratchpad only; no repository file other than
this review was created or modified):
`/tmp/claude-1000/-home-francesco-projects-Aminds/bb2d4b3e-4dd7-4fbc-bae5-1b9bacf30f9a/scratchpad/g2r0432/witness.c`
— the B-1 divergence witness, compiled against `src/machine/*.c` at
HEAD `04d94a7` and run; and the sweep re-run over
`.../scratchpad/ahrm_full/corpus_flat.txt` (745 nodes).
