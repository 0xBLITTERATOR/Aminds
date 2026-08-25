# ADR-0020 — Machine profiles

- **Status:** **Accepted subject to Francesco's ratification**
  (2026-08-26). Implemented at R0394 under the campaign's standing
  autonomy grant; the architectural decision remains formally his
  (Manifest §6.3).
- **Date:** 2026-08-26
- **Release:** R0394
- **Amends:** nothing. **Supersedes:** nothing.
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

2. **The profile carries exactly what it controls, and today that is
   the video standard alone.** Chip and Slow RAM geometry
   (`AM_MEMORY_CHIP_SIZE`, `AM_MEMORY_SLOW_SIZE`, `AM_MEMORY_SLOW_BASE`)
   is deliberately **not** in the profile: this project forbids dynamic
   allocation (`check_no_dynamic_allocation.sh`), memory storage is
   statically sized, and `am_memory_init` takes no configuration. Naming
   those sizes in the profile would create a second source of truth that
   could disagree with the array that actually exists. They join the
   profile in the release that gives the memory system a runtime
   geometry interface, not before.

3. **Two profiles ship**, `am_machine_profile_a500_pal` and
   `am_machine_profile_a500_ntsc`, because the clock already implements
   both and a profile mechanism with one profile proves nothing.

4. **`am_machine_init` keeps its signature and means "the reference
   machine".** It delegates to `am_machine_init_with_profile(machine,
   &am_machine_profile_a500_pal)`. Every existing caller and test is
   unaffected, and the reference configuration stays a single named
   decision — Francesco's, confirmed 2026-08-22.

5. **The composed machine records which profile built it**, as
   `const am_machine_profile_t *profile`. A component that needs the
   answer asks the machine instead of reaching for a macro.

6. **`AM_MACHINE_VIDEO_STANDARD` is removed, not aliased.** The debt
   says *absorbed*; a macro left behind as a compatibility shim would
   leave two ways to spell the same choice. Its three test sites are
   rewritten to assert the profile.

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
  init, and it enlarges a struct that tests compare.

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

## Review status — a disclosed deviation

Francesco requires an **independent** second review pass for every ADR
that introduces genuinely new architecture, run blind to the first and
saved in the release's `docs/`.

**That pass was not run for this ADR.** The session that authored it is
barred from spawning review subagents, so an independent reviewer could
not be obtained. A structured self-review against the code and the
Manifest is saved in `docs/` instead, and is labelled for what it is —
**not** the independent pass. This ADR should not be read as having met
the two-pass standard.

Recorded here rather than worked around, per rule 14 and §7.2.
