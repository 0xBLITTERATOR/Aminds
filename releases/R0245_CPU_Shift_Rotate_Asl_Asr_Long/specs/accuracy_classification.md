# Technical Specification — Accuracy Classification
Release: R0245_CPU_Shift_Rotate_Asl_Asr_Long

## Objective
State this Release's Accuracy Classification explicitly, per Manifest
Sec 17.6, and confirm what this genuinely new instruction family
requires relative to every prior Release.

## Selected level: Functional Accuracy

Unchanged from every prior Release. R0245 reproduces `ASL`/
`ASR #<data>,Dn`'s correct documented *effect*, for the quick-
immediate count, Dn-destination, `.L`-size-only form.

## Sec 20.3 — unchanged argument, re-verified

`am_cpu_execute_instruction` remains individually, host-test-invoked
only. Two new table rows are internal decode extensions - ADR-0006
stands, re-verified via an empty `git diff` on `am_machine.c`/
`am_machine.h`.

## Sec 20.2 — a genuinely new CCR shape, and a genuine bug caught before freeze

**V and C proven to CAN both be set together for ASL, a genuinely
different outcome from ADDQ's own R0225 finding** — proven with a
dedicated test (`D0 = 0x80000000`, `ASL.L #1,D0`) rather than assumed
to mirror ADDQ's own "never both set" fact merely because both
mnemonics share the same quick-data field shape.

**ASR's own V-always-clear rule re-confirmed via direct Musashi
inspection**, not assumed from the general "arithmetic operations can
overflow" intuition — a dedicated test poisons V beforehand and
confirms it clears regardless of the operand.

**ASR's own sign-extension implemented explicitly, not via a raw
signed right-shift operator** — avoiding C's own implementation-
defined behavior for right-shifting negative signed values, matching
this project's own established carefulness (e.g. the explicit
`int64_t`-intermediate additions used throughout every Displacement-
style effective-address computation).

**A genuine bug caught and fixed during Gate 4**: the MATCH constants
were initially derived with the quick-count field baked in instead of
wildcarded to 0, causing every opcode built via the standard
`MATCH | (field << 9) | dst` idiom to never match the dispatch table.
Caught by the FIRST test run (not a boundary case — the most basic
"returns AM_OK" check failed for every single test), diagnosed via a
standalone scratch C reproduction, and fixed before any release
documentation was written. This is explicitly the kind of bug the
project's own Gate 4 dual-layer validation exists to catch.

## Sec 20.1 / 20.4 — unchanged

Neither handler performs any Memory access at all - ADR-0005's
"CPU↔Memory only" scope is trivially unaffected. Sec 20.4 remains
not-yet-applicable.

## What remains deferred

`.B`/`.W` sizes; the register-count form; LSL/LSR, ROXL/ROXR, ROL/ROR;
every Memory `<ea>` destination form.
