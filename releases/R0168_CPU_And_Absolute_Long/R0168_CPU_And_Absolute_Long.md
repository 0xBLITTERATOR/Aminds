# Release R0168
## CPU And: Absolute Long

**Release ID:** R0168
**Status:** FROZEN (2026-08-19 — Host-Side validation confirmed on Debian ARM64)
**Milestone:** CPU Architecture
**Manifest Version:** 1.3
**Roadmap Version:** 1.3

---

# 1. Purpose

R0168 decodes and executes `AND.L (xxx).L,Dn` — AND's own SEVENTH
addressing-mode mechanism, Absolute Long, mirroring MOVE's own R0049/
ADD's own R0078 establishment pattern. MC68000 mode `111` with
register-field sub-selector `001` (fixed, distinct from Absolute
Short's own `000`).

---

# 2. Architectural Rationale

Same `MASK` shape as R0164 (`0xF1FF`) — only the MATCH's own low 3
bits change from `000` to `001`. `MATCH = 0xC0B9` (from R0164's own
`0xC0B8`, flipping bit 0), cross-checked against ADD's own actual
`AM_CPU_OPCODE_ADD_L_AL_DN_MATCH = 0xD0B9` and MOVE's own actual
`AM_CPU_OPCODE_MOVE_L_AL_DN_MATCH = 0x2039`.

**No new ADR is introduced** — the twenty-fifth consecutive Release in
AND's own fresh sub-streak (45th overall since R0123's own ADR-0008).

