# Release R0097
## CPU Sub: Predecrement Byte/Word

**Release ID:** R0097
**Status:** FROZEN (2026-08-14 — Host-Side validation confirmed on Debian ARM64)
**Milestone:** CPU Architecture
**Manifest Version:** 1.3
**Roadmap Version:** 1.3

---

# 1. Purpose

R0097 decodes and executes `SUB.B -(An),Dn` and `SUB.W -(An),Dn` —
Predecrement's own byte/word second wave for the READ direction,
mirroring ADD's own R0068 establishment pattern (itself mirroring
MOVE's own R0035 for the A7 PREdecrement exception).

---

# 2. Architectural Rationale

Same `0xF1F8` MASK shape as every SUB row so far — only the opmode
field's own top nibble changes: `000`=byte, `001`=word (vs `010`=long,
R0095), ea-mode stays `100` (predecrement). `MATCH = 0x9020` (byte,
from R0089's own `0x9010`) and `MATCH = 0x9060` (word, from R0089's
own `0x9050`) — the identical `+0x10` ea-mode step R0095 already used
deriving `0x90A0` from `0x9090`.

**No new ADR is introduced** — the 96th consecutive Release reaching
this determination.

*** THE A7 BYTE-SIZE PREDECREMENT EXCEPTION, RE-CONFIRMED FOR SUB FOR
THE FIRST TIME ***: R0095/R0096 were `.L`-only, where the exception is
not observable. MOVE's own R0035 established that a byte-sized
predecrement of A7 specifically decrements by 2, not 1 (real MC68000
hardware keeps the stack pointer word-aligned) — already confirmed to
transfer to ADD at R0068. Re-derived fresh here: the SAME exception
applies to `SUB.B -(An),Dn`, reusing `predecrement_byte_amount`
(R0035, file-local to `am_cpu.c`) completely unchanged. WORD size
needs no equivalent handling — the decrement (2) is already even for
every register.

`tests/machine/test_cpu_sub.c` is **extended in place** with 42 new
tests.

All 42 new tests passed on the first full build/test run — zero
test-authoring bugs.

---

# 3. Engineering Goal

Extend the opcode dispatch table with two handlers (byte and word
sizes, read direction) that decrement an address register (by 1 for
byte, unless An is A7 in which case by 2; by 2 for word always),
genuinely narrow-read from that new address, and subtract the fetched
value from a destination Dn.

---

# 4. Scope

### Included

- `AM_CPU_OPCODE_SUB_B_PD_DN_MASK`/`MATCH`,
  `AM_CPU_OPCODE_SUB_W_PD_DN_MASK`/`MATCH` — public constants
- `handle_sub_b_pd_dn`, `handle_sub_w_pd_dn` — two new private handlers
- Two new table rows in `k_opcode_table` (now one hundred and
  ninety-five entries)
- Host-Side Automated Validation: 42 new tests / 81 new checks added
  to `tests/machine/test_cpu_sub.c` (extended, not forked)

### Excluded

- `SUB.B/W Dn,-(An)` (the byte/word write-direction wave)
- Every other SUB addressing-mode mechanism beyond Predecrement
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

R0089 (frozen) — the SUB.B/W CCR formula and byte/word MATCH
derivation precedent for plain indirect. R0095 (frozen) — the
decrement-before-access ordering. R0035 (frozen, MOVE) / R0068
(frozen, ADD) — the A7 byte-size predecrement exception, reused
unchanged.

---

# 6. Inputs

- Aminds Development Manifest v1.3
- Aminds Strategic Roadmap v1.3
- The cached Musashi opcode-table source (`m68k_in.c`) — the general
  `sub 8/16 er .` catch-all rows' own allowed-ea legend (`-` confirms
  predecrement as a legal source class at these sizes too)

---

# 7. Outputs

- Two new table entries correctly decoding `SUB.B -(An),Dn` and
  `SUB.W -(An),Dn`, including correct `pc+=2` advancement, the
  decrement-before-access ordering, the A7 byte-size predecrement
  exception (byte only), and a non-collision proof against SUB's own
  plain-indirect/postincrement/predecrement-`.L`/Dn,Dn rows and SUBA
