# Release R0281
## CPU Exception Privilege Violation: RTE Requires Supervisor

**Release ID:** R0281
**Status:** FROZEN (2026-08-22 — Host-Side validation confirmed on Debian ARM64)
**Milestone:** CPU Architecture
**Manifest Version:** 1.3
**Roadmap Version:** 1.3

---

# 1. Purpose

R0281 closes RTE's own long-documented enforcement gap: real MC68000
hardware requires RTE to raise a Privilege Violation exception
(vector 8) when executed outside Supervisor mode, rather than
performing its own pop/restore effect. This gap was flagged as a
real, tracked limitation in both `handle_rte`'s own doc comment and
`releases/R0279_CPU_Exception_Illegal_Instruction/specs/accuracy_
classification.md` since R0279, and named explicitly in ADR-0009's
own Future Implications section as "should be closed in the same
Release that introduces" SR-write privilege checking. This is the
forty-second Release executed under the CPU Architecture Release
Optimization Protocol, and the third Release extending R0279's own
`am_cpu_raise_exception` primitive.

---

# 2. Architectural Rationale

A dedicated Gate 0 research pass confirmed: `RTE` is the ONLY
privileged instruction (per the real MC68000 ISA's own list —
`ANDI/ORI/EORI #imm,SR`, `MOVE to SR`, `RESET`-as-instruction,
`STOP`, `RTE`, `MOVE USP`) currently implemented in this codebase in
any form. This makes "Privilege Violation enforcement on RTE only"
the natural minimal scope: it closes a real, twice-documented gap
without needing to implement any of the other five privileged
instructions, none of which exist yet.

