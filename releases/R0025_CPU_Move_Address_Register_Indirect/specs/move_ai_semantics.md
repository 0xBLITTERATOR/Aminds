# Technical Specification — MOVE.L (An),Dn Semantics
Release: R0025_CPU_Move_Address_Register_Indirect

## Objective
Derive MOVE.L (An),Dn's encoding precisely, resolve the A7-aliasing
correctness risk, and confirm effective-address resolution fits
ADR-0005's existing boundary, per Manifest Sec 4.2.

## Encoding

MOVE's own general field layout, already documented precisely in
`am_cpu.h`'s own MOVE.L Dn,Dn comment (R0008): `dest register` (bits
11-9), `dest mode` (bits 8-6), `source mode` (bits 5-3), `source
register` (bits 2-0), with the size nibble (bits 15-12) idiosyncratic
to MOVE (`01`=byte, `11`=word, `10`=long).

```
MOVE.L (An),Dn: 0010 DDD 000 010 AAA
```

Ground-truth-verified via the Musashi 68000 core's own opcode table:
`move 8 ai d 0001...010000...` (byte-size row; the `010` source-mode
value and its position relative to the fixed `000` destination-mode
value cross-checked directly). Independently confirmed against a
well-known concrete opcode, `MOVE.L #imm,D0 = 0x203C`: decoding it
under this exact same field layout gives dest_reg=`000`,
dest_mode=`000`, src_mode=`111` (the immediate marker), src_reg=`100`
- which reassembles to `0x203C` precisely, the same value long
established in 68000 disassembly convention.

`AM_CPU_OPCODE_MOVE_L_AI_DN_MASK = 0xF1F8`,
`AM_CPU_OPCODE_MOVE_L_AI_DN_MATCH = 0x2010`. Verified: `MOVE.L
(A0),D1 = 0x2210` (`& 0xF1F8 == 0x2010`).

## No adjacency hazard

MOVE's own destination-mode-`001` (MOVEA) exclusion, established in
R0008, is unaffected here - this Release's own match only changes the
SOURCE mode field; the destination mode remains fixed at `000`
exactly as before, so the same structural argument applies without
re-derivation. The genuinely new adjacency fact this Release
introduces is a DIFFERENT one: source mode `001` (Address Register
Direct - "MOVE.L An,Dn", a distinct, still-unimplemented addressing
mode) must not be misdecoded as source mode `010` (this Release's own
Address Register Indirect). `OPCODE_MOVE_L_AN_DIRECT_SHAPE` proves
this via a dedicated regression test.

## The A7-aliasing correctness risk

`cpu->a[]` holds only seven entries (A0-A6) - A7 is not a physical
array slot (see `am_cpu_get_a7`/`am_cpu_set_a7`, R0022). This is the
FIRST instruction whose own opcode field (bits 2-0, the source
register) can select A7 for use as an address in a Memory read. A
naive `cpu->a[reg]` read, with `reg` taken directly from the opcode's
own wildcarded 3-bit field, would be an **out-of-bounds array access**
when `reg == 7` - undefined behavior in C, not merely a semantic bug.

`read_address_register(cpu, reg)` resolves this: if `reg == 7`, it
calls `am_cpu_get_a7` (correctly returning `usp` or `ssp` depending on
the Supervisor bit); otherwise it indexes `cpu->a[reg]` directly. This
helper is deliberately factored out now, ahead of being strictly
required by only one instruction, because EVERY future addressing
mode using an An register field (postincrement, predecrement,
displacement, indexed) will need the exact same resolution - this is
not speculative surface (Manifest Sec 4.6), it is the concrete first
instance of an already-certain future need, the same category
`am_cpu_get_a7`/`am_cpu_set_a7` themselves were when R0004's own
comment deferred them.

`test_move_l_ai_uses_usp_for_a7_in_user_mode` and
`test_move_l_ai_uses_ssp_for_a7_in_supervisor_mode` both verify this
directly - not merely trusting that `am_cpu_get_a7`'s own R0022 tests
already cover the fact, since THIS Release is what actually exercises
it through a real opcode's own decoded register field for the first
time.

## Effective-address resolution fits ADR-0005's existing boundary

The Memory read this Release performs (`am_memory_read32`, called
from `handle_move_l_ai_dn`) is architecturally identical to R0020's
BRA and R0022's BSR/RTS: CPU calling Memory's own public accessor
directly, still the only actor accessing Memory, still no arbitration
need. No new ADR - this Release's own novelty is entirely in
instruction semantics (an addressing mode fetches from a *computed*
address rather than a *literal* one) and in the new
`read_address_register` helper's own correctness, not in any
subsystem boundary.

## The address register is never modified

Plain Address Register Indirect addressing has no side effect on the
register it reads - `A0` (or whichever An is used) is byte-identical
before and after. This is explicitly worth stating and testing (
`test_move_l_ai_leaves_address_register_unchanged`) because it is the
single fact that DISTINGUISHES plain indirect addressing from its own
future siblings: postincrement addressing (`(An)+`) increments the
register AFTER the access; predecrement (`-(An)`) decrements it
BEFORE. Getting this release's own "no side effect" fact exactly right
now makes the contrast with those future Releases unambiguous.

## CCR effects

Identical shape to MOVE.L Dn,Dn (R0008): `N`/`Z` data-dependent from
the fetched value, `V`/`C` unconditionally cleared, `X` unaffected.
The value's own origin changed (Memory instead of a register); the
flag-setting rule itself did not.

## What remains deferred

MOVE.B/W (An),Dn (this mnemonic's own byte/word second wave);
MOVE.L Dn,(An) (the reverse, memory-write direction - a distinct new
mechanism); MOVE.L An,Dn (Address Register Direct as source);
postincrement, predecrement, displacement, indexed, absolute, and
PC-relative addressing modes; JMP, JSR; odd-address checking.
