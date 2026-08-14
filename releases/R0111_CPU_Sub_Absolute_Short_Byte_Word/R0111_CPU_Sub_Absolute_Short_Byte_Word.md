# Release R0111
## CPU Sub: Absolute Short Byte/Word

**Release ID:** R0111
**Status:** FROZEN (2026-08-14 — Host-Side validation confirmed on Debian ARM64)
**Milestone:** CPU Architecture
**Manifest Version:** 1.3
**Roadmap Version:** 1.3

---

# 1. Purpose

R0111 decodes and executes `SUB.B (xxx).W,Dn` and `SUB.W (xxx).W,Dn`
— Absolute Short's own byte/word second wave for the READ direction,
mirroring R0089's/R0092's/R0097's/R0101's/R0107's own analogous
byte/word waves for the prior five mechanisms, and ADD's own R0077
establishment pattern.

---

# 2. Architectural Rationale

Same `0xF1FF` MASK shape as R0109's own `.L` form. Opmode field's own
top nibble changes: `000`=byte, `001`=word (vs `010`=long, R0109),
ea-mode/sub-mode stay `111`/`000` (absolute short). `MATCH = 0x9038`
(byte, from R0109's own `0x90B8`, subtracting the `010` opmode's own
`0x80` contribution) and `MATCH = 0x9078` (word, adding back `0x40`
for opmode `001`). Cross-checked against R0089's own AI-mode finding
(`0x9090` [long] − `0x80` = `0x9010` [byte], matching
`AM_CPU_OPCODE_SUB_B_AI_DN_MATCH` exactly) — the same arithmetic,
independently confirmed at a different ea-mode.

**No new ADR is introduced** — the 110th consecutive Release reaching
this determination.

No register operand at all, no A7 involvement whatsoever, at either
size — the same third reason as R0109's own `.L` finding. Genuine
narrow reads (`m68ki_read_8`/`_16`), re-confirmed not assumed.

`tests/machine/test_cpu_sub.c` is **extended in place** with 38 new
tests (19 per size), adapting R0109's own 22-test template to the
narrower byte/word economy already established at R0101 (Displacement
byte/word read).

All 38 new tests passed on the first full build/test run — zero
test-authoring bugs.

---

# 3. Engineering Goal

Extend the opcode dispatch table with two handlers (byte and word
sizes, read direction) that each fetch a 16-bit extension word,
sign-extend it directly to a 32-bit effective address (no base
register at all), read a narrow value from that address, and subtract
it from a destination Dn's own low byte/word.

---

# 4. Scope

### Included

- `AM_CPU_OPCODE_SUB_B_AW_DN_MASK`/`MATCH` and
  `AM_CPU_OPCODE_SUB_W_AW_DN_MASK`/`MATCH` — public constants
- `handle_sub_b_aw_dn`, `handle_sub_w_aw_dn` — two new private handlers
- Two new table rows in `k_opcode_table` (now two hundred and
  seventeen entries)
- Host-Side Automated Validation: 38 new tests / 72 new checks added
  to `tests/machine/test_cpu_sub.c` (extended, not forked)

### Excluded

- `SUB.B/W Dn,(xxx).W` (the byte/word write-direction wave, closing
  Absolute Short entirely)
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

R0089 (frozen) — SUB's own byte/word narrow-read finding and CCR
formula. R0109 (frozen) — SUB's own Absolute Short address-computation
machinery, reused unchanged. ADD's own R0077 (frozen) — the identical
opmode-weight-subtraction MATCH derivation for a sibling mnemonic.

---

# 6. Inputs

- Aminds Development Manifest v1.3
- Aminds Strategic Roadmap v1.3
- The cached Musashi opcode-table source (`m68k_in.c`) — the general
  `sub 8/16 er .` catch-all rows' own allowed-ea legend (`W` confirms
  absolute short as a legal source class at these sizes too)

---

# 7. Outputs

- Two new table entries correctly decoding `SUB.B (xxx).W,Dn` and
  `SUB.W (xxx).W,Dn`, including correct `pc+=4` advancement, sign-
  extension of the extension word, genuine narrow reads, and a
  non-collision proof against SUB.L (xxx).W,Dn (R0109) and SUB.B/W
  (An),Dn (R0089)
