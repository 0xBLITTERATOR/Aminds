# Release R0092
## CPU Sub: Postincrement Byte/Word

**Release ID:** R0092
**Status:** FROZEN (2026-08-14 — Host-Side validation confirmed on Debian ARM64)
**Milestone:** CPU Architecture
**Manifest Version:** 1.3
**Roadmap Version:** 1.3

---

# 1. Purpose

R0092 decodes and executes `SUB.B (An)+,Dn` and `SUB.W (An)+,Dn` —
R0091's own byte/word second wave for the READ direction, mirroring
ADD's own R0065 establishment pattern (itself mirroring MOVE's own
R0031 establishment pattern for the A7 exception).

---

# 2. Architectural Rationale

The dispatch mechanism (ADR-0007) is untouched: two more table rows,
reusing R0091's own `0xF1F8` MASK shape, with only the opmode field's
own top nibble changing (`000`=byte, `001`=word, versus `010`=long,
R0091).

**No new ADR is introduced** — the 91st consecutive Release reaching
this determination.

**Key Gate 0 finding, reasoned fresh (not defaulted):** ADD's own
R0065 bundled BOTH the read-direction AND write-direction byte/word
Postincrement waves into a single Release — a deviation from MOVE's
own split (R0031 read, R0032 write). This Release deliberately does
**not** follow ADD's own bundling: it stays scoped to the read
direction only, for consistency with every other SUB wave's own
one-mechanism-piece-per-Release granularity established since R0087
(R0087 read / R0088 write, R0089 byte-word-read / R0090
byte-word-write). The write-direction byte/word wave is deferred to
its own future Release.

Re-confirmed for SUB, for the first time, that the A7 byte-size
postincrement exception (MOVE's own R0031 finding: a byte-sized
postincrement of A7 specifically advances by 2, not 1, keeping the
stack pointer word-aligned) applies identically — `An` is aliased to
the same physical A7 regardless of mnemonic.

`tests/machine/test_cpu_sub.c` is **extended in place** with 39 new
tests.

All 39 new tests passed on the first full build/test run (one
test-authoring bug — an out-of-bounds `cpu.a[7]` write — caught and
fixed before the first build attempt).

---

# 3. Engineering Goal

Extend the opcode dispatch table with two handlers (`.B`/`.W` sizes,
read direction) that read a narrow value from the CURRENT address
held in an address register, subtract it from a destination Dn, and
THEN increment the address register (by 1 for byte at non-A7
registers, by 2 for byte at A7, by 2 for word at any register).

---

# 4. Scope

### Included

- `AM_CPU_OPCODE_SUB_B_PI_DN_MASK`/`MATCH` and
  `AM_CPU_OPCODE_SUB_W_PI_DN_MASK`/`MATCH` — public constants
- `handle_sub_b_pi_dn` and `handle_sub_w_pi_dn` — two new private
  handlers, reusing `postincrement_byte_amount` (R0031) unchanged
- Two new table rows in `k_opcode_table` (now one hundred and
  eighty-eight entries)
- Host-Side Automated Validation: 39 new tests / 75 new checks added
  to `tests/machine/test_cpu_sub.c` (extended, not forked)

### Excluded

- `SUB.B/W Dn,(An)+` (the byte/word write-direction wave — deferred,
  see Section 2's own reasoning)
- Every other SUB addressing-mode mechanism beyond Postincrement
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

R0014 (frozen) — the SUB.B/W CCR formula. R0091 (frozen) — the `.L`
read-direction address-computation machinery and `0xF1F8` MASK. R0089
(frozen) — the byte/word narrow-read genuine-narrow-read finding for
plain indirect, reused. R0065 (frozen, ADD) — the identical
`0x40`-per-opmode-step MATCH derivation and the A7 byte-size exception
re-confirmation precedent. R0031 (frozen, MOVE) — the
`postincrement_byte_amount` helper, reused directly.

---

# 6. Inputs

- Aminds Development Manifest v1.3
- Aminds Strategic Roadmap v1.3
- The cached Musashi opcode-table source (`m68k_in.c`) — the general
  `sub 8/16 er .` catch-all rows' own allowed-ea legend (`+` confirms
  postincrement as a legal source class at these sizes too)

---

# 7. Outputs

