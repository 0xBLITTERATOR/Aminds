# Release R0100
## CPU Sub: Displacement Write

**Release ID:** R0100
**Status:** FROZEN (2026-08-14 — Host-Side validation confirmed on Debian ARM64)
**Milestone:** CPU Architecture
**Manifest Version:** 1.3
**Roadmap Version:** 1.3

---

# 1. Purpose

R0100 decodes and executes `SUB.L Dn,(d16,An)` — R0099's own
write-direction mirror, mirroring ADD's own R0070 establishment
pattern. The first SUB handler with THREE fallible Memory operations.

---

# 2. Architectural Rationale

Same `0xF1F8` MASK shape as every SUB row so far; opmode `110` (long,
`Dn,<ea>`, same as R0088) combined with ea-mode `101` (displacement,
same as R0099). `MATCH = 0x91A8` (from R0088's own `0x9190`, the
identical `+0x18` ea-mode step R0099 already used deriving `0x90A8`
from `0x9090`).

**No new ADR is introduced** — the 99th consecutive Release reaching
this determination.

*** THREE FALLIBLE MEMORY OPERATIONS — A GENUINELY NEW COUNT FOR SUB
***: the extension-word read (attempted first, at `pc+2`), then the
destination read (at the extension-word-derived effective address),
then the destination write (at that same address). On any of the
three failing, `cpu` is left completely unmodified and `pc` is NOT
advanced. In this project's own flat Memory model, the destination
read and write share one bounds check at one address, so (mirroring
R0088's/R0093's/R0096's own equivalent finding) a genuinely separate
"read succeeds, write fails" scenario does not exist.

`tests/machine/test_cpu_sub.c` is **extended in place** with 25 new
tests.

All 25 new tests passed on the first full build/test run — zero
test-authoring bugs.

---

# 3. Engineering Goal

Extend the opcode dispatch table with one handler (`.L` size, write
direction) that fetches a 16-bit signed displacement extension word,
adds it to a base address register, reads the OLD 32-bit value at the
resulting effective address, subtracts a source Dn from it, and writes
the result back to that same address.

---

# 4. Scope

### Included

- `AM_CPU_OPCODE_SUB_L_DN_DI_MASK`/`MATCH` — public constants
- `handle_sub_l_dn_di` — one new private handler
- One new table row in `k_opcode_table` (now one hundred and
  ninety-nine entries)
- Host-Side Automated Validation: 25 new tests / 51 new checks added
  to `tests/machine/test_cpu_sub.c` (extended, not forked)

### Excluded

- `SUB.B/W (d16,An),Dn` / `SUB.B/W Dn,(d16,An)` (the byte/word wave)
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
  explicitly deferred per the 2026-08-14 architecture review, tracked
  in `CPU_MILESTONE_STATE.md`'s own Known Architectural Gaps Registry
  with their own named trigger conditions, not part of this Release

---

# 5. Dependencies

R0088 (frozen) — the SUB write-direction read-modify-write shape and
CCR formula. R0099 (frozen) — the extension-word-fetch mechanics. R0070
(frozen, ADD) — the identical `+0x18` ea-mode MATCH derivation and the
three-fallible-operation precedent.

---

# 6. Inputs

- Aminds Development Manifest v1.3
- Aminds Strategic Roadmap v1.3
- The cached Musashi opcode-table source (`m68k_in.c`) —
  `M68KMAKE_OP(sub, 32, ., di)`'s own read-modify-write shape,
  independently re-confirmed for this Release

---

# 7. Outputs

- One new table entry correctly decoding `SUB.L Dn,(d16,An)`,
  including correct `pc+=4` advancement, sign-extension of the
  displacement, write-back to the effective address, and a
  non-collision proof against SUB.L (d16,An),Dn, SUB.L Dn,(An), and
  SUBA.L
- `tests/machine/test_cpu_sub.c` extended with 25 new tests / 51 new
  checks (973 total in this suite)
- SUB's own Displacement mechanism established at `.L` size, both
  directions

---

# 8. Deliverables

```
include/aminds/
    am_cpu.h      (add SUB_L_DN_DI opcode constants)

src/machine/
    am_cpu.c      (add handle_sub_l_dn_di, 1 table row)

tests/machine/
    test_cpu_sub.c   (extended: sub_l_dn_di_opcode() helper, 25 new
                       test functions, updated main())
```

No new ADR. `src/machine/am_machine.c`, `include/aminds/am_machine.h`,
`include/aminds/am_status.h`, `include/aminds/am_memory.h`/`.c`, and
every other pre-R0100 test file are explicitly NOT in this list.

---

# 9. Acceptance Criteria

R0100 is considered complete when:

- `aminds_machine` and all twenty test executables build successfully
  under the same warnings-as-errors configuration established in
  R0001;
- every check in `test_cpu_sub` (973 checks, including R0011's/
  R0014's/R0087's-R0099's own 922 unchanged) passes;
- all other prior test suites continue to pass unchanged;
- `git diff --stat` on every other pre-R0100 test file shows zero
  changes;
- `check_no_dynamic_allocation.sh` passes;
- `git diff` on `src/machine/am_machine.c`, `include/aminds/am_machine.h`,
  `include/aminds/am_status.h`, and `include/aminds/am_memory.h`/`.c`
  is empty;
- each of the three fallible operations is confirmed independently:
  extension-word read failure, destination read failure, and (via a
  dedicated test documenting the shared-address-and-bounds-check fact)
  that a successful read always implies a successful write;
- full A7/usp/ssp aliasing is confirmed in both privilege modes, with
  no auto-modify side effect;
- a full four-quadrant V/C (borrow/overflow) boundary matrix is
  confirmed;
- non-collision is confirmed against SUB.L (d16,An),Dn (R0099), SUB.L
  Dn,(An) (R0088), and SUBA.L's own opmode-111 shape.

---

# 10. Observable Result

Given `SUB.L D1,(8,A0)` at `pc=0x10` with `A0=0x100`, `D1=5`, and
Memory[0x108..0x10B]=12, Memory[0x108..0x10B] becomes `7`, `A0` stays
`0x100`, `D1` stays `5`, and `pc` advances by exactly 4.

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

As R0001-R0099: all acceptance criteria satisfied, validation evidence
recorded, documentation updated, all deliverables committed.

---

# 14. Out of Scope

`SUB.B/W (d16,An),Dn` / `SUB.B/W Dn,(d16,An)` (byte/word wave). Every
other SUB addressing-mode mechanism beyond Displacement.
CMP/AND/OR/EOR's own `<ea>` support. Every other non-MOVE/non-ADD
instruction family's own addressing-mode support. JMP, JSR. No
odd-address checking. No change to
`am_machine_step`/`am_machine.c`/`am_machine.h`/`am_memory.*`. No
interrupts, DMA, bus arbitration, or cycle timing. No historical Amiga
memory map. No Machine Bus. No Raspberry Pi 4 / bare-metal target
work. The architecture-review-proposed EA abstraction, PC/transient-
state restructuring, and `set_nz_flags` size parameterization (all
deferred with named triggers).

---

# 15. Next Release

Not prescribed by this document. The natural candidate is
`SUB.B/W (d16,An),Dn` (Displacement's own byte/word read wave,
mirroring ADD's own R0071). The choice is made by that Release's own
Research and Release Planning.

---

# 16. Release Directory Structure

```
releases/
└── R0100_CPU_Sub_Displacement_Write/
    ├── R0100_CPU_Sub_Displacement_Write.md   (this document)
    ├── specs/
    │   ├── sub_dn_di_semantics.md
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
