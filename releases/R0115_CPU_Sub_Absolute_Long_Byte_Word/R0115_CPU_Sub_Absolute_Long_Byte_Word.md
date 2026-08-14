# Release R0115
## CPU Sub: Absolute Long Byte/Word

**Release ID:** R0115
**Status:** FROZEN (2026-08-14 — Host-Side validation confirmed on Debian ARM64)
**Milestone:** CPU Architecture
**Manifest Version:** 1.3
**Roadmap Version:** 1.3

---

# 1. Purpose

R0115 decodes and executes `SUB.B (xxx).L,Dn` and `SUB.W (xxx).L,Dn`
— Absolute Long's own byte/word second wave for the READ direction,
mirroring R0089's/R0092's/R0097's/R0101's/R0107's/R0111's own
analogous byte/word waves for the prior six mechanisms, and ADD's own
R0080 establishment pattern.

---

# 2. Architectural Rationale

Same `0xF1FF` MASK shape as R0113's own `.L` form. Opmode field's own
top nibble changes: `000`=byte, `001`=word (vs `010`=long, R0113),
ea-mode/sub-mode stay `111`/`001` (absolute long). `MATCH = 0x9039`
(byte, from R0113's own `0x90B9`, subtracting the `010` opmode's own
`0x80` contribution) and `MATCH = 0x9079` (word, `+0x40`). Cross-
checked against R0114's own write-direction finding (`0x9039 +
6*0x40 = 0x91B9`, matching R0114's own MATCH exactly).

**No new ADR is introduced** — the 114th consecutive Release reaching
this determination.

No register operand at all, no A7 involvement whatsoever, at either
size — the same by-construction reason as R0113's own `.L` finding.
Genuine narrow reads (`m68ki_read_8`/`_16`), re-confirmed not assumed.

`tests/machine/test_cpu_sub.c` is **extended in place** with 28 new
tests (14 per size), adapting ADD's own R0080 test template (a leaner
economy than R0111's own byte/word wave — no separate zero-address/
sign-extension tests needed, since Absolute Long already established
those facts at R0113/R0114 and byte/word narrows only the access
width, not the address-computation formula).

All 28 new tests passed on the first full build/test run — zero
test-authoring bugs.

---

# 3. Engineering Goal

Extend the opcode dispatch table with two handlers (byte and word
sizes, read direction) that each read a 32-bit extension value
directly as the effective address (no sign-extension, no base
register at all), read a narrow value from that address, and subtract
it from a destination Dn's own low byte/word.

---

# 4. Scope

### Included

- `AM_CPU_OPCODE_SUB_B_AL_DN_MASK`/`MATCH` and
  `AM_CPU_OPCODE_SUB_W_AL_DN_MASK`/`MATCH` — public constants
- `handle_sub_b_al_dn`, `handle_sub_w_al_dn` — two new private handlers
- Two new table rows in `k_opcode_table` (now two hundred and
  twenty-three entries)
- Host-Side Automated Validation: 28 new tests / 50 new checks added
  to `tests/machine/test_cpu_sub.c` (extended, not forked)

### Excluded

- `SUB.B/W Dn,(xxx).L` (the byte/word write-direction wave, closing
  Absolute Long entirely)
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

R0089 (frozen) — SUB's own byte/word narrow-read finding and CCR
formula. R0113 (frozen) — SUB's own Absolute Long address-computation
machinery, reused unchanged. ADD's own R0080 (frozen) — the identical
opmode-weight-subtraction MATCH derivation for a sibling mnemonic.

---

# 6. Inputs

- Aminds Development Manifest v1.3
- Aminds Strategic Roadmap v1.3
- The cached Musashi opcode-table source (`m68k_in.c`) — the general
  `sub 8/16 er .` catch-all rows' own allowed-ea legend (`L` confirms
  absolute long as a legal source class at these sizes too)

---

# 7. Outputs

- Two new table entries correctly decoding `SUB.B (xxx).L,Dn` and
  `SUB.W (xxx).L,Dn`, including correct `pc+=6` advancement, the
  direct (non-sign-extended) 32-bit address, genuine narrow reads, and
  a non-collision proof against SUB.L (xxx).L,Dn (R0113), SUB.L
  (xxx).W,Dn (R0109), and SUB.B/W (An),Dn (R0089)
- `tests/machine/test_cpu_sub.c` extended with 28 new tests / 50 new
  checks (1813 total in this suite)
- SUB's own Absolute Long mechanism now complete at all three sizes
  for the READ direction; write direction's own byte/word wave remains

---

# 8. Deliverables

```
include/aminds/
    am_cpu.h      (add SUB_B_AL_DN/SUB_W_AL_DN opcode constants)

