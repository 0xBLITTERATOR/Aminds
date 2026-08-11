# Technical Specification — Accuracy Classification
Release: R0021_CPU_Program_Control_Bcc

## Objective
State this Release's Accuracy Classification explicitly, per Manifest
Sec 17.6, and confirm what changes and what stays the same relative to
R0020.

## Selected level: Functional Accuracy

Unchanged from R0003-R0020. R0021 reproduces all fourteen Bcc
conditions' correct documented *effect* — not real bus-cycle timing
(the not-taken and taken paths, and the byte/word displacement forms,
all take different real cycle counts on physical hardware; not yet
modeled).

## Sec 20.2 — the highest-risk fact this Release introduces, given the
CPU Architecture milestone's own stated priority

The Roadmap names this milestone's priority explicitly: "Correctness
always has priority over execution speed." Applied literally here:
the single highest-risk fact R0021 introduces is fourteen distinct
boolean condition formulas, each silently governing every future
conditional branch any emulated program executes. A wrong formula
would not crash anything - it would silently produce plausible-looking
but incorrect program behavior, the worst kind of bug for a
preservation-focused emulator to ship undetected. This Release's own
test suite reflects that risk level directly: full 16-combination
truth tables per condition (224 individually-verified N/Z/V/C states),
not spot-checks - a materially higher verification bar than any prior
CCR-related Release used (ADD/SUB/CMP's own V/C boundary matrices
checked a handful of representative combinations per instruction, not
an exhaustive state space, because V/C's own *computation* was the
thing being verified, not a *decision* built on already-computed
flags).

## Sec 20.2 — the not-taken path's own new fact, verified not assumed

Real MC68000 hardware fetches an instruction's own extension word
unconditionally, before the branch condition is even evaluated - a bus
fault would occur regardless of the CCR's contents. This Release
verifies (not assumes) that `resolve_conditional_branch` matches this
behavior: `test_bcc_word_extension_still_read_when_not_taken` places a
condition-false Bcc at the edge of Memory's own bounds and confirms
the read still fails, exactly as it would if the condition were true.
Skipping the read when not-taken would have been a plausible, subtly
wrong "optimization" a less careful implementation might make.

## Sec 20.3 — unchanged argument, re-verified

`am_cpu_execute_instruction` remains individually, host-test-invoked
only (ADR-0006 stands, 19th consecutive Release re-verifying
`am_machine.c`/`am_machine.h`'s empty git diff). The fourteen new
table rows and the new shared helper are internal decode extensions,
reusing R0020's own already-examined handler-initiated Memory read
pattern (no new architectural facts beyond what R0020 already
resolved).

## Sec 20.1 / 20.4 — unchanged

All fourteen conditions are register/CCR-only plus the same
Memory-read pattern R0020 established; ADR-0005's "CPU↔Memory only"
scope unchanged. Sec 20.4 remains not-yet-applicable.

## What remains deferred

BSR; DBcc, Scc; JMP, JSR, RTS, RTE; any memory-addressing-mode form of
anything; odd-`pc` Address Error checking; cycle-accurate timing.
