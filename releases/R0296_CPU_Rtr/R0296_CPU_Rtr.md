# Release R0296
## CPU Return and Restore Condition Codes (RTR)

**Release ID:** R0296
**Status:** FROZEN (2026-08-22 — Host-Side validation confirmed on Debian ARM64)
**Milestone:** CPU Architecture
**Manifest Version:** 1.3
**Roadmap Version:** 1.3

---

# 1. Purpose

R0296 implements `RTR` — Return and Restore Condition Codes. This is
the fifty-seventh Release executed under the CPU Release Optimization
Protocol.

---

# 2. Architectural Rationale

**Encoding**: fixed single-word opcode (`0x4E77`, MASK `0xFFFF`), the
same "exact match, no operand fields" shape NOP/RTS/RTE already
established, sitting in the `0x4E70`-`0x4E77` reserved single-word-
opcode sub-range this codebase's own doc comments have tracked since
early Releases.

**Semantics**: pops a 16-bit word from the stack (only its own LOW
BYTE is meaningful — the CCR: X/N/Z/V/C) and merges it into the LOW
byte of `sr`, leaving the HIGH byte (the "system byte": Trace/
Supervisor/IPL) completely untouched; then pops a 32-bit longword and
loads it into `pc`. The SAME 6-byte frame shape RTE's own `0x4E73`
already uses (word then longword), but interpreted differently
(partial `sr` merge, not a full replacement).

**RTR is UNPRIVILEGED, unlike RTE**: RTE explicitly targets `ssp`
directly (real hardware always pops an exception-return frame from
the supervisor stack). RTR carries no such constraint — it only ever
touches "the current stack," the same `am_cpu_get_a7`/`set_a7`
current-mode alias BSR/PEA/JSR/RTS already use unprivileged. This is
the THIRD genuinely different register-access pattern this codebase
has now catalogued for superficially similar "pop a return frame"
operations (RTE's own direct `ssp`; RTS's/now RTR's own current-mode
alias; MOVE USP's own direct `usp` field access), each verified
independently per R0279's own already-established discipline for
exactly this class of mistake — confirmed by a dedicated test that
deliberately poisons `ssp` and shows RTR succeeds anyway, using only
`usp`.

**This Release performs the FIFTH "own regression opcode now real"
correction this codebase has needed** (R0018, R0280, R0294, R0295,
now R0296): RTR's own opcode (`0x4E77`) had served as the canary value
since R0295. Replaced with `TRAPV` (`0x4E76`) — the sole remaining
fixed-value opcode in the same `0x4E70`-`0x4E77` reserved sub-range,
sharing RTR's own "no size/register/addressing-mode fields" stability.

---

# 3. Engineering Goal

Add one new opcode row (`RTR`) restoring the CCR portion of `sr` and
the program counter from the current stack, and correct the two
pre-existing test files whose own canary opcode this Release makes
real.

---

# 4. Scope

### Included

- 1 new opcode constant pair (`AM_CPU_OPCODE_RTR_MASK`/`MATCH`)
- 1 new private handler (`handle_rtr`)
- 1 new table row in `k_opcode_table`
- New test file `tests/machine/test_cpu_rtr.c` (15 checks)
- Correction of the canary opcode in `test_cpu_instruction_cycle.c`
  and `test_cpu_exception.c`, moving it from RTR (`0x4E77`) to TRAPV
  (`0x4E76`)

### Excluded

- `TRAPV` — the mnemonic this Release's own canary-opcode correction
  moved TO, deliberately still unimplemented
- Address Error, Interrupts/autovectoring — ADR-0009's own two
  remaining named candidates, unaffected by this Release
- Odd-address (Address Error) checking — unchanged posture
- Any change to `am_machine_step`, `am_machine.c`, or `am_machine.h`
  — zero diff, verified
- Interrupts, DMA, bus arbitration/contention, cycle-accurate timing
- The historical Amiga memory map
- A Machine Bus abstraction (ADR-0005's scope unchanged)
- Raspberry Pi 4 / bare-metal target work of any kind

---

# 5. Dependencies

R0022 (RTS) — the `am_cpu_get_a7`/`set_a7` current-mode pop template
reused verbatim. R0279 (RTE) — the 6-byte (word + longword) frame
shape reused, with the register-access pattern deliberately verified
independently rather than assumed identical. R0018/R0280/R0294/R0295
— precedent for the "own regression opcode now real" correction class
this Release applies a fifth time.

---

# 6. Inputs

- `CPU_MILESTONE_STATE.md`'s own standing candidate list (`RTR` named
  explicitly, with its own canary-opcode role already noted since
  R0295)
- Direct cross-check against RTE's own already-frozen frame shape and
  RTS's own already-frozen current-mode alias usage
- Motorola MC68000 Family Programmer's Reference Manual (Authorized
  Technical Ground Truth, Manifest Sec 4.3.1)

---

# 7. Outputs

- `RTR` correctly decoded and wired
- `tests/machine/test_cpu_rtr.c` — 15 checks, all passing
- Two pre-existing test files corrected to use a genuinely
  unimplemented, maximally stable canary opcode (TRAPV)
- A passing static check confirming no dynamic allocation was
  introduced

---

# 8. Deliverables

