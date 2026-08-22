# Technical Specification — Accuracy Classification
Release: R0289_CPU_Program_Control_Link_Unlk

## Objective
State this Release's Accuracy Classification explicitly, per Manifest
Sec 17.6.

## Selected level: Functional Accuracy

Unchanged from every prior Release. R0289 reproduces `LINK`'s and
`UNLK`'s correct documented *effect*, including the correctly-derived
`An == A7` self-referential special case in both directions.

## Two implementation bugs, caught before any test existed, not after

This Release's own implementation went through two rounds of self-
correction before the test file was even written:

1. **LINK's own missing unconditional A7 commit.** An initial draft
   only wrote the post-push stack pointer into An (via
   `write_address_register`), relying on that call's own `reg == 7`
   branch to indirectly commit the real stack pointer - but this
   meant the non-A7 case never actually decremented the real A7 at
   all, so the displacement-reservation step would have read a stale,
   pre-push A7 value. This was caught by directly hand-tracing what
   `LINK A3,#-8` (a non-A7 register) would actually produce with the
   draft implementation, BEFORE writing the corresponding test -
   recognizing that the draft's own step 3 (displacement adjustment)
   would silently use the wrong base value for any register other
   than A7.
2. **UNLK's own overwrite-instead-of-build-on-top-of ordering.** An
   initial draft set A7 directly to `an_value + 4` and then separately
   wrote An's own restored value - correct for a non-A7 register
   (independent storage), but for `UNLK A7` the second write (into An,
   which IS A7 in this case) would silently OVERWRITE the first,
   discarding the `+4` entirely and leaving A7 at the popped value
   instead of the popped value plus 4. This was caught by writing a
   small standalone debug harness (a throwaway C program linking
   directly against `am_cpu.c`/`am_memory.c`) and observing the actual
   output for `UNLK A7` disagreed with the hand-derived expected
   value, BEFORE writing the corresponding test.

Both corrections are recorded in both the source's own doc comments
and here, specifically so a future reader understands these were
real, caught mistakes with a real underlying reason (the `An == A7`
self-referential case), not hypothetical edge cases invented for
thoroughness.

## The `LINK A7`/`UNLK A7` non-round-trip finding, verified before being written into any test

Rather than assume "LINK then UNLK always round-trips" and write a
test asserting exactly that for both the non-A7 and A7 cases (which
the initial Gate 0 research's own suggested test list implied), this
Release's own implementation work used the same standalone debug
harness to verify what `LINK A7,#0; UNLK A7` actually produces BEFORE
committing to a round-trip test for the A7 case. The result (usp ends
at the original value plus 4, not the original value) was confirmed
to be correct, intentional MC68000 behavior - not a bug requiring a
third fix - by reasoning through the real hardware's own "SP <- An;
An <- (SP); SP <- SP + 4" definition applied to a single physical
register. This Release's own test file therefore does NOT assert a
false round trip for the A7 case; it documents the actual property
explicitly instead.

## Why UNLK's own step order is not a literal mirror of LINK's own steps

A reader who expects "UNLK undoes LINK, so its own steps should be
LINK's own steps in reverse" would naturally write "set A7 from An
first, then pop into An" - exactly the ordering that introduces the
partial-update hazard described in `specs/link_unlk_semantics.md`.
This Release's own doc comments state explicitly why UNLK's own
actual step order deviates from that naive mirror (the fallible pop
must be attempted before any mutation), so this reasoning does not
need to be rediscovered by a future reader who notices the asymmetry.

## What remains deferred, stated honestly

- **Address Error, Interrupts/autovectoring.** ADR-0009's own two
  remaining named candidates.

## Sec 20.3 — unchanged argument, re-verified

`am_cpu_execute_instruction` remains individually, host-test-invoked
only. This Release adds two internal decode extensions. Re-verified
via an empty `git diff` on `am_machine.c`/`am_machine.h`.

## Sec 20.4 — unchanged

Remains not-yet-applicable.
