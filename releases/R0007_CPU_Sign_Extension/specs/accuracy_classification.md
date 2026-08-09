# Technical Specification — Accuracy Classification
Release: R0007_CPU_Sign_Extension

## Objective
State this Release's Accuracy Classification explicitly, per Manifest
Sec 17.6, and confirm what changes and what stays the same relative to
R0006.

## Selected level: Functional Accuracy

Unchanged from R0003-R0006. R0007 reproduces EXT.W/EXT.L's correct
documented *effect* — not real bus-cycle timing.

## Sec 20.3 — unchanged argument, re-verified

`am_cpu_execute_instruction` remains individually, host-test-invoked
only. The two new table rows and handlers are an internal decode
extension, not a timing or scheduling change — ADR-0006 stands (5th
consecutive Release re-verifying `am_machine.c`/`am_machine.h`'s empty
git diff).

## Sec 20.2 — a new distinction: flag-computation width vs. stored-value width

R0006 gave CLR.L its own Sec 20.2 callout for a fixed-vs-data-dependent
CCR outcome. **R0007's EXT.W introduces a different, equally
non-obvious distinction: the value condition codes are computed from
is not the same width, and can differ in numeric value, from what
actually gets written to the register.** EXT.W's N/Z reflect the
16-bit word result; the register write touches only 16 of 32 bits,
leaving the other 16 as stale prior data that must never leak into
either flag test. This is the first instruction in the project where
"what changes" and "what the flags reflect" require deliberately
separate computation — see `ext_semantics.md` for the exact mechanism
and why a naive `set_nz_flags(cpu, cpu->d[reg])` after the store would
be wrong. `test_cpu_ext.c`'s `test_ext_w_preserves_upper_word_exactly`
and the N/Z boundary tests make this property explicit and tested, not
merely implied by code-path reuse.

EXT.L has no such distinction — full 32-bit result, ordinary
`set_nz_flags` usage, same shape as CLR.L/NOT.L/SWAP.

## Sec 20.1 / 20.4 — unchanged

Both instructions are register-only; the opcode fetch itself continues
through `am_memory_read16`, ADR-0005's "CPU↔Memory only" scope
unchanged (neither handler touches `memory`). Sec 20.4 remains
not-yet-applicable.

## What remains deferred

EXTB.L (MC68020+, architecturally absent from this project's target
CPU); any memory-addressing-mode instruction; `AM_CPU_SR_X`; odd-`pc`
Address Error checking.
