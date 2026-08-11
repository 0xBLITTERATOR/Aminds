# Technical Specification — Accuracy Classification
Release: R0023_CPU_Program_Control_Scc

## Objective
State this Release's Accuracy Classification explicitly, per Manifest
Sec 17.6, and confirm what changes and what stays the same relative to
R0022.

## Selected level: Functional Accuracy

Unchanged from R0003-R0022. R0023 reproduces all sixteen Scc
conditions' correct documented *effect* — not real bus-cycle timing.

## Sec 20.2 — the mask-derivation bug is the single most important
accuracy fact in this Release

See `scc_semantics.md` for the full account: an initial `MASK`
choice, copied from a structurally different instruction family
without re-deriving it for Scc's own bit layout, would have silently
caused roughly half of all sixteen conditions to dispatch to the WRONG
handler under specific CCR states - not a crash, not a rejected
opcode, but a plausible-looking, silently WRONG result. This is
exactly the failure mode the CPU Architecture milestone's own stated
priority ("correctness always has priority over execution speed")
exists to catch, and it was caught specifically because this Release's
own test suite verifies every condition against every one of the 16
possible N/Z/V/C combinations, not a handful of representative spot
checks. A less exhaustive test suite plausibly would have exercised
only a few conditions in isolation and missed the cross-contamination
entirely, since each INDIVIDUAL condition's own formula was correct
throughout - only the DISPATCH ROUTING was wrong.

## Sec 20.2 — a WebFetch result was correctly distrusted before use

A general reference page's own bit-layout table (returned via
WebFetch) disagreed with this Release's own hand-derivation. Rather
than trust the fetched table or the hand-derivation on its own, a
third, independent, implementation-level ground-truth source (the
Musashi 68000 core's own opcode generator) was consulted specifically
to break the tie - the same escalation R0016 used for EOR's own
ambiguity. This is worth naming explicitly: WebFetch's own AI-
summarized output is not itself Authoritative Technical Ground Truth
(Manifest Sec 4.3.1) and must be cross-checked against a literal
source when a bit-level table is involved, especially when it
disagrees with independent reasoning.

## Sec 20.3 — unchanged argument, re-verified

`am_cpu_execute_instruction` remains individually, host-test-invoked
only (ADR-0006 stands, 21st consecutive Release re-verifying
`am_machine.c`/`am_machine.h`'s empty git diff).

## Sec 20.1 / 20.4 — unchanged

Scc Dn is register/CCR-only, no Memory access at all - the simplest
instruction shape this family has. ADR-0005's "CPU↔Memory only" scope
is not even exercised by this Release. Sec 20.4 remains
not-yet-applicable.

## What remains deferred

DBcc; the full-EA form of Scc; any other memory-addressing-mode form
of anything; odd-`pc` Address Error checking; cycle-accurate timing.
