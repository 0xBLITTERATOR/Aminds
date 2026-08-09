# Technical Specification — Condition Code Register
Release: R0005_CPU_Instruction_Decoding

## Objective
Formalize the N/Z/V/C bit masks this Release introduces as real code,
and explain why X remains deferred.

## Layout (unchanged from R0003)

R0003's `cpu_register_model.md` already documented the CCR's bit
layout within the low byte of `sr`: bit 4 = X, bit 3 = N, bit 2 = Z,
bit 1 = V, bit 0 = C. That document is frozen and not edited here; this
spec gives four of those five bits their first real, code-level
representation.

## New masks

```c
#define AM_CPU_SR_N ((uint16_t)0x0008u)
#define AM_CPU_SR_Z ((uint16_t)0x0004u)
#define AM_CPU_SR_V ((uint16_t)0x0002u)
#define AM_CPU_SR_C ((uint16_t)0x0001u)
```

Named masks over the existing plain `uint16_t sr` field — not C
bitfields, for the same determinism/reproducibility reason
(`cpu_register_model.md`, Manifest Sec 4.4) already applied to
`AM_CPU_SR_TRACE`/`SUPERVISOR`/`IPL_MASK`.

## Why X is still not defined

R0003 and R0004 both deferred the entire CCR because "no instruction
in this Release sets or reads them." R0005 gives N/Z/V/C real code
because MOVEQ's documented effect genuinely sets/clears all four. X is
not part of MOVEQ's documented effect at all — no line of
`handle_moveq` references bit 4, in either direction. Applying the
project's own precedent test consistently means deferring `AM_CPU_SR_X`
specifically, not the whole CCR, until an instruction that actually
reads or writes it exists (e.g. `ADDX`/`SUBX`/`NEGX`, which use X as an
extend bit for multi-precision arithmetic) — a decision confirmed
explicitly with the project owner during this Release's planning
rather than assumed.

`tests/machine/test_cpu_moveq.c` still verifies X's behavior
(`test_moveq_leaves_x_unaffected_when_set`/`_when_clear`), using a
local, test-file-private literal (`TEST_SR_BIT_X = 0x0010`) rather than
a public constant — the bit's existence and position are certain and
already documented; only a public, code-level name for it is deferred.
