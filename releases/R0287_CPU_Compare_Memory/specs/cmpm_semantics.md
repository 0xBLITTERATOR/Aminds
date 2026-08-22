# Technical Specification — CMPM Semantics
Release: R0287_CPU_Compare_Memory

## Objective

Define the exact behavior of `CMPM.B/.W/.L (Ay)+,(Ax)+`, per Manifest
Sec 4.3.1 (Motorola MC68000 Family Programmer's Reference Manual as
Authorized Technical Ground Truth).

## Encoding

```
1011 xxx 1 ss 001 yyy   (xxx=Ax destination, ss=size, yyy=Ay source)

CMPM.B (Ay)+,(Ax)+: MASK 0xF1F8, MATCH 0xB108
CMPM.W (Ay)+,(Ax)+: MASK 0xF1F8, MATCH 0xB148
CMPM.L (Ay)+,(Ax)+: MASK 0xF1F8, MATCH 0xB188
```

Lives within EOR's own opmode range (top nibble `0xB`, opmode values
4/5/6 shared with EOR) but disambiguated by the `<ea>` mode field
(bits 5-3) fixed at `001` ("An-direct") — a mode value EOR's own
destination field can never legally reach (EOR's destination must be
data-alterable, excluding An-direct).

## Semantics

Computes `Ax_value - Ay_value` (destination minus source, matching
ordinary CMP's/CMPA's own direction) for flags only — never stored.
Sets N/Z/V/C using `handle_cmp_{b,w,l}_dn_dn`'s own exact formula
verbatim. X is explicitly NOT touched.

## Postincrement ordering and partial-failure behavior

1. Read Ay's operand from Ay's CURRENT address. On failure, `cpu` is
   completely untouched.
2. On success, postincrement Ay (`postincrement_byte_amount(reg)` for
   byte, honoring the A7-stays-word-aligned exception; flat +2/+4 for
   word/long).
3. Read Ax's operand from Ax's CURRENT address (which may already
   reflect step 2's update if Ax and Ay are the same register). On
   failure, return the failure status — Ay's own postincrement from
   step 2 is NOT rolled back; it already committed as an independent
   step.
4. On success, postincrement Ax the same way.
5. Compute `Ax_value - Ay_value`, set N/Z/V/C, leave X untouched.
6. `cpu->pc += 2` (opcode word only, no extension words).

## The same-register case

`CMPM.W (A3)+,(A3)+` is legal on real hardware. Worked example:
`A3=0x300`, mem[0x300]=V1, mem[0x302]=V2.

1. Ay (A3) read from `0x300` → V1. A3 → `0x302`.
2. Ax (A3) read from `0x302` (the NOW-incremented address) → V2. A3 →
   `0x304`.
3. Result = V2 - V1 (destination-read-second minus source-read-first).
4. A3 ends up advanced by TWICE the operand size (`0x304`, not just
   `0x302`).

Confirmed directly by `test_cmpm_w_same_register_for_both_operands`
with hand-verified values.

## Non-goal: no addressing-mode dimension

CMPM has exactly one addressing shape on real hardware — always both
operands postincrement-addressed. No other combination exists; this
is not a scope choice this Release is making.
