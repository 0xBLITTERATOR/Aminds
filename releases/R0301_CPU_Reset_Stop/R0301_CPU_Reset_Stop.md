# Release R0301
## CPU RESET and STOP

**Release ID:** R0301
**Status:** FROZEN (2026-08-22 — Host-Side validation confirmed on Debian ARM64)
**Milestone:** CPU Architecture
**Manifest Version:** 1.3
**Roadmap Version:** 1.3

---

# 1. Purpose

R0301 implements `RESET` and `STOP` — the LAST two members of the
`0x4E70`-`0x4E77` reserved single-word-opcode sub-range this
codebase's own doc comments have tracked since early Releases. With
both frozen, that entire eight-value range (RESET, NOP, STOP, RTE,
`0x4E74` architecturally unassigned, RTS, TRAPV, RTR) is now 100%
complete. This is the sixty-second Release executed under the CPU
Release Optimization Protocol.

---

# 2. Architectural Rationale

**Both privileged**: reusing `enforce_supervisor_or_raise_privilege_
violation` (R0281) as their own literal first statement — the eighth
and ninth callers of that file-local helper.

**RESET's own real effect is fully out of this codebase's own
scope, disclosed explicitly**: on real hardware, RESET pulses the
external RESET line for connected peripherals for approximately 124
clock cycles — it does NOT reset the CPU's own internal state. Since
Aminds does not yet model any external bus or peripheral state
whatsoever (Manifest Sec 20.1/20.3), RESET's own handler has
genuinely nothing left to do beyond the privilege check and `pc`
advancement — this is not a shortcut, it is the FULL correct behavior
for the portion of RESET's own effect that lies within this
codebase's own current scope.

**STOP's own real effect is PARTIALLY out of scope, and this Release
implements exactly the portion that IS in scope**: STOP loads a new
full 16-bit `sr` from its own immediate operand (real, observable,
fully implemented and tested), then halts instruction fetching until
an interrupt or trace exception occurs. The "halt" half is inherently
unobservable in this codebase's own current execution model:
`am_cpu_execute_instruction` is a single per-call decode-and-execute
step, not a continuously-running loop (ADR-0006).

**This Release performs the SEVENTH "own regression opcode now real"
correction** (R0018, R0280, R0294, R0295, R0296, R0297, now R0301):
STOP's own opcode (`0x4E72`) had served as the canary since R0297.
With the entire `0x4E70`-`0x4E77` range now closed, no genuinely flat,
zero-operand-field opcode remains anywhere in this project's own
target instruction set — the canary moved to `DIVU.W Dy,Dx`
(`0x80C0`), independently corroborated by `test_cpu_or.c`'s own
already-existing `OPCODE_OR_OPMODE_011_SHAPE` regression constant,
which already treats this exact value as DIVU's own unclaimed
territory for a different reason.

---

# 3. Engineering Goal

Add two new opcode rows (`RESET`, `STOP`) closing out the
`0x4E70`-`0x4E77` reserved sub-range, and correct the two pre-existing
test files whose own canary opcode this Release makes real.

---

# 4. Scope

### Included

- 2 new opcode constant pairs (`AM_CPU_OPCODE_RESET_MASK`/`MATCH`,
  `AM_CPU_OPCODE_STOP_MASK`/`MATCH`)
- 2 new private handlers (`handle_reset`, `handle_stop`)
- 2 new table rows in `k_opcode_table`
- New test file `tests/machine/test_cpu_reset_stop.c` (20 checks)
- Correction of the canary opcode in `test_cpu_instruction_cycle.c`
  and `test_cpu_exception.c`, moving it from STOP (`0x4E72`) to
  DIVU.W Dy,Dx (`0x80C0`)

### Excluded

- `DIVU`/`DIVS`/`MULU`/`MULS` — the mnemonics this Release's own
  canary-opcode correction moved TO, deliberately still unimplemented
