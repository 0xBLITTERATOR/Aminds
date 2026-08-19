# Release R0167
## CPU And: Absolute Short, Byte/Word, Write Direction

**Release ID:** R0167
**Status:** FROZEN (2026-08-19 — Host-Side validation confirmed on Debian ARM64)
**Milestone:** CPU Architecture
**Manifest Version:** 1.3
**Roadmap Version:** 1.3

---

# 1. Purpose

R0167 decodes and executes `AND.B Dn,(xxx).W` and `AND.W Dn,(xxx).W`
— the write-direction mirror of R0166's own Absolute Short byte/word
read direction, mirroring ADD's own R0078 establishment pattern. This
closes AND's own Absolute Short mechanism at every size and
direction — the SIXTH of AND's own ten addressing-mode mechanisms to
reach that full state.

---

# 2. Architectural Rationale

From R0166's own byte/word READ-direction `MATCH = 0xC038`/`0xC078`,
write is opmode `100`/`101` (`MATCH = 0xC138`/`0xC178`) via the
established `+0x100` write-opmode step, cross-checked against ADD's
own actual `AM_CPU_OPCODE_ADD_B_DN_AW_MATCH = 0xD138` /
`AM_CPU_OPCODE_ADD_W_DN_AW_MATCH = 0xD178`. `MASK = 0xF1FF` for both
(identical to R0164's own mask, unchanged).

**No new ADR is introduced** — the twenty-fourth consecutive Release
in AND's own fresh sub-streak (44th overall since R0123's own
ADR-0008).

Combines R0165's own extension-word-first read-modify-write ordering
with R0164's own no-base-register address computation, narrowed to
byte/word width, confirmed by direct inspection of ADD's own
`handle_add_b_dn_aw`/`handle_add_w_dn_aw`. THREE fallible Memory
operations per size (extension word, destination read, destination
write), the read and write sharing one bounds check at the same
address (the "shared bounds check" finding, re-confirmed). A7
aliasing NOT APPLICABLE at either size, re-confirmed for the WRITE
direction too.

CCR reuses R0147's own byte/word write-direction formula unchanged.

`tests/machine/test_cpu_and.c` is **extended in place** with 39 new
tests. All 39 passed on the first full build/test run — zero
test-authoring bugs. R0166's own test-authoring lesson (deriving
out-of-range addresses fresh per width, not copying by copy-paste from
another direction's own test) was explicitly applied.

---

# 3. Engineering Goal

Extend the opcode dispatch table with two handlers that read a 16-bit
absolute-address extension word, sign-extend it to a 32-bit address,
read the old byte/word value there, AND it with the source data
register's own low byte/word, write the result back, and set N/Z (V/C
unconditionally cleared, X untouched).

---

# 4. Scope

### Included

- `AM_CPU_OPCODE_AND_B_DN_AW_MASK`/`MATCH` and
  `AM_CPU_OPCODE_AND_W_DN_AW_MASK`/`MATCH` — public constants
- `handle_and_b_dn_aw`, `handle_and_w_dn_aw` — two new private
  handlers
- Two new table rows in `k_opcode_table` (now three hundred entries)
- Host-Side Automated Validation: 39 new tests / 71 new checks added
  to `tests/machine/test_cpu_and.c` (extended, not forked)

### Excluded

- Every other AND addressing-mode mechanism beyond Absolute Short
  (Absolute Long, PC-relative Displacement, PC-relative Indexed,
  Immediate)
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

R0166 (frozen, AND.B/W (xxx).W,Dn) — the byte/word read-direction
shape and A7 finding, plus the test-authoring lesson applied here.
R0165 (frozen, AND.L Dn,(xxx).W) — the extension-word-first read-
modify-write ordering. R0164 (frozen, AND.L (xxx).W,Dn) — the address-
computation shape. R0078 (frozen, ADD) — the Absolute Short byte/word
write-direction shape, reused directly.

---

# 6. Inputs

- Aminds Development Manifest v1.3
- Aminds Strategic Roadmap v1.3
- `include/aminds/am_cpu.h`'s own `AM_CPU_OPCODE_ADD_B_DN_AW_MASK`/
  `MATCH` and `AM_CPU_OPCODE_ADD_W_DN_AW_MASK`/`MATCH`, and
  `src/machine/am_cpu.c`'s own `handle_add_b_dn_aw`/
  `handle_add_w_dn_aw` — the Absolute Short byte/word write-direction
  template, confirmed by direct inspection this Release

---

# 7. Outputs

