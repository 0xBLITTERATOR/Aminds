# Technical Specification — Accuracy Classification
Release: R0280_CPU_Exception_Trap

## Objective
State this Release's Accuracy Classification explicitly, per Manifest
Sec 17.6.

## Selected level: Functional Accuracy

Unchanged from every prior Release. R0280 reproduces `TRAP`'s correct
documented *effect*: the correct per-instruction vector (32-47), and
the correct pushed-return-address semantics distinguishing a software
trap (normal completion) from a fault (ILLEGAL, R0279).

## Sec 20.2 — extending, not re-deriving, exception architecture

R0279 introduced `am_cpu_raise_exception` and established the real
6-byte frame shape and push order. R0280 reuses that primitive
completely unchanged — no new frame shape, no new privilege logic, no
new ADR. This is a direct instance of ADR-0009's own Future
Implications section naming TRAP as the smallest next extension,
precisely because it requires nothing beyond what R0279 already built.

## Why TRAP's pc-advance ordering is the one thing NOT reused verbatim

`ILLEGAL` never advances `pc`: it conceptually never completes, so
the pushed pc is its own address. `TRAP` always completes normally,
so the pushed pc must be the NEXT instruction's address. This forced
`handle_trap` to temporarily mutate `cpu->pc` before calling
`am_cpu_raise_exception`, which in turn required an explicit
rollback-on-failure step neither `handle_illegal` nor `handle_rte`
needed (neither ever mutates `cpu` before its own single call into
the primitive or its own reads complete). A dedicated test
(`test_trap_via_dispatch_leaves_cpu_completely_unchanged_on_failure`)
confirms this rollback is correct, including `pc` specifically -
verified failure would have been silent otherwise (a stale advanced
`pc` left behind after a failed TRAP would not crash, just quietly
corrupt state for the next fetch).

## The canary-opcode correction, reasoned explicitly

Making `TRAP #0` real necessarily invalidates its own prior use as
proof that `AM_ERROR_OPCODE_NOT_IMPLEMENTED` is returned for
legally-defined-but-undecoded opcodes (R0004's own original intent,
already once relocated from RTS to TRAP #0 at R0022). This is not a
new kind of risk - R0022 already established the precedent - but it
is worth restating why the correction does not weaken the underlying
contract itself: `AM_ERROR_OPCODE_NOT_IMPLEMENTED`'s own semantics
(returned by `am_cpu_execute_instruction`'s dispatch-loop fallback
when no table row matches) are completely unchanged by this Release.
Only the EXAMPLE opcode used to demonstrate that behavior needed to
move, to `NBCD Dn` (`0x4800`), confirmed via grep to be still
genuinely unimplemented. Both `test_cpu_instruction_cycle.c` and
`test_cpu_exception.c` needed this same correction, applied together
in this one Release rather than staggered across two, since both
were discovered via the same proactive grep before any handler code
was written.

## What remains deferred, stated honestly

- **TRAPV, CHK.** Structurally distinct (condition-triggered rather
  than unconditional). Not bundled here.
- **Privilege Violation, Address Error, Interrupts/autovectoring.**
  Each is ADR-0009's own next-named candidate, each requiring
  machinery (privilege checking, alignment checking, a timing model
  respectively) this Release does not introduce.
- **RTE's own privilege-violation enforcement.** Unchanged from R0279
  - still a real, tracked accuracy gap.

## Sec 20.3 — unchanged argument, re-verified

`am_cpu_execute_instruction` remains individually, host-test-invoked
only. This Release adds one more internal decode row. Re-verified via
an empty `git diff` on `am_machine.c`/`am_machine.h`.

## Sec 20.4 — unchanged

Remains not-yet-applicable.
