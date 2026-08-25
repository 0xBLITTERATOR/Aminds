# ADR-0020 — Structured Self-Review

**This is NOT the independent review pass Francesco requires.** The
session that wrote ADR-0020 also wrote this. It is recorded because a
verified self-check is worth more than nothing, and labelled because
calling it independent would be false.

Method: verify each claim **against the code and the Manifest**, not
against the design's own argument — the standard Francesco set for the
R0324 and R0325 passes.

## R-1 — Does `am_machine_init`'s contract really survive? — **VERIFIED**

Signature unchanged. `AM_ERROR_INVALID_ARGUMENT` on NULL and
`AM_ERROR_ALREADY_INITIALIZED` on double init both still reachable
through the delegation, checked in the source. The zero-filled
precondition is unchanged and still documented at the same place.

## R-2 — Does anything still read the video standard directly? — **VERIFIED**

Grepped. The only remaining readers of `AM_TIMING_STANDARD_*` outside
`am_timing.c` are the two profile definitions themselves. No component
reaches around the profile.

## R-3 — Is `profile` written only on success? — **VERIFIED**

Six failure paths return before it. `machine->profile` is assigned on
the line above `machine->initialized = 1`, so a machine that failed to
compose never looks like one that knows what it is.

## R-4 — Placement: is `const` actually read-only? — **FAILED, then FIXED**

**The one finding that changed the design.** `nm` showed both profiles
as `D` — writable data — because a `const char *` member carries a
relocation. Cross-checked against the codebase's own tables:
`k_opcode_table` is `d` (function pointers), while `k_timing_chk_w` and
`k_timing_move_l` are `r` (pure integers). So the cause was confirmed,
not guessed.

`name` became `char name[24]`. Re-measured: both profiles are now `R`.

A design argument would not have found this. The check did.

## R-5 — Does the no-dynamic-allocation rule still hold? — **VERIFIED**

`check_no_dynamic_allocation.sh`: PASS.

## R-6 — Is Decision 2 (no memory geometry) actually justified? — **VERIFIED**

`am_memory_init(am_memory_t *)` takes no configuration, and the sizes
are `#define`s consumed by statically sized storage. A profile field
could therefore describe but never control, which is the two-sources-of
-truth failure the decision names. Confirmed by reading the header, not
inferred.

## R-7 — Does the new capability actually reach anything? — **VERIFIED**

The NTSC test asserts a difference through `am_timing_lines_per_frame`
on the composed machine, not through the clock's own unit boundary. It
would fail against a machine that stored the standard and ignored it.

## R-8 — Manifest compliance

- **§15.2** — satisfied: timing characteristics now live in a profile.
- **§6.3** — the decision is architectural and is offered for
  ratification, not treated as taken.
- **§6.5** — the change is confined to what the debt named; memory
  geometry was explicitly left out rather than swept in.
- **§7.2** — no unexplained constant; the `.rodata` reasoning is at the
  struct member.

## What an independent reviewer should attack

Listed so the gap is useful rather than merely admitted:

1. **Is a one-field profile worth a mechanism at all**, or does it
   invite speculative fields later? Decision 2's rule is the intended
   defence; a reviewer should judge whether it will hold.
2. **Is `char name[24]` the right trade** against a pointer, or is
   `.rodata` placement not worth a fixed length?
3. **Should `am_machine_init` have been removed** in favour of always
   naming a profile explicitly? Keeping it preserves every caller, but
   it also preserves an implicit default.
4. **Is holding the profile by pointer safe** for a machine that
   outlives a caller-supplied profile? Both shipped profiles have
   static storage duration; a caller-supplied one need not.

Item 4 is the one this self-review is least able to judge on its own.
