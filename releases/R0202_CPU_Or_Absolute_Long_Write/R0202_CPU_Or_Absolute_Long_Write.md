# Release R0202
## CPU Or: Absolute Long, Write Direction

**Release ID:** R0202
**Status:** FROZEN (2026-08-19 — Host-Side validation confirmed on Debian ARM64)
**Milestone:** CPU Architecture
**Manifest Version:** 1.3
**Roadmap Version:** 1.3

---

# 1. Purpose

R0202 decodes and executes `OR.L Dn,(xxx).L` — the write-direction
mirror of OR.L (xxx).L,Dn (R0201), mirroring AND's own R0169
establishment pattern. This closes OR's own Absolute Long mechanism
at `.L` size, both directions.

---

# 2. Architectural Rationale

`MATCH = 0x81B9`, from OR.L (xxx).L,Dn's own R0201 `0x80B9` via the
established `+0x100` write-opmode step, cross-checked against AND's
own actual `AM_CPU_OPCODE_AND_L_DN_AL_MATCH = 0xC1B9`. `MASK = 0xF1FF`
(identical to R0201's own mask, unchanged).

**No new ADR is introduced.**

Combines R0198's own extension-word-first read-modify-write ordering
with R0201's own single-32-bit-read, no-sign-extension address
computation, confirmed by direct inspection of AND's own
`handle_and_l_dn_al`. THREE fallible Memory operations (address-word
read, destination read, destination write) — re-verified fresh, not
assumed from the READ direction's own TWO-operation count — the read
and write sharing one bounds check at the same address (the "shared
bounds check" finding, re-confirmed). A7 aliasing NOT APPLICABLE,
re-confirmed for the WRITE direction too.

CCR reuses R0178's own write-direction formula unchanged.

`tests/machine/test_cpu_or.c` is **extended in place** with 22 new
tests. All 22 passed on the first full build/test run — zero
test-authoring bugs. Every test literal was derived fresh for OR's own
`|` semantics, per the discipline established at R0201.

---

# 3. Engineering Goal

Extend the opcode dispatch table with one handler that reads a 32-bit
absolute-address extension via a single big-endian read, reads the old
32-bit value there, ORs it with the source data register, writes the
result back, and sets N/Z (V/C unconditionally cleared, X untouched).

---

# 4. Scope

### Included

- `AM_CPU_OPCODE_OR_L_DN_AL_MASK`/`MATCH` — public constants
- `handle_or_l_dn_al` — one new private handler
- One new table row in `k_opcode_table` (now three hundred and
  fifty-one entries)
- Host-Side Automated Validation: 22 new tests / 40 new checks added
  to `tests/machine/test_cpu_or.c` (extended, not forked)

### Excluded

- `OR.B/W (xxx).L,Dn` / `OR.B/W Dn,(xxx).L` (the byte/word wave, both
  directions)
- Every other OR addressing-mode mechanism beyond Absolute Long
  (PC-relative Displacement, PC-relative Indexed, Immediate)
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

R0201 (frozen, OR.L (xxx).L,Dn) — the address-computation shape and
A7 finding. R0198 (frozen, OR.L Dn,(xxx).W) — the extension-word-
first read-modify-write ordering. R0178 (frozen, OR.L Dn,(An)) — the
write-direction shared-bounds-check finding. R0169 (frozen, AND.L
Dn,(xxx).L) — the Absolute Long write-direction shape, reused
directly.

---

# 6. Inputs

- Aminds Development Manifest v1.3
- Aminds Strategic Roadmap v1.3
- `include/aminds/am_cpu.h`'s own `AM_CPU_OPCODE_AND_L_DN_AL_MASK`/
  `MATCH` and `src/machine/am_cpu.c`'s own `handle_and_l_dn_al` — the
  Absolute Long write-direction template, confirmed by direct
  inspection this Release

---

# 7. Outputs

- One new table entry correctly decoding `OR.L Dn,(xxx).L`, including
  correct `pc+=6` advancement, no-sign-extension confirmation, and
  non-collision proofs against OR.L (xxx).L,Dn (R0201), OR.L
  Dn,(xxx).W (R0198), OR.L Dn,(An) (R0178), OR.L Dn,Dn (R0016), and
  DIVU.W's own opmode-011 shape
- `tests/machine/test_cpu_or.c` extended with 22 new tests / 40 new
  checks (1598 total in this suite)
- OR's own Absolute Long mechanism 100% complete at `.L` size, both
  directions — the byte/word wave still outstanding

---

# 8. Deliverables

```
include/aminds/
    am_cpu.h      (add OR_L_DN_AL opcode constants)

src/machine/
    am_cpu.c      (add handle_or_l_dn_al, 1 table row)

tests/machine/
    test_cpu_or.c   (or_l_dn_al_opcode() helper, 22 new test
                      functions, updated main())
```

No new ADR. `src/machine/am_machine.c`, `include/aminds/am_machine.h`,
`include/aminds/am_status.h`, `include/aminds/am_memory.h`/`.c`,
`src/hal/rpi4/`, `tests/machine/test_cpu_and.c`, and every other
pre-R0202 test file are explicitly NOT in this list.

---

# 9. Acceptance Criteria

R0202 is considered complete when:

- `aminds_machine` and all twenty test executables build successfully
  under the same warnings-as-errors configuration established in
  R0001;
- every check in `test_cpu_or` (1598 checks, including R0016's/
  R0019's/R0177-R0201's own 1558 unchanged) passes;
- all other prior test suites continue to pass unchanged;
- `git diff --stat` on every other pre-R0202 test file shows zero
  changes;
- `check_no_dynamic_allocation.sh` passes;
- `git diff` on `src/machine/am_machine.c`, `include/aminds/am_machine.h`,
  `include/aminds/am_status.h`, `include/aminds/am_memory.h`/`.c`, and
  `CMakeLists.txt` is empty;
- absence of sign-extension is explicitly proven for the WRITE
  direction too;
- A7 aliasing is explicitly confirmed NOT APPLICABLE for the WRITE
  direction;
- all THREE fallible Memory operations (address-word read, destination
  read, destination write) are documented, re-verified fresh (not
  assumed from the READ direction), with the shared-bounds-check
  finding explicitly recorded;
- non-collision is confirmed against OR.L (xxx).L,Dn (R0201), OR.L
  Dn,(xxx).W (R0198), OR.L Dn,(An) (R0178), OR.L Dn,Dn (R0016), and
  DIVU.W's own opmode-011 shape.

---

# 10. Observable Result

Given `OR.L D1,(0x00000100).L` at `pc=0x10` with `D1=0xF0` and
Memory[0x100]=0x0F, Memory[0x100] receives `0xFF`, `D1` remains
unchanged, and `pc` advances by exactly 6.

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

As R0001-R0201: all acceptance criteria satisfied, validation evidence
recorded, documentation updated, all deliverables committed.

---

# 14. Out of Scope

`OR.B/W (xxx).L,Dn`/`OR.B/W Dn,(xxx).L` (byte/word wave, both
directions). Every other OR addressing-mode mechanism. EOR's own
`<ea>` support. Every other non-MOVE/non-ADD/non-SUB/non-CMP/non-AND
instruction family's own addressing-mode support. JMP, JSR. No
odd-address checking. No change to
`am_machine_step`/`am_machine.c`/`am_machine.h`/`am_memory.*`/
`src/hal/rpi4/`. No interrupts, DMA, bus arbitration, or cycle timing.
No historical Amiga memory map. No Machine Bus. No Raspberry Pi 4 /
bare-metal target work.

---

# 15. Next Release

Not prescribed by this document. With Absolute Long now 100% complete
at `.L` size, both directions, the natural candidate is Absolute
Long's own byte/word wave, mirroring AND's own R0170 establishment
pattern, before OR's own addressing-mode surface moves on to
PC-relative Displacement. The choice is made by that Release's own
Research and Release Planning.

---

# 16. Release Directory Structure

```
releases/
└── R0202_CPU_Or_Absolute_Long_Write/
    ├── R0202_CPU_Or_Absolute_Long_Write.md   (this document)
    ├── specs/
    │   ├── or_dn_al_semantics.md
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
