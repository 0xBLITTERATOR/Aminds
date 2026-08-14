# Release R0110
## CPU Sub: Absolute Short Write

**Release ID:** R0110
**Status:** FROZEN (2026-08-14 — Host-Side validation confirmed on Debian ARM64)
**Milestone:** CPU Architecture
**Manifest Version:** 1.3
**Roadmap Version:** 1.3

---

# 1. Purpose

R0110 decodes and executes `SUB.L Dn,(xxx).W` — the write-direction
mirror of R0109's own `SUB.L (xxx).W,Dn`, completing Absolute Short's
`.L` size in both directions. Mirrors ADD's own R0076 establishment
pattern (itself mirroring R0075's own read-direction counterpart).

---

# 2. Architectural Rationale

**Same MASK shape as R0109, NOT MOVE's own write-direction shape** —
re-verified fresh rather than assumed, exactly as ADD's own R0075/
R0076 pair already established for a sibling mnemonic. `MATCH =
0x91B8` (from R0109's own `0x90B8`, the identical `+0x100` opmode step
R0088 first used deriving `0x9190` from `0x9090`).

**No new ADR is introduced** — the 109th consecutive Release reaching
this determination.

This handler combines R0100's own extension-word-first read-modify-
write ordering with R0109's own no-base-register address computation
— a data-flow-level composition of two already-proven mechanisms.
THREE fallible Memory operations (extension word, destination read,
destination write), re-confirmed fresh via direct inspection rather
than assumed to transfer merely because both are "write-direction
mechanisms with an extension word."

`tests/machine/test_cpu_sub.c` is **extended in place** with 22 new
tests, adapting ADD's own R0076 test template for SUB's own
subtraction semantics and non-commutative operand order.

All 22 new tests passed on the first full build/test run — zero
test-authoring bugs.

---

# 3. Engineering Goal

Extend the opcode dispatch table with one handler (`.L` size, write
direction) that fetches a 16-bit extension word, sign-extends it
directly to a 32-bit effective address (no base register at all),
reads the destination's own old 32-bit value from that address,
subtracts a source Dn from it, and writes the difference back to that
same address.

---

# 4. Scope

### Included

- `AM_CPU_OPCODE_SUB_L_DN_AW_MASK`/`MATCH` — public constants
- `handle_sub_l_dn_aw` — one new private handler
- One new table row in `k_opcode_table` (now two hundred and fifteen
  entries)
- Host-Side Automated Validation: 22 new tests / 46 new checks added
  to `tests/machine/test_cpu_sub.c` (extended, not forked)

### Excluded

- `SUB.B/W (xxx).W,Dn` / `SUB.B/W Dn,(xxx).W` (the byte/word waves,
  closing Absolute Short entirely)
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

R0088 (frozen) — SUB's own read-modify-write write-direction shape and
CCR formula. R0109 (frozen) — SUB's own Absolute Short address-
computation machinery, reused unchanged. R0100 (frozen) — the
extension-word-first ordering for write-direction mechanisms. ADD's
own R0075/R0076 (frozen) — the identical MASK-shape re-derivation
precedent for a sibling mnemonic.

---

# 6. Inputs

- Aminds Development Manifest v1.3
- Aminds Strategic Roadmap v1.3
- The cached Musashi opcode-table source (`m68k_in.c`) — the general
  `sub 32 re .` catch-all row's own allowed-ea legend (`W` confirms
  absolute short as a legal destination class too)

---

# 7. Outputs

- One new table entry correctly decoding `SUB.L Dn,(xxx).W`, including
  correct `pc+=4` advancement, sign-extension of the extension word,
  the read-modify-write shape, and a non-collision proof against
  SUB.L (xxx).W,Dn (R0109), SUB.L Dn,(An) (R0088), SUB.L Dn,(An)+
  (R0093), SUB.L Dn,-(An) (R0096), SUB.L Dn,(d16,An) (R0100), SUB.L
  Dn,(d8,An,Xn) (R0106), SUB.L Dn,Dn (R0011), and SUBA.L