```
include/aminds/
    am_cpu.h        (add 1 opcode constant pair, inserted after RTE's
                     own block, before TRAP's own block)

src/machine/
    am_cpu.c        (add 1 handler adjacent to handle_rts; 1 table
                     row; entry-count comment bump 1071 -> 1072)

tests/machine/
    test_cpu_rtr.c                   (NEW FILE, 15 checks)
    test_cpu_instruction_cycle.c     (canary opcode corrected)
    test_cpu_exception.c             (canary opcode corrected)

CMakeLists.txt   (new test_cpu_rtr executable + verify target wiring;
                  COMMENT/echo wording updated)
```

`src/machine/am_machine.c`, `include/aminds/am_machine.h`,
`include/aminds/am_status.h`, `include/aminds/am_memory.h` /
`src/machine/am_memory.c`, `docs/adr/` (no new ADR), and every other
pre-R0296 test file are explicitly NOT in this list.

---

# 9. Acceptance Criteria

R0296 is considered complete when:

- `aminds_machine` and all test executables build successfully under
  the same warnings-as-errors configuration established in R0001;
- all 15 new checks pass;
- all other prior test suites continue to pass unchanged, INCLUDING
  the two corrected canary-opcode test files;
- `check_no_dynamic_allocation.sh` passes;
- `git diff` on `src/machine/am_machine.c`, `include/aminds/am_machine.h`,
  `include/aminds/am_status.h`, `include/aminds/am_memory.h` /
  `src/machine/am_memory.c` is empty;
- a dedicated test confirms the system byte is completely untouched;
- a dedicated test confirms the popped word's own high byte is
  discarded, never merged into the system byte;
- a dedicated test confirms RTR uses `usp`, not `ssp` — deliberately
  poisoning `ssp` and confirming RTR still succeeds via `usp` alone;
- dedicated tests confirm both fallible pop steps leave `cpu`
  completely unchanged on failure, including a destination-pop
  failure after a successful ccr-pop;
- `test_cpu_instruction_cycle.c` and `test_cpu_exception.c` both
  continue to pass using the corrected TRAPV canary opcode.

### Note: fifty-seventh consecutive Release, fifth canary-opcode correction

The canary-opcode correction (R0018, R0280, R0294, R0295, now R0296)
continues its now well-understood pattern. All 15 checks passed on
the first run.

---

# 10. Observable Result

Running `cmake --build build --target verify` prints the results of
every prior Release's checks plus `test_cpu_rtr`'s own 15 checks, all
passing. Given `cpu->usp = 0x200`, memory at `0x200` holding `0x001F`
and at `0x202` holding `0x00000400`, with `cpu->sr = 0`: executing
`RTR` leaves `cpu->pc = 0x400`, `cpu->sr = 0x001F` (all five CCR bits
set), and `cpu->usp = 0x206`.

---

# 11. Validation

- **Host-Side Automated Validation:** `test_cpu_rtr` (see Section 9)
  and the full regression suite, plus `check_no_dynamic_allocation.sh`.
- **Bare-Metal Target Validation:** Not applicable — see
  `target/NOT_APPLICABLE.md`.

Full detail in `specs/validation_strategy.md`.

---

# 12. Gate Evaluation

- Gate 0 — Release Planning (direct cross-check against RTE's own
  already-frozen frame shape and RTS's own already-frozen current-
  mode alias usage, verified independently rather than assumed)
- Gate 1 — Specification Approval
- Gate 2 — Architecture Review (no new ADR — see `docs/README.md`)
- Gate 3 — Implementation Readiness
- Gate 4 — Dual-Layer Validation (Host-Side satisfied; Bare-Metal
  Target Not Applicable to this Release, per Section 11) — all 15
  checks passed on the first test run; full `verify` target confirmed
  zero regressions across every other prior suite, including the two
  corrected canary-opcode test files
- Gate 5 — Release Freeze

---

# 13. Freeze Conditions

As every prior Release: all acceptance criteria satisfied, validation
evidence recorded, documentation updated, all deliverables committed.

---

# 14. Out of Scope

TRAPV. Address Error, Interrupts/autovectoring. Odd-address checking.
No change to `am_machine_step`/`am_machine.c`/`am_machine.h`. No DMA,
bus arbitration, or cycle timing beyond what already exists. No
historical Amiga memory map. No Machine Bus. No Raspberry Pi 4 /
bare-metal target work.

---

# 15. Next Release

Not fully prescribed by this document. Per the Release Optimization
Protocol, the next Release's own scope will be determined from the
actual repository state at that time. Standing candidates: `TRAPV`
(its own future Release will need to move the canary opcode a sixth
time), `CHK`, MULU/MULS/DIVU/DIVS, `RESET`/`STOP` as real instructions
(privileged, ready to reuse R0281's own helper), MOVEM/MOVEP/EXG,
Address Error (vector 3), Interrupts/autovectoring (blocked until the
Machine Timing milestone).

---

# 16. Release Directory Structure

Follows the Manifest's Standard Release Directory Structure (Sec 30.2):

```
releases/
└── R0296_CPU_Rtr/
    ├── R0296_CPU_Rtr.md
    ├── specs/
    │   ├── rtr_semantics.md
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
