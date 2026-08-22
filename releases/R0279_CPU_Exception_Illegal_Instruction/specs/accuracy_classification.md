# Technical Specification — Accuracy Classification
Release: R0279_CPU_Exception_Illegal_Instruction

## Objective
State this Release's Accuracy Classification explicitly, per Manifest
Sec 17.6.

## Selected level: Functional Accuracy

Unchanged from every prior Release. R0279 reproduces `ILLEGAL`'s and
`RTE`'s correct documented *effect*: the real 6-byte exception stack
frame shape and push order, the real Supervisor-set/Trace-clear entry
sequence, and the real frame-reversal return sequence.

## Sec 20.2 — beginning exception handling, not deferring it an eleventh time

CPU_MILESTONE_STATE.md has flagged general exception/interrupt
architecture as the milestone's own single highest-significance gap
across ten consecutive Releases (R0269-R0278). Manifest Sec 20.2 names
exception handling as a required accuracy dimension, not a stretch
goal. This Release begins satisfying that requirement.

## Why exactly one trigger, not a general "unmatched opcode" rule

A first-principles review of `am_cpu_execute_instruction`'s own
dispatch loop confirmed most currently-unmatched opcodes are legally
defined MC68000 instructions this project hasn't decoded yet (MOVEM,
CMPM, MULU/MULS/DIVU/DIVS, ABCD/SBCD/NBCD, and more), not real illegal
encodings. Reclassifying every one of them as "Illegal Instruction"
would have broken `AM_ERROR_OPCODE_NOT_IMPLEMENTED`'s own established
"legal but undecoded" contract (R0004) for dozens of already-frozen
regression tests. `0x4AFC` was chosen instead specifically because it
is an ISA-level fact (Motorola's own reserved-always-illegal
encoding), not a judgment call about this codebase's own coverage.

## Why RTE is bundled with ILLEGAL in this same Release

BSR/RTS (R0022) established the precedent this Release follows:
bundle a push mechanism with its own matching pop mechanism in one
Release rather than leaving a "how do you ever get back" capability
gap. `am_cpu_raise_exception` (the push half) and `RTE` (the pop
half) are exact inverses of each other by construction — a
round-trip test (`test_illegal_then_rte_round_trip_restores_original_
state`) confirms this directly.

## What remains deferred, stated honestly

- **RTE's own privilege-violation enforcement.** Real hardware
  requires RTE executed outside Supervisor mode to itself raise
  Privilege Violation (vector 8). No privilege-checking machinery
  exists anywhere in this codebase yet — this is a real, tracked
  accuracy gap, not a silent omission. See ADR-0009's own
  Consequences and Future Implications sections.
- **TRAP, Address Error, Interrupts/autovectoring.** Each is named as
  its own distinct future candidate in ADR-0009, deliberately not
  bundled into this Release — TRAP because it is structurally the
  smallest next extension of the same primitive but still deserves
  its own Gate 0; Address Error because it would touch every fallible
  Memory-access handler in the codebase, not just add one row;
  Interrupts because no machine-wide timing model exists yet to
  interleave against.
- **Odd-address checking.** Unchanged posture — this Release does not
  introduce or require alignment checking anywhere.

## Sec 20.3 — unchanged argument, re-verified

`am_cpu_execute_instruction` remains individually, host-test-invoked
only. `am_cpu_raise_exception` is a new CPU-subsystem primitive that
is NOT wired into `am_machine_step` — ADR-0006's own reasoning (no
machine-wide timing model exists yet) applies identically here.
Re-verified via an empty `git diff` on `am_machine.c`/`am_machine.h`.

## Sec 20.4 — unchanged

Remains not-yet-applicable.
