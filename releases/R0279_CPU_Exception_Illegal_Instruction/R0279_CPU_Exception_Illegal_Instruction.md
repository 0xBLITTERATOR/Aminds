# Release R0279
## CPU Exception Entry: am_cpu_raise_exception, ILLEGAL, RTE

**Release ID:** R0279
**Status:** FROZEN (2026-08-22 — Host-Side validation confirmed on Debian ARM64)
**Milestone:** CPU Architecture
**Manifest Version:** 1.3
**Roadmap Version:** 1.3

---

# 1. Purpose

R0279 introduces the project's first real MC68000 exception
mechanism, ending a ten-consecutive-Release gap (R0269-R0278, all
addressing-mode-closure or family-closure work) that R0278's own
freeze paragraph explicitly flagged as the milestone's single
highest-significance remaining gap. A new CPU-level primitive,
`am_cpu_raise_exception`, is introduced alongside exactly two real
opcodes: `ILLEGAL` (`0x4AFC`, the one MC68000 opcode the ISA itself
reserves as always-illegal-by-definition) and `RTE` (`0x4E73`, the
matching return mechanism). This is the fortieth Release executed
under the CPU Architecture Release Optimization Protocol, and the
first Release since R0123 (ADR-0008) to introduce a new ADR.

---

# 2. Architectural Rationale

Prior to this Release, exception handling in this codebase consisted
of exactly one thing: `am_cpu_reset` reads two hardcoded literal
addresses (`0x00000000`/`0x00000004`) and sets Supervisor/clears
Trace — a RESET-specific sequence, not a general mechanism. Direct
grep confirmed the Supervisor bit in `cpu->sr`, while set by RESET,
is never READ anywhere to gate or restrict behavior — introducing
exception entry is purely additive, no existing frozen handler needs
to change.

Exception entry is architecturally different in kind from every prior
Release in this project's history: it is a second flow-control
mechanism, distinct from normal sequential/branch-based dispatch,
involving a privilege-mode switch, a dedicated vector table, and a
6-byte (SR+PC) stack-frame shape that BSR's own R0022 precedent
(PC-only, 4 bytes) does not cover. This crosses the same kind of
boundary ADR-0004/0005/0006 were each written for — see
`docs/adr/0009-cpu-exception-entry-primitive.md` for the full
Alternatives Considered / Decision / Consequences treatment.

**A narrower risk resolved before any code was written**:
`AM_ERROR_OPCODE_NOT_IMPLEMENTED` (R0004) has an explicit, already-
documented "legal but undecoded" contract that dozens of frozen
regression tests assert on. A naive "any unmatched opcode raises
Illegal Instruction" scope would have silently broken that contract.
This Release avoids that by construction: it wires exactly one
ISA-reserved-illegal opcode (`0x4AFC`), not a general dispatch-loop
fallback reinterpretation.

**Scope-bundling decision**: `am_cpu_raise_exception` is paired with
BOTH `ILLEGAL` (entry) and `RTE` (return) in this one Release,
mirroring BSR+RTS's own R0022 precedent of bundling a push mechanism
with its own matching pop mechanism rather than leaving a "how do you
ever get back" capability gap.

---

# 3. Engineering Goal

Introduce `am_cpu_raise_exception(am_cpu_t*, am_memory_t*, uint8_t
vector_number)`: reads the handler address from `vector_number * 4`,
pushes a 6-byte frame (PC then SR, the real hardware push order) onto
`ssp` explicitly, sets Supervisor, clears Trace, and jumps to the
handler. Wire `ILLEGAL` (`0x4AFC`) to call it with vector 4. Wire
`RTE` (`0x4E73`) to reverse the frame and restore `sr`/`pc`.

---

# 4. Scope

### Included

- New public primitive `am_cpu_raise_exception`
- 2 new opcode constant pairs (`AM_CPU_OPCODE_ILLEGAL_MASK`/`MATCH`,
  `AM_CPU_OPCODE_RTE_MASK`/`MATCH`)
- 2 new private handlers (`handle_illegal`, `handle_rte`)
- 2 new table rows in `k_opcode_table`
- New test file `tests/machine/test_cpu_exception.c` (18 tests)
- `docs/adr/0009-cpu-exception-entry-primitive.md` — new ADR

### Excluded

- Reinterpreting `AM_ERROR_OPCODE_NOT_IMPLEMENTED`'s own dispatch-loop
  fallback as a general Illegal Instruction trigger — explicitly
  rejected, see ADR-0009's own Alternatives Considered
- TRAP, Privilege Violation, Address Error, and Interrupts/
  autovectoring — each named as a distinct future candidate in
  ADR-0009's own Future Implications section
- RTE's own real-hardware privilege-violation enforcement (executing
  RTE outside Supervisor mode should itself raise Privilege
  Violation) — no privilege-checking machinery exists anywhere yet;
  documented as a real, tracked limitation, not hidden
