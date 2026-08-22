# Release R0297
## CPU TRAPV

**Release ID:** R0297
**Status:** FROZEN (2026-08-22 — Host-Side validation confirmed on Debian ARM64)
**Milestone:** CPU Architecture
**Manifest Version:** 1.3
**Roadmap Version:** 1.3

---

# 1. Purpose

R0297 implements `TRAPV` — trap on overflow. This is the fifty-eighth
Release executed under the CPU Release Optimization Protocol.

---

# 2. Architectural Rationale

**Encoding**: fixed single-word opcode (`0x4E76`, MASK `0xFFFF`), the
same "exact match, no operand fields" shape NOP/RTS/RTE/RTR already
established, in the same `0x4E70`-`0x4E77` reserved sub-range this
codebase's own doc comments have tracked since early Releases.

**Semantics**: TRAPV tests the `V` (overflow) flag. If `V` is CLEAR,
TRAPV is a genuine no-op beyond advancing `pc` by 2 — no exception
frame is ever written, no vector fetch occurs, confirmed by a
dedicated test showing the stack pointer is completely untouched. If
`V` is SET, TRAPV raises vector 7 via the SAME `am_cpu_raise_
exception` primitive TRAP (R0280) already reuses, pushing the address
of the instruction AFTER TRAPV itself — matching TRAP's own already-
established "software trap pushes the NEXT instruction's address"
convention, the opposite of ILLEGAL's own "never completes, pushes
its own address" behavior.

**This Release performs the SIXTH "own regression opcode now real"
correction this codebase has needed** (R0018, R0280, R0294, R0295,
R0296, now R0297): TRAPV's own opcode (`0x4E76`) had served as the
canary value since R0296. Replaced with `STOP` (`0x4E72`) — this
correction also fixes an inaccuracy in R0296's own doc comment, which
had incorrectly claimed TRAPV was "the last fixed-value opcode" in the
`0x4E70`-`0x4E77` reserved sub-range; in fact `RESET` (`0x4E70`) and
`STOP` (`0x4E72`) both remain genuinely unimplemented (privileged,
deliberately deferred per `CPU_MILESTONE_STATE.md`'s own standing
candidate list) and still available for canary use.

---

# 3. Engineering Goal

Add one new opcode row (`TRAPV`) that conditionally reuses the
already-proven `am_cpu_raise_exception` primitive, and correct the two
pre-existing test files whose own canary opcode this Release makes
real.

---

# 4. Scope

### Included

- 1 new opcode constant pair (`AM_CPU_OPCODE_TRAPV_MASK`/`MATCH`)
- 1 new private handler (`handle_trapv`)
- 1 new table row in `k_opcode_table`
- New test file `tests/machine/test_cpu_trapv.c` (13 checks)
- Correction of the canary opcode in `test_cpu_instruction_cycle.c`
  and `test_cpu_exception.c`, moving it from TRAPV (`0x4E76`) to STOP
  (`0x4E72`)
- Correction of an inaccurate claim in R0296's own `AM_CPU_OPCODE_
  TRAPV_MASK` doc comment predecessor text

### Excluded

- `STOP`/`RESET` — the mnemonics this Release's own canary-opcode
  correction moved TO, deliberately still unimplemented (privileged)
- `CHK` — the remaining software-trap-class instruction, its own
  separate mnemonic-introduction Gate 0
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

R0280 (TRAP) — `am_cpu_raise_exception` and the "push the NEXT
instruction's address" convention reused verbatim. R0279
(`am_cpu_raise_exception` itself) — the underlying exception-frame
primitive. R0018/R0280/R0294/R0295/R0296 — precedent for the "own
regression opcode now real" correction class this Release applies a
sixth time.

---

# 6. Inputs

- `CPU_MILESTONE_STATE.md`'s own standing candidate list (`TRAPV`
  named explicitly, with its own canary-opcode role already noted
  since R0296)
- Direct cross-check against TRAP's own already-frozen handler
- Motorola MC68000 Family Programmer's Reference Manual (Authorized
  Technical Ground Truth, Manifest Sec 4.3.1)

---

# 7. Outputs

- `TRAPV` correctly decoded and wired
- `tests/machine/test_cpu_trapv.c` — 13 checks, all passing
- Two pre-existing test files corrected to use a genuinely
  unimplemented canary opcode (STOP)
- A passing static check confirming no dynamic allocation was
  introduced

---

# 8. Deliverables

```
include/aminds/
    am_cpu.h        (add 1 opcode constant pair, inserted after
                     TRAP's own block, before Scc's own block)

src/machine/
    am_cpu.c        (add 1 handler adjacent to handle_trap; 1 table
                     row; entry-count comment bump 1072 -> 1073)

