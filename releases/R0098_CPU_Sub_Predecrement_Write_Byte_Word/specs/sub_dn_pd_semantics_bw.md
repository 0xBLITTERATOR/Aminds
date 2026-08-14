# SUB.B Dn,-(An) / SUB.W Dn,-(An) — Semantics

## Encoding

```
SUB.B Dn,-(An): 1001 SSS 100 100 AAA
SUB.W Dn,-(An): 1001 SSS 101 100 AAA
```

Same shape as R0097's own byte/word read-direction forms
(`1001 DDD 000/001 100 AAA`), only the opmode field (bits 8-6) changes:
`100`=byte write, `101`=word write (vs `000`/`001` read). Also the
same shape as R0096's own `.L` write form (`1001 SSS 110 100 AAA`),
opmode `110`→`100`/`101`. `AM_CPU_OPCODE_SUB_B_DN_PD_MASK = 0xF1F8`,
`MATCH = 0x9120`. `AM_CPU_OPCODE_SUB_W_DN_PD_MASK = 0xF1F8`,
`MATCH = 0x9160`.

## Execution — decrement before access, write-back only on success, genuine narrow read-modify-write

```
new_address = An - predecrement_byte_amount(An)   [byte size: 1, or 2 if An is A7]
new_address = An - 2                                [word size: always 2]
src = D[Dn] & <size mask>
dst = Memory[new_address]        (fallible read #1, genuine narrow read)
result = dst - src
Memory[new_address] = result     (fallible write #2, genuine narrow write)
An = new_address                 (only after the WRITE succeeds)
N/Z/V/C/X computed exactly as R0090's own byte/word write-direction finding
pc += 2
```

Combines R0096's own `.L`-size write-direction ordering (the new
decremented address is computed FIRST into a local variable, the
read-modify-write happens AT that address, and `write_address_register`
is only called AFTER the write succeeds) with R0090's own byte/word
write-direction finding for plain indirect (a genuine narrow
`m68ki_read_8`/`_16` and `m68ki_write_8`/`_16` pair).

## Failure modes

Two fallible operations, in order:

1. The destination read at the new (decremented) address. On failure,
   `An` is NOT decremented, and `cpu` is left completely unchanged.
2. The destination write at that same address. On failure, `An` is
   STILL NOT decremented. In this project's own flat Memory model with
   a shared address and bounds check, a genuinely separate write-only
   failure point does not exist once the read at the same address has
   already succeeded — documented explicitly via a dedicated test,
   mirroring R0096's own finding.

## The A7 byte-size predecrement exception, on the write direction

Re-confirmed for the write direction for the first time (R0097 only
confirmed the read direction): `SUB.B Dn,-(A7)` decrements A7 by 2,
not 1, reusing `predecrement_byte_amount` (MOVE's own R0035) unchanged
— mirrors R0094's own postincrement write-direction re-confirmation
exactly. Word size needs no equivalent handling.
