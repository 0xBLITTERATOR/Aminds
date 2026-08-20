# Technical Specification — EOR.L Dn,(An)+ Semantics
Release: R0213_CPU_Eor_Postincrement

## Objective
Derive `EOR.L Dn,(An)+`'s encoding as EOR's own SECOND addressing-mode
mechanism — Postincrement — its own only direction, mirroring AND's
own R0149/OR's own R0182 write-direction establishment pattern.

## Encoding

```
EOR.L Dn,(An)+: 1011 DDD 110 011 AAA
```

`AM_CPU_OPCODE_EOR_L_DN_PI_MATCH = 0xB198`, from EOR.L Dn,(An)'s own
R0211 `MATCH = 0xB190` via the `+0x08` ea-mode step (`010` → `011`)
AND's own R0145→R0149 (`0xC190` → `0xC198`) and OR's own R0178→R0182
(`0x8190` → `0x8198`) each used at this identical mechanism —
re-derived fresh from EOR's own actual `0xB190` base value, not
assumed from AND's/OR's own numeric result. `AM_CPU_OPCODE_EOR_L_DN_PI_MASK
= 0xF1F8`, unchanged shape (wildcards the DDD source-register field,
bits 11-9, and the `<ea>`'s own register field, bits 2-0, keeping the
ea-mode field, bits 5-3, fixed at `011`).

## No new structural finding

This Release combines two already-proven idioms, exactly as
anticipated at R0211's own Gate 0: R0211's own read-modify-write-at-
`<ea>` shape, and AND's/OR's own read-modify-write-then-increment
ordering at Postincrement. Confirmed by direct inspection of AND's own
`handle_and_l_dn_pi`:

```c
address = read_address_register(cpu, reg_dst_an);
status = am_memory_read32(memory, address, &dst);
if (status != AM_OK) { return status; }
result = src & dst;
status = am_memory_write32(memory, address, result);
if (status != AM_OK) { return status; }
write_address_register(cpu, reg_dst_an, address + 4u);
```

EOR's own handler is identical in structure, with `result = dst ^ src`
in place of `result = src & dst`.

## Execution

```
address = An                                  (no fallible operation - register read)
dst = Memory32[address]                        (fallible operation #1, PRE-increment address)
result = dst ^ Dn
Memory32[address] = result                     (fallible operation #2, SAME address)
An = address + 4                               (only after a successful write)
N/Z set from result; V/C unconditionally cleared; X NEVER touched
pc += 2
```

Dn (the SOURCE) is never written. If either the read or the write
fails, `An` remains completely untouched — the increment is strictly
conditioned on write success, not merely attempted unconditionally.

## CCR

Identical formula to R0211's own Dn,(An) finding (N/Z data-dependent,
V/C unconditionally cleared, X never touched) — unchanged by the
addition of the auto-increment side effect.

## A7 aliasing and the stack-alignment exception

A7, when used as the destination's own address register, correctly
aliases to usp/ssp per privilege mode, and the alias itself is
incremented by 4 after a successful write — confirmed in both modes.
The A7 stack-alignment `+2` exception (real MC68000 hardware always
increments/decrements A7 by at least 2, even for byte-size operands,
to keep the stack pointer word-aligned) is NOT APPLICABLE at `.L` size
— `.L`'s own natural increment of 4 is already even, so the exception
has no observable effect here. It becomes observable only at EOR's own
future byte-size Postincrement wave.

## No adjacency hazard: EOR's own established hazards, re-checked at
this mechanism

CMPA.L lives at opmode `111`, a different opmode value entirely.
CMPM.L lives within this SAME opmode (`110`) but requires ea-mode =
`001` (An direct, a fixed marker pattern reserved by CMPM
specifically) — this Release's own fixed ea-mode `011` excludes it
structurally, distinct from mode `001`. EOR.L Dn,Dn (R0017, mode
`000`) and EOR.L Dn,(An) (R0211, ea-mode `010`) are both distinct mode
values from this Release's own `011`. All four regression constants
already existed in `test_cpu_eor.c` from R0017's/R0211's own work and
are reused directly.

## No new ADR

Reasoned fresh against Manifest Sec 7.5. ADR-0005/ADR-0007 unaffected
— one more row, decoded exactly like every other row; combining two
already-proven idioms is a data-flow-level reuse, not a new subsystem
relationship.

## What remains deferred

`EOR.B/W Dn,(An)+` (byte/word wave, including the A7 stack-alignment
exception, which becomes observable there for the first time in EOR's
own history). Every other EOR addressing-mode mechanism (Predecrement,
Displacement, Indexed, Absolute Short, Absolute Long). Immediate-to-
`<ea>` and PC-relative forms — permanently out of scope for EOR.
