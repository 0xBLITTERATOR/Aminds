# Release R0106
## CPU Sub: Indexed Write

**Release ID:** R0106
**Status:** FROZEN (2026-08-14 — Host-Side validation confirmed on Debian ARM64)
**Milestone:** CPU Architecture
**Manifest Version:** 1.3
**Roadmap Version:** 1.3

---

# 1. Purpose

R0106 decodes and executes `SUB.L Dn,(d8,An,Xn)` — the write-direction
mirror of R0105's own `SUB.L (d8,An,Xn),Dn`, completing SUB's Indexed
mechanism at `.L` size for both directions. Mirrors ADD's own R0073
establishment pattern (itself mirroring R0072's own read-direction
counterpart).

---

# 2. Architectural Rationale

Same `0xF1F8` MASK shape as every SUB row so far. Opmode bits 8-6
become `110` (long, `Dn,<ea>` — the same opmode value R0088's own
plain-indirect write direction uses), combined with ea-mode `110`
(Indexed, the same ea-mode value R0105 already established). `MATCH =
0x91B0` (from `0x9190`, R0088's own MATCH, via the identical `+0x20`
ea-mode step R0105 already used deriving `0x90B0` from `0x9090`).

**No new ADR is introduced** — the 105th consecutive Release reaching
this determination.

This handler is a **data-flow-level composition of two already-proven
mechanisms**: R0088's own read-modify-write shape (read the
destination's old value, compute, write the result back to that same
address) and R0105's own brief-extension-word-first ordering (fetch
the extension word before computing the effective address). Neither
mechanism itself is new; only their combination is, and the
combination introduces no new boundary, no new subsystem relationship,
and no new dispatch shape.

`tests/machine/test_cpu_sub.c` is **extended in place** with 26 new
tests, combining R0100's own CCR-completeness template (SUB's own
write-direction Displacement release) with R0105's/ADD's-R0073's own
index-specific structural tests (address-register-as-index, both base
and index left unchanged, A7 aliasing for both the base role and the
index role independently).

All 26 new tests passed on the first full build/test run — zero
test-authoring bugs.

---

# 3. Engineering Goal

Extend the opcode dispatch table with one handler (`.L` size, write
direction) that fetches a 16-bit brief extension word, computes the
effective address as base + index + displacement, reads the
destination's own old 32-bit value from that address, subtracts a
source Dn from it, and writes the difference back to that same
address.

---

# 4. Scope

### Included

- `AM_CPU_OPCODE_SUB_L_DN_IX_MASK`/`MATCH` — public constants
- `handle_sub_l_dn_ix` — one new private handler
- One new table row in `k_opcode_table` (now two hundred and nine
  entries)
- Host-Side Automated Validation: 26 new tests / 57 new checks added
  to `tests/machine/test_cpu_sub.c` (extended, not forked)

### Excluded

- `SUB.B/W (d8,An,Xn),Dn` / `SUB.B/W Dn,(d8,An,Xn)` (the byte/word
  wave, closing SUB's own Indexed mechanism)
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

R0088 (frozen) — SUB's own read-modify-write write-direction shape and
CCR formula. R0105 (frozen) — SUB's own Indexed address-computation
machinery and the "`read_address_register` reused twice, two roles"
precedent, both reused unchanged. R0073 (frozen, ADD) — the identical
`+0x20` ea-mode MATCH derivation for the write-direction case.

---

# 6. Inputs

- Aminds Development Manifest v1.3
- Aminds Strategic Roadmap v1.3
- The cached Musashi opcode-table source (`m68k_in.c`) — the general
  `sub 32 re .` catch-all row's own allowed-ea legend (`X` confirms
  `(d8,An,Xn)` as a legal destination class too)

---

# 7. Outputs

- One new table entry correctly decoding `SUB.L Dn,(d8,An,Xn)`,
  including correct `pc+=4` advancement, the three-term effective-
  address sum, index sign-extension per its own size bit, the
  read-modify-write shape, and a non-collision proof against SUB.L
  (d8,An,Xn),Dn (R0105), SUB.L Dn,(An) (R0088), and SUBA.L
- `tests/machine/test_cpu_sub.c` extended with 26 new tests / 57 new
  checks (1249 total in this suite)
- SUB's own Indexed mechanism established at `.L` size, BOTH
  directions

