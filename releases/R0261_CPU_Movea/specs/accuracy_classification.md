# Technical Specification — Accuracy Classification
Release: R0261_CPU_Movea

## Objective
State this Release's Accuracy Classification explicitly, per Manifest
Sec 17.6.

## Selected level: Functional Accuracy

Unchanged from every prior Release. R0261 reproduces `MOVEA.W/.L
<ea>,An`'s correct documented *effect* across all twelve legal source
addressing forms.

## Sec 20.3 — unchanged argument, re-verified

`am_cpu_execute_instruction` remains individually, host-test-invoked
only. 24 new table rows are internal decode extensions — ADR-0006
stands, re-verified via an empty `git diff` on `am_machine.c`/
`am_machine.h`.

## Sec 20.1 / 20.2 — every non-obvious claim independently re-verified against Musashi and the existing codebase, not assumed

Three genuinely non-obvious facts anchor this Release's own
correctness, each confirmed by direct source inspection rather than
inference from a sibling mnemonic's own shape: (1) MOVEA sets NO CCR
flags at all, confirmed via Musashi's own bare-assignment `movea`
handlers, containing zero `FLAG_*` writes; (2) MOVEA.W's own word form
sign-extends into the FULL 32-bit destination, replacing it entirely
rather than preserving upper bits the way ordinary MOVE.W into Dn
does, confirmed via Musashi's own `MAKE_INT_16`; (3) MOVEA's own
destination-mode-`001` encoding space is provably untouched by any of
MOVE's own ~70 existing constants, confirmed by direct bit-level
review of every one rather than trusting the header's own prior
"already excluded" comments at face value.

**The "no flags at all" claim is proven with a deliberately adversarial
test, not a happy-path one**: `test_movea_w_sets_no_flags` moves a
ZERO value - the exact value that WOULD set Z under ordinary MOVE's
own rule - and confirms Z (and every other CCR bit) is left completely
untouched, positively distinguishing "MOVEA touches no flags" from "the
flags happen to end up correct by coincidence for this particular
value."

**Twenty-one pre-existing regression tests in `test_cpu_move.c` were
identified as requiring an update, and a further nine similarly-named
tests were positively confirmed to require NO change** - each of the
30 total "does_not_misdecode_movea"-named tests was individually read
and classified (not assumed from its own name alone) before any test
file was modified, distinguishing the 21 that literally construct
`0x2040`/`0x3040` (now genuinely implemented) from the 9 that construct
a DIFFERENT constant testing MOVEA.B's own continued non-existence or
ordinary MOVE's own still-unimplemented source-An form.

**One own arithmetic slip caught and fixed on the first run**:
`test_movea_l_al_basic`'s own hand-computed `pc`-advancement
expectation (`0x188` instead of the correct `0x186`) - a test-authoring
error, not a handler defect, since the underlying handler's own `pc +=
6u` was correctly derived (and independently cross-checked against
MOVE's own already-frozen `handle_move_l_al_dn`'s own identical `pc +=
6u`) from the start.

## Sec 20.4 — unchanged

Remains not-yet-applicable.

## What remains deferred

MOVEA.B (does not exist on real hardware). Ordinary MOVE's own
source-An form.
