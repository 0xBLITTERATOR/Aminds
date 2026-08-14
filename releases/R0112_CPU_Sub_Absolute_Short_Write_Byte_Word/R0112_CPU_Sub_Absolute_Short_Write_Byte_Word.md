# Release R0112
## CPU Sub: Absolute Short Write Byte/Word

**Release ID:** R0112
**Status:** FROZEN (2026-08-14 — Host-Side validation confirmed on Debian ARM64)
**Milestone:** CPU Architecture
**Manifest Version:** 1.3
**Roadmap Version:** 1.3

---

# 1. Purpose

R0112 decodes and executes `SUB.B Dn,(xxx).W` and `SUB.W Dn,(xxx).W`
— Absolute Short's own byte/word second wave for the WRITE direction,
mirroring R0090's/R0094's/R0098's/R0102's/R0108's own analogous
byte/word waves for the prior mechanisms' own write direction.
**WITH THIS PAIR, SUB's own Absolute Short mechanism reaches 100%
COMPLETION at all three sizes, both directions** — the SIXTH SUB
addressing-mode mechanism to reach that state.

---

# 2. Architectural Rationale

Same `0xF1FF` MASK shape as R0110's own `.L` write form. Opmode
field's own top nibble changes: `100`=byte, `101`=word (vs `110`=long,
R0110), ea-mode/sub-mode stay `111`/`000`. `MATCH = 0x9138` (byte,
from R0110's own `0x91B8`, the identical `0x40`-per-opmode-step
arithmetic: `100`'s own contribution is `0x100`, vs `110`'s own
`0x180`, a `-0x80` step) and `MATCH = 0x9178` (word, `-0x40` step).

**No new ADR is introduced** — the 111th consecutive Release reaching
this determination.

This Release combines R0110's own extension-word-first read-modify-
write ordering (no base register at all) with R0090's own narrow-
width write-direction shape — a data-flow-level composition of two
already-proven mechanisms.

`tests/machine/test_cpu_sub.c` is **extended in place** with 40 new
tests (20 per size), combining R0102's own byte/word write-direction
CCR-completeness template with R0110's own Absolute-Short-specific
structural facts (no base register at all, sign-extension, zero
address).

All 40 new tests passed on the first full build/test run — zero
test-authoring bugs.

---

# 3. Engineering Goal

Extend the opcode dispatch table with two handlers (byte and word
sizes, write direction) that each fetch a 16-bit extension word,
sign-extend it directly to a 32-bit effective address (no base
register at all), read the destination's own old narrow value from
that address, subtract a source Dn's own low byte/word from it, and
write the difference back to that same address.

---

# 4. Scope

### Included

- `AM_CPU_OPCODE_SUB_B_DN_AW_MASK`/`MATCH` and
  `AM_CPU_OPCODE_SUB_W_DN_AW_MASK`/`MATCH` — public constants
- `handle_sub_b_dn_aw`, `handle_sub_w_dn_aw` — two new private handlers
- Two new table rows in `k_opcode_table` (now two hundred and
  nineteen entries)
- Host-Side Automated Validation: 40 new tests / 82 new checks added
  to `tests/machine/test_cpu_sub.c` (extended, not forked)

### Excluded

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

R0090 (frozen) — SUB's own byte/word write-direction narrow read-
modify-write finding and CCR formula. R0110 (frozen) — SUB's own
Absolute Short write-direction ordering and no-base-register address
computation, reused unchanged. R0102 (frozen) — SUB's own byte/word
Displacement-write test template, adapted here.

---

# 6. Inputs

- Aminds Development Manifest v1.3
- Aminds Strategic Roadmap v1.3
- The cached Musashi opcode-table source (`m68k_in.c`) — the general
  `sub 8/16 re .` catch-all rows' own allowed-ea legend (`W` confirms
  absolute short as a legal destination class too)

---

# 7. Outputs

- Two new table entries correctly decoding `SUB.B Dn,(xxx).W` and
  `SUB.W Dn,(xxx).W`, including correct `pc+=4` advancement, sign-
  extension of the extension word, the narrow read-modify-write shape,
  and a non-collision proof against SUB.B/W (xxx).W,Dn (R0111) and
  SUB.B/W Dn,(An) (R0090)
