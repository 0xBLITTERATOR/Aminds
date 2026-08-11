# Release R0034
## CPU Move: Predecrement Write

**Release ID:** R0034
**Status:** FROZEN (2026-08-11 — Host-Side validation confirmed on Debian ARM64)
**Milestone:** CPU Architecture
**Manifest Version:** 1.3
**Roadmap Version:** 1.3

---

# 1. Purpose

R0034 decodes and executes `MOVE.L Dn,-(An)` — the reverse direction
of R0033's own `MOVE.L -(An),Dn`. Where R0033 was the milestone's
first Predecrement instruction (destination is a register, source is
Memory via a predecremented An), R0034 is the write-side mirror:
destination is Memory (via An, predecremented BEFORE the write),
source is a register. This mirrors the exact R0025→R0026 and
R0029→R0030 "read first, then write" pattern already established for
the other two addressing-mode mechanisms.

---

# 2. Architectural Rationale

The dispatch mechanism (ADR-0007) is untouched: one more table row,
reusing MOVE's own dest-reg/dest-mode/src-mode/src-reg field layout
(R0008) and R0026's own destination-An/source-Dn role assignment
exactly - only the destination mode value changes, from `010` (plain
indirect) to `100` (predecrement). `MASK = 0xF1F8`, `MATCH = 0x2100`.
**No new ADR is introduced** — the 29th consecutive Release reaching
this determination.

**This Release introduces no new mechanism of its own at all** - the
same "pure combination" shape R0028, R0030, and R0032 each already
demonstrated for their own matrix-completing combinations.
`handle_move_l_dn_pd` combines R0026's own write-path discipline
(handler-initiated Memory write via `am_memory_write32`, non-partial-
update on failure, the local `const`-discard idiom) with R0033's own
decrement-before-access ordering, applied here to a write instead of a
read. Both `read_address_register` and `write_address_register`
(R0025/R0029) are reused completely unchanged.

**Ground-truth note**: unlike R0033's own read direction (which has no
specifically-named Musashi row), this write direction genuinely IS
named explicitly: `move 32 pd d` decodes, with wildcards zeroed, to
exactly `0x2100` - directly confirming this Release's own encoding,
the same correctly-named-row situation R0030 found for postincrement's
own write direction and R0032 confirmed a second time.

`tests/machine/test_cpu_move.c` is **extended in place** (R0008+
R0009+R0025 through R0033+R0034 joint ownership), with dedicated
non-collision proofs against BOTH prior sibling rows (R0026's own
plain-indirect write and R0030's own postincrement write) - the
write-side mirror of R0033's own dual non-collision proof.

---

# 3. Engineering Goal

Extend the opcode dispatch table with a handler that extracts the
source Dn's own full value, computes the new (decremented) destination
address register value, writes the value to Memory at that NEW
address, and - only on a successful write - commits the decremented
address register value.

---

# 4. Scope

### Included

- `AM_CPU_OPCODE_MOVE_L_DN_PD_MASK`/`MATCH` — public constants
- `handle_move_l_dn_pd` — one new private handler (reuses
  `read_address_register`/`write_address_register` unchanged; reuses
  `am_memory_write32` unchanged, no new Memory primitive)
- One new table row in `k_opcode_table`
- Host-Side Automated Validation: 38 new checks added to
  `tests/machine/test_cpu_move.c` (extended, not forked)

### Excluded

- MOVE.B/W -(An),Dn / Dn,-(An) (predecrement's own byte/word second
  wave, both directions - including the A7-specific byte-size -2
  decrement exception, deferred, following the established `.L`-first
  pattern)
- Displacement, indexed, absolute, and PC-relative addressing modes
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

R0008 (frozen) — MOVE's own field layout. R0025 (frozen) —
`read_address_register`, reused unchanged. R0026 (frozen) — the
write-path non-partial-update discipline and the overall `.L`
field-role assignment. R0029 (frozen) — `write_address_register`,
reused unchanged. R0033 (frozen) — the decrement-before-access
ordering this Release's own write-side formula mirrors.

---

# 6. Inputs

- Aminds Development Manifest v1.3
- Aminds Strategic Roadmap v1.3
- Motorola MC68000 Family Programmer's Reference Manual (Authorized
  Technical Ground Truth, Manifest Sec 4.3.1)
- Musashi 68000 core's own opcode-table generator (`m68k_in.c`),
  explicitly-named row `move 32 pd d`, confirmed to name this exact
  direction
- Direct algebraic derivation from R0008's own field layout,
  cross-checked bit-position by bit-position, and independently
  confirmed against the same Musashi row decode used to derive R0033's
  own citation-precision finding

