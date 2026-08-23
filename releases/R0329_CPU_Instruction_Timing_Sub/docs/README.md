# R0329 — Release-Specific Documentation

R0329 is the third Release of the data-rollout campaign: batch B3,
Table 8-4's "SUB" row composed with Table 8-1. Like R0327/R0328, it
introduces no new mechanism, no new CPU state, and no ADR.

## A lesson applied, not relearned

R0328's own Gate 3 found that ADD's opcode encoding differs from
MOVE's (register operand fixed at bits 11-9 regardless of direction,
rather than swapping sides). Before writing this Release's test suite,
that convention was checked directly against SUB's own handler code —
five representative handlers, both directions, both mnemonics (SUB and
SUBA) — rather than assumed to transfer by mnemonic similarity. It did
transfer, unchanged. Both new/extended suites passed on their first
run: the first data batch since B1 with no authoring correction
needed.

## A value confirmed, not assumed

Table 8-4's printed SUB row is numerically identical to its ADD/ADDA
row. Rather than reuse ADD/ADDA's already-verified values by mnemonic
analogy, this Release re-parsed SUB's own row directly from the source
markdown and compared it, cell for cell, against the ADD/ADDA row's own
text — confirming the equality rather than assuming it (Manifest Sec
6.4). See `specs/instruction_timing_sub_semantics.md` Sec 3.

## Milestone marker

With this Release, SUB/SUBA's own addressing-mode surface reaches 100%
timing-data coverage — the second mnemonic family (after MOVE/MOVEA) to
do so, and the first for which no prior Release had attached anything
at all (ADD/ADDA started from one form already done by R0326; SUB/SUBA
started from zero).
