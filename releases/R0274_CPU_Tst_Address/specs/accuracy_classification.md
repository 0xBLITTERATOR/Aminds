# Technical Specification — Accuracy Classification
Release: R0274_CPU_Tst_Address

## Objective
State this Release's Accuracy Classification explicitly, per Manifest
Sec 17.6.

## Selected level: Functional Accuracy

Unchanged from every prior Release. R0274 reproduces `TST.B/.W/.L
<ea>`'s correct documented *effect* across all seven legal
data-alterable destination forms.

## Sec 20.3 — unchanged argument, re-verified

`am_cpu_execute_instruction` remains individually, host-test-invoked
only. 21 new table rows are internal decode extensions — ADR-0006
stands, re-verified via an empty `git diff` on `am_machine.c`/
`am_machine.h`.

## Sec 20.1 / 20.2 — a structurally simpler Release than every predecessor, verified by template generation rather than transformation

Every memory-form Release since R0269 (ADDI, SUBI, ANDI, ORI, EORI)
was derived by mechanically transforming an immediately preceding
sibling's own source, each differing from its source in exactly one
dimension. TST's own memory forms differ from CMPI's own R0267 shape
in THREE simultaneous dimensions at once: no immediate fetch (TST has
no second operand), no write-back (shared with CMPI, but combined
here with the other two differences), and uniform-per-size PC
advancement (no immediate width to shift the increment table). Rather
than risk a transformation script compounding errors across all three
differences, this Release generated its own 21 handlers from explicit
per-form Python templates, keeping each structural difference visible
and independently verifiable. A representative sample (DI, IX, AL)
was still read directly before wiring, applying the same "verify
generated output by reading it" discipline every memory-form Release
since R0267 has followed, regardless of generation method.

**Confirmed by direct bit-level inspection (not merely grep) that
TAS's own future opcode space remains untouched** — TST's own MASK
values fully cover the size field that distinguishes TST from TAS,
so no future TAS implementation could ever collide with this
Release's own rows.

**Re-verified, not merely assumed, that the pre-existing R0260
regression test for TST's own illegal An-direct mode remains
correct** — a bit-level decode confirmed that test's own opcode
(mode `001`) is numerically and semantically distinct from this
Release's own new AI form (mode `010`), so the pre-existing test
requires no modification and continues to test a genuinely different,
still-illegal encoding.

## Sec 20.4 — unchanged

Remains not-yet-applicable.

## What remains deferred

TST's own An-direct, PC-relative, and immediate-source forms (illegal
on the original MC68000; 68020-only extensions, out of this project's
own scope). TAS.
