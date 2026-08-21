# Technical Specification — Accuracy Classification
Release: R0243_CPU_Bit_Manipulation_Register

## Objective
State this Release's Accuracy Classification explicitly, per Manifest
Sec 17.6, and confirm what this genuinely new instruction family
requires relative to every prior Release.

## Selected level: Functional Accuracy

Unchanged from every prior Release. R0243 reproduces `BTST`/`BCHG`/
`BCLR`/`BSET Dn,Dn`'s correct documented *effect* — bit-level
test/complement/clear/set with a pre-modification-value Z flag — for
the register bit-number, Dn-destination form.

## Sec 20.3 — unchanged argument, re-verified

`am_cpu_execute_instruction` remains individually, host-test-invoked
only. Four new table rows are internal decode extensions - ADR-0006
stands, re-verified via an empty `git diff` on `am_machine.c`/
`am_machine.h`.

## Sec 20.2 — the first mnemonic family with a non-"result==0" Z definition

**Z is confirmed to reflect the tested bit's own PRE-modification
value, not the post-modification result** — proven by dedicated tests
per mnemonic that poison Z beforehand and confirm it flips to the
CORRECT value even when BCHG/BCLR/BSET simultaneously modify the
destination in the same handler call, ruling out an implementation
that might accidentally compute Z from the already-modified register.

**N, V, C confirmed entirely unaffected**, re-derived from the
Programmer's Reference Manual's own explicit statement rather than
assumed by omission (i.e., not merely "the handler never writes
those bits," but a dedicated test that poisons all three beforehand
and confirms they survive unchanged).

**Modulo-32 bit-number wrap re-confirmed, not assumed** — a dedicated
test per mnemonic uses bit-number 33 and confirms it wraps to bit 1,
re-deriving the "modulo operand length" rule from the Programmer's
Reference Manual explicitly rather than assuming modulo 8 (the Memory
`<ea>` destination's own rule, out of this Release's own scope).

**Same-register source/destination proven correct** — `BTST/BCHG/
BCLR/BSET D0,D0` computes correctly when the SAME register supplies
both the bit-number source and the tested/modified destination value,
confirmed with a dedicated test per mnemonic rather than assumed to
"just work" from the general case.

**Zero test-authoring bugs across four new files opened
simultaneously** — every test address was pre-planned into a
sequential range before any test was written.

## Sec 20.1 / 20.4 — unchanged

This Release's own register-to-register form has NO Memory access at
all — ADR-0005's "CPU↔Memory only" scope is trivially unaffected (no
Memory calls exist in any of the four handlers). Sec 20.4 remains
not-yet-applicable.

## What remains deferred

The immediate bit-number form; every Memory `<ea>` destination form
(bit number modulo 8); every other `0000`-prefixed instruction.
