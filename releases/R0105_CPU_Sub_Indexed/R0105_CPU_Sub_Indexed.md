# Release R0105
## CPU Sub: Indexed

**Release ID:** R0105
**Status:** FROZEN (2026-08-14 — Host-Side validation confirmed on Debian ARM64)
**Milestone:** CPU Architecture
**Manifest Version:** 1.3
**Roadmap Version:** 1.3

---

# 1. Purpose

R0105 decodes and executes `SUB.L (d8,An,Xn),Dn` — the FIFTH of SUB's
own ten addressing-mode mechanisms (Indexed), mirroring ADD's own
R0072 establishment pattern (itself mirroring MOVE's own R0041).
Deliberately scoped to `.L` only, read direction only.

---

# 2. Architectural Rationale

Same `0xF1F8` MASK shape as every SUB row so far; only the effective-
address mode field changes, from `010` (plain indirect, R0087) to
`110` (indexed). `MATCH = 0x90B0` (from `0x9090`, the identical
`+0x20` ea-mode step ADD's own R0072 used deriving `0xD0B0` from
`0xD090`).

**No new ADR is introduced** — the 104th consecutive Release reaching
this determination.

*** THE BRIEF EXTENSION WORD FORMAT — REUSED UNCHANGED FROM MOVE'S OWN
R0041/ADD'S OWN R0072 FINDING, RE-VERIFIED FRESH RATHER THAN ASSUMED
TO TRANSFER MERELY BECAUSE ALL THREE ARE "EXTENSION-WORD MECHANISMS"
***: a genuinely different shape from Displacement's own simple 16-bit
signed field. The 16-bit extension word packs four sub-fields: bit 15
= index register type (0=Dn, 1=An), bits 14-12 = index register
number, bit 11 = index size (0=sign-extended word, 1=full long), bits
7-0 = an 8-bit signed displacement. The effective address is a
three-term sum: `An + Xn(sign-extended per its own size bit) +
sign-extend(d8)`.

`read_address_register` is reused unchanged for BOTH the base register
AND (when the index type bit selects an address register) the index
register itself — confirming this helper is reusable even when called
twice in the same handler for two different register roles, now
confirmed for SUB (already confirmed for ADD at R0072).

`tests/machine/test_cpu_sub.c` is **extended in place** with 26 new
tests.

All 26 new tests passed on the first full build/test run — zero
test-authoring bugs.

---

# 3. Engineering Goal

Extend the opcode dispatch table with one handler (`.L` size, read
direction) that fetches a 16-bit brief extension word, computes the
effective address as base + index + displacement, reads a 32-bit
value from that address, and subtracts it from a destination Dn.

---

# 4. Scope

### Included

- `AM_CPU_OPCODE_SUB_L_IX_DN_MASK`/`MATCH` — public constants
- `handle_sub_l_ix_dn` — one new private handler
- One new table row in `k_opcode_table` (now two hundred and eight
  entries)
- Host-Side Automated Validation: 26 new tests / 49 new checks added
  to `tests/machine/test_cpu_sub.c` (extended, not forked)

### Excluded

- `SUB.L Dn,(d8,An,Xn)` (the write-direction mirror)
- `SUB.B/W (d8,An,Xn),Dn` / `SUB.B/W Dn,(d8,An,Xn)` (the byte/word wave)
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

R0087 (frozen) — the SUB.L CCR formula. R0041 (frozen, MOVE) — the
Indexed address-computation machinery, reused directly. R0072 (frozen,
ADD) — the identical `+0x20` ea-mode MATCH derivation and the
"read_address_register reused twice, two roles" precedent.

---

# 6. Inputs

- Aminds Development Manifest v1.3
- Aminds Strategic Roadmap v1.3
- The cached Musashi opcode-table source (`m68k_in.c`) — the general
  `sub 32 er .` catch-all row's own allowed-ea legend (`X` confirms
  `(d8,An,Xn)` as a legal source class)

---

# 7. Outputs

- One new table entry correctly decoding `SUB.L (d8,An,Xn),Dn`,
  including correct `pc+=4` advancement, the three-term effective-
  address sum, index sign-extension per its own size bit, and a
  non-collision proof against SUB.L (An),Dn, SUB.L (d16,An),Dn, SUB.L
  Dn,Dn, and SUBA.L
