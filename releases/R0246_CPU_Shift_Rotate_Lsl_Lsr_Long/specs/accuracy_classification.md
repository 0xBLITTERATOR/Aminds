# Technical Specification — Accuracy Classification
Release: R0246_CPU_Shift_Rotate_Lsl_Lsr_Long

## Objective
State this Release's Accuracy Classification explicitly, per Manifest
Sec 17.6, and confirm what this Release requires relative to R0245.

## Selected level: Functional Accuracy

Unchanged from every prior Release. R0246 reproduces `LSL`/
`LSR #<data>,Dn`'s correct documented *effect*, for the quick-
immediate count, Dn-destination, `.L`-size-only form.

## Sec 20.3 — unchanged argument, re-verified

`am_cpu_execute_instruction` remains individually, host-test-invoked
only. Two new table rows are internal decode extensions - ADR-0006
stands, re-verified via an empty `git diff` on `am_machine.c`/
`am_machine.h`.

## Sec 20.2 — genuinely re-confirmed facts, and a lesson correctly applied

**LSL's own always-clear V proven with the EXACT operand that sets V
for ASL**, not merely a different value that happens to avoid
overflow — the dedicated test uses `D0 = 0x80000000`, the identical
bit pattern R0245's own test used to prove ASL's own V DOES set,
positively demonstrating LSL's own genuinely different behavior rather
than an incomplete comparison.

**LSR's own N-always-clear outcome re-confirmed by direct reasoning,
not merely trusted because `set_nz_flags` happened to be reused** —
the specification explicitly walks through why the zero-fill result's
own bit 31 is always 0 for any quick count 1-8, rather than assuming
Musashi's own literal `FLAG_N = NFLAG_CLEAR` constant and
`set_nz_flags`'s own result-based computation are equivalent without
checking.

**R0245's own MATCH-constant lesson applied proactively, not
rediscovered** — the field=0 base derivation was verified by direct
arithmetic before any handler code was written, and zero test-
authoring bugs resulted, a genuinely different (and better) outcome
than R0245's own reactive discovery.

## Sec 20.1 / 20.4 — unchanged

Neither handler performs any Memory access at all - ADR-0005's
"CPU↔Memory only" scope is trivially unaffected. Sec 20.4 remains
not-yet-applicable.

## What remains deferred

`.B`/`.W` sizes; the register-count form; ROXL/ROXR, ROL/ROR; every
Memory `<ea>` destination form.