**RE-VERIFIED, NOT ASSUMED: only TWO fallible Memory operations, not
three.** Reused directly from ADD's own R0078 finding: the 32-bit
absolute address is read with a SINGLE `am_memory_read32` call at
`pc+2`, NOT two separate 16-bit reads combined by hand — already
big-endian, most-significant-byte-first, matching the real MC68000's
own instruction-stream convention. No sign-extension either — the
32-bit value read directly IS the address, since it is already
full-width (unlike Absolute Short's own 16-bit value).

PC advancement: `pc += 6` (opcode word + FOUR bytes forming the 32-bit
absolute address) — a NEW advancement amount for AND, never used
before in AND's own history, but already established by MOVE's own
R0049/ADD's own R0078. A7 aliasing NOT APPLICABLE, same by-
construction reason as Absolute Short — no register operand at all.

CCR reuses R0144's own formula unchanged.

`tests/machine/test_cpu_and.c` is **extended in place** with 18 new
tests. All 18 passed on the first full build/test run — zero
test-authoring bugs.

---

# 3. Engineering Goal

Extend the opcode dispatch table with one handler that reads a 32-bit
absolute-address extension via a single big-endian read, reads the
32-bit source value there, ANDs it with the destination data register,
and sets N/Z (V/C unconditionally cleared, X untouched).

---

# 4. Scope

### Included

- `AM_CPU_OPCODE_AND_L_AL_DN_MASK`/`MATCH` — public constants
- `handle_and_l_al_dn` — one new private handler
- One new table row in `k_opcode_table` (now three hundred and one
  entries)
- Host-Side Automated Validation: 18 new tests / 35 new checks added
  to `tests/machine/test_cpu_and.c` (extended, not forked)

### Excluded

- `AND.L Dn,(xxx).L` (the write direction)
- `AND.B/W (xxx).L,Dn` / `AND.B/W Dn,(xxx).L` (the byte/word wave,
  both directions)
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

R0049 (frozen, MOVE Absolute Long) / R0078 (frozen, ADD Absolute
Long) — the single-32-bit-read address-computation shape, no-sign-
extension finding, `pc += 6` advancement, and A7-not-applicable
finding, reused directly. R0144 (frozen, AND.L (An),Dn) — the CCR
formula. R0164 (frozen, AND.L (xxx).W,Dn) — the `0xF1FF` mask shape.

---

# 6. Inputs

- Aminds Development Manifest v1.3
- Aminds Strategic Roadmap v1.3
- `include/aminds/am_cpu.h`'s own `AM_CPU_OPCODE_ADD_L_AL_DN_MASK`/
  `MATCH` and `src/machine/am_cpu.c`'s own `handle_add_l_al_dn` — the
  Absolute Long template, confirmed by direct inspection this Release

---

# 7. Outputs

- One new table entry correctly decoding `AND.L (xxx).L,Dn`, including
  correct `pc+=6` advancement, no-sign-extension confirmation, and
  non-collision proofs against AND.L (xxx).W,Dn (R0164), AND.L
  (An),Dn (R0144), AND.L Dn,Dn (R0016), and MULU.W's own opmode-011
  shape
- `tests/machine/test_cpu_and.c` extended with 18 new tests / 35 new
  checks (1558 total in this suite)
- AND's own seventh addressing-mode mechanism, Absolute Long,
  established at `.L` size, read direction only

---

# 8. Deliverables

```
include/aminds/
    am_cpu.h      (add AND_L_AL_DN opcode constants)

src/machine/
    am_cpu.c      (add handle_and_l_al_dn, 1 table row)

tests/machine/
    test_cpu_and.c   (and_l_al_opcode() helper, 18 new test
                       functions, updated main())
```

No new ADR. `src/machine/am_machine.c`, `include/aminds/am_machine.h`,
`include/aminds/am_status.h`, `include/aminds/am_memory.h`/`.c`,
`src/hal/rpi4/`, `tests/machine/test_cpu_or.c`, and every other
pre-R0168 test file are explicitly NOT in this list.

---

# 9. Acceptance Criteria

R0168 is considered complete when:

- `aminds_machine` and all twenty test executables build successfully
  under the same warnings-as-errors configuration established in
  R0001;
- every check in `test_cpu_and` (1558 checks, including R0016's/
  R0019's/R0144-R0167's own 1523 unchanged) passes;
- all other prior test suites continue to pass unchanged;
- `git diff --stat` on every other pre-R0168 test file shows zero
  changes;
- `check_no_dynamic_allocation.sh` passes;
- `git diff` on `src/machine/am_machine.c`, `include/aminds/am_machine.h`,
  `include/aminds/am_status.h`, `include/aminds/am_memory.h`/`.c`, and
  `CMakeLists.txt` is empty;
- absence of sign-extension is explicitly proven (high-byte-set
  addresses used directly, not sign-extended);
- the fallible-operation count (TWO, not three) is explicitly re-
  verified via direct inspection, not assumed from Absolute Short;
- A7 aliasing is explicitly confirmed NOT APPLICABLE by construction;
- non-collision is confirmed against AND.L (xxx).W,Dn (R0164), AND.L
  (An),Dn (R0144), AND.L Dn,Dn (R0016), and MULU.W's own opmode-011
  shape.

---

# 10. Observable Result

Given `AND.L (0x00000100).L,D1` at `pc=0x10` with `D1=0xFF00FF00` and
Memory[0x100]=0xFFFF0000, `D1` becomes `0xFF000000`, and `pc` advances
by exactly 6.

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

As R0001-R0167: all acceptance criteria satisfied, validation evidence
recorded, documentation updated, all deliverables committed.

---

# 14. Out of Scope

`AND.L Dn,(xxx).L` (write direction). `AND.B/W (xxx).L,Dn`/`AND.B/W
Dn,(xxx).L` (byte/word wave, both directions). Every other AND
addressing-mode mechanism. OR/EOR's own `<ea>` support. Every other
non-MOVE/non-ADD/non-SUB/non-CMP instruction family's own addressing-
mode support. JMP, JSR. No odd-address checking. No change to
`am_machine_step`/`am_machine.c`/`am_machine.h`/`am_memory.*`/
`src/hal/rpi4/`. No interrupts, DMA, bus arbitration, or cycle timing.
No historical Amiga memory map. No Machine Bus. No Raspberry Pi 4 /
bare-metal target work.

---

# 15. Next Release

Not prescribed by this document. The natural candidate is `AND.L
Dn,(xxx).L`, the write-direction mirror, mirroring ADD's own R0079
establishment pattern. The choice is made by that Release's own
Research and Release Planning.

---

# 16. Release Directory Structure

```
releases/
└── R0168_CPU_And_Absolute_Long/
    ├── R0168_CPU_And_Absolute_Long.md   (this document)
    ├── specs/
    │   ├── and_al_dn_semantics.md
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
