# Technical Specification — MOVE.L (d16,PC),Dn Semantics
Release: R0053_CPU_Move_PC_Relative_Displacement

## Objective
Derive `MOVE.L (d16,PC),Dn`'s encoding as the project's EIGHTH
addressing-mode mechanism — Program Counter Indirect with
Displacement, MC68000 mode 111 with register-field sub-selector 010 —
establishing the mechanism first (and, per real MC68000 hardware,
ONLY — see below) at `.L` size, read direction.

## Encoding

```
MOVE.L (d16,PC),Dn: 0010 DDD 000 111 010
```
followed by a single 16-bit extension word holding the signed
displacement.

## Same MASK shape as R0045/R0049, only the low 3 bits differ

`AM_CPU_OPCODE_MOVE_L_PCDI_DN_MASK = 0xF1FF` (identical to R0045's/
R0049's own shape — destination register still wildcarded, source's
own full 6-bit field fixed). `AM_CPU_OPCODE_MOVE_L_PCDI_DN_MATCH =
0x203A`.

Verified via direct bit construction (size=10, dest reg wildcard,
dest mode=000, source mode=111, source sub-mode=010), cross-checked
against Musashi's own opcode-table legend (`m68k_in.c`, fetched
directly), which explicitly defines lowercase `d` as "program counter
indirect with displacement" and confirms it as a legal source letter
in the general `move 32 d .` read-direction catch-all row — the same
unnamed-read-direction situation every prior mechanism's own first
Release already found.

## The key new fact: which `pc` value, verified not assumed

The base value for PC-relative addressing is the address OF THE
EXTENSION WORD ITSELF, not the address of the opcode word and not the
address after the extension word. This was verified against Musashi's
own C decode logic (`m68kcpu.h`'s `m68ki_get_ea_pcdi`) before writing
any code:

```c
static inline uint m68ki_get_ea_pcdi(void)
{
    uint old_pc = REG_PC;
    m68ki_use_program_space(); /* auto-disable */
    return old_pc + MAKE_INT_16(m68ki_read_imm_16());
}
```

`old_pc` captures `REG_PC` BEFORE `m68ki_read_imm_16()` advances it —
i.e., the address of the extension word about to be read, not the
address after it. In this project's own convention, where `cpu->pc`
always holds the CURRENTLY EXECUTING opcode word's own address
throughout a handler's body, this means the PC-relative base is
`cpu->pc + 2` — the exact same address already used as the extension-
word READ LOCATION by every prior addressing mode's own handler, now
ALSO reused as the arithmetic BASE for this mechanism's own effective
address. This equivalence was verified explicitly via Musashi's own
source, not assumed merely because the numbers happen to coincide.

Effective address = `(cpu->pc + 2) + sign-extend(16-bit displacement)`
— reapplying R0037's own extension-word-read-then-sign-extend-then-add
idiom unchanged, with `pc + 2` substituted for
`read_address_register(cpu, reg_an)`.

## This mechanism has no write direction, by real hardware
construction

A genuinely new structural fact for this project, confirmed explicitly
rather than silently assumed: the Motorola PRM does not permit
PC-relative addressing modes as a destination `<ea>` for ANY
instruction, and Musashi's own opcode table confirms this by omission
— no `move ... pcdi d` (or equivalently-shaped) destination row exists
anywhere in `m68k_in.c`; the only instruction referencing `pcdi` at
all is MOVEM, and only as ITS OWN source ("er" = effective address to
register). Every prior addressing-mode mechanism in this project
(R0025-R0052) established a read-direction "first" Release that was
later mirrored by a write-direction Release — this mechanism
explicitly BREAKS that pattern, permanently, not merely "not yet
implemented."

## PC advancement

`pc += 4` (opcode word + one 16-bit displacement extension word),
identical to Displacement addressing's own `.L` form (R0037).

## A7 aliasing: not applicable, for a different reason than Absolute
Short/Long

There is no An/Dn register operand of any kind — the base is the
program counter itself, not any entry in `cpu->d[]`/`cpu->a[]`.

## Two sequential fallible Memory reads

Reapplies R0037's own two-step-fallible-read discipline unchanged.

## Non-collision with SEVEN prior sibling rows — the project's first
eight-sibling proof

Source-mode-111/register-010 is distinct from mode-010 (R0025),
mode-011 (R0029), mode-100 (R0033), mode-101 (R0037), mode-110
(R0041), mode-111/register-000 (R0045, Absolute Short), AND
mode-111/register-001 (R0049, Absolute Long) — all seven already-real
sibling rows.

## CCR effects

Identical shape to `MOVE.L (An),Dn` (R0025): N/Z data-dependent from
the fetched value, V/C unconditionally cleared, X unaffected.

## No new ADR

Reasoned fresh against Manifest Sec 7.5. ADR-0005 is unaffected — the
same `am_memory_read16`/`read32` primitives. ADR-0007 is unaffected —
one more row, decoded exactly like every other row; using `cpu->pc`
itself as an address-computation input (rather than a
`cpu->d[]`/`cpu->a[]` entry) is instruction semantics, not a new
CPU-Memory interaction shape — `cpu->pc` was already being read by
every prior handler for its own extension-word fetch, just never
before used as an ARITHMETIC BASE.

## Test-authoring self-check discovered during Gate 4

A displacement of `0` makes the effective address land EXACTLY on the
extension word's own storage location — the 4-byte effective-address
read then necessarily overlaps the 2-byte extension-word read. Several
initial test setups placed a target value at that same overlapping
address without accounting for this, corrupting the displacement
itself (since the target value's own top 16 bits are read as the
displacement). Caught during Gate 4 (not a production bug — the
handler's own logic is correct; only the TEST setups needed fixing) by
either choosing target values whose own top 16 bits already equal
`0x0000` (matching a zero displacement) or by using a genuinely
non-zero displacement so the target address is a distinct location
from the extension word's own address. Worth remembering as a new,
mechanism-specific self-check alongside the project's other three.

## What remains deferred

`MOVE.L (d8,PC,Xn),Dn` (PC-relative Indexed, the ninth mechanism);
`MOVE.B/W (d16,PC),Dn` (byte/word waves); immediate addressing; JMP,
JSR.