- `tests/machine/test_cpu_sub.c` extended with 42 new tests / 81 new
  checks (788 total in this suite)
- SUB's own Predecrement mechanism now complete at all three sizes for
  the READ direction; only the byte/word WRITE wave remains

---

# 8. Deliverables

```
include/aminds/
    am_cpu.h      (add SUB_B_PD_DN, SUB_W_PD_DN opcode constants)

src/machine/
    am_cpu.c      (add handle_sub_b_pd_dn, handle_sub_w_pd_dn, 2 table rows)

tests/machine/
    test_cpu_sub.c   (extended: sub_b_pd_opcode()/sub_w_pd_opcode()
                       helpers, 42 new test functions, updated main())
```

No new ADR. `src/machine/am_machine.c`, `include/aminds/am_machine.h`,
`include/aminds/am_status.h`, `include/aminds/am_memory.h`/`.c`, and
every other pre-R0097 test file are explicitly NOT in this list.

---

# 9. Acceptance Criteria

R0097 is considered complete when:

- `aminds_machine` and all twenty test executables build successfully
  under the same warnings-as-errors configuration established in
  R0001;
- every check in `test_cpu_sub` (788 checks, including R0011's/
  R0014's/R0087's-R0096's own 707 unchanged) passes;
- all other prior test suites continue to pass unchanged;
- `git diff --stat` on every other pre-R0097 test file shows zero
  changes;
- `check_no_dynamic_allocation.sh` passes;
- `git diff` on `src/machine/am_machine.c`, `include/aminds/am_machine.h`,
  `include/aminds/am_status.h`, and `include/aminds/am_memory.h`/`.c`
  is empty;
- the decrement-before-access ordering is confirmed at both sizes via
  a dedicated test with distinct values at the original and new
  (decremented) addresses;
- the A7 byte-size predecrement exception is confirmed at byte size
  (decrements by 2, both privilege modes) and confirmed NOT needed at
  word size (decrements by 2 uniformly, no special case);
- on a read failure, the address register is confirmed NOT decremented
  at either size;
- a full four-quadrant V/C (borrow/overflow) boundary matrix is
  confirmed per size;
- non-collision is confirmed against SUB's own plain-indirect (R0089),
  postincrement (R0092), predecrement-`.L` (R0095), Dn,Dn (R0014), and
  SUBA.L's own opmode-111 shape, at each size.

---

# 10. Observable Result

Given `SUB.B -(A0),D1` at `pc=0x10` with `A0=0x101`, `D1=20`, and
Memory[0x100]=10, `D1`'s low byte becomes `10`, `A0` becomes `0x100`,
and `pc` advances by exactly 2. Given `SUB.B -(A7),D1` in user mode
with `usp=0x102`, `usp` becomes `0x100` (decremented by 2, not 1).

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

As R0001-R0096: all acceptance criteria satisfied, validation evidence
recorded, documentation updated, all deliverables committed.

---

# 14. Out of Scope

`SUB.B/W Dn,-(An)` (byte/word write wave). Every other SUB
addressing-mode mechanism beyond Predecrement. CMP/AND/OR/EOR's own
`<ea>` support. Every other non-MOVE/non-ADD instruction family's own
addressing-mode support. JMP, JSR. No odd-address checking. No change
to `am_machine_step`/`am_machine.c`/`am_machine.h`/`am_memory.*`. No
interrupts, DMA, bus arbitration, or cycle timing. No historical Amiga
memory map. No Machine Bus. No Raspberry Pi 4 / bare-metal target
work.

---

# 15. Next Release

Not prescribed by this document. The natural candidate is
`SUB.B/W Dn,-(An)` (the byte/word write-direction wave, closing SUB's
own Predecrement mechanism entirely — the THIRD SUB mechanism to reach
full completion — mirroring ADD's own R0068's write-direction
counterpart). The choice is made by that Release's own Research and
Release Planning.

---

# 16. Release Directory Structure

```
releases/
└── R0097_CPU_Sub_Predecrement_Byte_Word/
    ├── R0097_CPU_Sub_Predecrement_Byte_Word.md   (this document)
    ├── specs/
    │   ├── sub_pd_dn_semantics_bw.md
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
