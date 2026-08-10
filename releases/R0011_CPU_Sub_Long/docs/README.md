# R0011 — Release-Specific Documentation

R0011 introduces **no new ADR** — the 6th consecutive Release reaching
this determination (after R0006, R0007, R0008, R0009, R0010), each
reasoned fresh against Manifest §7.5's actual bar rather than assumed
from precedent.

The dispatch mechanism (ADR-0007) is untouched: one more row,
mechanically the same "N+1th row" every Release since R0005 has added.
The CCR computation is again instruction semantics
(`specs/sub_semantics.md`), not a dispatch-mechanism or
module-boundary change: no existing architectural boundary moves.
ADR-0005 (CPU↔Memory direct call) is unaffected — SUB.L Dn,Dn touches
no memory. ADR-0006 (execution stays a CPU-local primitive) is
unaffected. State ownership (Manifest Sec 15.6) is unaffected — both
operands and the result stay inside `am_cpu_t`.

## Resolving R0010's open question: no shared overflow/carry helper

R0010's `docs/README.md` left this explicitly open: "whether [SUB's
overflow/carry logic] turns out to share enough structure to justify a
common helper, or is different enough to stay separate, is a decision
for that Release." Answer: **stay separate**. ADD.L's carry needs
64-bit widening (`((uint64_t)a + (uint64_t)b) >> 32`); SUB.L's borrow
is a plain unsigned comparison (`a < b`) - genuinely different
computations, not the same logic with operands reordered. ADD.L's
overflow formula uses `~(a^b)`; SUB.L's uses `(a^b)` with no negation.
A shared helper would need an `is_subtract` branch parameter picking
between the two carry computations and flipping one XOR term - it
would be the project's first branching helper (every existing one,
e.g. `set_nz_flags`, is unconditional), and would not obviously be
clearer than the two independent ~4-line blocks it would replace. Per
the "no premature abstraction" principle, each handler keeps its own
inline computation. Revisit if a third arithmetic instruction (ADDX,
SUBX, CMP, NEG) shows the same shape repeating unbranched - three
occurrences is a real signal, two is not.

## A discarded web-search result, corrected before it propagated

An initial search claimed SUB does not affect X - wrong, that is CMP's
behavior. Cross-checked via a direct-source fetch before being trusted
(same discipline as the MOVE size-field search error from R0008
planning). See `specs/sub_semantics.md` for the exact quotes compared.
This matters beyond this Release: a future Release adding CMP must not
assume "SUB and CMP behave the same" from surface similarity - this
record states the real distinction precisely.

See `specs/sub_semantics.md` for the full instruction-semantics
treatment, including the encoding derivation, the CCR formulas
contrasted explicitly against ADD.L's (not just asserted to mirror
them), and the same-register-always-zero fact (a different degenerate
case than ADD.L's data-dependent doubling).
