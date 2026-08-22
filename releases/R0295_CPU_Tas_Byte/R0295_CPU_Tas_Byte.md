# Release R0295
## CPU TAS, Dn AND all seven data-alterable memory forms

**Release ID:** R0295
**Status:** FROZEN (2026-08-22 — Host-Side validation confirmed on Debian ARM64)
**Milestone:** CPU Architecture
**Manifest Version:** 1.3
**Roadmap Version:** 1.3

---

# 1. Purpose

R0295 implements `TAS` (Test And Set) across Dn and all seven
data-alterable `<ea>` memory forms. This is the fifty-sixth Release
executed under the CPU Release Optimization Protocol.

---

# 2. Architectural Rationale

**Encoding**: reuses TST's own top byte (`0x4A`) and mode ladder,
repurposing the otherwise-illegal size-field value `11` (TST itself
only ever uses `00`/`01`/`10`) — confirmed genuinely unclaimed by
direct inspection of `AM_CPU_OPCODE_TST_B_MASK`'s own already-frozen
constants; base `0x4AC0`. Restricted to the same seven data-alterable
memory forms CLR/NOT/NEG/NEGX/NBCD already use (no PC-relative or
immediate forms). The highest slot, `(xxx).L` at `0x4AF9`, sits safely
below the already-frozen `ILLEGAL` opcode (`0x4AFC`) with two genuinely
unused values between them — confirmed by a proactive grep before any
code was written.

**Semantics**: TAS tests the operand's own CURRENT (pre-modification)
value — N/Z set from it via the plain non-sticky `set_nz_flags`,
matching TST's own convention (TAS has no "extend" relationship to
NEGX's own family) — then unconditionally sets bit 7 of that same
operand and writes it back. V/C are unconditionally cleared; X is
left completely unaffected, the same CCR shape CLR/NOT already
established.

**Known simplification**: real MC68000 hardware performs TAS's own
read-modify-write as an INDIVISIBLE locked bus cycle, specifically so
TAS remains safe as a multiprocessor test-and-set primitive. This
codebase does not model bus arbitration or multiprocessor contention
at all (blocked until a much later milestone), so this indivisibility
guarantee is not represented — functionally identical for single-CPU
emulation, the same posture every prior Release's own "no bus-cycle
timing modeled" disclosure already takes.

**This Release performs the FOURTH "own regression opcode now real"
correction this codebase has needed** (R0018, R0280, R0294, now
R0295): TAS's own opcode (`0x4AC0`) had served as the "legally-
defined-but-undecoded" canary value in `test_cpu_instruction_cycle.c`
and `test_cpu_exception.c` since R0294's own NBCD correction. Replaced
with `RTR` (`0x4E77`) — deliberately chosen as a MORE STABLE canary
than every prior choice: RTR is a single fixed-value instruction with
no size/register/addressing-mode fields at all, so it can never be
"partially" implemented one form at a time the way TAS/NBCD/CLR/etc.
can.

---

# 3. Engineering Goal

Add eight new opcode rows (`TAS` × Dn + seven data-alterable memory
forms) computing a test-and-set with N/Z from the operand's own
original value, and correct the two pre-existing test files whose own
canary opcode this Release makes real.

---

# 4. Scope

### Included

- 8 new opcode constant pairs (`AM_CPU_OPCODE_TAS_MASK`/`MATCH`
  through `AM_CPU_OPCODE_TAS_AL_MASK`/`MATCH`)
- 8 new private handlers
- 8 new table rows in `k_opcode_table`
- New test file `tests/machine/test_cpu_tas.c` (42 checks)
- Correction of the canary opcode in `test_cpu_instruction_cycle.c`
  and `test_cpu_exception.c`, moving it from TAS.B Dn (`0x4AC0`) to
  RTR (`0x4E77`)

### Excluded

- `RTR` — the mnemonic this Release's own canary-opcode correction
  moved TO, deliberately still unimplemented
- Address Error, Interrupts/autovectoring — ADR-0009's own two
  remaining named candidates, unaffected by this Release
- Odd-address (Address Error) checking — unchanged posture
- Any change to `am_machine_step`, `am_machine.c`, or `am_machine.h`
  — zero diff, verified
- Interrupts, DMA, bus arbitration/contention, cycle-accurate timing
  (including TAS's own real indivisible-bus-cycle guarantee — see
  Section 2)
- The historical Amiga memory map
- A Machine Bus abstraction (ADR-0005's scope unchanged)
- Raspberry Pi 4 / bare-metal target work of any kind

---

# 5. Dependencies

R0264 (TST) — the top-byte/mode-ladder shape and non-sticky
`set_nz_flags` reused verbatim. R0264 (CLR/NOT memory forms) — the
seven-form clean-write memory template reused verbatim, and the
"X unaffected" CCR precedent. R0279 (ILLEGAL) — confirms no adjacency
hazard against the already-frozen `0x4AFC` opcode. R0018/R0280/R0294
— precedent for the "own regression opcode now real" correction class
this Release applies a fourth time.

---

# 6. Inputs

- `CPU_MILESTONE_STATE.md`'s own standing candidate list (`TAS` named
  explicitly, with its own canary-opcode role already noted since
  R0294)
- Direct cross-check against TST's own already-frozen opcode constants
- Direct cross-check against ILLEGAL's own already-frozen opcode, to
  confirm no adjacency hazard at the top of TAS's own ladder
- Motorola MC68000 Family Programmer's Reference Manual (Authorized
  Technical Ground Truth, Manifest Sec 4.3.1)

---

# 7. Outputs

