# R0295 — Release-Specific Documentation

R0295 introduces **no new ADR**. Eight more `k_opcode_table` rows,
reusing TST's own already-proven N/Z formula combined with R0264's
own clean-write memory-form template.

## Why TAS's own flags must reflect the ORIGINAL value

The single most consequential correctness detail in this Release is
easy to get backwards: TAS's own N/Z flags are set from the operand's
value BEFORE bit 7 is forced on, not after. A naive implementation
that computed flags from the already-modified value would report `N`
incorrectly for every operand whose own top bit was originally clear
(since `value | 0x80` always has its own top bit set, `N` would
always read 1 if computed post-modification) - silently breaking every
piece of software that uses TAS's own flags to test whether a lock was
already held before this instruction acquired it. The dedicated test
`test_tas_flags_reflect_original_value_not_result` exists specifically
to catch this class of mistake, using an operand (`0x05`) chosen so the
pre- and post-modification values would disagree on `N` if the
implementation got the ordering wrong.

## The fourth canary-opcode correction, and choosing a more durable replacement

This is the fourth time this codebase has needed to relocate its own
"legally-defined-but-undecoded" test canary (R0018, R0280, R0294, now
R0295). Every prior replacement was itself a multi-form opcode
(EOR.B, NBCD, TAS) that would eventually need implementing and
triggering yet another correction. This Release deliberately breaks
that cycle where possible: `RTR` was chosen specifically because it
has NO size field, NO register field, and NO addressing-mode field —
a single fixed 16-bit value with no partial-implementation path at
all. Every other unimplemented instruction with a similarly "flat"
shape (`TRAPV`, `RESET`, `STOP`, `NOP`-adjacent no-operand opcodes)
would have worked equally well; `RTR` was chosen because it already
lived directly next to the canary's own prior neighbor (`RTS`,
`0x4E75`) in the same `0x4E70`-`0x4E77` reserved sub-range this
codebase's own doc comments have already tracked since early
Releases.

See `specs/tas_semantics.md` for the full instruction-semantics
treatment, including the known indivisible-bus-cycle simplification.