- `tests/machine/test_cpu_sub.c` extended with 26 new tests / 49 new
  checks (1192 total in this suite)
- SUB's own Indexed mechanism established at `.L` size, read direction

---

# 8. Deliverables

```
include/aminds/
    am_cpu.h      (add SUB_L_IX_DN opcode constants)

src/machine/
    am_cpu.c      (add handle_sub_l_ix_dn, 1 table row)

tests/machine/
    test_cpu_sub.c   (extended: ix_extension_word()/sub_l_ix_opcode()
                       helpers, 26 new test functions, updated main())
```

No new ADR. `src/machine/am_machine.c`, `include/aminds/am_machine.h`,
`include/aminds/am_status.h`, `include/aminds/am_memory.h`/`.c`, and
every other pre-R0105 test file are explicitly NOT in this list.

---

# 9. Acceptance Criteria

R0105 is considered complete when:

- `aminds_machine` and all twenty test executables build successfully
  under the same warnings-as-errors configuration established in
  R0001;
- every check in `test_cpu_sub` (1192 checks, including R0011's/
  R0014's/R0087's-R0102's own 1143 unchanged) passes;
- all other prior test suites continue to pass unchanged;
- `git diff --stat` on every other pre-R0105 test file shows zero
  changes;
- `check_no_dynamic_allocation.sh` passes;
- `git diff` on `src/machine/am_machine.c`, `include/aminds/am_machine.h`,
  `include/aminds/am_status.h`, and `include/aminds/am_memory.h`/`.c`
  is empty;
- word-sized and long-sized index registers are both confirmed to
  compute the correct effective address, with the word-sized case
  confirmed to discard the index register's own upper 16 bits;
- both a data register and an address register are confirmed usable as
  the index;
- a negative 8-bit displacement is confirmed to sign-extend correctly;
- zero index and zero displacement are confirmed to behave identically
  to plain indirect at the value level;
- both fallible reads (extension word, effective address) are
  confirmed independently;
- full A7/usp/ssp aliasing is confirmed for BOTH the base role and the
  index role, in both privilege modes;
- a full four-quadrant V/C (borrow/overflow) boundary matrix is
  confirmed;
- non-collision is confirmed against SUB.L (An),Dn (R0087), SUB.L
  (d16,An),Dn (R0099), SUB.L Dn,Dn (R0011), and SUBA.L's own
  opmode-111 shape.

---

# 10. Observable Result

Given `SUB.L (4,A0,D1.L),D2` at `pc=0x10` with `A0=0x100`, `D1=8`,
`D2=30`, and Memory[0x10C..0x10F]=20, `D2` becomes `10`, `A0`/`D1`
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

As R0001-R0104: all acceptance criteria satisfied, validation evidence
recorded, documentation updated, all deliverables committed.

---

# 14. Out of Scope

`SUB.L Dn,(d8,An,Xn)` (write direction). `SUB.B/W (d8,An,Xn),Dn` /
`SUB.B/W Dn,(d8,An,Xn)` (byte/word wave). Scale factors (68020+
feature, not applicable to the plain MC68000). Every other SUB
addressing-mode mechanism beyond Indexed. CMP/AND/OR/EOR's own `<ea>`
support. Every other non-MOVE/non-ADD instruction family's own
addressing-mode support. JMP, JSR. No odd-address checking. No change
to `am_machine_step`/`am_machine.c`/`am_machine.h`/`am_memory.*`. No
interrupts, DMA, bus arbitration, or cycle timing. No historical Amiga
memory map. No Machine Bus. No Raspberry Pi 4 / bare-metal target
work.

---

# 15. Next Release

Not prescribed by this document. The natural candidate is
`SUB.L Dn,(d8,An,Xn)` (the write-direction mirror, mirroring ADD's own
R0073). The choice is made by that Release's own Research and Release
Planning.

---

# 16. Release Directory Structure

```
releases/
└── R0105_CPU_Sub_Indexed/
    ├── R0105_CPU_Sub_Indexed.md   (this document)
    ├── specs/
    │   ├── sub_ix_dn_semantics.md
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
