# Release R0280
## CPU Exception TRAP: TRAP #0-#15

**Release ID:** R0280
**Status:** FROZEN (2026-08-22 — Host-Side validation confirmed on Debian ARM64)
**Milestone:** CPU Architecture
**Manifest Version:** 1.3
**Roadmap Version:** 1.3

---

# 1. Purpose

R0280 extends R0279's own `am_cpu_raise_exception` with `TRAP`
(`0x4E40`-`0x4E4F`), the smallest of the four candidates ADR-0009's
own Future Implications section named — chosen first because it
reuses the primitive unchanged and requires no new privilege or
alignment machinery, unlike the other three (Privilege Violation,
Address Error, Interrupts). This is the forty-first Release executed
under the CPU Architecture Release Optimization Protocol, and the
second Release extending the exception-entry primitive introduced at
R0279.

---

# 2. Architectural Rationale

`TRAP #<vector>` (`0100 1110 0100 vvvv`) maps its own opcode's low
nibble directly to `vector_number = 32 + vvvv`, the MC68000's own
dedicated sixteen-entry user-trap vector range (32-47). `handle_trap`
computes this vector from its own opcode argument and calls
`am_cpu_raise_exception` — no new primitive, no new frame shape, no
new ADR.

**The one genuine behavioral difference from ILLEGAL**: TRAP always
completes normally (a software trap, not a fault), so real hardware
pushes the address of the instruction AFTER TRAP, not TRAP's own
address. `handle_trap` therefore advances `cpu->pc` by 2 BEFORE
calling `am_cpu_raise_exception`, and restores the original `pc` if
that call fails — preserving the "cpu completely unchanged on
failure" invariant every fallible handler in this codebase honors,
verified by a dedicated test.

**Cross-file regression impact, stated explicitly rather than
discovered by surprise**: `TRAP #0` (`0x4E40`) was the "legally-
defined-but-undecoded" canary opcode in `test_cpu_instruction_cycle.c`
(established R0004, itself already once corrected from RTS at R0022)
and in R0279's own `test_cpu_exception.c`. With TRAP now real, both
sites needed their canary opcode moved to a still-genuinely-
unimplemented instruction. `NBCD Dn` (`0x4800`) was chosen after a
proactive grep across the entire header/source/test tree confirmed
zero existing references — the same discipline R0018's own EOR.B
Release established for handling a cross-mnemonic correction openly.

---

# 3. Engineering Goal

Wire `TRAP #0` through `TRAP #15` (opcode range `0x4E40`-`0x4E4F`) to
`am_cpu_raise_exception` with the correct per-instruction vector
(32-47), pushing the address of the instruction following TRAP (not
TRAP's own address), with PC advancement correctly rolled back on any
underlying failure.

---

# 4. Scope

### Included

- 1 new opcode constant pair (`AM_CPU_OPCODE_TRAP_MASK`/`MATCH`,
  `0xFFF0`/`0x4E40`, covering all sixteen vectors with one row)
- 1 new private handler (`handle_trap`)
- 1 new table row in `k_opcode_table`
- New test file `tests/machine/test_cpu_trap.c` (21 tests)
- Canary-opcode correction in `test_cpu_instruction_cycle.c` (R0004)
  and `test_cpu_exception.c` (R0279): both moved from TRAP #0
  (`0x4E40`, now real) to NBCD Dn (`0x4800`, confirmed still
  unimplemented)

### Excluded

- TRAPV, CHK — distinct opcodes with their own condition-triggered
  (not unconditional) semantics, not bundled into this Release
- Privilege Violation, Address Error, Interrupts/autovectoring — each
  ADR-0009's own next-named candidate, each requiring machinery this
  Release does not introduce
- RTE's own real-hardware privilege-violation enforcement — unchanged
  from R0279, still deferred
- Odd-address (Address Error) checking — unchanged posture
- Any change to `am_machine_step`, `am_machine.c`, or `am_machine.h`
  — zero diff, verified
- Interrupts, DMA, bus arbitration/contention, cycle-accurate timing
- The historical Amiga memory map
- A Machine Bus abstraction (ADR-0005's scope unchanged)
- Raspberry Pi 4 / bare-metal target work of any kind

---

# 5. Dependencies

R0279 (`am_cpu_raise_exception`, `RTE`, ADR-0009) — reused verbatim,
no new primitive. R0022 (BSR/RTS) — the "own regression opcode now
real" correction precedent, restated a second time (first at R0022's
own RTS-to-TRAP-#0 move).

---

# 6. Inputs

- ADR-0009's own Future Implications section (names TRAP as the
  smallest next extension)
- Direct inspection of `am_cpu_raise_exception`'s own implementation
  and `handle_illegal`'s own handler shape
- A proactive collision grep across the entire header/source/test
  tree for `0x4E4` (confirmed the only existing hits were the two
  canary-opcode comments requiring correction) and for `0x4800`
  (zero hits, confirming NBCD's own availability as a replacement
  canary)
- Motorola MC68000 Family Programmer's Reference Manual (Authorized
  Technical Ground Truth, Manifest Sec 4.3.1) — TRAP's own push-of-
  next-instruction semantics, distinguishing it from a fault

