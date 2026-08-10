# R0016 — Release-Specific Documentation

R0016 introduces **no new ADR** — the 11th consecutive Release
reaching this determination (after R0006 through R0015), each reasoned
fresh against Manifest §7.5's actual bar rather than assumed from
precedent.

The dispatch mechanism (ADR-0007) is untouched: two more rows,
mechanically the same "N+1th row" every Release since R0005 has added.
The two-operand mechanism (destination in bits 11-9, source in bits
2-0, read-and-write-back) is already proven by MOVE/ADD/SUB/CMP; the
CCR shape (N/Z data-dependent, V/C unconditionally cleared, X
unaffected) is already proven by CLR.L/NOT.L/SWAP (R0006). AND.L/OR.L
combine two already-proven idioms with zero new interaction between
them - a data-flow detail, not an architectural boundary change.

## The EOR-deferral decision, recorded explicitly

`releases/R0016_CPU_Logical_And_Or_Long/specs/logical_semantics.md`
documents, in full, why EOR is not part of this Release despite the
original framing implying AND/OR/EOR together: EOR has no forward
form at all (unlike AND/OR), and its `Dn,<ea>` form reverses the
source/destination register roles relative to every two-operand
instruction implemented so far. This is a genuinely new mechanism,
verified via a ground-truth decode table rather than assumed from
AND/OR's own symmetry - deferred to its own future Release the same
way ADD.L/SUB.L/CMP.L were each isolated for their own new mechanism,
not bundled in with AND/OR's zero-new-mechanism forward form.

## A finding for that future Release, recorded but not acted on here

The same research that surfaced EOR's reversed roles also found that
`test_cpu_cmp.c`'s (R0012, frozen) regression test at opcode `0xB100`
is documented as "CMPM's territory" but is actually EOR.B Dn,Dn's own
real future opcode - the test's conclusion is still correct, but the
documented reason is imprecise. This Release does not touch
`test_cpu_cmp.c` in any way (AND/OR occupy top nibbles `0xC`/`0x8`,
CMP's is `0xB` - no overlap) - the finding is recorded here precisely
so the eventual EOR Release's own Gate 0 planning starts from accurate
information, rather than rediscovering it or, worse, missing it.

See `specs/logical_semantics.md` for the full instruction-semantics
treatment, including the encoding derivation (from a ground-truth
decode table, not assumed), the DIVU/MULU non-hazard facts, and the
"value no-op, not a flags no-op" same-register framing.
