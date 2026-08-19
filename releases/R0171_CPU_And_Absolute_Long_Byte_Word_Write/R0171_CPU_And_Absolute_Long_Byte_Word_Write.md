# Release R0171
## CPU And: Absolute Long, Byte/Word, Write Direction

**Release ID:** R0171
**Status:** FROZEN (2026-08-19 — Host-Side validation confirmed on Debian ARM64)
**Milestone:** CPU Architecture
**Manifest Version:** 1.3
**Roadmap Version:** 1.3

---

# 1. Purpose

R0171 decodes and executes `AND.B Dn,(xxx).L` and `AND.W Dn,(xxx).L`
— the write-direction mirror of R0170's own Absolute Long byte/word
read direction, mirroring ADD's own R0079-R0080 establishment
pattern. This closes AND's own Absolute Long mechanism at every size
and direction — the SEVENTH of AND's own ten addressing-mode
mechanisms to reach that full state.

---

# 2. Architectural Rationale

From R0170's own byte/word READ-direction `MATCH = 0xC039`/`0xC079`,
write is opmode `100`/`101` (`MATCH = 0xC139`/`0xC179`) via the
established `+0x100` write-opmode step, cross-checked against ADD's
own actual `AM_CPU_OPCODE_ADD_B_DN_AL_MATCH = 0xD139` /
`AM_CPU_OPCODE_ADD_W_DN_AL_MATCH = 0xD179`. `MASK = 0xF1FF` for both
(identical to R0168's own mask, unchanged).

**No new ADR is introduced** — the twenty-eighth consecutive Release
in AND's own fresh sub-streak (48th overall since R0123's own
ADR-0008).

Combines R0169's own extension-word-first read-modify-write ordering
with R0168's own single-32-bit-read, no-sign-extension address
computation, narrowed to byte/word width, confirmed by direct
inspection of ADD's own `handle_add_b_dn_al`. THREE fallible Memory
operations per size (address-word read, destination read, destination
write), the read and write sharing one bounds check at the same
address (the "shared bounds check" finding, re-confirmed). A7
aliasing NOT APPLICABLE at either size, re-confirmed for the WRITE
direction too.

CCR reuses R0147's own byte/word write-direction formula unchanged.

`tests/machine/test_cpu_and.c` is **extended in place** with 40 new
tests. All 40 passed on the first full build/test run — zero
test-authoring bugs. Applied the R0166 lesson: destination-read-
failure tests use a freshly-derived `0x0400` out-of-range address for
both byte and word width.

---

# 3. Engineering Goal

Extend the opcode dispatch table with two handlers that read a 32-bit
absolute-address extension via a single big-endian read, read the old
byte/word value there, AND it with the source data register's own low
byte/word, write the result back, and set N/Z (V/C unconditionally
cleared, X untouched).

---

# 4. Scope

### Included

- `AM_CPU_OPCODE_AND_B_DN_AL_MASK`/`MATCH` and
  `AM_CPU_OPCODE_AND_W_DN_AL_MASK`/`MATCH` — public constants
- `handle_and_b_dn_al`, `handle_and_w_dn_al` — two new private
  handlers
- Two new table rows in `k_opcode_table` (now three hundred and six
  entries)
- Host-Side Automated Validation: 40 new tests / 74 new checks added
  to `tests/machine/test_cpu_and.c` (extended, not forked)

### Excluded

- Every other AND addressing-mode mechanism beyond Absolute Long
  (PC-relative Displacement, PC-relative Indexed, Immediate)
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

R0170 (frozen, AND.B/W (xxx).L,Dn) — the byte/word read-direction
shape and A7 finding. R0169 (frozen, AND.L Dn,(xxx).L) — the
extension-word-first read-modify-write ordering. R0168 (frozen,
AND.L (xxx).L,Dn) — the address-computation shape. R0079-R0080
(frozen, ADD) — the Absolute Long byte/word write-direction shape,
reused directly.

---

# 6. Inputs

- Aminds Development Manifest v1.3
- Aminds Strategic Roadmap v1.3
- `include/aminds/am_cpu.h`'s own `AM_CPU_OPCODE_ADD_B_DN_AL_MASK`/
  `MATCH` and `AM_CPU_OPCODE_ADD_W_DN_AL_MASK`/`MATCH`, and
  `src/machine/am_cpu.c`'s own `handle_add_b_dn_al`/
  `handle_add_w_dn_al` — the Absolute Long byte/word write-direction
  template, confirmed by direct inspection this Release

---

# 7. Outputs

