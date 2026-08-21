# Technical Specification — EOR.B/W Dn,(An)+ Semantics
Release: R0214_CPU_Eor_Postincrement_Byte_Word

## Objective
Derive `EOR.B Dn,(An)+`'s and `EOR.W Dn,(An)+`'s encoding as the
byte/word wave completing EOR's own SECOND addressing-mode mechanism —
Postincrement — opened at R0213's own `.L` form.

## Encoding

```
EOR.B Dn,(An)+: 1011 DDD 100 011 AAA
EOR.W Dn,(An)+: 1011 DDD 101 011 AAA
```

`AM_CPU_OPCODE_EOR_B_DN_PI_MATCH = 0xB118`,
`AM_CPU_OPCODE_EOR_W_DN_PI_MATCH = 0xB158`, both derived from R0212's
own `EOR_B_DN_AI_MATCH = 0xB110`/`EOR_W_DN_AI_MATCH = 0xB150` via the
same `+0x08` ea-mode step (`010` → `011`) R0213 used at `.L`
(`0xB190` → `0xB198`) — re-derived fresh from EOR's own actual base
values. `AM_CPU_OPCODE_EOR_B_DN_PI_MASK`/`AM_CPU_OPCODE_EOR_W_DN_PI_MASK`
are both `0xF1F8`, unchanged shape.

## Two proven idioms combined, not a new one

This Release introduces no new structural shape. It combines:

1. R0213's own read-modify-write-then-increment shape.
2. AND's/OR's own narrow-width write-direction idiom, including the
   `postincrement_byte_amount` A7 stack-alignment exception at byte
   size.

## Execution

```
address = An                                          (no fallible operation)
dst = Memory8[address] / Memory16[address]             (fallible operation #1, PRE-increment)
src = Dn & 0xFF / Dn & 0xFFFF
result = dst ^ src
Memory8[address] = result / Memory16[address] = result (fallible operation #2, SAME address)
An = address + postincrement_byte_amount(An) [byte]    (only after a successful write)
   / An = address + 2 [word]
N/Z set from the narrow result; V/C unconditionally cleared; X NEVER touched
pc += 2
```

## A7 stack-alignment exception: observable for the first time

`postincrement_byte_amount(reg)` returns 2 when `reg == 7` (A7), 1
otherwise — reused unchanged from MOVE's own R0033 introduction of
this helper. This is the FIRST EOR Release where the exception has any
observable effect: R0213's own `.L` size increments by 4 (already
even) and this Release's own `.W` size increments by 2 (already even),
so only `.B`'s own natural `+1` ever needs correcting to `+2`.
Confirmed in both privilege modes (usp in user mode via the byte
direction, ssp in supervisor mode via both directions per this
project's own established split-testing practice).

## CCR

Identical formula to R0018's own Dn,Dn finding at each size (N/Z
data-dependent on the narrow result, V/C unconditionally cleared, X
never touched) — unchanged by the addition of the auto-increment side
effect, same as R0213's own finding.

## No adjacency hazard: EOR's own established hazards, re-checked at
each new size

CMPA.L lives at opmode `111`, a different opmode value entirely (one
check, reused across both new sizes). CMPM.B/CMPM.W live within this
Release's own new opmodes (`100`/`101`) but require ea-mode = `001`
(An direct, CMPM's own fixed marker), structurally excluded by this
Release's own fixed ea-mode `011`. EOR.L Dn,(An)+ (R0213, opmode
`110`), EOR.B/W Dn,(An) (R0212, ea-mode `010`), and EOR.B/W Dn,Dn
(R0018, mode `000`) are all distinct mode/opmode values from this
Release's own `100`/`101`/ea-mode-`011` combination. All regression
constants already existed in `test_cpu_eor.c` from prior work and are
reused directly.

## No new ADR

Reasoned fresh against Manifest Sec 7.5. ADR-0005/ADR-0007 unaffected
— two more rows, decoded exactly like every other row; combining two
already-proven idioms is a data-flow-level reuse, not a new subsystem
relationship.

## What remains deferred

Every other EOR addressing-mode mechanism (Predecrement, Displacement,
Indexed, Absolute Short, Absolute Long). Immediate-to-`<ea>` and
PC-relative forms — permanently out of scope for EOR.
