# Technical Specification — Accuracy Classification
Release: R0278_CPU_Shift_Rotate_Roxl_Roxr_Address

## Objective
State this Release's Accuracy Classification explicitly, per Manifest
Sec 17.6.

## Selected level: Functional Accuracy

Unchanged from every prior Release. R0278 reproduces `ROXL.W/ROXR.W
<ea>`'s correct documented *effect* across all seven legal
data-alterable destination forms.

## Sec 20.1 / 20.2 — the family's own third and most structurally distinct CCR shape, and the closing Release of an eight-mnemonic effort

R0277's own accuracy classification explained why fresh templates
were chosen over transformation for ROL/ROR: their own CCR-clear mask
differs in KIND from ASL's/ASR's/LSL's/LSR's own, not merely in which
flags get conditionally re-set. This Release's own reasoning goes
further: ROXL's/ROXR's own compute step reads X as an INPUT before
any flag computation happens at all — a data-flow shape no prior
Shift/Rotate memory-form Release's own source contains anywhere, so
there was no candidate source to even consider transforming from for
this specific piece. The addressing-mode templates (read, compute,
write, advance pc) were still modeled directly on R0275's own
established shape; only the compute step and CCR formula were written
fresh, cross-checked against ROXL's/ROXR's own already-frozen Dn-only
handlers rather than assumed to follow from any other mnemonic's own
formula.

**This Release closes the entire eight-mnemonic Shift/Rotate
memory-form family** initiated at R0275. Like R0273's own closure of
the five-mnemonic immediate memory-form family, no batching decision
needed to be made or defended here — ROXL/ROXR is the last pair, with
no remaining sibling to weigh against.

## Sec 20.3 — unchanged argument, re-verified

`am_cpu_execute_instruction` remains individually, host-test-invoked
only. 14 new table rows are internal decode extensions — ADR-0006
stands, re-verified via an empty `git diff` on `am_machine.c`/
`am_machine.h`.

## Sec 20.4 — unchanged

Remains not-yet-applicable.

## What remains deferred

ROXL's/ROXR's own `.B`/`.L`, Dn-direct, An-direct, PC-relative, and
immediate-source memory forms. With the Shift/Rotate memory-form
family now fully closed, no further gaps remain within this specific
family beyond those structurally-excluded forms.
