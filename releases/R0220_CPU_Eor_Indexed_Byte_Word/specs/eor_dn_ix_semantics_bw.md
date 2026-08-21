# Technical Specification — EOR.B/W Dn,(d8,An,Xn) Semantics
Release: R0220_CPU_Eor_Indexed_Byte_Word

## Objective
Derive `EOR.B Dn,(d8,An,Xn)`'s and `EOR.W Dn,(d8,An,Xn)`'s encoding as
the byte/word wave completing EOR's own FIFTH addressing-mode
mechanism — Indexed — opened at R0219's own `.L` form.

## Encoding

```
EOR.B Dn,(d8,An,Xn): 1011 DDD 100 110 AAA + brief extension word
EOR.W Dn,(d8,An,Xn): 1011 DDD 101 110 AAA + brief extension word
```

`AM_CPU_OPCODE_EOR_B_DN_IX_MATCH = 0xB130`,
`AM_CPU_OPCODE_EOR_W_DN_IX_MATCH = 0xB170`, both derived from R0212's
own `EOR_B_DN_AI_MATCH = 0xB110`/`EOR_W_DN_AI_MATCH = 0xB150` via the
same `+0x20` ea-mode step R0219 used at `.L` (`0xB190` → `0xB1B0`) —
re-derived fresh from EOR's own actual base values, cross-checked
against AND's own actual `AM_CPU_OPCODE_AND_B_DN_IX_MATCH = 0xC130`/
`AM_CPU_OPCODE_AND_W_DN_IX_MATCH = 0xC170` (R0163) for the arithmetic
step shape. `AM_CPU_OPCODE_EOR_B_DN_IX_MASK`/
`AM_CPU_OPCODE_EOR_W_DN_IX_MASK` are both `0xF1F8`, unchanged shape.

## Two proven idioms combined, not a new one

This Release introduces no new structural shape. It combines:

1. R0219's own brief-extension-word index-decode shape (three
   fallible operations: extension word, destination read, destination
   write).
2. AND's/OR's own narrow-width write-direction idiom.

## Execution

```
ext_word = Memory16[pc + 2]                             (fallible operation #1)
(index_is_an, index_reg, index_is_long, disp8) = decode(ext_word)
index_value = Dn_or_An[index_reg], sign-extended per index_is_long
address = An(base) + index_value + disp8                (no fallible operation)
dst = Memory8[address] / Memory16[address]                (fallible operation #2)
src = Dn & 0xFF / Dn & 0xFFFF
result = dst ^ src
Memory8[address] = result / Memory16[address] = result    (fallible operation #3, SAME address)
N/Z set from the narrow result; V/C unconditionally cleared; X NEVER touched
pc += 4
```

## No A7 exception at either size, at either role

Indexed has no auto-modify side effect at all - the same finding
R0219's own `.L` size established. A7, when used as the BASE address
register or as the INDEX register, correctly aliases to usp/ssp per
privilege mode in both roles, with the alias confirmed unaffected.

## No adjacency hazard: EOR's own established hazards, re-checked at
each new size

CMPA.L lives at opmode `111`, a different opmode value entirely (one
check, reused across both new sizes). CMPM.B/CMPM.W live within this
Release's own new opmodes (`100`/`101`) but require ea-mode = `001`
(An direct, CMPM's own fixed marker), structurally excluded by this
Release's own fixed ea-mode `110`. EOR.L Dn,(d8,An,Xn) (R0219, opmode
`110`), EOR.L Dn,(An)/EOR.B/W Dn,(An) (R0211/R0212, ea-mode `010`),
and EOR.L Dn,Dn (R0017, mode `000`) are all distinct mode/opmode
values from this Release's own `100`/`101`/ea-mode-`110` combination.
All regression constants already existed in `test_cpu_eor.c` from
prior work and are reused directly.

## Test-authoring lesson applied directly from R0217/R0219

Both `repeated_n_times_is_reproducible` tests apply the fixed-address
lesson from the start: Indexed addressing, like Displacement, has no
auto-modify side effect, so all four loop iterations target the SAME
fixed address. An even repeat count (4) cancels back to the ORIGINAL
memory value, not zero.

## No new ADR

Reasoned fresh against Manifest Sec 7.5. ADR-0005/ADR-0007 unaffected
— two more rows, decoded exactly like every other row; combining two
already-proven idioms is a data-flow-level reuse, not a new subsystem
relationship.

## What remains deferred

Every other EOR addressing-mode mechanism (Absolute Short, Absolute
Long). Immediate-to-`<ea>` and PC-relative forms — permanently out of
scope for EOR.
