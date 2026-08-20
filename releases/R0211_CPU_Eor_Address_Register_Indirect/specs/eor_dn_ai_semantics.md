# Technical Specification — EOR.L Dn,(An) Semantics
Release: R0211_CPU_Eor_Address_Register_Indirect

## Objective
Derive `EOR.L Dn,(An)`'s encoding as EOR's own FIRST addressing-mode
mechanism — Address Register Indirect — opening EOR's own `<ea>`
phase, the final mnemonic in the CMP/AND/OR/EOR family.

## Encoding

```
EOR.L Dn,(An): 1011 DDD 110 010 AAA
```

## Genuinely different structural shape, re-confirmed via Musashi
before writing any code

Every other mnemonic in this project (MOVE/ADD/SUB/AND/OR/CMP) uses a
DIFFERENT opmode value for `Dn,Dn` versus its own `<ea>`-read
direction versus its own `<ea>`-write direction. EOR does not: the
cached Musashi opcode-table source shows `eor 32 . d` (`Dn,Dn`) and
`eor 32 . .` (the `<ea>` form) sharing the IDENTICAL
`1011...110......` bit pattern at the opmode position (`110`,
matching R0017's own `Dn,Dn` opmode) — the two forms are distinguished
PURELY BY THE MODE FIELD (bits 5-3): `000` selects `Dn,Dn`, `010`-`111`
select the various `<ea>` forms.

`AM_CPU_OPCODE_EOR_L_DN_AI_MATCH = 0xB190` (from EOR.L Dn,Dn's own
`0xB180`, the established `+0x10` ea-mode step every other mnemonic's
own Address-Register-Indirect Release used at this identical
mechanism). `AM_CPU_OPCODE_EOR_L_DN_AI_MASK = 0xF1F8` (identical
shape — wildcards the DDD source-register field, bits 11-9, and the
`<ea>`'s own register field, bits 2-0, keeping the ea-mode field,
bits 5-3, fixed at `010`).

## Only ONE direction, not two

Confirmed directly from Musashi's own `eor_32_._.` handler body:

```c
uint ea = M68KMAKE_GET_EA_AY_32;
uint res = DX ^ m68ki_read_32(ea);
m68ki_write_32(ea, res);
```

This is read-modify-write at `<ea>` — a structural mirror image of
AND's/OR's own WRITE direction (`<ea> = <ea> & Dn` / `<ea> = <ea> |
Dn`), not an independent new shape, and there is NO separate "read
`<ea>` into Dn" direction at all. EOR therefore needs only ONE Release
per mechanism where AND/OR each needed two.

## Execution

```
address = An                           (no fallible operation - register read)
dst = Memory32[address]                (fallible operation #1)
result = dst ^ Dn
Memory32[address] = result             (fallible operation #2)
N/Z set from result; V/C unconditionally cleared; X NEVER touched
pc += 2
```

Dn (the SOURCE) is never written. `An` (the destination's own address)
is never modified — plain register-indirect has no auto-modify side
effect.

## CCR

Identical formula to R0017's own Dn,Dn finding (N/Z data-dependent,
V/C unconditionally cleared, X never touched).

## A7 aliasing: NOT APPLICABLE at Address Register Indirect, but
APPLICABLE at the destination role

No auto-modify side effect exists at this mechanism (reused from
MOVE's/ADD's/SUB's/CMP's/AND's/OR's own equivalent finding), but A7
itself, when used as the destination's own address register, still
correctly aliases to usp/ssp per privilege mode — confirmed in both
modes.

## No adjacency hazard: EOR's own established hazards, re-checked at
this mechanism

CMPA.L lives at opmode `111`, a different opmode value entirely.
CMPM.L lives within this SAME opmode (`110`) but requires ea-mode =
`001` (An direct, a fixed marker pattern reserved by CMPM
specifically) — this Release's own fixed ea-mode `010` excludes it
structurally, since mode `001` is not even a member of the legal
`<ea>` set for data-manipulation instructions (Musashi's own legend
confirms the allowed set begins at `A` = mode `010`, omitting mode
`001` entirely). Both regression constants (`OPCODE_CMPA_L_SHAPE`,
`OPCODE_CMPM_L_SHAPE`) already existed in `test_cpu_eor.c` from
R0017's own work and are reused directly.

## No new ADR

Reasoned fresh against Manifest Sec 7.5. ADR-0005/ADR-0007 unaffected
— one more row, decoded exactly like every other row; the read-modify-
write shape at `<ea>` is a data-flow-level reuse of AND's/OR's own
already-proven WRITE-direction mechanism, not a new subsystem
relationship.

## What remains deferred

`EOR.B/W Dn,(An)` (byte/word wave). Every other EOR addressing-mode
mechanism (Postincrement, Predecrement, Displacement, Indexed,
Absolute Short, Absolute Long). Immediate-to-`<ea>` and PC-relative
forms — permanently out of scope for EOR, for the same reason they are
permanently out of scope as a destination for every other mnemonic in
this project.
