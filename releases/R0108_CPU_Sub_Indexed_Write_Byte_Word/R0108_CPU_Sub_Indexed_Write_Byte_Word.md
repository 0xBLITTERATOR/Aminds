# Release R0108
## CPU Sub: Indexed Write Byte/Word

**Release ID:** R0108
**Status:** FROZEN (2026-08-14 — Host-Side validation confirmed on Debian ARM64)
**Milestone:** CPU Architecture
**Manifest Version:** 1.3
**Roadmap Version:** 1.3

---

# 1. Purpose

R0108 decodes and executes `SUB.B Dn,(d8,An,Xn)` and
`SUB.W Dn,(d8,An,Xn)` — Indexed's own byte/word second wave for the
WRITE direction, mirroring R0090's/R0094's/R0098's/R0102's own
analogous byte/word waves for the prior mechanisms' own write
direction. **WITH THIS PAIR, SUB's own Indexed mechanism reaches
100% COMPLETION at all three sizes, both directions** — the FIFTH
SUB addressing-mode mechanism to reach that state (after plain
Address Register Indirect, Postincrement, Predecrement, and
Displacement).

---

# 2. Architectural Rationale

Same `0xF1F8` MASK shape as every SUB row so far. Opmode field's own
top nibble changes: `100`=byte, `101`=word (vs `110`=long, R0106),
ea-mode stays `110` (indexed). `MATCH = 0x9130` (byte, from R0090's
own `0x9110`) and `MATCH = 0x9170` (word, from R0090's own `0x9150`),
via the established `+0x20` ea-mode step R0106 already used deriving
`0x91B0` from `0x9190`.

**No new ADR is introduced** — the 107th consecutive Release reaching
this determination.

This Release combines R0106's own read-modify-write-plus-extension-
word ordering (extension word read FIRST, then the read-modify-write
at the resulting effective address) with R0090's own narrow-width
write-direction shape (genuine `m68ki_read_8`/`write_8` or `_16`
pairs, not a wider 32-bit access masked down) — a data-flow-level
composition of two already-proven mechanisms.

`tests/machine/test_cpu_sub.c` is **extended in place** with 46 new
tests (23 per size), combining R0102's own byte/word write-direction
CCR-completeness template with R0106's own Indexed-specific
structural tests (address-register-as-index, base and index left
unchanged, A7 aliasing for both roles independently).

All 46 new tests passed on the first full build/test run — zero
test-authoring bugs.

---

# 3. Engineering Goal

Extend the opcode dispatch table with two handlers (byte and word
sizes, write direction) that each fetch a 16-bit brief extension word,
compute the effective address as base + index + displacement, read
the destination's own old narrow value from that address, subtract a
source Dn's own low byte/word from it, and write the difference back
to that same address.

---

# 4. Scope

### Included

- `AM_CPU_OPCODE_SUB_B_DN_IX_MASK`/`MATCH` and
  `AM_CPU_OPCODE_SUB_W_DN_IX_MASK`/`MATCH` — public constants
- `handle_sub_b_dn_ix`, `handle_sub_w_dn_ix` — two new private handlers
- Two new table rows in `k_opcode_table` (now two hundred and thirteen
  entries)
- Host-Side Automated Validation: 46 new tests / 96 new checks added
  to `tests/machine/test_cpu_sub.c` (extended, not forked)

### Excluded

- Every other SUB addressing-mode mechanism beyond Indexed (Absolute
  Short, Absolute Long, PC-relative Displacement, PC-relative Indexed,
  Immediate)
- Scale factors beyond `*1` — the plain MC68000 has none (bits 10-8 of
  the extension word are always zero); this is a 68020+ feature,
  explicitly out of scope for this project's own MC68000 target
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

R0090 (frozen) — SUB's own byte/word write-direction narrow
read-modify-write finding and CCR formula. R0106 (frozen) — SUB's own
Indexed write-direction ordering (extension word first) and address-
computation machinery, reused unchanged. R0102 (frozen) — SUB's own
byte/word Displacement-write test template, adapted here for Indexed.

---

# 6. Inputs

- Aminds Development Manifest v1.3
- Aminds Strategic Roadmap v1.3
- The cached Musashi opcode-table source (`m68k_in.c`) — the general
  `sub 8/16 re .` catch-all rows' own allowed-ea legend (`X` confirms
  `(d8,An,Xn)` as a legal destination class too)

---

# 7. Outputs