- `tests/machine/test_cpu_sub.c` extended with 40 new tests / 82 new
  checks (1683 total in this suite)
- **SUB's own Absolute Short mechanism reaches 100% completion at all
  three sizes, both directions** — the SIXTH of SUB's own ten
  mechanisms to reach that state

---

# 8. Deliverables

```
include/aminds/
    am_cpu.h      (add SUB_B_DN_AW/SUB_W_DN_AW opcode constants)

src/machine/
    am_cpu.c      (add handle_sub_b_dn_aw, handle_sub_w_dn_aw, 2 table rows)

tests/machine/
    test_cpu_sub.c   (sub_b_dn_aw_opcode()/sub_w_dn_aw_opcode()
                       helpers, 40 new test functions, updated main())
```

No new ADR. `src/machine/am_machine.c`, `include/aminds/am_machine.h`,
`include/aminds/am_status.h`, `include/aminds/am_memory.h`/`.c`,
`CMakeLists.txt`, and every other pre-R0112 test file are explicitly
NOT in this list.

---

# 9. Acceptance Criteria

R0112 is considered complete when:

- `aminds_machine` and all twenty test executables build successfully
  under the same warnings-as-errors configuration established in
  R0001;
- every check in `test_cpu_sub` (1683 checks, including R0011's/
  R0014's/R0087's-R0102's/R0105's-R0111's own 1601 unchanged) passes;
- all other prior test suites continue to pass unchanged;
- `git diff --stat` on every other pre-R0112 test file shows zero
  changes;
- `check_no_dynamic_allocation.sh` passes;
- `git diff` on `src/machine/am_machine.c`, `include/aminds/am_machine.h`,
  `include/aminds/am_status.h`, `include/aminds/am_memory.h`/`.c`, and
  `CMakeLists.txt` is empty;
- sign-extension of a high-bit-set extension word is confirmed at both
  sizes on the write direction too;
- a zero extension word is confirmed to correctly address address 0 at
  both sizes;
- full isolation confirms EVERY register is completely untouched at
  both sizes — no register operand at all;
- all three sequential fallible Memory operations (extension word,
  destination read, destination write) are each confirmed
  independently at both sizes, including the "no genuinely separate
  write-only failure" finding restated for this Release;
- a four-quadrant V/C (borrow/overflow) boundary matrix is confirmed
  at both sizes;
- non-collision is confirmed against SUB.B/W (xxx).W,Dn (R0111, the
  same ea-mode/sub-mode at a different opmode) and SUB.B/W Dn,(An)
  (R0090, the same opmode at a different ea-mode).

---

# 10. Observable Result

Given `SUB.B D1,(0x0100).W` at `pc=0x10` with `D1=5` and
Memory[0x100]=12, Memory[0x100] becomes `7`, `D1` stays unchanged, and
`pc` advances by exactly 4.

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

As R0001-R0111: all acceptance criteria satisfied, validation evidence
recorded, documentation updated, all deliverables committed.

---

# 14. Out of Scope

Every other SUB addressing-mode mechanism beyond Absolute Short. CMP/
AND/OR/EOR's own `<ea>` support. Every other non-MOVE/non-ADD
instruction family's own addressing-mode support. JMP, JSR. No
odd-address checking. No change to `am_machine_step`/`am_machine.c`/
`am_machine.h`/`am_memory.*`. No interrupts, DMA, bus arbitration, or
cycle timing. No historical Amiga memory map. No Machine Bus. No
Raspberry Pi 4 / bare-metal target work.

---

# 15. Next Release

Not prescribed by this document. With SUB's own Absolute Short
mechanism now 100% complete, the natural candidate is SUB's own
SEVENTH mechanism — Absolute Long (`SUB.L (xxx).L,Dn`), mirroring
ADD's own R0078 establishment pattern. The choice is made by that
Release's own Research and Release Planning.

---

# 16. Release Directory Structure

```
releases/
└── R0112_CPU_Sub_Absolute_Short_Write_Byte_Word/
    ├── R0112_CPU_Sub_Absolute_Short_Write_Byte_Word.md   (this document)
    ├── specs/
    │   ├── sub_dn_aw_semantics_bw.md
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
