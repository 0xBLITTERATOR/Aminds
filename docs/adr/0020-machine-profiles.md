# ADR-0020 — Machine profiles

- **Status:** **Accepted — RATIFIED by Francesco in writing,
  2026-08-26.** Ratified after the independent Gate 2 pass returned
  PASS WITH CONDITIONS, after all nine conditions were applied (R0398),
  and after he chose the stricter of the two available repairs for
  condition 1 — *"togli name e ratifica"* — which removed the exception
  rather than documenting it (R0399). **ANNOTATED by ADR-0045 Amendment A1 (R0498), RATIFIED 2026-09-24:** the §15.2 element table's chipset row now records the reference machine's BOARD REVISION — an early Amiga 500, on which node00EE's audio-filter bypass bit does not exist — because A1 made it load-bearing in `src/machine/`; residual R-AU1 carries a later-A500 or A2000 profile. **AMENDED by Amendment A1 (ADR-0091 D2, R0570), RATIFIED by Francesco 2026-11-24 ("a: sì, ratifico (Recommended)"):** under the build option AM_EXT_DRIVES the profile carries a second controlled element, `ext_drives` (0..3), and four PAL objects carry it (0, 1, 2, 3); the NTSC object keeps 0. Without the option the text below stands; the dated notes are at D2, D3 and the §15.2 table.
- **Date:** 2026-08-26
- **Release:** R0394
- **Amends:** **ADR-0013 Decision 4** — corrected at R0398, review
  condition 5. ADR-0013 said the machine selects PAL "through
  `AM_MACHINE_VIDEO_STANDARD` … until machine profiles absorb it"; this
  ADR deletes that symbol, so the discharge is recorded in ADR-0013
  itself, per this project's convention that an amendment is written in
  the amended document. **Supersedes:** nothing.
