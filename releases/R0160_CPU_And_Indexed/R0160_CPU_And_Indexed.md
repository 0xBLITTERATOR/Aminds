# Release R0160
## CPU And: Indexed

**Release ID:** R0160
**Status:** FROZEN (2026-08-19 — Host-Side validation confirmed on Debian ARM64)
**Milestone:** CPU Architecture
**Manifest Version:** 1.3
**Roadmap Version:** 1.3

---

# 1. Purpose

R0160 decodes and executes `AND.L (d8,An,Xn),Dn` — AND's own FIFTH
addressing-mode mechanism, Indexed, mirroring ADD's own R0072/SUB's
own R0105/CMP's own R0132 establishment pattern.

---

# 2. Architectural Rationale

`MATCH = 0xC0B0`, from AND.L (An),Dn's own R0144 `0xC090` via the
ea-mode `010` → `110` step (`+0x20`), cross-checked against ADD's own
actual `AM_CPU_OPCODE_ADD_L_IX_DN_MATCH = 0xD0B0` (from `0xD090`).

**No new ADR is introduced** — the seventeenth consecutive Release in
AND's own fresh sub-streak (37th overall since R0123's own ADR-0008).

Reuses MOVE's own R0041/ADD's own R0072/SUB's own R0105/CMP's own
R0132 brief-extension-word index-decode formula, confirmed by direct
inspection of ADD's own `handle_add_l_ix_dn`: bit 15 = index register
type (Dn/An), bits 14-12 = index register, bit 11 = index size (word
sign-extended / long), bits 7-0 = 8-bit signed displacement; effective
address = base + index(sign-extended per its own size bit) +
displacement. `read_address_register` reused for both the base AND the
index role. TWO fallible Memory operations (extension word, effective
address). A7 aliasing NOT APPLICABLE to the base role (no auto-modify
side effect); APPLICABLE to the index role.

CCR reuses AND.L (An),Dn's own R0144 formula unchanged.

`tests/machine/test_cpu_and.c` is **extended in place** with 25 new
tests. All 25 passed on the first full build/test run — zero
test-authoring bugs.

---

# 3. Engineering Goal

Extend the opcode dispatch table with one handler that reads a brief
index extension word, decodes the index register/type/size and the
8-bit displacement, computes the effective address as base + index +
displacement, reads the 32-bit value there, ANDs it with the
destination data register, and sets N/Z (V/C unconditionally cleared,
X untouched).

---

# 4. Scope

### Included

- `AM_CPU_OPCODE_AND_L_IX_DN_MASK`/`MATCH` — public constants
- `handle_and_l_ix_dn` — one new private handler
- One new table row in `k_opcode_table` (now two hundred and
  eighty-nine entries)
- Host-Side Automated Validation: 25 new tests / 42 new checks added
  to `tests/machine/test_cpu_and.c` (extended, not forked)

### Excluded

- `AND.L Dn,(d8,An,Xn)` (the write direction)
- `AND.B/W (d8,An,Xn),Dn` / `AND.B/W Dn,(d8,An,Xn)` (the byte/word
  wave, both directions)
- Every other AND addressing-mode mechanism beyond Indexed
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
R0072 (frozen, ADD)/R0105 (frozen, SUB)/R0132 (frozen, CMP) — the
Indexed brief-extension-word index-decode address-computation shape,
reused directly.

---

# 6. Inputs

- Aminds Development Manifest v1.3
- Aminds Strategic Roadmap v1.3
- `include/aminds/am_cpu.h`'s own `AM_CPU_OPCODE_ADD_L_IX_DN_MASK`/
  `MATCH` and `src/machine/am_cpu.c`'s own `handle_add_l_ix_dn` — the
  Indexed template, confirmed by direct inspection this Release

---

# 7. Outputs

- One new table entry correctly decoding `AND.L (d8,An,Xn),Dn`,
  including correct `pc+=4` advancement, and non-collision proofs
  against AND.L (An),Dn (R0144), AND.L (d16,An),Dn (R0156), AND.L
  Dn,Dn (R0016), and MULU.W's own opmode-011 shape