- `TAS` correctly decoded and wired across Dn and all seven
  data-alterable memory forms
- `tests/machine/test_cpu_tas.c` — 42 checks, all passing
- Two pre-existing test files corrected to use a genuinely
  unimplemented, maximally stable canary opcode (RTR)
- A passing static check confirming no dynamic allocation was
  introduced

---

# 8. Deliverables

```
include/aminds/
    am_cpu.h        (add 8 opcode constant pairs, inserted after
                     NBCD's own block, before EXT.W/EXT.L)

src/machine/
    am_cpu.c        (add 8 handlers adjacent to NBCD's own handlers;
                     8 table rows; entry-count comment bump
                     1063 -> 1071)

tests/machine/
    test_cpu_tas.c                   (NEW FILE, 42 checks)
    test_cpu_instruction_cycle.c     (canary opcode corrected)
    test_cpu_exception.c             (canary opcode corrected)

CMakeLists.txt   (new test_cpu_tas executable + verify target wiring;
                  COMMENT/echo wording updated)
```

`src/machine/am_machine.c`, `include/aminds/am_machine.h`,
`include/aminds/am_status.h`, `include/aminds/am_memory.h` /
`src/machine/am_memory.c`, `docs/adr/` (no new ADR), and every other
pre-R0295 test file are explicitly NOT in this list.

---

# 9. Acceptance Criteria

R0295 is considered complete when:

- `aminds_machine` and all test executables build successfully under
  the same warnings-as-errors configuration established in R0001;
- all 42 new checks pass;
- all other prior test suites continue to pass unchanged, INCLUDING
  the two corrected canary-opcode test files;
- `check_no_dynamic_allocation.sh` passes;
- `git diff` on `src/machine/am_machine.c`, `include/aminds/am_machine.h`,
  `include/aminds/am_status.h`, `include/aminds/am_memory.h` /
  `src/machine/am_memory.c` is empty;
- a dedicated test confirms N/Z reflect the operand's own ORIGINAL
  value, not the post-modification result — the load-bearing
  TAS-specific check;
- a dedicated test confirms bit 7 is unconditionally set even for a
  zero operand;
- a dedicated test confirms V/C are unconditionally cleared and X is
  left completely unaffected in both starting states;
- a dedicated regression test confirms TAS's own highest slot does
  NOT collide with the already-frozen ILLEGAL opcode;
- dedicated tests confirm all seven memory addressing forms;
- a dedicated test confirms a fallible destination read leaves `cpu`
  and `memory` completely unchanged;
- `test_cpu_instruction_cycle.c` and `test_cpu_exception.c` both
  continue to pass using the corrected RTR canary opcode.

### Note: fifty-sixth consecutive Release, fourth canary-opcode correction

The canary-opcode correction (R0018, R0280, R0294, now R0295) is a
recurring, well-understood pattern in this codebase. This Release
deliberately chose a maximally stable replacement (RTR) to reduce how
often this correction needs to recur going forward. All 42 checks
passed on the first run.

---

# 10. Observable Result

Running `cmake --build build --target verify` prints the results of
every prior Release's checks plus `test_cpu_tas`'s own 42 checks, all
passing. Given `cpu->d[3] = 0x05` (positive, nonzero): executing `TAS
D3` leaves `cpu->d[3] = 0x85` (bit 7 set), with `N=0` and `Z=0` — both
reflecting the ORIGINAL value `0x05`, not the post-modification
`0x85`.

---

# 11. Validation

- **Host-Side Automated Validation:** `test_cpu_tas` (see Section 9)
  and the full regression suite, plus `check_no_dynamic_allocation.sh`.
- **Bare-Metal Target Validation:** Not applicable — see
  `target/NOT_APPLICABLE.md`.

Full detail in `specs/validation_strategy.md`.

---

# 12. Gate Evaluation

- Gate 0 — Release Planning (direct cross-check against TST's own
  already-frozen opcode constants and against ILLEGAL's own already-
  frozen opcode to confirm no adjacency hazard; the canary-opcode
  replacement target was selected deliberately for maximum future
  stability)
- Gate 1 — Specification Approval
- Gate 2 — Architecture Review (no new ADR — see `docs/README.md`)
- Gate 3 — Implementation Readiness
- Gate 4 — Dual-Layer Validation (Host-Side satisfied; Bare-Metal
  Target Not Applicable to this Release, per Section 11) — all 42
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

RTR. Address Error, Interrupts/autovectoring. Odd-address checking.
No change to `am_machine_step`/`am_machine.c`/`am_machine.h`. No DMA,
bus arbitration, or cycle timing beyond what already exists (including
TAS's own real indivisible-bus-cycle guarantee). No historical Amiga
memory map. No Machine Bus. No Raspberry Pi 4 / bare-metal target
work.

---

# 15. Next Release

Not fully prescribed by this document. Per the Release Optimization
Protocol, the next Release's own scope will be determined from the
actual repository state at that time. Standing candidates: `RTR`
(its own future Release will need to move the canary opcode a fifth
time), `TRAPV`/`CHK`, MULU/MULS/DIVU/DIVS, `RESET`/`STOP` as real
instructions (privileged, ready to reuse R0281's own helper),
MOVEM/MOVEP/EXG, Address Error (vector 3), Interrupts/autovectoring
(blocked until the Machine Timing milestone).

---

# 16. Release Directory Structure

Follows the Manifest's Standard Release Directory Structure (Sec 30.2):

```
releases/
└── R0295_CPU_Tas_Byte/
    ├── R0295_CPU_Tas_Byte.md
    ├── specs/
    │   ├── tas_semantics.md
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
