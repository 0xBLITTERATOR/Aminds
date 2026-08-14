# Release R0102
## CPU Sub: Displacement Write Byte/Word

**Release ID:** R0102
**Status:** FROZEN (2026-08-14 — Host-Side validation confirmed on Debian ARM64)
**Milestone:** CPU Architecture
**Manifest Version:** 1.3
**Roadmap Version:** 1.3

---

# 1. Purpose

R0102 decodes and executes `SUB.B Dn,(d16,An)` and `SUB.W Dn,(d16,An)`
— Displacement's own byte/word second wave for the WRITE direction,
closing SUB's own Displacement mechanism entirely at every size, both
directions — the FOURTH SUB addressing-mode mechanism to reach full
completion, mirroring ADD's own R0071 write-direction counterpart.

---

# 2. Architectural Rationale

Same `0xF1F8` MASK shape as every SUB row so far — opmode field's own
top nibble changes: `100`=byte, `101`=word (vs `110`=long, R0100),
ea-mode stays `101` (displacement). `MATCH = 0x9128` (byte, from
R0090's own `0x9110`) and `MATCH = 0x9168` (word, from R0090's own
`0x9150`) — the established `+0x18` ea-mode step R0100 already used.

**No new ADR is introduced** — the 101st consecutive Release reaching
this determination.

READ-MODIFY-WRITE at narrow width, combining R0100's own `.L`-size
write-direction ordering (extension word first, then read-modify-
write) with R0090's own byte/word write-direction finding for plain
indirect (genuine narrow read/write, not a wider operation masked
down) — re-confirmed fresh via Musashi's own `M68KMAKE_OP(sub, 8/16,
., di)`.

THREE fallible Memory operations per size, identical count to R0100's
own `.L`-size finding: extension-word read, destination read,
destination write. In this project's own flat Memory model, the
destination read/write share one bounds check, so a genuinely separate
"read succeeds, write fails" scenario does not exist.

`tests/machine/test_cpu_sub.c` is **extended in place** with 42 new
tests.

All 42 new tests passed on the first full build/test run — zero
test-authoring bugs.

---

# 3. Engineering Goal

Extend the opcode dispatch table with two handlers (byte and word
sizes, write direction) that fetch a 16-bit signed displacement
extension word, add it to a base address register, genuinely-narrow
read-modify-write at that effective address, subtracting a source Dn
from the old Memory value and writing the result back.

---

# 4. Scope

### Included

- `AM_CPU_OPCODE_SUB_B_DN_DI_MASK`/`MATCH`,
  `AM_CPU_OPCODE_SUB_W_DN_DI_MASK`/`MATCH` — public constants
- `handle_sub_b_dn_di`, `handle_sub_w_dn_di` — two new private handlers
- Two new table rows in `k_opcode_table` (now two hundred and three
  entries)
- Host-Side Automated Validation: 42 new tests / 86 new checks added
  to `tests/machine/test_cpu_sub.c` (extended, not forked)

### Excluded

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

R0090 (frozen) — the SUB.B/W write-direction narrow read-modify-write
shape and CCR formula. R0100 (frozen) — the `.L`-size write-direction
ordering and the three-fallible-operation precedent. R0071 (frozen,
ADD) — the identical `+0x18` ea-mode MATCH derivation.

---

# 6. Inputs

- Aminds Development Manifest v1.3
- Aminds Strategic Roadmap v1.3
- The cached Musashi opcode-table source (`m68k_in.c`) —
  `M68KMAKE_OP(sub, 8/16, ., di)`'s own read-modify-write shape,
  independently re-confirmed for this Release

---

# 7. Outputs

- Two new table entries correctly decoding `SUB.B Dn,(d16,An)` and
  `SUB.W Dn,(d16,An)`, including correct `pc+=4` advancement at both
  sizes, and a non-collision proof against SUB.B/W (d16,An),Dn, SUB.B/W
  Dn,(An), and SUBA.L
- `tests/machine/test_cpu_sub.c` extended with 42 new tests / 86 new
  checks (1143 total in this suite)
- **SUB's own Displacement mechanism is now 100% COMPLETE at all three
  sizes, both directions — the FOURTH of SUB's own ten mechanisms to
  reach that state**, mirroring ADD's own R0069-R0071 milestone

---

# 8. Deliverables

```
include/aminds/
    am_cpu.h      (add SUB_B_DN_DI, SUB_W_DN_DI opcode constants)

