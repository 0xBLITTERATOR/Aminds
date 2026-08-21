# Technical Specification — EOR.L Dn,-(An) Semantics
Release: R0215_CPU_Eor_Predecrement

## Objective
Derive `EOR.L Dn,-(An)`'s encoding as EOR's own THIRD addressing-mode
mechanism — Predecrement — its own only direction, mirroring AND's own
R0152/OR's own R0186 write-direction establishment pattern.

## Encoding

```
EOR.L Dn,-(An): 1011 DDD 110 100 AAA
```

`AM_CPU_OPCODE_EOR_L_DN_PD_MATCH = 0xB1A0`, from EOR.L Dn,(An)'s own
R0211 `MATCH = 0xB190` via the `+0x10` ea-mode step (`010` → `100`)
AND's own R0145→R0149 (`0xC190` → `0xC1A0`) and OR's own R0178→R0186
(`0x8190` → `0x81A0`) each used at this identical mechanism —
re-derived fresh from EOR's own actual `0xB190` base value.
`AM_CPU_OPCODE_EOR_L_DN_PD_MASK = 0xF1F8`, unchanged shape.

## No new structural finding

This Release combines two already-proven idioms: R0211's own
read-modify-write-at-`<ea>` shape, and AND's/OR's own
decrement-before-access ordering at Predecrement. Confirmed by direct
inspection of AND's own `handle_and_l_dn_pd`:

```c
new_address = read_address_register(cpu, reg_dst_an) - 4u;
status = am_memory_read32(memory, new_address, &dst);
if (status != AM_OK) { return status; }
result = src & dst;
status = am_memory_write32(memory, new_address, result);
if (status != AM_OK) { return status; }
write_address_register(cpu, reg_dst_an, new_address);
```

EOR's own handler is identical in structure, with `result = dst ^ src`
in place of `result = src & dst`.

## Execution

```
new_address = An - 4                          (no fallible operation - register read + arithmetic)
dst = Memory32[new_address]                    (fallible operation #1)
result = dst ^ Dn
Memory32[new_address] = result                 (fallible operation #2, SAME address)
An = new_address                               (only after a successful write)
N/Z set from result; V/C unconditionally cleared; X NEVER touched
pc += 2
```

Dn (the SOURCE) is never written. If either the read or the write
fails, `An` remains completely untouched — the ORIGINAL (pre-decrement)
address is never read from or written to at all.

## CCR

Identical formula to R0211's own Dn,(An) finding (N/Z data-dependent,
V/C unconditionally cleared, X never touched) — unchanged by the
addition of the auto-decrement side effect.

## A7 aliasing and the stack-alignment exception

A7, when used as the destination's own address register, correctly
aliases to usp/ssp per privilege mode, and the alias itself is
decremented by 4 BEFORE the access — confirmed in both modes. The A7
stack-alignment `-2` exception (real MC68000 hardware always
decrements A7 by at least 2, even for byte-size operands, to keep the
stack pointer word-aligned) is NOT APPLICABLE at `.L` size — `.L`'s
own natural decrement of 4 is already even. It becomes observable only
at EOR's own future byte-size Predecrement wave.

## No adjacency hazard: EOR's own established hazards, re-checked at
this mechanism, plus a new sibling check

CMPA.L lives at opmode `111`, a different opmode value entirely.
CMPM.L lives within this SAME opmode (`110`) but requires ea-mode =
`001` (An direct, a fixed marker pattern reserved by CMPM
specifically) — this Release's own fixed ea-mode `100` excludes it
structurally, distinct from mode `001`. EOR.L Dn,Dn (R0017, mode
`000`), EOR.L Dn,(An) (R0211, ea-mode `010`), and EOR.L Dn,(An)+
(R0213, ea-mode `011`) are all distinct mode values from this
Release's own `100`. All five regression constants already existed in
`test_cpu_eor.c` from prior work and are reused directly.

## No new ADR

Reasoned fresh against Manifest Sec 7.5. ADR-0005/ADR-0007 unaffected
— one more row, decoded exactly like every other row; combining two
already-proven idioms is a data-flow-level reuse, not a new subsystem
relationship.

## What remains deferred

`EOR.B/W Dn,-(An)` (byte/word wave, including the A7 stack-alignment
exception, which becomes observable there for the first time in EOR's
own Predecrement history). Every other EOR addressing-mode mechanism
(Displacement, Indexed, Absolute Short, Absolute Long). Immediate-to-
`<ea>` and PC-relative forms — permanently out of scope for EOR.