---

# 7. Outputs

- `TRAP #0` through `TRAP #15` correctly decoded and wired to the
  correct vector (32-47) each
- `tests/machine/test_cpu_trap.c` — 21 tests, all passing
- `test_cpu_instruction_cycle.c` and `test_cpu_exception.c` — canary
  opcode corrected, both suites re-verified passing
- A passing static check confirming no dynamic allocation was
  introduced

---

# 8. Deliverables

```
include/aminds/
    am_cpu.h        (add 1 opcode constant pair)

src/machine/
    am_cpu.c        (add handle_trap, 1 table row, entry-count
                     comment bump)

tests/machine/
    test_cpu_trap.c                (NEW FILE, 21 tests)
    test_cpu_instruction_cycle.c   (canary opcode corrected)
    test_cpu_exception.c           (canary opcode corrected)

CMakeLists.txt   (new test_cpu_trap executable + verify target
                  wiring; COMMENT/echo wording updated)
```

`src/machine/am_machine.c`, `include/aminds/am_machine.h`,
`include/aminds/am_status.h`, `include/aminds/am_memory.h` /
`src/machine/am_memory.c`, `docs/adr/` (no new ADR), and every other
pre-R0280 test file are explicitly NOT in this list.

---

# 9. Acceptance Criteria

R0280 is considered complete when:

- `aminds_machine` and all test executables build successfully under
  the same warnings-as-errors configuration established in R0001;
- all 21 new tests in `test_cpu_trap.c` pass;
- `test_cpu_instruction_cycle.c` and `test_cpu_exception.c` both
  continue to pass after their own canary-opcode correction;
- all other prior test suites continue to pass unchanged;
- `check_no_dynamic_allocation.sh` passes;
- `git diff` on `src/machine/am_machine.c`, `include/aminds/am_machine.h`,
  `include/aminds/am_status.h`, `include/aminds/am_memory.h` /
  `src/machine/am_memory.c` is empty;
- a dedicated test confirms `TRAP #0` maps to vector 32 and `TRAP #15`
  maps to vector 47 (the exact range boundaries);
- a dedicated test confirms the pushed pc is TRAP's own address PLUS
  2 (the next instruction), not TRAP's own address — the opposite of
  ILLEGAL;
- a dedicated test confirms a failure during the underlying push
  leaves `cpu` completely unchanged, INCLUDING `pc` — the temporary
  pc+2 advance is correctly rolled back;
- a dedicated test confirms adjacent opcodes (RTE, ILLEGAL) are
  unaffected by the new `0xFFF0`-masked row;
