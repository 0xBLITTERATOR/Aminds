# Release R0186
## CPU Or: Predecrement, Write Direction

**Release ID:** R0186
**Status:** FROZEN (2026-08-19 — Host-Side validation confirmed on Debian ARM64)
**Milestone:** CPU Architecture
**Manifest Version:** 1.3
**Roadmap Version:** 1.3

---

# 1. Purpose

R0186 decodes and executes `OR.L Dn,-(An)` — the write-direction
mirror of OR.L -(An),Dn (R0185), mirroring AND's own R0153
establishment pattern. This closes OR's own Predecrement mechanism at
`.L` size, both directions.

---

# 2. Architectural Rationale

`MATCH = 0x81A0`, from OR.L -(An),Dn's own R0185 `0x80A0` via the
established `+0x100` write-opmode step, cross-checked against AND's
own actual `AM_CPU_OPCODE_AND_L_DN_PD_MATCH = 0xC1A0` (from `0xC0A0`).

**No new ADR is introduced** — OR's own fresh sub-streak continues
unbroken since R0177's own re-entry into `<ea>` work.

**DECREMENT-THEN-READ-MODIFY-WRITE, confirmed by direct inspection of
AND's own `handle_and_l_dn_pd`**: the decrement is computed FIRST into
a local variable, the read AND the write both happen at that SAME new
(post-decrement) address, and the address-register write is committed
ONLY after a successful WRITE — not merely after the read, unlike the
read-only direction (R0185). If either the read or the write fails,
the address register remains completely untouched.

TWO fallible Memory operations, sharing one bounds check at the same
address (the "shared bounds check" finding first established at
R0178, re-confirmed at R0180/R0182/R0184). CCR reuses OR.L Dn,(An)'s
own R0178 write-direction formula unchanged. A7 aliasing applicable —
the decrement reaches usp/ssp itself.

`tests/machine/test_cpu_or.c` is **extended in place** with 22 new
tests, including a dedicated test proving BOTH the read and the write
happen at the new (decremented) address, with a poison value at the
original address confirmed completely untouched. All 22 passed on the
first full build/test run — zero test-authoring bugs.

---

# 3. Engineering Goal

Extend the opcode dispatch table with one handler that decrements the
destination address register by 4, reads the old 32-bit value at the
new address, ORs it with the source data register, writes the result
back to that same new address, and sets N/Z (V/C unconditionally
cleared, X untouched).

---

# 4. Scope

### Included

- `AM_CPU_OPCODE_OR_L_DN_PD_MASK`/`MATCH` — public constants
- `handle_or_l_dn_pd` — one new private handler
- One new table row in `k_opcode_table` (now three hundred and
  twenty-seven entries)
- Host-Side Automated Validation: 22 new tests / 46 new checks added
  to `tests/machine/test_cpu_or.c` (extended, not forked)

### Excluded

- `OR.B/W -(An),Dn` / `OR.B/W Dn,-(An)` (the byte/word wave, both
  directions)
- Every other OR addressing-mode mechanism beyond Predecrement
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

R0185 (frozen, OR.L -(An),Dn) — the read-direction CCR formula and A7
finding. R0178 (frozen, OR.L Dn,(An)) — the write-direction shared-
bounds-check finding. R0153 (frozen, AND.L Dn,-(An)) — the
Predecrement write-direction decrement-then-read-modify-write shape,
reused directly.

---

# 6. Inputs

- Aminds Development Manifest v1.3
- Aminds Strategic Roadmap v1.3
- `include/aminds/am_cpu.h`'s own `AM_CPU_OPCODE_AND_L_DN_PD_MASK`/
  `MATCH` and `src/machine/am_cpu.c`'s own `handle_and_l_dn_pd` — the
  Predecrement write-direction template, confirmed by direct
  inspection this Release

---

# 7. Outputs

