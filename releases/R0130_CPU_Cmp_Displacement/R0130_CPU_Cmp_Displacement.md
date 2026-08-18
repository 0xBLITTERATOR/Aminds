# Release R0130
## CPU Cmp: Displacement

**Release ID:** R0130
**Status:** FROZEN (2026-08-18 — Host-Side validation confirmed on Debian ARM64)
**Milestone:** CPU Architecture
**Manifest Version:** 1.3
**Roadmap Version:** 1.3

---

# 1. Purpose

R0130 decodes and executes `CMP.L (d16,An),Dn` — CMP's own FOURTH
addressing-mode mechanism, Displacement, mirroring ADD's own R0069/
SUB's own R0099 establishment pattern. Deliberately scoped to `.L`
only, CMP's own only direction.

---

# 2. Architectural Rationale

Same `0xF1F8` MASK shape as R0124/R0126/R0128; only the ea-mode field
changes, from `010` (Address Register Indirect, R0124) to `101`
(Displacement). `MATCH = 0xB0A8` (from `0xB090`, the identical `+0x18`
ea-mode step ADD's own R0069/SUB's own R0099 both used).

**No new ADR is introduced** — the 7th consecutive Release reaching
this determination since R0123's own ADR-0008 reset the count.

**THE FIRST CMP MECHANISM WITH AN EXTENSION WORD**: every CMP
mechanism so far (Address Register Indirect, Postincrement,
Predecrement) has had no extension word. Displacement introduces a
16-bit signed extension word (the displacement itself) fetched at
`pc+2`, immediately following the opcode word — `pc` advances by 4
instead of 2 for the first time in CMP's own `<ea>` history.

**TWO fallible Memory operations** (the extension-word read AND the
effective-address read) — a genuinely new failure shape for CMP, every
prior mechanism had exactly one. On EITHER failure, `cpu` is left
completely unmodified and `pc` is NOT advanced, even if the extension
word was already read successfully.

Effective address reused UNCHANGED from MOVE's own R0037/ADD's own
R0069/SUB's own R0099 formula: `read_address_register(cpu, reg_an) +
sign_extend(displacement)`, with the displacement fetched first.

CCR reuses CMP.L (An),Dn's own R0124 formula unchanged
(compute-for-flags-only, X never touched) — re-confirmed that an
extension-word-derived effective address changes nothing about how the
fetched value composes with CMP's own comparison. No A7 exception:
Displacement addressing has no auto-modify side effect at all.

`tests/machine/test_cpu_cmp.c` is **extended in place** with 26 new
tests, including the sign-extension/positive-displacement tests and
the two independently-tested failure modes (extension-word read vs.
effective-address read). All 26 passed on the first full build/test
run — zero test-authoring bugs.

---

# 3. Engineering Goal

Extend the opcode dispatch table with one handler (`.L` size, CMP's own
only direction) that fetches a 16-bit signed displacement extension
word, adds it (sign-extended) to an address register's own value, reads
a 32-bit value from the resulting effective address, computes
destination-minus-source purely to set N/Z/V/C, and stores the
comparison result nowhere.

---

# 4. Scope

### Included

- `AM_CPU_OPCODE_CMP_L_DI_DN_MASK`/`MATCH` — public constants
- `handle_cmp_l_di_dn` — one new private handler
- One new table row in `k_opcode_table` (now two hundred and
  forty-four entries)
- Host-Side Automated Validation: 26 new tests / 47 new checks added
  to `tests/machine/test_cpu_cmp.c` (extended, not forked)

### Excluded

- Any write-direction form (does not exist for CMP at any mechanism)
- `CMP.B/W (d16,An),Dn` (the byte/word wave)
- Every other CMP addressing-mode mechanism beyond Displacement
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
direction structural fact. R0037 (frozen, MOVE)/R0099 (frozen, SUB) —
the Displacement address-computation machinery (extension-word-first
ordering, sign extension), reused directly.

---

# 6. Inputs

- Aminds Development Manifest v1.3
- Aminds Strategic Roadmap v1.3
- The cached Musashi opcode-table source (`m68k_in.c`) — the general
  `cmp 32 er .` catch-all row, allowed-ea legend confirming `(d16,An)`
  as a legal source class

---

# 7. Outputs

- One new table entry correctly decoding `CMP.L (d16,An),Dn`, including
  correct `pc+=4` advancement, sign-extension of the displacement, and
  a non-collision proof against CMP.L (An),Dn/(An)+,Dn/-(An),Dn
  (R0124/R0126/R0128), CMP.L Dn,Dn (R0012), and CMPA.L
- `tests/machine/test_cpu_cmp.c` extended with 26 new tests / 47 new
  checks (515 total in this suite)
- CMP's own Displacement mechanism established at `.L` size, its own
  only direction — the FOURTH of CMP's own ten mechanisms

---

# 8. Deliverables

```
include/aminds/
    am_cpu.h      (add CMP_L_DI_DN opcode constants)

