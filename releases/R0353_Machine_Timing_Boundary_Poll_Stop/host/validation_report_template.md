# R0353 — Host-Side Validation Report

**Platform:** Debian ARM64 (host development environment)
**Date:** 2026-08-24
**Gate:** 3 — Acceptance Test Definition and Implementation. The numbers
below are Gate-4-style measurements taken by the implementing session so
that Gate 4 has something to reproduce rather than something to
discover; **Gate 4 itself remains a separate, explicit step**, and this
Release is NOT frozen (Gate 5 is separate again).
**Model in force:** Opus, via the `gate-new-mechanism-implementation`
subagent — the escalation ADR-0015 Decision 10's new CPU state (`stopped`)
keeps under the Gate Model Policy's rule 13, extending R0352's recorded
mechanism to the second half. No fallback was observed or engaged.

## Build

```
$ rm -rf build_g3
$ cmake -S . -B build_g3 -DCMAKE_BUILD_TYPE=Debug     # rc 0
$ cmake --build build_g3 --target verify              # rc 0
```

- **0 `warning:` lines, 0 `error:` lines.** (`-Wall -Wextra -Werror` is
  on for every target, so a warning could not have produced rc 0.)
- **23,797 `[PASS]` lines.**
- **0 `[FAIL]` lines.**
- **118 suite "ALL CHECKS PASSED" banners** (117 before, plus the new
  suite).

### The count reconciles exactly

```
23,659   R0352's measured baseline (re-measured at this Release's start, rc 0)
  + 135  tests/machine/test_machine_boundary_poll.c        (new suite)
  +   3  tests/machine/test_cpu_timing_exposure.c          (86 -> 89 checks)
-------
23,797
```

### First-run result

Two checks failed on the first run of the new suite, both **genuine
test-authoring bugs in this Release's own new code**, recorded rather
than silently corrected — see `tests/README.md` and `docs/README.md`
Sec 3. Every other check in the new suite passed on its first run.

A third failure followed, in the frozen `test_cpu_timing_exposure.c`,
and was **not** a test-authoring bug: it is the one unforeseen
frozen-suite revision this Release makes, with its cause recorded in
`docs/README.md` Sec 1.

## The measurement the specification asked to be verified

`specs/boundary_poll_stop_semantics.md` Sec 6 pins the granted-cycle
count of a wired interrupt entry. Verified against the real body of
`am_cpu_raise_exception`, on a composed machine with its bus attached,
before the number was relied on anywhere:

```
GRANTED word cycles during entry                = 5
CCK consumed by the entry's own bus cycles      = 10
X-C7 documented total                           = 44 clocks = 22 CCK
boundary remainder charged                      = 22 - 10 = 12 CCK
clause (ii) step total, from an EVEN boundary   = 22 CCK
clause (ii) step total, from an ODD boundary    = 23 CCK (one parity denial)
clause (i) step total                           = 1 CCK
```

**The specification's granted-cycle arithmetic is correct and needs no
recomputation.** One label in the same sentence is not: the real access
split is `(2/3)`, not `(4/3)`, and the shortfall against the published
`(5/3)` is **three reads from two causes**, not one. Registered as
exception-list entry **X-P16** and asserted in the suite. Full reasoning
and the correction carried forward for Francesco: `docs/README.md`
Sec 2. X-C7's published `44(5/3)` and the 22-CCK documented charge are
unchanged by this.

## Documentation conventions (CPU_MILESTONE_STATE.md's own checklist)

- **MASK/MATCH derivation:** **not applicable** — R0353 decodes no new
  opcode and adds no dispatch row. `AM_CPU_OPCODE_STOP_MASK`/`_MATCH`
  (`0xFFFF`/`0x4E72`) are R0301's, unchanged; the interrupt entry is
  reached from the machine's poll, not from a decode.
- **CCR formula:** **not applicable, and deliberately so.** All five CCR
  bits (X/N/Z/V/C) are untouched throughout an interrupt entry — the
  entry writes only the system half of `sr` (Supervisor set, Trace
  clear, mask ← acknowledged level). That is R0324's existing, frozen
  behaviour, **reused unchanged**, not newly derived. `handle_stop`
  writes the whole `sr` from its immediate operand, also R0301's,
  unchanged.
- **Fallible-operation count:**
  - `am_chipset_ipl` — **0** fallible operations (argument validation
    only; a plain field read).
  - `am_machine_step`, clause (ii) path — **3**: `am_chipset_ipl`,
    `am_cpu_request_autovector_interrupt`,
    `am_bus_instruction_boundary`, plus `am_bus_settle` on the entry's
    own failure branch. Every one has its status checked; none is
    discarded.
  - `am_machine_step`, clause (i) path — **2**: `am_chipset_ipl` and
    `am_bus_elapse`.
  - `am_cpu_request_autovector_interrupt` — **1**, unchanged
    (`am_cpu_raise_exception`). The two statements R0353 adds after the
    mask update (`stopped` clear, X-C7 publish) are **both
    infallible**, which is why they can sit after the commit point
    without a new failure path.
