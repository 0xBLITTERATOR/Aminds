# Technical Specification — OR.L (An),Dn Semantics
Release: R0177_CPU_Or_Address_Register_Indirect

## Objective
Derive `OR.L (An),Dn`'s encoding as OR's own FIRST addressing-mode
mechanism — Address Register Indirect — mirroring AND's own R0144/
ADD's own R0059/SUB's own R0087/CMP's own R0124 establishment pattern
for this same mechanism. This Release covers OR's own forward
READ-direction form specifically.

## Encoding

```
OR.L (An),Dn: 1000 DDD 010 010 SSS
```

## Same `0xF1F8` MASK shape, mode-000-to-mode-010 step

`AM_CPU_OPCODE_OR_L_AI_DN_MASK = 0xF1F8` (identical to every prior
`<ea>` mechanism). `AM_CPU_OPCODE_OR_L_AI_DN_MATCH = 0x8090`, from
OR.L Dn,Dn's own `0x8080` (R0016) via the same `+0x10`
mode-000-to-mode-010 step AND's own R0144 (`0xC080` → `0xC090`) and
ADD's own R0059 (`0xD080` → `0xD090`) both used — re-derived fresh
from OR's own actual base value, not assumed from AND's/ADD's own
numeric result.

## Effective address: reused directly from AND's own R0144 finding

`read_address_register(cpu, reg_src_an)` reused unchanged, reads the
32-bit value at the address held in the source address register. ONE
fallible Memory operation (no extension word at this mechanism,
confirmed by direct inspection of AND's own `handle_and_l_ai_dn`).

## CCR

OR.L Dn,Dn's own R0016 formula reused unchanged (N/Z from result, V/C
unconditionally cleared, X never touched — OR is a logical, not
arithmetic, instruction, sharing AND's own defining CCR shape).

## A7 aliasing: NOT APPLICABLE

At Address Register Indirect (no auto-modify side effect at this
mechanism, reused from MOVE's own R0027/ADD's own R0059/SUB's own
R0087/CMP's own R0124/AND's own R0144 finding). A7 remains applicable
at the SOURCE role (the base address itself CAN alias usp/ssp), tested
explicitly.

## PC advancement

`pc += 2` (no extension word).

## No adjacency hazard

Confirmed against `OR.L Dn,Dn` (R0016, mode 000) and DIVU.W's own
opmode-011 shape (`0x80C0`) — the identical non-collision proof
AND's own R0144 established for AND's own equivalent row.

## No new ADR

Reasoned fresh against Manifest Sec 7.5. ADR-0005 is unaffected — the
same `am_memory_read32`/`read_address_register` primitives, reused
unchanged from ADD's own R0059/SUB's own R0087/CMP's own R0124/AND's
own R0144 Address Register Indirect finding. ADR-0007 is unaffected —
one more row, decoded exactly like every other row.

## What remains deferred

`OR.L Dn,(An)` (write-direction mirror); `OR.B/W (An),Dn` (byte/word
wave); every other OR addressing-mode mechanism; EOR's own `<ea>`
support; every other non-MOVE/non-ADD/non-SUB/non-CMP/non-AND
instruction family's own addressing-mode support; JMP, JSR.
