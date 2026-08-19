# Release R0170
## CPU And: Absolute Long, Byte/Word, Read Direction

**Release ID:** R0170
**Status:** FROZEN (2026-08-19 — Host-Side validation confirmed on Debian ARM64)
**Milestone:** CPU Architecture
**Manifest Version:** 1.3
**Roadmap Version:** 1.3

---

# 1. Purpose

R0170 decodes and executes `AND.B (xxx).L,Dn` and `AND.W (xxx).L,Dn`
— Absolute Long's own byte/word wave, READ direction only, mirroring
ADD's own R0079-R0080 establishment pattern.

---

# 2. Architectural Rationale

From R0168's own `.L` `MATCH = 0xC0B9`, byte is opmode `000`
(`MATCH = 0xC039`) and word is opmode `001` (`MATCH = 0xC079`) — the
established opmode step, cross-checked against ADD's own actual
`AM_CPU_OPCODE_ADD_B_AL_DN_MATCH = 0xD039` /
`AM_CPU_OPCODE_ADD_W_AL_DN_MATCH = 0xD079`. `MASK = 0xF1FF` for both
(identical to R0168's own mask, unchanged).

**No new ADR is introduced** — the twenty-seventh consecutive Release
in AND's own fresh sub-streak (47th overall since R0123's own
ADR-0008).

Combines R0146's own narrow-read two-sided partial-width idiom with
R0168's own single-32-bit-read, no-sign-extension address computation,
confirmed by direct inspection of ADD's own `handle_add_b_al_dn`. A7
aliasing NOT APPLICABLE at either size — Absolute Long has no register
operand at all, the same construction reason established at
R0164/R0168.

Per AND's own established split-by-direction Release-granularity
convention, this Release covers the READ direction only, both byte
and word sizes bundled into one Release, mirroring R0166's own
precedent at Absolute Short.

`tests/machine/test_cpu_and.c` is **extended in place** with 38 new
tests. All 38 passed on the first full build/test run — zero
test-authoring bugs.

---

# 3. Engineering Goal

Extend the opcode dispatch table with two handlers that read a 32-bit
absolute-address extension via a single big-endian read, read the
byte/word value there, AND it with the destination data register's
own low byte/word (upper bits preserved), and set N/Z (V/C
unconditionally cleared, X untouched).

---

# 4. Scope

### Included

- `AM_CPU_OPCODE_AND_B_AL_DN_MASK`/`MATCH` and
  `AM_CPU_OPCODE_AND_W_AL_DN_MASK`/`MATCH` — public constants
- `handle_and_b_al_dn`, `handle_and_w_al_dn` — two new private
  handlers
- Two new table rows in `k_opcode_table` (now three hundred and four
  entries)
- Host-Side Automated Validation: 38 new tests / 68 new checks added
  to `tests/machine/test_cpu_and.c` (extended, not forked)

### Excluded

- `AND.B/W Dn,(xxx).L` (the byte/word wave, WRITE direction)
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

R0168 (frozen, AND.L (xxx).L,Dn) — the address-computation shape and
A7 finding. R0146 (frozen, AND.B/W (An),Dn) — the two-sided partial-
width idiom. R0079-R0080 (frozen, ADD) — the Absolute Long byte/word
read-direction shape, reused directly.

---

# 6. Inputs

- Aminds Development Manifest v1.3
- Aminds Strategic Roadmap v1.3
- `include/aminds/am_cpu.h`'s own `AM_CPU_OPCODE_ADD_B_AL_DN_MASK`/
  `MATCH` and `AM_CPU_OPCODE_ADD_W_AL_DN_MASK`/`MATCH`, and
  `src/machine/am_cpu.c`'s own `handle_add_b_al_dn`/
  `handle_add_w_al_dn` — the Absolute Long byte/word read-direction
  template, confirmed by direct inspection this Release

---

# 7. Outputs

- Two new table entries correctly decoding `AND.B (xxx).L,Dn` and
  `AND.W (xxx).L,Dn`, including correct `pc+=6` advancement, no-sign-
  extension confirmation, and non-collision proofs against AND.L
  (xxx).L,Dn (R0168), AND.L (xxx).W,Dn (R0164), AND.B/W (An),Dn
  (R0146), AND.B/W Dn,Dn (R0019), each other, and MULU.W's own
  opmode-011 shape
