# Technical Specification — EOR.B/W Dn,(An) Semantics
Release: R0212_CPU_Eor_Address_Register_Indirect_Byte_Word

## Objective
Derive `EOR.B Dn,(An)`'s and `EOR.W Dn,(An)`'s encoding as the
byte/word wave completing EOR's own FIRST addressing-mode mechanism —
Address Register Indirect — opened at R0211's own `.L` form.

## Encoding

```
EOR.B Dn,(An): 1011 DDD 100 010 AAA
EOR.W Dn,(An): 1011 DDD 101 010 AAA
```

`AM_CPU_OPCODE_EOR_B_DN_AI_MATCH = 0xB110`,
`AM_CPU_OPCODE_EOR_W_DN_AI_MATCH = 0xB150`, both derived from R0211's
own `EOR_L_DN_AI_MATCH = 0xB190` via the established opmode
substitution: byte `-0x80` from `.L`'s own opmode `110` (giving
opmode `100`), word `-0x40` from `.L`'s own opmode `110` (giving
opmode `101`) — re-derived fresh from EOR's own actual `0xB190` base
value, not assumed from AND's/OR's own numeric result at this same
mechanism.
`AM_CPU_OPCODE_EOR_B_DN_AI_MASK`/`AM_CPU_OPCODE_EOR_W_DN_AI_MASK` are
both `0xF1F8` — identical shape to R0211's own mask (wildcards the DDD
source-register field, bits 11-9, and the `<ea>`'s own register field,
bits 2-0, keeping the ea-mode field, bits 5-3, fixed at `010`).

## Two proven idioms combined, not a new one

This Release introduces no new structural shape. It combines:

1. R0211's own read-modify-write-at-`<ea>` shape (EOR's own defining
   single-direction structure, re-confirmed via Musashi at R0211's own
   Gate 0): read the destination, XOR, write the destination back.
2. AND's/OR's own narrow-width partial-write idiom (established at
   R0146/R0179 and reused unchanged): `am_memory_read8`/`write8` (byte)
   or `read16`/`write16` (word) address only the exact target byte/word
   — the memory bytes immediately adjacent to the target are never
   touched, by construction, since the narrow read/write primitives
   only ever address the exact span requested.

## Execution

```
address = An                                  (no fallible operation)
dst = Memory8[address] / Memory16[address]    (fallible operation #1)
src = Dn & 0xFF / Dn & 0xFFFF                  (low-order bits only)
result = dst ^ src
Memory8[address] = result / Memory16[address] = result   (fallible operation #2)
N/Z set from the narrow result; V/C unconditionally cleared; X NEVER touched
pc += 2
```

Dn (the SOURCE) is never written, and only its own low-order byte/word
is read — the source register's own upper bits never leak into the
narrow computation (matching R0018's own established finding). `An`
(the destination's own address) is never modified.

## CCR

Identical formula to R0018's own Dn,Dn finding at each size (N/Z
data-dependent on the narrow result, V/C unconditionally cleared, X
never touched).

## A7 aliasing: confirmed at the destination role, split per privilege
mode across the two sizes

No auto-modify side effect exists at this mechanism. A7, when used as
the destination's own address register, correctly aliases to usp in
user mode (exercised via the byte direction) and to ssp in supervisor
mode (exercised via the word direction) — this project's own
established split-testing practice, first used at OR's own R0180.

## No adjacency hazard: EOR's own established hazards, re-checked at
each new size

CMPA.L lives at opmode `111`, a different opmode value entirely (only
one check needed, reused across both new sizes). CMPM.B lives within
this Release's own new byte opmode (`100`) but requires ea-mode = `001`
(An direct, CMPM's own fixed marker), structurally excluded by this
Release's own fixed ea-mode `010`. CMPM.W is the same finding restated
at the word opmode (`101`). Both `OPCODE_CMPM_B_SHAPE` and
`OPCODE_CMPM_W_SHAPE` already existed in `test_cpu_eor.c` from R0017's
own work and are reused directly, each checked against its own
matching new size.

## No new ADR

Reasoned fresh against Manifest Sec 7.5. ADR-0005/ADR-0007 unaffected
— two more rows, decoded exactly like every other row; combining two
already-proven idioms is a data-flow-level reuse, not a new subsystem
relationship.

## What remains deferred

Every other EOR addressing-mode mechanism (Postincrement, Predecrement,
Displacement, Indexed, Absolute Short, Absolute Long). Immediate-to-
`<ea>` and PC-relative forms — permanently out of scope for EOR, for
the same reason they are permanently out of scope as a destination for
every other mnemonic in this project.