- `tests/machine/test_cpu_and.c` extended with 25 new tests / 42 new
  checks (1097 total in this suite)
- AND's own Indexed mechanism established at `.L` size, its own only
  READ direction — the FIFTH of AND's own ten mechanisms

---

# 8. Deliverables

```
include/aminds/
    am_cpu.h      (add AND_L_IX_DN opcode constants)

src/machine/
    am_cpu.c      (add handle_and_l_ix_dn, 1 table row)

tests/machine/
    test_cpu_and.c   (ix_extension_word()/and_l_ix_opcode() helpers,
                       25 new test functions, updated main())
```

No new ADR. `src/machine/am_machine.c`, `include/aminds/am_machine.h`,
`include/aminds/am_status.h`, `include/aminds/am_memory.h`/`.c`,
`src/hal/rpi4/`, `tests/machine/test_cpu_or.c`, and every other
pre-R0160 test file are explicitly NOT in this list.

---

# 9. Acceptance Criteria

R0160 is considered complete when:

- `aminds_machine` and all twenty test executables build successfully
  under the same warnings-as-errors configuration established in
  R0001;
- every check in `test_cpu_and` (1097 checks, including R0016's/
  R0019's/R0144-R0159's own 1055 unchanged) passes;
- all other prior test suites continue to pass unchanged;
- `git diff --stat` on every other pre-R0160 test file shows zero
  changes;
- `check_no_dynamic_allocation.sh` passes;
- `git diff` on `src/machine/am_machine.c`, `include/aminds/am_machine.h`,
  `include/aminds/am_status.h`, `include/aminds/am_memory.h`/`.c`, and
  `CMakeLists.txt` is empty;
- A7 aliasing confirmed independently at both the base role (NOT
  APPLICABLE) and the index role (APPLICABLE, both privilege modes);
- BOTH fallible Memory operations (extension word, effective address)
  are documented, with the "nothing commits until both succeed"
  finding explicitly recorded;
- non-collision is confirmed against AND.L (An),Dn (R0144), AND.L
  (d16,An),Dn (R0156), AND.L Dn,Dn (R0016), and MULU.W's own
  opmode-011 shape.

---

# 10. Observable Result

Given `AND.L (0,A0,D0.L),D1` at `pc=0x10` with `A0=0x100`, `D0=0`,
`D1=0xFF00FF00`, and Memory[0x100..0x103]=0xFFFF0000, `D1` receives
`0xFF000000` and `pc` advances by exactly 4.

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

As R0001-R0159: all acceptance criteria satisfied, validation evidence
recorded, documentation updated, all deliverables committed.

---

# 14. Out of Scope

`AND.L Dn,(d8,An,Xn)` (write direction). `AND.B/W (d8,An,Xn),Dn` /
`AND.B/W Dn,(d8,An,Xn)` (byte/word wave, both directions). Every other
AND addressing-mode mechanism. OR/EOR's own `<ea>` support. Every
other non-MOVE/non-ADD/non-SUB/non-CMP instruction family's own
addressing-mode support. JMP, JSR. No odd-address checking. No change
to `am_machine_step`/`am_machine.c`/`am_machine.h`/`am_memory.*`/
`src/hal/rpi4/`. No interrupts, DMA, bus arbitration, or cycle timing.
No historical Amiga memory map. No Machine Bus. No Raspberry Pi 4 /
bare-metal target work.

---

# 15. Next Release

Not prescribed by this document. The natural candidate is Indexed's
own write-direction mirror (`AND.L Dn,(d8,An,Xn)`), mirroring ADD's
own R0073/SUB's own R0106 establishment pattern, before Indexed's own
byte/word wave. The choice is made by that Release's own Research and
Release Planning.

---

# 16. Release Directory Structure

```
releases/
└── R0160_CPU_And_Indexed/
    ├── R0160_CPU_And_Indexed.md   (this document)
    ├── specs/
    │   ├── and_ix_dn_semantics.md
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
