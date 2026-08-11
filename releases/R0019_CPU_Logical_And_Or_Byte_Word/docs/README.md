# R0019 — Release-Specific Documentation

R0019 introduces **no new ADR** — the 14th consecutive Release
reaching this determination (after R0006 through R0018), reasoned
fresh against Manifest §7.5's actual bar rather than assumed from
precedent.

The dispatch mechanism (ADR-0007) is untouched: four more rows,
mechanically the same "N+1th through N+4th row" pattern every Release
since R0005 has followed. Combining the already-proven two-sided
partial-width read/write shape (MOVE.B/W, R0009; ADD.B/W, R0013) with
AND/OR's own already-proven forward register roles and fixed
V/C-clear CCR shape (their own `.L` forms, R0016) inside four new
handler functions (`handle_and_b_dn_dn`, `handle_and_w_dn_dn`,
`handle_or_b_dn_dn`, `handle_or_w_dn_dn`) is a per-instruction
data-flow detail, not a boundary change. Neither ADR-0005 (CPU↔Memory
direct call: AND.B/W and OR.B/W Dn,Dn touch no memory), ADR-0006
(execution stays a CPU-local primitive), nor state ownership (Manifest
Sec 15.6: both the destination and source registers stay inside
`am_cpu_t`) are affected.

## A genuinely lower-risk combination than R0018's own

R0018 (EOR.B/W) had to combine the partial-width idiom with EOR's own
*reversed* register roles — the riskier combination, since the wrong
field could receive the wrong treatment by mistake, and R0018's own
Gate 4 gave that risk dedicated, most-prominent-placement tests.
AND.B/W and OR.B/W combine the same partial-width idiom with AND/OR's
own *forward* roles instead — the same, already-proven combination
ADD.B/W (R0013) and SUB.B/W (R0014) used. This is worth stating
explicitly, not glossed over as "the same kind of Release again": the
risk profile here is measurably lower, and the test suite's own
structure (no leading role-reversal tests, unlike `test_cpu_eor.c`'s
own) reflects that difference honestly.

## No cross-mnemonic correction this time, confirmed not assumed

R0018 established a new pattern: a later mnemonic's own regression
opcode can invalidate an earlier, unrelated mnemonic's own test
assumption, when the two mnemonics share an opcode-space nibble. This
Release explicitly checked whether the same risk applies to AND.B/W's
and OR.B/W's own real opcodes (`0xC000`/`0xC040`/`0x8000`/`0x8040`) -
via a direct `grep` across every test file's regression-opcode
constants, not by assuming "it probably doesn't apply here." No
collision was found. This Release therefore touches only its own two
mnemonics' own test files - a pure addition, the same category R0013's
and R0014's own second waves were, not R0018's cross-mnemonic
correction category.

See `specs/logical_and_or_semantics_bw.md` for the full instruction-
semantics treatment, including the encoding, the MULU.W/DIVU.W
non-hazard facts restated per size, and the confirmed absence of any
cross-mnemonic collision.
