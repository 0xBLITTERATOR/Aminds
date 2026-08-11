# Technical Specification — Validation Strategy
Release: R0022_CPU_Program_Control_Bsr_Rts

## Objective
Define how this Release is validated, consistent with the Manifest's
Dual-Layer Validation Strategy (Sec 34.3), given that this Release
introduces no target-hardware code.

## Host-Side Automated Validation

`tests/machine/test_cpu_bsr_rts.c` (new file, 61 checks):

**`am_cpu_get_a7`/`am_cpu_set_a7` (new public API, dedicated
coverage):** user-mode and supervisor-mode resolution for both the
getter and setter, confirming the untouched register stays untouched
in each case; NULL-cpu, NULL-out-value, and uninitialized-cpu
rejection for both functions.

**BSR:** byte-form and word-form push-and-branch, with the pushed
value independently checked via `am_memory_read32`; supervisor-mode
stack selection (with the user stack proven untouched); the push
failure path (`usp`/`ssp` underflow) and the extension-word-read
failure path, both confirmed via full `memcmp` to leave `cpu`
completely unmodified; full register isolation (`poison_registers`,
with `usp`/`ssp` overridden to a valid value where the operation must
succeed); `sr` byte-identical before and after; determinism across
instances (including the pushed stack byte content, not just `cpu`
state).

**RTS:** pop-into-pc for both user and supervisor mode; the pop
failure path (out-of-range `usp`); full register isolation; `sr`
preservation; determinism.

**The round trip:** `test_bsr_then_rts_round_trip_restores_flow` -
execute a real BSR, then a real RTS on the same `cpu`/`memory` pair,
confirming both `pc` and the active stack pointer return to *exactly*
their pre-call values. The single strongest correctness statement this
Release makes - see `accuracy_classification.md`.

## The three planned corrections

- `test_cpu_bra.c`'s and `test_cpu_bcc.c`'s own
  `test_..._does_not_misdecode_bsr_shaped_opcode` are both updated in
  place: `0x6100` now asserts `AM_OK` plus the real push/branch effect
  (`pc`, `usp`, and the pushed stack value all checked), instead of
  `AM_ERROR_OPCODE_NOT_IMPLEMENTED`.
- `test_cpu_instruction_cycle.c`'s own
  `test_unimplemented_opcode_is_rejected_atomically` keeps its name
  and its purpose (proving atomic rejection of a legal-but-undecoded
  opcode) but swaps its example opcode from RTS (`0x4E75`, now real)
  to `TRAP #0` (`0x4E40`, still genuinely unimplemented and unrelated
  to the CPU Architecture milestone's own near-term scope). This is a
  different sub-case from every prior "own regression opcode now
  real" correction - the test's assertion was never actually ABOUT
  RTS, so the fix is "use a different example," not "assert the new
  real effect." See `bsr_rts_semantics.md` for the full distinction.

## Regression validation

All fourteen other prior test files require **zero source edits** -
verified via `git diff --stat` showing no changes. Only
`test_cpu_bsr_rts.c` (new file), `test_cpu_bra.c`, `test_cpu_bcc.c`,
and `test_cpu_instruction_cycle.c` (three planned corrections) show
diffs.

Total: 1190 checks passing across all eighteen suites.

## Static architectural check

`tests/check_no_dynamic_allocation.sh` (unchanged since R0002)
automatically covers the new R0022 code.

## Bare-Metal Target Validation

Not applicable to this Release. See `../target/NOT_APPLICABLE.md`.

## `am_machine.c`/`am_machine.h` — re-verified zero diff

ADR-0006 (R0004) still holds, 20th consecutive Release.

## The property requiring hand-verification beyond automated testing

Per this Release's own Verification plan, the commit-only-after-success
ordering in both `handle_bsr` and `handle_rts` was hand-traced during
Gate 4 against the source code directly (not just against the passing
tests), confirming no `cpu` field is written before the corresponding
Memory access has already returned `AM_OK` - the same "don't just
trust that it compiles and passes" discipline every prior
boundary-matrix or ordering-sensitive Release has applied, here
applied to a write-ordering property rather than a numeric one.