- Two new table entries correctly decoding `SUB.B Dn,(d8,An,Xn)` and
  `SUB.W Dn,(d8,An,Xn)`, including correct `pc+=4` advancement, the
  three-term effective-address sum, the narrow read-modify-write
  shape, and a non-collision proof against SUB.B/W (d8,An,Xn),Dn
  (R0107) and SUB.B/W Dn,(An) (R0090)
- `tests/machine/test_cpu_sub.c` extended with 46 new tests / 96 new
  checks (1439 total in this suite)
- **SUB's own Indexed mechanism reaches 100% completion at all three
  sizes, both directions** — the FIFTH of SUB's own ten mechanisms to
  reach that state

---

# 8. Deliverables

```
include/aminds/
    am_cpu.h      (add SUB_B_DN_IX/SUB_W_DN_IX opcode constants)

src/machine/
    am_cpu.c      (add handle_sub_b_dn_ix, handle_sub_w_dn_ix, 2 table rows)

tests/machine/
    test_cpu_sub.c   (sub_b_dn_ix_opcode()/sub_w_dn_ix_opcode() helpers,
                       46 new test functions, updated main())
```

No new ADR. `src/machine/am_machine.c`, `include/aminds/am_machine.h`,
`include/aminds/am_status.h`, `include/aminds/am_memory.h`/`.c`,
`CMakeLists.txt`, and every other pre-R0108 test file are explicitly
NOT in this list.

---

# 9. Acceptance Criteria

R0108 is considered complete when:

- `aminds_machine` and all twenty test executables build successfully
  under the same warnings-as-errors configuration established in
  R0001;
- every check in `test_cpu_sub` (1439 checks, including R0011's/
  R0014's/R0087's-R0102's/R0105's-R0107's own 1343 unchanged) passes;
- all other prior test suites continue to pass unchanged;
- `git diff --stat` on every other pre-R0108 test file shows zero
  changes;
- `check_no_dynamic_allocation.sh` passes;
- `git diff` on `src/machine/am_machine.c`, `include/aminds/am_machine.h`,
  `include/aminds/am_status.h`, `include/aminds/am_memory.h`/`.c`, and
  `CMakeLists.txt` is empty;
- an address register is confirmed usable as the index at both sizes;
- both the base and index address registers are confirmed left
  completely unchanged at both sizes;
- all three sequential fallible Memory operations (extension word,
  destination read, destination write) are each confirmed
  independently at both sizes, including the "no genuinely separate
  write-only failure" finding restated for this Release;
- full A7/usp/ssp aliasing is confirmed for BOTH the base role and the
  index role, in both privilege modes, at both sizes;
- a four-quadrant V/C (borrow/overflow) boundary matrix is confirmed
  at both sizes;
- non-collision is confirmed against SUB.B/W (d8,An,Xn),Dn (R0107, the
  same ea-mode at a different opmode) and SUB.B/W Dn,(An) (R0090, the
  same opmode at a different ea-mode).

---

# 10. Observable Result

Given `SUB.B D1,(4,A0,D2.L)` at `pc=0x10` with `A0=0x100`, `D1=5`,
`D2=8`, and Memory[0x10C]=12, Memory[0x10C] becomes `7`, `A0`/`D1`/`D2`
stay unchanged, and `pc` advances by exactly 4.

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

As R0001-R0107: all acceptance criteria satisfied, validation evidence
recorded, documentation updated, all deliverables committed.

---

# 14. Out of Scope

Every other SUB addressing-mode mechanism beyond Indexed. Scale
factors (68020+ feature, not applicable to the plain MC68000). CMP/
AND/OR/EOR's own `<ea>` support. Every other non-MOVE/non-ADD
instruction family's own addressing-mode support. JMP, JSR. No
odd-address checking. No change to `am_machine_step`/`am_machine.c`/
`am_machine.h`/`am_memory.*`. No interrupts, DMA, bus arbitration, or
cycle timing. No historical Amiga memory map. No Machine Bus. No
Raspberry Pi 4 / bare-metal target work.

---

# 15. Next Release

Not prescribed by this document. With SUB's own Indexed mechanism now
100% complete, the natural candidate is SUB's own SIXTH mechanism —
Absolute Short (`SUB.L (xxx).W,Dn`), mirroring ADD's own R0075
establishment pattern. The choice is made by that Release's own
Research and Release Planning.

---

# 16. Release Directory Structure

```
releases/
└── R0108_CPU_Sub_Indexed_Write_Byte_Word/
    ├── R0108_CPU_Sub_Indexed_Write_Byte_Word.md   (this document)
    ├── specs/
    │   ├── sub_dn_ix_semantics_bw.md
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
