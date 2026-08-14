# Release R0109
## CPU Sub: Absolute Short

**Release ID:** R0109
**Status:** FROZEN (2026-08-14 — Host-Side validation confirmed on Debian ARM64)
**Milestone:** CPU Architecture
**Manifest Version:** 1.3
**Roadmap Version:** 1.3

---

# 1. Purpose

R0109 decodes and executes `SUB.L (xxx).W,Dn` — the SIXTH of SUB's own
ten addressing-mode mechanisms (Absolute Short), mirroring ADD's own
R0075 establishment pattern (itself mirroring MOVE's own R0045).
Deliberately scoped to `.L` only, read direction only. **The first SUB
mechanism living in MC68000 addressing mode 111 (the "extended" mode)
and the first with no address-register role at all.**

---

# 2. Architectural Rationale

**A new MASK shape**, re-verified fresh rather than assumed to
transfer merely because ADD's own R0075 already established it for a
sibling mnemonic: unlike every prior SUB addressing-mode row (ea-mode
010 through 110), whose own low 3 bits (the An/Xn register field) were
always wildcarded, this mode's own low 3 bits are a SUB-MODE SELECTOR
(`000` = absolute short, `001` = absolute long, `010`/`011` =
PC-relative forms, `100` = immediate) — a fixed part of the pattern,
not a variable register. `AM_CPU_OPCODE_SUB_L_AW_DN_MASK = 0xF1FF`
(not `0xF1F8`). `MATCH = 0x90B8` (opmode `010`, long `<ea>,Dn`, same
as R0087, combined with ea-mode `111` and sub-mode `000`).

**No new ADR is introduced** — the 108th consecutive Release reaching
this determination.

Effective address = sign-extend(16-bit extension word) to 32 bits — a
real MC68000 hardware fact, reused unchanged from MOVE's own R0045/
ADD's own R0075 finding. No `read_address_register` call at all — the
first SUB addressing-mode handler with zero register reads for its own
address computation. A7 aliasing is NOT APPLICABLE, the first SUB
addressing mode where this is true by construction (no register
operand at all) — a third distinct reason (after "no auto-modify" for
displacement/indexed) for A7-independence.

`tests/machine/test_cpu_sub.c` is **extended in place** with 22 new
tests, adapting ADD's own R0075 test template for SUB's own
subtraction semantics and non-commutative operand order.

All 22 new tests passed on the first full build/test run — zero
test-authoring bugs.

---

# 3. Engineering Goal

Extend the opcode dispatch table with one handler (`.L` size, read
direction) that fetches a 16-bit extension word, sign-extends it
directly to a 32-bit effective address (no base register at all),
reads a 32-bit value from that address, and subtracts it from a
destination Dn.

---

# 4. Scope

### Included

- `AM_CPU_OPCODE_SUB_L_AW_DN_MASK`/`MATCH` — public constants
- `handle_sub_l_aw_dn` — one new private handler
- One new table row in `k_opcode_table` (now two hundred and fourteen
  entries)
- Host-Side Automated Validation: 22 new tests / 44 new checks added
  to `tests/machine/test_cpu_sub.c` (extended, not forked)

### Excluded

- `SUB.L Dn,(xxx).W` (the write-direction mirror)
- `SUB.B/W (xxx).W,Dn` / `SUB.B/W Dn,(xxx).W` (the byte/word waves)
- Every other SUB addressing-mode mechanism beyond Absolute Short
  (Absolute Long, PC-relative Displacement, PC-relative Indexed,
  Immediate)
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

R0087 (frozen) — SUB's own `.L` CCR formula. MOVE's own R0045 (frozen)
— the Absolute Short address-computation machinery (sign-extend the
extension word directly). ADD's own R0075 (frozen) — the identical
MASK-shape re-derivation and "no register reads at all" precedent.

---

# 6. Inputs

- Aminds Development Manifest v1.3
- Aminds Strategic Roadmap v1.3
- The cached Musashi opcode-table source (`m68k_in.c`) — the general
  `sub 32 er .` catch-all row's own allowed-ea legend (`W` confirms
  absolute short as a legal source class, no dedicated named row
  needed)

---

# 7. Outputs