src/machine/
    am_cpu.c      (add handle_sub_b_al_dn, handle_sub_w_al_dn, 2 table rows)

tests/machine/
    test_cpu_sub.c   (sub_b_al_opcode()/sub_w_al_opcode() helpers,
                       28 new test functions, updated main())
```

No new ADR. `src/machine/am_machine.c`, `include/aminds/am_machine.h`,
`include/aminds/am_status.h`, `include/aminds/am_memory.h`/`.c`,
`CMakeLists.txt`, and every other pre-R0115 test file are explicitly
NOT in this list.

---

# 9. Acceptance Criteria

R0115 is considered complete when:

- `aminds_machine` and all twenty test executables build successfully
  under the same warnings-as-errors configuration established in
  R0001;
- every check in `test_cpu_sub` (1813 checks, including R0011's/
  R0014's/R0087's-R0102's/R0105's-R0114's own 1763 unchanged) passes;
- all other prior test suites continue to pass unchanged;
- `git diff --stat` on every other pre-R0115 test file shows zero
  changes;
- `check_no_dynamic_allocation.sh` passes;
- `git diff` on `src/machine/am_machine.c`, `include/aminds/am_machine.h`,
  `include/aminds/am_status.h`, `include/aminds/am_memory.h`/`.c`, and
  `CMakeLists.txt` is empty;
- narrow reads are confirmed genuine (destination's own upper bits
  preserved) at both sizes;
- full isolation confirms A registers/usp/ssp are completely untouched
  at both sizes — no register operand at all;
- both fallible reads (address word, effective address) are confirmed
  independently at both sizes;
- a representative V/C (borrow/overflow) boundary case is confirmed at
  both sizes;
- non-collision is confirmed against SUB.L (xxx).L,Dn (R0113, the same
  ea-mode/sub-mode at a different opmode), SUB.L (xxx).W,Dn (R0109,
  the same opmode at a different sub-mode), and SUB.B/W (An),Dn
  (R0089, the same opmode at a different ea-mode).

---

# 10. Observable Result

Given `SUB.B (0x00000100).L,D1` at `pc=0x10` with `D1=20` and
Memory[0x100]=8, `D1`'s own low byte becomes `12`, and `pc` advances
by exactly 6.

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

As R0001-R0114: all acceptance criteria satisfied, validation evidence
recorded, documentation updated, all deliverables committed.

---

# 14. Out of Scope

`SUB.B/W Dn,(xxx).L` (the byte/word write-direction wave). Every other
SUB addressing-mode mechanism beyond Absolute Long. CMP/AND/OR/EOR's
own `<ea>` support. Every other non-MOVE/non-ADD instruction family's
own addressing-mode support. JMP, JSR. No odd-address checking. No
change to `am_machine_step`/`am_machine.c`/`am_machine.h`/
`am_memory.*`. No interrupts, DMA, bus arbitration, or cycle timing.
No historical Amiga memory map. No Machine Bus. No Raspberry Pi 4 /
bare-metal target work.

---

# 15. Next Release

Not prescribed by this document. The natural candidate is `SUB.B/W
Dn,(xxx).L` (Absolute Long's own byte/word write-direction wave,
combining R0114's own read-modify-write shape with this Release's own
narrow-read/write finding), closing SUB's own Absolute Long mechanism
entirely at all three sizes, both directions — the SEVENTH of SUB's
own ten mechanisms to reach full completion. The choice is made by
that Release's own Research and Release Planning.

---

# 16. Release Directory Structure

```
releases/
└── R0115_CPU_Sub_Absolute_Long_Byte_Word/
    ├── R0115_CPU_Sub_Absolute_Long_Byte_Word.md   (this document)
    ├── specs/
    │   ├── sub_al_dn_semantics_bw.md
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