- Two new table entries correctly decoding `AND.B Dn,(xxx).L` and
  `AND.W Dn,(xxx).L`, including correct `pc+=6` advancement, no-sign-
  extension confirmation, and non-collision proofs against AND.L
  (xxx).L,Dn (R0168), AND.L Dn,(xxx).L (R0169), AND.L Dn,(xxx).W
  (R0165), AND.B/W Dn,Dn (R0019), each other, and MULU.W's own
  opmode-011 shape
- `tests/machine/test_cpu_and.c` extended with 40 new tests / 74 new
  checks (1740 total in this suite)
- *** AND's own Absolute Long mechanism reaches 100% COMPLETION at
  every size and direction — the SEVENTH of AND's own ten addressing-
  mode mechanisms to reach that full state. ***

---

# 8. Deliverables

```
include/aminds/
    am_cpu.h      (add AND_B_DN_AL / AND_W_DN_AL opcode constants)

src/machine/
    am_cpu.c      (add handle_and_b_dn_al, handle_and_w_dn_al, 2 table rows)

tests/machine/
    test_cpu_and.c   (and_b_dn_al_opcode()/and_w_dn_al_opcode()
                       helpers, 40 new test functions, updated main())
```

No new ADR. `src/machine/am_machine.c`, `include/aminds/am_machine.h`,
`include/aminds/am_status.h`, `include/aminds/am_memory.h`/`.c`,
`src/hal/rpi4/`, `tests/machine/test_cpu_or.c`, and every other
pre-R0171 test file are explicitly NOT in this list.

---

# 9. Acceptance Criteria

R0171 is considered complete when:

- `aminds_machine` and all twenty test executables build successfully
  under the same warnings-as-errors configuration established in
  R0001;
- every check in `test_cpu_and` (1740 checks, including R0016's/
  R0019's/R0144-R0170's own 1666 unchanged) passes;
- all other prior test suites continue to pass unchanged;
- `git diff --stat` on every other pre-R0171 test file shows zero
  changes;
- `check_no_dynamic_allocation.sh` passes;
- `git diff` on `src/machine/am_machine.c`, `include/aminds/am_machine.h`,
  `include/aminds/am_status.h`, `include/aminds/am_memory.h`/`.c`, and
  `CMakeLists.txt` is empty;
- absence of sign-extension is explicitly proven for the WRITE
  direction at byte width;
- A7 aliasing is explicitly confirmed NOT APPLICABLE for the WRITE
  direction at both sizes;
- all THREE fallible Memory operations (address-word read, destination
  read, destination write) are documented, with the shared-bounds-
  check finding explicitly recorded;
- non-collision is confirmed against AND.L (xxx).L,Dn (R0168), AND.L
  Dn,(xxx).L (R0169), AND.L Dn,(xxx).W (R0165), AND.B/W Dn,Dn (R0019),
  each other, and MULU.W's own opmode-011 shape.

---

# 10. Observable Result

Given `AND.B D1,(0x00000100).L` at `pc=0x10` with `D1=0xFF` and
Memory[0x100]=0x0F, Memory[0x100] receives `0x0F`, `D1` remains
unchanged, and `pc` advances by exactly 6.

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

As R0001-R0170: all acceptance criteria satisfied, validation evidence
recorded, documentation updated, all deliverables committed.

---

# 14. Out of Scope

Every other AND addressing-mode mechanism (PC-relative Displacement,
PC-relative Indexed, Immediate). OR/EOR's own `<ea>` support. Every
other non-MOVE/non-ADD/non-SUB/non-CMP instruction family's own
addressing-mode support. JMP, JSR. No odd-address checking. No change
to `am_machine_step`/`am_machine.c`/`am_machine.h`/`am_memory.*`/
`src/hal/rpi4/`. No interrupts, DMA, bus arbitration, or cycle timing.
No historical Amiga memory map. No Machine Bus. No Raspberry Pi 4 /
bare-metal target work.

---

# 15. Next Release

Not prescribed by this document. With Absolute Long now 100% complete
at every size and direction, the natural candidate is AND's own eighth
addressing-mode mechanism, PC-relative Displacement — the first AND
mechanism where fresh Gate 0 research on whether AND's own write
direction even exists there is required (real hardware restricts
"alterable" destination addressing modes, and PC-relative is not
alterable for any instruction). The choice is made by that Release's
own Research and Release Planning.

---

# 16. Release Directory Structure

```
releases/
└── R0171_CPU_And_Absolute_Long_Byte_Word_Write/
    ├── R0171_CPU_And_Absolute_Long_Byte_Word_Write.md   (this document)
    ├── specs/
    │   ├── and_dn_al_semantics_bw.md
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
