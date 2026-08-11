# Release R0038
## CPU Move: Displacement Write

**Release ID:** R0038
**Status:** FROZEN (2026-08-12 — Host-Side validation confirmed on Debian ARM64)
**Milestone:** CPU Architecture
**Manifest Version:** 1.3
**Roadmap Version:** 1.3

---

# 1. Purpose

R0038 decodes and executes `MOVE.L Dn,(d16,An)` — the reverse
direction of R0037's own `MOVE.L (d16,An),Dn`, completing the `.L`-size
read/write pair for Displacement addressing. This mirrors R0025→R0026's
own exact pattern, now applied to the fourth addressing-mode mechanism.

---

# 2. Architectural Rationale

The dispatch mechanism (ADR-0007) is untouched: one more table row.
Its `MATCH` (`0x2140`) was derived two ways: algebraically, by
substituting destination mode `101` for R0034's own already-verified
destination mode `100` (`0x2100`), using the CORRECT destination-mode
step size (`0x40`, not the `0x8` step size that applies only to the
SOURCE-mode field R0037's own formula used — an arithmetic error
caught during Gate 0 before any code was written, recorded explicitly
in `docs/README.md`); and by directly decoding Musashi's own raw
opcode-table row `move 32 di d`, genuinely explicitly named for this
direction (unlike R0037's own unnamed read direction).

**No new ADR is introduced** — the 33rd consecutive Release reaching
this determination. `handle_move_l_dn_di` is a pure combination of
R0026's own write-path discipline and R0037's own extension-word-
read-then-sign-extend-then-add mechanism, confirmed explicitly during
Gate 0 — the "first vs mirror" pattern R0026/R0030/R0034 each already
established for their own mechanism's write-direction release, now
confirmed a fifth time.

Two sequential fallible Memory operations reapply, with the SECOND one
now a WRITE instead of a READ: on either failure, `cpu` AND `memory`
are both left completely unmodified.

`tests/machine/test_cpu_move.c` is **extended in place** (R0008+R0009+
R0025 through R0037+R0038 joint ownership), with 22 new tests
including the project's SECOND three-sibling non-collision proof
(against R0026's plain indirect, R0030's postincrement, and R0034's
predecrement `.L` write rows).

---

# 3. Engineering Goal

Extend the opcode dispatch table with a handler that reads a 16-bit
signed displacement extension word, sign-extends it, adds it to a
destination address register's own value (without modifying that
register), and writes a source Dn's own long value to the resulting
effective address — correctly advancing `pc` by 4 and leaving `cpu`
AND `memory` completely unmodified on either of the two possible
failures.

---

# 4. Scope

### Included

- `AM_CPU_OPCODE_MOVE_L_DN_DI_MASK`/`MATCH` — public constants
- `handle_move_l_dn_di` — one new private handler, reusing
  `read_address_register`, `am_memory_read16`, and `am_memory_write32`
  unchanged (no new helper, no new Memory primitive)
- One new table row in `k_opcode_table`
- Host-Side Automated Validation: 44 new checks added to
  `tests/machine/test_cpu_move.c` (extended, not forked), including a
  second independent-failure-point pair (extension-word read, then
  effective-address write) and a three-sibling non-collision proof

### Excluded

- `MOVE.B/W (d16,An),Dn` and `MOVE.B/W Dn,(d16,An)` (the byte/word
  second wave, both directions)
- Indexed addressing `(d8,An,Xn)`, absolute short/long, PC-relative,
  and immediate addressing modes
- JMP, JSR
- Any other memory-addressing-mode form of anything
- Odd-`pc`/odd-address (Address Error) checking — unchanged posture
- Any change to `am_machine_step`, `am_machine.c`, `am_machine.h`,
  `am_status.h`, or `am_memory.h`/`.c` — zero diff, re-verified
- Interrupts, DMA, bus arbitration/contention, cycle-accurate timing
- The historical Amiga memory map
- A Machine Bus abstraction (ADR-0005's scope unchanged)
- Raspberry Pi 4 / bare-metal target work of any kind

---

# 5. Dependencies

R0004 (frozen) — `am_memory_write32`. R0022 (frozen) — handler-
initiated Memory write discipline. R0025 (frozen) —
`read_address_register`. R0026 (frozen) — the write-path discipline
this Release's own handler reuses, and the base `0x2080` MATCH this
Release's own encoding is algebraically derived from (via R0034's own
`0x2100`). R0034 (frozen) — the immediate step-value predecessor.
R0037 (frozen) — the extension-word-read-then-sign-extend-then-add
mechanism reused unchanged, and the raw-Musashi-source verification
discipline reapplied.

---

# 6. Inputs

- Aminds Development Manifest v1.3
- Aminds Strategic Roadmap v1.3
- Motorola MC68000 Family Programmer's Reference Manual (Authorized
  Technical Ground Truth, Manifest Sec 4.3.1)
- Musashi 68000 core's own opcode-table source (`m68k_in.c`), fetched
  directly and grepped — the `move 32 di d` row genuinely explicitly
  names this direction, cross-checked against R0027's own column-order
  finding
- Direct algebraic substitution of R0034's own already-verified `.L`
  write-direction formula with the correct destination-mode step size

---

# 7. Outputs