src/machine/
    am_cpu.c      (add handle_sub_b_dn_di, handle_sub_w_dn_di, 2 table rows)

tests/machine/
    test_cpu_sub.c   (extended: sub_b_dn_di_opcode()/sub_w_dn_di_opcode()
                       helpers, 42 new test functions, updated main())
```

No new ADR. `src/machine/am_machine.c`, `include/aminds/am_machine.h`,
`include/aminds/am_status.h`, `include/aminds/am_memory.h`/`.c`, and
every other pre-R0102 test file are explicitly NOT in this list.

---

# 9. Acceptance Criteria

R0102 is considered complete when:

- `aminds_machine` and all twenty test executables build successfully
  under the same warnings-as-errors configuration established in
  R0001;
- every check in `test_cpu_sub` (1143 checks, including R0011's/
  R0014's/R0087's-R0101's own 1057 unchanged) passes;
- all other prior test suites continue to pass unchanged;
- `git diff --stat` on every other pre-R0102 test file shows zero
  changes;
- `check_no_dynamic_allocation.sh` passes;
- `git diff` on `src/machine/am_machine.c`, `include/aminds/am_machine.h`,
  `include/aminds/am_status.h`, and `include/aminds/am_memory.h`/`.c`
  is empty;
- all three fallible operations are confirmed independently per size:
  extension-word read failure, destination read failure, and (via a
  dedicated test) the shared-address-and-bounds-check fact that a
  successful read always implies a successful write;
- full A7/usp/ssp aliasing is confirmed in both privilege modes, with
  no auto-modify side effect;
- a full four-quadrant V/C (borrow/overflow) boundary matrix is
  confirmed per size;
- non-collision is confirmed against SUB.B/W (d16,An),Dn (R0101),
  SUB.B/W Dn,(An) (R0090), and SUBA.L's own opmode-111 shape.

---

# 10. Observable Result

Given `SUB.B D1,(4,A0)` at `pc=0x10` with `A0=0x100`, `D1=5`, and
Memory[0x104]=12, Memory[0x104] becomes `7`, `A0` stays `0x100`, and
`pc` advances by exactly 4.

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

As R0001-R0101: all acceptance criteria satisfied, validation evidence
recorded, documentation updated, all deliverables committed.

---

# 14. Out of Scope

Every other SUB addressing-mode mechanism beyond Displacement
(Indexed, Absolute Short, Absolute Long, PC-relative Displacement,
PC-relative Indexed, Immediate). CMP/AND/OR/EOR's own `<ea>` support.
Every other non-MOVE/non-ADD instruction family's own addressing-mode
support. JMP, JSR. No odd-address checking. No change to
`am_machine_step`/`am_machine.c`/`am_machine.h`/`am_memory.*`. No
interrupts, DMA, bus arbitration, or cycle timing. No historical Amiga
memory map. No Machine Bus. No Raspberry Pi 4 / bare-metal target
work. The architecture-review-proposed EA abstraction, PC/transient-
state restructuring, and `set_nz_flags` size parameterization (all
deferred with named triggers).

---

# 15. Next Release

Not prescribed by this document. With Displacement now 100% complete
(R0099-R0102 have closed four of SUB's own ten mechanisms), the
natural candidate is `SUB.L (d8,An,Xn),Dn` (Indexed, the FIFTH SUB
mechanism, mirroring ADD's own R0072 establishment pattern). Per the
2026-08-14 architecture review, this is also the recommended natural
pause point to consider slotting in the two approved, non-blocking
items (`const` correctness fix; `CLR.B`/`.W`/`NOT.B`/`.W`) before
Indexed begins. The choice is made by that Release's own Research and
Release Planning.

---

# 16. Release Directory Structure

```
releases/
└── R0102_CPU_Sub_Displacement_Write_Byte_Word/
    ├── R0102_CPU_Sub_Displacement_Write_Byte_Word.md   (this document)
    ├── specs/
    │   ├── sub_dn_di_semantics_bw.md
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