- Address Error, Interrupts/autovectoring — ADR-0009's own two
  remaining named candidates, unaffected by this Release
- Odd-address (Address Error) checking — unchanged posture
- Any change to `am_machine_step`, `am_machine.c`, or `am_machine.h`
  — zero diff, verified
- Interrupts, DMA, bus arbitration/contention, cycle-accurate timing
- The historical Amiga memory map
- A Machine Bus abstraction (ADR-0005's scope unchanged)
- Raspberry Pi 4 / bare-metal target work of any kind
- RESET's own external-bus effect and STOP's own "halt fetching"
  effect — both explicitly, permanently out of scope until (at
  earliest) the Machine Timing milestone provides a real instruction
  loop and bus model

---

# 5. Dependencies

R0281 (`enforce_supervisor_or_raise_privilege_violation`) — reused
verbatim as the literal first statement in both handlers. R0018/
R0280/R0294/R0295/R0296/R0297 — precedent for the "own regression
opcode now real" correction class this Release applies a seventh
time.

---

# 6. Inputs

- `CPU_MILESTONE_STATE.md`'s own standing candidate list (`RESET`-as-
  instruction/`STOP` named explicitly, with STOP's own canary-opcode
  role already noted since R0297)
- Direct cross-check against RTE's own already-frozen fixed-opcode
  shape and R0281's own already-proven privilege-check helper
- Motorola MC68000 Family Programmer's Reference Manual (Authorized
  Technical Ground Truth, Manifest Sec 4.3.1)

---

# 7. Outputs

- `RESET` and `STOP` correctly decoded and wired, both privileged
- `tests/machine/test_cpu_reset_stop.c` — 20 checks, all passing
- Two pre-existing test files corrected to use a genuinely
  unimplemented canary opcode (DIVU.W Dy,Dx)
- A passing static check confirming no dynamic allocation was
  introduced

---

# 8. Deliverables

```
include/aminds/
    am_cpu.h        (add 2 opcode constant pairs, inserted after
                     RTE's own block, before RTR's own block)

src/machine/
    am_cpu.c        (add 2 handlers adjacent to handle_rte; 2 table
                     rows; entry-count comment bump 1087 -> 1089)

tests/machine/
    test_cpu_reset_stop.c            (NEW FILE, 20 checks)
    test_cpu_instruction_cycle.c     (canary opcode corrected)
    test_cpu_exception.c             (canary opcode corrected)

CMakeLists.txt   (new test_cpu_reset_stop executable + verify target
                  wiring; COMMENT/echo wording updated)
```

`src/machine/am_machine.c`, `include/aminds/am_machine.h`,
`include/aminds/am_status.h`, `include/aminds/am_memory.h` /
`src/machine/am_memory.c`, `docs/adr/` (no new ADR), and every other
pre-R0301 test file are explicitly NOT in this list.

---

# 9. Acceptance Criteria

R0301 is considered complete when:

- `aminds_machine` and all test executables build successfully under
  the same warnings-as-errors configuration established in R0001;
- all 20 new checks pass;
- all other prior test suites continue to pass unchanged, INCLUDING
  the two corrected canary-opcode test files;
- `check_no_dynamic_allocation.sh` passes;
- `git diff` on `src/machine/am_machine.c`, `include/aminds/am_machine.h`,
  `include/aminds/am_status.h`, `include/aminds/am_memory.h` /
  `src/machine/am_memory.c` is empty;
- a dedicated test confirms RESET is a true no-op (every register
  completely unchanged) beyond the privilege check and `pc`;
- a dedicated test confirms STOP correctly loads the FULL `sr`
  (including the system byte) from its own immediate operand;
- dedicated tests confirm both mnemonics require Supervisor mode,
  correctly raising Privilege Violation (vector 8) otherwise;
- a dedicated test confirms STOP's own privilege check runs BEFORE
  its own immediate word is ever read;
