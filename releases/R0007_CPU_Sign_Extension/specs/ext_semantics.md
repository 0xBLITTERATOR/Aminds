# Technical Specification — EXT.W / EXT.L Semantics
Release: R0007_CPU_Sign_Extension

## Objective
Define EXT.W and EXT.L's documented MC68000 behavior — the ground
truth this Release validates against, per Manifest Sec 4.3.1/20.2.

## Encoding

`0100 1000 opmode 000 rrr` — bits 15-8 fixed at `0100 1000` (`0x48`),
bits 7-6 (`opmode`) select the sign-extension width, bits 2-0 select
the register.

- **EXT.W** (byte→word): `opmode = 10` → `0x4880 | reg`
- **EXT.L** (word→long): `opmode = 11` → `0x48C0 | reg`

Both share the same tightest-possible-wildcard mask (`0xFFF8`) as
CLR.L/NOT.L/SWAP. SWAP's own opcode (`0x4840`, `opmode = 01`) sits in
the same top byte, discriminated by these same 2 bits.

**Confidence note** (per this project's established sourcing norm):
CCR effects and execution time are cross-checked via web search this
session against the same MC68000 references used for CLR/NOT/SWAP.
The exact opcode bit encodings are high-confidence established
knowledge, internally cross-checked via the bit-difference pattern
already used for SWAP/EXT.W/EXT.L in R0006's planning (SWAP=`01`,
EXT.W=`10`, EXT.L=`11`), not independently re-fetched from a single
primary source this session — same disclosure norm as NOP's
unconfirmed bus-cycle breakdown (R0004).

## No EXTB.L

`opmode = 11` byte→long (`EXTB.L`) exists only on the MC68020 and
later. It is architecturally absent from the MC68000 this project
targets — not a deferral, simply not part of this CPU's instruction
set.

## Documented effect

**EXT.W**: sign-extends the destination register's low byte (bits
7-0) to 16 bits, and overwrites **only** the low word (bits 15-0) of
that register. Bits 31-16 are left completely unchanged — real
MC68000 behavior; EXT.W does not touch the upper word at all.

**EXT.L**: sign-extends the destination register's low word (bits
15-0) to 32 bits, and overwrites the **entire** register.

## Condition codes

Both forms: **N** set if the result's sign bit is set, clear
otherwise (data-dependent). **Z** set if the result is exactly 0,
clear otherwise. **V** always cleared. **C** always cleared. **X**
not affected.

**The critical distinction for EXT.W**: N and Z must reflect the
16-bit **word** result — not `cpu->d[reg]` after the store, which
still carries the register's stale, unrelated upper 16 bits. A naive
`set_nz_flags(cpu, cpu->d[reg])` call *after* the store would be
wrong: it would incorporate those stale upper bits into both the
bit-31 (N) test and the all-32-bits-zero (Z) test. `handle_ext_w`
avoids this by computing flags from the 16-bit `word_result` value
itself (widened to `int32_t` purely so `set_nz_flags`'s existing
bit-31/zero test evaluates the *word's* own sign and zero-ness), never
from the register after the store. This is the first instruction in
this project whose flag-computation input differs in width and value
from what actually gets written to the register — see
`accuracy_classification.md`.

EXT.L has no such subtlety: its result is a full 32-bit value, and
`set_nz_flags` is called on it directly, identical in shape to
CLR.L/NOT.L/SWAP.

## Execution time

**4 clock periods** for both forms — confirmed via web search against
the same MC68000 instruction-execution-time table already used for
NOP/MOVEQ/CLR/NOT/SWAP (a single "ext 4 -" entry, not broken down by
size). Recorded purely as documentation; no code models timing.

## Why EXT.W's partial-register write does not reopen R0006's `.B`/`.W` deferral

R0006's `register_only_l_only_scope.md` declined CLR.B/W and NOT.B/W
because they would require building a **new, general-purpose,
reusable** partial-register-access mechanism the codebase didn't have
and nothing yet needed. EXT.W needs no such mechanism: its
low-16-bits-only write is one fixed, instruction-mandated mask
(`(cpu->d[reg] & 0xFFFF0000u) | word_result`) — the instruction's own
defined behavior, not an extra capability being built ahead of need.
Nothing about `handle_ext_w` is reusable by, or generalizes toward,
any future `.B`/`.W` instruction — it is specific to what EXT.W itself
does.
