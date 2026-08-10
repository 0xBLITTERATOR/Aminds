# Technical Specification — Accuracy Classification
Release: R0018_CPU_Logical_Eor_Byte_Word

## Objective
State this Release's Accuracy Classification explicitly, per Manifest
Sec 17.6, and confirm what changes and what stays the same relative to
R0017.

## Selected level: Functional Accuracy

Unchanged from R0003-R0017. R0018 reproduces EOR.B/W Dn,Dn's correct
documented *effect* — not real bus-cycle timing.

## Sec 20.3 — unchanged argument, re-verified

`am_cpu_execute_instruction` remains individually, host-test-invoked
only. The two new table rows are internal decode extensions -
ADR-0006 stands (16th consecutive Release re-verifying
`am_machine.c`/`am_machine.h`'s empty git diff, counting from R0003).

## Sec 20.2 — combining two proven idioms is not a new accuracy risk,
but it IS a new correctness risk worth stating precisely

Narrow-width EOR reuses two already-independently-verified idioms
(two-sided partial-width read/write, MOVE.B/W R0009; reversed register
roles, EOR.L R0017), combined for the first time. Each idiom is
individually well-tested; the combination's own risk is specifically
in which field gets which treatment - it is the **source's** (`Dn`)
stale bits that must be discarded on read, and the **destination's**
(`<ea>`) stale bits that must be preserved on write, the reverse of
every prior partial-width handler (MOVE/ADD/SUB, where `Dn` is always
the destination). `test_eor_b_source_stale_upper_bits_do_not_leak` and
`test_eor_b_preserves_destination_upper_bits` (and their `.w`
counterparts) exist specifically to catch a mechanical copy-paste from
ADD.B/W's own handler that would apply the stale-bit treatment to the
wrong field.

## Sec 20.2 — the cross-mnemonic correction is an accuracy fix, not
just a regression-discipline exercise

`test_cpu_cmp.c`'s prior assertion (opcode `0xB100` is
`AM_ERROR_OPCODE_NOT_IMPLEMENTED`) was **correct at the time it was
written** (R0012-R0017, before EOR.B existed) and is now **incorrect**
now that EOR.B is implemented - not because CMP's own behavior
changed, but because the opcode space CMP's mask rejects overlaps
territory a sibling mnemonic has since claimed. Leaving that assertion
unmodified after this Release would itself be an accuracy defect (a
test asserting a now-false claim about `am_cpu_execute_instruction`'s
observable behavior), independent of which mnemonic happens to own the
correction.

## Sec 20.1 / 20.4 — unchanged

EOR.B/W Dn,Dn is register-only; the opcode fetch itself continues
through `am_memory_read16`, ADR-0005's "CPU↔Memory only" scope
unchanged. Sec 20.4 remains not-yet-applicable.

## What remains deferred

AND.B/W and OR.B/W (each mnemonic's own separately deferred second
wave); ANDI/ORI/EORI; any memory-addressing form of EOR; CMPM;
odd-`pc` Address Error checking.
