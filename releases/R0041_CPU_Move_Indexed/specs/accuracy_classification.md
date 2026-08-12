# Technical Specification — Accuracy Classification
Release: R0041_CPU_Move_Indexed

## Objective
State this Release's Accuracy Classification explicitly, per Manifest
Sec 17.6, and confirm what changes and what stays the same relative to
R0040.

## Selected level: Functional Accuracy

Unchanged from R0003-R0040. R0041 reproduces `MOVE.L (d8,An,Xn),Dn`'s
correct documented *effect*, including the real brief-extension-word
decode and both the index register's own W/L sizing and the
displacement's own sign-extension — not real bus-cycle timing.

## Sec 20.2 — the highest-value fact this Release closes

This is the project's FIFTH addressing-mode mechanism, and the first
whose own extension word must be decoded into multiple sub-fields
rather than read as one atomic value — a genuinely new class of
instruction-level complexity, distinguished explicitly from every
prior "first" Release's own new machinery (R0025's A7-array-bounds
fix, R0029's write-back helper, R0033's decrement-before-access
ordering, R0037's sign-extension-as-address-input).

## Sec 20.2 — real-hardware scope boundary, made explicit and verified

The brief-format extension word (this project's own real MC68000/A500
target) is distinguished explicitly from the 68020+ full-extension-
word format, which this project does NOT implement — confirmed by
cross-checking Musashi's own `m68ki_get_ea_ix` function, which branches
on `CPU_TYPE_IS_010_LESS` specifically, and using only that branch's
own logic as ground truth. The bits this project's own decode
DELIBERATELY ignores (bits 10-8, which become a SCALE field on
68020+) are documented explicitly as "not present on real MC68000
hardware," not silently dropped.

## Sec 20.2 — A7 aliasing extended to a genuinely new call site

`read_address_register`'s own register-number-agnostic design (proven
by construction across four prior mechanisms and two roles - base
register read/write) is exercised at a THIRD role for the first time:
an INDEX register. This Release explicitly tested this new role rather
than assuming it "must" work because the helper worked elsewhere -
dedicated user-mode and supervisor-mode tests confirm A7-as-index
correctly aliases to usp/ssp.

## Sec 20.2 — two distinct sign-extension widths in one instruction

The index's own 16-to-32 bit extension (reapplying R0037's own
mechanism) and the displacement's own 8-to-32 bit extension (a
genuinely new, narrower width) are each independently verified, not
conflated.

## Sec 20.3 / 20.1 / 20.4 — unchanged

`am_cpu_execute_instruction` remains individually, host-test-invoked
only (ADR-0006 stands, 39th consecutive Release). Memory access
continues through `am_memory_read16`/`read32`, both already existing.
Sec 20.4 remains not-yet-applicable.

## What remains deferred

MOVE.L Dn,(d8,An,Xn) (write direction); MOVE.B/W (d8,An,Xn),Dn / Dn,
(d8,An,Xn) (byte/word waves); absolute short/long; PC-relative
(`(d8,PC,Xn)`, a natural reuse of this Release's own index-decoding
machinery); immediate addressing; JMP, JSR; every non-MOVE instruction
family's own addressing-mode support; odd-address checking;
cycle-accurate timing.
