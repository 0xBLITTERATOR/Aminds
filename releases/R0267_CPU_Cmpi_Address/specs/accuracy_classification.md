# Technical Specification — Accuracy Classification
Release: R0267_CPU_Cmpi_Address

## Objective
State this Release's Accuracy Classification explicitly, per Manifest
Sec 17.6.

## Selected level: Functional Accuracy

Unchanged from every prior Release. R0267 reproduces `CMPI.B/.W/.L
<ea>`'s correct documented *effect* across all seven legal
data-alterable destination forms.

## Sec 20.3 — unchanged argument, re-verified

`am_cpu_execute_instruction` remains individually, host-test-invoked
only. 21 new table rows are internal decode extensions — ADR-0006
stands, re-verified via an empty `git diff` on `am_machine.c`/
`am_machine.h`.

## Sec 20.1 / 20.2 — a genuinely new combination, proven rather than assumed to compose safely

Every individual piece this Release needed was already proven in
isolation: the seven addressing computations (ADDA/CMPA, R0262/R0263),
the immediate-fetch idiom (CMPI's own Dn-only forms, R0265), and
CMPI's own flag formula (also R0265). It would have been easy to
assume that composing three already-correct pieces produces a fourth
correct thing automatically. That assumption was not trusted: the
ORDER in which the immediate and the addressing-mode extension word
appear in the instruction stream is a property of their COMBINATION,
not of either piece alone, and no prior Release had ever needed both
at once to discover whether the composition was even well-defined.
This was derived explicitly from the Motorola opcode format before
writing any handler code, then proven with a dedicated test
(`test_cmpi_l_di_extension_word_ordering`) using operand values
specifically chosen so a wrong ordering would produce an observably
different, wrong result — not a value that would pass regardless of
which ordering the implementation used.

**A real bug was caught during this Release's own implementation
process, before any test ran**: an early version of the handler
generator script incorrectly interleaved the immediate-fetch code
into the MIDDLE of the address-computation code's own `if` block for
the register-field-free forms (AW/AL), splitting a single fallible
read's own error-check across two unrelated statements. This was
caught by reading the generated C source directly before compiling —
the malformed brace structure was visible on inspection — not by a
failed test, since the code would not even have compiled correctly in
its broken state. The generator was corrected and all twenty-one
handlers regenerated before any table row was wired or any test
written.

## Sec 20.4 — unchanged

Remains not-yet-applicable.

## What remains deferred

CMPI's own An-direct, PC-relative, and immediate-source forms
(illegal on real hardware). ADDI/SUBI/ANDI/ORI/EORI's own memory
`<ea>` forms. ANDI/ORI/EORI to CCR/SR. CMPM.
