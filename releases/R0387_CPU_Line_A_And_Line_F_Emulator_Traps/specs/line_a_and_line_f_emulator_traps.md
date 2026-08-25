# Specification — Line 1010 and Line 1111 Emulator Traps

## S-1 — The two lines trap; they are not undecoded

Every opcode with bits 15–12 equal to `1010` takes vector **10**
($028). Every opcode with bits 15–12 equal to `1111` takes vector
**11** ($02C). All 4,096 of each. **MC68000 User's Manual §6.3.6** and
**Table 6-2**.

This is normative, not a coverage target. Reporting an error status for
these patterns is a defect, not an absence.

## S-2 — The frame is the group-2 frame, PC unadvanced

Six bytes: PC at SSP+2, pre-exception SR at SSP+0. The pushed PC is the
**faulting instruction's own address** — the instruction never begins
executing its effect, so the shape is ILLEGAL's (R0279), not TRAP's.
SR becomes `(old_sr | SUPERVISOR) & ~TRACE`.

## S-3 — The entry cost is a DERIVED convention, and must stay labelled

**Table 8-14 has no row for either vector.** The published 34 (4/3) is
Illegal Instruction's tabulated cell, adopted on §6.3.6's statement
that the processing is the same shape, and corroborated — never
established, per R0367 S-6 — by the reference corpus at 5,000/5,000.

If a primary source is later found that tabulates these rows, **that
source wins.** The comment in `timing_exception_entry_cell` says so at
the cell, so the convention cannot quietly harden into a fact.

## S-4 — Normative: a test's "undecoded opcode" must be derived

A test needing an opcode the dispatcher rejects **must obtain it by
asking the dispatcher**, never by naming a constant.

Two tests hard-coded `0xA000` and both broke here, correctly. The
reasoning behind the constant was sound when written and expired
without warning, because **every opcode this model does not decode
today is one it is supposed to decode in the end**. A derived sentinel
cannot expire; it can only run out, and when it does the test should be
deleted rather than repaired.

## S-5 — Normative: an instrument may not drop a case silently

Any case an instrument cannot parse **must be counted, and the count
printed unconditionally** — including when it is zero.

`am68k_vectors.c` skipped five MOVEM.l cases for releases because
`MAX_RAM` was smaller than the corpus's largest case, and no output
said so. A dropped case leaves the denominator, so every percentage
above it is quietly wrong. Raising the constant fixes today; printing
the count is what makes the next such gap visible the day it opens.