- Two new table entries correctly decoding `SUB.B (An)+,Dn` and
  `SUB.W (An)+,Dn`, including correct `pc+=2` advancement, the
  read-before-increment ordering, the A7 byte-size exception, and a
  non-collision proof against SUB.L (An)+,Dn, SUB.B/W (An),Dn, SUB.B/W
  Dn,Dn, and (word only) SUB.B (An)+,Dn itself
- `tests/machine/test_cpu_sub.c` extended with 39 new tests / 75 new
  checks (497 total in this suite)

---

# 8. Deliverables

```
include/aminds/
    am_cpu.h      (add SUB_B_PI_DN / SUB_W_PI_DN opcode constants)

src/machine/
    am_cpu.c      (add handle_sub_b_pi_dn, handle_sub_w_pi_dn,
                    2 table rows)

tests/machine/
    test_cpu_sub.c   (extended: sub_b_pi_opcode()/sub_w_pi_opcode()
                       helpers, 39 new test functions, updated main())
```

No new ADR. `src/machine/am_machine.c`, `include/aminds/am_machine.h`,
`include/aminds/am_status.h`, `include/aminds/am_memory.h`/`.c`, and
every other pre-R0092 test file are explicitly NOT in this list.

---

# 9. Acceptance Criteria

R0092 is considered complete when:

- `aminds_machine` and all twenty test executables build successfully
  under the same warnings-as-errors configuration established in
  R0001;
- every check in `test_cpu_sub` (497 checks, including R0011's/
  R0014's/R0087's-R0091's own 422 unchanged) passes;
- all other prior test suites continue to pass unchanged;
- `git diff --stat` on every other pre-R0092 test file shows zero
  changes;
- `check_no_dynamic_allocation.sh` passes;
- `git diff` on `src/machine/am_machine.c`, `include/aminds/am_machine.h`,
  `include/aminds/am_status.h`, and `include/aminds/am_memory.h`/`.c`
  is empty;
- the A7 byte-size exception (increment by 2, not 1) is confirmed by
  dedicated tests in both privilege modes;
- a non-A7 register is confirmed to increment by exactly 1 for a byte
  operand;
- the read-before-increment ordering is confirmed at each size;
- a full boundary-condition set (N/Z, a representative V/C
  overflow/borrow case, X mirrors C) is confirmed at each size;
- non-collision is confirmed against SUB.L (An)+,Dn (R0091), SUB.B/W
  (An),Dn (R0089), SUB.B/W Dn,Dn (R0014), and (at word size) SUB.B
  (An)+,Dn's own new row.

---

# 10. Observable Result

Given `SUB.B (A0)+,D1` at `pc=0x10` with `A0=0x100`, `D1=20`, and
Memory[0x100]=10, `D1`'s low byte becomes `10`, `A0` becomes `0x101`,
and `pc` advances by exactly 2. `SUB.W (A0)+,D1` behaves identically
at word width, incrementing `A0` by 2.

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

As R0001-R0091: all acceptance criteria satisfied, validation evidence
recorded, documentation updated, all deliverables committed.

---

# 14. Out of Scope

`SUB.B/W Dn,(An)+` (byte/word write-direction wave, deliberately
deferred). Every other SUB addressing-mode mechanism beyond
Postincrement. CMP/AND/OR/EOR's own `<ea>` support. Every other
non-MOVE/non-ADD instruction family's own addressing-mode support.
JMP, JSR. No odd-address checking. No change to
`am_machine_step`/`am_machine.c`/`am_machine.h`/`am_memory.*`. No
interrupts, DMA, bus arbitration, or cycle timing. No historical Amiga
memory map. No Machine Bus. No Raspberry Pi 4 / bare-metal target
work.

---

# 15. Next Release

Not prescribed by this document. The natural candidate is
`SUB.B/W Dn,(An)+` (Postincrement's own byte/word write-direction
wave, mirroring the write-direction half of ADD's own R0065). The
choice is made by that Release's own Research and Release Planning.

---

# 16. Release Directory Structure

```
releases/
└── R0092_CPU_Sub_Postincrement_Byte_Word/
    ├── R0092_CPU_Sub_Postincrement_Byte_Word.md   (this document)
    ├── specs/
    │   ├── sub_pi_dn_semantics_bw.md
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
