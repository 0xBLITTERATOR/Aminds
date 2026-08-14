# Release R0088
## CPU Sub: Address Register Indirect Write

**Release ID:** R0088
**Status:** FROZEN (2026-08-14 — Host-Side validation confirmed on Debian ARM64)
**Milestone:** CPU Architecture
**Manifest Version:** 1.3
**Roadmap Version:** 1.3

---

# 1. Purpose

R0088 decodes and executes `SUB.L Dn,(An)` — R0087's own write-
direction mirror, closing SUB's own plain Address Register Indirect
mechanism completely at `.L` size, both directions. Mirrors ADD's own
R0060 establishment pattern.

---

# 2. Architectural Rationale

Confirmed at R0087's own Gate 0 (not assumed at this Release): SUB's
own write direction is a genuine READ-MODIFY-WRITE, `<ea> = <ea> -
Dn`, matching ADD.L Dn,(An)'s own R0060 shape — verified via direct
inspection of the cached Musashi source
(`M68KMAKE_OP(sub, 32, re, .)`).

**No new ADR is introduced** — the 87th consecutive Release reaching
this determination.

Same `0xF1F8` MASK shape as SUB.L Dn,Dn / SUB.L (An),Dn; `MATCH =
0x9190` (from `0x9090`, the identical `+0x100` opmode step ADD's own
R0060 used deriving `0xD190` from `0xD090`).

`tests/machine/test_cpu_sub.c` is **extended in place** with 23 new
tests.

All 23 new tests passed on the first full build/test run.

---

# 3. Engineering Goal

Extend the opcode dispatch table with one handler (`.L` size, write
direction) that reads the 32-bit value at the address held in an
address register, subtracts a source Dn from it, and writes the
difference back to that same address.

---

# 4. Scope

### Included

- `AM_CPU_OPCODE_SUB_L_DN_AI_MASK`/`MATCH` — public constants, reusing
  the established `0xF1F8` mask shape
- `handle_sub_l_dn_ai` — one new private handler, read-modify-write
- One new table row in `k_opcode_table` (now one hundred and
  eighty-one entries)
- Host-Side Automated Validation: 23 new tests / 49 new checks added
  to `tests/machine/test_cpu_sub.c` (extended, not forked)

### Excluded

- `SUB.B/W (An),Dn` / `SUB.B/W Dn,(An)` (the byte/word wave)
- Every other SUB addressing-mode mechanism beyond plain Address
  Register Indirect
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

R0011 (frozen) — the SUB.L CCR formula. R0087 (frozen) — the read
direction's own address-computation machinery, the Musashi-confirmed
read-modify-write shape, and the `0xF1F8` MASK. R0060 (frozen, ADD) —
the identical `+0x100` opmode-step MATCH derivation and the
shared-address-and-bounds-check failure-mode fact.

---

# 6. Inputs

- Aminds Development Manifest v1.3
- Aminds Strategic Roadmap v1.3
- The cached Musashi opcode-table source (`m68k_in.c`) — the `sub 32
  re .` row and `M68KMAKE_OP(sub, 32, re, .)` handler, already
  inspected at R0087's own Gate 0

---

# 7. Outputs

- One new table entry correctly decoding `SUB.L Dn,(An)`, including
  correct `pc+=2` advancement and a non-collision proof against
  SUB.L (An),Dn, SUB.L Dn,Dn, SUBA.L, and MOVE.L Dn,(An)
- `tests/machine/test_cpu_sub.c` extended with 23 new tests / 49 new
  checks (224 total in this suite)
- SUB's own plain Address Register Indirect mechanism now 100%
  complete at `.L` size, both directions

---

# 8. Deliverables

```
include/aminds/
    am_cpu.h      (add SUB_L_DN_AI opcode constants)

src/machine/
    am_cpu.c      (add handle_sub_l_dn_ai, 1 table row)

tests/machine/
    test_cpu_sub.c   (extended: sub_l_dn_ai_opcode() helper, 23 new
                       test functions, updated main())
```

No new ADR. `src/machine/am_machine.c`, `include/aminds/am_machine.h`,
`include/aminds/am_status.h`, `include/aminds/am_memory.h`/`.c`, and
every other pre-R0088 test file are explicitly NOT in this list.

---

# 9. Acceptance Criteria

R0088 is considered complete when:

- `aminds_machine` and all twenty test executables build successfully
  under the same warnings-as-errors configuration established in
  R0001;
- every check in `test_cpu_sub` (224 checks, including R0011's/
  R0014's/R0087's own 175 unchanged) passes;
- all other prior test suites continue to pass unchanged;
- `git diff --stat` on every other pre-R0088 test file shows zero
  changes;
- `check_no_dynamic_allocation.sh` passes;
- `git diff` on `src/machine/am_machine.c`, `include/aminds/am_machine.h`,
  `include/aminds/am_status.h`, and `include/aminds/am_memory.h`/`.c`
  is empty;
- the read-modify-write fact is directly confirmed by a dedicated test
  (Memory's own OLD value is read, the source subtracted, the
  difference written back);
- the source register (Dn) is confirmed completely unchanged (pure
  source, never the result, unlike the `<ea>,Dn` direction);
- the address register is confirmed completely unchanged;
- full A7/usp/ssp aliasing is confirmed in both privilege modes;
- a full four-quadrant V/C (borrow/overflow) boundary matrix is
  confirmed, reusing the exact literals from R0087's own tests with
  operand roles swapped;
- both fallible operations (destination read, destination write) are
  confirmed, including the shared-address-and-bounds-check fact this
  project's own flat Memory model implies (documented, not silently
  assumed, mirroring ADD's own R0060 finding);
- non-collision is confirmed against SUB.L (An),Dn (R0087), SUB.L
  Dn,Dn (R0011), SUBA.L's own opmode-111 shape, and MOVE.L Dn,(An)'s
  own plain-overwrite opcode (confirming no accidental collision with
  a completely different top nibble).

---

# 10. Observable Result

Given `SUB.L D1,(A0)` at `pc=0x10` with `A0=0x100`, `D1=5`, and
Memory[0x100..0x103]=12, Memory becomes `7` and `pc` advances by
exactly 2.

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

As R0001-R0087: all acceptance criteria satisfied, validation evidence
recorded, documentation updated, all deliverables committed.

---

# 14. Out of Scope

`SUB.B/W (An),Dn` / `SUB.B/W Dn,(An)` (byte/word wave). Every other
SUB addressing-mode mechanism. CMP/AND/OR/EOR's own `<ea>` support.
Every other non-MOVE/non-ADD instruction family's own addressing-mode
support. JMP, JSR. No odd-address checking. No change to
`am_machine_step`/`am_machine.c`/`am_machine.h`/`am_memory.*`. No
interrupts, DMA, bus arbitration, or cycle timing. No historical Amiga
memory map. No Machine Bus. No Raspberry Pi 4 / bare-metal target
work.

---

# 15. Next Release

Not prescribed by this document. The natural candidate is
`SUB.B/W (An),Dn` / `Dn,(An)` (the byte/word wave, mirroring ADD's own
R0061/R0062), closing SUB's own plain Address Register Indirect
mechanism at every size before moving to Postincrement. The choice is
made by that Release's own Research and Release Planning.

---

# 16. Release Directory Structure

```
releases/
└── R0088_CPU_Sub_Address_Register_Indirect_Write/
    ├── R0088_CPU_Sub_Address_Register_Indirect_Write.md   (this document)
    ├── specs/
    │   ├── sub_dn_ai_semantics.md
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
