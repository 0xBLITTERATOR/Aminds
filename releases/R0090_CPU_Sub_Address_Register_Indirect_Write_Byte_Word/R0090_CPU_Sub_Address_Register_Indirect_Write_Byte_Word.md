# Release R0090
## CPU Sub: Address Register Indirect Write Byte/Word

**Release ID:** R0090
**Status:** FROZEN (2026-08-14 — Host-Side validation confirmed on Debian ARM64)
**Milestone:** CPU Architecture
**Manifest Version:** 1.3
**Roadmap Version:** 1.3

---

# 1. Purpose

R0090 decodes and executes `SUB.B Dn,(An)` and `SUB.W Dn,(An)` —
R0088's own byte/word second wave for the write (read-modify-write)
direction, mirroring ADD's own R0062 pattern for this identical
ea-mode. **WITH THIS RELEASE, SUB's own plain Address Register
Indirect mechanism is 100% complete — all three sizes, both
directions** — the FIRST of SUB's own ten mechanisms to reach that
state, mirroring ADD's own R0059-R0062 milestone.

---

# 2. Architectural Rationale

The dispatch mechanism (ADR-0007) is untouched: two more table rows,
reusing R0088's own `0xF1F8` MASK shape, with only the opmode field's
own top nibble changing (`100`=byte, `101`=word, versus `110`=long,
R0088).

**No new ADR is introduced** — the 89th consecutive Release reaching
this determination.

Re-confirmed via the cached Musashi source
(`M68KMAKE_OP(sub, 8, re, .)` / `sub, 16, re, .`) that both forms are
genuine read-modify-write at their own narrow width — a direct
`m68ki_read_8`/`write_8` (or `_16`) pair at the effective address, not
a wider 32-bit read/write masked down.

`tests/machine/test_cpu_sub.c` is **extended in place** with 32 new
tests.

All 32 new tests passed on the first full build/test run.

---

# 3. Engineering Goal

Extend the opcode dispatch table with two handlers (`.B`/`.W` sizes,
write direction) that read the narrow value at the address held in an
address register, subtract a source Dn from it, and write the
difference back to that same address.

---

# 4. Scope

### Included

- `AM_CPU_OPCODE_SUB_B_DN_AI_MASK`/`MATCH` and
  `AM_CPU_OPCODE_SUB_W_DN_AI_MASK`/`MATCH` — public constants
- `handle_sub_b_dn_ai` and `handle_sub_w_dn_ai` — two new private
  handlers, read-modify-write at narrow width
- Two new table rows in `k_opcode_table` (now one hundred and
  eighty-five entries)
- Host-Side Automated Validation: 32 new tests / 67 new checks added
  to `tests/machine/test_cpu_sub.c` (extended, not forked)

### Excluded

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

R0014 (frozen) — the SUB.B/W CCR formula. R0088 (frozen) — the `.L`
write-direction read-modify-write shape and `0xF1F8` MASK. R0089
(frozen) — the read-direction byte/word siblings used in this
Release's own non-collision proof. R0062 (frozen, ADD) — the identical
`0x40`-per-opmode-step MATCH derivation for this ea-mode.

---

# 6. Inputs

- Aminds Development Manifest v1.3
- Aminds Strategic Roadmap v1.3
- The cached Musashi opcode-table source (`m68k_in.c`) — the `sub 8
  re .` / `sub 16 re .` rows and their handler generation macros

---

# 7. Outputs

- Two new table entries correctly decoding `SUB.B Dn,(An)` and
  `SUB.W Dn,(An)`, including correct `pc+=2` advancement and a
  non-collision proof against SUB.L Dn,(An), SUB.B/W (An),Dn, and
  (word only) SUB.B Dn,(An) itself
- `tests/machine/test_cpu_sub.c` extended with 32 new tests / 67 new
  checks (374 total in this suite)
- SUB's own plain Address Register Indirect mechanism now 100%
  complete — all three sizes, both directions

---

# 8. Deliverables

```
include/aminds/
    am_cpu.h      (add SUB_B_DN_AI / SUB_W_DN_AI opcode constants)

src/machine/
    am_cpu.c      (add handle_sub_b_dn_ai, handle_sub_w_dn_ai,
                    2 table rows)

tests/machine/
    test_cpu_sub.c   (extended: sub_b_dn_ai_opcode()/sub_w_dn_ai_opcode()
                       helpers, 32 new test functions, updated main())
```

No new ADR. `src/machine/am_machine.c`, `include/aminds/am_machine.h`,
`include/aminds/am_status.h`, `include/aminds/am_memory.h`/`.c`, and
every other pre-R0090 test file are explicitly NOT in this list.

---

# 9. Acceptance Criteria

R0090 is considered complete when:

- `aminds_machine` and all twenty test executables build successfully
  under the same warnings-as-errors configuration established in
  R0001;
- every check in `test_cpu_sub` (374 checks, including R0011's/
  R0014's/R0087's/R0088's/R0089's own 307 unchanged) passes;
- all other prior test suites continue to pass unchanged;
- `git diff --stat` on every other pre-R0090 test file shows zero
  changes;
- `check_no_dynamic_allocation.sh` passes;
- `git diff` on `src/machine/am_machine.c`, `include/aminds/am_machine.h`,
  `include/aminds/am_status.h`, and `include/aminds/am_memory.h`/`.c`
  is empty;
- the read-modify-write fact is directly confirmed at each size;
- the source register is confirmed completely unchanged at each size;
- a full four-quadrant V/C (borrow/overflow) boundary matrix is
  confirmed at each size;
- both fallible operations (destination read, destination write) are
  confirmed at each size, including the shared-address-and-bounds-
  check fact;
- non-collision is confirmed against SUB.L Dn,(An) (R0088), SUB.B/W
  (An),Dn (R0089), and (at word size) SUB.B Dn,(An)'s own new row.

---

# 10. Observable Result

Given `SUB.B D1,(A0)` at `pc=0x10` with `A0=0x100`, `D1=5`, and
Memory[0x100]=12, Memory becomes `7` and `pc` advances by exactly 2.
`SUB.W D1,(A0)` behaves identically at word width.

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

As R0001-R0089: all acceptance criteria satisfied, validation evidence
recorded, documentation updated, all deliverables committed.

---

# 14. Out of Scope

Every other SUB addressing-mode mechanism beyond plain Address
Register Indirect. CMP/AND/OR/EOR's own `<ea>` support. Every other
non-MOVE/non-ADD instruction family's own addressing-mode support.
JMP, JSR. No odd-address checking. No change to
`am_machine_step`/`am_machine.c`/`am_machine.h`/`am_memory.*`. No
interrupts, DMA, bus arbitration, or cycle timing. No historical Amiga
memory map. No Machine Bus. No Raspberry Pi 4 / bare-metal target
work.

---

# 15. Next Release

Not prescribed by this document. With SUB's own plain Address
Register Indirect mechanism now fully complete, the natural candidate
is `SUB.L (An)+,Dn` (Postincrement, mirroring ADD's own R0063). The
choice is made by that Release's own Research and Release Planning.

---

# 16. Release Directory Structure

```
releases/
└── R0090_CPU_Sub_Address_Register_Indirect_Write_Byte_Word/
    ├── R0090_CPU_Sub_Address_Register_Indirect_Write_Byte_Word.md   (this document)
    ├── specs/
    │   ├── sub_dn_ai_semantics_bw.md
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
