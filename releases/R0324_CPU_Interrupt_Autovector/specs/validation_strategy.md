# R0324 — Validation Strategy

## Gate 2's own two-pass review as pre-implementation validation

Before any code was written, ADR-0012 underwent TWO Opus architecture
reviews: an initial Gate 2 review producing the first draft, and an
independent verification review Francesco specifically requested,
focused on verifying (by tracing the actual code, not by argument)
that the intermediate CPU state between the composed `am_cpu_raise_
exception` call and the interrupt-mask update is genuinely
unobservable. This is validation performed at the specification level,
before Gate 3, per Manifest Sec 5.1's own "no code without
specification" rule — unusually thorough for this milestone's own
history, warranted by the release's own escalated Gate Model Policy
status.

## Required Host-Side Automated Validation (Gate 3 acceptance tests,
## written before implementation per Manifest Sec 5.5)

`tests/machine/test_cpu_interrupt.c`, covering, at minimum, every item
ADR-0012's own "Required validation coverage" Consequence names:

- **The boundary recognition matrix**: `(mask, level) → taken?`
  - `0/1` → taken
  - `1/1` → rejected
  - `1/2` → taken
  - `5/6` → taken
  - `6/6` → rejected
  - `6/7` → taken
  - `7/7` → taken (the ONLY row exercising the nonmaskable clause —
    every other "taken" row is satisfied by the ordinary `level >
    mask` comparison alone; this row must never be treated as
    redundant with `6/7`)
  - `7/1` → rejected
  - any mask against level `0` → rejected/no-op, with `cpu` AND
    `memory` confirmed byte-for-byte unchanged (`memcmp` against a
    saved copy, since level 0 is the value a future polling caller
    will present on the overwhelming majority of calls)
- **Pushed SR contains the PRE-interrupt mask**, tested with a
  NON-ZERO prior mask (existing exception tests use an all-zero mask;
  this is genuinely new coverage).
- **Final SR** carries the acknowledged level in bits 10-8, Supervisor
  set, Trace clear, and all five CCR bits (X/N/Z/V/C) preserved
  bit-for-bit, asserted field-by-field.
- **`out_taken`** correct on both the taken and not-taken paths.
- **Vector address** for all seven levels: `0x64`, `0x68`, `0x6C`,
  `0x70`, `0x74`, `0x78`, `0x7C`.
- **`pc` pushed with no adjustment** — the primitive performs none,
  unlike `handle_trap`.
- **Argument validation**: `NULL cpu`, `NULL out_taken`, uninitialized
  `cpu`, `interrupt_level` of 8 and 255.
- **Failure propagation**: a vector-read failure and a frame-write
  failure each leave `cpu` completely unchanged, return the failing
  status, set `*out_taken = 0`, and leave the interrupt mask
  UN-updated.
- **RTE round trip** restoring a NON-ZERO prior interrupt mask
  (verified absent from existing coverage at Gate 2) — confirms the
  entry/return pair is complete without any new RTE work.

## Explicitly NOT required for R0324 (deferred to Machine Timing)

Level 7 edge/transition detection; repeated presentation of the same
level or pending-request persistence; instruction-boundary polling
semantics; STOP-state exit; exception priority arbitration; the IACK
cycle; spurious/uninitialized interrupt vectors; device-vectored
interrupts. Writing tests for any of these now would require inventing
the mechanism they test, which is outside this Release's own scope.

## Immediate Full-Regression Check Before Declaring Complete

The full `verify` target must be run immediately after the
implementation change, per this project's own established "verify
before assuming, not after" discipline for changes touching the
exception machinery. Expected: zero regressions, since the change is
purely additive (one new primitive, zero modification to any existing
function) — but expectation is not evidence, and the run must actually
happen.

## Bare-Metal Target Validation

Not applicable — see `target/NOT_APPLICABLE.md`.

## Zero-Diff Confirmation

`git diff --stat` on `src/machine/am_machine.c`, `include/aminds/
am_machine.h`, `include/aminds/am_status.h`, `include/aminds/
am_memory.h` / `src/machine/am_memory.c`, and the entirety of
`src/hal/**` must be empty — the same check R0004/R0279/R0310/R0323
each ran to confirm isolation from the Machine/Memory/HAL layers.