src/machine/
    am_cpu.c      (add handle_cmp_l_di_dn, 1 table row)

tests/machine/
    test_cpu_cmp.c   (cmp_l_di_opcode() helper, 26 new test
                       functions, updated main())
```

No new ADR. `src/machine/am_machine.c`, `include/aminds/am_machine.h`,
`include/aminds/am_status.h`, `include/aminds/am_memory.h`/`.c`,
`src/hal/rpi4/`, and every other pre-R0130 test file are explicitly NOT
in this list.

---

# 9. Acceptance Criteria

R0130 is considered complete when:

- `aminds_machine` and all twenty test executables build successfully
  under the same warnings-as-errors configuration established in
  R0001;
- every check in `test_cpu_cmp` (515 checks, including R0012's/R0015's/
  R0124's-R0129's own 468 unchanged) passes;
- all other prior test suites continue to pass unchanged (8471 total
  checks across twenty suites);
- `git diff --stat` on every other pre-R0130 test file shows zero
  changes;
- `check_no_dynamic_allocation.sh` passes;
- `git diff` on `src/machine/am_machine.c`, `include/aminds/am_machine.h`,
  `include/aminds/am_status.h`, `include/aminds/am_memory.h`/`.c`, and
  `CMakeLists.txt` is empty;
- positive and negative (sign-extended) displacements are both
  confirmed to compute the correct effective address;
- a zero displacement is confirmed to behave identically to R0124's own
  Address Register Indirect mechanism;
- BOTH fallible reads (extension word, effective address) are
  confirmed independently, with neither committing any state on its
  own failure;
- the comparison result is confirmed NEVER stored;
- non-collision is confirmed against CMP.L (An),Dn/(An)+,Dn/-(An),Dn
  (R0124/R0126/R0128), CMP.L Dn,Dn (R0012), and CMPA.L's own
  opmode-111 shape.

---

# 10. Observable Result

Given `CMP.L (8,A0),D1` at `pc=0x10` with `A0=0x100`, `D1=20`, and
Memory[0x108..0x10B]=8, `D1` remains `20` (unchanged), `Z` is clear
(20 ≠ 8), and `pc` advances by exactly 4.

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

As R0001-R0129: all acceptance criteria satisfied, validation evidence
recorded, documentation updated, all deliverables committed.

---

# 14. Out of Scope

Any write-direction form (does not exist for CMP). `CMP.B/W
(d16,An),Dn`. Every other CMP addressing-mode mechanism. AND/OR/EOR's
own `<ea>` support. Every other non-MOVE/non-ADD/non-SUB instruction
family's own addressing-mode support. JMP, JSR. No odd-address
checking. No change to `am_machine_step`/`am_machine.c`/
`am_machine.h`/`am_memory.*`/`src/hal/rpi4/`. No interrupts, DMA, bus
arbitration, or cycle timing. No historical Amiga memory map. No
Machine Bus. No Raspberry Pi 4 / bare-metal target work.

---

# 15. Next Release

Not prescribed by this document. The natural candidate is
`CMP.B/W (d16,An),Dn` (Displacement's own byte/word wave, bundled into
one Release as CMP's own structural guarantee, mirroring ADD's own
R0071/SUB's own R0101 read-direction pattern). The choice is made by
that Release's own Research and Release Planning.

---

# 16. Release Directory Structure

```
releases/
└── R0130_CPU_Cmp_Displacement/
    ├── R0130_CPU_Cmp_Displacement.md   (this document)
    ├── specs/
    │   ├── cmp_di_dn_semantics.md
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