- `tests/machine/test_cpu_and.c` extended with 38 new tests / 68 new
  checks (1666 total in this suite)
- AND's own Absolute Long mechanism's own byte/word wave 100%
  complete in the READ direction — the WRITE direction still
  outstanding

---

# 8. Deliverables

```
include/aminds/
    am_cpu.h      (add AND_B_AL_DN / AND_W_AL_DN opcode constants)

src/machine/
    am_cpu.c      (add handle_and_b_al_dn, handle_and_w_al_dn, 2 table rows)

tests/machine/
    test_cpu_and.c   (and_b_al_opcode()/and_w_al_opcode() helpers,
                       38 new test functions, updated main())
```

No new ADR. `src/machine/am_machine.c`, `include/aminds/am_machine.h`,
`include/aminds/am_status.h`, `include/aminds/am_memory.h`/`.c`,
`src/hal/rpi4/`, `tests/machine/test_cpu_or.c`, and every other
pre-R0170 test file are explicitly NOT in this list.

---

# 9. Acceptance Criteria

R0170 is considered complete when:

- `aminds_machine` and all twenty test executables build successfully
  under the same warnings-as-errors configuration established in
  R0001;
- every check in `test_cpu_and` (1666 checks, including R0016's/
  R0019's/R0144-R0169's own 1598 unchanged) passes;
- all other prior test suites continue to pass unchanged;
- `git diff --stat` on every other pre-R0170 test file shows zero
  changes;
- `check_no_dynamic_allocation.sh` passes;
- `git diff` on `src/machine/am_machine.c`, `include/aminds/am_machine.h`,
  `include/aminds/am_status.h`, `include/aminds/am_memory.h`/`.c`, and
  `CMakeLists.txt` is empty;
- absence of sign-extension is explicitly proven at byte width too;
- A7 aliasing is explicitly confirmed NOT APPLICABLE at both sizes;
- non-collision is confirmed against AND.L (xxx).L,Dn (R0168), AND.L
  (xxx).W,Dn (R0164), AND.B/W (An),Dn (R0146), AND.B/W Dn,Dn (R0019),
  each other, and MULU.W's own opmode-011 shape.

---

# 10. Observable Result

Given `AND.B (0x00000100).L,D1` at `pc=0x10` with `D1=0xFF` and
Memory[0x100]=0x0F, `D1` becomes `0x0000000F` (upper 24 bits
preserved), and `pc` advances by exactly 6.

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

As R0001-R0169: all acceptance criteria satisfied, validation evidence
recorded, documentation updated, all deliverables committed.

---

# 14. Out of Scope

`AND.B/W Dn,(xxx).L` (byte/word wave, WRITE direction). Every other
AND addressing-mode mechanism. OR/EOR's own `<ea>` support. Every
other non-MOVE/non-ADD/non-SUB/non-CMP instruction family's own
addressing-mode support. JMP, JSR. No odd-address checking. No change
to `am_machine_step`/`am_machine.c`/`am_machine.h`/`am_memory.*`/
`src/hal/rpi4/`. No interrupts, DMA, bus arbitration, or cycle timing.
No historical Amiga memory map. No Machine Bus. No Raspberry Pi 4 /
bare-metal target work.

---

# 15. Next Release

Not prescribed by this document. With Absolute Long's own byte/word
READ direction now complete, the natural candidate is Absolute
Long's own byte/word WRITE direction (`AND.B/W Dn,(xxx).L`),
completing Absolute Long at every size and direction — the SEVENTH of
AND's own ten mechanisms to reach that full state. The choice is made
by that Release's own Research and Release Planning.

---

# 16. Release Directory Structure

```
releases/
└── R0170_CPU_And_Absolute_Long_Byte_Word/
    ├── R0170_CPU_And_Absolute_Long_Byte_Word.md   (this document)
    ├── specs/
    │   ├── and_al_dn_semantics_bw.md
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
