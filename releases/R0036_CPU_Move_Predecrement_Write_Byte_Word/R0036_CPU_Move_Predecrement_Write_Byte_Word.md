# Release R0036
## CPU Move: Predecrement Write Byte/Word

**Release ID:** R0036
**Status:** FROZEN (2026-08-12 — Host-Side validation confirmed on Debian ARM64)
**Milestone:** CPU Architecture
**Manifest Version:** 1.3
**Roadmap Version:** 1.3

---

# 1. Purpose

R0036 decodes and executes `MOVE.B Dn,-(An)` and `MOVE.W Dn,-(An)` —
R0034's own byte/word "second wave," completing Predecrement
addressing's own write side at every MOVE size.

This Release reapplies the real MC68000 A7 byte-size predecrement
exception (`predecrement_byte_amount`, introduced R0035) to the
write-back side, reusing the helper **UNCHANGED** — the write-side
mirror of R0031→R0032's own reuse of `postincrement_byte_amount`, now
confirmed to hold for predecrement as well.

Completing this Release closes the **full read/write × byte/word/long
matrix for all three addressing-mode mechanisms** built by this
project so far: plain Address Register Indirect, Postincrement, and
Predecrement.

---

# 2. Architectural Rationale

The dispatch mechanism (ADR-0007) is untouched: two more table rows,
derived by substituting the byte/word size markers into R0034's own
already-verified `.L` formula — the same algebra R0035 used for
predecrement's own read-direction byte/word second wave, mirrored to
the write side. `MASK = 0xF1F8` at both sizes, `MATCH = 0x1100`
(byte), `MATCH = 0x3100` (word). **No new ADR is introduced** — the
31st consecutive Release reaching this determination.

**The A7 byte-size exception, reused rather than re-derived**:
`handle_move_b_dn_pd` calls `predecrement_byte_amount(reg)` (R0035)
exactly as `handle_move_b_pd_dn` already does — reuse across the
READ and WRITE sides of the SAME mechanism is correct, in contrast to
R0033's own explicit rejection of reuse ACROSS mechanisms
(postincrement vs. predecrement). This is the same distinction
R0031→R0032 already drew for postincrement, now confirmed to hold
symmetrically for predecrement. `handle_move_w_dn_pd` needs no
equivalent: word's own decrement (2) is already even for every
register, so the word handler hardcodes a flat `-2` directly,
mirroring `handle_move_w_dn_pi`'s own established style (R0032).

Both handlers combine R0034's own decrement-before-access write-path
discipline with R0028's own two-sided partial-width write idiom — the
same "byte/word second wave" combination R0032 itself already proved
for postincrement's own write side.

`tests/machine/test_cpu_move.c` is **extended in place** (R0008+
R0009+R0025 through R0035+R0036 joint ownership), with the A7
exception's write-back reapplication given dedicated, explicit test
coverage at byte size in BOTH user and supervisor mode, each test
asserting the exact `-2` decrement and explicitly contrasting it
against a non-A7 register's own `-1` — the same contrast-based test
design R0031/R0035 established, now applied a fourth time.

---

# 3. Engineering Goal

Extend the opcode dispatch table with two handlers that compute a
destination address register's own new (decremented) value, write a
byte/word value from a source Dn's own low bits to Memory at that NEW
address, and commit the decremented address register — correctly
reapplying the real A7 byte-size exception at byte width on
write-back, and a flat, unconditional `-2` at word width.

---

# 4. Scope

### Included

- `AM_CPU_OPCODE_MOVE_B_DN_PD_MASK`/`MATCH` and
  `AM_CPU_OPCODE_MOVE_W_DN_PD_MASK`/`MATCH` — public constants
- `handle_move_b_dn_pd` and `handle_move_w_dn_pd` — two new private
  handlers, reusing `read_address_register`, `write_address_register`,
  and `predecrement_byte_amount` unchanged (no new helper)
- Two new table rows in `k_opcode_table`
- Host-Side Automated Validation: 76 new checks added to
  `tests/machine/test_cpu_move.c` (extended, not forked), including
  dedicated write-back A7-exception coverage at byte size in both
  privilege modes, explicitly contrasted against a non-A7 register,
  and dual non-collision proofs against both prior sibling rows at
  each size

### Excluded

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

R0022 (frozen) — handler-initiated Memory write discipline. R0025/
R0029 (frozen) — `read_address_register`/`write_address_register`.
R0027/R0028 (frozen) — `am_memory_write8`/`write16`, and the
two-sided partial-width write idiom. R0031/R0032 (frozen) — the
"reuse across directions, not across mechanisms" precedent this
Release confirms symmetrically for predecrement. R0034 (frozen) —
decrement-before-access ordering on the write side. R0035 (frozen) —
`predecrement_byte_amount`, reused unchanged by this Release.

---

# 6. Inputs

- Aminds Development Manifest v1.3
- Aminds Strategic Roadmap v1.3
- Motorola MC68000 Family Programmer's Reference Manual (Authorized
  Technical Ground Truth, Manifest Sec 4.3.1) - the A7 stack-alignment
  behavior for byte-sized predecrement, reapplied on write-back
- Musashi 68000 core's own opcode-table generator (`m68k_in.c`): the
  specifically-named `move 8 pd d`/`move 16 pd d` rows directly confirm
  this Release's own encoding, the same correctly-named-row situation
  R0030/R0032/R0034 each already found for their own write directions
