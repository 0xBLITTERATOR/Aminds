# Release R0101
## CPU Sub: Displacement Byte/Word

**Release ID:** R0101
**Status:** FROZEN (2026-08-14 — Host-Side validation confirmed on Debian ARM64)
**Milestone:** CPU Architecture
**Manifest Version:** 1.3
**Roadmap Version:** 1.3

---

# 1. Purpose

R0101 decodes and executes `SUB.B (d16,An),Dn` and `SUB.W (d16,An),Dn`
— Displacement's own byte/word second wave for the READ direction,
mirroring ADD's own R0071 establishment pattern.

---

# 2. Architectural Rationale

Same `0xF1F8` MASK shape as every SUB row so far — opmode field's own
top nibble changes: `000`=byte, `001`=word (vs `010`=long, R0099),
ea-mode stays `101` (displacement). `MATCH = 0x9028` (byte, from
R0089's own `0x9010`) and `MATCH = 0x9068` (word, from R0089's own
`0x9050`) — the established `+0x18` ea-mode step R0099 already used.

**No new ADR is introduced** — the 100th consecutive Release reaching
this determination.

Genuine narrow reads at the extension-word-derived effective address,
re-confirmed via Musashi's own C decode logic (not a wider read masked
down), mirroring R0089's own byte/word finding for plain indirect
exactly.

`tests/machine/test_cpu_sub.c` is **extended in place** with 42 new
tests.

One test-authoring bug was found and fixed during Gate 4 (see
`tests/README.md`) — a destination/source operand-order mistake in the
V/C overflow boundary tests, not a defect in either handler.

---

# 3. Engineering Goal

Extend the opcode dispatch table with two handlers (byte and word
sizes, read direction) that fetch a 16-bit signed displacement
extension word, add it to a base address register, genuinely-narrow-
read from the resulting effective address, and subtract the fetched
value from a destination Dn.

---

# 4. Scope

### Included

- `AM_CPU_OPCODE_SUB_B_DI_DN_MASK`/`MATCH`,
  `AM_CPU_OPCODE_SUB_W_DI_DN_MASK`/`MATCH` — public constants
- `handle_sub_b_di_dn`, `handle_sub_w_di_dn` — two new private handlers
- Two new table rows in `k_opcode_table` (now two hundred and one
  entries)
- Host-Side Automated Validation: 42 new tests / 84 new checks added
  to `tests/machine/test_cpu_sub.c` (extended, not forked)

### Excluded

- `SUB.B/W Dn,(d16,An)` (the byte/word write-direction wave)
- Every other SUB addressing-mode mechanism beyond Displacement
  (Indexed, Absolute Short, Absolute Long, PC-relative Displacement,
  PC-relative Indexed, Immediate)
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
- The architecture-review-proposed EA abstraction, PC/transient-state
  restructuring, and `set_nz_flags` size parameterization — all three
  deferred per the 2026-08-14 architecture review

---

# 5. Dependencies

R0089 (frozen) — the SUB.B/W CCR formula and byte/word MATCH
derivation precedent for plain indirect. R0099 (frozen) — the
extension-word-fetch mechanics. R0071 (frozen, ADD) — the identical
`+0x18` ea-mode MATCH derivation precedent.

---

# 6. Inputs

- Aminds Development Manifest v1.3
- Aminds Strategic Roadmap v1.3
- The cached Musashi opcode-table source (`m68k_in.c`) — the general
  `sub 8/16 er .` catch-all rows' own allowed-ea legend (`D` confirms
  `(d16,An)` as a legal source class at these sizes too)

---

# 7. Outputs

- Two new table entries correctly decoding `SUB.B (d16,An),Dn` and
  `SUB.W (d16,An),Dn`, including correct `pc+=4` advancement at both
  sizes, and a non-collision proof against SUB.L (d16,An),Dn, SUB.B/W
  (An),Dn, and SUBA.L
- `tests/machine/test_cpu_sub.c` extended with 42 new tests / 84 new
  checks (1057 total in this suite)
