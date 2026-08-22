# R0281 — Release-Specific Documentation

R0281 introduces **no new ADR**. Privilege Violation enforcement on
RTE is a named, anticipated extension of ADR-0009's own
`am_cpu_raise_exception` primitive (R0279), not a new architectural
boundary — ADR-0009's own Future Implications section explicitly
named this exact scope ("RTE's own missing enforcement... should be
revisited and closed in the same Release that introduces the check").

## Why RTE-only, confirmed rather than assumed

A dedicated Gate 0 background research pass was dispatched
specifically to confirm the real MC68000's own complete privileged-
instruction list (eight instructions: `ANDI/ORI/EORI #imm,SR`,
`MOVE to SR`, `RESET`-as-instruction, `STOP`, `RTE`, `MOVE USP`) and
to check, via grep across the entire codebase, which of them are
currently implemented in any form. The answer was unambiguous: only
`RTE`. This is not a partial or conservative slice of a larger
already-buildable feature — it is the complete realizable scope of
"privilege enforcement" given what else exists in this codebase
today. The new helper (`enforce_supervisor_or_raise_privilege_
violation`) is written generally enough to gate any future privileged
instruction, but is deliberately kept file-local since it has exactly
one caller right now.

## Why the check-first ordering is correctness-critical, not stylistic

Real hardware treats Privilege Violation as a genuine fault: the
violating instruction never begins executing its own effect at all.
For RTE specifically, this means a violating call must leave whatever
frame was already on the stack (from whatever earlier exception put
it there, or from nothing) completely untouched — only the NEW
Privilege Violation frame gets written. Getting this ordering wrong
(checking Supervisor AFTER an already-successful pop, for instance)
would not just be architecturally inaccurate — it would actively
corrupt both the original frame's own former stack location and the
new frame, since `ssp` would be decremented twice from two different
starting points. `test_rte_privilege_violation_does_not_pop_the_
original_frame` exists specifically to catch a regression here,
following this codebase's own established "a subtle correctness risk
deserves its own named test" discipline (most recently applied by
R0280's own pc-rollback test for TRAP).

## The regression-correction discipline, applied a third time

This is the third instance in this codebase's history of a Release
needing to correct pre-existing tests because a mnemonic's own
behavior changed underneath them (after R0018's own EOR.B
cross-mnemonic correction and R0280's own TRAP-canary correction).
Six sites were identified via direct inspection during Gate 0 -
before any handler code was written - by tracing each existing RTE
call site's own pre-call Supervisor state. Two additional sites (the
ILLEGAL-then-RTE and TRAP-then-RTE round-trip tests) were confirmed
to already have Supervisor set by the time RTE runs and required no
change - a distinction reached by tracing each test's own actual
state, not by a blanket "add Supervisor everywhere" pass.

## What this Release does NOT close

The other five privileged instructions (`MOVE to SR`, `ANDI/ORI/EORI
#imm,SR`, `RESET`-as-instruction, `STOP`, `MOVE USP`) remain entirely
unimplemented. ADR-0009's own remaining two named candidates (Address
Error, Interrupts/autovectoring) are untouched by this Release. See
`specs/privilege_violation_semantics.md` for the full instruction-
semantics treatment.