- Direct algebraic substitution of R0034's own already-verified `.L`
  formula with the byte/word size markers

---

# 7. Outputs

- Two new table entries correctly decoding `MOVE.B Dn,-(An)` and
  `MOVE.W Dn,-(An)`, including the correctly reapplied A7 byte-size
  exception, the partial-width source read, and dual non-collision
  proofs at both sizes
- `tests/machine/test_cpu_move.c` extended with 76 new checks (730
  total in this suite)
- All eighteen other prior test files requiring zero source edits
- A passing static check confirming no dynamic allocation was
  introduced
- The full read/write × byte/word/long matrix, complete for all three
  addressing-mode mechanisms built so far

---

# 8. Deliverables

```
include/aminds/
    am_cpu.h      (add MOVE_B_DN_PD / MOVE_W_DN_PD opcode constants)

src/machine/
    am_cpu.c      (add handle_move_b_dn_pd, handle_move_w_dn_pd,
                    2 table rows)

tests/machine/
    test_cpu_move.c   (extended: move_b_dn_pd_opcode()/
                        move_w_dn_pd_opcode() helpers, 36 new test
                        functions, updated main())
```

No new ADR. `src/machine/am_machine.c`, `include/aminds/am_machine.h`,
`include/aminds/am_status.h`, `include/aminds/am_memory.h`/`.c`, and
all eighteen other pre-R0036 test files are explicitly NOT in this
list.

---

# 9. Acceptance Criteria

R0036 is considered complete when:

- `aminds_machine` and all twenty test executables build successfully
  under the same warnings-as-errors configuration established in
  R0001;
- every check in `test_cpu_move` (730 checks, including R0008's
  through R0035's own 654 unchanged) passes;
- all eighteen other prior test suites continue to pass unchanged;
- `git diff --stat` on all eighteen other pre-R0036 test files shows
  zero changes;
- `check_no_dynamic_allocation.sh` passes;
- R0001's own `verify_repository.sh` and `amcheck` continue to pass
  unchanged;
- `git diff` on `src/machine/am_machine.c`, `include/aminds/am_machine.h`,
  `include/aminds/am_status.h`, and `include/aminds/am_memory.h`/`.c`
  is empty;
- **the A7 byte-size exception, reapplied on write-back, is verified
  explicitly**: a byte-sized predecrement of A7 used as MOVE's
  destination is confirmed to decrement by exactly 2 (not 1) in BOTH
  user mode (`usp`) and supervisor mode (`ssp`), with a sibling test
  on a non-A7 register (e.g. A2) confirming the normal `-1` behavior
  for direct contrast;
- word-sized predecrement of A7 on write-back is confirmed to
  decrement by exactly 2 (the same as any other register);
- `predecrement_byte_amount` is confirmed to be reused UNCHANGED (no
  new helper introduced, no cross-mechanism call introduced);
- BOTH R0028's own already-frozen `MOVE.B/W Dn,(An)` AND R0032's own
  already-frozen `MOVE.B/W Dn,(An)+` are confirmed to still decode to
  their own real effects at each size, unaffected by this Release's
  own new rows;
- the full read/write × byte/word/long matrix is confirmed complete
  for all three addressing-mode mechanisms (plain indirect,
  postincrement, predecrement).

---

# 10. Observable Result

Running `cmake --build build --target verify` prints the results of
R0001's through R0035's checks, `test_cpu_move`'s extended 730-check
suite, and the static allocation check — all passing. Given
`MOVE.B D0,-(A7)` in user mode with `usp = 0x00000102` and `D0`'s low
byte `0x5A`, the byte `0x5A` is stored at address `0x100` and `usp`
becomes `0x00000100` (not `0x00000101`).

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

As R0001-R0035: all acceptance criteria satisfied, validation evidence
recorded, documentation updated, all deliverables committed.

---

# 14. Out of Scope

Displacement, indexed, absolute, and PC-relative addressing modes.
JMP, JSR. Any other memory-addressing-mode form of anything. No
odd-address checking. No change to
`am_machine_step`/`am_machine.c`/`am_machine.h`/`am_memory.*`. No
interrupts, DMA, bus arbitration, or cycle timing. No historical
Amiga memory map. No Machine Bus. No Raspberry Pi 4 / bare-metal
target work.

---

# 15. Next Release

Not prescribed by this document. With the full read/write ×
byte/word/long matrix now complete for plain indirect, postincrement,
and predecrement addressing, natural candidates include: a new
addressing mode (absolute short/long, displacement, or PC-relative)
for MOVE; beginning a non-MOVE instruction family's own
address-register-indirect support (ADD/SUB/CMP/AND/OR/EOR `<ea>,Dn`
forms); or LEA/PEA. The choice is made by that Release's own Research
and Release Planning.

---

# 16. Release Directory Structure

Follows the Manifest's Standard Release Directory Structure (Sec 30.2),
as in R0001-R0035:

```
releases/
└── R0036_CPU_Move_Predecrement_Write_Byte_Word/
    ├── R0036_CPU_Move_Predecrement_Write_Byte_Word.md   (this document)
    ├── specs/
    │   ├── move_dn_pd_semantics_bw.md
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
