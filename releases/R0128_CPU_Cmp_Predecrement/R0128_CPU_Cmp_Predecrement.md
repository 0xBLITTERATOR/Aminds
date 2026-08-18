# Release R0128
## CPU Cmp: Predecrement

**Release ID:** R0128
**Status:** FROZEN (2026-08-18 — Host-Side validation confirmed on Debian ARM64)
**Milestone:** CPU Architecture
**Manifest Version:** 1.3
**Roadmap Version:** 1.3

---

# 1. Purpose

R0128 decodes and executes `CMP.L -(An),Dn` — CMP's own THIRD
addressing-mode mechanism, Predecrement, mirroring ADD's own R0066/
SUB's own R0095 establishment pattern. Deliberately scoped to `.L`
only, CMP's own only direction.

---

# 2. Architectural Rationale

Same `0xF1F8` MASK shape as R0124/R0126; only the mode field's own low
3 bits change: `100` (Predecrement) vs `011` (Postincrement, R0126).
`MATCH = 0xB0A0` (from R0126's own `0xB098`, the established `+0x08`
mode step already confirmed identically at ADD's own R0063→R0066 and
SUB's own R0091→R0095).

**No new ADR is introduced** — the 5th consecutive Release reaching
this determination since R0123's own ADR-0008 reset the count.

**ORDERING, reused unchanged from SUB's own R0095 finding**: the NEW
(decremented) address is computed first, into a local variable — `An`
is NOT written yet. The read happens AT that decremented address. Only
if the read SUCCEEDS is the decremented address committed to `An`. If
the read fails, `An` is left completely untouched — the same
failure-rolls-back-everything semantics as every other fallible
operation in this project, not a "decrement always happens, value just
doesn't get used" shape. This is the opposite ordering from
Postincrement's own read-then-modify shape, independently re-confirmed
here rather than assumed to be symmetric.

`handle_cmp_l_pd_dn` reuses SUB's own R0095 Predecrement
address-computation shape exactly, combined with CMP's own
compute-but-never-store, X-never-touched CCR shape.

`tests/machine/test_cpu_cmp.c` is **extended in place** with 22 new
tests, including two Predecrement-specific tests
(`decrements_address_register_by_four`, `reads_at_decremented_address`)
not present in the Address Register Indirect wave. All 22 passed on the
first full build/test run — zero test-authoring bugs.

---

# 3. Engineering Goal

Extend the opcode dispatch table with one handler (`.L` size, CMP's own
only direction) that decrements an address register by 4, reads a
32-bit value from the resulting (new) address, computes
destination-minus-source purely to set N/Z/V/C, and stores the
comparison result nowhere.

---

# 4. Scope

### Included

- `AM_CPU_OPCODE_CMP_L_PD_DN_MASK`/`MATCH` — public constants
- `handle_cmp_l_pd_dn` — one new private handler
- One new table row in `k_opcode_table` (now two hundred and
  forty-one entries)
- Host-Side Automated Validation: 22 new tests / 43 new checks added
  to `tests/machine/test_cpu_cmp.c` (extended, not forked)

### Excluded

- Any write-direction form (does not exist for CMP at any mechanism)
- `CMP.B/W -(An),Dn` (the byte/word wave)
- Every other CMP addressing-mode mechanism beyond Predecrement
- AND/OR/EOR's own `<ea>` support
- Every other non-MOVE/non-ADD/non-SUB instruction family's own
  addressing-mode support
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

R0124 (frozen, CMP) — the CCR formula and CMP's own permanent no-write-
direction structural fact. R0095 (frozen, SUB) — the Predecrement
address-computation machinery (decrement-then-read ordering, commit
only on success), reused directly.

---

# 6. Inputs

- Aminds Development Manifest v1.3
- Aminds Strategic Roadmap v1.3
- The cached Musashi opcode-table source (`m68k_in.c`) — re-confirmed
  no `re` row exists for CMP at the Predecrement mechanism either

---

# 7. Outputs

- One new table entry correctly decoding `CMP.L -(An),Dn`, including
  correct `pc+=2` advancement, the decrement-before-read ordering with
  failure-rollback, and a non-collision proof against CMP.L (An)+,Dn
  (R0126), CMP.L Dn,Dn (R0012), and CMPA.L
- `tests/machine/test_cpu_cmp.c` extended with 22 new tests / 43 new
  checks (391 total in this suite)
- CMP's own Predecrement mechanism established at `.L` size, its own
  only direction — the THIRD of CMP's own ten mechanisms

---

# 8. Deliverables

```
include/aminds/
    am_cpu.h      (add CMP_L_PD_DN opcode constants)

src/machine/
    am_cpu.c      (add handle_cmp_l_pd_dn, 1 table row)

tests/machine/
    test_cpu_cmp.c   (cmp_l_pd_opcode() helper, 22 new test
                       functions, updated main())
```

No new ADR. `src/machine/am_machine.c`, `include/aminds/am_machine.h`,
`include/aminds/am_status.h`, `include/aminds/am_memory.h`/`.c`,
`src/hal/rpi4/`, and every other pre-R0128 test file are explicitly NOT
in this list.

---

# 9. Acceptance Criteria

R0128 is considered complete when:

- `aminds_machine` and all twenty test executables build successfully
  under the same warnings-as-errors configuration established in
  R0001;
- every check in `test_cpu_cmp` (391 checks, including R0012's/R0015's/
  R0124's/R0125's/R0126's/R0127's own 348 unchanged) passes;
- all other prior test suites continue to pass unchanged (8347 total
  checks across twenty suites);
- `git diff --stat` on every other pre-R0128 test file shows zero
  changes;
- `check_no_dynamic_allocation.sh` passes;
- `git diff` on `src/machine/am_machine.c`, `include/aminds/am_machine.h`,
  `include/aminds/am_status.h`, `include/aminds/am_memory.h`/`.c`, and
  `CMakeLists.txt` is empty;
- the address register is confirmed decremented by exactly 4 BEFORE the
  read (the read happens at the new address, confirmed via a dedicated
  test with different values at the old and new addresses);
- the comparison result is confirmed NEVER stored, independently of the
  address-register side effect;
- A7/usp/ssp aliasing confirmed with the decrement applied to usp/ssp
  itself in both privilege modes;
- a failed read is confirmed to leave the address register
  un-decremented;
- non-collision is confirmed against CMP.L (An)+,Dn (R0126), CMP.L
  Dn,Dn (R0012), and CMPA.L's own opmode-111 shape.

---

# 10. Observable Result

Given `CMP.L -(A0),D1` at `pc=0x10` with `A0=0x104`, `D1=12`, and
Memory[0x100..0x103]=7, `D1` remains `12` (unchanged), `Z` is clear
(12 ≠ 7), `A0` becomes `0x100`, and `pc` advances by exactly 2.

---

# 11. Validation

- **Host-Side Automated Validation:** `test_cpu_cmp` (see Section 9)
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

As R0001-R0127: all acceptance criteria satisfied, validation evidence
recorded, documentation updated, all deliverables committed.

---

# 14. Out of Scope

Any write-direction form (does not exist for CMP). `CMP.B/W -(An),Dn`.
Every other CMP addressing-mode mechanism. AND/OR/EOR's own `<ea>`
support. Every other non-MOVE/non-ADD/non-SUB instruction family's own
addressing-mode support. JMP, JSR. No odd-address checking. No change
to `am_machine_step`/`am_machine.c`/`am_machine.h`/`am_memory.*`/
`src/hal/rpi4/`. No interrupts, DMA, bus arbitration, or cycle timing.
No historical Amiga memory map. No Machine Bus. No Raspberry Pi 4 /
bare-metal target work.

---

# 15. Next Release

Not prescribed by this document. The natural candidate is
`CMP.B/W -(An),Dn` (Predecrement's own byte/word wave, bundled into
one Release as CMP's own structural guarantee, mirroring ADD's own
R0067-R0068/SUB's own R0097 read-direction pattern — note the byte-size
A7 exception applies here too, `-2` instead of `-1`). The choice is
made by that Release's own Research and Release Planning.

---

# 16. Release Directory Structure

```
releases/
└── R0128_CPU_Cmp_Predecrement/
    ├── R0128_CPU_Cmp_Predecrement.md   (this document)
    ├── specs/
    │   ├── cmp_pd_dn_semantics.md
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
