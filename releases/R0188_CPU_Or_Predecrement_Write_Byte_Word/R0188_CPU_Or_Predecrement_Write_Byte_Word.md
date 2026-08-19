# Release R0188
## CPU Or: Predecrement, Byte/Word, Write Direction

**Release ID:** R0188
**Status:** FROZEN (2026-08-19 — Host-Side validation confirmed on Debian ARM64)
**Milestone:** CPU Architecture
**Manifest Version:** 1.3
**Roadmap Version:** 1.3

---

# 1. Purpose

R0188 decodes and executes `OR.B Dn,-(An)` and `OR.W Dn,-(An)` —
Predecrement's own byte/word wave, WRITE direction, mirroring AND's
own R0155 establishment pattern. With this Release, OR's own
Predecrement mechanism is 100% complete at every size and direction.

---

# 2. Architectural Rationale

From R0187's own byte/word read-direction `MATCH = 0x8020`/`0x8060`,
the write direction is at the established `+0x100` opmode step
(`MATCH = 0x8120`/`0x8160`) — cross-checked against AND's own actual
`AM_CPU_OPCODE_AND_B_DN_PD_MATCH = 0xC120` /
`AM_CPU_OPCODE_AND_W_DN_PD_MATCH = 0xC160`.

**No new ADR is introduced** — OR's own fresh sub-streak continues
unbroken since R0177's own re-entry into `<ea>` work.

**DECREMENT-THEN-READ-MODIFY-WRITE at narrow width, confirmed by
direct inspection of AND's own `handle_and_b_dn_pd`/`handle_and_w_dn_pd`**:
combines R0186's own `.L`-size decrement-then-read-modify-write
ordering with R0180's own narrow-width write-direction idiom. The
byte-size A7 stack-alignment exception (`predecrement_byte_amount`)
applies identically to the WRITE direction, re-verified fresh for OR
by direct inspection of AND's own handler — not merely assumed to
transfer from R0187's own READ-direction finding. Word size has no
such exception at either direction.

TWO fallible Memory operations per size, sharing one bounds check at
the same address (the "shared bounds check" finding first established
at R0178, re-confirmed at R0180/R0182/R0184/R0186). CCR reuses R0180's
own byte/word write-direction formula unchanged.

`tests/machine/test_cpu_or.c` is **extended in place** with 42 new
tests. All 42 passed on the first full build/test run — zero
test-authoring bugs, directly applying the lesson from AND's own R0154
`repeated_n_times_is_reproducible` bug: both tests here pre-set memory
at EVERY address the four-instruction predecrement sequence visits.

---

# 3. Engineering Goal

Extend the opcode dispatch table with two handlers that decrement the
destination address register by the correct amount (respecting the A7
byte-size exception), read the old byte/word value at the new address,
OR it with the low byte/word of the source data register, write the
result back to that same new address, and set N/Z (V/C unconditionally
cleared, X untouched).

---

# 4. Scope

### Included

- `AM_CPU_OPCODE_OR_B_DN_PD_MASK`/`MATCH`,
  `AM_CPU_OPCODE_OR_W_DN_PD_MASK`/`MATCH` — public constants
- `handle_or_b_dn_pd`, `handle_or_w_dn_pd` — two new private handlers
- Two new table rows in `k_opcode_table` (now three hundred and
  thirty-one entries)
- Host-Side Automated Validation: 42 new tests / 87 new checks added
  to `tests/machine/test_cpu_or.c` (extended, not forked)

### Excluded

- Displacement and every other OR addressing-mode mechanism beyond
  Predecrement
- EOR's own `<ea>` support
- Every other non-MOVE/non-ADD/non-SUB/non-CMP/non-AND instruction
  family's own addressing-mode support
- JMP, JSR
- Odd-`pc`/odd-address (Address Error) checking — unchanged posture
- Any change to `am_machine_step`, `am_machine.c`, `am_machine.h`,
  `am_status.h`, or `am_memory.h`/`.c` — zero diff, re-verified
