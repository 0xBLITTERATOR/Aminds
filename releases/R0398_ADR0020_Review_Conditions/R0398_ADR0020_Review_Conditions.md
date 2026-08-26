# R0398 — ADR-0020's Independent Review, and Its Nine Conditions

**Status:** FROZEN — **Date:** 2026-08-26 — **New ADR:** none.
**Amends:** ADR-0020 (four decisions/sections), ADR-0013 Decision 4.
**Supersedes:** R0394 `specs/` S-2.

Francesco requested the independent Gate 2 pass R0394 had disclosed as
missing. It was run blind and returned **PASS WITH CONDITIONS**, nine
of them. All nine are applied here.

## 1. What the review changed about the release

Not the design. **No API, no struct and no behaviour changed** — the
verdict was PASS for a reason. What changed is that four things the
release asserted were not true, and one invariant it asserted was not
tested.

### The one that matters most: the rule broken by its own struct

R0394's spec S-2 says *"a profile carries exactly what it controls…
Adding a field requires showing what it controls."* The profile shipped
with `name`, which controls nothing and — verified independently here —
**is read by exactly zero call sites.**

Under §11.1 the approved specification outranks the implementation, so
the code was out of conformance with its own spec from the day it
froze. And this is the sole structural defence ADR-0020 has against a
profile becoming the "arbitrary collection of independent features"
§15.2 forbids.

**Repaired by sharpening, not widening.** The rule now reads *exactly
what it controls, plus exactly one field — `name` — which answers
§15.3's identity question*. The carve-out is closed at one field by
construction, because §15.3's question has one answer. The alternative
repair — softening to "controls **or usefully describes**" — was
rejected explicitly, because it would turn `name` from a named
exception into a precedent for every field that comes after.

### Three claims that were simply wrong

- **Two HAL comments stated `am_machine_t` as 1,310,912 bytes.**
  Measured: **1,310,928**. One of them carries ADR-0016 C10's rule about
  never placing a machine on link.ld's 16 KiB stack — a safety-relevant
  figure that nothing checked. Corrected, and **now `_Static_assert`-ed**
  so the build fails the next time the struct changes. A second
  assertion pins the bound that actually matters: the struct must not
  fit the reserved stack.
- **R0394 said "No HAL change".** True of code, false of documentation.
  Recorded as spec S-11: the claim covers whatever is in `src/hal/`,
  comments included.
- **The `.rodata` rationale was right about the fact and wrong about
  the reason.** The header said the change saves RAM "on a bare-metal
  target that spends RAM on something that is conceptually ROM". Not
  true of *this* target: `link.ld` loads `.rodata` and `.data` into the
  same image — only `.bss` is NOLOAD — and `mmu.c` maps all normal
  memory `DESC_AP_RW_EL1`. **No RAM is saved and no page is protected on
  the RPi4 today.** The change stays; the reason is restated to the ones
  that are real.

### The mutant that survived the whole suite

The review mutation-tested rather than judging by inspection. Four
wrong implementations were killed by R0394's tests — including the one
the brief names, a machine that stores the profile and passes PAL to the
clock anyway. **One survived**: moving `machine->profile = profile` from
after the last fallible step to immediately after the `initialized`
guard passed every machine test in the project.

Nothing tested it because until R0394 there was nothing to test —
partial composition of `am_machine_init` was unreachable. A
caller-supplied profile reaches `am_timing_init`'s range check, which
makes it reachable for the first time in that function's history.

One test now closes both. **Verified by re-introducing the mutant: it
fails, on exactly the assertion written for it, and passes again when
the source is restored.** The test also asserts the failure is inert
(step and reset both refuse) and **recoverable** (a retry with a valid
profile composes normally), which documents the new failure surface
instead of merely guarding it.

## 2. The nine conditions

| # | condition | applied |
|---|---|---|
| 1 | resolve the S-2 contradiction | spec S-2 amended (sharpened); ADR Decision 2 rewritten |
| 2 | state the profile's lifetime contract | header comment + ADR Decision 5 clause + spec S-9 |
| 3 | correct the two stale HAL figures | both, **plus two static assertions** |
| 4 | remove the dangling `AM_MACHINE_VIDEO_STANDARD` reference | `am_timing.h` now points at `am_machine_profile_t` |
| 5 | record ADR-0013 Decision 4's discharge in ADR-0013 | done, and ADR-0020's "Amends: nothing" corrected |
| 6 | restate the `.rodata` rationale | done |
| 7 | one test for an out-of-range `video_standard` | done, and the mutant confirmed killed |
| 8 | engage §15.2's seven elements and §15.3 | new ADR section, with the table |
| 9 | record the Gate-ordering deviation | ADR "Review status" rewritten |

Two further review findings were adopted though not conditions:
Alternative **(D)**'s second reason (*"enlarges a struct that tests
compare"*) is **withdrawn** — the review verified no test compares a
whole `am_machine_t` — and Alternative **(E)**, an opaque profile type,
is added to the record as the enforcement option a future third field
would need.

## 3. §15.2, engaged properly

The ADR quoted *"timing characteristics"* and stopped. §15.2 enumerates
**seven** elements, and §15.3 requires a profile to answer *"What real
computer configuration did this represent?"*

The stronger claim was available and true: the profile carries the one
element that **can vary** today; memory configuration is deferred on a
stated trigger; and CPU model, chipset generation, ROM configuration,
storage and peripherals are **invariant by construction** inside Roadmap
§12's scope. It does not carry one of seven — it carries one of one.

## 4. Two rule-14 deviations, both recorded

**(a)** The independent pass was originally not run at all. Disclosed at
the time.

**(b)** **Gate 2 ran after Gate 5, with a dependent already shipped** —
the review's own finding, and the sharper of the two. R0394 froze and
R0395 built on it before any independent architecture review existed;
ADR-0015 through ADR-0018 each had two passes *before* ratification. The
consequence is real: freezing ahead of the pass narrows what the pass
can recommend, and it meant R0394's one design-changing finding was
raised and resolved by the same session that proposed the design.

**For future new-architecture ADRs the independent pass precedes the
freeze.**

## 5. Result

`verify`: **zero FAIL.** The bare-metal RPi4 image builds clean and
`kernel8.img` is produced — the new static assertions hold on the target
toolchain too, so the size is the same on both.

**ADR-0020 is still pending Francesco's ratification.** The review says
explicitly that ratifying it *as R0394 left it* was the option not to
take; with condition 1 applied as a sharpening, it says the answer is
yes.
