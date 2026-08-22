# Technical Specification — Move SR Destination Semantics
Release: R0286_CPU_Move_Sr_Destination

## Objective

Define the exact behavior of `MOVE SR,<ea>`, per Manifest Sec 4.3.1
(Motorola MC68000 Family Programmer's Reference Manual as Authorized
Technical Ground Truth).

## Encoding: the fourth slot of a four-instruction family

Base opcode `0100 0000 11 mmmrrr` = `0x40C0`. This codebase's own
already-frozen CLR/NOT doc comment (R0264) establishes the real
Motorola opmode row (`0100 00oo SSmmmrrr`) this opcode belongs to:
`NEGX=0x40` (never implemented), `CLR=0x42`, `NEG=0x44` (repurposed
by `MOVE <ea>,CCR`, R0284), `NOT=0x46` (repurposed by `MOVE <ea>,SR`,
R0285). R0284 confirmed the `0x44` `SS=11` slot; R0285 confirmed the
`0x46` slot. By the identical pattern, NEGX's own `SS=11` slot
(`0x40C0`-`0x40FF`) is `MOVE SR,<ea>`.

```
MOVE SR,Dn:        MASK 0xFFF8, MATCH 0x40C0
MOVE SR,(An):      MASK 0xFFF8, MATCH 0x40D0
MOVE SR,(An)+:     MASK 0xFFF8, MATCH 0x40D8
MOVE SR,-(An):     MASK 0xFFF8, MATCH 0x40E0
MOVE SR,(d16,An):  MASK 0xFFF8, MATCH 0x40E8
MOVE SR,(d8,An,Xn):MASK 0xFFF8, MATCH 0x40F0
MOVE SR,(xxx).W:   MASK 0xFFFF, MATCH 0x40F8
MOVE SR,(xxx).L:   MASK 0xFFFF, MATCH 0x40F9
```

## Destination set: 8 forms, matching CLR's own established set

Unlike the read-only source forms `MOVE <ea>,CCR`/`MOVE <ea>,SR`
(twelve addressing modes), `MOVE SR,<ea>` WRITES to `<ea>`, so only
the data-alterable set is legal: Dn plus the seven memory forms. An-
direct is excluded (An can never be a data destination for a plain
data-alterable `<ea>` field — this is not a MOVEA-shaped opcode);
immediate and PC-relative are trivially excluded (never legal write
destinations for any instruction).

## Privilege: unprivileged on the base MC68000

Confirmed absent from `enforce_supervisor_or_raise_privilege_
violation`'s own complete eight-instruction privileged list (R0281).
This form only becomes privileged starting with the MC68010 — out of
scope for this project's own base-MC68000 target. No privilege check
in any handler.

## `handle_move_sr_dest_*`

Each handler:

1. (Dn only) Reads `cpu->d[reg]`, replaces only the low 16 bits with
   `cpu->sr`, preserving the upper 16 bits exactly — the two-sided
   partial-width idiom ADD.B/W Dn,Dn (R0013) already established.
2. (Memory forms) Writes `cpu->sr` directly to the destination
   address via a single `am_memory_write16` call — no read of any
   kind at the destination beforehand.
3. Advances `pc` by the same per-form amount CLR's own destination
   forms use (opcode word alone for Dn/AI/PI/PD; +2 more for a 16-bit
   extension word; +4 more for a 32-bit absolute address).

No CCR effect of any kind — the Motorola manual documents "Condition
Codes: Not affected." `cpu->sr` itself is never modified (this
instruction only READS `sr`).

## The discarded-read-before-write question, resolved

R0283's own Gate 0 explicitly flagged and declined to resolve whether
`MOVE SR,<ea>`'s memory destinations share CLR's own documented
discarded-read-before-write bus quirk. Resolved here: NO.

CLR's own quirk (see `AM_CPU_OPCODE_CLR_B_AI_MASK`'s own doc comment
in `am_cpu.h`) arises because CLR shares its own read-modify-write
microcode pathway with NEGX/NEG/NOT — all three of which functionally
NEED to read the destination to compute their own result (NEGX/NEG
negate the current value; NOT complements it); CLR alone discards the
read because its own result happens to be a data-independent
constant (zero), riding along on a pathway built for the other three.

`MOVE SR,<ea>` occupies the SAME opcode row as this four-instruction
family purely as an encoding-space efficiency artifact — `SS=11` is
the escape hatch Motorola used to route the decoder to a COMPLETELY
DIFFERENT instruction with its own dedicated data-transfer sequencer
entry point, not a continuation of the same execution pathway.
MOVE-class instructions (ordinary MOVE, MOVEA, and this entire
SR/CCR/USP transfer family) have their own single-read-then-single-
write data path. This instruction's own destination write value
(`cpu->sr`) never depends on any read of the destination in any way —
there is no RMW pathway for it to "ride along" on. No documented
erratum analogous to CLR's own is known to attach to any MOVE-SR/
CCR/USP-class instruction.

**Implemented as a clean write: a single `am_memory_write16` call,
no preceding read of any kind.**

## Non-goal: no further MOVE-SR/CCR forms remain

This Release closes the entire five-form `MOVE to/from SR/CCR/USP`
family opened at R0283. No further forms of this specific family
remain to be implemented.
