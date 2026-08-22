# R0279 — Release-Specific Documentation

R0279 introduces **`docs/adr/0009-cpu-exception-entry-primitive.md`**
— the first new ADR since ADR-0008 (R0123). This is a deliberate
departure from R0270-R0278's own "no new ADR" pattern.

## Why this Release, unlike every one since R0123, needed a new ADR

Every Release from R0124 through R0278 has been either a new mnemonic
reusing already-proven dispatch/addressing mechanisms, or an
addressing-mode extension of an already-implemented mnemonic — hence
"no new ADR" in every one of their own doc comments. Exception entry
is different in kind: it introduces a second flow-control mechanism
distinct from normal sequential/branch-based instruction dispatch,
involving a privilege-mode switch, a dedicated vector table, and a
stack-frame shape (SR + PC, 6 bytes) that no prior mechanism in this
codebase covers. This crosses the same kind of architectural boundary
ADR-0004 (CPU-Memory relationship), ADR-0005 (direct call, not a
bus), and ADR-0006 (`am_cpu_execute_instruction` as a new, isolated
primitive) were each written for.

## Why the scope stops at exactly one trigger, not a general rule

ADR-0009's own Alternatives Considered section documents this in
full: wiring "any unmatched opcode raises Illegal Instruction" was
explicitly rejected because most currently-unmatched opcodes in this
codebase are legally defined MC68000 instructions not yet decoded
(MOVEM, CMPM, MULU/MULS/DIVU/DIVS, ABCD/SBCD/NBCD, and more), not real
illegal encodings. Reclassifying them would have silently broken
`AM_ERROR_OPCODE_NOT_IMPLEMENTED`'s own established "legal but
undecoded" contract for dozens of already-frozen regression tests.
`0x4AFC` was chosen instead because it is an ISA-level fact (the one
opcode Motorola's own architecture reserves as always-illegal), not a
judgment call about this codebase's own decode coverage.

## Why RTE is bundled with ILLEGAL, not deferred

A background Gate 0 research pass suggested deferring RTE to a "same
or immediately-following Release" without committing to bundling it.
This Release makes the stronger choice: bundle both in one Release,
directly applying BSR+RTS's own R0022 precedent of pairing a push
mechanism with its matching pop mechanism rather than leaving a
"how do you ever get back" capability gap. `am_cpu_raise_exception`
and `RTE` are exact inverses of each other by construction, confirmed
via a dedicated round-trip test.

## What this Release does NOT close

RTE's own real-hardware privilege-violation enforcement (executing
RTE outside Supervisor mode should itself raise Privilege Violation,
vector 8) remains unimplemented — no privilege-checking machinery
exists anywhere in this codebase yet. ADR-0009's own Future
Implications section names this explicitly as the trigger for
revisiting and closing this gap, alongside TRAP, Address Error, and
Interrupts/autovectoring as the next three candidates for extending
or reusing `am_cpu_raise_exception` itself.

See `specs/exception_illegal_instruction_semantics.md` for the full
instruction-semantics treatment, and
`docs/adr/0009-cpu-exception-entry-primitive.md` for the complete
Context/Alternatives/Decision/Rationale/Consequences/Future
Implications record.