tests/machine/
    test_cpu_trapv.c                 (NEW FILE, 13 checks)
    test_cpu_instruction_cycle.c     (canary opcode corrected)
    test_cpu_exception.c             (canary opcode corrected)

CMakeLists.txt   (new test_cpu_trapv executable + verify target
                  wiring; COMMENT/echo wording updated)
```

`src/machine/am_machine.c`, `include/aminds/am_machine.h`,
`include/aminds/am_status.h`, `include/aminds/am_memory.h` /
`src/machine/am_memory.c`, `docs/adr/` (no new ADR), and every other
pre-R0297 test file are explicitly NOT in this list.

---

# 9. Acceptance Criteria

R0297 is considered complete when:

- `aminds_machine` and all test executables build successfully under
  the same warnings-as-errors configuration established in R0001;
- all 13 new checks pass;
- all other prior test suites continue to pass unchanged, INCLUDING
  the two corrected canary-opcode test files;
- `check_no_dynamic_allocation.sh` passes;
- `git diff` on `src/machine/am_machine.c`, `include/aminds/am_machine.h`,
  `include/aminds/am_status.h`, `include/aminds/am_memory.h` /
  `src/machine/am_memory.c` is empty;
- a dedicated test confirms V-clear is a genuine no-op — the stack
  pointer must be completely untouched;
- a dedicated test confirms V-set pushes the address of the NEXT
  instruction, not TRAPV's own address;
- a dedicated regression test confirms no collision with TRAP's own
  opcode range or RTR's own adjacent opcode;
- `test_cpu_instruction_cycle.c` and `test_cpu_exception.c` both
  continue to pass using the corrected STOP canary opcode.

### Note: fifty-eighth consecutive Release, sixth canary-opcode correction, one prior doc-comment inaccuracy corrected

While selecting this Release's own canary replacement, R0296's own
doc-comment claim that TRAPV was "the last fixed-value opcode" in the
`0x4E70`-`0x4E77` range was discovered to be incorrect — RESET and
STOP both remain unimplemented in that same range. This Release
corrects that claim rather than silently propagating it. All 13
checks passed on the first run.

---

# 10. Observable Result

Running `cmake --build build --target verify` prints the results of
every prior Release's checks plus `test_cpu_trapv`'s own 13 checks,
all passing. Given `cpu->sr` with V clear: executing `TRAPV` simply
advances `pc` by 2. Given `cpu->sr` with V set and vector 7's own
handler address at `0x1C` (7×4) holding `0x350`: executing `TRAPV`
leaves `cpu->pc = 0x350`, Supervisor mode entered, and the pushed
frame's own `pc` half equal to the address of the instruction after
TRAPV.

---

# 11. Validation

- **Host-Side Automated Validation:** `test_cpu_trapv` (see Section 9)
  and the full regression suite, plus `check_no_dynamic_allocation.sh`.
- **Bare-Metal Target Validation:** Not applicable — see
  `target/NOT_APPLICABLE.md`.

Full detail in `specs/validation_strategy.md`.

---

# 12. Gate Evaluation

- Gate 0 — Release Planning (direct cross-check against TRAP's own
  already-frozen handler and `am_cpu_raise_exception`'s own already-
  proven frame-push mechanics)
- Gate 1 — Specification Approval
- Gate 2 — Architecture Review (no new ADR — see `docs/README.md`)
- Gate 3 — Implementation Readiness
- Gate 4 — Dual-Layer Validation (Host-Side satisfied; Bare-Metal
  Target Not Applicable to this Release, per Section 11) — all 13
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

STOP, RESET, CHK. Address Error, Interrupts/autovectoring. Odd-address
checking. No change to `am_machine_step`/`am_machine.c`/
`am_machine.h`. No DMA, bus arbitration, or cycle timing beyond what
already exists. No historical Amiga memory map. No Machine Bus. No
Raspberry Pi 4 / bare-metal target work.

---

# 15. Next Release

Not fully prescribed by this document. Per the Release Optimization
Protocol, the next Release's own scope will be determined from the
actual repository state at that time. Standing candidates: `STOP`
(its own future Release will need to move the canary opcode a seventh
time), `RESET`, `CHK`, MULU/MULS/DIVU/DIVS, MOVEM/MOVEP/EXG, Address
Error (vector 3), Interrupts/autovectoring (blocked until the Machine
Timing milestone).

---

# 16. Release Directory Structure

Follows the Manifest's Standard Release Directory Structure (Sec 30.2):

```
releases/
└── R0297_CPU_Trapv/
    ├── R0297_CPU_Trapv.md
    ├── specs/
    │   ├── trapv_semantics.md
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