**Frame shape reused, not re-derived**: Privilege Violation is a
genuine fault on the MC68000 — the offending instruction never begins
executing its own effect — so it reuses ILLEGAL's own frame shape
(pushed pc = the faulting instruction's own unadvanced address), not
TRAP's own (pushed pc = the next instruction). Both the frame layout
itself (PC then SR, 6 bytes) and the vector-number mechanism are
100% reused from `am_cpu_raise_exception` (R0279) unchanged — this
Release adds zero new primitive logic, only a new call site plus a
small gating helper.

**Ordering is correctness-critical, not a style choice**: the
Supervisor check must run BEFORE any of RTE's own pop logic — a
violating RTE must leave whatever frame was already on the stack
completely untouched, since real hardware never begins executing
RTE's own effect at all. Reversing this ordering would double-mutate
`ssp` and corrupt both the original and the new Privilege Violation
frame. A dedicated test
(`test_rte_privilege_violation_does_not_pop_the_original_frame`)
confirms this directly.

**Zero opcode-table impact**: this is purely a behavioral addition
gating an already-decoded opcode (`AM_CPU_OPCODE_RTE_MASK`/`MATCH`,
unchanged since R0279) — no new `MASK`/`MATCH` pair, no new table
row, no change to the entry-count comment. An unusually opcode-free
Release, confirmed explicitly per this project's own convention of
stating so when a Release doesn't touch the dispatch table.

**Cross-file regression impact, planned not reactive**: six
pre-existing tests across `test_cpu_exception.c` and
`test_cpu_trap.c` call RTE without setting Supervisor beforehand
(since no enforcement existed before this Release). Each is corrected
to set Supervisor first, preserving each test's own original intent
(RTE's own pop/restore mechanics) rather than accidentally exercising
the new violation path. This was identified via direct test-by-test
inspection during Gate 0 research, not discovered by a failing test
run afterward — the same "planned, not reactive" discipline R0280's
own TRAP-canary correction established.

---

# 3. Engineering Goal

Add a Supervisor check as the first statement in `handle_rte`: if
Supervisor is clear, raise Privilege Violation (vector 8) via
`am_cpu_raise_exception` and return immediately, without touching any
of RTE's own pop logic; if Supervisor is set, proceed exactly as
before (R0279's own unmodified logic).

---

# 4. Scope

### Included

- 1 new file-local static helper
  (`enforce_supervisor_or_raise_privilege_violation`) in
  `src/machine/am_cpu.c`
- `handle_rte` modified: Supervisor check inserted as the first
  statement
- 6 pre-existing tests corrected (5 in `test_cpu_exception.c`, 1 in
  `test_cpu_trap.c`) to set Supervisor before calling RTE
- 4 new tests added to `test_cpu_exception.c`, extended in place
  (basic violation-raises-vector-8 correctness with full frame
  verification, confirmation the original frame is never popped, a
  vector-read-failure propagation test, determinism)

### Excluded

- Privilege enforcement on any OTHER instruction — none of the other
  five real privileged instructions (`MOVE to SR`, `ANDI/ORI/EORI
  #imm,SR`, `RESET`-as-instruction, `STOP`, `MOVE USP`) are
  implemented in this codebase yet; the new helper stays file-local
  and unused by anything but `handle_rte` until a second privileged
  instruction is implemented
- Address Error, Interrupts/autovectoring — ADR-0009's own remaining
  two named candidates, each requiring machinery this Release does
  not introduce
- Odd-address (Address Error) checking — unchanged posture
- Any change to `am_machine_step`, `am_machine.c`, or `am_machine.h`
  — zero diff, verified
- Interrupts, DMA, bus arbitration/contention, cycle-accurate timing
- The historical Amiga memory map
- A Machine Bus abstraction (ADR-0005's scope unchanged)
- Raspberry Pi 4 / bare-metal target work of any kind

---

# 5. Dependencies

R0279 (`am_cpu_raise_exception`, `RTE`, ADR-0009) — the frame-push
mechanism and frame shape reused verbatim. R0280 (`TRAP`) — the
"handler owns its own pre-mutation, must roll back on failure" shape
partially informs (though ultimately not needed here, since the
Supervisor check is unconditionally the FIRST statement, before any
mutation at all).

---

# 6. Inputs

- ADR-0009's own Future Implications section (names Privilege
  Violation as a next candidate, explicitly states RTE's own
  enforcement gap should be closed in the same Release)
- A dedicated Gate 0 background research pass confirming: the
  complete real-hardware list of eight privileged MC68000
  instructions; that RTE is the only one currently implemented; the
  base-MC68000 frame shape (6 bytes, no MC68010+ format word);
  pushed-pc semantics (own address, fault-like ILLEGAL, not
  TRAP-like); and the exact six pre-existing tests requiring
  correction, identified by direct inspection
- Direct inspection of `handle_rte`'s own doc comment and
  `releases/R0279_CPU_Exception_Illegal_Instruction/specs/accuracy_
  classification.md`, both of which already documented this gap
- Motorola MC68000 Family Programmer's Reference Manual (Authorized
  Technical Ground Truth, Manifest Sec 4.3.1) — the privileged-
  instruction list and Privilege Violation's own frame/push semantics

---

# 7. Outputs

- `RTE` executed outside Supervisor mode now correctly raises
  Privilege Violation (vector 8) instead of performing its own effect
- 4 new tests in `test_cpu_exception.c`, all passing
- 6 pre-existing tests corrected and re-verified passing
- A passing static check confirming no dynamic allocation was
  introduced

---

# 8. Deliverables

```
src/machine/
    am_cpu.c        (add enforce_supervisor_or_raise_privilege_
                     violation, modify handle_rte)

include/aminds/
    am_cpu.h        (doc comment update only - RTE's own privilege
                     gap marked closed, no new opcode constants)

tests/machine/
    test_cpu_exception.c   (6 pre-existing tests corrected, 4 new
                            tests added, both extended in place)
    test_cpu_trap.c         (1 pre-existing test corrected)
```

No `CMakeLists.txt` changes — no new executables, no new suites, no
`verify` target `COMMENT`/echo wording changes needed (both affected
files' own suite names are unchanged). `src/machine/am_machine.c`,
`include/aminds/am_machine.h`, `include/aminds/am_status.h`,
`include/aminds/am_memory.h` / `src/machine/am_memory.c`, `docs/adr/`
(no new ADR), and every other pre-R0281 test file are explicitly NOT
in this list.

---

# 9. Acceptance Criteria

R0281 is considered complete when:

- `aminds_machine` and all test executables build successfully under
  the same warnings-as-errors configuration established in R0001;
- all 4 new tests in `test_cpu_exception.c` pass;
- all 6 corrected pre-existing tests continue to pass;
- all other prior test suites continue to pass unchanged;
- `check_no_dynamic_allocation.sh` passes;
- `git diff` on `src/machine/am_machine.c`, `include/aminds/am_machine.h`,
  `include/aminds/am_status.h`, `include/aminds/am_memory.h` /
  `src/machine/am_memory.c`, and `k_opcode_table[]`'s own row count,
  is empty/unchanged;
- a dedicated test confirms RTE with Supervisor clear raises vector 8
  with the correct frame (pushed pc = RTE's own unadvanced address,
  pushed sr = the pre-violation value, Supervisor set on entry);
- a dedicated test confirms the ORIGINAL frame already on the stack
  (from whatever earlier exception put it there) is left byte-for-
  byte untouched when the violation fires — RTE's own pop logic
  genuinely never runs;
- a dedicated test confirms the underlying vector-8 read failure
  propagates through the privilege check unchanged, with `cpu`
  completely unaffected;
- a dedicated determinism test.

### Note: forty-second consecutive Release, clean on first run

All 4 new tests and all 6 corrected tests passed on the first build/
test run after the correction — the six affected tests were
identified in advance during Gate 0, not discovered by a failing run.

---

# 10. Observable Result

Running `cmake --build build --target verify` prints the results of
every prior Release's checks plus `test_cpu_exception`'s own 4 new
tests, all passing. Given `cpu->pc = 0x200`, `cpu->ssp = 0x300`,
`cpu->sr = 0x0000` (Supervisor clear), vector 8's own table entry
holding `0x400`, and the opcode `0x4E73` (`RTE`) at `0x200`: executing
it leaves `cpu->pc = 0x400`, `cpu->ssp = 0x2FA`, memory at `0x2FC`
holding `0x00000200` (RTE's own address, unadvanced), memory at
`0x2FA` holding `0x0000` (the pre-violation sr), and Supervisor set.
Whatever frame was already sitting at `0x300` before this call is
completely untouched.

---

# 11. Validation

- **Host-Side Automated Validation:** `test_cpu_exception` (see
  Section 9, extended in place) and the full regression suite, plus
  `check_no_dynamic_allocation.sh`.
- **Bare-Metal Target Validation:** Not applicable — see
  `target/NOT_APPLICABLE.md`.

Full detail in `specs/validation_strategy.md`.

---

# 12. Gate Evaluation

- Gate 0 — Release Planning (a dedicated background research pass
  confirming the real-hardware privileged-instruction list, the
  frame-shape reuse, the pushed-pc semantics, and — critically — the
  exact six pre-existing tests requiring correction, identified by
  direct inspection before any code was written)
- Gate 1 — Specification Approval
- Gate 2 — Architecture Review (no new ADR — a named, anticipated
  extension of ADR-0009's own primitive — see `docs/README.md`)
- Gate 3 — Implementation Readiness
- Gate 4 — Dual-Layer Validation (Host-Side satisfied; Bare-Metal
  Target Not Applicable to this Release, per Section 11) — clean on
  first run; all six regression corrections were planned, not
  reactive
- Gate 5 — Release Freeze

---

# 13. Freeze Conditions

As every prior Release: all acceptance criteria satisfied, validation
evidence recorded, documentation updated, all deliverables committed.

---

# 14. Out of Scope

Privilege enforcement on any instruction other than RTE. Address
Error, Interrupts/autovectoring. Odd-address checking. No change to
`am_machine_step`/`am_machine.c`/`am_machine.h`. No DMA, bus
arbitration, or cycle timing beyond what already exists. No
historical Amiga memory map. No Machine Bus. No Raspberry Pi 4 /
bare-metal target work.

---

# 15. Next Release

Not fully prescribed by this document. Per the Release Optimization
Protocol, the next Release's own scope will be determined from the
actual repository state at that time. ADR-0009's own Future
Implications section names two remaining candidates: Address Error
(vector 3 — a materially larger Release touching every fallible
Memory-access handler, since it requires the still-deferred
odd-address alignment check) and Interrupts/autovectoring (blocked
until the Machine Timing milestone provides a real clock). The
newly-generalizable `enforce_supervisor_or_raise_privilege_violation`
helper is available (file-local, unused elsewhere) for any future
Release implementing one of the five remaining real privileged
instructions (`MOVE to SR`, `ANDI/ORI/EORI #imm,SR`, `RESET`-as-
instruction, `STOP`, `MOVE USP`) — at that point it should be
promoted from file-local to a shared declaration. `ANDI/ORI/EORI
#imm,SR` specifically are now UNBLOCKED with respect to the
privilege-checking machinery they were waiting on (though each is
still its own separate mnemonic-introduction Gate 0). Other standing
candidates unrelated to exception architecture remain: MULU/MULS/
DIVU/DIVS, ABCD/SBCD/NBCD (note: NBCD's own opcode, `0x4800`, is
still referenced as a canary-opcode replacement in two test files),
and CMPM.

---

# 16. Release Directory Structure

Follows the Manifest's Standard Release Directory Structure (Sec 30.2):

```
releases/
└── R0281_CPU_Exception_Privilege_Violation/
    ├── R0281_CPU_Exception_Privilege_Violation.md
    ├── specs/
    │   ├── privilege_violation_semantics.md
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
