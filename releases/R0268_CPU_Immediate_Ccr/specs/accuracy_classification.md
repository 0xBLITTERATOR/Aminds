# Technical Specification — Accuracy Classification
Release: R0268_CPU_Immediate_Ccr

## Objective
State this Release's Accuracy Classification explicitly, per Manifest
Sec 17.6.

## Selected level: Functional Accuracy

Unchanged from every prior Release. R0268 reproduces `ANDI/ORI/
EORI #imm,CCR`'s correct documented *effect*.

## Sec 20.3 — unchanged argument, re-verified

`am_cpu_execute_instruction` remains individually, host-test-invoked
only. 3 new table rows are internal decode extensions — ADR-0006
stands, re-verified via an empty `git diff` on `am_machine.c`/
`am_machine.h`.

## Sec 20.1 / 20.2 — a small Release that still resisted the shortcut of reusing the Dn-only forms' own handler body verbatim

The Dn-only ANDI/ORI/EORI handlers (R0266) and the CCR handlers
(this Release) share the same top byte, the same immediate-fetch
idiom, and the same bitwise operator per mnemonic. It would have been
tempting to write the CCR handlers as a near-copy of the Dn-only
handlers with `cpu->d[reg]` replaced by `cpu->sr` — and indeed the
FIRST thing such a copy would carry over incorrectly is the Dn-only
forms' own "clear V/C unconditionally" step, which has no place in
the CCR forms at all (the whole point of `ANDI/ORI/EORI #imm,CCR` is
that the bitwise result IS the new CCR, V and C included). This
Release's own handlers were written from the Motorola manual's own
description of the CCR forms directly, not by editing a copy of the
Dn-only handler bodies, and each carries a dedicated test proving the
distinction empirically rather than trusting the derivation alone.

**The absence of privilege-checking machinery was confirmed by grep,
not assumed from general knowledge that the milestone is early-stage**
— before scoping the SR forms out of this Release, `am_cpu.c` was
searched directly for any trap-on-privilege-violation or
supervisor-check logic, finding none, which is the concrete evidence
behind the exclusion recorded in Section 2 of the Release Document,
not a guess.

## Sec 20.4 — unchanged

Remains not-yet-applicable.

## What remains deferred

ANDI/ORI/EORI to SR (blocked pending real privilege-checking
machinery). ADDI/SUBI/ANDI/ORI/EORI's own memory `<ea>` forms. CMPM.