- `tests/machine/test_cpu_sub.c` extended with 22 new tests / 46 new
  checks (1529 total in this suite)
- SUB's own Absolute Short mechanism now complete at `.L` size, both
  directions

---

# 8. Deliverables

```
include/aminds/
    am_cpu.h      (add SUB_L_DN_AW opcode constants)

src/machine/
    am_cpu.c      (add handle_sub_l_dn_aw, 1 table row)

tests/machine/
    test_cpu_sub.c   (sub_l_dn_aw_opcode() helper, 22 new test
                       functions, updated main())
```

No new ADR. `src/machine/am_machine.c`, `include/aminds/am_machine.h`,
`include/aminds/am_status.h`, `include/aminds/am_memory.h`/`.c`,
`CMakeLists.txt`, and every other pre-R0110 test file are explicitly
NOT in this list.

---

# 9. Acceptance Criteria

R0110 is considered complete when:

- `aminds_machine` and all twenty test executables build successfully
  under the same warnings-as-errors configuration established in
  R0001;
- every check in `test_cpu_sub` (1529 checks, including R0011's/
  R0014's/R0087's-R0102's/R0105's-R0109's own 1483 unchanged) passes;
- all other prior test suites continue to pass unchanged;
- `git diff --stat` on every other pre-R0110 test file shows zero
  changes;
- `check_no_dynamic_allocation.sh` passes;
- `git diff` on `src/machine/am_machine.c`, `include/aminds/am_machine.h`,
  `include/aminds/am_status.h`, `include/aminds/am_memory.h`/`.c`, and
  `CMakeLists.txt` is empty;
- sign-extension of a high-bit-set extension word is confirmed to
  produce a high 32-bit address (proven via a directed out-of-range
  failure) on the write direction too;
- a zero extension word is confirmed to correctly address address 0;
- full isolation confirms EVERY address register is completely
  untouched (no register operand at all);
- both fallible reads plus the fallible write (extension word,
  destination read, destination write) are each confirmed
  independently;
- a full four-quadrant V/C (borrow/overflow) boundary matrix is
  confirmed;
- non-collision is confirmed against R0109's own read direction and
  every other prior SUB addressing-mode mechanism's own write/Dn,Dn
  form, plus SUBA.L's own opmode-111 shape.

---

# 10. Observable Result

Given `SUB.L D1,(0x0100).W` at `pc=0x10` with `D1=5` and
Memory[0x100..0x103]=12, Memory[0x100..0x103] becomes `7`, `D1` stays
unchanged, and `pc` advances by exactly 4.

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

As R0001-R0109: all acceptance criteria satisfied, validation evidence
recorded, documentation updated, all deliverables committed.

---

# 14. Out of Scope

`SUB.B/W (xxx).W,Dn` / `SUB.B/W Dn,(xxx).W` (byte/word waves). Every
other SUB addressing-mode mechanism beyond Absolute Short. CMP/AND/
OR/EOR's own `<ea>` support. Every other non-MOVE/non-ADD instruction
family's own addressing-mode support. JMP, JSR. No odd-address
checking. No change to `am_machine_step`/`am_machine.c`/
`am_machine.h`/`am_memory.*`. No interrupts, DMA, bus arbitration, or
cycle timing. No historical Amiga memory map. No Machine Bus. No
Raspberry Pi 4 / bare-metal target work.

---

# 15. Next Release

Not prescribed by this document. The natural candidate is `SUB.B/W
(xxx).W,Dn` (Absolute Short's own byte/word read-direction wave,
mirroring ADD's own R0077), followed by `SUB.B/W Dn,(xxx).W` (the
write wave), closing SUB's own Absolute Short mechanism entirely. The
choice is made by that Release's own Research and Release Planning.

---

# 16. Release Directory Structure

```
releases/
└── R0110_CPU_Sub_Absolute_Short_Write/
    ├── R0110_CPU_Sub_Absolute_Short_Write.md   (this document)
    ├── specs/
    │   ├── sub_dn_aw_semantics.md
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