- One new table entry correctly decoding `MOVE.L Dn,(d16,An)`,
  including correct sign-extension, correct `pc+=4` advancement, and a
  three-sibling non-collision proof
- `tests/machine/test_cpu_move.c` extended with 44 new checks (814
  total in this suite)
- All eighteen other prior test files requiring zero source edits
- A passing static check confirming no dynamic allocation was
  introduced
- The `.L`-size read/write pair for Displacement addressing now
  complete

---

# 8. Deliverables

```
include/aminds/
    am_cpu.h      (add MOVE_L_DN_DI opcode constants)

src/machine/
    am_cpu.c      (add handle_move_l_dn_di, 1 table row)

tests/machine/
    test_cpu_move.c   (extended: move_l_dn_di_opcode() helper, 22 new
                        test functions, updated main())
```

No new ADR. `src/machine/am_machine.c`, `include/aminds/am_machine.h`,
`include/aminds/am_status.h`, `include/aminds/am_memory.h`/`.c`, and
all eighteen other pre-R0038 test files are explicitly NOT in this
list.

---

# 9. Acceptance Criteria

R0038 is considered complete when:

- `aminds_machine` and all twenty test executables build successfully
  under the same warnings-as-errors configuration established in
  R0001;
- every check in `test_cpu_move` (814 checks, including R0008's
  through R0037's own 770 unchanged) passes;
- all eighteen other prior test suites continue to pass unchanged;
- `git diff --stat` on all eighteen other pre-R0038 test files shows
  zero changes;
- `check_no_dynamic_allocation.sh` passes;
- R0001's own `verify_repository.sh` and `amcheck` continue to pass
  unchanged;
- `git diff` on `src/machine/am_machine.c`, `include/aminds/am_machine.h`,
  `include/aminds/am_status.h`, and `include/aminds/am_memory.h`/`.c`
  is empty;
- `pc` is confirmed to advance by exactly 4;
- sign-extension is confirmed by direct positive/negative displacement
  contrast on the write side;
- both independent failure points are confirmed — the extension-word
  read failing, and the extension word succeeding but the effective-
  address WRITE failing — each leaving `cpu` AND `memory` completely
  unmodified (full `memcmp` on both);
- A7 aliasing is confirmed in both user mode and supervisor mode, with
  no new A7-specific exception;
- R0026's own already-frozen `MOVE.L Dn,(An)`, R0030's own already-
  frozen `MOVE.L Dn,(An)+`, and R0034's own already-frozen
  `MOVE.L Dn,-(An)` are ALL THREE confirmed to still decode to their
  own real effects, unaffected by this Release's own new row.

---

# 10. Observable Result

Running `cmake --build build --target verify` prints the results of
R0001's through R0037's checks, `test_cpu_move`'s extended 814-check
suite, and the static allocation check — all passing. Given
`MOVE.L D0,(4,A1)` with `A1 = 0x00000100` and `D0 = 0x12345678`, the
long value `0x12345678` is stored at address `0x00000104` and `pc`
advances by exactly 4.

---

# 11. Validation

- **Host-Side Automated Validation:** `test_cpu_move` (see Section 9)
  and the full regression suite, plus `check_no_dynamic_allocation.sh`.
- **Bare-Metal Target Validation:** Not applicable — see
  `target/NOT_APPLICABLE.md`.

Full detail in `specs/validation_strategy.md`.

---

# 12. Gate Evaluation

- Gate 0 — Release Planning
- Gate 1 — Specification Approval
- Gate 2 — Architecture Review (no new ADR — see `docs/README.md`)
- Gate 3 — Implementation Readiness
- Gate 4 — Dual-Layer Validation (Host-Side satisfied; Bare-Metal
  Target Not Applicable to this Release, per Section 11)
- Gate 5 — Release Freeze

---

# 13. Freeze Conditions

As R0001-R0037: all acceptance criteria satisfied, validation evidence
recorded, documentation updated, all deliverables committed.

---

# 14. Out of Scope

MOVE.B/W (d16,An),Dn / Dn,(d16,An) (byte/word second wave, both
directions). Indexed, absolute, PC-relative, and immediate addressing
modes. JMP, JSR. Any other memory-addressing-mode form of anything.
No odd-address checking. No change to
`am_machine_step`/`am_machine.c`/`am_machine.h`/`am_memory.*`. No
interrupts, DMA, bus arbitration, or cycle timing. No historical
Amiga memory map. No Machine Bus. No Raspberry Pi 4 / bare-metal
target work.

---

# 15. Next Release

Not prescribed by this document. Natural candidates: `MOVE.B/W
(d16,An),Dn` and `MOVE.B/W Dn,(d16,An)` (Displacement's own byte/word
second wave, mirroring R0027/R0028's own pattern for plain indirect);
or beginning Indexed addressing `(d8,An,Xn)`. The choice is made by
that Release's own Research and Release Planning.

---

# 16. Release Directory Structure

Follows the Manifest's Standard Release Directory Structure (Sec 30.2),
as in R0001-R0037:

```
releases/
└── R0038_CPU_Move_Displacement_Write/
    ├── R0038_CPU_Move_Displacement_Write.md   (this document)
    ├── specs/
    │   ├── move_dn_di_semantics.md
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
