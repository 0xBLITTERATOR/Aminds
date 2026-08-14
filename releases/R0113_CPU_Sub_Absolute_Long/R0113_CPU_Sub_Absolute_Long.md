# Release R0113
## CPU Sub: Absolute Long

**Release ID:** R0113
**Status:** FROZEN (2026-08-14 — Host-Side validation confirmed on Debian ARM64)
**Milestone:** CPU Architecture
**Manifest Version:** 1.3
**Roadmap Version:** 1.3

---

# 1. Purpose

R0113 decodes and executes `SUB.L (xxx).L,Dn` — the SEVENTH of SUB's
own ten addressing-mode mechanisms (Absolute Long), mirroring ADD's
own R0078 establishment pattern (itself mirroring MOVE's own R0049).
Deliberately scoped to `.L` only, read direction only.

---

# 2. Architectural Rationale

Same `0xF1FF` MASK shape as R0109's own Absolute Short; only the
MATCH's own low 3 bits change from `000` to `001` (sub-mode selector).
`MATCH = 0x90B9` (from R0109's own `0x90B8`, flipping bit 0), cross-
checked against ADD's own R0078 finding (`0xD0B8` → `0xD0B9`, the
identical bit-0 flip).

**No new ADR is introduced** — the 112th consecutive Release reaching
this determination.

**Re-verified, not assumed: only TWO fallible Memory operations, not
three.** A genuine fact reused directly from ADD's own R0078 finding
(itself reused from MOVE's own R0049): the 32-bit absolute address is
read with a SINGLE `am_memory_read32` call at `pc+2` — no sign-
extension needed, since it is already full-width (unlike Absolute
Short's own 16-bit value). This gives Absolute Long's own handler only
TWO fallible Memory operations for the read direction (the address-
word read, then the effective-address read), the SAME count as every
prior SUB read-direction mechanism with an extension word.

`pc += 6` (opcode word + FOUR bytes forming the 32-bit absolute
address) — a NEW advancement amount for SUB, never used before in
SUB's own history.

`tests/machine/test_cpu_sub.c` is **extended in place** with 20 new
tests, adapting ADD's own R0078 test template for SUB's own
subtraction semantics and non-commutative operand order.

**One test-authoring bug found and fixed during Gate 4**: the
`repeated_n_times_is_reproducible` test initially had Memory and D0's
own starting values swapped relative to the established "Memory holds
the fixed subtrahend, D0 is the accumulator" pattern (R0109's own
analogous test) — caught by 1 failing check on the first verify run,
fixed by swapping the literals to match R0109's own precedent exactly.

---

# 3. Engineering Goal

Extend the opcode dispatch table with one handler (`.L` size, read
direction) that reads a 32-bit extension value directly as the
effective address (no sign-extension, no base register at all), reads
a 32-bit value from that address, and subtracts it from a destination
Dn.

---

# 4. Scope

### Included

- `AM_CPU_OPCODE_SUB_L_AL_DN_MASK`/`MATCH` — public constants
- `handle_sub_l_al_dn` — one new private handler
- One new table row in `k_opcode_table` (now two hundred and twenty
  entries)
- Host-Side Automated Validation: 20 new tests / 38 new checks added
  to `tests/machine/test_cpu_sub.c` (extended, not forked)

### Excluded

- `SUB.L Dn,(xxx).L` (the write-direction mirror)
- `SUB.B/W (xxx).L,Dn` / `SUB.B/W Dn,(xxx).L` (the byte/word waves)
- Every other SUB addressing-mode mechanism beyond Absolute Long
  (PC-relative Displacement, PC-relative Indexed, Immediate)
- CMP/AND/OR/EOR's own `<ea>` support
- Every other non-MOVE/non-ADD instruction family's own addressing-
  mode support
- JMP, JSR
- Odd-`pc`/odd-address (Address Error) checking — unchanged posture
- Any change to `am_machine_step`, `am_machine.c`, `am_machine.h`,
  `am_status.h`, or `am_memory.h`/`.c` — zero diff, re-verified
- Interrupts, DMA, bus arbitration/contention, cycle-accurate timing
- The historical Amiga memory map
- A Machine Bus abstraction (ADR-0005's scope unchanged)
- Raspberry Pi 4 / bare-metal target work of any kind

---

# 5. Dependencies

R0087 (frozen) — SUB's own `.L` CCR formula. R0109 (frozen) — SUB's
own MASK-shape precedent for mode 111. ADD's own R0078 (frozen,
itself reusing MOVE's own R0049) — the single-32-bit-read address
formula and the two-fallible-operation count.

---

# 6. Inputs

- Aminds Development Manifest v1.3
- Aminds Strategic Roadmap v1.3
- The cached Musashi opcode-table source (`m68k_in.c`) — the general
  `sub 32 er .` catch-all row's own allowed-ea legend (`L` confirms
  absolute long as a legal source class)

---

# 7. Outputs

- One new table entry correctly decoding `SUB.L (xxx).L,Dn`, including
  correct `pc+=6` advancement, direct (non-sign-extended) use of the
  32-bit address, and a non-collision proof against SUB.L (xxx).W,Dn
  (R0109), SUB.L (An),Dn (R0087), SUB.L Dn,Dn (R0011), and SUBA.L
- `tests/machine/test_cpu_sub.c` extended with 20 new tests / 38 new
  checks (1721 total in this suite)
- SUB's own Absolute Long mechanism established at `.L` size, read
  direction

---

# 8. Deliverables

```
include/aminds/
    am_cpu.h      (add SUB_L_AL_DN opcode constants)

src/machine/
    am_cpu.c      (add handle_sub_l_al_dn, 1 table row)

tests/machine/
    test_cpu_sub.c   (sub_l_al_opcode() helper, 20 new test functions,
                       updated main())
```

No new ADR. `src/machine/am_machine.c`, `include/aminds/am_machine.h`,
`include/aminds/am_status.h`, `include/aminds/am_memory.h`/`.c`,
`CMakeLists.txt`, and every other pre-R0113 test file are explicitly
NOT in this list.

---

# 9. Acceptance Criteria

R0113 is considered complete when:

- `aminds_machine` and all twenty test executables build successfully
  under the same warnings-as-errors configuration established in
  R0001;
- every check in `test_cpu_sub` (1721 checks, including R0011's/
  R0014's/R0087's-R0102's/R0105's-R0112's own 1683 unchanged) passes;
- all other prior test suites continue to pass unchanged;
- `git diff --stat` on every other pre-R0113 test file shows zero
  changes;
- `check_no_dynamic_allocation.sh` passes;
- `git diff` on `src/machine/am_machine.c`, `include/aminds/am_machine.h`,
  `include/aminds/am_status.h`, `include/aminds/am_memory.h`/`.c`, and
  `CMakeLists.txt` is empty;
- a high-bit-set 32-bit address is confirmed to be used directly, NOT
  sign-extended (unlike Absolute Short);
- a zero address word is confirmed to correctly address address 0;
- full isolation confirms EVERY register is completely untouched — no
  register operand at all;
- both fallible reads (address word, effective address) are confirmed
  independently;
- a full four-quadrant V/C (borrow/overflow) boundary matrix is
  confirmed;
- non-collision is confirmed against SUB.L (xxx).W,Dn (R0109, the same
  ea-mode at a different sub-mode), SUB.L (An),Dn (R0087, the same
  opmode at a different ea-mode), SUB.L Dn,Dn (R0011), and SUBA.L's
  own opmode-111 shape.

---

# 10. Observable Result

Given `SUB.L (0x00000100).L,D1` at `pc=0x10` with `D1=20` and
Memory[0x100..0x103]=8, `D1` becomes `12`, and `pc` advances by
exactly 6.

---

# 11. Validation

- **Host-Side Automated Validation:** `test_cpu_sub` (see Section 9)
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
  Target Not Applicable to this Release; one test-authoring bug found
  and fixed — see Section 2)
- Gate 5 — Release Freeze

---

# 13. Freeze Conditions

As R0001-R0112: all acceptance criteria satisfied, validation evidence
recorded, documentation updated, all deliverables committed.

---

# 14. Out of Scope

`SUB.L Dn,(xxx).L` (write direction). `SUB.B/W (xxx).L,Dn` /
`SUB.B/W Dn,(xxx).L` (byte/word waves). Every other SUB addressing-
mode mechanism beyond Absolute Long. CMP/AND/OR/EOR's own `<ea>`
support. Every other non-MOVE/non-ADD instruction family's own
addressing-mode support. JMP, JSR. No odd-address checking. No change
to `am_machine_step`/`am_machine.c`/`am_machine.h`/`am_memory.*`. No
interrupts, DMA, bus arbitration, or cycle timing. No historical Amiga
memory map. No Machine Bus. No Raspberry Pi 4 / bare-metal target
work.

---

# 15. Next Release

Not prescribed by this document. The natural candidate is `SUB.L
Dn,(xxx).L` (the write-direction mirror, mirroring ADD's own R0079).
The choice is made by that Release's own Research and Release
Planning.

---

# 16. Release Directory Structure

```
releases/
└── R0113_CPU_Sub_Absolute_Long/
    ├── R0113_CPU_Sub_Absolute_Long.md   (this document)
    ├── specs/
    │   ├── sub_al_dn_semantics.md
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
