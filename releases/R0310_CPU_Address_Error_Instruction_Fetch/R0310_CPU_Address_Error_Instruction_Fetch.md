# Release R0310
## CPU Address Error, instruction-fetch alignment only

**Release ID:** R0310
**Status:** FROZEN (2026-08-22 — Host-Side validation confirmed on Debian ARM64)
**Milestone:** CPU Architecture
**Manifest Version:** 1.3
**Roadmap Version:** 1.3

---

# 1. Purpose

R0310 implements Address Error (vector 3), scoped conservatively to
instruction-fetch alignment checking only. This is this codebase's
own first genuinely new exception-frame mechanism since ILLEGAL/RTE
(R0279, ADR-0009), and requires its own new ADR (ADR-0010). This is
the seventy-first Release executed under the CPU Release Optimization
Protocol.

---

# 2. Architectural Rationale

**A genuinely different exception-frame shape**: real MC68000
hardware's own Address Error trap pushes the "Group 0" frame — 7
words (14 bytes): PC, SR, the instruction register IR, the faulting
access address, and a status word (read/write, instruction/data, a
3-bit function code). This is significantly more complex than the
simple 6-byte (PC, SR) frame every other exception trigger in this
codebase (ILLEGAL, TRAP, CHK, TRAPV, DIVU's/DIVS's zero-divide) uses.
Cross-checked directly against Musashi's own `m68ki_stack_frame_
buserr` before any code was written, the same discipline R0304's/
R0306's/R0309's own explicit lessons established.

**A new, standalone primitive, not an overload**: `am_cpu_raise_
address_error` is introduced separately from `am_cpu_raise_exception`
rather than extending the latter's own signature — forcing both frame
shapes into one signature would burden every one of `am_cpu_raise_
exception`'s own five existing callers with meaningless placeholder
parameters for fields their own triggers never use.

**A disclosed placeholder, not a silent gap**: the Group-0 frame's own
IR field is pushed as `0x0000` for this Release's own instruction-
fetch trigger specifically. No opcode is ever successfully fetched
when the fetch ADDRESS itself is the fault, and this codebase's own
single-call execution model (ADR-0006) tracks no persistent "current
instruction register" state between calls — there is genuinely no
real value to report, not merely an unimplemented one. Stated
explicitly in both ADR-0010 and the primitive's own doc comment.

**Deliberately conservative scope, matching this project's own
repeated "prove the mechanism on the simplest trigger first"
discipline**: ADR-0009 explicitly flagged Address Error as "a
materially larger Release, since it would touch every fallible
Memory-access handler." Rather than sweep the odd-address check
across roughly 1165 `k_opcode_table` entries' own read/write call
sites in one pass, this Release wires exactly ONE trigger — an odd
`pc` reaching `am_cpu_execute_instruction`'s own single, already-
existing choke point — proving the genuinely new Group-0 frame
mechanism completely and correctly in the lowest-risk possible
context. Word/long DATA-access alignment (inside individual
instruction handlers) is explicitly deferred, matching CHK's own
R0298 -> R0299, MULU's/MULS's own R0302 -> R0303, and DIVU's/DIVS's
own R0304 -> R0305 precedent, now applied to breadth of Memory-access
call sites rather than addressing-mode variety.

**Two genuine regressions found and fixed, not hidden**: introducing
real alignment enforcement for the first time meant any pre-existing
test that (harmlessly, before this Release) used an odd `pc` as an
arbitrary Memory location would now behave differently. A proactive
scan of the ENTIRE test suite for odd `cpu.pc` assignments found
exactly three occurrences: two in `test_cpu_addx_subx.c` (genuine
regressions, fixed by moving to the nearest even address) and one in
`test_cpu_exception.c` (calls `am_cpu_raise_exception` directly,
bypassing `am_cpu_execute_instruction` entirely, so unaffected).

---

# 3. Engineering Goal

Introduce the real Group-0 exception frame mechanism and wire it to
the single lowest-risk trigger (instruction-fetch alignment), proving
it correctly before any future Release extends it to data-access
alignment checking.

---

# 4. Scope

### Included

- New ADR-0010, documenting the Group-0 frame decision
- New primitive `am_cpu_raise_address_error` in `am_cpu.c`/`am_cpu.h`
- One new check inside `am_cpu_execute_instruction`: an odd `pc`
  raises Address Error before the opcode read is attempted
- New test file `tests/machine/test_cpu_address_error.c` (26 checks)
- Correction of two genuine regressions in `test_cpu_addx_subx.c`
  (odd `pc` values moved to the nearest even address)
- Correction of `am_cpu_execute_instruction`'s own stale doc comment
  in `am_cpu.h`, which had claimed no alignment check was performed

### Excluded

- Word/long DATA-access alignment checking (inside individual
  instruction handlers' own Memory reads/writes) — the "materially
  larger" rollout ADR-0009 originally anticipated, deliberately
  deferred to future Release(s)
- Byte-sized accesses of any kind — real MC68000 hardware has no
  alignment constraint on byte accesses, unaffected by this Release
- `am_cpu_reset`'s own vector reads — unchecked, unaffected by this
  Release
- Privilege Violation, Interrupts/autovectoring — ADR-0009's own
  remaining named candidate and timing-blocked item, unaffected
- Any change to `am_machine_step`, `am_machine.c`, or `am_machine.h`
  — zero diff, verified
- Interrupts, DMA, bus arbitration/contention, cycle-accurate timing
- The historical Amiga memory map
- A Machine Bus abstraction (ADR-0005's scope unchanged)
- Raspberry Pi 4 / bare-metal target work of any kind

---

# 5. Dependencies

`am_cpu_raise_exception` (R0279/ADR-0009, the sibling primitive this
Release's own new primitive is deliberately kept separate from).
Musashi (the approved secondary cross-check reference), consulted
directly for this Release's own frame-shape derivation before any
constant was written.

---

# 6. Inputs

- ADR-0009's own Future Implications section, naming Address Error
  explicitly as the next candidate and flagging its own larger scope
- Musashi's own cached `m68ki_stack_frame_buserr` and related Address
  Error handling source, consulted directly at Gate 0
- Motorola MC68000 Family Programmer's Reference Manual (Authorized
  Technical Ground Truth, Manifest Sec 4.3.1)

---

# 7. Outputs

- Address Error correctly trapped for any odd-`pc` instruction fetch,
  with the full, correct Group-0 frame pushed
- `tests/machine/test_cpu_address_error.c` — 26 checks, all passing
- Two pre-existing test files' own regressions fixed (one required no
  change after investigation)
- A passing static check confirming no dynamic allocation was
  introduced

---

# 8. Deliverables

```
docs/adr/
    0010-address-error-group-0-exception-frame.md   (NEW ADR)