- Odd-address (Address Error) checking — unchanged posture
- Any change to `am_machine_step`, `am_machine.c`, or `am_machine.h`
  — zero diff, verified
- Interrupts, DMA, bus arbitration/contention, cycle-accurate timing
- The historical Amiga memory map
- A Machine Bus abstraction (ADR-0005's scope unchanged)
- Raspberry Pi 4 / bare-metal target work of any kind

---

# 5. Dependencies

R0004 (`am_cpu_execute_instruction`, ADR-0006, and
`AM_ERROR_OPCODE_NOT_IMPLEMENTED`'s own "legal but undecoded"
contract) — unchanged and reused. R0022 (BSR/RTS) — the closest
existing stack-push/pop precedent, explicitly diverged from for
explicit-ssp-targeting reasons documented in ADR-0009. RESET's own
vector-read precedent (`am_cpu_reset`), extended to a general vector.

---

# 6. Inputs

- Aminds Development Manifest v1.3 (Sec 20.2 names exception handling
  as a required accuracy dimension)
- Aminds Strategic Roadmap v1.3
- Dedicated Gate 0 background research into exception-architecture
  scoping (this Release crosses an ADR-worthy boundary, unlike every
  Release in the R0269-R0278 sequence)
- Direct inspection of `am_cpu_reset`, `am_cpu_get_a7`/`set_a7`, and
  a full-codebase grep confirming the Supervisor bit's own
  never-read status prior to this Release
- ADR-0005, ADR-0006, ADR-0007 (read in full to inform ADR-0009's own
  Alternatives Considered and Decision sections)
- Motorola MC68000 Family Programmer's Reference Manual (Authorized
  Technical Ground Truth, Manifest Sec 4.3.1) — exception stack frame
  shape and push order

---

# 7. Outputs

- `am_cpu_raise_exception` — a new, isolated, directly host-testable
  CPU-level primitive
- `ILLEGAL` (`0x4AFC`) and `RTE` (`0x4E73`) correctly decoded and
  wired
- `tests/machine/test_cpu_exception.c` — 18 tests, all passing
- `docs/adr/0009-cpu-exception-entry-primitive.md`
- A passing static check confirming no dynamic allocation was
  introduced

---

# 8. Deliverables

```
include/aminds/
    am_cpu.h        (add am_cpu_raise_exception declaration,
                     2 opcode constant pairs)

src/machine/
    am_cpu.c        (add am_cpu_raise_exception, 2 handlers,
                     2 table rows)

tests/machine/
    test_cpu_exception.c    (NEW FILE, 18 tests)

docs/adr/
    0009-cpu-exception-entry-primitive.md    (NEW ADR)

CMakeLists.txt   (new test_cpu_exception executable + verify target
                  wiring; COMMENT/echo wording updated)
```

`src/machine/am_machine.c`, `include/aminds/am_machine.h`,
`include/aminds/am_status.h`, `include/aminds/am_memory.h` /
`src/machine/am_memory.c`, and every pre-R0279 test file are
explicitly NOT in this list.

---

# 9. Acceptance Criteria

R0279 is considered complete when:

- `aminds_machine` and all test executables build successfully under
  the same warnings-as-errors configuration established in R0001;
- all 18 new tests in `test_cpu_exception.c` pass;
- all other prior test suites continue to pass unchanged;
- `check_no_dynamic_allocation.sh` passes;
- `git diff` on `src/machine/am_machine.c`, `include/aminds/am_machine.h`,
  `include/aminds/am_status.h`, `include/aminds/am_memory.h` /
  `src/machine/am_memory.c` is empty;
- a dedicated test confirms the real hardware push order (PC first,
  at the higher address; SR second, at the new top of stack);
- a dedicated test confirms Supervisor is set and Trace is cleared on
  entry, with the interrupt priority mask and every CCR bit (X/N/Z/
  V/C) left unchanged;
- a dedicated test confirms `ssp` is targeted explicitly even when
  the CPU is in simulated user mode beforehand;
- a dedicated test confirms a vector-read failure, a PC-push failure,
  and an SR-push failure each correctly leave the cpu (and, for the
  vector-read and PC-push cases, memory) completely unchanged on
  their own failure, with the PC-push-failure case additionally
  confirming memory is untouched even though the vector read already
  succeeded;
- a dedicated test confirms `ILLEGAL` genuinely raises vector 4
  end-to-end and pushes the address of the `ILLEGAL` opcode itself
  (pc never advanced past it);
- a dedicated regression test confirms TRAP #0 (`0x4E40`) still
  returns `AM_ERROR_OPCODE_NOT_IMPLEMENTED` unchanged, confirming the
  "legal but undecoded" contract is untouched by this Release;
