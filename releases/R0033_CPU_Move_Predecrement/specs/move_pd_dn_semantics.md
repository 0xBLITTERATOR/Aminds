# Technical Specification — MOVE.L -(An),Dn Semantics
Release: R0033_CPU_Move_Predecrement

## Objective
Derive `MOVE.L -(An),Dn`'s encoding precisely, establish the
decrement-before-access ordering that defines Predecrement addressing
(the mirror image of Postincrement's own access-before-increment), and
confirm no new correctness-critical helper is required at `.L` size.

## Encoding

MOVE's own general field layout (R0008), reused unchanged by R0025's
own `MOVE.L (An),Dn`: `dest register` (bits 11-9), `dest mode` (bits
8-6), `source mode` (bits 5-3), `source register` (bits 2-0).

```
MOVE.L -(An),Dn: 0010 DDD 000 100 AAA
```

Source mode `100` (Address Register Indirect with Predecrement)
replaces R0025's own `010` (plain indirect) and R0029's own `011`
(postincrement) - the third distinct value this field has now taken
for the same destination-Dn-direct combination.
`AM_CPU_OPCODE_MOVE_L_PD_DN_MASK = 0xF1F8`,
`AM_CPU_OPCODE_MOVE_L_PD_DN_MATCH = 0x2020`, derived directly from the
bit layout above (dest mode fixed `000`, source mode fixed `100`, both
register fields wildcarded). Verified: `MOVE.L -(A0),D1 = 0x2220`
(`& 0xF1F8 == 0x2020`).

## Ground-truth note

Like R0029's own `.L` read direction, this has no specifically-named
Musashi row - it lives inside the general `move 32 d .` catch-all row,
whose own legend (`A+-DXWLdxI`) lists `-` as a legal source addressing
choice when the destination is Dn direct. The mode value `100` itself
is independently confirmed via Musashi's own explicitly-named `pd`
family (`move 8 pd d/./a`, `move 16 pd d/./a`, `move 32 pd d/a/.`, all
consistently using mode `100` in their own bit patterns) - but that
family names the OPPOSITE direction (`MOVE.L Dn,-(An)`, destination
predecremented, source Dn direct - a future write-side Release's own
territory), the same citation-precision discipline R0027 and R0029
each already established: confirm which SPECIFIC direction a named row
encodes by decoding its bit pattern, never by its label alone.

## Decrement-before-access: the defining fact, verified precisely

Real MC68000 semantics for Predecrement addressing compute the
effective address by SUBTRACTING the operand's own size from An FIRST,
then use that NEW (already-decremented) value as the address for the
actual Memory access. This is the exact mirror image of Postincrement
(R0029), which always accesses Memory at An's own CURRENT value and
only updates An AFTERWARD.

`handle_move_l_pd_dn`'s own implementation reflects this precisely:

```c
new_address = read_address_register(cpu, reg_src_an) - 4u;
status = am_memory_read32(memory, new_address, &value);
```

The read happens at `new_address` (the already-decremented value), not
at the register's own original value. This ordering is verified with a
dedicated test,
`test_move_l_pd_dn_fetches_from_new_decremented_address_not_original`,
using DISTINCT poison values at the ORIGINAL address (0x104) and the
NEW/decremented address (0x100) - a naive implementation that
accidentally read at the OLD address first (copying postincrement's
own shape without re-deriving the order) would fetch the wrong value,
making this test fail immediately. This mirrors R0029's own order-of-
operations test design precisely, applied to the opposite direction.

## No new correctness-critical helper required

`read_address_register` and `write_address_register` (R0025/R0029) are
both reused completely unchanged. `read_address_register` resolves
An's own CURRENT value (A7-aware); the decremented address is computed
into a local (`new_address`); the read is attempted at `new_address`;
only on success are `cpu->d[]` and the address register (via
`write_address_register`, called with `new_address` - the already-
decremented value) both committed. This is the fourth and fifth reuse
of these two helpers respectively (after R0026's/R0027's/R0029's/
R0030's/R0031's/R0032's own various read-side and write-side reuses),
each confirming their own general design held up under yet another new
addressing mode.

## Non-partial-update discipline, reapplied

On a failed read, `cpu` is left completely unmodified - the address
register is explicitly NOT decremented, even though real hardware's
own decrement conceptually precedes the access. This mirrors R0029's
own failure posture on the read side precisely: the emulator's own
"commit nothing until success" convention is a deliberate Functional
Accuracy simplification, not an attempt to model real hardware's own
exact fault-time register state (a Cycle-Accurate concern, out of
scope).
`test_move_l_pd_dn_read_failure_leaves_cpu_completely_unchanged` uses
an address register value (`0x00000002`) whose own decremented address
(`0xFFFFFFFE`) wraps below zero in `uint32_t` arithmetic, deliberately
exercising `am_memory_read32`'s own overflow-aware bounds check
(`address + 4u < address`) rather than merely its upper-bound check -
a genuinely different failure path than every prior addressing-mode
Release's own failure test, which always used a simple out-of-range
(too-high) address.

## Deferred, not generalized: the A7 byte-size decrement exception

Real MC68000 hardware decrements A7 by 2, not 1, for a byte-sized
predecrement operand - the mirror image of R0031's own postincrement
exception, keeping the stack pointer word-aligned in both directions.
This Release is `.L`-only, where the decrement is uniformly 4
regardless of register - the exception does not yet apply. When
implemented (a future byte-size Release), it will need ITS OWN,
freshly-derived, distinctly-named helper - explicitly NOT a reuse of
R0031's own `postincrement_byte_amount`, even though the two would
compute an identical MAGNITUDE (2 for A7, 1 otherwise): calling a
function named for the opposite mechanism from a predecrement handler
would read as a copy-paste error at the call site, undermining the
Manifest's own "no magic, explainable behavior" principle (Sec 4.2)
even where the returned value happens to be numerically correct.

## Non-collision with TWO prior sibling rows, proven directly

Source-mode-`100` is structurally distinct from mode-`010` (R0025's
own already-real `MOVE.L (An),Dn`), mode-`011` (R0029's own already-
real `MOVE.L (An)+,Dn`), and mode-`001` (still-excluded `MOVE.L
An,Dn`) - `MASK = 0xF1F8` fixes the complete 3-bit source-mode field.
`test_move_l_pd_dn_does_not_misdecode_plain_indirect_shape` and
`test_move_l_pd_dn_does_not_misdecode_postincrement_shape` each confirm
one of the two already-real sibling opcodes continues to decode
correctly and is unaffected by this Release's own new row - the first
time this project checks non-collision against TWO already-real
sibling rows in one Release, since this is the first addressing mode
to be introduced when TWO others (not just one) already coexist for
the same destination-mode/mnemonic combination.

## CCR effects

Identical shape to `MOVE.L (An),Dn` (R0025) and `MOVE.L (An)+,Dn`
(R0029): N/Z data-dependent from the fetched value, V/C unconditionally
cleared, X unaffected.

## What remains deferred

MOVE.B/W -(An),Dn (including the A7 byte-size -2 exception, its own
fresh derivation); MOVE.L Dn,-(An) (write direction); displacement,
indexed, absolute, and PC-relative addressing modes; JMP, JSR;
odd-address checking.
