# Technical Specification — Move CCR Semantics
Release: R0284_CPU_Move_Ccr

## Objective

Define the exact behavior of `MOVE <ea>,CCR`, per Manifest Sec 4.3.1
(Motorola MC68000 Family Programmer's Reference Manual as Authorized
Technical Ground Truth).

## Encoding

Base opcode `0100 0100 11 mmmrrr` = `0x44C0`, mode (bits 5-3) and
register (bits 2-0) embedded directly in the low 6 bits. No free
destination-register field exists (CCR is fixed).

```
MOVE Dn,CCR:        MASK 0xFFF8, MATCH 0x44C0
MOVE An,CCR:        MASK 0xFFF8, MATCH 0x44C8
MOVE (An),CCR:      MASK 0xFFF8, MATCH 0x44D0
MOVE (An)+,CCR:     MASK 0xFFF8, MATCH 0x44D8
MOVE -(An),CCR:     MASK 0xFFF8, MATCH 0x44E0
MOVE (d16,An),CCR:  MASK 0xFFF8, MATCH 0x44E8
MOVE (d8,An,Xn),CCR:MASK 0xFFF8, MATCH 0x44F0
MOVE (xxx).W,CCR:   MASK 0xFFFF, MATCH 0x44F8
MOVE (xxx).L,CCR:   MASK 0xFFFF, MATCH 0x44F9
MOVE (d16,PC),CCR:  MASK 0xFFFF, MATCH 0x44FA
MOVE (d8,PC,Xn),CCR:MASK 0xFFFF, MATCH 0x44FB
MOVE #imm,CCR:      MASK 0xFFFF, MATCH 0x44FC
```

Each value derived as `0x44C0` plus the identical per-mode offset
ladder MOVEA's own R0261 doc comment already established, cross-
checked bit-for-bit against MOVEA_W's own already-frozen AW/AL/PCDI/
PCIX/IMM `MATCH` values (`0x3078`/`0x3079`/`0x307A`/`0x307B`/
`0x307C`) before any new constant was written.

## Semantics

The source operand is a WORD read (matching MOVEA.W's own read
width), but only the LOW BYTE is used. The read value REPLACES CCR
directly:

```c
cpu->sr = (cpu->sr & 0xFF00u) | (value & 0x00FFu);
```

This is a straight load, NOT a bitwise combine — distinct from
ANDI's/ORI's/EORI's own R0268 combine-with-current-CCR shape. The
upper (system) byte of `cpu->sr` is always preserved exactly, the
same two-sided partial-width idiom the CCR-immediate forms already
established.

## Handler derivation

Each of the twelve handlers is a direct copy-adaptation of its own
same-suffixed `handle_movea_w_*` counterpart (R0261): identical
addressing-mode decode and extension-word/PC-advancement shape. Two
changes only:

1. The "decode `reg_dst = (opcode >> 9) & 0x07`, then
   `write_address_register(cpu, reg_dst, ...)`" destination step is
   replaced by the fixed low-byte-into-`sr` write above — there is no
   `reg_dst` to decode at all, since the destination is fixed.
2. The sign-extension step (`(uint32_t)(int32_t)(int16_t)value`) is
   removed — CCR has no sign, only the low byte is ever used.

Every other step (source register/address decode, extension-word
reads, PC advancement per form) is copied unchanged from the MOVEA_W
template.

## Non-goal: `MOVE <ea>,SR`, `MOVE SR,<ea>`

Neither of the other two remaining MOVE-SR/CCR forms is addressed by
this Release. See the Release Document, Section 15 ("Next Release").