- **A7 aliasing:** **not applicable to the new code, and load-bearing
  that it is.** The entry's frame push targets `ssp` **explicitly**,
  never through `am_cpu_get_a7`/`am_cpu_set_a7`, because an exception
  raised from user mode must still target `ssp` — R0279's distinction,
  reused verbatim through the composed `am_cpu_raise_exception`. R0353
  adds no A7 access of any kind.
- **PC advancement:**
  - clause (ii): `pc` receives the vector's handler address; the
    **pre-entry** `pc` is pushed verbatim, with no adjustment (there is
    no instruction length to account for). The boundary poll satisfies
    ADR-0012's stated-but-unenforceable caller precondition naturally,
    because a step polls at an instruction boundary with `pc` already
    pointing at the next instruction. Asserted from storage.
  - clause (i): `pc` does not advance at all — a halted CPU is never
    offered an instruction. Asserted byte-for-byte across ten steps.
  - `handle_stop`: `pc += 4` (opcode word + immediate), R0301's,
    unchanged — the CPU halts **at** the next instruction.
- **Test/check counts:** new suite **135 checks** in 11 functions (the
  validation strategy's 8 behavioural tests across 10 functions, plus 1
  argument-validation function); revised frozen suite **86 → 89**; total
  **23,797 `[PASS]`**, 0 `[FAIL]`.

## Structural checks (ADR-0015 Decision 13; spec Sec 5(c))

```
$ bash tests/check_bus_discipline.sh
  [PASS] am_cpu.c contains zero calls to am_memory_storage_* ...
  [PASS] am_chipset.c contains zero references to am_cpu ...
```

The second is this Release's own obligation discharged mechanically:
`am_chipset_ipl` gives the chipset state without giving it any path to
`am_cpu_t`. Spec Sec 5(a) is asserted by test; Sec 5(b) is a code trace,
cited by line in `docs/README.md` Sec 4.

## No dynamic allocation

```
$ grep -rE '\b(malloc|calloc|realloc|free)\s*\(' src/machine/ src/hal/
(no matches)
```

## Zero-Diff Confirmation

```
$ git diff --stat -- include/aminds/am_memory.h src/machine/am_memory.c \
      include/aminds/am_status.h include/aminds/am_timing.h \
      src/machine/am_timing.c src/hal src/bootstrap docs .claude \
      MACHINE_TIMING_MILESTONE_STATE.md tests/check_bus_discipline.sh \
      tests/check_no_dynamic_allocation.sh
(empty)
$ git diff --stat -- tests/machine/test_machine_timed_bus.c \
      tests/machine/test_machine_skeleton.c \
      tests/machine/test_timing_master_clock.c
(empty)
$ git status --porcelain -- releases | grep -v R0353_Machine_Timing_Boundary_Poll_Stop
(empty)
```

All confirmed empty.

**ONE DECLARED EXCEPTION to the specification's zero-diff list**, and it
is the only one:

```
$ git diff --stat -- 'tests/machine/test_cpu_*.c'
 tests/machine/test_cpu_timing_exposure.c | 53 ++++++++++++++++++++++++++------
 1 file changed, 44 insertions(+), 9 deletions(-)
```

`specs/validation_strategy.md` pinned every `tests/machine/test_cpu_*.c`
at zero diff. That expectation did not survive contact with the
codebase: R0326's `test_the_interrupt_primitive_publishes_nothing`
asserts the ABSENCE of exactly the publication ADR-0015 Decision 10 and
`specs/boundary_poll_stop_semantics.md` Sec 2 require. One test
function is rewritten; nothing else in that file changed. Cause, full
reasoning and precedent: `docs/README.md` Sec 1 and `tests/README.md`.

Expected non-empty otherwise: `am_chipset.*`, `am_bus.*` (the reset line
only), `am_cpu.*`, `am_machine.*`, `CMakeLists.txt`, the new suite, and
this Release folder's own documents.

## Out-of-scope observation, unchanged

`CLAUDE.md` remains modified on disk from the same out-of-scope process
noted at R0328–R0352's own Gate 4 — the Machine Timing design-phase
model-override text, written during the milestone opening and never
committed. **Not touched by this Release, not reverted, and not bundled
into its commits** (confirmed: its diff contains no reference to R0353).

## Result

**Gate 3 PASS at the host-testing layer.** The boundary poll, clause
(ii), clause (i)'s stopped case, X-C7, the level-7 edge rule and the
structural confirmation are implemented and their eight acceptance
behaviours hold, at every number `specs/boundary_poll_stop_semantics.md`
Sec 6 declared binding. One specification label is corrected and carried
forward for ratification; one frozen test is revised with its cause
recorded; two test-authoring bugs are recorded. Bare-Metal Target
Validation is Not Applicable. **Gate 4 and Gate 5 remain separate,
explicit steps and are not performed here.**
