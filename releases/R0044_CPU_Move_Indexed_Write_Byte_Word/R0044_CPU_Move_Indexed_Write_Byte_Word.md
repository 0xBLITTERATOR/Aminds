# Release R0044
## CPU Move: Indexed Write Byte/Word

**Release ID:** R0044
**Status:** FROZEN (2026-08-12 — Host-Side validation confirmed on Debian ARM64)
**Milestone:** CPU Architecture
**Manifest Version:** 1.3
**Roadmap Version:** 1.3

---

# 1. Purpose

R0044 decodes and executes `MOVE.B Dn,(d8,An,Xn)` and
`MOVE.W Dn,(d8,An,Xn)` — R0042's own byte/word "write wave," completing
Indexed addressing's own write side at every MOVE size.

Completing this Release closes the **full read/write × byte/word/long
matrix** for Indexed addressing — the FIFTH addressing-mode mechanism
to reach this state, after plain indirect, postincrement, predecrement,
and Displacement.

---

# 2. Architectural Rationale

The dispatch mechanism (ADR-0007) is untouched: two more table rows,
derived by substituting the byte/word size markers into R0042's own
already-verified `.L` write formula (`0x2180`) — the same algebra
R0028/R0032/R0036/R0040 each used for their own mechanism's write-
direction byte/word waves. `MASK = 0xF1F8` at both sizes,
`MATCH = 0x1180` (byte), `MATCH = 0x3180` (word). Both genuinely
explicitly named by Musashi's own generator (`move 8 ix d`/
`move 16 ix d`, already fetched during R0041's own and R0043's own
Gate 0 research and reused here).

**No new ADR is introduced** — the 39th consecutive Release reaching
this determination. `handle_move_b_dn_ix` and `handle_move_w_dn_ix`
combine R0028's own source-side narrowing write idiom with R0042's own
extension-word-decode-plus-three-term-sum computation, applied to the
destination address — no new mechanism, confirmed explicitly during
Gate 0 against Indexed addressing's own specific facts. Full reasoning
in `docs/README.md`.

`tests/machine/test_cpu_move.c` is **extended in place** (R0008+
R0009+R0025 through R0043+R0044 joint ownership), with 64 new tests
including dual four-sibling non-collision proofs (against R0028's
plain indirect, R0032's postincrement, R0036's predecrement, and
R0040's displacement byte/word write rows).

---

# 3. Engineering Goal

Extend the opcode dispatch table with two handlers that decode a
brief-format extension word, compute a three-term effective address,
and write a source Dn's own low byte/word to that address — correctly
advancing `pc` by 4 at each size and leaving `cpu` AND `memory`
completely unmodified on either of the two possible failures.

---

# 4. Scope

### Included

- `AM_CPU_OPCODE_MOVE_B_DN_IX_MASK`/`MATCH` and
  `AM_CPU_OPCODE_MOVE_W_DN_IX_MASK`/`MATCH` — public constants
- `handle_move_b_dn_ix` and `handle_move_w_dn_ix` — two new private
  handlers, reusing `read_address_register`, `am_memory_write8`, and
  `am_memory_write16` unchanged (no new helper, no new Memory
  primitive)
- Two new table rows in `k_opcode_table`
- Host-Side Automated Validation: 110 new checks added to
  `tests/machine/test_cpu_move.c` (extended, not forked)

### Excluded

- Absolute short/long addressing, PC-relative addressing (including
  `(d8,PC,Xn)`), and immediate addressing modes
- The 68020+ full extension word format — permanently out of scope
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

R0004 (frozen) — `am_memory_write16`. R0025 (frozen) —
`read_address_register`. R0028 (frozen) — `am_memory_write8`, and the
byte/word MASK-derivation algebra this Release's own encoding reuses.
R0032/R0036/R0040 (frozen) — the three additional sibling rows this
Release's own non-collision tests check against. R0041/R0042 (frozen)
— the extension-word-decode-plus-three-term-sum mechanism, reused
unchanged at narrower widths.

---

# 6. Inputs

- Aminds Development Manifest v1.3
- Aminds Strategic Roadmap v1.3
- Motorola MC68000 Family Programmer's Reference Manual (Authorized
  Technical Ground Truth, Manifest Sec 4.3.1)
- Musashi 68000 core's own opcode-table source (`m68k_in.c`) — the
  `move 8 ix d`/`move 16 ix d` rows, already fetched during R0041's/
  R0043's own Gate 0 research
- Direct algebraic substitution of R0042's own already-verified `.L`
  write formula with the byte/word size markers

---

# 7. Outputs

- Two new table entries correctly decoding `MOVE.B Dn,(d8,An,Xn)` and
  `MOVE.W Dn,(d8,An,Xn)`, including correct extension-word decode,
  three-term address computation, `pc+=4`, and dual four-sibling
  non-collision proofs
