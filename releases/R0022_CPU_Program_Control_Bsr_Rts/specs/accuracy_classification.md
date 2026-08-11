# Technical Specification — Accuracy Classification
Release: R0022_CPU_Program_Control_Bsr_Rts

## Objective
State this Release's Accuracy Classification explicitly, per Manifest
Sec 17.6, and confirm what changes and what stays the same relative to
R0021.

## Selected level: Functional Accuracy

Unchanged from R0003-R0021. R0022 reproduces BSR's and RTS's correct
documented *effect* — not real bus-cycle timing.

## Sec 20.2 — the highest-risk fact this Release introduces: a
handler-initiated WRITE, sequenced correctly against failure

Every prior Memory access from a handler (R0020, R0021) was a read,
where "leave cpu unmodified on failure" only required not committing
`pc` early. BSR is the first case where a *write* must be attempted
before *any* `cpu` field changes, including a register (A7) that is
itself only resolved via a computed alias. A subtly wrong
implementation could plausibly decrement A7 first (for "efficiency"
or because it reads more naturally that way) and only then attempt the
push - which would leave A7 corrupted on a failed push even though
`pc` was never touched. This Release's own test suite verifies the
correct ordering directly: `test_bsr_write_failure_leaves_cpu_completely_unchanged`
uses a full `memcmp`, not a `usp`-specific or `pc`-specific check,
specifically to catch a partial-update bug in either field.

## Sec 20.2 — user/supervisor mode selection, verified in both
directions for every new fact this Release introduces

`am_cpu_get_a7`, `am_cpu_set_a7`, `handle_bsr`, and `handle_rts` all
depend on correctly resolving the Supervisor bit. Each of the four is
tested in BOTH modes independently (not just user mode, with
supervisor mode assumed to "obviously" generalize) - a wrong `==`
vs `!=` polarity in the Supervisor-bit check would be a believable,
high-impact bug (every subroutine call in supervisor-mode code would
silently corrupt the user stack instead, or vice versa) that a
single-mode test suite could easily miss.

## Sec 20.2 — the round-trip test as the strongest correctness
statement this Release makes

`test_bsr_then_rts_round_trip_restores_flow` is not merely "BSR does X
and RTS does Y independently" - it chains a real BSR execution into a
real RTS execution on the SAME `cpu`/`memory` pair and asserts both
`pc` and the active stack pointer are restored to *exactly* their
pre-call values. This is the single test that would fail if the return
address computation, the push/pop addressing, or the pre-decrement/
post-increment pairing were even slightly wrong in a way that
individually-scoped tests might miss (e.g. an off-by-one in the
push address that still "looks right" in isolation but doesn't survive
a round trip).

## Sec 20.3 — unchanged argument, re-verified

`am_cpu_execute_instruction` remains individually, host-test-invoked
only (ADR-0006 stands, 20th consecutive Release re-verifying
`am_machine.c`/`am_machine.h`'s empty git diff).

## Sec 20.1 / 20.4 — one honest new gap named explicitly

BSR/RTS are the first instructions whose correctness depends on the
stack pointer being in a sane state; no odd-address (stack alignment)
checking is performed, extending the same deliberately deferred gap
(R0003 onward) to stack accesses specifically for the first time.

## What remains deferred

DBcc, Scc; JMP, JSR; RTE, RTD; any memory-addressing-mode form of
anything; odd-`pc`/odd-stack-address Address Error checking;
cycle-accurate timing.