- One new table entry correctly decoding `OR.L Dn,-(An)`, including
  correct `pc+=2` advancement, and non-collision proofs against OR.L
  -(An),Dn (R0185), OR.L Dn,(An) (R0178), OR.L Dn,(An)+ (R0182), OR.L
  Dn,Dn (R0016), and DIVU.W's own opmode-011 shape
- `tests/machine/test_cpu_or.c` extended with 22 new tests / 46 new
  checks (635 total in this suite)
- OR's own Predecrement mechanism 100% complete at `.L` size, both
  directions — the byte/word wave still outstanding

---

# 8. Deliverables

```
include/aminds/
    am_cpu.h      (add OR_L_DN_PD opcode constants)

src/machine/
    am_cpu.c      (add handle_or_l_dn_pd, 1 table row)

tests/machine/
    test_cpu_or.c   (or_l_dn_pd_opcode() helper, 22 new test
                      functions, updated main())
```

No new ADR. `src/machine/am_machine.c`, `include/aminds/am_machine.h`,
`include/aminds/am_status.h`, `include/aminds/am_memory.h`/`.c`,
`src/hal/rpi4/`, `tests/machine/test_cpu_and.c`, and every other
pre-R0186 test file are explicitly NOT in this list.

---

# 9. Acceptance Criteria

R0186 is considered complete when:

- `aminds_machine` and all twenty test executables build successfully
  under the same warnings-as-errors configuration established in
  R0001;
- every check in `test_cpu_or` (635 checks, including R0016's/R0019's/
  R0177-R0185's own 589 unchanged) passes;
- all other prior test suites continue to pass unchanged;
- `git diff --stat` on every other pre-R0186 test file shows zero
  changes;
- `check_no_dynamic_allocation.sh` passes;
- `git diff` on `src/machine/am_machine.c`, `include/aminds/am_machine.h`,
  `include/aminds/am_status.h`, `include/aminds/am_memory.h`/`.c`, and
  `CMakeLists.txt` is empty;
- A7 aliasing confirmed at the destination role, in both privilege
  modes;
- BOTH fallible Memory operations (read, write) are documented, with
  the shared-bounds-check finding explicitly recorded rather than
  silently assumed;
- non-collision is confirmed against OR.L -(An),Dn (R0185), OR.L
  Dn,(An) (R0178), OR.L Dn,(An)+ (R0182), OR.L Dn,Dn (R0016), and
  DIVU.W's own opmode-011 shape.

---

# 10. Observable Result

Given `OR.L D1,-(A0)` at `pc=0x10` with `A0=0x104`, `D1=0x0F000F00`,
and Memory[0x100..0x103]=0x00F000F0, `A0` becomes `0x100`,
Memory[0x100..0x103] receives `0x0FF00FF0`, `D1` remains unchanged,
and `pc` advances by exactly 2.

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

As R0001-R0185: all acceptance criteria satisfied, validation evidence
recorded, documentation updated, all deliverables committed.

---

# 14. Out of Scope

`OR.B/W -(An),Dn` / `OR.B/W Dn,-(An)`. Every other OR addressing-mode
mechanism. EOR's own `<ea>` support. Every other
non-MOVE/non-ADD/non-SUB/non-CMP/non-AND instruction family's own
addressing-mode support. JMP, JSR. No odd-address checking. No change
to `am_machine_step`/`am_machine.c`/`am_machine.h`/`am_memory.*`/
`src/hal/rpi4/`. No interrupts, DMA, bus arbitration, or cycle timing.
No historical Amiga memory map. No Machine Bus. No Raspberry Pi 4 /
bare-metal target work.

---

# 15. Next Release

Not prescribed by this document. The natural candidate is
Predecrement's own byte/word wave, mirroring AND's own R0154 pattern,
before OR's own addressing-mode surface moves on to Displacement. The
choice is made by that Release's own Research and Release Planning.

---

# 16. Release Directory Structure

```
releases/
└── R0186_CPU_Or_Predecrement_Write/
    ├── R0186_CPU_Or_Predecrement_Write.md   (this document)
    ├── specs/
    │   ├── or_dn_pd_semantics.md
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
