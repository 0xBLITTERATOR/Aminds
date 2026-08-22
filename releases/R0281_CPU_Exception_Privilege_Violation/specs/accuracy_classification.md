# Technical Specification — Accuracy Classification
Release: R0281_CPU_Exception_Privilege_Violation

## Objective
State this Release's Accuracy Classification explicitly, per Manifest
Sec 17.6.

## Selected level: Functional Accuracy

Unchanged from every prior Release. R0281 reproduces Privilege
Violation's correct documented *effect* on the one instruction
(`RTE`) currently implemented that requires it.

## Sec 20.2 — closing a gap this codebase has carried, honestly documented, since R0279

`handle_rte`'s own doc comment and `releases/R0279_CPU_Exception_
Illegal_Instruction/specs/accuracy_classification.md` both explicitly
flagged RTE's missing privilege enforcement as a real, tracked
limitation — not hidden, but also not yet closed, across R0279 and
R0280. This Release closes it, honoring the commitment R0279's own
documentation made ("explicitly deferred to its own future Release
per ADR-0009's own Future Implications section").

## Why RTE-only is the correct scope, not a partial/incomplete one

A thorough Gate 0 research pass confirmed RTE is the ONLY privileged
instruction (of the real MC68000's own eight-instruction privileged
list) implemented anywhere in this codebase. Scoping this Release to
"enforce on RTE, introduce a reusable helper" is therefore not an
artificially narrow slice of a larger already-buildable feature — it
is the complete, currently-realizable scope of "privilege enforcement"
given what else exists. The helper's own file-local visibility is a
direct, honest reflection of this: it has exactly one caller today,
and is documented as needing promotion to shared visibility only when
a second caller (a second privileged instruction) is actually built.

## The regression-correction risk, and why it was caught before any test ran

Adding real enforcement to an already-tested opcode (RTE) is exactly
the kind of change that can silently break existing passing tests
without anyone noticing until a random future Release's own `verify`
run mysteriously fails for an unrelated reason. This was avoided by
direct test-by-test inspection during Gate 0 (a dedicated background
research pass specifically tasked with identifying every RTE call
site across the test tree and checking each one's own pre-call
Supervisor state) rather than by writing the enforcement first and
discovering breakage via a failing `verify` run. Six sites were
identified and corrected; two additional sites (both round-trip tests
that execute ILLEGAL/TRAP before RTE) were confirmed to already have
Supervisor set by the time RTE runs, requiring no change — this
distinction is not accidental but a matter of correctly tracing each
test's own state, not a blanket "add Supervisor everywhere" patch.

## What remains deferred, stated honestly

- **Enforcement on the other seven privileged instructions.** None
  exist in this codebase yet; each will need this same enforcement
  added when it is eventually implemented — the helper exists and is
  ready, but is not wired to anything but RTE today.
- **Address Error, Interrupts/autovectoring.** ADR-0009's own two
  remaining named candidates, each requiring machinery (alignment
  checking, a timing model respectively) this Release does not
  introduce.

## Sec 20.3 — unchanged argument, re-verified

`am_cpu_execute_instruction` remains individually, host-test-invoked
only. This Release adds zero new dispatch-table rows — a purely
internal behavioral change to an already-dispatched handler.
Re-verified via an empty `git diff` on `am_machine.c`/`am_machine.h`.

## Sec 20.4 — unchanged

Remains not-yet-applicable.
