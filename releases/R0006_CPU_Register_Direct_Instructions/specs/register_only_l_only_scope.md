# Technical Specification — Dn-Direct, .L-Only Scope Decision
Release: R0006_CPU_Register_Direct_Instructions

## Objective
Record why CLR and NOT are implemented only in their `.L` (long,
full-register), Dn-direct forms in this Release, and why this is a
scope decision rather than an architecture decision.

## The decision

Real MC68000 CLR and NOT support byte, word, and long sizes, and
multiple addressing modes (Dn-direct, memory via An-indirect and
variants, absolute addressing, etc.). This Release implements only
the `.L`, Dn-direct form of each.

## Why `.B`/`.W` are deferred

`am_cpu_t.d[]` is `uint32_t d[8]` (see R0003's `cpu_register_model.md`).
Nothing in the codebase — not MOVEQ (R0005), not any instruction so
far — has ever needed to read or write only a sub-portion (a byte or a
word) of a 32-bit register while preserving the rest. Implementing
CLR.B/CLR.W or NOT.B/NOT.W would require building that partial-
register read-modify-write mechanism now, ahead of any concrete need
beyond "completeness" — the exact "capability ahead of need" pattern
already declined twice before in this project:

- R0005 declined `am_cpu_get_a7`/`am_cpu_set_a7` because nothing
  addressed A7 logically yet.
- R0003 through R0005 declined `AM_CPU_SR_X` because no instruction
  touched it yet.

Manifest Sec 4.6 ("Historical Hardware Constraints Over Modern
Patterns") applies the same test here: building infrastructure before
a concrete instruction forces its shape risks guessing that shape
wrong. The `.L`-only scope is not treated as a genuinely open question
in this Release's planning — it is a re-application of already
established precedent, confirmed explicitly with the project owner
rather than assumed silently.

## Why memory-addressing modes are deferred

Same reasoning, independently: CLR and NOT's memory-destination forms
require a real read/write path to `am_memory_t` from these handlers,
and — for CLR specifically — the real hardware's read-then-write bus
cycle nuance (see `clr_semantics.md`, "Known Architectural Gap")
becomes relevant only once a memory destination exists. Dn-direct only
avoids fabricating that behavior ahead of the Release that actually
needs to model it correctly.

## Why SWAP is unaffected by this decision

SWAP has no size variants at all on real MC68000 hardware (there is no
"SWAP.B"/"SWAP.W") and no addressing mode other than Dn — it is
architecturally always the single form this Release implements. This
scoping question simply does not apply to it.
