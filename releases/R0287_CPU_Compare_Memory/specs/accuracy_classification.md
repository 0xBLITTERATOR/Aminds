# Technical Specification — Accuracy Classification
Release: R0287_CPU_Compare_Memory

## Objective
State this Release's Accuracy Classification explicitly, per Manifest
Sec 17.6.

## Selected level: Functional Accuracy

Unchanged from every prior Release. R0287 reproduces `CMPM.B/.W/.L`'s
correct documented *effect*, including the correct dual-postincrement
side effects and partial-failure behavior.

## Confirming the encoding via two independent pre-existing sources, not fresh derivation alone

This codebase's own test tree already contained two independently-
written pieces of evidence for CMPM's own encoding, both predating
this Release by many prior Releases: `test_cpu_eor.c`'s own
`OPCODE_CMPM_{B,W,L}_SHAPE` constants (written specifically as
adjacency-guard canaries when EOR's own memory forms were built) and
`test_cpu_cmp.c`'s own discussion of the same opmode/mode boundary.
Cross-checking this Release's own bit-level derivation against BOTH
of these independent artifacts — rather than deriving fresh and
trusting the derivation alone — gave stronger confidence than either
source alone would have, and confirmed the pre-existing canaries were
themselves correct all along.

## Why the postincrement ordering and partial-failure behavior needed explicit reasoning, not assumption

This Release is the first in this codebase's own history to perform
two independent fallible memory reads, each with its own address-
register side effect, in a single instruction. The correct partial-
failure behavior (an already-succeeded operand's own postincrement is
never rolled back if a LATER operand's own read then fails) was not
assumed to "just work" — it was reasoned through explicitly from the
same "commit only after success" idiom already proven correct by
every prior single-postincrement handler in this codebase, and then
confirmed directly by a dedicated test
(`test_cmpm_l_destination_read_failure_leaves_source_postincrement_
standing`) rather than left as an untested implicit consequence.

## The same-register case: identified as a genuine new risk, not assumed safe by extension

A CPU emulator handling two address-register operands in one
instruction could plausibly get the same-register case wrong in
several ways: reading both operands before either postincrement runs
(producing a wrong, stale second read), or applying only one
postincrement instead of two. This Release's own Gate 0 explicitly
flagged this as the one genuinely new structural risk this
instruction introduces (beyond ordinary difficulty), and a dedicated
test with hand-verified expected values (`test_cmpm_w_same_register_
for_both_operands`) confirms the correct sequential behavior directly,
rather than trusting the general dual-postincrement implementation to
"obviously" handle this edge case correctly by extension.

## The 24-site regression correction: planned during Gate 0, not discovered by a failing run

A proactive grep for the derived MATCH values, run before any handler
code was written, surfaced all 24 `test_cpu_eor.c` sites that would
need correction once CMPM became real. This mirrors R0018's own
EOR.B cross-mnemonic correction and R0263's own CMPA discovery — the
same "run an exhaustive grep across the ENTIRE test tree for the new
opcode's own MATCH values BEFORE the first verify attempt" discipline
`CPU_MILESTONE_STATE.md` itself names as a standing lesson from that
earlier discovery.

## What remains deferred, stated honestly

- **Address Error, Interrupts/autovectoring.** ADR-0009's own two
  remaining named candidates.
- **Odd-address checking.** Unchanged posture — CMPM's own memory
  operands are not alignment-checked, consistent with every prior
  Release in this codebase.

## Sec 20.3 — unchanged argument, re-verified

`am_cpu_execute_instruction` remains individually, host-test-invoked
only. This Release adds three internal decode extensions. Re-verified
via an empty `git diff` on `am_machine.c`/`am_machine.h`.

## Sec 20.4 — unchanged

Remains not-yet-applicable.
