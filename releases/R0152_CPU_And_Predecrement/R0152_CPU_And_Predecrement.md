# Release R0152
## CPU And: Predecrement

**Release ID:** R0152
**Status:** FROZEN (2026-08-19 — Host-Side validation confirmed on Debian ARM64)
**Milestone:** CPU Architecture
**Manifest Version:** 1.3
**Roadmap Version:** 1.3

---

# 1. Purpose

R0152 decodes and executes `AND.L -(An),Dn` — AND's own THIRD
addressing-mode mechanism, Predecrement, mirroring ADD's own R0066/
SUB's own R0095/CMP's own R0128 establishment pattern.

---

# 2. Architectural Rationale

`MATCH = 0xC0A0`, from AND.L (An),Dn's own R0144 `0xC090` via the
ea-mode `010` → `100` step, cross-checked against ADD's own actual
`AM_CPU_OPCODE_ADD_L_PD_DN_MATCH = 0xD0A0` (from `0xD090`).

**No new ADR is introduced** — the ninth consecutive Release in AND's
own fresh sub-streak (29th overall since R0123's own ADR-0008).

**DECREMENT-THEN-READ ordering, confirmed by direct inspection of
ADD's own `handle_add_l_pd_dn`**: the decrement is computed FIRST into
a local variable, the read happens at the NEW (post-decrement)
address, and the address-register write is committed ONLY on a
successful read — the OPPOSITE ordering from Postincrement's own
read-then-modify (R0148). This is independently re-confirmed for AND,
not assumed symmetric merely because CMP's own R0128 already
established the same shape for CMP.

ONE fallible Memory operation. CCR reuses AND.L (An),Dn's own R0144
formula unchanged. A7 aliasing applicable — the decrement reaches
usp/ssp itself.

`tests/machine/test_cpu_and.c` is **extended in place** with 19 new
tests, including a dedicated "does not fetch from the original address"
test proving the decrement-before-access ordering. All 19 passed on
the first full build/test run — zero test-authoring bugs.

---

# 3. Engineering Goal

Extend the opcode dispatch table with one handler that decrements the
source address register by 4, reads the 32-bit value at the new
address, ANDs it with the destination data register, and sets N/Z
(V/C unconditionally cleared, X untouched).

---

# 4. Scope

### Included

- `AM_CPU_OPCODE_AND_L_PD_DN_MASK`/`MATCH` — public constants
- `handle_and_l_pd_dn` — one new private handler
- One new table row in `k_opcode_table` (now two hundred and
  seventy-seven entries)
- Host-Side Automated Validation: 19 new tests / 39 new checks added
  to `tests/machine/test_cpu_and.c` (extended, not forked)

### Excluded

- `AND.L Dn,-(An)` (the write direction)
- `AND.B/W -(An),Dn` / `AND.B/W Dn,-(An)` (the byte/word wave, both
  directions)
- Every other AND addressing-mode mechanism beyond Predecrement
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

R0144 (frozen, AND.L (An),Dn) — the CCR formula and MASK shape.
R0148 (frozen, AND.L (An)+,Dn) — the Postincrement ordering, used as
the deliberate contrast case. R0066 (frozen, ADD)/R0095 (frozen,
SUB)/R0128 (frozen, CMP) — the Predecrement decrement-then-read shape,
reused directly.

---

# 6. Inputs

- Aminds Development Manifest v1.3
- Aminds Strategic Roadmap v1.3
- `include/aminds/am_cpu.h`'s own `AM_CPU_OPCODE_ADD_L_PD_DN_MASK`/
  `MATCH` and `src/machine/am_cpu.c`'s own `handle_add_l_pd_dn` — the
  Predecrement template, confirmed by direct inspection this Release

---

# 7. Outputs

- One new table entry correctly decoding `AND.L -(An),Dn`, including
  correct `pc+=2` advancement, and non-collision proofs against AND.L
  (An),Dn (R0144), AND.L (An)+,Dn (R0148), AND.L Dn,Dn (R0016), and
  MULU.W's own opmode-011 shape
- `tests/machine/test_cpu_and.c` extended with 19 new tests / 39 new
  checks (589 total in this suite)
- AND's own Predecrement mechanism established at `.L` size, its own
  READ direction — the THIRD of AND's own ten mechanisms

---

# 8. Deliverables

```
include/aminds/
    am_cpu.h      (add AND_L_PD_DN opcode constants)

src/machine/
    am_cpu.c      (add handle_and_l_pd_dn, 1 table row)

tests/machine/
    test_cpu_and.c   (and_l_pd_opcode() helper, 19 new test functions,
                       updated main())
```

No new ADR. `src/machine/am_machine.c`, `include/aminds/am_machine.h`,
`include/aminds/am_status.h`, `include/aminds/am_memory.h`/`.c`,
`src/hal/rpi4/`, `tests/machine/test_cpu_or.c`, and every other
pre-R0152 test file are explicitly NOT in this list.

---

# 9. Acceptance Criteria

R0152 is considered complete when:

- `aminds_machine` and all twenty test executables build successfully
  under the same warnings-as-errors configuration established in
  R0001;
- every check in `test_cpu_and` (589 checks, including R0016's/R0019's/
  R0144-R0151's own 550 unchanged) passes;
- all other prior test suites continue to pass unchanged;
- `git diff --stat` on every other pre-R0152 test file shows zero
  changes;
- `check_no_dynamic_allocation.sh` passes;
- `git diff` on `src/machine/am_machine.c`, `include/aminds/am_machine.h`,
  `include/aminds/am_status.h`, `include/aminds/am_memory.h`/`.c`, and
  `CMakeLists.txt` is empty;
- A7 aliasing confirmed at the source role, in both privilege modes;
- the decrement-then-read ordering is explicitly proven via a directed
  test, not silently assumed;
- non-collision is confirmed against AND.L (An),Dn (R0144), AND.L
  (An)+,Dn (R0148), AND.L Dn,Dn (R0016), and MULU.W's own opmode-011
  shape.

---

# 10. Observable Result

Given `AND.L -(A0),D1` at `pc=0x10` with `A0=0x104`, `D1=0xFF00FF00`,
and Memory[0x100..0x103]=0xFFFF0000, `A0` becomes `0x100`,
Memory[0x104] is NOT read, `D1` receives `0xFF000000`, and `pc`
advances by exactly 2.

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

As R0001-R0151: all acceptance criteria satisfied, validation evidence
recorded, documentation updated, all deliverables committed.

---

# 14. Out of Scope

`AND.L Dn,-(An)` (write direction). `AND.B/W -(An),Dn` / `AND.B/W
Dn,-(An)` (byte/word wave, both directions). Every other AND
addressing-mode mechanism. OR/EOR's own `<ea>` support. Every other
non-MOVE/non-ADD/non-SUB/non-CMP instruction family's own
addressing-mode support. JMP, JSR. No odd-address checking. No change
to `am_machine_step`/`am_machine.c`/`am_machine.h`/`am_memory.*`/
`src/hal/rpi4/`. No interrupts, DMA, bus arbitration, or cycle timing.
No historical Amiga memory map. No Machine Bus. No Raspberry Pi 4 /
bare-metal target work.

---

# 15. Next Release

Not prescribed by this document. The natural candidate is
Predecrement's own write-direction mirror (`AND.L Dn,-(An)`),
mirroring ADD's own R0067/SUB's own R0096 establishment pattern,
before Predecrement's own byte/word wave. The choice is made by that
Release's own Research and Release Planning.

---

# 16. Release Directory Structure

```
releases/
└── R0152_CPU_And_Predecrement/
    ├── R0152_CPU_And_Predecrement.md   (this document)
    ├── specs/
    │   ├── and_pd_dn_semantics.md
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
