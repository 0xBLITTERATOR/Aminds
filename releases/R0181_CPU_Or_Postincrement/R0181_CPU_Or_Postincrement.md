# Release R0181
## CPU Or: Postincrement

**Release ID:** R0181
**Status:** FROZEN (2026-08-19 — Host-Side validation confirmed on Debian ARM64)
**Milestone:** CPU Architecture
**Manifest Version:** 1.3
**Roadmap Version:** 1.3

---

# 1. Purpose

R0181 decodes and executes `OR.L (An)+,Dn` — OR's own SECOND
addressing-mode mechanism, Postincrement, READ direction, mirroring
AND's own R0148 establishment pattern for this same mechanism.

---

# 2. Architectural Rationale

From OR.L (An),Dn's own R0177 `MATCH = 0x8090`, Postincrement is
ea-mode `011` (`+0x08` step from Address Register Indirect's own
`010`). `MATCH = 0x8098`, cross-checked against AND's own actual
`AM_CPU_OPCODE_AND_L_PI_DN_MATCH = 0xC098` (from its own `0xC090`, the
identical step).

**No new ADR is introduced.** Full reasoning in `docs/README.md`.

READ-THEN-INCREMENT ordering, confirmed by direct inspection of AND's
own `handle_and_l_pi_dn`: the source is read at the PRE-increment
address FIRST; only on a successful read is the address register
incremented by 4 (the `.L` operand's own width). A failed read leaves
the address register completely untouched. ONE fallible Memory
operation. A7 stack-alignment increment exception NOT APPLICABLE at
`.L` size (the `+2`/`-2` A7 exception only matters for byte-size
Postincrement/Predecrement) — A7 register aliasing itself is still
fully applicable and tested in both privilege modes. CCR reuses OR.L
(An),Dn's own R0177 formula unchanged.

`tests/machine/test_cpu_or.c` is **extended in place** with 19 new
tests, mirroring AND's own R0148 test template exactly (with `|` in
place of `&`).

All 19 new tests passed on the first full build/test run — zero
test-authoring bugs.

---

# 3. Engineering Goal

Extend the opcode dispatch table with a handler that reads a 32-bit
value from the pre-increment address held in a source address
register, ORs it into a destination data register, then increments
the address register by 4 — correctly advancing `pc` by 2 and leaving
`cpu` completely unmodified on the single possible read failure.

---

# 4. Scope

### Included

- `AM_CPU_OPCODE_OR_L_PI_DN_MASK`/`MATCH` — public constants
- `handle_or_l_pi_dn` — one new private handler, reusing
  `am_memory_read32`/`read_address_register`/`write_address_register`
  unchanged
- One new table row in `k_opcode_table` (now three hundred and
  twenty entries)
- Host-Side Automated Validation: 19 new tests / 37 new checks added
  to `tests/machine/test_cpu_or.c` (extended, not forked)

### Excluded

- `OR.L Dn,(An)+` — the write-direction mirror, a later Release
- `OR.B/W (An)+,Dn` (the byte/word read wave)
- Every other OR addressing-mode mechanism (Predecrement,
  Displacement, Indexed, Absolute Short, Absolute Long, PC-relative
  Displacement, PC-relative Indexed, Immediate)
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

R0177 (frozen, OR) — the OR.L CCR formula and Address Register
Indirect base finding. R0148 (frozen, AND) — the Postincrement
read-then-increment template, reused directly.

---

# 6. Inputs

- Aminds Development Manifest v1.3
- Aminds Strategic Roadmap v1.3
- `include/aminds/am_cpu.h`'s own `AM_CPU_OPCODE_AND_L_PI_DN_MASK`/
  `MATCH` and `src/machine/am_cpu.c`'s own `handle_and_l_pi_dn` — the
  Postincrement template, confirmed by direct inspection this Release

---

# 7. Outputs

- One new table entry correctly decoding `OR.L (An)+,Dn`, including
  A7 aliasing confirmed in both privilege modes (with the full `+4`
  increment, no A7 exception at `.L` size) and non-collision against
  `OR.L (An),Dn` (R0177), `OR.L Dn,Dn` (R0016), and DIVU.W's own
  opmode-011 shape