include/aminds/
    am_cpu.h        (add am_cpu_raise_address_error's own declaration
                     and doc comment; correct am_cpu_execute_
                     instruction's own stale alignment-check claim)

src/machine/
    am_cpu.c        (add am_cpu_raise_address_error; add the odd-pc
                     check as am_cpu_execute_instruction's own first
                     line)

tests/machine/
    test_cpu_address_error.c   (NEW FILE, 26 checks)
    test_cpu_addx_subx.c       (two odd cpu.pc values corrected)

CMakeLists.txt   (new test_cpu_address_error executable + verify
                  target wiring)
```

`src/machine/am_machine.c`, `include/aminds/am_machine.h`,
`include/aminds/am_status.h`, `include/aminds/am_memory.h` /
`src/machine/am_memory.c`, and every other pre-R0310 test file are
explicitly NOT in this list.

---

# 9. Acceptance Criteria

R0310 is considered complete when:

- `aminds_machine` and all test executables build successfully under
  the same warnings-as-errors configuration established in R0001;
- all 26 new checks pass;
- all other prior test suites continue to pass unchanged, INCLUDING
  the two corrected `test_cpu_addx_subx.c` checks;
- `check_no_dynamic_allocation.sh` passes;
- `git diff` on `src/machine/am_machine.c`, `include/aminds/am_machine.h`,
  `include/aminds/am_status.h`, `include/aminds/am_memory.h` /
  `src/machine/am_memory.c` is empty;
- a dedicated test confirms the full 7-word Group-0 frame is pushed
  correctly, field by field, at the correct offsets;
- a dedicated test confirms the status word's own bit encoding for
  both read/write and instruction/data combinations;
- a dedicated test confirms Supervisor is set and Trace cleared;
- a dedicated test confirms the disclosed non-atomic push-failure
  policy;
- a dedicated test confirms the live trigger (an odd `pc` reaching
  `am_cpu_execute_instruction`) raises the trap BEFORE any opcode
  read is attempted;
- a dedicated test confirms the function code correctly reflects
  Supervisor vs. User mode;
- a dedicated test confirms an EVEN `pc` is completely unaffected —
  normal instruction execution proceeds exactly as before this
  Release.

---

# 10. Observable Result

Running `cmake --build build --target verify` prints the results of
every prior Release's checks plus `test_cpu_address_error`'s own 26
checks, all passing. Given `cpu->pc = 0x101` (odd) and a vector-3
handler address of `0x200`: executing `am_cpu_execute_instruction`
leaves `cpu->pc = 0x200`, with the pushed frame's own fault address
field reading `0x101` and the status word correctly encoding a read,
instruction-fetch access.

---

# 11. Validation

- **Host-Side Automated Validation:** `test_cpu_address_error` (see
  Section 9) and the full regression suite, plus
  `check_no_dynamic_allocation.sh`.
- **Bare-Metal Target Validation:** Not applicable — see
  `target/NOT_APPLICABLE.md`.

Full detail in `specs/validation_strategy.md`.

---

# 12. Gate Evaluation

- Gate 0 — Release Planning (Musashi's own `m68ki_stack_frame_buserr`
  consulted directly; the Group-0 frame's own field layout and push
  order derived before any code was written; a proactive scan of the
  entire test suite for odd `cpu.pc` values performed before, not
  after, the implementation change)
- Gate 1 — Specification Approval
- Gate 2 — Architecture Review (**new ADR-0010** — the first new ADR
  since ADR-0009, R0279)
- Gate 3 — Implementation Readiness
- Gate 4 — Dual-Layer Validation (Host-Side satisfied; Bare-Metal
  Target Not Applicable to this Release, per Section 11) — the
  mechanism was sanity-checked via a standalone debug program before
  the full test file was written; the full `verify` target was run
  IMMEDIATELY after the implementation change (before writing new
  tests) specifically to catch regressions early, surfacing exactly
  two, both fixed; all 26 new checks passed on the first test run
- Gate 5 — Release Freeze

---

# 13. Freeze Conditions

As every prior Release: all acceptance criteria satisfied, validation
evidence recorded, documentation updated, all deliverables committed.

---

# 14. Out of Scope

Word/long data-access alignment checking. Byte-access alignment (none
exists on real hardware). `am_cpu_reset`'s own vector reads. Privilege
Violation. Interrupts/autovectoring. Any change to `am_machine_step`/
`am_machine.c`/`am_machine.h`. No DMA, bus arbitration, or cycle
timing beyond what already exists. No historical Amiga memory map. No
Machine Bus. No Raspberry Pi 4 / bare-metal target work.

---

# 15. Next Release

Not fully prescribed by this document. Per the Release Optimization
Protocol, the next Release's own scope will be determined from the
actual repository state at that time. Standing candidates: data-
access Address Error (extending the odd-address check to individual
instruction handlers' own word/long Memory reads/writes — the
"materially larger" rollout this Release deliberately deferred, likely
requiring a decision on whether to centralize the check inside
`am_memory_read16`/`read32`/`write16`/`write32` or introduce a CPU-
level wrapper layer), Interrupts/autovectoring (blocked until the
Machine Timing milestone).

---

# 16. Release Directory Structure

Follows the Manifest's Standard Release Directory Structure (Sec 30.2):

```
releases/
└── R0310_CPU_Address_Error_Instruction_Fetch/
    ├── R0310_CPU_Address_Error_Instruction_Fetch.md
    ├── specs/
    │   ├── address_error_instruction_fetch_semantics.md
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
