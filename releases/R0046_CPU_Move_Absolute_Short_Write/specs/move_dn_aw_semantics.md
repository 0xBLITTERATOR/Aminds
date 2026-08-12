# Technical Specification — MOVE.L Dn,(xxx).W Semantics
Release: R0046_CPU_Move_Absolute_Short_Write

## Objective
Derive `MOVE.L Dn,(xxx).W`'s encoding as the reverse direction of
R0045's own `MOVE.L (xxx).W,Dn` - completing the `.L`-size read/write
pair for Absolute Short addressing, mirroring
R0025->R0026/R0029->R0030/R0033->R0034/R0037->R0038/R0041->R0042's own
exact "first vs mirror" pattern.

## Encoding

```
MOVE.L Dn,(xxx).W: 0010 000 111 000 SSS
```
followed by a single 16-bit extension word holding the signed absolute
address (identical to R0045's own extension word).

## A third distinct MASK shape

R0045 already established the project's second MASK shape (`0xF1FF`,
fixing a sub-mode selector where every prior row wildcarded a
register). This Release introduces a THIRD: the destination (Absolute
Short) contributes NO wildcarded bits at all - both its own "register"
field (bits 11-9, normally the destination register in every prior
write-direction row) AND its own mode field (bits 8-6) are entirely
FIXED, since there is no An/Dn number to vary for an absolute address.
Only the SOURCE register (bits 2-0, Dn) varies.

`AM_CPU_OPCODE_MOVE_L_DN_AW_MASK = 0xFFF8` - the widest fixed mask in
the project so far, wildcarding only 3 bits total instead of the usual
6. `AM_CPU_OPCODE_MOVE_L_DN_AW_MATCH = 0x21C0`.

Verified TWO independent ways:

1. **Direct bit construction**: size=10 (long), destination
   "register"/sub-mode field=000 (fixed), destination mode=111
   (fixed), source mode=000 (Dn direct, fixed), source register=000
   (baseline/wildcarded) - `0010 0001 1100 0000 = 0x21C0`.
2. **Reused from R0045's own Gate 0 research**: this exact value was
   already independently decoded as a byproduct of R0045's own
   ground-truth cross-check (Musashi's own explicitly-named
   `move 32 aw d` row) - reused here per the "reuse findings, but
   re-verify before trusting" discipline, re-confirmed against the bit
   layout fresh rather than blindly copied.

## No `read_address_register` call at all, on EITHER side

The effective address computation is byte-for-byte identical to
R0045's own: sign-extend(16-bit extension word) to 32 bits, with no
register read of any kind. This is the first write-direction handler
in the project with zero register reads for its own address
computation.

## Sign-extension: re-verified on the write side

The same real MC68000 hardware fact R0045 established (an extension
word with its own top bit set sign-extends to a HIGH 32-bit address)
is re-verified here via the same directed-failure idiom, rather than
assumed to "still hold" on the write side without a fresh check.

## PC advancement

`pc += 4`, identical to R0045.

## A7 aliasing: not applicable, by construction

Same reasoning as R0045 - no register operand contributes to the
address at all, on either side of this instruction.

## Two sequential fallible Memory operations, second now a WRITE

Reapplies R0038's own established shape: the extension-word read (at
`pc+2`) and the effective-address WRITE (`am_memory_write32`) are each
independently fallible. On either failure, `cpu` AND `memory` are both
left completely unmodified.

## Non-collision with FIVE prior write-direction sibling rows

Destination-mode-111/register-000 is distinct from mode-010 (R0026),
mode-011 (R0030), mode-100 (R0034), mode-101 (R0038), and mode-110
(R0042) - the project's first five-sibling non-collision proof on the
WRITE side (R0045 established the first one on the read side).

## CCR effects

Identical shape to `MOVE.L Dn,(An)` (R0026): N/Z data-dependent from
the moved value, V/C unconditionally cleared, X unaffected.

## No new ADR

Reasoned fresh against Manifest Sec 7.5, the same argument R0045
already established for the new-MASK-shape question applies
identically here: a new numeric MASK value is a new instance of
ADR-0007's own existing parameter space (opcode-to-handler selection
mechanics), not a new dispatch mechanism.

## What remains deferred

`MOVE.B/W (xxx).W,Dn`/`Dn,(xxx).W` (the byte/word waves, both
directions); Absolute Long; PC-relative displacement and indexed
forms; immediate addressing; JMP, JSR.
