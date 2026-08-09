# Technical Specification — CLR.L Semantics
Release: R0006_CPU_Register_Direct_Instructions

## Objective
Define CLR.L's documented MC68000 behavior — the ground truth this
Release validates against, per Manifest Sec 4.3.1/20.2.

## Encoding

`0100 0010 10 000 rrr` — bits 15-8 fixed at `0100 0010` (`0x42`), bits
7-6 are the size field (`00`=byte, `01`=word, `10`=long — this Release
implements only `10`, long), bits 5-3 are the effective-address mode
field (`000`=Dn direct — this Release implements only this mode), bits
2-0 select the destination register D0-D7.

**Confidence note** (per this project's established sourcing norm):
CLR.L's CCR effect (below) is cross-checked via web search against a
published MC68000 CCR-effects reference this session. The exact
opcode bit encoding above is high-confidence established knowledge,
internally cross-checked via the known byte→word→long progression
(`CLR.B`=`0x4200`, `CLR.W`=`0x4240`, `CLR.L`=`0x4280`, each step +`0x40`
as the size field increments), but not independently re-fetched from
a single primary source this session — same disclosure norm as NOP's
unconfirmed bus-cycle breakdown (R0004).

## Documented effect

Sets the destination data register to 0, regardless of its prior
value.

## Condition codes

- **N** — always 0 (the result is always 0, which has bit 31 clear).
- **Z** — always 1 (the result is always exactly 0).
- **V** — always cleared.
- **C** — always cleared.
- **X** — not affected.

This is a genuine distinction from NOT.L/SWAP: CLR.L's N/Z outcome is
**architecturally fixed**, not data-dependent — there is no input
value that changes the result. `tests/machine/test_cpu_clr.c`'s
`test_clr_l_n_is_always_clear_and_z_is_always_set` proves this by
running the instruction against several distinct prior register
values and confirming the flags are identical every time — a
correctness property "data-dependent" tests for other instructions
don't need to establish.

## No extension words

All instruction information (register number) is packed into the
single 16-bit opcode word. `pc` advances by exactly 2.

## Known Architectural Gap: memory-destination bus behavior

On real MC68000 hardware, when CLR targets a *memory* location
(not implemented by this Release — see `register_only_l_only_scope.md`
for the Dn-only decision), the processor still performs a genuine
read-then-write bus cycle: it reads the old value before discarding it
and writing zero. This is a real, documented hardware quirk (relevant
to bus-timing and any hardware that reacts to reads, e.g.
memory-mapped I/O) that does not apply to this Release's Dn-only scope
— registers have no "bus read cycle" in this project's model. Named
here explicitly so the future Release that adds memory-addressing-mode
CLR inherits this as a known thing to get right, not a silent gap.