- `tests/machine/test_cpu_or.c` extended with 19 new tests / 37 new
  checks (349 total in this suite)
- OR's own SECOND addressing-mode mechanism is now established at
  `.L` size, its own READ direction

---

# 8. Deliverables

```
include/aminds/
    am_cpu.h      (add OR_L_PI_DN opcode constants)

src/machine/
    am_cpu.c      (add handle_or_l_pi_dn, 1 table row)

tests/machine/
    test_cpu_or.c   (or_l_pi_opcode() helper, 19 new test
                      functions, updated main())
```

No new ADR. `src/machine/am_machine.c`, `include/aminds/am_machine.h`,
`include/aminds/am_status.h`, `include/aminds/am_memory.h`/`.c`,
`src/hal/rpi4/`, `tests/machine/test_cpu_and.c`, and every other
pre-R0181 test file are explicitly NOT in this list.

---

# 9. Acceptance Criteria

R0181 is considered complete when:

- `aminds_machine` and all twenty test executables build successfully
  under the same warnings-as-errors configuration established in
  R0001;
- every check in `test_cpu_or` (349 checks, including R0016's/R0019's/
  R0177's-R0180's own 312 unchanged) passes;
- all other prior test suites continue to pass unchanged;
- `git diff --stat` on every other pre-R0181 test file shows zero
  changes;
- `check_no_dynamic_allocation.sh` passes;
- `git diff` on `src/machine/am_machine.c`, `include/aminds/am_machine.h`,
  `include/aminds/am_status.h`, `include/aminds/am_memory.h`/`.c`, and
  `CMakeLists.txt` is empty;
- read-then-increment ordering is confirmed via a directed test with
  distinct pre- and post-increment values;
- A7 aliasing is confirmed at the source role, in both privilege
  modes, including the full `+4` increment (no A7 exception at `.L`
  size);
- non-collision against `OR.L (An),Dn` (R0177), `OR.L Dn,Dn` (R0016),
  and DIVU.W's own opmode-011 shape is confirmed.

---

# 10. Observable Result

Given `OR.L (A0)+,D1` at `pc=0x10` with `A0=0x100`, `D1=0xFF00FF00`,
and the long value `0x000000FF` stored at address `0x100`, `D1`
becomes `0xFF00FFFF`, `A0` becomes `0x104`, and `pc` advances by
exactly 2.

---

# 11. Validation

- **Host-Side Automated Validation:** `test_cpu_or` (see Section 9)
  and the full regression suite, plus `check_no_dynamic_allocation.sh`.
- **Bare-Metal Target Validation:** Not applicable — see
  `target/NOT_APPLICABLE.md`.

Full detail in `specs/validation_strategy.md`.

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

As R0001-R0180: all acceptance criteria satisfied, validation evidence
recorded, documentation updated, all deliverables committed.

---

# 14. Out of Scope

`OR.L Dn,(An)+` (write-direction mirror). `OR.B/W (An)+,Dn` (byte/word
wave). Every other OR addressing-mode mechanism. EOR's own `<ea>`
support. Every other non-MOVE/non-ADD/non-SUB/non-CMP/non-AND
instruction family's own addressing-mode support. JMP, JSR. No
odd-address checking. No change to
`am_machine_step`/`am_machine.c`/`am_machine.h`/`am_memory.*`/
`src/hal/rpi4/`. No interrupts, DMA, bus arbitration, or cycle timing.
No historical Amiga memory map. No Machine Bus. No Raspberry Pi 4 /
bare-metal target work.

---

# 15. Next Release

Not prescribed by this document. The natural candidate is `OR.L
Dn,(An)+` — Postincrement's own write-direction mirror, mirroring
AND's own R0149 establishment pattern. The choice is made by that
Release's own Research and Release Planning.

---

# 16. Release Directory Structure

```
releases/
└── R0181_CPU_Or_Postincrement/
    ├── R0181_CPU_Or_Postincrement.md   (this document)
    ├── specs/
    │   ├── or_pi_dn_semantics.md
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
