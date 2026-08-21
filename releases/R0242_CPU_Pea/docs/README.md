# R0242 — Release-Specific Documentation

R0242 introduces **no new ADR**. The dispatch mechanism (ADR-0007) is
untouched: seven more rows. Each handler body reuses its own
corresponding `handle_lea_*`'s own R0241 address-computation shape
directly, combined with `handle_bsr`'s own R0022 push discipline
(re-derived, not called as a shared function) — instruction semantics
(documented in `specs/pea_semantics.md`), not a dispatch-mechanism or
module-boundary change.

## Why PEA was scoped as the union of two proven mechanisms, not treated as fully new architecture

Per Francesco's CPU Architecture Release Optimization Protocol, a
mechanism composed entirely of already-proven building blocks with no
modification to either qualifies for batching even when it introduces
a new *composition*. PEA's own address computation is LEA's own R0241
formula unchanged; PEA's own push is BSR's own R0022 discipline
unchanged. The only genuinely new fact this Release had to establish
was the composition's own correctness (does the push apply the
already-computed address, not some stale or double-decremented value?)
and the one new failure class the composition introduces (the push
itself can fail, something neither LEA's own register-destination nor
BSR's own fixed-format branch target ever had to consider together).
Both were proven with dedicated tests rather than assumed to follow
automatically from each half's own prior correctness.

## Why `PEA (A7)` needed its own dedicated test

When source and destination are the SAME register (A7 in the AI
submode), an implementation bug could plausibly compute the pushed
value AFTER decrementing A7 (pushing the wrong, already-decremented
value) rather than before. A dedicated test in supervisor mode
confirms `PEA (A7)` pushes ssp's own OLD value, not its new
(decremented) one, ruling out this specific ordering bug rather than
trusting the code's own apparent sequential structure to be correct
by inspection alone.

See `specs/pea_semantics.md` for the full instruction-semantics
treatment.
