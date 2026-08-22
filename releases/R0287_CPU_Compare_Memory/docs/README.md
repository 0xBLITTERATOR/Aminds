# R0287 — Release-Specific Documentation

R0287 introduces **no new ADR**. Three more `k_opcode_table` rows,
reusing CMP's own already-established flag formula and the existing
A7-aware postincrement idiom unchanged.

## Trusting, then verifying, two independent pre-existing sources

This codebase's own test tree already contained two independently-
written pieces of evidence for CMPM's own encoding, both predating
this Release: `test_cpu_eor.c`'s own `OPCODE_CMPM_{B,W,L}_SHAPE`
canary constants and `test_cpu_cmp.c`'s own discussion of the same
opmode/mode boundary. This Release's own Gate 0 cross-checked its own
fresh bit-level derivation against both, rather than trusting either
the derivation or the canaries alone - convergence across three
independent checks (fresh derivation, EOR's own canary, CMP's own
discussion) gave stronger confidence than any single source would
have.

## A genuinely new structural dimension, identified and tested explicitly

CMPM is the first instruction in this codebase's own history to
perform two independent fallible memory reads, each with its own
address-register side effect, within a single instruction. This
Release's own Gate 0 explicitly flagged the same-register case
(`CMPM.W (A3)+,(A3)+`) as the one genuinely new correctness risk this
introduces - not merely "this instruction is more complex," but a
specific, nameable risk (the destination read could wrongly use a
stale pre-increment address instead of observing the source read's
own already-committed side effect). A dedicated test with hand-
verified expected values confirms the correct behavior directly.

## Partial-failure behavior: reasoned from precedent, then confirmed by test

Rather than treating "what happens if the second read fails after the
first succeeds" as a new problem requiring new logic, this Release
recognized that the existing "commit only after success" idiom
already used by every single-postincrement handler in this codebase
handles this correctly by construction when applied twice in
sequence. This reasoning is stated explicitly in the doc comment
(rather than left implicit) and confirmed directly by a dedicated
test, so a future reader does not need to re-derive it from scratch.

## The cross-file regression correction, planned during Gate 0

A proactive grep for the three derived MATCH values, performed before
any handler code was written, surfaced exactly the 24 `test_cpu_eor.c`
sites this Release needed to correct - the same "run an exhaustive
grep across the ENTIRE test tree for the new opcode's own MATCH
values BEFORE the first verify attempt" discipline `CPU_MILESTONE_
STATE.md` itself names as a standing lesson from R0263's own CMPA
discovery. This correction was budgeted as part of this Release's own
scope from the start, not discovered mid-implementation.

See `specs/cmpm_semantics.md` for the full instruction-semantics
treatment.