---

# 7. Outputs

- One new table entry correctly decoding `MOVE.L Dn,-(An)`, including
  the A7-aliasing destination address read AND write-back, the
  decrement-before-access ordering, the Memory store, and the MOVEA/
  plain-indirect/postincrement non-collision proofs
- `tests/machine/test_cpu_move.c` extended with 38 new checks (582
  total in this suite)
- All eighteen other prior test files requiring zero source edits
- A passing static check confirming no dynamic allocation was
  introduced

---

# 8. Deliverables

```
include/aminds/
    am_cpu.h      (add MOVE_L_DN_PD opcode constants)

src/machine/
    am_cpu.c      (add handle_move_l_dn_pd, 1 table row)

tests/machine/
    test_cpu_move.c   (extended: move_l_dn_pd_opcode() helper, 18 new
                        test functions, updated main())
```

No new ADR. `src/machine/am_machine.c`, `include/aminds/am_machine.h`,
`include/aminds/am_status.h`, `include/aminds/am_memory.h`/`.c`, and
all eighteen other pre-R0034 test files are explicitly NOT in this
list.

---

# 9. Acceptance Criteria

R0034 is considered complete when:

- `aminds_machine` and all twenty test executables build successfully
  under the same warnings-as-errors configuration established in
  R0001;
- every check in `test_cpu_move` (582 checks, including R0008's
  through R0033's own 544 unchanged) passes;
- all eighteen other prior test suites continue to pass unchanged;
- `git diff --stat` on all eighteen other pre-R0034 test files shows
  zero changes;
- `check_no_dynamic_allocation.sh` passes;
- R0001's own `verify_repository.sh` and `amcheck` continue to pass
  unchanged;
- `git diff` on `src/machine/am_machine.c`, `include/aminds/am_machine.h`,
  `include/aminds/am_status.h`, and `include/aminds/am_memory.h`/`.c`
  is empty;
- decrement-before-access is verified explicitly on the write side: a
  test using distinct values at the original and new (decremented)
  addresses confirms the write happens at the NEW address, leaving the
  original address untouched;
- a failed Memory write is confirmed to leave BOTH `cpu` and `memory`
  completely unmodified, INCLUDING the address register (not
  decremented on failure);
- BOTH R0026's own already-frozen `MOVE.L Dn,(An)` (mode `010`) AND
  R0030's own already-frozen `MOVE.L Dn,(An)+` (mode `011`) are
  confirmed to still decode to their own real effects, unaffected by
  this Release's own new mode-`100` row.

---

# 10. Observable Result

Running `cmake --build build --target verify` prints the results of
R0001's through R0033's checks, `test_cpu_move`'s extended 582-check
suite, and the static allocation check — all passing. Given
`MOVE.L D0,-(A1)` with `A1 = 0x00000104` and `D0 = 0xCAFEF00D`, the
32-bit value `0xCAFEF00D` is stored at address `0x100`, and `A1`
becomes `0x00000100`.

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

As R0001-R0033: all acceptance criteria satisfied, validation evidence
recorded, documentation updated, all deliverables committed.

---

# 14. Out of Scope

MOVE.B/W -(An),Dn / Dn,-(An) (byte/word second wave, both directions,
including the A7 byte-size -2 exception). Displacement, indexed,
absolute, and PC-relative addressing modes. JMP, JSR. Any other
memory-addressing-mode form of anything. No odd-address checking. No
change to `am_machine_step`/`am_machine.c`/`am_machine.h`/
`am_memory.*`. No interrupts, DMA, bus arbitration, or cycle timing.
No historical Amiga memory map. No Machine Bus. No Raspberry Pi 4 /
bare-metal target work.

---

# 15. Next Release

Not prescribed by this document. With plain indirect, postincrement,
and predecrement all complete at long size (every direction), and
plain indirect / postincrement also complete at byte/word, natural
candidates: `MOVE.B/W -(An),Dn` / `Dn,-(An)` (predecrement's own
byte/word second wave — the release where the A7 byte-size -2
exception must finally be implemented, with its own fresh, distinctly-
named helper per R0033's own explicit reasoning); beginning a new
instruction family's own address-register-indirect support; or
absolute/displacement addressing. The choice is made by that Release's
own Research and Release Planning.

---

# 16. Release Directory Structure

Follows the Manifest's Standard Release Directory Structure (Sec 30.2),
as in R0001-R0033:

```
releases/
└── R0034_CPU_Move_Predecrement_Write/
    ├── R0034_CPU_Move_Predecrement_Write.md   (this document)
    ├── specs/
    │   ├── move_dn_pd_semantics.md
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