---

# 8. Deliverables

```
include/aminds/
    am_cpu.h      (add SUB_L_DN_IX opcode constants)

src/machine/
    am_cpu.c      (add handle_sub_l_dn_ix, 1 table row)

tests/machine/
    test_cpu_sub.c   (sub_l_dn_ix_opcode() helper, 26 new test
                       functions, updated main())
```

No new ADR. `src/machine/am_machine.c`, `include/aminds/am_machine.h`,
`include/aminds/am_status.h`, `include/aminds/am_memory.h`/`.c`,
`CMakeLists.txt`, and every other pre-R0106 test file are explicitly
NOT in this list.

---

# 9. Acceptance Criteria

R0106 is considered complete when:

- `aminds_machine` and all twenty test executables build successfully
  under the same warnings-as-errors configuration established in
  R0001;
- every check in `test_cpu_sub` (1249 checks, including R0011's/
  R0014's/R0087's-R0102's/R0105's own 1192 unchanged) passes;
- all other prior test suites continue to pass unchanged;
- `git diff --stat` on every other pre-R0106 test file shows zero
  changes;
- `check_no_dynamic_allocation.sh` passes;
- `git diff` on `src/machine/am_machine.c`, `include/aminds/am_machine.h`,
  `include/aminds/am_status.h`, `include/aminds/am_memory.h`/`.c`, and
  `CMakeLists.txt` is empty;
- an address register is confirmed usable as the index, alongside a
  data register;
- both the base and index address registers are confirmed left
  completely unchanged (no auto-modify side effect);
- three sequential fallible Memory operations (extension word,
  destination read, destination write) are each confirmed
  independently, including the "no genuinely separate write-only
  failure" finding restated for this Release (shared address/bounds
  check, mirroring R0088's/R0093's/R0096's/R0100's own finding);
- full A7/usp/ssp aliasing is confirmed for BOTH the base role and the
  index role, in both privilege modes;
- a full four-quadrant V/C (borrow/overflow) boundary matrix is
  confirmed, plus the dedicated ordinary-borrow and normal-case CCR
  tests SUB's own write-direction template requires;
- non-collision is confirmed against SUB.L (d8,An,Xn),Dn (R0105, the
  read-direction sibling), SUB.L Dn,(An) (R0088, the same opmode at a
  different ea-mode), and SUBA.L's own opmode-111 shape.

---

# 10. Observable Result

Given `SUB.L D1,(4,A0,D2.L)` at `pc=0x10` with `A0=0x100`, `D1=5`,
`D2=8`, and Memory[0x10C..0x10F]=12, Memory[0x10C..0x10F] becomes `7`,
`A0`/`D1`/`D2` stay unchanged, and `pc` advances by exactly 4.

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

As R0001-R0105: all acceptance criteria satisfied, validation evidence
recorded, documentation updated, all deliverables committed.

---

# 14. Out of Scope

`SUB.B/W (d8,An,Xn),Dn` / `SUB.B/W Dn,(d8,An,Xn)` (the byte/word wave).
Scale factors (68020+ feature, not applicable to the plain MC68000).
Every other SUB addressing-mode mechanism beyond Indexed. CMP/AND/
OR/EOR's own `<ea>` support. Every other non-MOVE/non-ADD instruction
family's own addressing-mode support. JMP, JSR. No odd-address
checking. No change to `am_machine_step`/`am_machine.c`/
`am_machine.h`/`am_memory.*`. No interrupts, DMA, bus arbitration, or
cycle timing. No historical Amiga memory map. No Machine Bus. No
Raspberry Pi 4 / bare-metal target work.

---

# 15. Next Release

Not prescribed by this document. The natural candidate is `SUB.B/W
(d8,An,Xn),Dn` (Indexed's own byte/word read wave, mirroring ADD's own
R0074), followed by `SUB.B/W Dn,(d8,An,Xn)` (the write wave), closing
SUB's own Indexed mechanism entirely — the 5th of SUB's own ten
mechanisms to reach full completion. The choice is made by that
Release's own Research and Release Planning.

---

# 16. Release Directory Structure

```
releases/
└── R0106_CPU_Sub_Indexed_Write/
    ├── R0106_CPU_Sub_Indexed_Write.md   (this document)
    ├── specs/
    │   ├── sub_dn_ix_semantics.md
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
