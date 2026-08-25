# R0394 — Machine Profiles

**Status:** FROZEN — **Date:** 2026-08-26 —
**New ADR: ADR-0020, Accepted subject to Francesco's ratification.**
**Discharges:** debt 4 of the campaign brief's §4.

## 1. The debt

`MACHINE_TIMING_MILESTONE_STATE.md`, since R0325:

> *"**`AM_MACHINE_VIDEO_STANDARD = PAL`** — confirmed by Francesco
> 2026-08-22 as the provisional reference configuration; **still to be
> absorbed by the machine-profile mechanism.**"*

Manifest §15.2 assigns "timing characteristics" to a machine profile.
There was no profile mechanism, so the choice lived as a compile-time
macro — deliberately and honestly, in one named place, but with two
costs that matter now that the chipset is next.

**No composed machine could be NTSC.** `am_timing_t` has implemented
and tested both standards since R0325, but `am_machine_init` hard-coded
PAL, so the NTSC path was exercised only at the clock's own unit
boundary and never through the parts that consume it. Agnus will
consume it.

**There was nowhere to ask a machine what it is.** The chipset would
have had to reach for the same macro, spreading a configuration choice
across its consumers — the shape §15.2 exists to prevent.

## 2. What was built

A profile is a **read-only descriptor of a machine that existed**, not
a settings object a caller assembles. `const`, no setters, never copied
into the machine — held by pointer, so nothing can change a machine's
idea of what it is after init.

Two ship: `am_machine_profile_a500_pal` (the reference, Francesco's
2026-08-22 confirmation) and `am_machine_profile_a500_ntsc`. A
mechanism with one profile proves nothing.

`am_machine_init` keeps its signature and its meaning — *the reference
machine* — and delegates. Every existing caller and test is unaffected.

**`AM_MACHINE_VIDEO_STANDARD` is removed, not aliased.** The debt says
*absorbed*; a compatibility shim would leave two ways to spell one
choice.

## 3. What is deliberately NOT in a profile

Chip and Slow RAM geometry. This project forbids dynamic allocation,
memory storage is statically sized, and `am_memory_init` takes no
configuration — so naming those sizes in a profile would create **a
second source of truth that could disagree with the array that actually
exists.** They join a profile in the release that gives the memory
system a runtime geometry interface, and not before.

The mechanism carries exactly what it controls. That is the rule, and
it is what keeps a profile from drifting into a wish list.

## 4. The review found something, and it changed the design

The self-review (§6) checked placement rather than taking `const` on
trust, and found the profiles landing in **writable `.data`**, not
`.rodata` — because a `const char *name` member carries a relocation.
Measured against the codebase's own tables, that is exactly why
`k_opcode_table` shows as `d` while the pure-integer timing cells show
as `r`.

On a bare-metal target that spends RAM on something conceptually ROM.
`name` became a fixed in-struct array; both profiles now show as `R`.

## 5. What is newly possible

The test that could not be written before: **an NTSC machine composes
end to end**, its clock really is NTSC, and the difference reaches
something observable through the composed machine — the two frame
geometries differ.

A NULL profile is **refused**, never defaulted to PAL: a machine
composed from no profile would have no answer when the chipset asks.

## 6. Review status — a disclosed deviation, not a met standard

Francesco requires an **independent** second review pass, run blind,
for every ADR introducing genuinely new architecture.

**That pass was not run.** This session is barred from spawning review
subagents, so no independent reviewer could be obtained. What
`docs/adr0020_self_review.md` contains is a structured self-review,
labelled as such. **ADR-0020 has not met the two-pass standard**, and
should be read accordingly.

It is offered for ratification with that gap stated, rather than
presented as complete.

## 7. Result

`verify`: **zero FAIL.** Both profiles in `.rodata`.
`check_no_dynamic_allocation.sh`: PASS.