- **Discharges:** the machine-profile debt recorded in
  `MACHINE_TIMING_MILESTONE_STATE.md` — *"`AM_MACHINE_VIDEO_STANDARD =
  PAL` … still to be absorbed by the machine-profile mechanism."*

## Context

Manifest §15.2 assigns "timing characteristics" to a **machine
profile**. No profile mechanism exists, so since R0325 the one choice
that needed making has lived as a compile-time macro in
`am_machine.h`:

```c
#define AM_MACHINE_VIDEO_STANDARD AM_TIMING_STANDARD_PAL
```

The macro was deliberate and honest — it put the choice in one named,
documented place instead of hiding it inside the clock — but it has two
costs that matter now that the Custom Chipset is the next thing to
open.

**First, no composed machine can be NTSC.** `am_timing_t` implements
*and tests* both standards (ADR-0013 Decision 4, alternative D2), but
`am_machine_init` hard-codes PAL, so the NTSC path is exercised only at
the clock's own unit boundary and never through a whole machine. Agnus
will read the standard for line and field structure; a standard that
cannot vary at run time cannot be tested through the parts that consume
it.

**Second, there is nowhere to ask a machine what it is.** The chipset
needs the answer, and today would have to reach for the same macro,
which spreads a configuration choice across the components that consume
it — the shape §15.2 exists to prevent.

## Decision

1. **A machine profile is a read-only descriptor, not a settings
   object.** `am_machine_profile_t` holds a human-readable `name` and
   the fields the profile actually controls. It is `const`, has no
   setters, and is never copied into the machine — the machine holds a
   pointer to it.

   > **[ADR-0092 (R0571), RATIFIED by Francesco 2026-11-24 ("a: ratifico (Recommended)"); placed 2026-11-25.]** Annotation (ADR-0092 D3.1): an XD board image chooses one of the const profile objects at run time, before the composition, from /aminds/drives.txt, through a STAGE setter (guest_set_machine_profile) read only by guest.c's composition. It sets no field of a profile object and nothing in a composed machine: this Decision holds, and no profile setter exists.

2. **The profile carries exactly what it controls. No exception.**

   *Final form, R0399.* As R0394 wrote it this rule read "exactly what
   it controls", and the profile shipped with a `name` field that
   controlled nothing and was read by nothing — the rule broken by the
   struct that states it, which under §11.1 put the code out of
   conformance with its own approved specification (independent review,
   finding F-1).

   R0398 repaired it by carving out one field for §15.3's identity
   question. **Francesco chose the cleaner repair and removed `name`
   instead**, so the rule now stands with no carve-out at all — nothing
   for a later field to point at as precedent, which was the whole
   danger the review named.

   §15.3's *"What real computer configuration did this represent?"* is
   answered by the profile **object**, not by a string inside it: there
   are exactly two, each named for the machine it describes, and a
   machine points at one of them.

   Today the controlled set is the video standard alone.

> **[Amendment A1 to ADR-0020 (ADR-0091 D2, R0570), RATIFIED by Francesco 2026-11-24 ("a: sì, ratifico (Recommended)").]** In a build with AM_EXT_DRIVES the controlled set is the video standard and `ext_drives` (0..3, consumed by `am_machine_init_with_profile`, which wires DF1..DF(ext_drives) and refuses a value above 3 before touching the machine). The rule of this Decision stands: the new member controls the wiring, it is not a setting; no setter exists (ADR-0091 D2.1, D2.4). Without AM_EXT_DRIVES the sentence stands as written.

3. **Two profiles ship**, `am_machine_profile_a500_pal` and
   `am_machine_profile_a500_ntsc`, because the clock already implements
   both and a profile mechanism with one profile proves nothing.

> **[Amendment A1 to ADR-0020 (ADR-0091 D2, R0570), RATIFIED by Francesco 2026-11-24 ("a: sì, ratifico (Recommended)").]** Under AM_EXT_DRIVES five objects ship: `am_machine_profile_a500_pal` (ext_drives 0, the acceptance set's profile, ADR-0091 D1.2), `am_machine_profile_a500_pal_df1` (1), `am_machine_profile_a500_pal_df1_df2` (2), `am_machine_profile_a500_pal_df1_df3` (3), each answering Manifest §15.3 as "an Amiga 500 with n external Amiga-standard 3.5-inch drives", and `am_machine_profile_a500_ntsc` (0) (his M3 a: PAL only, four; ADR-0091 D2.2-D2.3). D4 (am_machine_init means the reference machine) holds.

4. **`am_machine_init` keeps its signature and means "the reference
   machine".** It delegates to `am_machine_init_with_profile(machine,
   &am_machine_profile_a500_pal)`. Every existing caller and test is
   unaffected, and the reference configuration stays a single named
   decision — Francesco's, confirmed 2026-08-22.

5. **The composed machine records which profile built it**, as
   `const am_machine_profile_t *profile`. A component that needs the
   answer asks the machine instead of reaching for a macro.

   **The profile must outlive the machine.** Nothing is copied and
   nothing is allocated. *Added at R0398, condition 2:* the independent
   review demonstrated rather than speculated — a machine composed from
   an automatic-storage profile and outliving it produces a
   stack-use-after-scope under ASan. This is `am_machine_t`'s first
   pointer to an object outside its own storage (`bus.timing`,
   `bus.chipset` and `memory.bus` all point *inside* the machine, so
   their lifetimes are coextensive by construction), which is why it is
   the first that needs the sentence `am_bus_trace_attach` already
   writes for its own caller-owned storage.

6. **`AM_MACHINE_VIDEO_STANDARD` is removed, not aliased.** The debt
   says *absorbed*; a macro left behind as a compatibility shim would
   leave two ways to spell the same choice. Its three test sites are
   rewritten to assert the profile.

## Manifest §15.2's seven elements, and §15.3 — added at R0398, condition 8

The original text quoted the phrase *"timing characteristics"* and
concluded "this is that mechanism." That understated the claim by
leaving §15.2's enumeration and §15.3 unaddressed. The stronger claim is
also the true one:

§15.2 lists **CPU model, chipset generation, memory configuration, ROM
configuration, storage devices, peripheral configuration, timing
characteristics.** Of the seven:

| element | status in this profile |
|---|---|
| timing characteristics | **carried** — it is the one that varies, and it controls `am_timing_init` |
| memory configuration | **deferred**, Decision 2, on a stated trigger |
| CPU model | invariant by construction — Roadmap §12 scopes this project to the MC68000 |
| chipset generation | invariant — OCS only; ECS is explicitly out of scope until a Roadmap revision *[ADR-0045 Amendment A1 (R0498), RATIFIED 2026-09-24: the BOARD REVISION is now load-bearing and is recorded here — the reference machine is an **early Amiga 500**, on which node00EE's audio-filter bypass control bit does not exist, so the low-pass network is always in circuit and CIA-A PA1 drives only the power LED. It is invariant for the same reason as the generation: a later-A500 or A2000 profile would restore the bit and is residual R-AU1's, owner Custom Chipset, trigger a Roadmap revision admitting another profile.]* |
| ROM configuration | invariant — Kickstart 1.3 is the ratified Historical Boot target, and no ROM mechanism exists yet |
| storage devices | none modelled yet *[Amendment A1 to ADR-0020 (ADR-0091 D2, R0570), RATIFIED by Francesco 2026-11-24 ("a: sì, ratifico (Recommended)"): carried in a build with AM_EXT_DRIVES — the number of external Amiga-standard drives, 0-3 (ADR-0091 D2.5); DF0 is always present (ADR-0055 D1).]* |
| peripheral configuration | none modelled yet |

So the profile carries the only element that can vary today, defers one
with a trigger, and is silent on five that are invariant inside the
Roadmap's current scope. It does not carry one of seven and call that
the mechanism; it carries one of one.

**§15.3** requires that a profile *"describe a complete and internally
consistent machine"* and answer *"What real computer configuration did
this represent?"* — while forbidding the "enable every feature, maximum
compatibility" approach.

That question is answered by **which profile object a machine points
at**, not by data inside it. `am_machine_profile_a500_pal` and
`am_machine_profile_a500_ntsc` are each named for the machine they
describe; a component asks which profile, not what a string says. This
is why R0399 could remove the `name` field without leaving §15.3
unanswered — and why removing it was the better repair than carving out
an exception for it (Decision 2).

Decision 1's "descriptor, not settings object" is what refuses the
prohibited approach: there is no API for assembling a machine that never
shipped.

## Alternatives considered

- **(A) Leave the macro.** Rejected: it is the recorded debt, and the
  chipset would inherit it.
- **(B) A settings struct the caller fills in field by field.**
  Rejected: it invites a machine that is not any real machine. A
  profile names a configuration that existed.
- **(C) Put memory geometry in the profile anyway, as description.**
  Rejected — Decision 2. Two sources of truth, one of which cannot
  actually control anything, is worse than one honest compile-time
  constant.
- **(D) Copy the profile into `am_machine_t` by value.** Rejected: it
  would let a caller mutate a machine's own idea of what it is after
  init. *R0398 corrects this entry's second reason:* the original text
  also said "it enlarges a struct that tests compare", and the review
  verified that no test compares a whole `am_machine_t` — all four
  `machine_state_equal` helpers are field-by-field. The mutation
  objection stands on its own; the size objection did not and is
  withdrawn.
- **(E) An opaque profile type**, declared in the header and defined
  only in `am_machine.c`, with an accessor for the standard. *Added at
  R0398* — the review observed that Decision 1's "not a settings
  object" is currently a convention rather than a constraint, since the
  public complete type lets a caller hand-assemble a nonsense profile
  that the API only rejects at its own gate. An opaque type would
  enforce Decision 1 structurally. Not adopted: it would cost the tests
  their direct field reads, and the gate rejection plus Decision 2's
  sharpened rule are judged sufficient for a two-field struct. Recorded
  so that a future release wanting a third field has the enforcement
  option already argued.

## Consequences

- An NTSC machine is composable and testable end to end for the first
  time.
- `am_machine_t` gains one pointer. No test compares whole machines
  byte-for-byte (checked), so nothing breaks.
- The chipset gets a place to ask, before it needs it.
- The mechanism is deliberately minimal. It will grow a field when a
  release makes something else genuinely vary; it must not grow fields
  speculatively.

## Future implications

- **Memory geometry joins the profile** when the memory system gains a
  runtime geometry interface. Until then Decision 2 stands.
- **Kickstart image selection** is a profile field when the Historical
  Boot milestone arrives (the ratified target is 1.3 / v34.5).
- A profile is the natural home for anything §15.2 calls a machine
  characteristic. It is **not** a home for debug or host options.

## Review status

**The independent pass has now been run — R0398.** Francesco requested
it explicitly after R0394 froze, which lifted the constraint that had
prevented it. It was run blind (the reviewer opened the self-review only
after freezing its own verdict and findings) and is saved verbatim at
`releases/R0398_ADR0020_Review_Conditions/docs/adr0020_independent_review.md`.

**Verdict: PASS WITH CONDITIONS**, nine conditions. All nine are applied
at R0398. None required an API, struct or behaviour change; the
substantive ones are Decision 2's sharpening (condition 1), Decision 5's
lifetime clause (condition 2), and one test that killed a mutant which
had survived the whole suite (condition 7).

### Two rule-14 deviations, recorded rather than worked around

**(a) The pass was originally not run at all.** R0394 froze with only a
self-review, because the session that authored the ADR was barred from
spawning review subagents. That was disclosed in the ADR at the time
rather than glossed.

**(b) Gate 2 ran after Gate 5, with a dependent already shipped.**
Raised by the review itself (finding F-12) and recorded here because it
is the sharper of the two. R0394 was frozen (`e148bef`) and R0395
(`c29928e`) already called the new entry point before any independent
architecture review existed. ADR-0015, 0016, 0017 and 0018 each had two
independent passes *before* ratification; this one had none until after
freeze. The consequence is real: freezing ahead of the pass narrows what
the pass can recommend, and it meant the release's one design-changing
finding was raised and resolved by the same session that proposed the
design.

**For future new-architecture ADRs the independent pass precedes the
freeze**, which is the whole point of Gate 2 preceding Gate 5.