- a dedicated round-trip test executes `TRAP #0` then `RTE` and
  confirms `pc` returns to exactly the address after TRAP (not
  TRAP's own address), distinguishing TRAP's own normal-completion
  semantics from ILLEGAL's own fault semantics at the round-trip
  level.

### Note: forty-first consecutive Release, clean on first run

All 21 new tests in `test_cpu_trap.c` passed on the first build/test
run. The two canary-opcode corrections were anticipated during Gate 0
(confirmed via grep before writing any handler code), not discovered
by a failing test afterward.

---

# 10. Observable Result

Running `cmake --build build --target verify` prints the results of
every prior Release's checks plus `test_cpu_trap`'s own 21 tests, all
passing. Given `cpu->pc = 0x100`, `cpu->ssp = 0x300`, vector 32's own
table entry holding `0x200`, and the opcode `0x4E40` (`TRAP #0`) at
`0x100`: executing it leaves `cpu->pc = 0x200`, `cpu->ssp = 0x2FA`,
and memory at `0x2FC` holding `0x00000102` — the address of the
instruction AFTER TRAP, not TRAP's own address. Executing `RTE`
(`0x4E73`) afterward restores `cpu->pc = 0x102`, demonstrating TRAP's
own subroutine-call-like return semantics.

---

# 11. Validation

- **Host-Side Automated Validation:** `test_cpu_trap` (see Section 9),
  `test_cpu_instruction_cycle` and `test_cpu_exception` re-verified
  post-correction, and the full regression suite, plus
  `check_no_dynamic_allocation.sh`.
- **Bare-Metal Target Validation:** Not applicable — see
  `target/NOT_APPLICABLE.md`.

Full detail in `specs/validation_strategy.md`.

---

# 12. Gate Evaluation

- Gate 0 — Release Planning (direct extension of R0279's own already-
  derived primitive per ADR-0009's own Future Implications section, a
  proactive collision grep across the header/source/test tree
  surfacing the canary-opcode correction requirement before any
  handler code was written)
- Gate 1 — Specification Approval
- Gate 2 — Architecture Review (no new ADR — a named, anticipated
  extension of ADR-0009's own primitive, not a new architectural
  boundary — see `docs/README.md`)
- Gate 3 — Implementation Readiness
- Gate 4 — Dual-Layer Validation (Host-Side satisfied; Bare-Metal
  Target Not Applicable to this Release, per Section 11) — clean on
  first run for the new suite; the two canary-opcode corrections were
  planned, not reactive
- Gate 5 — Release Freeze

---

# 13. Freeze Conditions

As every prior Release: all acceptance criteria satisfied, validation
evidence recorded, documentation updated, all deliverables committed.

---

# 14. Out of Scope

TRAPV, CHK, Privilege Violation, Address Error, Interrupts/
autovectoring. RTE's own privilege-violation enforcement. Odd-address
checking. No change to `am_machine_step`/`am_machine.c`/`am_machine.h`.
No DMA, bus arbitration, or cycle timing beyond what already exists.
No historical Amiga memory map. No Machine Bus. No Raspberry Pi 4 /
bare-metal target work.

---

# 15. Next Release

Not fully prescribed by this document. Per the Release Optimization
Protocol, the next Release's own scope will be determined from the
actual repository state at that time. ADR-0009's own Future
Implications section names three remaining candidates for extending
or closing gaps around `am_cpu_raise_exception`: Privilege Violation
(vector 8 — requires the still-nonexistent SR-write privilege check;
RTE's own missing enforcement should be closed in the same Release),
Address Error (vector 3 — a materially larger Release touching every
fallible Memory-access handler), and Interrupts/autovectoring
(blocked until the Machine Timing milestone provides a real clock).
Other standing candidates unrelated to exception architecture remain:
MULU/MULS/DIVU/DIVS, ABCD/SBCD/NBCD (note: NBCD's own opcode, `0x4800`,
is now referenced as a canary in two test files — its own eventual
implementation will require yet another canary-opcode correction,
worth anticipating explicitly in that Release's own Gate 0), CMPM,
and ANDI/ORI/EORI `#imm,SR` (still blocked pending the same privilege-
checking machinery Privilege Violation would introduce).

---

# 16. Release Directory Structure

Follows the Manifest's Standard Release Directory Structure (Sec 30.2):

```
releases/
└── R0280_CPU_Exception_Trap/
    ├── R0280_CPU_Exception_Trap.md
    ├── specs/
    │   ├── trap_semantics.md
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