- a dedicated round-trip test executes `ILLEGAL` then `RTE` and
  confirms complete state restoration (pc, sr including Supervisor/
  Trace, and ssp), mirroring BSR+RTS's own established round-trip
  test precedent.

### Note: fortieth consecutive Release, one bug caught and fixed during test authoring

All 18 tests passed after one authoring-time correction: an initial
test used `0x00000400` (exactly Memory's own 1024-byte bound) as a
fetch address, which is a valid bare `pc` value but out-of-range for
an actual opcode fetch (`address+2 <= 1024` requires `address <=
1022`). Caught immediately via a failing first test run, not
discovered later — corrected to `0x00000200` throughout the file
before freeze.

---

# 10. Observable Result

Running `cmake --build build --target verify` prints the results of
every prior Release's checks plus `test_cpu_exception`'s own 18
tests, all passing. Given `cpu->pc = 0x100`, `cpu->ssp = 0x300`,
vector 4's own table entry holding `0x200`, and the opcode `0x4AFC`
(`ILLEGAL`) at `0x100`: executing it leaves `cpu->pc = 0x200`,
`cpu->ssp = 0x2FA`, memory at `0x2FC` holding `0x00000100` (the
`ILLEGAL` opcode's own address), memory at `0x2FA` holding the
pre-exception `sr`, and Supervisor set. Executing `RTE` (`0x4E73`) at
`0x200` afterward restores `cpu->pc = 0x100`, `cpu->sr` to its exact
pre-exception value, and `cpu->ssp = 0x300` — a complete round trip.

---

# 11. Validation

- **Host-Side Automated Validation:** `test_cpu_exception` (see
  Section 9) and the full regression suite, plus
  `check_no_dynamic_allocation.sh`.
- **Bare-Metal Target Validation:** Not applicable — see
  `target/NOT_APPLICABLE.md`.

Full detail in `specs/validation_strategy.md`.

---

# 12. Gate Evaluation

- Gate 0 — Release Planning (dedicated background Gate 0 research
  into exception-architecture scoping, re-reading ADR-0005/0006/0007
  in full, direct inspection of `am_cpu_reset` and the A7-alias
  helpers, a full-codebase grep confirming the Supervisor bit's own
  never-read status, and a deliberate scope-bundling judgment call
  justified by direct appeal to the BSR+RTS/R0022 precedent)
- Gate 1 — Specification Approval
- Gate 2 — Architecture Review (new ADR — see
  `docs/adr/0009-cpu-exception-entry-primitive.md` and
  `docs/README.md`)
- Gate 3 — Implementation Readiness
- Gate 4 — Dual-Layer Validation (Host-Side satisfied; Bare-Metal
  Target Not Applicable to this Release, per Section 11) — one
  authoring-time test-data bug caught and fixed on first test run
  (see Section 9's own Note), zero production-code rework required
- Gate 5 — Release Freeze

---

# 13. Freeze Conditions

As every prior Release: all acceptance criteria satisfied, validation
evidence recorded, documentation updated, all deliverables committed.

---

# 14. Out of Scope

TRAP, Privilege Violation, Address Error, Interrupts/autovectoring.
RTE's own privilege-violation enforcement. Odd-address checking. No
change to `am_machine_step`/`am_machine.c`/`am_machine.h`. No DMA,
bus arbitration, or cycle timing beyond what already exists. No
historical Amiga memory map. No Machine Bus. No Raspberry Pi 4 /
bare-metal target work.

---

# 15. Next Release

Not fully prescribed by this document. Per the Release Optimization
Protocol, the next Release's own scope will be determined from the
actual repository state at that time. ADR-0009's own Future
Implications section names four concrete candidates for extending or
closing gaps around this same primitive: TRAP (the smallest next
extension — structurally similar to ILLEGAL, deriving its vector from
the opcode's own low nibble instead of a fixed constant), Privilege
Violation (requires the still-nonexistent SR-write privilege check,
at which point RTE's own missing enforcement should be closed in the
same Release), Address Error (a materially larger Release touching
every fallible Memory-access handler), and Interrupts/autovectoring
(blocked until the Machine Timing milestone provides a real clock).
Other standing candidates unrelated to exception architecture remain:
MULU/MULS/DIVU/DIVS, ABCD/SBCD/NBCD, CMPM, and ANDI/ORI/EORI
`#imm,SR` (still blocked pending the same privilege-checking
machinery Privilege Violation would introduce).

---

# 16. Release Directory Structure

Follows the Manifest's Standard Release Directory Structure (Sec 30.2):

```
releases/
└── R0279_CPU_Exception_Illegal_Instruction/
    ├── R0279_CPU_Exception_Illegal_Instruction.md
    ├── specs/
    │   ├── exception_illegal_instruction_semantics.md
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
