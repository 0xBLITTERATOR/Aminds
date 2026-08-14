# SUB.L Dn,(An)+ — Semantics

## Encoding

```
1001 SSS 110 011 AAA
```

Same shape as R0088's own plain-indirect write form, only the
effective-address mode field (bits 5-3) changes: `011`
(Postincrement), versus `010` (plain indirect, R0088).

`AM_CPU_OPCODE_SUB_L_DN_PI_MASK = 0xF1F8`, `MATCH = 0x9198`.

## Execution — read-modify-write plus postincrement

```
address = An (the CURRENT value)
src = D[Dn]
dst = Memory[address]   (the OLD value)
result = dst - src
Memory[address] = result
An = address + 4   (only after a successful write)
N/Z/V/C/X computed exactly as R0088's own plain-indirect finding
pc += 2
```

`Dn` (the source) is never modified.

## Failure modes

Three distinct outcomes:
1. The destination READ fails — `cpu` and the address register are
   both untouched.
2. The destination WRITE fails (read already succeeded) — `cpu`
   (including `Dn`, pure source) and the address register are both
   STILL untouched.
3. Success — `Dn` unchanged, Memory holds the difference, the address
   register is incremented by 4.

In this project's own flat Memory model, read and write share the
exact same bounds check at the same address, so outcome 2 (a
genuinely separate write-only failure) does not exist in practice —
documented explicitly, mirroring ADD's own R0064 finding.

## Register aliasing

`An` may be A7; `read_address_register`/`write_address_register`
resolve A7 to `usp` in user mode and `ssp` in supervisor mode,
unchanged from every prior reuse of this helper pair.
