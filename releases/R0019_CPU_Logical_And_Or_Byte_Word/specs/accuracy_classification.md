# Technical Specification — Accuracy Classification
Release: R0019_CPU_Logical_And_Or_Byte_Word

## Objective
State this Release's Accuracy Classification explicitly, per Manifest
Sec 17.6, and confirm what changes and what stays the same relative to
R0018.

## Selected level: Functional Accuracy

Unchanged from R0003-R0018. R0019 reproduces AND.B/W and OR.B/W Dn,Dn's
correct documented *effect* — not real bus-cycle timing.

## Sec 20.3 — unchanged argument, re-verified

`am_cpu_execute_instruction` remains individually, host-test-invoked
only. The four new table rows are internal decode extensions -
ADR-0006 stands (17th consecutive Release re-verifying
`am_machine.c`/`am_machine.h`'s empty git diff, counting from R0003).

## Sec 20.2 — combining two proven idioms on an already-forward-role
instruction is a lower-risk combination than R0018's own

Unlike EOR.B/W (R0018), which had to combine the partial-width idiom
with a *reversed*-role base instruction (the riskier combination, since
which field gets which treatment could be swapped by mistake), AND.B/W
and OR.B/W combine the same partial-width idiom with an *already-
forward*-role base instruction (AND.L/OR.L, R0016) - the same, lower-
risk combination ADD.B/W (R0013) and SUB.B/W (R0014) already used
successfully. `test_and_b_source_stale_upper_bits_do_not_leak` and
`test_and_b_preserves_destination_upper_bits` (and their `.w`/OR
counterparts) still exist to verify the idiom is applied correctly,
but there is no role-reversal risk requiring the same most-prominent-
placement test treatment R0017/R0018 gave EOR.

## Sec 20.2 — no cross-mnemonic correction, confirmed not merely
assumed

R0018 established that a later mnemonic's own regression opcode can
invalidate an earlier, unrelated mnemonic's own "not yet implemented"
test assumption (`test_cpu_cmp.c`'s `0xB100`). This Release explicitly
checked whether the same risk applies here - it does not: AND.B/W's
and OR.B/W's own real opcodes (`0xC000`/`0xC040`/`0x8000`/`0x8040`)
were grepped against every existing regression-opcode constant in the
repository and found not to collide with any. This is a confirmed
absence, not an unexamined assumption - see
`logical_and_or_semantics_bw.md`.

## Sec 20.1 / 20.4 — unchanged

AND.B/W and OR.B/W Dn,Dn are register-only; the opcode fetch itself
continues through `am_memory_read16`, ADR-0005's "CPU↔Memory only"
scope unchanged. Sec 20.4 remains not-yet-applicable.

## What remains deferred

ANDI/ORI (immediate forms); any memory-addressing form of AND/OR;
odd-`pc` Address Error checking.
