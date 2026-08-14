# Release R0116
## CPU Sub: Absolute Long Write Byte/Word

**Release ID:** R0116
**Status:** FROZEN (2026-08-14 — Host-Side validation confirmed on Debian ARM64)
**Milestone:** CPU Architecture
**Manifest Version:** 1.3
**Roadmap Version:** 1.3

---

# 1. Purpose

R0116 decodes and executes `SUB.B Dn,(xxx).L` and `SUB.W Dn,(xxx).L`
— Absolute Long's own byte/word second wave for the WRITE direction,
mirroring R0090's/R0094's/R0098's/R0102's/R0108's/R0112's own
analogous byte/word waves for the prior mechanisms' own write
direction. **WITH THIS PAIR, SUB's own Absolute Long mechanism
reaches 100% COMPLETION at all three sizes, both directions** — the
SEVENTH SUB addressing-mode mechanism to reach that state.

---

# 2. Architectural Rationale

Same `0xF1FF` MASK shape as R0114's own `.L` write form. Opmode
field's own top nibble changes: `100`=byte, `101`=word (vs `110`=long,
R0114), ea-mode/sub-mode stay `111`/`001`. `MATCH = 0x9139` (byte,
from R0114's own `0x91B9`, the identical `0x40`-per-opmode-step
arithmetic) and `MATCH = 0x9179` (word).

**No new ADR is introduced** — the 115th consecutive Release reaching
this determination.

This Release combines R0114's own address-word-first read-modify-
write ordering (no base register at all) with R0090's own narrow-
width write-direction shape — a data-flow-level composition of two
already-proven mechanisms.

`tests/machine/test_cpu_sub.c` is **extended in place** with 24 new
tests (12 per size), adapting ADD's own R0080 write-direction test
template.

All 24 new tests passed on the first full build/test run — zero
test-authoring bugs.

---

# 3. Engineering Goal

Extend the opcode dispatch table with two handlers (byte and word
sizes, write direction) that each read a 32-bit extension value
directly as the effective address (no sign-extension, no base
register at all), read the destination's own old narrow value from
that address, subtract a source Dn's own low byte/word from it, and
write the difference back to that same address.

---

# 4. Scope

### Included

- `AM_CPU_OPCODE_SUB_B_DN_AL_MASK`/`MATCH` and
  `AM_CPU_OPCODE_SUB_W_DN_AL_MASK`/`MATCH` — public constants
- `handle_sub_b_dn_al`, `handle_sub_w_dn_al` — two new private handlers
- Two new table rows in `k_opcode_table` (now two hundred and
  twenty-five entries)
- Host-Side Automated Validation: 24 new tests / 42 new checks added
  to `tests/machine/test_cpu_sub.c` (extended, not forked)

### Excluded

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

R0090 (frozen) — SUB's own byte/word write-direction narrow read-
modify-write finding and CCR formula. R0114 (frozen) — SUB's own
Absolute Long write-direction ordering and no-base-register address
computation, reused unchanged.

---

# 6. Inputs

- Aminds Development Manifest v1.3
- Aminds Strategic Roadmap v1.3
- The cached Musashi opcode-table source (`m68k_in.c`) — the general
  `sub 8/16 re .` catch-all rows' own allowed-ea legend (`L` confirms
  absolute long as a legal destination class too)

---

# 7. Outputs

- Two new table entries correctly decoding `SUB.B Dn,(xxx).L` and
  `SUB.W Dn,(xxx).L`, including correct `pc+=6` advancement, the
  direct (non-sign-extended) 32-bit address, the narrow read-modify-
  write shape, and a non-collision proof against SUB.L Dn,(xxx).L
  (R0114) and SUB.B/W Dn,(An) (R0090)
- `tests/machine/test_cpu_sub.c` extended with 24 new tests / 42 new
  checks (1855 total in this suite)
- **SUB's own Absolute Long mechanism reaches 100% completion at all
  three sizes, both directions** — the SEVENTH of SUB's own ten
  mechanisms to reach that state

