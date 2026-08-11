# Technical Specification — MOVE.L (An)+,Dn Semantics
Release: R0029_CPU_Move_Postincrement

## Objective
Derive `MOVE.L (An)+,Dn`'s encoding precisely, establish the write-
back correctness risk this instruction introduces for the first time,
and confirm the order-of-operations fact that defines postincrement
addressing, per Manifest Sec 4.2.

## Encoding

MOVE's own general field layout (R0008), reused unchanged by R0025's
own `MOVE.L (An),Dn`: `dest register` (bits 11-9), `dest mode` (bits
8-6), `source mode` (bits 5-3), `source register` (bits 2-0).

```
MOVE.L (An)+,Dn: 0010 DDD 000 011 AAA
```

Source mode `011` (Address Register Indirect with Postincrement)
replaces R0025's own `010` (plain Address Register Indirect) - the
only field that changes. `AM_CPU_OPCODE_MOVE_L_PI_DN_MASK = 0xF1F8`
(unchanged from R0025's own mask - the same two register fields are
wildcarded), `AM_CPU_OPCODE_MOVE_L_PI_DN_MATCH = 0x2018`, derived by
incrementing R0025's own already-verified `0x2010` by exactly `0x0008`
- the raw bit-value of a one-step increment in the 3-bit source-mode
field (bits 5-3): mode `010` → `011` flips bit 3 from 0 to 1, and bit
3's own place value is `2^3 = 8`. Verified: `MOVE.L (A0)+,D1 = 0x2218`
(`& 0xF1F8 == 0x2018`).

## Ground-truth note

Musashi's own opcode-table generator names a `pi d` row explicitly
at every size (`move 32 pi d 0010...011000...`), but per R0027's own
established citation discipline (`col1 = DESTINATION class, col2 =
SOURCE restriction`), that row names `MOVE.L Dn,(An)+` (postincrement
DESTINATION) - the reverse direction, a future Release's own
territory, not this one. `MOVE.L (An)+,Dn` (postincrement as SOURCE)
has no specifically-named row, exactly like R0025's own `MOVE.L
(An),Dn` - it lives inside the general `move 32 d .` row, whose own
legend (`A+-DXWLdxI`) explicitly lists `+` as a legal source
addressing choice when the destination is Dn direct, confirming
postincrement is a legal instance of that row's own wildcarded
source-mode field.

## The write-back correctness risk: the first instruction to modify
an opcode-selected An

`cpu->a[]` holds only seven entries (A0-A6) - A7 is aliased via
`am_cpu_get_a7`/`am_cpu_set_a7` (R0022). R0025 first identified the
READ-side risk of this fact (a naive `cpu->a[reg]` read with `reg==7`
taken from an opcode field is an out-of-bounds access) and resolved it
with `read_address_register`. This Release is the first to face the
symmetric WRITE-side risk: postincrement must write a NEW value back
into whichever An the opcode's own register field selects, and a naive
`cpu->a[reg] = value` write would be equally out-of-bounds when
`reg == 7`.

`write_address_register(cpu, reg, value)` resolves this: if
`reg == 7`, it calls `am_cpu_set_a7`; otherwise it writes
`cpu->a[reg]` directly. Built now, the concrete first instance of a
certain future need - every future addressing mode that modifies its
own An (predecrement, and any future auto-indexing form) will need the
identical resolution.

`test_move_l_pi_dn_uses_usp_for_a7_in_user_mode` and
`..._uses_ssp_for_a7_in_supervisor_mode` both verify the write-back
side of A7 aliasing directly - not merely trusting that
`am_cpu_set_a7`'s own R0022 tests already cover the fact, since this
Release is what actually exercises it through a real opcode's own
decoded register field, on the write-back path, for the first time.

## Order of operations: the instruction's own defining fact

The address used for the Memory read is An's value BEFORE any
increment. The register is incremented by 4 (the `.L` operand's own
size in bytes) ONLY AFTER a successful read - mirroring this project's
own established non-partial-update discipline: value and address are
both computed into locals, the read is attempted, and ONLY on success
are `cpu->d[]` and the address register (via `write_address_register`)
both updated.

`test_move_l_pi_dn_fetches_from_original_address_and_increments_by_
four_after` proves this with a single, sharp test: distinct poison
values are placed at the original address and at the (would-be)
post-increment address, so a reversed-order implementation would fetch
the WRONG value - a stronger proof than checking the increment amount
and the fetched value in two separate, individually-weaker tests.

## On a failed read, the address register is explicitly NOT incremented

Consistent with every prior handler-initiated Memory access in this
project (R0020's BRA, R0022's BSR/RTS, R0025's own MOVE.L (An),Dn):
`cpu` is left completely unmodified on failure. This is stated
explicitly for postincrement because it is a real design choice, not
an automatic consequence of the mechanism: real MC68000 hardware's own
exact fault-time register state is a deeper hardware-fidelity question
this project's Functional Accuracy classification (not Cycle-Accurate)
does not model - the emulator's own choice is the simpler, safer "no
partial commit on failure," matching the discipline already applied
everywhere else in this codebase.

## Deliberately deferred: the A7 byte-size increment exception

On real MC68000 hardware, when the address register being
postincremented (or predecremented) is A7 AND the operand size is
BYTE, the increment/decrement is 2 instead of 1 - keeping the stack
pointer word-aligned, since real hardware never allows an odd stack
pointer value. This Release is `.L`-only, where the increment is
uniformly 4 regardless of which register is used (A7 included) - the
byte-size A7 exception does not apply here and is explicitly flagged,
not silently generalized, for the future `MOVE.B (An)+,Dn` Release to
handle correctly.

## No adjacency hazard, and a new non-collision proof

Source-mode-`011` is structurally distinct from mode-`010` (R0025's
own already-real `MOVE.L (An),Dn`) and mode-`001` (still-excluded
`MOVE.L An,Dn`) - `MASK = 0xF1F8` fixes the complete 3-bit source-mode
field, so no re-derivation is needed, only re-statement.
`test_move_l_pi_dn_does_not_misdecode_an_direct_source_shape` proves
the mode-`001` exclusion (mirroring every prior Release's own such
test). `test_move_l_pi_dn_does_not_misdecode_plain_indirect_shape` is
new in kind: rather than proving a still-unimplemented shape is
rejected, it proves R0025's own already-REAL opcode (mode `010`)
continues to decode correctly and is unaffected by this Release's own
new table row - the project's first "two sibling addressing-mode rows
coexist correctly, neither one shadowing the other in the linear
dispatch scan" proof.

## CCR effects

Identical shape to MOVE.L (An),Dn (R0025): N/Z data-dependent from the
fetched value, V/C unconditionally cleared, X unaffected.

## What remains deferred

MOVE.B/W (An)+,Dn (including the A7 byte-size +2 exception); MOVE.L
Dn,(An)+ (write direction); predecrement addressing; displacement,
indexed, absolute, and PC-relative addressing modes; JMP, JSR;
odd-address checking.
