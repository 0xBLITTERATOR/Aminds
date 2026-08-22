# Technical Specification — Move SR Semantics
Release: R0285_CPU_Move_Sr

## Objective

Define the exact behavior of `MOVE <ea>,SR`, per Manifest Sec 4.3.1
(Motorola MC68000 Family Programmer's Reference Manual as Authorized
Technical Ground Truth).

## Encoding

Base opcode `0100 0110 11 mmmrrr` = `0x46C0`, mode (bits 5-3) and
register (bits 2-0) embedded directly in the low 6 bits — identical
structure to `MOVE <ea>,CCR`'s own `0x44C0` base, differing only in
bit 9 (`0x0200`).

```
MOVE Dn,SR:        MASK 0xFFF8, MATCH 0x46C0
MOVE An,SR:        MASK 0xFFF8, MATCH 0x46C8
MOVE (An),SR:      MASK 0xFFF8, MATCH 0x46D0
MOVE (An)+,SR:     MASK 0xFFF8, MATCH 0x46D8
MOVE -(An),SR:     MASK 0xFFF8, MATCH 0x46E0
MOVE (d16,An),SR:  MASK 0xFFF8, MATCH 0x46E8
MOVE (d8,An,Xn),SR:MASK 0xFFF8, MATCH 0x46F0
MOVE (xxx).W,SR:   MASK 0xFFFF, MATCH 0x46F8
MOVE (xxx).L,SR:   MASK 0xFFFF, MATCH 0x46F9
MOVE (d16,PC),SR:  MASK 0xFFFF, MATCH 0x46FA
MOVE (d8,PC,Xn),SR:MASK 0xFFFF, MATCH 0x46FB
MOVE #imm,SR:      MASK 0xFFFF, MATCH 0x46FC
```

Independently corroborated by this codebase's own already-frozen
CLR/NOT doc comment (R0264), which explicitly names `0x46C0`-`0x46FF`
as "real hardware's own MOVE-to-SR/reserved territory," structurally
excluded from CLR's/NOT's own long-size opcode range — confirmed via
grep to be a historical note, not an actual prior opcode use.

## Privilege

Privileged on real MC68000 hardware — confirmed both by the Motorola
manual and by this codebase's own already-frozen R0281 doc comment,
whose own complete eight-instruction privileged list includes "MOVE
to SR."

## `handle_move_sr_*`

Each handler:

1. Calls `enforce_supervisor_or_raise_privilege_violation(cpu, memory,
   &status)` as the literal FIRST statement. If nonzero, returns
   `status` immediately — the source `<ea>` is never decoded or read.
2. Reads a WORD from the source `<ea>` (same read width and
   addressing-mode decode as `MOVE <ea>,CCR`'s own R0284 template).
3. `cpu->sr = value` — the FULL 16-bit word REPLACES `sr` directly, no
   masking of any kind (unlike CCR's own low-byte-only write).
4. Advances `pc` by the same per-form amount as `MOVE <ea>,CCR`
   (opcode word alone for register/AI/PI/PD forms; +2 more for a
   16-bit extension word; +4 more for a 32-bit absolute address).

## The one genuine semantic difference from MOVE <ea>,CCR (R0284)

Because the full `sr` is the destination, Trace, Supervisor, and the
interrupt priority mask are all live operands — not preserved-verbatim
the way CCR's own upper byte is. In particular, a source value with
bit 13 (`AM_CPU_SR_SUPERVISOR`) clear genuinely demotes the CPU to
User mode as part of this single instruction's own effect — the same
self-demotion consequence `ANDI #imm,SR` (R0282) already demonstrated.
The handler does not special-case or reject this: it simply writes
all 16 bits, confirmed directly by
`test_move_sr_ai_can_demote_itself_out_of_supervisor_mode`.

## Handler derivation

Each of the twelve handlers is a direct copy-adaptation of its own
same-suffixed `handle_move_ccr_*` counterpart (R0284): identical
addressing-mode decode and extension-word/PC-advancement shape, with
the privilege check prepended and the low-byte-into-`sr` write
replaced by a full-word replace.

## Non-goal: `MOVE SR,<ea>`

The third and final remaining MOVE-SR/CCR form is not addressed by
this Release. See the Release Document, Section 15 ("Next Release").
