# R0305 — Release-Specific Documentation

R0305 introduces **no new ADR**. Twenty more `k_opcode_table` rows,
reusing the already-proven dispatch mechanism (ADR-0007) and R0304's
own already-proven trap-vs-abort divide mechanism unchanged - only
the source operand's own addressing-mode computation is new, and that
computation itself reuses `read_address_register`/
`write_address_register` and the extension-word-decode idioms every
prior addressing-mode extension in this codebase already established.

## A verification discipline that paid off immediately

The first run of the 60 new checks failed completely - not a subtle
partial failure, every single one. Rather than start editing the
implementation to chase the failure, a standalone debug program was
built directly against the freshly-compiled library, exercising the
exact same opcode and register state one of the failing tests used,
but at an address confirmed in-bounds. It passed immediately,
producing the correct quotient/remainder and `pc` advancement. This
one experiment conclusively separated the two possible fault domains
(the new `am_cpu.c` code vs. the new test file) BEFORE any code was
touched, and pointed directly at the test file's own address choices
- which were indeed found to sit past `AM_MEMORY_INTERIM_SIZE`. The
concrete lesson: when a large batch of new checks fails uniformly
rather than selectively, that pattern itself is evidence about WHERE
the bug lives (something structural and shared, like every new test's
own address range) rather than in the mechanism each test is
individually exercising (which MULU's/MULS's own R0303 sibling suite
already proved sound using the identical mechanism).

## Third application of the "prove Dn,Dn, then extend" precedent

CHK (R0298 -> R0299), MULU/MULS (R0302 -> R0303), and now DIVU/DIVS
(R0304 -> R0305) have each followed the identical two-step pattern:
prove a genuinely new mechanism on the simplest possible source form
first, then extend it to the full `<ea>` surface once the mechanism
itself is no longer in question. With this Release, every mnemonic
this codebase has introduced under that pattern has reached full
addressing-mode completeness.

See `specs/divu_divs_ea_forms_semantics.md` for the full addressing-
mode derivation and per-submode `pc` advancement table.
