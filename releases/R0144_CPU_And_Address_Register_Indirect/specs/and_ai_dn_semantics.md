# AND.L (An),Dn — Semantics

## Encoding

```
1100 DDD 010 010 AAA
```

Same shape as AND.L Dn,Dn (`MATCH = 0xC080`), only the ea-mode field
(bits 5-3) changes from `000` (Dn direct) to `010` (Address Register
Indirect). `AM_CPU_OPCODE_AND_L_AI_DN_MASK = 0xF1F8`,
`MATCH = 0xC090`.

## Execution

```
b = Memory32[An]                   (the ONLY fallible operation)
a = D[Dn]
result = a & b
D[Dn] = result
N/Z set from result; V/C unconditionally cleared; X NEVER touched
An is NEVER written (no auto-modify at this mechanism)
pc += 2
```

## Forward read direction

`Dn = Dn & <ea>` — same role convention as ADD's/SUB's/CMP's own
respective openings at this mechanism (R0059/R0087/R0124). AND's own
eventual write-direction mirror (`<ea> = <ea> & Dn`) is a separate,
later Release.

## No A7 exception at this mechanism

Address Register Indirect has no auto-modify side effect, so there is
no special-casing for A7 the way Postincrement/Predecrement require.
`read_address_register` correctly aliases A7 to usp/ssp per privilege
mode regardless, re-confirmed via dedicated tests.

## CCR reused unchanged from AND.L Dn,Dn (R0016)

N/Z data-dependent, V/C unconditionally cleared (not data-dependent,
unlike ADD/SUB/CMP), X never touched (AND is a logical, not
arithmetic, instruction and does not participate in the extend chain).
