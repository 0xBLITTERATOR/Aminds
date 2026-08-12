# Technical Specification — MOVE.L Dn,(xxx).L Semantics
Release: R0050_CPU_Move_Absolute_Long_Write

## Objective
Derive `MOVE.L Dn,(xxx).L`'s encoding as the reverse direction of
R0049's own `MOVE.L (xxx).L,Dn` — completing the `.L`-size read/write
pair for Absolute Long addressing, mirroring
R0025->R0026/.../R0045->R0046's own exact "first vs mirror" pattern.

## Encoding

```
MOVE.L Dn,(xxx).L: 0010 001 111 000 SSS
```
followed by TWO 16-bit extension words holding the full 32-bit
absolute address (identical to R0049's own extension words).

## Same MASK shape as R0046, only the sub-mode field differs

`AM_CPU_OPCODE_MOVE_L_DN_AL_MASK = 0xFFF8` (identical to R0046's own
shape — both destination fields entirely fixed, only the source
register wildcarded). `AM_CPU_OPCODE_MOVE_L_DN_AL_MATCH = 0x23C0`
(R0046's own `0x21C0` with the destination sub-mode field changed from
`000` to `001`, the Absolute Long selector).

Verified TWO independent ways:

1. **Direct bit construction**: size=10 (long), destination
   "register"/sub-mode field=001 (fixed), destination mode=111
   (fixed), source mode=000 (Dn direct, fixed), source register=000
   (baseline/wildcarded) — `0010 0011 1100 0000 = 0x23C0`.
2. **Reused from R0049's own Gate 0 research**: this exact value was
   already independently decoded as a byproduct of R0049's own
   ground-truth cross-check (Musashi's own explicitly-named
   `move 32 al d` row) — reused here per the "reuse findings, but
   re-verify before trusting" discipline, re-confirmed against the bit
   layout fresh rather than blindly copied.

## No `read_address_register`/`write_address_register` call at all,
on EITHER side

The write-address computation is byte-for-byte identical to R0049's
own: a single `am_memory_read32` call at `pc+2`, with no register read
of any kind.

## No sign-extension: re-verified on the write side

The same real MC68000 hardware fact R0049 established (the 32-bit
value is used directly, with no sign-extension) is re-verified here
via a positive confirmation test on the write side, rather than
assumed to "still hold" without a fresh check.

## PC advancement

`pc += 6`, identical to R0049.

## A7 aliasing: not applicable, by construction

Same reasoning as R0049 — no register operand contributes to the
address at all, on either side of this instruction.

## Two sequential fallible Memory operations, second now a WRITE

Reapplies R0038's/R0046's own established shape: the address-word
read (at `pc+2`, four bytes) and the effective-address WRITE
(`am_memory_write32`) are each independently fallible. On EITHER
failure, `cpu` AND `memory` are both left completely unmodified.

## Non-collision with SIX prior write-direction sibling rows

Destination-mode-111/register-001 is distinct from mode-010 (R0026),
mode-011 (R0030), mode-100 (R0034), mode-101 (R0038), mode-110
(R0042), AND mode-111/register-000 (R0046, Absolute Short's own write
row — now a real implemented sibling) — the project's first
six-sibling non-collision proof on the WRITE side.

## CCR effects

Identical shape to `MOVE.L Dn,(An)` (R0026): N/Z data-dependent from
the moved value, V/C unconditionally cleared, X unaffected.

## No new ADR

Reasoned fresh against Manifest Sec 7.5, the same argument R0049
already established applies identically here.

## What remains open for MOVE's own addressing-mode coverage

With this Release, Absolute Long addressing is complete at `.L` size,
both directions. What remains: Absolute Long's own byte/word waves
(both directions); PC-relative displacement and indexed forms;
immediate addressing; JMP, JSR.
