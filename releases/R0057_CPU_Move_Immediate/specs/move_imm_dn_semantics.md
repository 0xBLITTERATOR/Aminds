# Technical Specification — MOVE.L #imm,Dn Semantics
Release: R0057_CPU_Move_Immediate

## Objective
Derive `MOVE.L #imm,Dn`'s encoding as the project's TENTH and FINAL
MOVE addressing-mode mechanism — Immediate, MC68000 mode 111 with
register-field sub-selector 100 — establishing the mechanism first
(and, per real MC68000 hardware, ONLY — see below) at `.L` size, read
direction.

## Encoding

```
MOVE.L #imm,Dn: 0010 DDD 000 111 100
```
followed by two 16-bit extension words holding the 32-bit immediate
value.

## Same MASK shape as every prior mode-111 sub-form, only the low 3
bits differ

`AM_CPU_OPCODE_MOVE_L_IMM_DN_MASK = 0xF1FF` (identical to R0045's/
R0049's/R0053's/R0055's own shape). `AM_CPU_OPCODE_MOVE_L_IMM_DN_MATCH
= 0x203C`, by direct extrapolation of the one-per-step sequence
already confirmed at every prior sub-selector (`0x2038`/`0x2039`/
`0x203A`/`0x203B`/`0x203C` for register `000`/`001`/`010`/`011`/`100`).

Verified via direct bit construction, cross-checked against Musashi's
own opcode-table legend (`m68k_in.c`, fetched directly), which defines
uppercase `I` as "immediate" in the general `move 32 d .` read-
direction catch-all row's own legend string (`A+-DXWLdxI`) — the same
unnamed-read-direction situation every prior mechanism's own first
Release already found. Unlike every prior mode-111 sub-form, there is
no dedicated named Musashi row for immediate at all — no `move ... i
d` row exists anywhere in the table; the legend letter alone is the
only citation needed.

## The key new fact: no effective address at all, verified via
Musashi's own C decode logic

`OPER_I_32()` (the macro Musashi's own general MOVE handler uses for
an immediate source) expands directly to `m68ki_read_imm_32()` — NOT
through any `m68ki_get_ea_*` function, unlike every single other
addressing mode in this project. There is no address to compute and
dereference; the extension word(s) themselves ARE the operand's own
value. This makes Immediate the FIRST addressing-mode handler in the
project with only ONE fallible Memory operation total (the value read
itself), rather than the extension-word-read-then-effective-address-
read shape (or two-extension-word shape) every prior mode-111
sub-form has required.

`am_memory_read32` is reused unchanged — a single call at `cpu->pc +
2` reads the full 32-bit immediate value directly, mirroring Absolute
Long's own R0049 shape (though there the 32-bit value read was an
ADDRESS to dereference; here it directly IS the value — a superficial
resemblance with a genuinely different underlying meaning).

## This mechanism has no write direction, for a genuinely different
reason than either PC-relative mechanism

Confirmed via Musashi's own opcode table: across every MOVE
destination row (`ai`/`pi`/`pd`/`di`/`ix`/`aw`/`al`, and the plain
`d`/`a` register-direct forms), the destination spec-ea column NEVER
contains `i` — immediate is exclusively a source-side concept. Unlike
R0053's/R0055's own findings (PC-relative addressing is merely
FORBIDDEN as a destination by hardware convention), an immediate value
has no address at all to write back to — `MOVE.L Dn,#imm` is not
merely illegal, it is not even semantically well-formed. This is the
THIRD distinct reason a mechanism has no write direction in this
project's own history, worth stating explicitly rather than reusing
the PC-relative mechanisms' own phrasing verbatim.

## PC advancement

`pc += 6` (opcode word + two 16-bit immediate extension words),
identical to Absolute Long's own R0049 advancement amount, for an
unrelated reason (there the two words formed an address; here they
form the value itself).

## A7 aliasing: not applicable, for a third distinct reason

Unlike Absolute Short/Long ("no register operand of any kind for the
ADDRESS") or PC-relative addressing ("the base is the program
counter"), Immediate addressing has no register operand of ANY role
whatsoever — not even an index. The extension words themselves are the
value.

## Single fallible Memory operation — a genuinely new test-suite shape

Unlike every prior addressing mode's own two-plus-fallible-operation
shape, there is only ONE failure test category here (the immediate
read itself failing) — the "effective address read failure" category
simply does not apply, since there is no effective address.

## Non-collision with NINE prior sibling rows — the project's largest
and final non-collision proof

Source-mode-111/register-100 is distinct from mode-010 (R0025),
mode-011 (R0029), mode-100 (R0033), mode-101 (R0037), mode-110
(R0041), mode-111/register-000 (R0045, Absolute Short),
mode-111/register-001 (R0049, Absolute Long), mode-111/register-010
(R0053, PC-relative Displacement), AND mode-111/register-011 (R0055,
PC-relative Indexed) — all NINE already-real sibling rows. This is
the final non-collision proof MOVE's own addressing-mode surface will
ever require, since Immediate is the tenth and last mode-111
sub-form.

## CCR effects

Identical shape to `MOVE.L (An),Dn` (R0025): N/Z data-dependent from
the fetched value, V/C unconditionally cleared, X unaffected.

## No new ADR

Reasoned fresh against Manifest Sec 7.5, despite the genuinely new
single-fallible-operation handler shape. ADR-0005 is unaffected —
`am_memory_read32` is reused entirely unchanged; ADR-0005's own
CPU-Memory interaction contract never mandated a minimum operation
count per handler. ADR-0007 is unaffected — one more row, decoded
exactly like every other row; a handler needing fewer Memory
operations than its siblings is instruction semantics (this mechanism
genuinely has no effective address), not a new dispatch shape or
CPU-Memory interaction pattern. The 52nd consecutive Release reaching
this determination.

## Sequencing decision: `.L` first, then a dedicated byte/word wave —
reasoned fresh, not defaulted

Given the mechanism's own overall simplicity, bundling all three sizes
into a single Release was considered explicitly during Gate 0. The
decision was to KEEP the established "`.L` first, then byte/word wave"
split every prior mode-111 sub-form has followed, because the byte-
sized immediate has a genuinely new fact of its own worth isolating:
per Musashi's own `m68ki_read_imm_8` (`MASK_OUT_ABOVE_8(m68ki_read_imm_16())`),
a byte immediate is NOT read via an 8-bit Memory primitive the way
every other byte-sized addressing mode's own handler works — it reads
a FULL 16-bit extension word and masks to the low byte, since real
MC68000 hardware always fetches extension words at full width. This
is a genuinely new mechanism-specific fact deserving its own dedicated
Release and test suite, consistent with the project's own "prove one
new fact at a time" discipline (Precedent Library), not a corner cut
for expediency.

## What remains deferred

`MOVE.B/W #imm,Dn` (Immediate's own byte/word wave, R0058 — the LAST
Release needed to close MOVE's own entire addressing-mode surface);
JMP, JSR; every non-MOVE instruction family's own addressing-mode
support.