- SUB's own Displacement mechanism now complete at all three sizes for
  the READ direction; only the byte/word WRITE wave remains

---

# 8. Deliverables

```
include/aminds/
    am_cpu.h      (add SUB_B_DI_DN, SUB_W_DI_DN opcode constants)

src/machine/
    am_cpu.c      (add handle_sub_b_di_dn, handle_sub_w_di_dn, 2 table rows)

tests/machine/
    test_cpu_sub.c   (extended: sub_b_di_opcode()/sub_w_di_opcode()
                       helpers, 42 new test functions, updated main())
```

No new ADR. `src/machine/am_machine.c`, `include/aminds/am_machine.h`,
`include/aminds/am_status.h`, `include/aminds/am_memory.h`/`.c`, and
every other pre-R0101 test file are explicitly NOT in this list.

---

# 9. Acceptance Criteria

R0101 is considered complete when:

- `aminds_machine` and all twenty test executables build successfully
  under the same warnings-as-errors configuration established in
  R0001;
- every check in `test_cpu_sub` (1057 checks, including R0011's/
  R0014's/R0087's-R0100's own 973 unchanged) passes;
- all other prior test suites continue to pass unchanged;
- `git diff --stat` on every other pre-R0101 test file shows zero
  changes;
- `check_no_dynamic_allocation.sh` passes;
- `git diff` on `src/machine/am_machine.c`, `include/aminds/am_machine.h`,
  `include/aminds/am_status.h`, and `include/aminds/am_memory.h`/`.c`
  is empty;
- sign-extension of a negative displacement is confirmed at both
  sizes;
- both fallible reads (extension word, source) tested independently
  per size;
- full A7/usp/ssp aliasing is confirmed in both privilege modes, with
  no auto-modify side effect;
- a full four-quadrant V/C (borrow/overflow) boundary matrix is
  confirmed per size;
- non-collision is confirmed against SUB.L (d16,An),Dn (R0099), SUB.B/W
  (An),Dn (R0089), a byte-vs-word cross-check, and SUBA.L's own
  opmode-111 shape.

---

# 10. Observable Result

Given `SUB.B (4,A0),D1` at `pc=0x10` with `A0=0x100`, `D1=20`, and
Memory[0x104]=10, `D1`'s low byte becomes `10`, `A0` stays `0x100`,
and `pc` advances by exactly 4.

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

As R0001-R0100: all acceptance criteria satisfied, validation evidence
recorded, documentation updated, all deliverables committed.

---

# 14. Out of Scope

`SUB.B/W Dn,(d16,An)` (byte/word write wave). Every other SUB
addressing-mode mechanism beyond Displacement. CMP/AND/OR/EOR's own
`<ea>` support. Every other non-MOVE/non-ADD instruction family's own
addressing-mode support. JMP, JSR. No odd-address checking. No change
to `am_machine_step`/`am_machine.c`/`am_machine.h`/`am_memory.*`. No
interrupts, DMA, bus arbitration, or cycle timing. No historical Amiga
memory map. No Machine Bus. No Raspberry Pi 4 / bare-metal target
work. The architecture-review-proposed EA abstraction, PC/transient-
state restructuring, and `set_nz_flags` size parameterization (all
deferred with named triggers).

---

# 15. Next Release

Not prescribed by this document. The natural candidate is
`SUB.B/W Dn,(d16,An)` (the byte/word write-direction wave, closing
SUB's own Displacement mechanism entirely — the FOURTH SUB mechanism
to reach full completion — mirroring ADD's own R0071's write-direction
counterpart). The choice is made by that Release's own Research and
Release Planning.

---

# 16. Release Directory Structure

```
releases/
└── R0101_CPU_Sub_Displacement_Byte_Word/
    ├── R0101_CPU_Sub_Displacement_Byte_Word.md   (this document)
    ├── specs/
    │   ├── sub_di_dn_semantics_bw.md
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