- Two new table entries correctly decoding `AND.B Dn,(xxx).W` and
  `AND.W Dn,(xxx).W`, including correct `pc+=4` advancement,
  sign-extension of high addresses, and non-collision proofs against
  AND.L Dn,(xxx).W (R0165), AND.B/W (xxx).W,Dn (R0166), AND.B/W
  Dn,(An) (R0147), AND.B/W Dn,Dn (R0019), each other, and MULU.W's
  own opmode-011 shape
- `tests/machine/test_cpu_and.c` extended with 39 new tests / 71 new
  checks (1523 total in this suite)
- *** AND's own Absolute Short mechanism reaches 100% COMPLETION at
  every size and direction — the SIXTH of AND's own ten addressing-
  mode mechanisms to reach that full state. ***

---

# 8. Deliverables

```
include/aminds/
    am_cpu.h      (add AND_B_DN_AW / AND_W_DN_AW opcode constants)

src/machine/
    am_cpu.c      (add handle_and_b_dn_aw, handle_and_w_dn_aw, 2 table rows)

tests/machine/
    test_cpu_and.c   (and_b_dn_aw_opcode()/and_w_dn_aw_opcode()
                       helpers, 39 new test functions, updated main())
```

No new ADR. `src/machine/am_machine.c`, `include/aminds/am_machine.h`,
`include/aminds/am_status.h`, `include/aminds/am_memory.h`/`.c`,
`src/hal/rpi4/`, `tests/machine/test_cpu_or.c`, and every other
pre-R0167 test file are explicitly NOT in this list.

---

# 9. Acceptance Criteria

R0167 is considered complete when:

- `aminds_machine` and all twenty test executables build successfully
  under the same warnings-as-errors configuration established in
  R0001;
- every check in `test_cpu_and` (1523 checks, including R0016's/
  R0019's/R0144-R0166's own 1452 unchanged) passes;
- all other prior test suites continue to pass unchanged;
- `git diff --stat` on every other pre-R0167 test file shows zero
  changes;
- `check_no_dynamic_allocation.sh` passes;
- `git diff` on `src/machine/am_machine.c`, `include/aminds/am_machine.h`,
  `include/aminds/am_status.h`, `include/aminds/am_memory.h`/`.c`, and
  `CMakeLists.txt` is empty;
- A7 aliasing is explicitly confirmed NOT APPLICABLE for the WRITE
  direction at both sizes;
- all THREE fallible Memory operations (extension word, destination
  read, destination write) are documented, with the shared-bounds-
  check finding explicitly recorded;
- non-collision is confirmed against AND.L Dn,(xxx).W (R0165), AND.B/W
  (xxx).W,Dn (R0166), AND.B/W Dn,(An) (R0147), AND.B/W Dn,Dn (R0019),
  each other, and MULU.W's own opmode-011 shape.

---

# 10. Observable Result

Given `AND.B D1,(0x0100).W` at `pc=0x10` with `D1=0xFF` and
Memory[0x100]=0x0F, Memory[0x100] receives `0x0F`, `D1` remains
unchanged, and `pc` advances by exactly 4.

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

As R0001-R0166: all acceptance criteria satisfied, validation evidence
recorded, documentation updated, all deliverables committed.

---

# 14. Out of Scope

Every other AND addressing-mode mechanism (Absolute Long, PC-relative
Displacement, PC-relative Indexed, Immediate). OR/EOR's own `<ea>`
support. Every other non-MOVE/non-ADD/non-SUB/non-CMP instruction
family's own addressing-mode support. JMP, JSR. No odd-address
checking. No change to
`am_machine_step`/`am_machine.c`/`am_machine.h`/`am_memory.*`/
`src/hal/rpi4/`. No interrupts, DMA, bus arbitration, or cycle timing.
No historical Amiga memory map. No Machine Bus. No Raspberry Pi 4 /
bare-metal target work.

---

# 15. Next Release

Not prescribed by this document. With Absolute Short now 100%
complete at every size and direction, the natural candidate is AND's
own seventh addressing-mode mechanism, Absolute Long, mirroring
MOVE's/ADD's own establishment pattern. The choice is made by that
Release's own Research and Release Planning.

---

# 16. Release Directory Structure

```
releases/
└── R0167_CPU_And_Absolute_Short_Byte_Word_Write/
    ├── R0167_CPU_And_Absolute_Short_Byte_Word_Write.md   (this document)
    ├── specs/
    │   ├── and_dn_aw_semantics_bw.md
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
