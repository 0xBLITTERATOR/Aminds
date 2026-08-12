# Technical Specification — Accuracy Classification
Release: R0045_CPU_Move_Absolute_Short

## Objective
State this Release's Accuracy Classification explicitly, per Manifest
Sec 17.6, and confirm what changes and what stays the same relative to
R0044.

## Selected level: Functional Accuracy

Unchanged from R0003-R0044. R0045 reproduces `MOVE.L (xxx).W,Dn`'s
correct documented *effect*, including the real sign-extension of the
16-bit absolute address to 32 bits — not real bus-cycle timing.

## Sec 20.2 — the highest-value fact this Release closes

This is the project's SIXTH addressing-mode mechanism, and the first
with NO register operand contributing to its own address computation
at all — a genuinely new class of simplicity relative to every prior
"first" Release's own new machinery (R0025's A7-array-bounds fix,
R0029's write-back helper, R0033's decrement-before-access ordering,
R0037's sign-extension-as-address-input, R0041's multi-field
extension-word decode). Absolute Short reuses R0037's own "sign-extend
the extension word into an address" idiom but strips away the base-
register-addend term entirely.

## Sec 20.2 — a genuinely new MASK shape, not just a new MATCH value

Every prior addressing-mode row wildcarded its own low 3 bits as a
register field. This Release's own low 3 bits are a FIXED sub-mode
selector (`000` distinguishing absolute short from the other four
mode-111 sub-forms: absolute long, PC-relative displacement, PC-
relative indexed, immediate). The MASK itself, `0xF1FF`, is therefore
a new shape in this project's own Precedent Library, not merely a new
member of an existing shape family.

## Sec 20.2 — sign-extension re-verified via directed failure, at a
new instruction

Real MC68000 Absolute Short addressing sign-extends its own 16-bit
extension word to reach the top 32KB of the physical address space,
not just the bottom 32KB. This is re-verified explicitly (not assumed
to "still hold" from R0037's own precedent) via the established
directed-failure idiom: an extension word with its own top bit set
must produce an out-of-range address and a failed read.

## Sec 20.2 — A7 aliasing: not applicable by construction, not merely
absent

Every prior mechanism's own "no A7 exception" finding required an
explicit check, because those mechanisms DID have a register operand
that COULD have been A7. This Release has no register operand of any
kind in its own address computation — A7-aliasing is inapplicable by
construction, not a checked-and-confirmed absence.

## Sec 20.3 / 20.1 / 20.4 — unchanged

`am_cpu_execute_instruction` remains individually, host-test-invoked
only (ADR-0006 stands, 40th consecutive Release). Memory access
continues through `am_memory_read16`/`read32`, both already existing.
Sec 20.4 remains not-yet-applicable.

## What remains deferred

`MOVE.L Dn,(xxx).W` (write direction); `MOVE.B/W (xxx).W,Dn`/
`Dn,(xxx).W` (byte/word waves); Absolute Long; PC-relative
displacement and indexed forms; immediate addressing; JMP, JSR; every
non-MOVE instruction family's own addressing-mode support;
odd-address checking; cycle-accurate timing.