- `tests/machine/test_cpu_sub.c` extended with 38 new tests / 72 new
  checks (1601 total in this suite)
- SUB's own Absolute Short mechanism now complete at all three sizes
  for the READ direction; write direction's own byte/word wave remains

---

# 8. Deliverables

```
include/aminds/
    am_cpu.h      (add SUB_B_AW_DN/SUB_W_AW_DN opcode constants)

src/machine/
    am_cpu.c      (add handle_sub_b_aw_dn, handle_sub_w_aw_dn, 2 table rows)

tests/machine/
    test_cpu_sub.c   (sub_b_aw_opcode()/sub_w_aw_opcode() helpers,
                       38 new test functions, updated main())
```

No new ADR. `src/machine/am_machine.c`, `include/aminds/am_machine.h`,
`include/aminds/am_status.h`, `include/aminds/am_memory.h`/`.c`,
`CMakeLists.txt`, and every other pre-R0111 test file are explicitly
NOT in this list.

---

# 9. Acceptance Criteria

R0111 is considered complete when:

- `aminds_machine` and all twenty test executables build successfully
  under the same warnings-as-errors configuration established in
  R0001;
- every check in `test_cpu_sub` (1601 checks, including R0011's/
  R0014's/R0087's-R0102's/R0105's-R0110's own 1529 unchanged) passes;
- all other prior test suites continue to pass unchanged;
- `git diff --stat` on every other pre-R0111 test file shows zero
  changes;
- `check_no_dynamic_allocation.sh` passes;
- `git diff` on `src/machine/am_machine.c`, `include/aminds/am_machine.h`,
  `include/aminds/am_status.h`, `include/aminds/am_memory.h`/`.c`, and
  `CMakeLists.txt` is empty;
- sign-extension of a high-bit-set extension word is confirmed at both
  sizes (proven via a directed out-of-range failure);
- a zero extension word is confirmed to correctly address address 0 at
  both sizes;
- narrow reads are confirmed genuine (destination's own upper bits
  preserved) at both sizes;
- full isolation confirms EVERY register is completely untouched at
  both sizes — no register operand at all;
- both fallible reads (extension word, effective address) are
  confirmed independently at both sizes;
- a four-quadrant V/C (borrow/overflow) boundary matrix is confirmed
  at both sizes;
- non-collision is confirmed against SUB.L (xxx).W,Dn (R0109, the same
  ea-mode/sub-mode at a different opmode) and SUB.B/W (An),Dn (R0089,
  the same opmode at a different ea-mode).

---

# 10. Observable Result

Given `SUB.B (0x0100).W,D1` at `pc=0x10` with `D1=20` and
Memory[0x100]=8, `D1`'s own low byte becomes `12`, and `pc` advances
by exactly 4.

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

As R0001-R0110: all acceptance criteria satisfied, validation evidence
recorded, documentation updated, all deliverables committed.

---

# 14. Out of Scope

`SUB.B/W Dn,(xxx).W` (the byte/word write-direction wave). Every other
SUB addressing-mode mechanism beyond Absolute Short. CMP/AND/OR/EOR's
own `<ea>` support. Every other non-MOVE/non-ADD instruction family's
own addressing-mode support. JMP, JSR. No odd-address checking. No
change to `am_machine_step`/`am_machine.c`/`am_machine.h`/
`am_memory.*`. No interrupts, DMA, bus arbitration, or cycle timing.
No historical Amiga memory map. No Machine Bus. No Raspberry Pi 4 /
bare-metal target work.

---

# 15. Next Release

Not prescribed by this document. The natural candidate is `SUB.B/W
Dn,(xxx).W` (Absolute Short's own byte/word write-direction wave,
combining R0110's own read-modify-write shape with this Release's own
narrow-read/write finding), closing SUB's own Absolute Short mechanism
entirely at all three sizes, both directions — the SIXTH of SUB's own
ten mechanisms to reach full completion. The choice is made by that
Release's own Research and Release Planning.

---

# 16. Release Directory Structure

```
releases/
└── R0111_CPU_Sub_Absolute_Short_Byte_Word/
    ├── R0111_CPU_Sub_Absolute_Short_Byte_Word.md   (this document)
    ├── specs/
    │   ├── sub_aw_dn_semantics_bw.md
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
