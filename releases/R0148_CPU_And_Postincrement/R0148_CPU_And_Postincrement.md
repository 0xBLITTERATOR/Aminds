# Release R0148
## CPU And: Postincrement

**Release ID:** R0148
**Status:** FROZEN (2026-08-19 — Host-Side validation confirmed on Debian ARM64)
**Milestone:** CPU Architecture
**Manifest Version:** 1.3
**Roadmap Version:** 1.3

---

# 1. Purpose

R0148 decodes and executes `AND.L (An)+,Dn` — AND's own SECOND
addressing-mode mechanism, Postincrement, READ direction, mirroring
ADD's own R0063/SUB's own R0091 establishment pattern.

---

# 2. Architectural Rationale

From AND.L (An),Dn's own R0144 `MATCH = 0xC090`, Postincrement is
ea-mode `011` (`+0x08` step from Address Register Indirect's own
`010`). `MATCH = 0xC098`, reused from ADD's own R0063 finding
(`AM_CPU_OPCODE_ADD_L_PI_DN_MATCH = 0xD098`, from its own `0xD090`).

**No new ADR is introduced** — the 5th consecutive Release in AND's
own fresh sub-streak (25th overall since R0123's own ADR-0008).

**READ-THEN-INCREMENT ordering**, confirmed by direct inspection of
ADD's own `handle_add_l_pi_dn`: the source is read at the
PRE-increment address FIRST; only on a successful read is the address
register incremented by 4 (the `.L` operand's own width). A failed
read leaves the address register completely untouched. ONE fallible
Memory operation. A7 exception NOT APPLICABLE at `.L` size (the
`+2`/`-2` A7 stack-alignment exception only matters for byte-size
Postincrement/Predecrement, confirmed at MOVE's own R0029) —
re-confirmed independently: both usp and ssp increment by the full 4
when aliased as A7. CCR reuses AND.L (An),Dn's own R0144 formula
unchanged.

`tests/machine/test_cpu_and.c` is **extended in place** with 19 new
tests, including the dedicated "reads before incrementing" test that
places different values at the pre- and post-increment addresses to
prove the ordering directly. All 19 passed on the first full
build/test run — zero test-authoring bugs.

---

# 3. Engineering Goal

Extend the opcode dispatch table with one handler that reads the
32-bit value at the address held in the source address register,
increments that register by 4, ANDs the read value into the
destination data register, stores the result, and sets N/Z (V/C
unconditionally cleared, X untouched).

---

# 4. Scope

### Included

- `AM_CPU_OPCODE_AND_L_PI_DN_MASK`/`MATCH` — public constants
- `handle_and_l_pi_dn` — one new private handler
- One new table row in `k_opcode_table` (now two hundred and
  seventy-one entries)
- Host-Side Automated Validation: 19 new tests / 37 new checks added
  to `tests/machine/test_cpu_and.c` (extended, not forked)

### Excluded

- AND's own WRITE-direction form at this mechanism (`AND.L Dn,(An)+`)
- `AND.B/W (An)+,Dn` (the byte/word wave)
- Every other AND addressing-mode mechanism beyond Postincrement
- OR/EOR's own `<ea>` support
- Every other non-MOVE/non-ADD/non-SUB/non-CMP instruction family's
  own addressing-mode support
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

R0144 (frozen, AND.L (An),Dn) — the CCR formula. R0063 (frozen,
ADD)/R0091 (frozen, SUB) — the read-then-increment Postincrement shape
and the `0xF1F8` MASK, reused directly.

---

# 6. Inputs

- Aminds Development Manifest v1.3
- Aminds Strategic Roadmap v1.3
- `include/aminds/am_cpu.h`'s own `AM_CPU_OPCODE_ADD_L_PI_DN_MASK`/
  `MATCH` and `src/machine/am_cpu.c`'s own `handle_add_l_pi_dn` — the
  Postincrement address-computation template, confirmed by direct
  inspection this Release

---

# 7. Outputs

- One new table entry correctly decoding `AND.L (An)+,Dn`, including
  correct read-then-increment ordering, correct `pc+=2` advancement,
  and non-collision proofs against AND.L (An),Dn (R0144), AND.L Dn,Dn
  (R0016), and MULU.W's own opmode-011 shape
- `tests/machine/test_cpu_and.c` extended with 19 new tests / 37 new
  checks (349 total in this suite)
- AND's own Postincrement mechanism established at `.L` size, its own
  READ direction — the SECOND of AND's own ten mechanisms

---

# 8. Deliverables

```
include/aminds/
    am_cpu.h      (add AND_L_PI_DN opcode constants)

src/machine/
    am_cpu.c      (add handle_and_l_pi_dn, 1 table row)

tests/machine/
    test_cpu_and.c   (and_l_pi_opcode() helper, 19 new test
                       functions, updated main())
```

No new ADR. `src/machine/am_machine.c`, `include/aminds/am_machine.h`,
`include/aminds/am_status.h`, `include/aminds/am_memory.h`/`.c`,
`src/hal/rpi4/`, `tests/machine/test_cpu_or.c`, and every other
pre-R0148 test file are explicitly NOT in this list.

---

# 9. Acceptance Criteria

R0148 is considered complete when:

- `aminds_machine` and all twenty test executables build successfully
  under the same warnings-as-errors configuration established in
  R0001;
- every check in `test_cpu_and` (349 checks, including R0016's-R0147's
  own 312 unchanged) passes;
- all other prior test suites continue to pass unchanged;
- `git diff --stat` on every other pre-R0148 test file shows zero
  changes;
- `check_no_dynamic_allocation.sh` passes;
- `git diff` on `src/machine/am_machine.c`, `include/aminds/am_machine.h`,
  `include/aminds/am_status.h`, `include/aminds/am_memory.h`/`.c`, and
  `CMakeLists.txt` is empty;
- read-then-increment ordering confirmed via a directed test with
  different pre-/post-increment values;
- the address register increments by exactly 4, confirmed via a
  directed test;
- A7 aliasing confirmed at the source role in both privilege modes,
  including the full `+4` increment (no A7 exception at `.L` size);
- the source read failure leaves the address register untouched;
- non-collision confirmed against AND.L (An),Dn (R0144), AND.L Dn,Dn
  (R0016), and MULU.W's own opmode-011 shape.

---

# 10. Observable Result

Given `AND.L (A0)+,D1` at `pc=0x10` with `A0=0x100`, `D1=0xFF00FF00`,
and Memory[0x100..0x103]=0xFFFF0000, `D1` receives `0xFF000000`, `A0`
becomes `0x104`, and `pc` advances by exactly 2.

---

# 11. Validation

- **Host-Side Automated Validation:** `test_cpu_and` (see Section 9)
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

As R0001-R0147: all acceptance criteria satisfied, validation evidence
recorded, documentation updated, all deliverables committed.

---

# 14. Out of Scope

AND's own WRITE-direction form at this mechanism. `AND.B/W (An)+,Dn`.
Every other AND addressing-mode mechanism. OR/EOR's own `<ea>`
support. Every other non-MOVE/non-ADD/non-SUB/non-CMP instruction
family's own addressing-mode support. JMP, JSR. No odd-address
checking. No change to `am_machine_step`/`am_machine.c`/
`am_machine.h`/`am_memory.*`/`src/hal/rpi4/`. No interrupts, DMA, bus
arbitration, or cycle timing. No historical Amiga memory map. No
Machine Bus. No Raspberry Pi 4 / bare-metal target work.

---

# 15. Next Release

Not prescribed by this document. The natural candidate is AND's own
write-direction mirror at this same mechanism, `AND.L Dn,(An)+`,
mirroring ADD's own R0064/SUB's own R0092 establishment pattern. The
choice is made by that Release's own Research and Release Planning.

---

# 16. Release Directory Structure

```
releases/
└── R0148_CPU_And_Postincrement/
    ├── R0148_CPU_And_Postincrement.md   (this document)
    ├── specs/
    │   ├── and_pi_dn_semantics.md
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
