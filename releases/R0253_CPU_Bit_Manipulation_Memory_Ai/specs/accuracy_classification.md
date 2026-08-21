# Technical Specification — Accuracy Classification
Release: R0253_CPU_Bit_Manipulation_Memory_Ai

## Objective
State this Release's Accuracy Classification explicitly, per Manifest
Sec 17.6, and confirm what this Release requires relative to R0244.

## Selected level: Functional Accuracy

Unchanged from every prior Release. R0253 reproduces `BTST`/`BCHG`/
`BCLR`/`BSET Dn,(An)`'s correct documented *effect*, for the register
bit-number source, Address Register Indirect destination form.

## Sec 20.3 — unchanged argument, re-verified

`am_cpu_execute_instruction` remains individually, host-test-invoked
only. Four new table rows are internal decode extensions - ADR-0006
stands, re-verified via an empty `git diff` on `am_machine.c`/
`am_machine.h`.

## Sec 20.1 — the FIRST Memory `<ea>` destination form for this family, proven with dedicated dispatch tests

**A dedicated two-sided non-collision test per mnemonic proves the
mode field genuinely discriminates the Dn destination from the Memory
destination** - the Dn-form-shaped opcode is exercised with its own
address register deliberately pointed at an INVALID address (one byte
past `AM_MEMORY_INTERIM_SIZE`), confirming the instruction still
succeeds (proving Memory was never touched by the Dn handler); the
Memory-shaped opcode is exercised with its own would-be Dn destination
holding a DIFFERENT bit pattern than the memory byte, confirming the
instruction's own effect tracks the memory byte and not the register.
Testing only one direction could not rule out a decode bug where one
form's own real opcode accidentally falls through to the other form's
own handler.

## Sec 20.2 — bit-number modulus genuinely re-derived, not assumed to transfer

**Modulo 8 (not 32) proven with a dedicated test using a bit-number
value that only wraps meaningfully under the new modulus** (`9`: `9 %
8 = 1` vs. `9 % 32 = 9`, genuinely different results) - re-confirming
this Release's own re-derivation from Musashi's own `btst,8,r`-family
handlers, not an assumption that R0243's own modulo-32 formula simply
carries over because the register-source-holds-the-bit-number
mechanic looks identical.

**BTST's own first-ever fallible operation, and BCHG's/BCLR's/BSET's
own genuine read-modify-write, proven with dedicated failure-path
tests per mnemonic** - pointing the address register at an address one
byte past `AM_MEMORY_INTERIM_SIZE` and confirming both the correct
error code AND a completely unchanged cpu state, matching the
"commit only after every fallible step succeeds" discipline this
project's own Memory-accessing handlers have followed since R0230.

**Zero test-authoring bugs** - all 72 new checks passed on the first
build/test run across all four extended files.

## Sec 20.4 — unchanged

Remains not-yet-applicable.

## What remains deferred

Every other Memory `<ea>` addressing mode for Bit Manipulation. The
immediate-bit-number form's own Memory `<ea>` destination.