- Interrupts, DMA, bus arbitration/contention, cycle-accurate timing
- The historical Amiga memory map
- A Machine Bus abstraction (ADR-0005's scope unchanged)
- Raspberry Pi 4 / bare-metal target work of any kind (`src/hal/rpi4/`
  untouched)

---

# 5. Dependencies

R0187 (frozen, OR.B/W -(An),Dn) — the read-direction A7 exception
finding. R0186 (frozen, OR.L Dn,-(An)) — the `.L`-size decrement-
then-read-modify-write ordering. R0180 (frozen, OR.B/W Dn,(An)) — the
narrow-width write-direction read-modify-write idiom. R0155 (frozen,
AND.B/W Dn,-(An)) — the Predecrement byte/word write-direction shape,
reused directly.

---

# 6. Inputs

- Aminds Development Manifest v1.3
- Aminds Strategic Roadmap v1.3
- `include/aminds/am_cpu.h`'s own `AM_CPU_OPCODE_AND_B_DN_PD_MASK`/
  `MATCH`/`AM_CPU_OPCODE_AND_W_DN_PD_MASK`/`MATCH` and
  `src/machine/am_cpu.c`'s own `handle_and_b_dn_pd`/
  `handle_and_w_dn_pd` — the Predecrement byte/word write-direction
  template, confirmed by direct inspection this Release

---

# 7. Outputs

- Two new table entries correctly decoding `OR.B Dn,-(An)` and
  `OR.W Dn,-(An)`, including correct `pc+=2` advancement, correct
  per-size decrement amounts (including the A7 exception at byte
  size), and non-collision proofs against OR.L Dn,-(An) (R0186),
  OR.B/W -(An),Dn (R0187), OR.B/W Dn,(An) (R0180), OR.B/W Dn,Dn
  (R0019), the sibling byte/word row, and DIVU.W's own opmode-011
  shape
- `tests/machine/test_cpu_or.c` extended with 42 new tests / 87 new
  checks (801 total in this suite)
- OR's own Predecrement mechanism 100% complete at every size and
  direction — the THIRD of OR's own ten mechanisms to reach that
  full state

---

# 8. Deliverables

```
include/aminds/
    am_cpu.h      (add OR_B_DN_PD / OR_W_DN_PD opcode constants)

src/machine/
    am_cpu.c      (add handle_or_b_dn_pd, handle_or_w_dn_pd, 2 table
                    rows)

tests/machine/
    test_cpu_or.c   (or_b_dn_pd_opcode()/or_w_dn_pd_opcode() helpers,
                      42 new test functions, updated main())
```

No new ADR. `src/machine/am_machine.c`, `include/aminds/am_machine.h`,
`include/aminds/am_status.h`, `include/aminds/am_memory.h`/`.c`,
`src/hal/rpi4/`, `tests/machine/test_cpu_and.c`, and every other
pre-R0188 test file are explicitly NOT in this list.

---

# 9. Acceptance Criteria

R0188 is considered complete when:

- `aminds_machine` and all twenty test executables build successfully
  under the same warnings-as-errors configuration established in
  R0001;
- every check in `test_cpu_or` (801 checks, including R0016's/R0019's/
  R0177-R0187's own 714 unchanged) passes;
- all other prior test suites continue to pass unchanged;
- `git diff --stat` on every other pre-R0188 test file shows zero
  changes;
- `check_no_dynamic_allocation.sh` passes;
- `git diff` on `src/machine/am_machine.c`, `include/aminds/am_machine.h`,
  `include/aminds/am_status.h`, `include/aminds/am_memory.h`/`.c`, and
  `CMakeLists.txt` is empty;
- A7 aliasing confirmed at the destination role in both privilege
  modes at byte size (the `-2` exception explicitly re-confirmed for
  the write direction), and in supervisor mode at word size;
- BOTH fallible Memory operations per size are documented, with the
  shared-bounds-check finding explicitly recorded rather than silently
  assumed;
- non-collision is confirmed against OR.L Dn,-(An) (R0186), OR.B/W
  -(An),Dn (R0187), OR.B/W Dn,(An) (R0180), OR.B/W Dn,Dn (R0019),
  the sibling byte/word row, and DIVU.W's own opmode-011 shape.

---

# 10. Observable Result

Given `OR.B D1,-(A0)` at `pc=0x10` with `A0=0x101`, `D1=0xF0`, and
Memory[0x100]=0x0F, `A0` becomes `0x100`, Memory[0x100] receives
`0xFF`, and `pc` advances by exactly 2. Given `OR.B D1,-(A7)` in user
mode with `usp=0x102`, `usp` becomes `0x100` after the write (the A7
byte-size exception, re-confirmed for the write direction).

---

# 11. Validation

- **Host-Side Automated Validation:** `test_cpu_or` (see Section 9)
  and the full regression suite, plus `check_no_dynamic_allocation.sh`.
- **Bare-Metal Target Validation:** Not applicable — see
  `target/NOT_APPLICABLE.md`.

---

# 12. Gate Evaluation

- Gate 0 — Release Planning
- Gate 1 — Specification Approval
- Gate 2 — Architecture Review (no new ADR — see `docs/README.md`)
- Gate 3 — Implementation Readiness
- Gate 4 — Dual-Layer Validation (Host-Side satisfied; Bare-Metal
  Target Not Applicable to this Release)
- Gate 5 — Release Freeze

---

# 13. Freeze Conditions

As R0001-R0187: all acceptance criteria satisfied, validation evidence
recorded, documentation updated, all deliverables committed.

---

# 14. Out of Scope

Displacement and every other OR addressing-mode mechanism. EOR's own
`<ea>` support. Every other non-MOVE/non-ADD/non-SUB/non-CMP/non-AND
instruction family's own addressing-mode support. JMP, JSR. No
odd-address checking. No change to
`am_machine_step`/`am_machine.c`/`am_machine.h`/`am_memory.*`/
`src/hal/rpi4/`. No interrupts, DMA, bus arbitration, or cycle timing.
No historical Amiga memory map. No Machine Bus. No Raspberry Pi 4 /
bare-metal target work.

---

# 15. Next Release

Not prescribed by this document. With Predecrement now 100% complete
at every size and direction, the natural candidate is OR's own FOURTH
addressing-mode mechanism, Displacement, mirroring AND's own
R0156-R0158 establishment pattern. The choice is made by that
Release's own Research and Release Planning.

---

# 16. Release Directory Structure

```
releases/
└── R0188_CPU_Or_Predecrement_Write_Byte_Word/
    ├── R0188_CPU_Or_Predecrement_Write_Byte_Word.md   (this document)
    ├── specs/
    │   ├── or_dn_pd_semantics_bw.md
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
