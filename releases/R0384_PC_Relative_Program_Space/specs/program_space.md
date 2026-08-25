# Specification — Program Space for PC-Relative Operands

## S-1 — The rule

A `(d16,PC)` or `(d8,PC,Xn)` operand fetch asserts **program** space:
function code 2 in user mode, 6 in supervisor mode. Every other operand
fetch asserts data space, 1 or 5.

The **I/N bit is unaffected**: a PC-relative operand is not an
instruction fetch.

## S-2 — This is a convention, and it says so

The manual defines the function-code encoding (Table 3-3, Table 6-1) but
**does not state which space a PC-relative operand fetch asserts**.

S-1 is therefore a **disclosed convention over manual-silent
behaviour** — R0370's shape, not R0368's. R0368's H-1 arose where the
manual *contradicted* the corpus and the manual won; here the manual is
silent, and silence is not contradiction.

**Falsifying trigger:** a Motorola statement, or a bus-level hardware
trace, showing a PC-relative operand fetch asserting data space.

## S-3 — Scope is by call site, and MOVEM is the reason to check

`data_read16` / `data_read32` keep asserting data space. The
program-space variants are used only where a PC-relative operand is
read.

**A handler that reads through a shared helper will not be found by
searching for the wrappers.** MOVEM's PC-relative forms read through
`movem_[wl]_er_transfer` and were missed by exactly that search, leaving
73 divergences after a change that looked complete. Any future audit of
this rule must go by *what is read*, not by *what is called*.

## S-4 — No historical consequence, stated plainly

The Amiga does not decode FC2–FC0. This rule exists because the special
status word is architectural state the model claims to produce. A
release must not imply an impact on software behaviour that it does not
have.