- `test_cpu_instruction_cycle.c` and `test_cpu_exception.c` both
  continue to pass using the corrected DIVU.W Dy,Dx canary opcode.

### Note: sixty-second consecutive Release, seventh canary-opcode correction, one self-caught test bug

An early test placed RESET's own opcode at address `0x20`, which
numerically collides with vector 8's own table entry address
(`8*4=32=0x20`) — the classic "opcode address collides with data
written elsewhere" planning mistake this codebase has hit several
times before (R0279, R0288). Caught on the first test run (two
failures pointed directly at the collision) and corrected by moving
the opcode to `0x120`. All 20 checks passed after that one
correction.

---

# 10. Observable Result

Running `cmake --build build --target verify` prints the results of
every prior Release's checks plus `test_cpu_reset_stop`'s own 20
checks, all passing. Given `cpu->sr = AM_CPU_SR_SUPERVISOR`: executing
`RESET` leaves every register completely unchanged except `pc`
(advances by 2). Given `cpu->sr = AM_CPU_SR_SUPERVISOR` and an
immediate operand of `0x271F`: executing `STOP #$271F` leaves
`cpu->sr = 0x271F` exactly, `pc` advances by 4.

---

# 11. Validation

- **Host-Side Automated Validation:** `test_cpu_reset_stop` (see
  Section 9) and the full regression suite, plus
  `check_no_dynamic_allocation.sh`.
- **Bare-Metal Target Validation:** Not applicable — see
  `target/NOT_APPLICABLE.md`.

Full detail in `specs/validation_strategy.md`.

---

# 12. Gate Evaluation

- Gate 0 — Release Planning (direct cross-check against RTE's own
  already-frozen fixed-opcode shape and R0281's own already-proven
  privilege-check helper)
- Gate 1 — Specification Approval
- Gate 2 — Architecture Review (no new ADR — see `docs/README.md`)
- Gate 3 — Implementation Readiness
- Gate 4 — Dual-Layer Validation (Host-Side satisfied; Bare-Metal
  Target Not Applicable to this Release, per Section 11) — 20 checks
  passed after one self-caught test-bug correction; full `verify`
  target confirmed zero regressions across every other prior suite,
  including the two corrected canary-opcode test files
- Gate 5 — Release Freeze

---

# 13. Freeze Conditions

As every prior Release: all acceptance criteria satisfied, validation
evidence recorded, documentation updated, all deliverables committed.

---

# 14. Out of Scope

DIVU/DIVS/MULU/MULS. RESET's own external-bus effect. STOP's own
"halt fetching" effect. Address Error, Interrupts/autovectoring.
Odd-address checking. No change to `am_machine_step`/`am_machine.c`/
`am_machine.h`. No DMA, bus arbitration, or cycle timing beyond what
already exists. No historical Amiga memory map. No Machine Bus. No
Raspberry Pi 4 / bare-metal target work.

---

# 15. Next Release

Not fully prescribed by this document. Per the Release Optimization
Protocol, the next Release's own scope will be determined from the
actual repository state at that time. Standing candidates: `DIVU`/
`DIVS`/`MULU`/`MULS` (DIVU's own opcode is now the active canary,
anticipating an eighth correction whenever this arrives), MOVEM,
MOVEP, Address Error (vector 3), Interrupts/autovectoring (blocked
until the Machine Timing milestone).

---

# 16. Release Directory Structure

Follows the Manifest's Standard Release Directory Structure (Sec 30.2):

```
releases/
└── R0301_CPU_Reset_Stop/
    ├── R0301_CPU_Reset_Stop.md
    ├── specs/
    │   ├── reset_stop_semantics.md
    │   ├── accuracy_classification.md
    │   └── validation_strategy.md
    ├── tests/
    │   └── README.md
    ├── host/
    │   └── validation_report_template.md
    ├── target/
    │   └── NOT_APPLICABLE.md
    ├── docs/
    │   └── README.md
    └── src/
        └── README.md
```
