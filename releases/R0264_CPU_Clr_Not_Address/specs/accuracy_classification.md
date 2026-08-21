# Technical Specification — Accuracy Classification
Release: R0264_CPU_Clr_Not_Address

## Objective
State this Release's Accuracy Classification explicitly, per Manifest
Sec 17.6.

## Selected level: Functional Accuracy, with a deliberate hardware-quirk exception for CLR

Unchanged in category from every prior Release: R0264 reproduces
`CLR.B/.W/.L <ea>`'s and `NOT.B/.W/.L <ea>`'s correct documented
*effect* across all seven legal data-alterable destination forms. The
one departure worth naming explicitly: CLR's own memory-destination
handlers deliberately reproduce a documented SILICON QUIRK (the
discarded read-before-write) that Musashi's own reference does not
model — this Release chooses hardware fidelity over cross-reference
parity, consistent with the Manifest's own explicit priority ordering
(Sec 4.3.1: the Motorola manual outranks Musashi).

## Sec 20.3 — unchanged argument, re-verified

`am_cpu_execute_instruction` remains individually, host-test-invoked
only. 42 new table rows are internal decode extensions — ADR-0006
stands, re-verified via an empty `git diff` on `am_machine.c`/
`am_machine.h`.

## Sec 20.1 / 20.2 — the CLR read-before-write divergence, and its own honest testability limit

This Release could easily have mirrored Musashi's own bare-write CLR
memory handlers without further thought, since Musashi is an approved
cross-check reference and its own behavior is functionally
indistinguishable from a bare write in every test this project can
currently construct. Doing so would have been the path of least
resistance. Instead, the Motorola manual's own documented microcode
behavior (a real read cycle occurs before the write, even though CLR
discards its result) was treated as authoritative, and the
implementation deliberately diverges from Musashi to match it — a
concrete instance of the Manifest's own "Historical Accuracy Over
Convenience" priority overriding the more convenient cross-check-
compatible choice.

**This divergence is explicitly flagged as NOT currently empirically
verifiable through this project's own test harness**, rather than
silently claimed as tested. `am_memory_read8`/`am_memory_write8` share
an identical bounds check, so no black-box test can distinguish "a
genuine read occurred and failed" from "a bare write would have failed
at the same address anyway" in the current memory model. The
dedicated test (`test_clr_l_ai_read_failure_leaves_cpu_and_memory_
completely_unchanged`) states this limitation directly in its own
check message, rather than implying it proves more than it does. This
is the honest alternative to either skipping the test entirely or
writing a misleadingly-named test that overclaims what black-box
observation can show.

**No pre-existing regression tests required updating** — an exhaustive
collision grep across the entire test tree (all 42 new MATCH values)
found zero hits, a genuine departure from R0261's/R0262's/R0263's own
pattern (each required 12-50 legacy-test updates). Two pre-existing
tests probing the illegal An-direct mode (`0x4288`/`0x4688`) were
individually re-examined and confirmed to remain correctly out of
scope, not silently assumed unaffected.

## Sec 20.4 — unchanged

Remains not-yet-applicable.

## What remains deferred

CLR/NOT An-direct and PC-relative/immediate forms (illegal on real
hardware, permanently out of scope). Empirical proof of CLR's own
read-before-write behavior (deferred until a memory-mapped I/O device
model with distinguishable read/write failure or side-effect behavior
exists).