- One new table entry correctly decoding `SUB.L (xxx).W,Dn`, including
  correct `pc+=4` advancement, sign-extension of the extension word,
  and a non-collision proof against SUB.L (An),Dn (R0087), SUB.L
  (An)+,Dn (R0091), SUB.L -(An),Dn (R0095), SUB.L (d16,An),Dn (R0099),
  SUB.L (d8,An,Xn),Dn (R0105), SUB.L Dn,Dn (R0011), and SUBA.L
- `tests/machine/test_cpu_sub.c` extended with 22 new tests / 44 new
  checks (1483 total in this suite)
- SUB's own Absolute Short mechanism established at `.L` size, read
  direction

---

# 8. Deliverables

```
include/aminds/
    am_cpu.h      (add SUB_L_AW_DN opcode constants)

src/machine/
    am_cpu.c      (add handle_sub_l_aw_dn, 1 table row)

tests/machine/
    test_cpu_sub.c   (sub_l_aw_opcode() helper, 22 new test functions,
                       updated main())
```

No new ADR. `src/machine/am_machine.c`, `include/aminds/am_machine.h`,
`include/aminds/am_status.h`, `include/aminds/am_memory.h`/`.c`,
`CMakeLists.txt`, and every other pre-R0109 test file are explicitly
NOT in this list.

---

# 9. Acceptance Criteria

R0109 is considered complete when:

- `aminds_machine` and all twenty test executables build successfully
  under the same warnings-as-errors configuration established in
  R0001;
- every check in `test_cpu_sub` (1483 checks, including R0011's/
  R0014's/R0087's-R0102's/R0105's-R0108's own 1439 unchanged) passes;
- all other prior test suites continue to pass unchanged;
- `git diff --stat` on every other pre-R0109 test file shows zero
  changes;
- `check_no_dynamic_allocation.sh` passes;
- `git diff` on `src/machine/am_machine.c`, `include/aminds/am_machine.h`,
  `include/aminds/am_status.h`, `include/aminds/am_memory.h`/`.c`, and
  `CMakeLists.txt` is empty;
- sign-extension of a high-bit-set extension word is confirmed to
  produce a high 32-bit address (proven via a directed out-of-range
  failure);
- a zero extension word is confirmed to correctly address address 0;
- full isolation confirms EVERY address register, not just one, is
  completely untouched (no register operand at all);
- both fallible reads (extension word, effective address) are
  confirmed independently;
- a full four-quadrant V/C (borrow/overflow) boundary matrix is
  confirmed;
- non-collision is confirmed against all SIX prior SUB addressing-mode
  mechanisms (plain indirect, postincrement, predecrement,
  displacement, indexed, Dn,Dn) plus SUBA.L's own opmode-111 shape.

---

# 10. Observable Result

Given `SUB.L (0x0100).W,D1` at `pc=0x10` with `D1=20` and
Memory[0x100..0x103]=8, `D1` becomes `12`, and `pc` advances by
exactly 4.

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
  Target Not Applicable to this Release)
- Gate 5 — Release Freeze

---

# 13. Freeze Conditions

As R0001-R0108: all acceptance criteria satisfied, validation evidence
recorded, documentation updated, all deliverables committed.

---

# 14. Out of Scope

`SUB.L Dn,(xxx).W` (write direction). `SUB.B/W (xxx).W,Dn` /
`SUB.B/W Dn,(xxx).W` (byte/word waves). Every other SUB addressing-
mode mechanism beyond Absolute Short. CMP/AND/OR/EOR's own `<ea>`
support. Every other non-MOVE/non-ADD instruction family's own
addressing-mode support. JMP, JSR. No odd-address checking. No change
to `am_machine_step`/`am_machine.c`/`am_machine.h`/`am_memory.*`. No
interrupts, DMA, bus arbitration, or cycle timing. No historical Amiga
memory map. No Machine Bus. No Raspberry Pi 4 / bare-metal target
work.

---

# 15. Next Release

Not prescribed by this document. The natural candidate is `SUB.L
Dn,(xxx).W` (the write-direction mirror, mirroring ADD's own R0076).
The choice is made by that Release's own Research and Release
Planning.

---

# 16. Release Directory Structure

```
releases/
└── R0109_CPU_Sub_Absolute_Short/
    ├── R0109_CPU_Sub_Absolute_Short.md   (this document)
    ├── specs/
    │   ├── sub_aw_dn_semantics.md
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