---

# 8. Deliverables

```
include/aminds/
    am_cpu.h      (add SUB_B_DN_AL/SUB_W_DN_AL opcode constants)

src/machine/
    am_cpu.c      (add handle_sub_b_dn_al, handle_sub_w_dn_al, 2 table rows)

tests/machine/
    test_cpu_sub.c   (sub_b_dn_al_opcode()/sub_w_dn_al_opcode()
                       helpers, 24 new test functions, updated main())
```

No new ADR. `src/machine/am_machine.c`, `include/aminds/am_machine.h`,
`include/aminds/am_status.h`, `include/aminds/am_memory.h`/`.c`,
`CMakeLists.txt`, and every other pre-R0116 test file are explicitly
NOT in this list.

---

# 9. Acceptance Criteria

R0116 is considered complete when:

- `aminds_machine` and all twenty test executables build successfully
  under the same warnings-as-errors configuration established in
  R0001;
- every check in `test_cpu_sub` (1855 checks, including R0011's/
  R0014's/R0087's-R0102's/R0105's-R0115's own 1813 unchanged) passes;
- all other prior test suites continue to pass unchanged;
- `git diff --stat` on every other pre-R0116 test file shows zero
  changes;
- `check_no_dynamic_allocation.sh` passes;
- `git diff` on `src/machine/am_machine.c`, `include/aminds/am_machine.h`,
  `include/aminds/am_status.h`, `include/aminds/am_memory.h`/`.c`, and
  `CMakeLists.txt` is empty;
- narrow-width correctness (destination's own upper bits preserved) is
  confirmed at both sizes;
- full isolation confirms A registers/usp/ssp are completely untouched
  at both sizes — no register operand at all;
- both fallible reads (address word, destination read) are confirmed
  independently at both sizes;
- a representative N-set and X-mirrors-C boundary case is confirmed at
  both sizes;
- non-collision is confirmed against SUB.L Dn,(xxx).L (R0114, the same
  ea-mode/sub-mode at a different opmode) and SUB.B/W Dn,(An) (R0090,
  the same opmode at a different ea-mode).

---

# 10. Observable Result

Given `SUB.B D1,(0x00000100).L` at `pc=0x10` with `D1=5` and
Memory[0x100]=12, Memory[0x100] becomes `7`, `D1` stays unchanged, and
`pc` advances by exactly 6.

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

As R0001-R0115: all acceptance criteria satisfied, validation evidence
recorded, documentation updated, all deliverables committed.

---

# 14. Out of Scope

Every other SUB addressing-mode mechanism beyond Absolute Long. CMP/
AND/OR/EOR's own `<ea>` support. Every other non-MOVE/non-ADD
instruction family's own addressing-mode support. JMP, JSR. No
odd-address checking. No change to `am_machine_step`/`am_machine.c`/
`am_machine.h`/`am_memory.*`. No interrupts, DMA, bus arbitration, or
cycle timing. No historical Amiga memory map. No Machine Bus. No
Raspberry Pi 4 / bare-metal target work.

---

# 15. Next Release

Not prescribed by this document. With SUB's own Absolute Long
mechanism now 100% complete, the natural candidate is SUB's own
EIGHTH mechanism — PC-relative Displacement (`SUB.L (d16,PC),Dn`),
mirroring ADD's own R0081 establishment pattern. This mechanism has NO
write direction on real hardware (PC-relative addressing cannot be a
destination), so this transition is also the natural point to confirm
that fact fresh via the cached Musashi source before any code is
written. The choice is made by that Release's own Research and
Release Planning.

---

# 16. Release Directory Structure

```
releases/
└── R0116_CPU_Sub_Absolute_Long_Write_Byte_Word/
    ├── R0116_CPU_Sub_Absolute_Long_Write_Byte_Word.md   (this document)
    ├── specs/
    │   ├── sub_dn_al_semantics_bw.md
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
