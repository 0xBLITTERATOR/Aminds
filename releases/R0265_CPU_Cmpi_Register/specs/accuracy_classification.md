# Technical Specification — Accuracy Classification
Release: R0265_CPU_Cmpi_Register

## Objective
State this Release's Accuracy Classification explicitly, per Manifest
Sec 17.6.

## Selected level: Functional Accuracy

Unchanged from every prior Release. R0265 reproduces `CMPI.B/.W/.L
#imm,Dn`'s correct documented *effect*, Dn-only.

## Sec 20.3 — unchanged argument, re-verified

`am_cpu_execute_instruction` remains individually, host-test-invoked
only. 3 new table rows are internal decode extensions — ADR-0006
stands, re-verified via an empty `git diff` on `am_machine.c`/
`am_machine.h`.

## Sec 20.1 / 20.2 — resolving a genuine ambiguity before it became a silent duplicate

This Release's own most consequential act of rigor happened BEFORE any
code was written: recognizing that `test_cpu_cmp.c`'s own existing
`test_cmp_*_imm_dn_*` tests could plausibly be mistaken for CMPI
coverage, and refusing to either (a) assume CMPI was already done and
skip the Release, or (b) assume the milestone note was simply correct
without checking why the test names looked so similar. Direct
encoding-level inspection settled it: the existing tests cover CMP's
own general opcode with an immediate-mode EA field (top nibble `0xB`),
a real, independently legal encoding — not CMPI's own dedicated opcode
(top nibble `0000`), which had never been touched. Implementing CMPI
without first resolving this would have risked either silently
duplicating existing coverage under a new name, or — worse — silently
skipping a genuinely unimplemented, historically significant mnemonic
because its own effect looked superficially already covered.

**The same reasoning was extended to EOR**, checking whether EORI
might have the same "hiding under the general opcode" possibility CMP/
ADD/SUB/AND/OR all share. It does not: EOR's own general opcode is
one-directional (Dn is always the source, never the destination-EA),
so there is no existing path in this codebase that already produces
"immediate XORed into a register." This distinction is recorded now so
a future EORI Release does not need to re-derive it.

**Zero pre-existing regression tests required updating** — confirmed
via an exhaustive grep across the entire test tree for all three new
MATCH values, continuing R0264's own recently-established discipline
of proactively verifying a "no updates needed" conclusion rather than
assuming it.

## Sec 20.4 — unchanged

Remains not-yet-applicable.

## What remains deferred

CMPI's own memory `<ea>` forms. ADDI/SUBI/ANDI/ORI/EORI (each writes
back to its own destination, a genuinely different concern from
CMPI's own never-writes shape). ANDI/ORI/EORI to CCR/SR. CMPM.
