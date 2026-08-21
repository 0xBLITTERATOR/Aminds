# Technical Specification — Accuracy Classification
Release: R0244_CPU_Bit_Manipulation_Immediate

## Objective
State this Release's Accuracy Classification explicitly, per Manifest
Sec 17.6, and confirm what this Release requires relative to R0243.

## Selected level: Functional Accuracy

Unchanged from every prior Release. R0244 reproduces `BTST`/`BCHG`/
`BCLR`/`BSET #<data>,Dn`'s correct documented *effect*, for the
immediate bit-number, Dn-destination form.

## Sec 20.3 — unchanged argument, re-verified

`am_cpu_execute_instruction` remains individually, host-test-invoked
only. Four new table rows are internal decode extensions - ADR-0006
stands, re-verified via an empty `git diff` on `am_machine.c`/
`am_machine.h`.

## Sec 20.2 — a genuinely new failure mode, re-confirmed facts

**A genuinely new failure mode confirmed with a dedicated test per
mnemonic**: the extension-word read can fail, the first fallible
operation Bit Manipulation has ever had (R0243's own register form is
guaranteed to succeed). A dedicated test proves `cpu` is left
completely unchanged on this failure.

**The modulo-32 bit-number wrap re-confirmed at this form too**, not
assumed to carry over from R0243's own register form merely because
the underlying arithmetic (`bit_number % 32`) is textually identical —
a dedicated test per mnemonic re-derives the same proof independently.

**Non-collision with the register form re-confirmed by direction of
`pc` advancement**, not just by successful decode: the dedicated
regression checks `pc` advances by exactly 2 (the register form's own
value) when a register-form opcode is presented, positively
distinguishing which handler ran rather than merely checking the
instruction didn't error.

**Zero test-authoring bugs across four simultaneously-extended
files** — every test address was pre-planned into a sequential range
before any test was written.

## Sec 20.1 / 20.4 — unchanged

This form's own extension-word read goes through `am_memory_read16`,
ADR-0005's "CPU↔Memory only" scope unchanged (the destination itself
is still a register, never Memory). Sec 20.4 remains not-yet-
applicable.

## What remains deferred

Every Memory `<ea>` destination form (bit number modulo 8); every
other `0000`-prefixed instruction.