- `tests/machine/test_cpu_move.c` extended with 110 new checks (1303
  total in this suite)
- All eighteen other prior test files requiring zero source edits
- A passing static check confirming no dynamic allocation was
  introduced
- The FULL read/write × byte/word/long matrix now complete for
  Indexed addressing

---

# 8. Deliverables

```
include/aminds/
    am_cpu.h      (add MOVE_B_DN_IX / MOVE_W_DN_IX opcode constants)

src/machine/
    am_cpu.c      (add handle_move_b_dn_ix, handle_move_w_dn_ix,
                    2 table rows)

tests/machine/
    test_cpu_move.c   (extended: move_b_dn_ix_opcode()/
                        move_w_dn_ix_opcode() helpers, 64 new test
                        functions, updated main())
```

No new ADR. `src/machine/am_machine.c`, `include/aminds/am_machine.h`,
`include/aminds/am_status.h`, `include/aminds/am_memory.h`/`.c`, and
all eighteen other pre-R0044 test files are explicitly NOT in this
list.

---

# 9. Acceptance Criteria

R0044 is considered complete when:

- `aminds_machine` and all twenty test executables build successfully
  under the same warnings-as-errors configuration established in
  R0001;
- every check in `test_cpu_move` (1303 checks, including R0008's
  through R0043's own 1193 unchanged) passes;
- all eighteen other prior test suites continue to pass unchanged;
- `git diff --stat` on all eighteen other pre-R0044 test files shows
  zero changes;
- `check_no_dynamic_allocation.sh` passes;
- R0001's own `verify_repository.sh` and `amcheck` continue to pass
  unchanged;
- `git diff` on `src/machine/am_machine.c`, `include/aminds/am_machine.h`,
  `include/aminds/am_status.h`, and `include/aminds/am_memory.h`/`.c`
  is empty;
- `pc` is confirmed to advance by exactly 4 at both sizes;
- the index register's own W/L size bit is confirmed via directed
  success/failure contrast on write-back at both sizes, for both a
  data-register and an address-register index;
- the 8-bit displacement's own sign-extension is confirmed on
  write-back at both sizes;
- A7 aliasing is confirmed at all four call sites, at both sizes;
- both independent failure points are confirmed at each size, each
  leaving `cpu` AND `memory` completely unmodified;
- ALL FOUR of R0028's, R0032's, R0036's, and R0040's own already-
  frozen `MOVE.B/W Dn,(An)` / `Dn,(An)+` / `Dn,-(An)` /
  `Dn,(d16,An)` are confirmed to still decode to their own real
  effects at each size, unaffected by this Release's own new rows;
- the full read/write × byte/word/long matrix is confirmed complete
  for Indexed addressing.

---

# 10. Observable Result

Running `cmake --build build --target verify` prints the results of
R0001's through R0043's checks, `test_cpu_move`'s extended 1303-check
suite, and the static allocation check — all passing. Given
`MOVE.B D0,(4,A1,D2.L)` with `A1 = 0x00000100`, `D2 = 0x00000008`, and
`D0`'s low byte `0x5A`, the byte `0x5A` is stored at address
`0x0000010C` and `pc` advances by exactly 4.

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

As R0001-R0043: all acceptance criteria satisfied, validation evidence
recorded, documentation updated, all deliverables committed.

---

# 14. Out of Scope

Absolute, PC-relative, and immediate addressing modes. The 68020+ full
extension word format. JMP, JSR. Any other memory-addressing-mode form
of anything. No odd-address checking. No change to
`am_machine_step`/`am_machine.c`/`am_machine.h`/`am_memory.*`. No
interrupts, DMA, bus arbitration, or cycle timing. No historical
Amiga memory map. No Machine Bus. No Raspberry Pi 4 / bare-metal
target work.

---

# 15. Next Release

Not prescribed by this document. With the full read/write ×
byte/word/long matrix now complete for FIVE addressing-mode
mechanisms (plain indirect, postincrement, predecrement, Displacement,
Indexed), natural candidates include: beginning absolute short/long
addressing; beginning PC-relative addressing; or beginning a non-MOVE
instruction family's own address-register-indirect support. The
choice is made by that Release's own Research and Release Planning,
which should explicitly weigh the "finish MOVE first vs. start non-
MOVE now" sequencing question flagged in `CPU_MILESTONE_STATE.md`.

---

# 16. Release Directory Structure

Follows the Manifest's Standard Release Directory Structure (Sec 30.2),
as in R0001-R0043:

```
releases/
└── R0044_CPU_Move_Indexed_Write_Byte_Word/
    ├── R0044_CPU_Move_Indexed_Write_Byte_Word.md   (this document)
    ├── specs/
    │   ├── move_dn_ix_semantics_bw.md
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
